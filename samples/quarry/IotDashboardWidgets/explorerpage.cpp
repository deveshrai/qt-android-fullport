#include "explorerpage.h"

#include "hub.h"
#include "kit.h"

#include <QCheckBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListView>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QToolButton>

using kit::em;

// --- The list of topics ---

void TopicModel::setTopics(const QVariantList &topics)
{
    auto name = [](const QVariant &t) { return t.toMap().value(QStringLiteral("topic")).toString(); };
    bool same = topics.size() == m_topics.size();
    for (int i = 0; same && i < topics.size(); ++i)
        same = name(topics.at(i)) == name(m_topics.at(i));
    if (same) { // only their messages changed: the view keeps its place
        m_topics = topics;
        if (!topics.isEmpty())
            emit dataChanged(index(0), index(int(topics.size()) - 1));
        return;
    }
    beginResetModel();
    m_topics = topics;
    endResetModel();
}

QVariant TopicModel::data(const QModelIndex &index, int role) const
{
    const QVariantMap topic = m_topics.at(index.row()).toMap();
    if (role == Qt::DisplayRole)
        return topic.value(QStringLiteral("topic"));
    return role == TopicRole ? QVariant(topic) : QVariant();
}

QSize TopicDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const { return {em(10), em(3.2)}; }

void TopicDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QVariantMap t = index.data(TopicModel::TopicRole).toMap();
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    const QRect box = option.rect.adjusted(0, 0, 0, -em(0.2));
    p->setPen((option.state & QStyle::State_HasFocus) && (option.state & QStyle::State_KeyboardFocusChange) ? QPen(kit::colors().accent) : QPen(Qt::NoPen));
    p->setBrush(option.state & QStyle::State_Selected ? QColor(0x24, 0x33, 0x48) : option.state & QStyle::State_MouseOver ? kit::colors().alternate : kit::colors().base);
    p->drawRoundedRect(QRectF(box).adjusted(0.5, 0.5, -0.5, -0.5), em(0.5), em(0.5));

    QRect r = box.adjusted(em(0.6), em(0.3), -em(0.6), -em(0.3));
    const int ago = t.value(QStringLiteral("ago")).toInt();
    p->setFont(kit::font(1));
    p->setPen(kit::colors().muted);
    p->drawText(r, Qt::AlignRight | Qt::AlignVCenter, ago < 60 ? tr("%1 s").arg(ago) : tr("%1 min").arg(qRound(ago / 60.0)));
    r.setRight(r.right() - em(3.5));
    p->setPen(QColor(0x94, 0xa3, 0xb8));
    p->drawText(r, Qt::AlignRight | Qt::AlignVCenter, t.value(QStringLiteral("count")).toString());
    r.setRight(r.right() - em(2.5));
    p->setPen(kit::colors().ink);
    p->drawText(r, Qt::AlignLeft | Qt::AlignTop, p->fontMetrics().elidedText(t.value(QStringLiteral("topic")).toString(), Qt::ElideMiddle, r.width()));
    p->setFont(kit::font(0.85));
    p->setPen(kit::colors().muted);
    p->drawText(r, Qt::AlignLeft | Qt::AlignBottom, p->fontMetrics().elidedText(t.value(QStringLiteral("payload")).toString().simplified(), Qt::ElideRight, r.width()));
    p->restore();
}

// --- The page ---

