#include "radarpage.h"

#include "kit.h"
#include "service.h"

#include <QDateTime>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPainter>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include <QWheelEvent>

#include <cmath>

using kit::em;

static const int kTile = 256;

RadarMap::RadarMap(Service *service, QWidget *parent)
    : QWidget(parent), m_service(service)
{
    connect(service, &Service::placeChanged, this, QOverload<>::of(&QWidget::update));
}

void RadarMap::setFrame(const QString &baseUrl)
{
    m_frame = baseUrl;
    update();
}

void RadarMap::zoomBy(int step)
{
    m_zoom = qBound(3, m_zoom + step, 10);
    update();
}

void RadarMap::wheelEvent(QWheelEvent *event)
{
    m_wheel += event->angleDelta().y(); // a touchpad sends many small ones
    if (qAbs(m_wheel) >= 120) {
        zoomBy(m_wheel > 0 ? 1 : -1);
        m_wheel = 0;
    }
    event->accept();
}

const QPixmap *RadarMap::tile(const QString &url)
{
    const auto known = m_tiles.constFind(url);
    if (known != m_tiles.constEnd())
        return &*known;
    if (!m_loading.contains(url)) {
        m_loading.insert(url);
        QNetworkRequest request{QUrl(url)};
        request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::PreferCache);
        QNetworkReply *reply = m_service->network()->get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply, url] {
            reply->deleteLater();
            QPixmap pixmap;
            pixmap.loadFromData(reply->readAll());
            if (m_tiles.size() > 1200) // enough for a few places and zooms
                m_tiles.clear();
            m_tiles.insert(url, pixmap); // an empty one for one that failed: not asked for again
            m_loading.remove(url);
            update();
        });
    }
    return nullptr;
}

void RadarMap::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), kit::colors().window);
    const Place place = m_service->place();
    if (place.id.isEmpty())
        return;
    // The place sits in the middle: where it is, counted in tiles (Web Mercator).
    const int n = 1 << m_zoom;
    const double r = place.lat * M_PI / 180;
    const double cx = (place.lon + 180) / 360 * n, cy = (1 - std::log(std::tan(r) + 1 / std::cos(r)) / M_PI) / 2 * n;
    const int across = width() / 2 / kTile + 1, down = height() / 2 / kTile + 1;
    auto each = [&](auto visit) {
        for (int y = int(cy) - down; y <= int(cy) + down; ++y)
            for (int x = int(cx) - across; x <= int(cx) + across; ++x)
                if (y >= 0 && y < n)
                    visit(QRectF(width() / 2.0 + (x - cx) * kTile, height() / 2.0 + (y - cy) * kTile, kTile, kTile).toAlignedRect(),
                          QStringLiteral("/%1/%2/%3").arg(m_zoom).arg(((x % n) + n) % n).arg(y));
    };
    each([&](const QRect &at, const QString &xyz) {
        if (const QPixmap *map = tile(QStringLiteral("https://tile.openstreetmap.org") + xyz + QStringLiteral(".png")))
            p.drawPixmap(at.topLeft(), *map);
    });
    QColor dark = kit::colors().window;
    dark.setAlphaF(0.55f);
    p.fillRect(rect(), dark);
    p.setOpacity(0.85);
    const QString options = QStringLiteral("/2/1_1.png"); // colors, smoothed, snow
    if (!m_frame.isEmpty())
        each([&](const QRect &at, const QString &xyz) {
            if (const QPixmap *rain = tile(m_frame + xyz + options))
                p.drawPixmap(at.topLeft(), *rain);
        });
    p.setOpacity(1);
    // The other moments, so that playing them doesn't flicker.
    for (const QString &frame : std::as_const(m_all))
        each([&](const QRect &, const QString &xyz) { tile(frame + xyz + options); });

    p.setPen(QPen(Qt::white, 2));
    p.setBrush(kit::colors().accent);
    p.drawEllipse(QPointF(width() / 2.0, height() / 2.0), em(0.4), em(0.4));
    p.setPen(QColor(0xcb, 0xd5, 0xe1));
    p.setFont(kit::font(0.75));
    p.drawText(rect().adjusted(4, 4, -4, -4), Qt::AlignRight | Qt::AlignBottom, QStringLiteral("© OpenStreetMap contributors · RainViewer"));
}

