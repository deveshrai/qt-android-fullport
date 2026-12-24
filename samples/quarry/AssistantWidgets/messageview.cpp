#include "messageview.h"

#include "kit.h"

#include <QFontDatabase>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>

using kit::em;

enum Kind { Prose, Code, ToolCall, ToolResult, Problem };

static QFont monospace(qreal factor)
{
    QFont font = kit::font(factor);
    font.setFamilies({QFontDatabase::systemFont(QFontDatabase::FixedFont).family()});
    return font;
}

// A round-cornered square with who's talking.
class Avatar : public QWidget
{
public:
    Avatar() { setFixedSize(em(2.2), em(2.2)); }
    void setWho(const QString &sign, bool mine)
    {
        m_sign = sign;
        m_mine = mine;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QLinearGradient gradient(0, 0, 0, height());
        gradient.setColorAt(0, m_mine ? kit::colors().button : kit::colors().accent);
        gradient.setColorAt(1, m_mine ? kit::colors().button : QColor(0x38, 0xbd, 0xf8));
        p.setPen(Qt::NoPen);
        p.setBrush(gradient);
        p.drawRoundedRect(rect(), em(0.6), em(0.6));
        p.setFont(kit::font(1.05));
        p.setPen(Qt::white);
        p.drawText(rect(), Qt::AlignCenter, m_sign);
    }

private:
    QString m_sign;
    bool m_mine = false;
};

// Code with its language, Copy and Save over it. Long lines scroll sideways, not wrapped.
class CodeBlock : public Card
{
public:
    explicit CodeBlock(MessageView *message)
        : m_language(kit::label({}, kit::colors().muted, 0.8)), m_code(new QLabel), m_scroll(new QScrollArea)
    {
        setFill(QColor(0x0d, 0x10, 0x19), kit::colors().line);
        body()->setContentsMargins(1, 1, 1, em(0.4));
        body()->setSpacing(0);
        auto head = new QHBoxLayout;
        head->setContentsMargins(em(0.8), em(0.2), em(0.3), em(0.2));
        auto copy = new QPushButton(MessageView::tr("Copy")), save = new QPushButton(MessageView::tr("Save"));
        head->addWidget(m_language, 1);
        for (QPushButton *b : {copy, save}) {
            b->setProperty("quiet", true);
            head->addWidget(b);
        }
        body()->addLayout(head);
        m_code->setFont(monospace(0.85));
        m_code->setTextFormat(Qt::PlainText);
        m_code->setContentsMargins(em(0.8), em(0.5), em(0.8), em(0.5));
        m_code->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        m_scroll->setWidget(m_code);
        m_scroll->setWidgetResizable(true);
        m_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        kit::fingerScroll(m_scroll);
        body()->addWidget(m_scroll);
        QObject::connect(copy, &QPushButton::clicked, message, [this, message] { emit message->copied(m_code->text()); });
        QObject::connect(save, &QPushButton::clicked, message, [this, message] { emit message->saved(m_code->text(), m_language->text()); });
    }
    void setCode(const QString &code, const QString &language)
    {
        m_language->setText(language);
        m_code->setText(code);
        m_scroll->setFixedHeight(m_code->sizeHint().height() + m_scroll->horizontalScrollBar()->sizeHint().height());
    }

private:
    QLabel *m_language, *m_code;
    QScrollArea *m_scroll;
};

// A tool call, or its result.
class ToolBlock : public Card
{
public:
    ToolBlock() : m_sign(new QLabel), m_title(kit::wrapped()), m_text(kit::wrapped({}, kit::colors().muted))
    {
        auto row = new QHBoxLayout;
        auto column = new QVBoxLayout;
        body()->setContentsMargins(em(0.7), em(0.6), em(0.7), em(0.6));
        row->setSpacing(em(0.6));
        column->setSpacing(em(0.2));
        m_title->setFont(kit::font(1, QFont::DemiBold));
        m_text->setFont(monospace(0.82));
        m_text->setTextFormat(Qt::PlainText);
        column->addWidget(m_title);
        column->addWidget(m_text);
        row->addWidget(m_sign, 0, Qt::AlignTop);
        row->addLayout(column, 1);
        body()->addLayout(row);
    }
    void setTool(const QString &name, const QString &text, bool call)
    {
        if (call)
            setFill(QColor(0x1c, 0x1d, 0x3a), QColor(0x38, 0x39, 0x7a));
        else
            setFill(QColor(0x10, 0x24, 0x1b), QColor(0x1f, 0x5a, 0x3b));
        m_sign->setText(call ? QStringLiteral("🔧") : text.startsWith(QLatin1String("Error:")) ? QStringLiteral("⚠️") : QStringLiteral("✅"));
        m_title->setText((call ? MessageView::tr("Calling %1") : MessageView::tr("Result of %1")).arg(name));
        QStringList lines = text.split(QLatin1Char('\n')); // the start of a long one
        QString shown = lines.size() > 14 ? lines.mid(0, 14).join(QLatin1Char('\n')) + QStringLiteral("\n…") : text;
        if (shown.size() > 900)
            shown = shown.left(900) + QStringLiteral("…");
        // Long words (addresses, JSON) may break anywhere.
        static const QRegularExpression longWord(QStringLiteral("(\\S{24})(?=\\S)"));
        m_text->setText(shown.replace(longWord, QStringLiteral("\\1\u200b")));
        m_text->setVisible(!text.isEmpty());
    }

private:
    QLabel *m_sign, *m_title, *m_text;
};