ExplorerPage::ExplorerPage(Hub *hub, QWidget *parent)
    : QWidget(parent), m_hub(hub), m_model(new TopicModel(this)), m_listPane(new QWidget), m_topicPane(new QWidget)
{
    auto row = new QHBoxLayout(this);
    row->setContentsMargins(em(), em(), em(), em());
    row->setSpacing(em());
    row->addWidget(m_listPane, 1);
    row->addWidget(m_topicPane, 1);

    auto left = new QVBoxLayout(m_listPane);
    left->setContentsMargins(0, 0, 0, 0);
    left->setSpacing(em(0.6));
    m_title = kit::label({}, Qt::white, 1.8, QFont::Bold);
    m_list = new QListView;
    m_list->setModel(m_model);
    m_list->setItemDelegate(new TopicDelegate(m_list));
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->viewport()->setAutoFillBackground(false);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setResizeMode(QListView::Adjust);
    m_list->setUniformItemSizes(true);
    m_list->setMouseTracking(true);
    kit::fingerScroll(m_list);
    left->addWidget(m_title);
    left->addWidget(m_list, 1);

    auto right = new QVBoxLayout(m_topicPane);
    right->setContentsMargins(0, 0, 0, 0);
    right->setSpacing(em(0.6));
    m_back = new QToolButton;
    m_back->setText(tr("‹ Topics"));
    m_topic = kit::wrapped(tr("Pick a topic"), Qt::white, 1.2);
    m_topic->setFont(kit::font(1.2, QFont::Bold));
    m_payload = new QPlainTextEdit;
    m_payload->setReadOnly(true);
    m_payload->setWordWrapMode(QTextOption::WrapAnywhere);
    m_payload->setMaximumHeight(em(16));
#ifdef Q_OS_ANDROID
    QFont mono(QStringLiteral("Droid Sans Mono"));
    mono.setPixelSize(font().pixelSize());
#else
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
#endif
    m_payload->setFont(mono);
    m_payload->setStyleSheet(QStringLiteral("QPlainTextEdit { background: #0b1018; color: #a5f3fc; }"));
    m_make = new QPushButton(tr("Make a tile from it"));
    kit::setPrimary(m_make);
    m_pubTopic = new QLineEdit;
    m_pubTopic->setPlaceholderText(tr("Topic"));
    m_pubPayload = new QLineEdit;
    m_pubPayload->setPlaceholderText(tr("Message"));
    for (QLineEdit *e : {m_pubTopic, m_pubPayload})
        e->setInputMethodHints(Qt::ImhNoAutoUppercase | Qt::ImhNoPredictiveText);
    m_retain = new QCheckBox(tr("Retained"));
    m_publish = new QPushButton(tr("Publish"));
    auto send = new QHBoxLayout;
    send->addWidget(m_retain);
    send->addWidget(m_publish);
    send->addStretch();
    QLabel *publish = kit::label(tr("Publish"), Qt::white, 1, QFont::Bold);
    publish->setContentsMargins(0, em(0.8), 0, 0);
    right->addWidget(m_back, 0, Qt::AlignLeft);
    right->addWidget(m_topic);
    right->addWidget(m_payload);
    right->addWidget(m_make, 0, Qt::AlignLeft);
    right->addWidget(publish);
    right->addWidget(m_pubTopic);
    right->addWidget(m_pubPayload);
    right->addLayout(send);
    right->addStretch(1);

    connect(m_list, &QListView::clicked, this, [this](const QModelIndex &i) { select(i.data().toString()); });
    connect(m_list, &QListView::activated, this, [this](const QModelIndex &i) { select(i.data().toString()); });
    connect(m_back, &QToolButton::clicked, this, &ExplorerPage::goBack);
    connect(m_make, &QPushButton::clicked, this, [this] { emit makeTile(m_hub->tileFor(m_selected)); });
    auto canPublish = [this] { m_publish->setEnabled(!m_pubTopic->text().trimmed().isEmpty()); };
    canPublish();
    connect(m_pubTopic, &QLineEdit::textChanged, this, canPublish);
    connect(m_publish, &QPushButton::clicked, this, [this] { m_hub->publish(m_pubTopic->text().trimmed(), m_pubPayload->text(), m_retain->isChecked()); });
    connect(m_pubPayload, &QLineEdit::returnPressed, m_publish, &QPushButton::click);
    connect(hub, &Hub::topicsChanged, this, &ExplorerPage::refresh);
    select({});
}

void ExplorerPage::select(const QString &topic)
{
    m_selected = topic;
    m_topic->setText(topic.isEmpty() ? tr("Pick a topic") : topic);
    m_payload->clear();
    m_payload->setVisible(!topic.isEmpty());
    m_make->setVisible(!topic.isEmpty());
    m_pubTopic->setText(topic);
    refresh();
    place();
}

void ExplorerPage::refresh()
{
    const QVariantList topics = m_hub->topics();
    m_title->setText(topics.size() == 1 ? tr("Explorer · 1 topic") : tr("Explorer · %1 topics").arg(topics.size()));
    const int at = m_list->verticalScrollBar()->value();
    m_model->setTopics(topics);
    for (int i = 0; i < topics.size(); ++i) {
        const QVariantMap t = topics.at(i).toMap();
        if (t.value(QStringLiteral("topic")).toString() != m_selected)
            continue;
        if (m_list->currentIndex().row() != i)
            m_list->setCurrentIndex(m_model->index(i));
        const QString text = m_hub->pretty(t.value(QStringLiteral("payload")).toString());
        if (text != m_payload->toPlainText())
            m_payload->setPlainText(text);
        m_payload->setFixedHeight(qMin(em(16), m_payload->fontMetrics().lineSpacing() * (int(text.count(QLatin1Char('\n'))) + 2) + em(0.8)));
    }
    m_list->verticalScrollBar()->setValue(at);
}

bool ExplorerPage::goBack()
{
    if (!m_narrow || m_selected.isEmpty())
        return false;
    m_list->clearSelection();
    select({});
    return true;
}

void ExplorerPage::place()
{
    m_listPane->setVisible(!m_narrow || m_selected.isEmpty());
    m_topicPane->setVisible(!m_narrow || !m_selected.isEmpty());
    m_back->setVisible(m_narrow);
}

void ExplorerPage::resizeEvent(QResizeEvent *event)
{
    m_narrow = width() < em(46);
    place();
    QWidget::resizeEvent(event);
}
