#include "cardpanel.h"

#include "kit.h"
#include "store.h"

#include <QCheckBox>
#include <QDate>
#include <QGuiApplication>
#include <QInputMethod>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QUuid>

using kit::em;

CardPanel::CardPanel(Store *store, QWidget *window)
    : QWidget(window), m_store(store), m_sheet(new ScrollPage(0, this))
{
    hide();
    window->installEventFilter(this);
    setFocusPolicy(Qt::StrongFocus);
    m_sheet->setObjectName(QStringLiteral("sheet"));
    m_sheet->setStyleSheet(QStringLiteral("#sheet { background: %1; }").arg(kit::colors().base.name()));
    auto form = new QWidget;
    m_form.setupUi(form);
    m_form.column->setContentsMargins(0, 0, 0, 0);
    m_form.column->setSpacing(em(0.6));
    m_form.fields->setHorizontalSpacing(em());
    m_form.fields->setVerticalSpacing(em(0.5));
    m_sheet->column()->addWidget(form);
    kit::setInk(m_form.board, kit::colors().muted);
    m_form.title->setFont(kit::font(1.3, QFont::Bold));
    m_form.notes->setFixedHeight(em(6));
    m_form.checks->setLayout(new QVBoxLayout);
    m_form.checks->layout()->setContentsMargins(0, 0, 0, 0);
    m_form.checks->layout()->setSpacing(em(0.2));
    m_form.labels->setLayout(new FlowLayout);
    for (QLabel *l : {m_form.labelsLabel, m_form.checksLabel})
        l->setFont(kit::font(1, QFont::Bold));

    auto due = [this](int days) { m_form.due->setText(QDate::currentDate().addDays(days).toString(Qt::ISODate)); };
    connect(m_form.dueToday, &QToolButton::clicked, this, [due] { due(0); });
    connect(m_form.dueWeek, &QToolButton::clicked, this, [due] { due(7); });
    connect(m_form.dueNone, &QToolButton::clicked, m_form.due, &QLineEdit::clear);
    connect(m_form.done, &QPushButton::clicked, this, &CardPanel::close);
    connect(m_form.moveBack, &QPushButton::clicked, this, [this] { move(-1); });
    connect(m_form.moveOn, &QPushButton::clicked, this, [this] { move(1); });
    connect(m_form.remove, &QPushButton::clicked, this, [this] {
        m_store->deleteCard(m_boardId, m_cardId);
        hide();
    });
    connect(m_form.addCheck, &QLineEdit::returnPressed, this, [this] {
        const QString text = m_form.addCheck->text().trimmed();
        if (text.isEmpty())
            return;
        m_checks << QVariantMap{{QStringLiteral("id"), QUuid::createUuid().toString(QUuid::Id128).left(12)}, {QStringLiteral("text"), text}, {QStringLiteral("done"), false}};
        m_form.addCheck->clear();
        showChecks();
    });
}

void CardPanel::openCard(const QString &boardId, const QString &cardId)
{
    m_boardId = boardId;
    m_cardId = cardId;
    load();
    place();
    show();
    raise();
    setFocus(); // so that Esc and Back reach it, without the keyboard coming up on a phone
}

void CardPanel::load()
{
    const QVariantMap board = m_store->board(m_boardId);
    m_members = board.value(QStringLiteral("members")).toList();
    m_form.board->setText(board.value(QStringLiteral("name")).toString());
    m_form.who->clear();
    m_form.who->addItem(tr("Nobody"));
    for (const QVariant &m : std::as_const(m_members))
        m_form.who->addItem(m.toMap().value(QStringLiteral("name")).toString(), m.toMap().value(QStringLiteral("id")));

    const QVariantList columns = board.value(QStringLiteral("columns")).toList();
    for (int i = 0; i < columns.size(); ++i) {
        for (const QVariant &v : columns.at(i).toMap().value(QStringLiteral("cards")).toList()) {
            const QVariantMap card = v.toMap();
            if (card.value(QStringLiteral("id")).toString() != m_cardId)
                continue;
            m_title = card.value(QStringLiteral("title")).toString();
            m_checks = card.value(QStringLiteral("checks")).toList();
            m_labelIds = card.value(QStringLiteral("labelIds")).toStringList();
            m_form.title->setText(m_title);
            m_form.notes->setPlainText(card.value(QStringLiteral("notes")).toString());
            m_form.due->setText(card.value(QStringLiteral("due")).toString());
            m_form.who->setCurrentIndex(qMax(0, m_form.who->findData(card.value(QStringLiteral("personId")))));
            m_form.moveBack->setEnabled(i > 0);
            m_form.moveOn->setEnabled(i + 1 < columns.size());
        }
    }

    kit::clear(m_form.labels->layout());
    const QVariantList labels = board.value(QStringLiteral("labels")).toList();
    for (const QVariant &l : labels) {
        const QString id = l.toMap().value(QStringLiteral("id")).toString();
        auto chip = new Chip(l.toMap().value(QStringLiteral("name")).toString(), QColor(l.toMap().value(QStringLiteral("color")).toString()), true);
        chip->setChecked(m_labelIds.contains(id));
        connect(chip, &Chip::toggled, this, [this, id](bool on) {
            if (on)
                m_labelIds << id;
            else
                m_labelIds.removeAll(id);
        });
        m_form.labels->layout()->addWidget(chip);
    }
    m_form.labelsLabel->setVisible(!labels.isEmpty());
    m_form.labels->setVisible(!labels.isEmpty());
    showChecks();
}

