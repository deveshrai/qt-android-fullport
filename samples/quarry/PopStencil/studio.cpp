#include "studio.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPainter>
#include <QPointer>
#include <QStandardPaths>
#include <QThreadPool>

namespace {

const char ModelUrl[] = "https://github.com/danielgatis/rembg/releases/download/v0.0.0/u2netp.onnx";
const char ModelSha256[] = "309c8469258dda742793dce0ebea8e6dd393174f89934733ecc8b14c76f4ddd8";
const int MaxSide = 1600;   // pictures are worked on at most this big
const double Margin = 18;   // around a stencil, for its registration marks
const QRgb Paper = 0xf3efe6;

Studio *s_instance = nullptr;

QString modelPath()
{
    const QString env = qEnvironmentVariable("POP_STENCIL_MODEL");
    if (!env.isEmpty())
        return env;
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/u2netp.onnx");
}

// Run on the thread pool, then hand the result back to the object's thread.
template <typename Work, typename Done>
void inBackground(QObject *owner, Work work, Done done)
{
    QPointer<QObject> guard(owner);
    QThreadPool::globalInstance()->start([guard, work = std::move(work), done = std::move(done)]() mutable {
        auto result = work();
        if (QObject *o = guard.data())
            QMetaObject::invokeMethod(o, [result = std::move(result), done = std::move(done)]() mutable { done(std::move(result)); },
                                      Qt::QueuedConnection);
    });
}

} // namespace

Studio::Studio(QObject *parent) : QObject(parent), m_net(new QNetworkAccessManager(this))
{
    s_instance = this;
    m_modelStatus = tr("Subject finder: downloads on first use (4.6 MB)");
    loadModel();
}

Studio::~Studio()
{
    if (s_instance == this)
        s_instance = nullptr;
}

Studio *Studio::instance() { return s_instance; }

QVariantList Studio::palettes() const
{
    QVariantList r;
    for (const Pop::Palette &p : Pop::Palettes) {
        QVariantList tones;
        for (QRgb t : p.tones)
            tones << QColor(t);
        r << QVariantMap{{QStringLiteral("name"), QString::fromLatin1(p.name)},
                         {QStringLiteral("background"), QColor(p.background)},
                         {QStringLiteral("tones"), tones}};
    }
    return r;
}

double Studio::aspect() const
{
    if (m_made && m_made->levels.height > 0)
        return double(m_made->levels.width) / m_made->levels.height;
    return 1;
}

double Studio::stencilAspect() const
{
    if (!m_made)
        return 1;
    return (m_made->levels.width + Margin * 4) / (m_made->levels.height + Margin * 4);
}

QString Studio::suggestedName() const
{
    const QString stem = QFileInfo(m_fileName).completeBaseName();
    return (stem.isEmpty() ? QStringLiteral("pop") : stem) + (m_grid ? QStringLiteral("-grid.svg") : QStringLiteral("-pop.svg"));
}

Pop::Settings Studio::settings() const
{
    Pop::Settings s;
    s.tones = m_tones;
    s.sensitivity = m_sensitivity;
    s.wholePicture = !m_cutOut || !m_picture || !m_picture->found;
    s.smoothing = int(std::clamp(std::lround(m_detail), 0L, 6L));
    return s;
}

void Studio::setBusy(const QString &text)
{
    if (m_busyText == text)
        return;
    m_busyText = text;
    emit busyChanged();
}

void Studio::touch()
{
    ++m_revision;
    emit revisionChanged();
}

// ---- Settings ----

void Studio::setPalette(int v)
{
    v = std::clamp(v, 0, 5);
    if (v == m_palette) return;
    m_palette = v;
    emit settingsChanged();
    updateInfo();
    touch();
}

void Studio::setTones(int v)
{
    v = std::clamp(v, 2, 5);
    if (v == m_tones) return;
    m_tones = v;
    emit settingsChanged();
    remake();
}

void Studio::setCutOut(bool v)
{
    if (v == m_cutOut) return;
    m_cutOut = v;
    emit settingsChanged();
    remake();
    touch();
}