MessageView::MessageView(QWidget *parent)
    : QWidget(parent)
    , m_avatar(new Avatar)
    , m_who(kit::label({}, kit::colors().ink, 1, QFont::DemiBold))
    , m_waiting(kit::label(QStringLiteral("…"), kit::colors().muted, 1.3))
    , m_meta(new ElideLabel({}, kit::colors().muted, 0.8))
    , m_column(new QVBoxLayout)
{
    auto row = new QHBoxLayout(this);
    row->setContentsMargins(0, em(0.6), 0, em(0.6));
    row->setSpacing(em(0.8));
    row->addWidget(m_avatar, 0, Qt::AlignTop);
    row->addLayout(m_column, 1);
    auto head = new QHBoxLayout;
    head->setSpacing(em(0.5));
    head->addWidget(m_who);
    head->addWidget(m_meta, 1);
    m_column->setSpacing(em(0.45));
    m_column->addLayout(head);
    m_column->addWidget(m_waiting);
}

QWidget *MessageView::makeBlock(const QVariantMap &block)
{
    switch (block.value(QStringLiteral("kind")).toInt()) {
    case Code: return new CodeBlock(this);
    case ToolCall:
    case ToolResult: return new ToolBlock;
    case Problem: {
        auto card = new Card;
        card->setFill(QColor(0x2a, 0x12, 0x15), QColor(0x6b, 0x21, 0x29));
        card->body()->addWidget(kit::wrapped({}, QColor(0xfe, 0xca, 0xca)));
        return card;
    }
    default: {
        QLabel *text = kit::wrapped();
        text->setTextFormat(Qt::MarkdownText);
        text->setOpenExternalLinks(true);
#ifdef Q_OS_ANDROID
        text->setTextInteractionFlags(Qt::LinksAccessibleByMouse); // a finger scrolls: it doesn't select
#else
        text->setTextInteractionFlags(Qt::TextBrowserInteraction);
#endif
        return text;
    }
    }
}

void MessageView::setMessage(bool mine, const QString &who, const QString &meta, const QVariantList &blocks, bool streaming)
{
    m_avatar->setWho(mine ? QStringLiteral("🙂") : who == u"Planner" ? QStringLiteral("🗺") : who == u"Reviewer" ? QStringLiteral("🔍") : QStringLiteral("🤖"), mine);
    m_who->setText(who);
    m_meta->setText(meta);
    m_waiting->setVisible(streaming && blocks.isEmpty());
    auto kind = [](const QVariant &block) { return block.toMap().value(QStringLiteral("kind")).toInt(); };
    // Keep the blocks up to the first of another kind.
    qsizetype same = 0;
    while (same < m_blocks.size() && same < blocks.size() && kind(blocks.at(same)) == kind(m_shown.at(same)))
        ++same;
    while (m_blocks.size() > same)
        m_blocks.takeLast()->deleteLater();
    for (qsizetype i = 0; i < blocks.size(); ++i) {
        const QVariantMap block = blocks.at(i).toMap();
        const bool made = i >= m_blocks.size();
        if (made) {
            m_blocks << makeBlock(block);
            m_column->addWidget(m_blocks.last());
        } else if (blocks.at(i) == m_shown.at(i)) {
            continue;
        }
        QWidget *widget = m_blocks.at(i);
        const QString text = block.value(QStringLiteral("text")).toString();
        switch (kind(block)) {
        case Code: static_cast<CodeBlock *>(widget)->setCode(text, block.value(QStringLiteral("lang")).toString()); break;
        case ToolCall:
        case ToolResult: static_cast<ToolBlock *>(widget)->setTool(block.value(QStringLiteral("title")).toString(), text, kind(block) == ToolCall); break;
        case Problem: widget->findChild<QLabel *>()->setText(text); break;
        default: static_cast<QLabel *>(widget)->setText(text);
        }
    }
    m_shown = blocks;
}
