#include "segmenter.h"

#include <QFile>
#include <QHash>
#include <QList>
#include <QVariant>

#include <ggml.h>
#include <ggml-alloc.h>
#include <ggml-backend.h>
#include <ggml-cpu.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <thread>

namespace {

// ---- A minimal protobuf reader: just what an ONNX model needs ----

struct Reader
{
    const uchar *p, *end;
    bool ok = true;
    bool atEnd() const { return p >= end || !ok; }
    quint64 varint()
    {
        quint64 v = 0;
        for (int shift = 0; shift < 64; shift += 7) {
            if (p >= end) { ok = false; return 0; }
            const uchar b = *p++;
            v |= quint64(b & 0x7f) << shift;
            if (!(b & 0x80))
                return v;
        }
        ok = false;
        return 0;
    }
    // A field: its number, wire type, and (for length-delimited ones) its bytes.
    bool next(int &field, int &wire, QByteArrayView &bytes, quint64 &value)
    {
        const quint64 key = varint();
        field = int(key >> 3);
        wire = int(key & 7);
        switch (wire) {
        case 0: value = varint(); return ok;
        case 1: if (end - p < 8) return ok = false; std::memcpy(&value, p, 8); p += 8; return true;
        case 5: if (end - p < 4) return ok = false; { quint32 v; std::memcpy(&v, p, 4); value = v; } p += 4; return true;
        case 2: {
            const quint64 n = varint();
            if (!ok || quint64(end - p) < n) return ok = false;
            bytes = QByteArrayView(p, qsizetype(n));
            p += n;
            return true;
        }
        default: return ok = false;
        }
    }
};

Reader reader(QByteArrayView b) { return {reinterpret_cast<const uchar *>(b.data()), reinterpret_cast<const uchar *>(b.data()) + b.size()}; }

// A tensor's values: floats (weights) or integers (shapes, indices).
struct Tensor
{
    QList<qint64> dims;
    QList<float> floats;
    QList<qint64> ints;
    bool isFloat = false;
};

Tensor readTensor(QByteArrayView b, QString *name = nullptr)
{
    Tensor t;
    int type = 0;
    QByteArrayView raw;
    Reader r = reader(b);
    int f, w; QByteArrayView bytes; quint64 v;
    while (!r.atEnd() && r.next(f, w, bytes, v)) {
        if (f == 1 && w == 0) t.dims << qint64(v);
        else if (f == 1 && w == 2) { Reader q = reader(bytes); while (!q.atEnd()) t.dims << qint64(q.varint()); }
        else if (f == 2) type = int(v);
        else if (f == 4 && w == 2) { for (qsizetype i = 0; i + 4 <= bytes.size(); i += 4) { float x; std::memcpy(&x, bytes.data() + i, 4); t.floats << x; } }
        else if (f == 7 && w == 2) { Reader q = reader(bytes); while (!q.atEnd()) t.ints << qint64(q.varint()); }
        else if (f == 7 && w == 0) t.ints << qint64(v);
        else if (f == 8 && name) *name = QString::fromUtf8(bytes.toByteArray());
        else if (f == 9) raw = bytes;
    }
    t.isFloat = type == 1;
    if (!raw.isEmpty()) {
        if (type == 1) {
            t.floats.resize(raw.size() / 4);
            std::memcpy(t.floats.data(), raw.data(), size_t(t.floats.size()) * 4);
        } else if (type == 7) {
            t.ints.resize(raw.size() / 8);
            std::memcpy(t.ints.data(), raw.data(), size_t(t.ints.size()) * 8);
        } else if (type == 6) { // int32
            for (qsizetype i = 0; i + 4 <= raw.size(); i += 4) { qint32 x; std::memcpy(&x, raw.data() + i, 4); t.ints << x; }
        }
    }
    return t;
}

struct Attribute
{
    qint64 i = 0;
    float f = 0;
    QByteArray s;
    QList<qint64> ints;
    Tensor t;
};

struct Node
{
    QString op;
    QStringList inputs, outputs;
    QHash<QString, Attribute> attrs;
    qint64 attrInt(const QString &n, qint64 def = 0) const { return attrs.contains(n) ? attrs[n].i : def; }
    QList<qint64> attrInts(const QString &n) const { return attrs.value(n).ints; }
};

Node readNode(QByteArrayView b)
{
    Node n;
    Reader r = reader(b);
    int f, w; QByteArrayView bytes; quint64 v;
    while (!r.atEnd() && r.next(f, w, bytes, v)) {
        if (f == 1) n.inputs << QString::fromUtf8(bytes.toByteArray());
        else if (f == 2) n.outputs << QString::fromUtf8(bytes.toByteArray());
        else if (f == 4) n.op = QString::fromUtf8(bytes.toByteArray());
        else if (f == 5) {
            Attribute a;
            QString name;
            Reader q = reader(bytes);
            int af, aw; QByteArrayView ab; quint64 av;
            while (!q.atEnd() && q.next(af, aw, ab, av)) {
                if (af == 1) name = QString::fromUtf8(ab.toByteArray());
                else if (af == 2) { quint32 x = quint32(av); std::memcpy(&a.f, &x, 4); }
                else if (af == 3) a.i = qint64(av);
                else if (af == 4) a.s = ab.toByteArray();
                else if (af == 5) a.t = readTensor(ab);
                else if (af == 8 && aw == 0) a.ints << qint64(av);
                else if (af == 8 && aw == 2) { Reader z = reader(ab); while (!z.atEnd()) a.ints << qint64(z.varint()); }
            }
            n.attrs.insert(name, a);
        }
    }
    return n;
}

} // namespace