void Studio::setSensitivity(double v)
{
    v = std::clamp(v, 0.02, 0.98);
    if (qFuzzyCompare(v, m_sensitivity)) return;
    m_sensitivity = v;
    emit settingsChanged();
    remake();
    if (m_view == 1)
        touch();
}

void Studio::setDetail(double v)
{
    v = std::clamp(v, 0.0, 6.0);
    if (qFuzzyCompare(v + 1, m_detail + 1)) return;
    const bool changes = std::lround(v) != std::lround(m_detail);
    m_detail = v;
    emit settingsChanged();
    if (changes)
        remake();
}

void Studio::setGrid(bool v)
{
    if (v == m_grid) return;
    m_grid = v;
    emit settingsChanged();
    emit pictureChanged(); // the suggested file name
    updateInfo();
    touch();
}

void Studio::setView(int v)
{
    v = std::clamp(v, 0, 3);
    if (v == m_view) return;
    m_view = v;
    emit settingsChanged();
}

// ---- The subject finder ----

void Studio::loadModel()
{
    const QString path = modelPath();
    if (m_segmenter || m_loadingModel || !QFileInfo::exists(path))
        return;
    m_loadingModel = true;
    inBackground(this, [path] {
        auto s = std::make_shared<Segmenter>();
        QString error;
        if (!s->load(path, &error))
            s.reset();
        return std::make_pair(s, error);
    }, [this](std::pair<std::shared_ptr<Segmenter>, QString> r) {
        m_loadingModel = false;
        m_segmenter = r.first;
        m_modelStatus = m_segmenter ? tr("Subject finder: U²-Net-p, on this device")
                                    : tr("Subject finder unavailable: %1").arg(r.second);
        m_modelFailed = !m_segmenter;
        emit modelChanged();
        if (m_segmenter && m_picture && !m_picture->found)
            findSubject();
    });
}

void Studio::downloadModel()
{
    if (m_download || m_segmenter || m_loadingModel || m_modelFailed)
        return;
    QNetworkRequest request{QUrl(QString::fromLatin1(ModelUrl))};
    m_download = m_net->get(request);
    m_modelStatus = tr("Downloading the subject finder…");
    emit modelChanged();
    connect(m_download, &QNetworkReply::downloadProgress, this, [this](qint64 got, qint64 total) {
        if (total > 0) {
            m_modelStatus = tr("Downloading the subject finder… %1%").arg(got * 100 / total);
            emit modelChanged();
        }
    });
    connect(m_download, &QNetworkReply::finished, this, [this] {
        QNetworkReply *reply = m_download;
        m_download = nullptr;
        reply->deleteLater();
        const QByteArray bytes = reply->readAll();
        QString problem;
        if (reply->error() != QNetworkReply::NoError)
            problem = reply->errorString();
        else if (QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex() != ModelSha256)
            problem = tr("the download didn't match its checksum");
        else {
            const QString path = modelPath();
            QDir().mkpath(QFileInfo(path).absolutePath());
            QFile f(path + QStringLiteral(".part"));
            if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size())
                problem = f.errorString();
            f.close();
            QFile::remove(path);
            if (problem.isEmpty() && !QFile::rename(f.fileName(), path))
                problem = tr("couldn't save it");
        }
        if (!problem.isEmpty()) {
            m_modelFailed = true;
            m_modelStatus = tr("Subject finder unavailable (%1): the whole picture is used").arg(problem);
            emit modelChanged();
            return;
        }
        loadModel();
    });
}

void Studio::findSubject()
{
    if (!m_picture || !m_segmenter)
        return;
    const int id = m_opening;
    const auto picture = m_picture;
    const auto segmenter = m_segmenter;
    setBusy(tr("Finding the subject…"));
    inBackground(this, [this, picture, segmenter] {
        QMutexLocker lock(&m_modelLock);
        QString error;
        return segmenter->mask(picture->image, &error);
    }, [this, id, picture](QImage mask) {
        setBusy({});
        if (id != m_opening || mask.isNull())
            return;
        auto p = std::make_shared<Picture>(*picture);
        p->mask = mask;
        p->found = true;
        {
            QMutexLocker lock(&m_lock);
            m_picture = p;
        }
        m_sensitivity = Pop::autoSensitivity(mask);
        emit settingsChanged();
        remake();
        touch();
    });
}

