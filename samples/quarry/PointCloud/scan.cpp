#include "scan.h"

#include "fileio.h"
#include "process.h"
#include "samples.h"

#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QThreadPool>

#include <cmath>
#include <cstring>

namespace {

QString group(size_t n) { return QLocale(QLocale::English).toString(qulonglong(n)); }

// About three significant figures, never in exponent form.
QString sig(double v)
{
    if (!std::isfinite(v)) return QStringLiteral("–");
    if (std::abs(v) >= 1000) return QLocale(QLocale::English).toString(qlonglong(std::llround(v)));
    if (v == 0) return QStringLiteral("0");
    const int decimals = std::clamp(2 - int(std::floor(std::log10(std::abs(v)))), 0, 8);
    return QString::number(v, 'f', decimals);
}

QVariantMap reading(const QString &label, const QString &value, const QString &unit = {}, bool warn = false)
{
    return {{QStringLiteral("label"), label}, {QStringLiteral("value"), value}, {QStringLiteral("unit"), unit}, {QStringLiteral("warn"), warn}};
}

float packColour(Rgba c) { float f; std::memcpy(&f, c.data(), 4); return f; }

} // namespace

struct Scan::Done
{
    enum Kind { Loaded, Cleaned, Normals, Meshed, Failed } kind = Failed;
    Cloud cloud;
    Mesh mesh;
    QString name, info, error;
    size_t removed = 0;
    double secs = 0;
    int sample = -1;
};

Scan::Scan(QObject *parent) : QObject(parent) {}
Scan::~Scan() { ++m_job; QThreadPool::globalInstance()->waitForDone(); }

QStringList Scan::sampleNames() const { return Samples::names(); }

void Scan::setView(SceneView *v)
{
    if (v == m_view) return;
    m_view = v;
    emit viewChanged();
    refresh();
}

void Scan::start(const QString &text, std::function<std::shared_ptr<Done>(const Progress &)> work)
{
    if (busy()) return;
    m_busyText = text;
    m_progress = 0;
    emit busyChanged();
    const int job = ++m_job;
    QPointer<Scan> self(this);
    QThreadPool::globalInstance()->start([self, job, work = std::move(work)] {
        const Progress progress = [self, job](double f, const QString &step) {
            QMetaObject::invokeMethod(self.data(), [self, job, f, step] {
                if (!self || self->m_job != job) return;
                self->m_progress = f;
                self->m_busyText = step;
                emit self->busyChanged();
            }, Qt::QueuedConnection);
        };
        auto done = work(progress);
        QMetaObject::invokeMethod(self.data(), [self, job, done] {
            if (self && self->m_job == job) self->finished(done);
        }, Qt::QueuedConnection);
    });
}

void Scan::finished(std::shared_ptr<Done> d)
{
    m_busyText.clear();
    emit busyChanged();
    switch (d->kind) {
    case Done::Loaded:
        m_sample = d->sample;
        loadedCloud(std::move(d->cloud), d->name, d->info);
        break;
    case Done::Cleaned:
        m_removed += d->removed;
        m_cloud = std::move(d->cloud);
        m_spacing = m_cloud.spacing();
        emit toast(tr("Cleaned: %1 points fewer").arg(group(d->removed)));
        refresh();
        break;
    case Done::Normals:
        m_cloud = std::move(d->cloud);
        refresh();
        break;
    case Done::Meshed:
        m_cloud = std::move(d->cloud);
        m_mesh = std::move(d->mesh);
        m_meshSecs = d->secs;
        m_show = 1;
        emit settingsChanged();
        refresh();
        break;
    case Done::Failed:
        emit toast(d->error);
        break;
    }
}

void Scan::loadSample(int which, bool thenMesh)
{
    m_thenMesh = thenMesh;
    which = std::clamp(which, 0, int(Samples::names().size()) - 1);
    const QString name = Samples::names()[which];
    start(tr("Making the sample"), [which, name](const Progress &) {
        auto d = std::make_shared<Done>();
        d->kind = Done::Loaded;
        d->cloud = Samples::make(which);
        d->name = name;
        d->sample = which;
        d->info = tr("Sample · %1 points with colours, some noise and strays").arg(group(d->cloud.size()));
        return d;
    });
}