// ---- The network ----

struct Segmenter::Net
{
    QList<Node> nodes;
    QHash<QString, Tensor> weights; // initializers
    QString input, output;

    ggml_backend_t backend = nullptr;
    ggml_context *weightCtx = nullptr;
    ggml_backend_buffer_t weightBuf = nullptr;
    QHash<QString, ggml_tensor *> params; // the weights, in the backend

    ~Net()
    {
        if (weightBuf) ggml_backend_buffer_free(weightBuf);
        if (weightCtx) ggml_free(weightCtx);
        if (backend) ggml_backend_free(backend);
    }
};

Segmenter::Segmenter() = default;
Segmenter::~Segmenter() = default;
bool Segmenter::isLoaded() const { return m_net != nullptr; }

bool Segmenter::load(const QString &onnxFile, QString *error)
{
    QFile f(onnxFile);
    if (!f.open(QIODevice::ReadOnly)) {
        *error = f.errorString();
        return false;
    }
    const QByteArray bytes = f.readAll();
    auto net = std::make_unique<Net>();
    // ModelProto: graph (7). GraphProto: node (1), initializer (5), input (11), output (12).
    Reader model = reader(bytes);
    int fld, w; QByteArrayView b; quint64 v;
    QByteArrayView graph;
    while (!model.atEnd() && model.next(fld, w, b, v))
        if (fld == 7)
            graph = b;
    Reader g = reader(graph);
    QStringList inputs, outputs;
    while (!g.atEnd() && g.next(fld, w, b, v)) {
        if (fld == 1) {
            net->nodes << readNode(b);
        } else if (fld == 5) {
            QString name;
            Tensor t = readTensor(b, &name);
            net->weights.insert(name, t);
        } else if (fld == 11 || fld == 12) {
            Reader vi = reader(b); // ValueInfoProto: name (1)
            int vf, vw; QByteArrayView vb; quint64 vv;
            while (!vi.atEnd() && vi.next(vf, vw, vb, vv))
                if (vf == 1)
                    (fld == 11 ? inputs : outputs) << QString::fromUtf8(vb.toByteArray());
        }
    }
    for (const QString &i : std::as_const(inputs))
        if (!net->weights.contains(i)) { net->input = i; break; }
    net->output = outputs.value(0);
    if (net->nodes.isEmpty() || net->input.isEmpty() || net->output.isEmpty()) {
        *error = QStringLiteral("Not an ONNX model this app can read.");
        return false;
    }

    // The weights (float initializers with 1 or 4 dimensions), into the CPU backend.
    net->backend = ggml_backend_cpu_init();
    ggml_backend_cpu_set_n_threads(net->backend, int(std::clamp(std::thread::hardware_concurrency(), 1u, 8u)));
    ggml_init_params ip{ggml_tensor_overhead() * size_t(net->weights.size() + 8), nullptr, true};
    net->weightCtx = ggml_init(ip);
    for (auto it = net->weights.cbegin(); it != net->weights.cend(); ++it) {
        const Tensor &t = it.value();
        if (!t.isFloat || t.floats.isEmpty())
            continue;
        ggml_tensor *x = nullptr;
        if (t.dims.size() == 4) // [OC, IC, KH, KW] → ggml [KW, KH, IC, OC], the same bytes
            x = ggml_new_tensor_4d(net->weightCtx, GGML_TYPE_F32, t.dims[3], t.dims[2], t.dims[1], t.dims[0]);
        else if (t.dims.size() == 1) // a bias: [1, 1, C, 1] to add to [W, H, C, 1]
            x = ggml_new_tensor_4d(net->weightCtx, GGML_TYPE_F32, 1, 1, t.dims[0], 1);
        if (x)
            net->params.insert(it.key(), x);
    }
    net->weightBuf = ggml_backend_alloc_ctx_tensors(net->weightCtx, net->backend);
    for (auto it = net->params.cbegin(); it != net->params.cend(); ++it)
        ggml_backend_tensor_set(it.value(), net->weights[it.key()].floats.constData(), 0, ggml_nbytes(it.value()));
    m_net = std::move(net);
    return true;
}

