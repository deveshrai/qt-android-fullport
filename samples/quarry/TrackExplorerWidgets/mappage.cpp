#include "mappage.h"
#include "ui_mappage.h"

#include "kit.h"
#include "library.h"

#include <QFileDialog>
#include <QPainter>
#include <QRegularExpression>

using kit::em;

namespace {

class ZoneBar : public QWidget // a share of the time, in its color
{
public:
    ZoneBar(double share, const QColor &color) : m_share(share), m_color(color) { setFixedHeight(em(0.7)); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(kit::colors().alternate);
        p.drawRoundedRect(rect(), 3, 3);
        p.setBrush(m_color);
        p.drawRoundedRect(QRectF(0, 0, width() * m_share, height()), 3, 3);
    }

private:
    double m_share;
    QColor m_color;
};

} // namespace

MapPage::MapPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MapPage)
{
    ui->setupUi(this);
    ui->pageColumn->setContentsMargins(em(), em(), em(), em());
    ui->halves->setContentsMargins(0, 0, 0, 0);
    ui->halves->setSpacing(em());
    ui->halves->setStretch(0, 3);
    ui->halves->setStretch(1, 2);
    ui->left->setStretch(1, 1);
    ui->head->setStretch(0, 1);
    ui->names->setSpacing(0);
    ui->empty->setAlignment(Qt::AlignCenter);
    ui->name->setFont(kit::font(1.5, QFont::Bold));
    kit::setInk(ui->when, kit::colors().muted);
    kit::setInk(ui->empty, kit::colors().muted);
    ui->map->setMinimumHeight(em(13));
    ui->numbers->setAutoFillBackground(false);
    ui->numbersColumn->setContentsMargins(0, 0, em(0.4), 0);
    ui->numbersColumn->setAlignment(Qt::AlignTop);
    kit::fingerScroll(ui->numbersArea);
    for (Card *c : ui->tiles->parentWidget()->findChildren<Card *>()) {
        c->layout()->setContentsMargins(em(0.5), em(0.35), em(0.5), em(0.35));
        c->layout()->setSpacing(0);
        const QList<ElideLabel *> labels = c->findChildren<ElideLabel *>();
        for (ElideLabel *l : labels)
            l->setFont(l->objectName().endsWith(QLatin1String("Label")) ? kit::font(0.85) : kit::font(1, QFont::Bold));
        kit::setInk(labels.first(), kit::colors().muted);
    }
    for (int c = 0; c < 3; ++c)
        ui->tiles->setColumnStretch(c, 1);
    for (QLabel *l : {ui->splitsTitle, ui->zonesTitle})
        l->setFont(kit::font(1, QFont::Bold));
    for (QWidget *w : {ui->splits, ui->zones}) {
        auto grid = new QGridLayout(w);
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setHorizontalSpacing(em(0.8));
        grid->setVerticalSpacing(em(0.3));
    }

    // The map's own buttons, over its corner.
    auto column = new QVBoxLayout(ui->map);
    column->setAlignment(Qt::AlignTop | Qt::AlignRight);
    for (const auto &[text, tip] : {std::pair{QStringLiteral("+"), tr("Zoom in")}, {QStringLiteral("−"), tr("Zoom out")}, {QStringLiteral("⤢"), tr("The whole track")}}) {
        auto b = new QPushButton(text);
        b->setToolTip(tip);
        b->setFixedSize(em(2.3), em(2));
        b->setStyleSheet(QStringLiteral("padding: 0;"));
        column->addWidget(b);
        connect(b, &QPushButton::clicked, this, [this, text = text] {
            if (text == u"⤢")
                ui->map->fit();
            else
                ui->map->zoomBy(text == u"+" ? 1 : -1);
        });
    }
}

MapPage::~MapPage()
{
    delete ui;
}

void MapPage::setLibrary(Library *library)
{
    m_library = library;
    ui->profile->setLibrary(library);
    connect(ui->profile, &ProfileView::moved, this, &MapPage::markerMoved);
    connect(ui->colorBy, &QComboBox::activated, this, &MapPage::colorTrack);
    connect(ui->exportGpx, &QPushButton::clicked, this, [this] {
        static const QRegularExpression odd(QStringLiteral("[^A-Za-z0-9]+"));
        const QString name = QString(ui->name->text()).replace(odd, QStringLiteral("-")) + QStringLiteral(".gpx");
        const QUrl file = QFileDialog::getSaveFileUrl(window(), tr("Export GPX"), QUrl(name), tr("GPX (*.gpx)"));
        if (!file.isEmpty())
            m_library->exportGpx(m_library->current(), file);
    });
    connect(ui->remove, &QPushButton::clicked, this, [this] {
        m_sure = !m_sure;
        ui->remove->setText(m_sure ? tr("Press again to delete") : tr("Delete"));
        if (!m_sure)
            m_library->remove(m_library->current());
    });
    connect(library, &Library::currentChanged, this, &MapPage::refresh);
    connect(library, &Library::currentChanged, this, &MapPage::colorTrack);
    connect(library, &Library::settingsChanged, this, &MapPage::refresh);
    refresh();
}