// ---- Pictures ----

void Studio::open(const QUrl &url)
{
    if (url.isEmpty())
        return;
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    // A content:// address names the file after its last part, percent-encoded.
    QString name = QUrl::fromPercentEncoding(url.fileName().toUtf8());
    name = name.mid(std::max(name.lastIndexOf(QLatin1Char('/')), name.lastIndexOf(QLatin1Char(':'))) + 1);
    openFile(path, name);
}

void Studio::openSample()
{
    openFile(QStringLiteral(":/qt/qml/PopStencil/sample/flower.jpg"), QStringLiteral("flower.jpg"));
}

void Studio::openFile(const QString &path, const QString &name)
{
    const int id = ++m_opening;
    setBusy(tr("Opening %1…").arg(name));
    const auto segmenter = m_segmenter;
    inBackground(this, [this, path, segmenter] {
        QImageReader reader(path);
        reader.setAutoTransform(true);
        QImage image = reader.read();
        std::pair<std::shared_ptr<Picture>, QString> r;
        if (image.isNull()) {
            r.second = reader.errorString();
            return r;
        }
        if (std::max(image.width(), image.height()) > MaxSide)
            image = image.scaled(MaxSide, MaxSide, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        auto p = std::make_shared<Picture>();
        p->image = image.convertToFormat(QImage::Format_RGB888);
        if (segmenter) {
            QMetaObject::invokeMethod(this, [this] { setBusy(tr("Finding the subject…")); }, Qt::QueuedConnection);
            QMutexLocker lock(&m_modelLock);
            QString error;
            p->mask = segmenter->mask(p->image, &error);
            p->found = !p->mask.isNull();
        }
        if (!p->found) {
            p->mask = QImage(p->image.size(), QImage::Format_Grayscale8);
            p->mask.fill(255);
        }
        r.first = p;
        return r;
    }, [this, id, name](std::pair<std::shared_ptr<Picture>, QString> r) {
        if (id != m_opening)
            return;
        setBusy({});
        if (!r.first) {
            emit message(tr("Couldn't open %1: %2").arg(name, r.second));
            return;
        }
        {
            QMutexLocker lock(&m_lock);
            m_picture = r.first;
            m_made.reset();
        }
        m_fileName = name;
        if (r.first->found) {
            m_sensitivity = Pop::autoSensitivity(r.first->mask);
            emit settingsChanged();
        }
        emit pictureChanged();
        remake();
        touch();
        if (!r.first->found) {
            if (m_segmenter) findSubject();
            else downloadModel();
        }
    });
}

void Studio::autoSensitivity()
{
    if (m_picture && m_picture->found)
        setSensitivity(Pop::autoSensitivity(m_picture->mask));
}

// ---- Pop art and stencils ----

void Studio::remake()
{
    if (!m_picture)
        return;
    if (m_making) {
        m_remakeAgain = true;
        return;
    }
    m_making = 1;
    const auto picture = m_picture;
    const Pop::Settings s = settings();
    inBackground(this, [picture, s] {
        auto made = std::make_shared<Made>();
        made->levels = Pop::posterize(picture->image, picture->mask, s);
        made->layers = Trace::trace(made->levels);
        return made;
    }, [this, picture](std::shared_ptr<Made> made) {
        m_making = 0;
        if (picture == m_picture) {
            QMutexLocker lock(&m_lock);
            m_made = made;
        }
        if (m_remakeAgain) {
            m_remakeAgain = false;
            remake();
        }
        updateInfo();
        touch();
    });
}

QString Studio::svg() const
{
    if (!m_made)
        return {};
    if (m_grid) {
        const Pop::Palette *four[4];
        for (int i = 0; i < 4; ++i)
            four[i] = &Pop::Palettes[(m_palette + i) % 6];
        return Trace::grid(m_made->levels, four, m_made->layers);
    }
    return Trace::picture(m_made->levels, Pop::Palettes[m_palette], m_made->layers, true);
}

void Studio::updateInfo()
{
    m_layerCards.clear();
    m_info.clear();
    if (m_made) {
        const QList<QColor> colors = Pop::toneColors(Pop::Palettes[m_palette], m_made->levels.tones);
        const qsizetype n = m_made->layers.size();
        int shapes = 0;
        for (qsizetype i = 0; i < n; ++i) {
            const Trace::Layer &l = m_made->layers[i];
            const QColor c = colors[l.tone - 1];
            const qsizetype k = l.shapes.size();
            shapes += int(k);
            m_layerCards << QVariantMap{
                {QStringLiteral("heading"), tr("Layer %1 of %2").arg(i + 1).arg(n)},
                {QStringLiteral("note"), tr("Spray %1 · %2").arg(c.name(), k == 1 ? tr("1 shape") : tr("%1 shapes").arg(k))},
                {QStringLiteral("paint"), c}};
        }
        m_info = tr("%1 layers · %2 shapes · %3 KB SVG").arg(n).arg(shapes).arg(svg().toUtf8().size() / 1024);
        // A subject that's tiny or in many pieces probably wasn't found well.
        if (m_cutOut && m_picture && m_picture->found) {
            const int cut = int(m_sensitivity * 255);
            qint64 inside = 0;
            const QImage &mask = m_picture->mask;
            for (int y = 0; y < mask.height(); ++y) {
                const uchar *line = mask.constScanLine(y);
                for (int x = 0; x < mask.width(); ++x)
                    inside += line[x] > cut;
            }
            const double share = double(inside) / std::max<qint64>(1, qint64(mask.width()) * mask.height());
            const qsizetype pieces = n ? m_made->layers.first().shapes.size() : 0;
            if ((share < 0.08 && pieces > 1) || pieces > 4)
                m_info = tr("The subject isn't clear in this picture: try turning off Cut out the subject");
        }
    }
    emit madeChanged();
}

bool Studio::exportSvg(const QUrl &file)
{
    if (!m_made || file.isEmpty())
        return false;
    QFile f(file.isLocalFile() ? file.toLocalFile() : file.toString());
    const QByteArray bytes = svg().toUtf8();
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate) || f.write(bytes) != bytes.size()) {
        emit message(tr("Couldn't save: %1").arg(f.errorString()));
        return false;
    }
    emit message(tr("Saved %1").arg(QFileInfo(file.fileName()).fileName()));
    return true;
}