void Scan::openFile(const QUrl &url, bool thenMesh)
{
    if (url.isEmpty()) return;
    m_thenMesh = thenMesh;
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    // A content:// address names the file after its last part, percent-encoded.
    QString name = QUrl::fromPercentEncoding(url.fileName().toUtf8());
    name = name.mid(std::max(name.lastIndexOf(QLatin1Char('/')), name.lastIndexOf(QLatin1Char(':'))) + 1);
    start(tr("Reading %1").arg(name), [path, name](const Progress &) {
        auto d = std::make_shared<Done>();
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) {
            d->error = tr("Couldn't open %1: %2").arg(name, f.errorString());
            return d;
        }
        const QByteArray bytes = f.readAll();
        QString error;
        if (!FileIO::load(bytes, name, d->cloud, &error)) {
            d->error = tr("Couldn't read %1: %2").arg(name, error);
            return d;
        }
        d->kind = Done::Loaded;
        d->name = QFileInfo(name).completeBaseName();
        d->info = tr("%1 · %2 points%3").arg(QFileInfo(name).suffix().toUpper(), group(d->cloud.size()),
                                             d->cloud.coloured() ? tr(" with colours") : QString());
        return d;
    });
}

void Scan::loadedCloud(Cloud cloud, const QString &name, const QString &info)
{
    m_spacing = cloud.spacing();
    m_original = cloud;
    m_cloud = std::move(cloud);
    m_removed = 0;
    m_mesh = {};
    m_sourceName = name;
    m_sourceInfo = info;
    // Wide and flat clouds start on the terrain method.
    const V3 s = m_cloud.bounds().size();
    m_method = s[2] < 0.25f * std::max(s[0], s[1]) ? 1 : 0;
    m_show = 0;
    if (m_colorMode == 2) m_colorMode = 0;
    emit settingsChanged();
    emit loaded();
    refresh();
    if (m_view) m_view->lookFrom(-55, 28);
    if (std::exchange(m_thenMesh, false))
        buildMesh();
}

void Scan::clean()
{
    if (m_cloud.empty()) return;
    const Cloud c = m_cloud;
    const float size = float(m_voxel) * m_spacing;
    const size_t k = size_t(std::max(2, m_outlierK));
    const float sd = float(m_outlierSd);
    start(tr("Cleaning"), [c, size, k, sd](const Progress &p) {
        auto d = std::make_shared<Done>();
        d->kind = Done::Cleaned;
        p(0.1, tr("Thinning"));
        const Cloud thin = Process::thin(c, size);
        p(0.4, tr("Finding stray points"));
        d->cloud = Process::dropOutliers(thin, k, sd);
        d->removed = c.size() - d->cloud.size();
        return d;
    });
}

void Scan::resetCloud()
{
    if (busy()) return;
    m_cloud = m_original;
    m_spacing = m_cloud.spacing();
    m_removed = 0;
    refresh();
}

void Scan::buildMesh()
{
    if (m_cloud.empty()) return;
    const Cloud c0 = m_cloud;
    const bool terrain = m_method == 1;
    const int res = m_resolution, passes = m_smoothing;
    start(tr("Building the mesh"), [c0, terrain, res, passes](const Progress &p) {
        auto d = std::make_shared<Done>();
        QElapsedTimer t;
        t.start();
        Cloud c = c0;
        Mesh m;
        if (terrain) {
            p(0.3, tr("Gridding the ground"));
            m = Process::terrain(c, res);
        } else {
            if (!c.hasNormals()) {
                p(0.05, tr("Estimating normals"));
                Process::normals(c, 12, p);
            }
            m = Process::surface(c, res, p);
        }
        p(0.9, tr("Smoothing"));
        Process::smooth(m, passes);
        if (m.empty()) {
            d->error = tr("No surface came out: try more detail, or the other method.");
            return d;
        }
        d->kind = Done::Meshed;
        d->cloud = std::move(c);
        d->mesh = std::move(m);
        d->secs = t.elapsed() / 1000.0;
        return d;
    });
}