RadarPage::RadarPage(Service *service, QWidget *parent)
    : QWidget(parent), m_service(service), m_map(new RadarMap(service, this)), m_timer(new QTimer(this))
{
    auto bar = new Card;
    bar->setParent(this);
    bar->setFill(QColor(10, 18, 33, 217), Qt::transparent, 0);
    m_bar = bar;
    bar->body()->setContentsMargins(em(0.5), em(0.5), em(0.5), em(0.5));
    auto row = new QHBoxLayout;
    row->setSpacing(em(0.5));
    m_play = new QPushButton(tr("Pause"));
    m_slider = new QSlider(Qt::Horizontal);
    m_slider->setMinimumHeight(em(1.8));
    m_clock = kit::label({}, Qt::white);
    m_clock->setMinimumWidth(m_clock->fontMetrics().horizontalAdvance(QStringLiteral("00:00")));
    auto out = new QPushButton(QStringLiteral("−")), in = new QPushButton(QStringLiteral("+"));
    out->setToolTip(tr("Zoom out"));
    in->setToolTip(tr("Zoom in"));
    for (auto w : std::initializer_list<QWidget *>{m_play, m_slider, m_clock, out, in})
        row->addWidget(w, w == m_slider ? 1 : 0);
    bar->body()->addLayout(row);

    m_timer->setInterval(600);
    connect(m_timer, &QTimer::timeout, this, [this] { showFrame((m_slider->value() + 1) % qMax(1, int(m_frames.size()))); });
    connect(m_play, &QPushButton::clicked, this, [this] { play(!m_timer->isActive()); });
    connect(m_slider, &QSlider::sliderPressed, this, [this] { play(false); });
    connect(m_slider, &QSlider::valueChanged, this, &RadarPage::showFrame);
    connect(out, &QPushButton::clicked, this, [this] { m_map->zoomBy(-1); });
    connect(in, &QPushButton::clicked, this, [this] { m_map->zoomBy(1); });
}

void RadarPage::play(bool on)
{
    if (on && m_frames.size() > 1)
        m_timer->start();
    else
        m_timer->stop();
    m_play->setText(m_timer->isActive() ? tr("Pause") : tr("Play"));
}

void RadarPage::load()
{
    m_service->get(QStringLiteral("https://api.rainviewer.com/public/weather-maps.json"), this, [this](const QJsonDocument &json, const QString &error) {
        if (!error.isEmpty()) {
            m_clock->setText(error);
            return;
        }
        m_frames.clear();
        QStringList urls;
        for (const QJsonValue &f : json[QLatin1String("radar")][QLatin1String("past")].toArray()) {
            m_frames.append({f[QLatin1String("time")].toInteger(), json[QLatin1String("host")].toString() + f[QLatin1String("path")].toString() + QStringLiteral("/256")});
            urls << m_frames.last().url;
        }
        m_map->preload(urls);
        m_slider->setRange(0, qMax(0, int(m_frames.size()) - 1));
        showFrame(int(m_frames.size()) - 1);
        play(isVisible());
    });
}

void RadarPage::showFrame(int index)
{
    if (index < 0 || index >= m_frames.size())
        return;
    const QSignalBlocker quiet(m_slider);
    m_slider->setValue(index);
    m_clock->setText(QDateTime::fromSecsSinceEpoch(m_frames.at(index).time).toString(QStringLiteral("HH:mm")));
    m_map->setFrame(m_frames.at(index).url);
}

void RadarPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_frames.isEmpty())
        load();
    else
        play(true);
}

void RadarPage::hideEvent(QHideEvent *event)
{
    play(false);
    QWidget::hideEvent(event);
}

void RadarPage::resizeEvent(QResizeEvent *)
{
    m_map->setGeometry(rect());
    m_bar->setGeometry(em(), em(), width() - 2 * em(), m_bar->sizeHint().height());
}