bool Studio::exportStencils(const QUrl &folder)
{
    if (!m_made || folder.isEmpty())
        return false;
    const QString dir = folder.isLocalFile() ? folder.toLocalFile() : folder.toString();
    const QString stem = QFileInfo(m_fileName).completeBaseName().isEmpty() ? QStringLiteral("pop") : QFileInfo(m_fileName).completeBaseName();
    const QList<QColor> colors = Pop::toneColors(Pop::Palettes[m_palette], m_made->levels.tones);
    const qsizetype n = m_made->layers.size();
    for (qsizetype i = 0; i < n; ++i) {
        const Trace::Layer &l = m_made->layers[i];
        QFile f(dir + QStringLiteral("/%1-stencil-%2.svg").arg(stem).arg(i + 1));
        const QByteArray bytes = Trace::stencil(m_made->levels, l, colors[l.tone - 1], int(i), int(n)).toUtf8();
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate) || f.write(bytes) != bytes.size()) {
            emit message(tr("Couldn't save the stencils: %1").arg(f.errorString()));
            return false;
        }
    }
    emit message(n == 1 ? tr("Saved 1 stencil") : tr("Saved %1 stencils").arg(n));
    return true;
}

// ---- Previews ----

QImage Studio::render(const QString &id, QSize requested)
{
    std::shared_ptr<const Picture> picture;
    std::shared_ptr<const Made> made;
    {
        QMutexLocker lock(&m_lock);
        picture = m_picture;
        made = m_made;
    }
    const QStringList parts = id.split(QLatin1Char('/'));
    const QString kind = parts.value(0);
    auto fit = [&](QSize natural) {
        if (!requested.isValid() || requested.isEmpty())
            return 1.0;
        return std::min(double(requested.width()) / natural.width(), double(requested.height()) / natural.height());
    };
    if (kind == QLatin1String("original") || kind == QLatin1String("subject")) {
        if (!picture)
            return {};
        const double s = std::min(1.0, fit(picture->image.size()));
        const QSize size = (QSizeF(picture->image.size()) * s).toSize().expandedTo(QSize(1, 1));
        QImage img = picture->image.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        if (kind == QLatin1String("original"))
            return img;
        // The subject at full strength, the rest faint.
        const QImage mask = picture->mask.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const bool whole = !m_cutOut || !picture->found;
        const int cut = int(m_sensitivity * 255);
        QImage out = img.convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < out.height(); ++y) {
            QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));
            const uchar *m = mask.constScanLine(y);
            for (int x = 0; x < out.width(); ++x)
                if (!whole && m[x] <= cut)
                    line[x] = qRgba(qRed(line[x]) * 40 / 255, qGreen(line[x]) * 40 / 255, qBlue(line[x]) * 40 / 255, 40);
        }
        return out.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    }
    if (!made)
        return {};
    const int w = made->levels.width, h = made->levels.height;
    if (kind == QLatin1String("pop")) {
        const int cells = m_grid ? 2 : 1;
        const QSize natural(w * cells, h * cells);
        const double s = fit(natural);
        QImage img((QSizeF(natural) * s).toSize().expandedTo(QSize(1, 1)), QImage::Format_ARGB32_Premultiplied);
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing);
        p.scale(s, s);
        for (int i = 0; i < cells * cells; ++i) {
            const Pop::Palette &pal = Pop::Palettes[(m_palette + i) % 6];
            const QList<QColor> colors = Pop::toneColors(pal, made->levels.tones);
            p.save();
            p.translate(i % cells * w, i / cells * h);
            p.fillRect(QRectF(0, 0, w, h), QColor(pal.background));
            for (const Trace::Layer &l : made->layers)
                p.fillPath(l.path(), colors[l.tone - 1]);
            p.restore();
        }
        return img;
    }
    if (kind == QLatin1String("stencil")) {
        const int i = parts.value(1).toInt();
        if (i < 0 || i >= made->layers.size())
            return {};
        const QSizeF natural(w + Margin * 4, h + Margin * 4);
        const double s = fit(natural.toSize());
        QImage img((natural * s).toSize().expandedTo(QSize(1, 1)), QImage::Format_ARGB32_Premultiplied);
        img.fill(QColor(Paper));
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing);
        p.scale(s, s);
        p.translate(Margin * 2, Margin * 2);
        p.fillPath(made->layers[i].path(), Qt::black);
        p.setPen(QPen(Qt::black, 1.5));
        p.setBrush(Qt::NoBrush);
        for (QPointF c : {QPointF(-Margin, -Margin), QPointF(w + Margin, -Margin), QPointF(-Margin, h + Margin), QPointF(w + Margin, h + Margin)}) {
            p.drawEllipse(c, 6, 6);
            p.drawLine(c - QPointF(10, 0), c + QPointF(10, 0));
            p.drawLine(c - QPointF(0, 10), c + QPointF(0, 10));
        }
        return img;
    }
    return {};
}

QImage PopImages::requestImage(const QString &id, QSize *size, const QSize &requested)
{
    QImage img = Studio::instance() ? Studio::instance()->render(id, requested) : QImage();
    if (img.isNull()) {
        img = QImage(1, 1, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
    }
    if (size)
        *size = img.size();
    return img;
}