void Scan::setPointScale(double v)
{
    v = std::clamp(v, 0.2, 4.0);
    if (qFuzzyCompare(v, m_pointScale)) return;
    m_pointScale = v;
    emit settingsChanged();
    refresh();
}

void Scan::setColorMode(int v)
{
    v = std::clamp(v, 0, 3);
    if (v == m_colorMode) return;
    m_colorMode = v;
    emit settingsChanged();
    // Colouring by normal needs normals: work them out first.
    if (v == 2 && !m_cloud.empty() && !m_cloud.hasNormals()) {
        const Cloud c0 = m_cloud;
        start(tr("Estimating normals"), [c0](const Progress &p) {
            auto d = std::make_shared<Done>();
            d->kind = Done::Normals;
            d->cloud = c0;
            Process::normals(d->cloud, 12, p);
            return d;
        });
        return;
    }
    refresh();
}

void Scan::setShow(int v)
{
    v = std::clamp(v, 0, 2);
    if (v == m_show) return;
    m_show = v;
    emit settingsChanged();
    refresh();
}

void Scan::look(int side)
{
    if (!m_view) return;
    switch (side) {
    case 1: m_view->lookFrom(0, 89.9); break;
    case 2: m_view->lookFrom(0, 4); break;
    case 3: m_view->lookFrom(90, 4); break;
    case 4: m_view->lookFrom(-55, 28); break;
    default: m_view->fit(); break;
    }
}

void Scan::refresh()
{
    updateStats();
    if (!m_view) return;
    auto s = std::make_shared<Scene>();
    s->revision = ++m_revision;
    const Cloud &c = m_cloud;
    const Bounds b = c.bounds();
    s->low = {b.min[0], b.min[1], b.min[2]};
    s->high = {b.max[0], b.max[1], b.max[2]};
    const float h = std::max(b.max[2] - b.min[2], 1e-9f);
    s->points.reserve(c.size() * 4);
    for (size_t i = 0; i < c.size(); ++i) {
        Rgba col;
        if (m_colorMode == 0 && c.coloured()) col = c.col[i];
        else if (m_colorMode <= 1 || (m_colorMode == 2 && !c.hasNormals())) col = heightColour((c.pos[i][2] - b.min[2]) / h);
        else if (m_colorMode == 2) col = {quint8(std::abs(c.nrm[i][0]) * 220 + 30), quint8(std::abs(c.nrm[i][1]) * 220 + 30), quint8(std::abs(c.nrm[i][2]) * 220 + 30), 255};
        else col = {148, 226, 213, 255};
        s->points.insert(s->points.end(), {c.pos[i][0], c.pos[i][1], c.pos[i][2], packColour(col)});
    }
    s->radius = m_spacing * float(m_pointScale) * 0.6f;
    const Mesh &m = m_mesh;
    s->mesh.reserve(m.pos.size() * 7);
    for (size_t i = 0; i < m.pos.size(); ++i)
        s->mesh.insert(s->mesh.end(), {m.pos[i][0], m.pos[i][1], m.pos[i][2], m.nrm[i][0], m.nrm[i][1], m.nrm[i][2],
                                       packColour(i < m.col.size() ? m.col[i] : Rgba{200, 200, 200, 255})});
    s->triangles = m.idx;
    s->showMesh = hasMesh() && m_show != 0;
    s->showPoints = m_show != 1 || !hasMesh();
    // A floor grid under the cloud, a little wider than it.
    if (!c.empty()) {
        const float span = std::max(b.max[0] - b.min[0], b.max[1] - b.min[1]) * 0.6f;
        const V3 mid = b.center();
        const float z = b.min[2];
        const float colour = packColour({40, 48, 62, 255});
        for (int k = 0; k <= 10; ++k) {
            const float t = -span + 2 * span * k / 10;
            for (const V3 &p : {V3{mid[0] + t, mid[1] - span, z}, V3{mid[0] + t, mid[1] + span, z}, V3{mid[0] - span, mid[1] + t, z}, V3{mid[0] + span, mid[1] + t, z}})
                s->lines.insert(s->lines.end(), {p[0], p[1], p[2], 0, 0, 0, colour});
        }
    }
    m_view->setScene(std::move(s));
}

