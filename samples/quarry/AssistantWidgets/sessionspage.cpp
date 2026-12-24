#include "sessionspage.h"
#include "ui_sessionspage.h"

#include "assistant.h"
#include "kit.h"

#include <QMouseEvent>
#include <QPainter>
#include <QStandardItemModel>
#include <QStyledItemDelegate>

using kit::em;

namespace {

enum { IdRole = Qt::UserRole, WhenRole };

// A chat: its title and when, and on the open one a bin to delete it.
class ChatDelegate : public QStyledItemDelegate
{
public:
    ChatDelegate(Assistant *assistant, QObject *parent) : QStyledItemDelegate(parent), m_assistant(assistant) {}
    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override { return {em(8), em(3.2)}; }
    bool hasBin(const QModelIndex &index) const { return index.data(IdRole).toLongLong() == m_assistant->session() && !m_assistant->busy(); }
    static QRect bin(const QRect &row) { return {row.right() - em(2.4), row.top(), em(2.4), row.height()}; }
    void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const bool current = index.data(IdRole).toLongLong() == m_assistant->session();
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        const QRect box = option.rect.adjusted(0, 0, 0, -em(0.2));
        if (current || option.state & QStyle::State_MouseOver) {
            p->setPen(Qt::NoPen);
            p->setBrush(current ? kit::colors().button : kit::colors().alternate);
            p->drawRoundedRect(box, em(0.5), em(0.5));
        }
        QRect r = box.adjusted(em(0.6), em(0.3), -em(0.6), -em(0.3));
        p->setPen(kit::colors().ink);
        p->setOpacity(0.7);
        p->drawText(QRect(r.left(), r.top(), em(1.4), r.height()), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("💬"));
        if (hasBin(index))
            p->drawText(bin(box), Qt::AlignCenter, QStringLiteral("🗑"));
        p->setOpacity(1);
        r.setLeft(r.left() + em(1.9));
        if (hasBin(index))
            r.setRight(bin(box).left());
        p->setFont(kit::font(1, current ? QFont::DemiBold : QFont::Normal));
        p->drawText(r, Qt::AlignLeft | Qt::AlignTop, p->fontMetrics().elidedText(index.data().toString(), Qt::ElideRight, r.width()));
        p->setFont(kit::font(0.78));
        p->setPen(kit::colors().muted);
        p->drawText(r, Qt::AlignLeft | Qt::AlignBottom, index.data(WhenRole).toString());
        p->restore();
    }
    bool editorEvent(QEvent *event, QAbstractItemModel *, const QStyleOptionViewItem &option, const QModelIndex &index) override
    {
        if (event->type() != QEvent::MouseButtonRelease || !hasBin(index) || !bin(option.rect).contains(static_cast<QMouseEvent *>(event)->position().toPoint()))
            return false;
        const qint64 id = index.data(IdRole).toLongLong();
        QMetaObject::invokeMethod(m_assistant, [a = m_assistant, id] { a->removeSession(id); }, Qt::QueuedConnection); // the view is done with the row then
        return true;
    }

private:
    Assistant *m_assistant;
};

} // namespace

SessionsPage::SessionsPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::SessionsPage)
    , m_chats(new QStandardItemModel(this))
{
    ui->setupUi(this);
    ui->column->setContentsMargins(em(), em(), em(), em());
    ui->column->setSpacing(em(0.8));
    ui->brandRow->setSpacing(em(0.7));
    ui->brandNames->setSpacing(0);
    ui->logo->setFixedSize(em(2.6), em(2.6));
    ui->logo->setPixmap(QIcon(QStringLiteral(":/icons/sparkles.svg")).pixmap(QSize(em(1.4), em(1.4)), devicePixelRatioF()));
    ui->brand->setFont(kit::font(1.15, QFont::DemiBold));
    ui->brandNote->setFont(kit::font(0.8));
    ui->status->setFont(kit::font(0.85));
    for (QLabel *l : {ui->brandNote, static_cast<QLabel *>(ui->status), ui->empty})
        kit::setInk(l, kit::colors().muted);
    ui->empty->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    ui->empty->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    ui->statusRow->setContentsMargins(em(0.6), em(0.6), em(0.6), em(0.6));
    ui->list->setModel(m_chats);
    ui->list->setMouseTracking(true);
    ui->list->setEditTriggers(QListView::NoEditTriggers);
    ui->list->setVerticalScrollMode(QListView::ScrollPerPixel);
    kit::fingerScroll(ui->list);
}

SessionsPage::~SessionsPage()
{
    delete ui;
}

void SessionsPage::setAssistant(Assistant *assistant)
{
    m_assistant = assistant;
    auto delegate = new ChatDelegate(assistant, ui->list);
    ui->list->setItemDelegate(delegate);
    connect(ui->newChat, &QPushButton::clicked, this, [this] {
        m_assistant->newChat();
        emit opened();
    });
    connect(ui->list, &QListView::clicked, this, [this](const QModelIndex &index) {
        m_assistant->openSession(index.data(IdRole).toLongLong());
        emit opened();
    });
    connect(assistant, &Assistant::sessionsChanged, this, &SessionsPage::refresh);
    connect(assistant, &Assistant::busyChanged, this, &SessionsPage::showStatus);
    connect(assistant, &Assistant::statusChanged, this, &SessionsPage::showStatus);
    refresh();
    showStatus();
}

void SessionsPage::refresh()
{
    const QVariantList chats = m_assistant->sessions();
    m_chats->clear();
    for (const QVariant &v : chats) {
        const QVariantMap chat = v.toMap();
        auto item = new QStandardItem(chat.value(QStringLiteral("title")).toString());
        item->setData(chat.value(QStringLiteral("id")), IdRole);
        item->setData(chat.value(QStringLiteral("when")), WhenRole);
        m_chats->appendRow(item);
    }
    ui->list->setVisible(!chats.isEmpty());
    ui->empty->setVisible(chats.isEmpty());
}

void SessionsPage::showStatus()
{
    ui->status->setText(m_assistant->status());
    ui->statusDot->setColor(m_assistant->busy() ? QColor(0xf5, 0x9e, 0x0b) : m_assistant->ready() ? QColor(0x34, 0xd3, 0x99) : kit::colors().muted);
    ui->newChat->setEnabled(!m_assistant->busy());
    ui->list->viewport()->update();
}