void MapPage::colorTrack()
{
    static const char *const by[] = {"speed", "hr", "ele", "plain"};
    const int i = ui->colorBy->currentIndex();
    ui->map->setColored(i != 3);
    ui->map->setTrack(m_library->current() >= 0 ? m_library->mapTrack(QLatin1String(by[i])) : QVariantList());
}

void MapPage::setMarker(int point)
{
    ui->map->setMarker(point);
    ui->profile->setMarker(point);
}

void MapPage::refresh()
{
    const QVariantMap s = m_library->summary();
    auto text = [&s](const char *key) { const QString t = s.value(QLatin1String(key)).toString(); return t.isEmpty() ? QStringLiteral("–") : t; };
    const bool any = !s.value(QStringLiteral("name")).toString().isEmpty();
    ui->empty->setVisible(!any);
    ui->activity->setVisible(any);
    m_sure = false;
    ui->remove->setText(tr("Delete"));
    if (!any)
        return;
    ui->name->setText(text("name"));
    ui->when->setText(text("sport") + QStringLiteral(" · ") + text("when"));
    ui->paceLabel->setText(text("paceLabel"));
    for (const auto &[label, key] : {std::pair{ui->distance, "distance"}, {ui->moving, "moving"}, {ui->pace, "pace"}, {ui->climb, "climb"}, {ui->highest, "highest"},
                                     {ui->elapsed, "elapsed"}, {ui->avgHr, "avgHr"}, {ui->maxHr, "maxHr"}, {ui->power, "power"}})
        label->setText(text(key));

    const QColor quiet = kit::colors().muted;
    auto right = [](QLabel *l) { l->setAlignment(Qt::AlignRight | Qt::AlignVCenter); return l; };
    ui->splitsTitle->setText(m_library->miles() ? tr("Splits per mile") : tr("Splits per kilometer"));
    auto splits = static_cast<QGridLayout *>(ui->splits->layout());
    kit::clear(splits);
    int row = 0;
    for (const QVariant &v : m_library->splits()) {
        const QVariantMap split = v.toMap();
        splits->addWidget(kit::label(split.value(QStringLiteral("n")).toString(), quiet), row, 0);
        splits->addWidget(kit::label(split.value(QStringLiteral("pace")).toString()), row, 1);
        splits->addWidget(right(kit::label(split.value(QStringLiteral("climb")).toString(), quiet)), row, 2);
        splits->addWidget(right(kit::label(split.value(QStringLiteral("hr")).toString(), QColor(0xbe, 0x12, 0x3c))), row++, 3);
    }
    splits->setColumnStretch(1, 1);

    const bool heart = s.value(QStringLiteral("hasHr")).toBool();
    ui->zonesTitle->setVisible(heart);
    ui->zones->setVisible(heart);
    ui->zonesTitle->setText(tr("Heart-rate zones (max %1)").arg(m_library->maxHr()));
    auto zones = static_cast<QGridLayout *>(ui->zones->layout());
    kit::clear(zones);
    static const QColor colors[] = {{0x94, 0xa3, 0xb8}, {0x22, 0xc5, 0x5e}, {0xea, 0xb3, 0x08}, {0xf9, 0x73, 0x16}, {0xdc, 0x26, 0x26}};
    row = 0;
    for (const QVariant &v : m_library->zones()) {
        const QVariantMap zone = v.toMap();
        zones->addWidget(kit::label(zone.value(QStringLiteral("name")).toString()), row, 0);
        zones->addWidget(new ZoneBar(zone.value(QStringLiteral("fraction")).toDouble(), colors[qMin(row, 4)]), row, 1);
        zones->addWidget(right(kit::label(zone.value(QStringLiteral("time")).toString(), quiet)), row, 2);
        ++row;
    }
    zones->setColumnStretch(1, 1);
}

void MapPage::resizeEvent(QResizeEvent *event)
{
    const bool beside = width() >= em(46);
    ui->halves->setDirection(beside ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    ui->numbersArea->setMaximumHeight(beside ? QWIDGETSIZE_MAX : em(14));
    QWidget::resizeEvent(event);
}