void Scan::updateStats()
{
    const Cloud &c = m_cloud;
    const V3 sz = c.bounds().size();
    const QString size = QStringLiteral("%1 × %2 × %3").arg(sig(sz[0]), sig(sz[1]), sig(sz[2]));
    m_cloudStats.clear();
    m_meshStats.clear();
    m_warning.clear();
    if (!c.empty()) {
        m_cloudStats << reading(tr("Points"), group(c.size())) << reading(tr("Loaded"), group(m_original.size()));
        if (m_original.size() != c.size()) m_cloudStats << reading(tr("Removed by cleaning"), group(m_removed));
        m_cloudStats << reading(tr("Size"), size) << reading(tr("Spacing (typical)"), sig(m_spacing))
                     << reading(tr("Colours"), c.coloured() ? tr("from the file") : tr("none"))
                     << reading(tr("Normals"), c.hasNormals() ? tr("estimated") : tr("not yet"));
    }
    if (hasMesh()) {
        const bool closed = Process::watertight(m_mesh);
        const auto [area, volume] = Process::areaVolume(m_mesh);
        m_meshStats << reading(tr("Triangles"), group(m_mesh.idx.size() / 3)) << reading(tr("Vertices"), group(m_mesh.pos.size()))
                    << reading(tr("Watertight"), closed ? tr("yes") : tr("no"), {}, !closed && m_method == 0)
                    << reading(tr("Surface area"), sig(area), tr("units²"));
        if (closed) m_meshStats << reading(tr("Volume"), sig(volume), tr("units³"));
        m_meshStats << reading(tr("Built in"), QString::number(m_meshSecs, 'f', 2), tr("s"));
        if (!closed && m_method == 0)
            m_warning = tr("The surface has openings where the scan has gaps or is thin. More detail, or cleaning first, can close them; a 3D printer needs it closed.");
    }
    if (c.size() > 5000000)
        m_warning = tr("A very big cloud: thinning it first (Clean, with “one point per” above 0) makes everything faster.");
    m_summary = c.empty() ? QString()
                : hasMesh() ? tr("%1 points · %2 triangles · %3").arg(group(c.size()), group(m_mesh.idx.size() / 3), size)
                            : tr("%1 points · %2").arg(group(c.size()), size);
    emit statsChanged();
}

QString Scan::suggestedName(int kind) const
{
    QString stem = m_sourceName.toLower();
    stem.replace(QLatin1Char(' '), QLatin1Char('-')).remove(QLatin1Char('(')).remove(QLatin1Char(')')).replace(QLatin1Char('/'), QLatin1Char('-'));
    if (stem.isEmpty()) stem = QStringLiteral("scan");
    static const char *ext[4] = {"stl", "obj", "ply", "ply"};
    return stem + (kind == 3 ? QStringLiteral("-points.") : QStringLiteral("-mesh.")) + QLatin1String(ext[std::clamp(kind, 0, 3)]);
}

void Scan::save(int kind, const QUrl &file)
{
    if (file.isEmpty()) return;
    QByteArray bytes;
    if (kind == 3) bytes = FileIO::ply(m_cloud);
    else if (m_mesh.empty()) return;
    else bytes = kind == 0 ? FileIO::stl(m_mesh) : kind == 1 ? FileIO::obj(m_mesh) : FileIO::ply(m_mesh);
    QFile f(file.isLocalFile() ? file.toLocalFile() : file.toString());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate) || f.write(bytes) != bytes.size()) {
        emit toast(tr("Couldn't save it: %1").arg(f.errorString()));
        return;
    }
    emit toast(tr("Saved %1").arg(QUrl::fromPercentEncoding(file.fileName().toUtf8()).section(QLatin1Char('/'), -1).section(QLatin1Char(':'), -1)));
}