QImage Segmenter::mask(const QImage &picture, QString *error) const
{
    if (!m_net) {
        *error = QStringLiteral("No model");
        return {};
    }
    Net &net = *m_net;

    // The input: 320 × 320, scaled by the brightest value, then ImageNet's mean and spread.
    const QImage small = picture.convertToFormat(QImage::Format_RGB888)
                             .scaled(Side, Side, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    int brightest = 1;
    for (int y = 0; y < Side; ++y) {
        const uchar *line = small.constScanLine(y);
        brightest = std::max<int>(brightest, *std::max_element(line, line + Side * 3));
    }
    static const float mean[3] = {0.485f, 0.456f, 0.406f}, spread[3] = {0.229f, 0.224f, 0.225f};
    std::vector<float> input(size_t(3) * Side * Side);
    for (int y = 0; y < Side; ++y) {
        const uchar *line = small.constScanLine(y);
        for (int x = 0; x < Side; ++x)
            for (int c = 0; c < 3; ++c)
                input[size_t(c) * Side * Side + size_t(y) * Side + x] = (line[x * 3 + c] / float(brightest) - mean[c]) / spread[c];
    }

    // The graph, node by node. Shapes are known here (the input is always 320 × 320), so
    // the model's shape arithmetic (Shape, Gather, Slice…) is worked out now, not run.
    const size_t graphSize = 4096;
    ggml_init_params ip{ggml_tensor_overhead() * graphSize + ggml_graph_overhead_custom(graphSize, false), nullptr, true};
    ggml_context *ctx = ggml_init(ip);
    ggml_tensor *in = ggml_new_tensor_4d(ctx, GGML_TYPE_F32, Side, Side, 3, 1);
    ggml_set_input(in);
    QHash<QString, ggml_tensor *> values{{net.input, in}};
    QHash<QString, QList<qint64>> consts; // small integer vectors: shapes and indices
    for (auto it = net.weights.cbegin(); it != net.weights.cend(); ++it)
        if (!it->isFloat)
            consts.insert(it.key(), it->ints);
    auto shapeOf = [](ggml_tensor *t) { return QList<qint64>{t->ne[3], t->ne[2], t->ne[1], t->ne[0]}; }; // NCHW
    QString failed;
    for (const Node &n : std::as_const(net.nodes)) {
        auto val = [&](int i) { return values.value(n.inputs.value(i)); };
        auto cst = [&](int i) { return consts.value(n.inputs.value(i)); };
        const QString out = n.outputs.value(0);
        if (n.op == QLatin1String("Constant")) {
            const Tensor &t = n.attrs.value(QStringLiteral("value")).t;
            QList<qint64> c = t.ints;
            if (t.isFloat)
                for (float f : t.floats)
                    c << qint64(f);
            consts.insert(out, c);
        } else if (n.op == QLatin1String("Shape")) {
            consts.insert(out, shapeOf(val(0)));
        } else if (n.op == QLatin1String("Gather")) {
            const QList<qint64> data = cst(0), idx = cst(1);
            QList<qint64> r;
            for (qint64 i : idx)
                r << data.value(i < 0 ? i + data.size() : i);
            consts.insert(out, r);
        } else if (n.op == QLatin1String("Unsqueeze") || n.op == QLatin1String("Cast")) {
            if (values.contains(n.inputs.value(0))) values.insert(out, val(0));
            else consts.insert(out, cst(0));
        } else if (n.op == QLatin1String("Slice")) {
            const QList<qint64> data = cst(0);
            qint64 s = cst(1).value(0), e = cst(2).value(0);
            if (s < 0) s += data.size();
            if (e < 0) e += data.size();
            consts.insert(out, data.mid(std::clamp<qint64>(s, 0, data.size()), std::max<qint64>(0, std::min<qint64>(e, data.size()) - s)));
        } else if (n.op == QLatin1String("Concat") && !values.contains(n.inputs.value(0))) {
            QList<qint64> r;
            for (int i = 0; i < n.inputs.size(); ++i)
                r += cst(i);
            consts.insert(out, r);
        } else if (n.op == QLatin1String("Concat")) {
            const qint64 axis = n.attrInt(QStringLiteral("axis"), 1);
            ggml_tensor *t = val(0);
            for (int i = 1; i < n.inputs.size(); ++i)
                t = ggml_concat(ctx, t, val(i), int(3 - axis)); // NCHW axis → ggml dimension
            values.insert(out, t);
        } else if (n.op == QLatin1String("Conv")) {
            ggml_tensor *kernel = net.params.value(n.inputs.value(1));
            const QList<qint64> pads = n.attrInts(QStringLiteral("pads")), dil = n.attrInts(QStringLiteral("dilations")),
                                strides = n.attrInts(QStringLiteral("strides"));
            if (!kernel || !val(0)) { failed = n.op; break; }
            ggml_tensor *t = ggml_conv_2d_direct(ctx, kernel, val(0), int(strides.value(1, 1)), int(strides.value(0, 1)),
                                                 int(pads.value(1, 0)), int(pads.value(0, 0)),
                                                 int(dil.value(1, 1)), int(dil.value(0, 1)));
            if (ggml_tensor *bias = net.params.value(n.inputs.value(2)))
                t = ggml_add(ctx, t, bias);
            values.insert(out, t);
        } else if (n.op == QLatin1String("Relu")) {
            values.insert(out, ggml_relu(ctx, val(0)));
        } else if (n.op == QLatin1String("Sigmoid")) {
            values.insert(out, ggml_sigmoid(ctx, val(0)));
        } else if (n.op == QLatin1String("Add")) {
            values.insert(out, ggml_add(ctx, val(0), val(1)));
        } else if (n.op == QLatin1String("MaxPool")) {
            ggml_tensor *t = val(0);
            const QList<qint64> k = n.attrInts(QStringLiteral("kernel_shape")), s = n.attrInts(QStringLiteral("strides"));
            // ceil_mode: an odd side gets one more output; pad it (after ReLU, values are ≥ 0).
            if (n.attrInt(QStringLiteral("ceil_mode")) && ((t->ne[0] % 2) || (t->ne[1] % 2)))
                t = ggml_pad(ctx, t, int(t->ne[0] % 2), int(t->ne[1] % 2), 0, 0);
            values.insert(out, ggml_pool_2d(ctx, t, GGML_OP_POOL_MAX, int(k.value(1, 2)), int(k.value(0, 2)),
                                            int(s.value(1, 2)), int(s.value(0, 2)), 0, 0));
        } else if (n.op == QLatin1String("Resize") || n.op == QLatin1String("Upsample")) {
            ggml_tensor *t = val(0);
            QList<qint64> size = cst(3); // opset 11: X, roi, scales, sizes (NCHW)
            if (size.size() != 4) {
                const QList<qint64> scales = cst(2);
                if (scales.size() == 4)
                    size = {t->ne[3], t->ne[2], t->ne[1] * scales[2], t->ne[0] * scales[3]};
            }
            if (size.size() != 4) { failed = n.op; break; }
            values.insert(out, ggml_interpolate(ctx, t, size[3], size[2], size[1], size[0], GGML_SCALE_MODE_BILINEAR));
        } else {
            failed = n.op;
            break;
        }
    }
    ggml_tensor *result = values.value(net.output);
    if (!failed.isEmpty() || !result) {
        *error = QStringLiteral("The model uses an operation this app can't run: %1").arg(failed.isEmpty() ? net.output : failed);
        ggml_free(ctx);
        return {};
    }
    ggml_set_output(result);
    ggml_cgraph *graph = ggml_new_graph_custom(ctx, graphSize, false);
    ggml_build_forward_expand(graph, result);
    ggml_gallocr_t alloc = ggml_gallocr_new(ggml_backend_get_default_buffer_type(net.backend));
    if (!ggml_gallocr_alloc_graph(alloc, graph)) {
        *error = QStringLiteral("Not enough memory for the model");
        ggml_gallocr_free(alloc);
        ggml_free(ctx);
        return {};
    }
    ggml_backend_tensor_set(in, input.data(), 0, input.size() * sizeof(float));
    const ggml_status status = ggml_backend_graph_compute(net.backend, graph);
    std::vector<float> m(size_t(ggml_nelements(result)));
    if (status == GGML_STATUS_SUCCESS)
        ggml_backend_tensor_get(result, m.data(), 0, m.size() * sizeof(float));
    const qint64 mw = result->ne[0], mh = result->ne[1];
    ggml_gallocr_free(alloc);
    ggml_free(ctx);
    if (status != GGML_STATUS_SUCCESS || mw <= 0 || mh <= 0) {
        *error = QStringLiteral("The model failed");
        return {};
    }

    // Spread to 0–255, as rembg does, then to the picture's size.
    const auto [lo, hi] = std::minmax_element(m.begin(), m.end());
    const float span = std::max(*hi - *lo, 1e-6f);
    QImage out(int(mw), int(mh), QImage::Format_Grayscale8);
    for (int y = 0; y < mh; ++y) {
        uchar *line = out.scanLine(y);
        for (int x = 0; x < mw; ++x)
            line[x] = uchar((m[size_t(y) * mw + x] - *lo) / span * 255);
    }
    return out.scaled(picture.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}