void CardPanel::showChecks()
{
    auto col = static_cast<QVBoxLayout *>(m_form.checks->layout());
    kit::clear(col);
    int done = 0;
    for (int i = 0; i < m_checks.size(); ++i) {
        const QVariantMap check = m_checks.at(i).toMap();
        done += check.value(QStringLiteral("done")).toBool();
        auto row = new QWidget;
        auto line = new QHBoxLayout(row);
        line->setContentsMargins(0, 0, 0, 0);
        auto box = new QCheckBox;
        box->setChecked(check.value(QStringLiteral("done")).toBool());
        box->setMinimumHeight(em(1.8));
        QLabel *text = kit::wrapped(check.value(QStringLiteral("text")).toString());
        text->setBuddy(box);
        auto remove = new QToolButton;
        remove->setText(QStringLiteral("×"));
        remove->setToolTip(tr("Remove"));
        line->addWidget(box);
        line->addWidget(text, 1);
        line->addWidget(remove);
        connect(box, &QCheckBox::toggled, this, [this, i](bool on) {
            QVariantMap c = m_checks.at(i).toMap();
            c[QStringLiteral("done")] = on;
            m_checks[i] = c;
            showChecks();
        });
        connect(remove, &QToolButton::clicked, this, [this, i] {
            m_checks.removeAt(i);
            showChecks();
        });
        col->addWidget(row);
    }
    m_form.checksLabel->setText(m_checks.isEmpty() ? tr("Checklist") : tr("Checklist  %1/%2").arg(done).arg(m_checks.size()));
}

void CardPanel::save()
{
    const QString title = m_form.title->text().trimmed();
    m_store->updateCard(m_boardId, m_cardId, {{QStringLiteral("title"), title.isEmpty() ? m_title : title},
                                              {QStringLiteral("notes"), m_form.notes->toPlainText()},
                                              {QStringLiteral("due"), QDate::fromString(m_form.due->text().trimmed(), Qt::ISODate).toString(Qt::ISODate)},
                                              {QStringLiteral("person"), m_form.who->currentData().toString()},
                                              {QStringLiteral("labels"), m_labelIds},
                                              {QStringLiteral("checks"), m_checks}});
}

void CardPanel::close()
{
    if (!isVisible())
        return;
    save();
    hide();
    QGuiApplication::inputMethod()->hide(); // a phone's keyboard goes with it
}

void CardPanel::move(int step)
{
    save();
    m_store->moveCardToNextColumn(m_boardId, m_cardId, step);
    load();
}

void CardPanel::setWide(bool wide)
{
    m_wide = wide;
    place();
}

void CardPanel::place()
{
    const QRect in = parentWidget()->contentsRect();
    setGeometry(in);
    const int w = m_wide ? qMin(em(30), in.width() * 6 / 10) : in.width();
    m_sheet->setGeometry(in.width() - w, 0, w, in.height());
}

bool CardPanel::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Resize && !isHidden()) // also before the window is shown
        place();
    return QWidget::eventFilter(watched, event);
}

void CardPanel::paintEvent(QPaintEvent *)
{
    QPainter(this).fillRect(rect(), QColor(0, 0, 0, 90)); // the board behind it
}

void CardPanel::mouseReleaseEvent(QMouseEvent *) { close(); } // beside the sheet

void CardPanel::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape)
        close();
    else
        QWidget::keyPressEvent(event);
}
