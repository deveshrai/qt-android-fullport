#include "activitylist.h"
#include "ui_activitylist.h"

#include "kit.h"
#include "library.h"

#include <QDateTime>
#include <QFileDialog>
#include <QLocale>
#include <QPainter>

using kit::em;

QSize ActivityDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const { return {em(10), em(3.5)}; }

void ActivityDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    static const QHash<QString, QString> icons{{QStringLiteral("Run"), QStringLiteral("🏃")}, {QStringLiteral("Ride"), QStringLiteral("🚴")},
                                               {QStringLiteral("Hike"), QStringLiteral("🥾")}, {QStringLiteral("Walk"), QStringLiteral("🚶")}};
    const QVariantMap a = index.data(Qt::UserRole).toMap();
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    const QRect box = option.rect.adjusted(0, 0, 0, -em(0.2));
    if (option.state & (QStyle::State_Selected | QStyle::State_MouseOver)) {
        p->setPen(Qt::NoPen);
        p->setBrush(option.state & QStyle::State_Selected ? QColor(0xff, 0xed, 0xd5) : kit::colors().alternate);
        p->drawRoundedRect(box, em(0.5), em(0.5));
    }
    QRect r = box.adjusted(em(0.5), em(0.45), -em(0.5), -em(0.45));
    p->setFont(kit::font(1.6));
    p->setPen(kit::colors().ink);
    p->drawText(QRect(r.left(), r.top(), em(2), r.height()), Qt::AlignCenter, icons.value(a.value(QStringLiteral("sport")).toString(), QStringLiteral("📍")));
    r.setLeft(r.left() + em(2.5));
    p->setFont(kit::font(1, QFont::Bold));
    p->drawText(r, Qt::AlignLeft | Qt::AlignTop, p->fontMetrics().elidedText(a.value(QStringLiteral("name")).toString(), Qt::ElideRight, r.width()));
    p->setFont(kit::font(0.9));
    p->setPen(kit::colors().muted);
    const QString day = QLocale().toString(QDateTime::fromSecsSinceEpoch(qint64(a.value(QStringLiteral("start")).toDouble())).date(), QStringLiteral("d MMM yyyy"));
    const QString words = QStringLiteral("%1 · %2 · ↑%3 m").arg(day, m_library->formatDistance(a.value(QStringLiteral("distance")).toDouble())).arg(qRound(a.value(QStringLiteral("climb")).toDouble()));
    p->drawText(r, Qt::AlignLeft | Qt::AlignBottom, p->fontMetrics().elidedText(words, Qt::ElideRight, r.width()));
    p->restore();
}

ActivityList::ActivityList(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ActivityList)
{
    ui->setupUi(this);
    ui->column->setContentsMargins(em(), em(), em(), em(0.5));
    ui->column->setSpacing(em(0.6));
    ui->title->setFont(kit::font(1.7, QFont::Bold));
    ui->monthTitle->setFont(kit::font(0.8, QFont::Bold));
    kit::setInk(ui->monthTitle, QColor(0x9a, 0x34, 0x12));
    kit::setInk(ui->note, kit::colors().muted);
    ui->month->setFill(QColor(0xff, 0xf7, 0xed), Qt::transparent, 0);
    ui->monthColumn->setSpacing(em(0.1));
    ui->note->hide();
    ui->list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    ui->list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->list->setMouseTracking(true);
    kit::fingerScroll(ui->list);
    connect(ui->settings, &QToolButton::clicked, this, &ActivityList::showSettings);
}

ActivityList::~ActivityList()
{
    delete ui;
}

void ActivityList::setLibrary(Library *library)
{
    m_library = library;
    ui->list->setItemDelegate(new ActivityDelegate(library, ui->list));
    connect(ui->list, &QListWidget::itemClicked, this, [this] {
        m_library->open(ui->list->currentRow());
        emit opened();
    });
    connect(ui->import_, &QPushButton::clicked, this, [this] {
        const QList<QUrl> files = QFileDialog::getOpenFileUrls(window(), tr("Import activities"), {}, tr("Activities (*.gpx *.fit *.GPX *.FIT);;All files (*)"));
        if (files.isEmpty())
            return;
        ui->note->setText(m_library->importFiles(files));
        ui->note->show();
    });
    connect(library, &Library::activitiesChanged, this, &ActivityList::refresh);
    connect(library, &Library::settingsChanged, this, &ActivityList::refresh);
    connect(library, &Library::currentChanged, this, [this] { ui->list->setCurrentRow(m_library->current()); });
    refresh();
}

void ActivityList::refresh()
{
    const QVariantMap m = m_library->lastMonth();
    auto text = [&m](const char *key) { return m.value(QLatin1String(key)).toString(); };
    const int count = m.value(QStringLiteral("count")).toInt();
    ui->monthText->setText((count == 1 ? tr("1 activity") : tr("%1 activities").arg(count)) + tr(" · %1 · %2 · %3 up").arg(text("distance"), text("time"), text("climb")));
    ui->list->clear();
    for (const QVariant &a : m_library->activities()) {
        auto item = new QListWidgetItem(a.toMap().value(QStringLiteral("name")).toString(), ui->list);
        item->setData(Qt::UserRole, a);
    }
    ui->list->setCurrentRow(m_library->current());
}

void ActivityList::setSettingsShown(bool shown) { ui->settings->setVisible(shown); }
