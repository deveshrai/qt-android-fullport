#include "tiledialog.h"

#include "hub.h"
#include "kit.h"

#include <QPushButton>
#include <QVBoxLayout>

#include <cmath>

using kit::em;

static const QStringList kKinds{QStringLiteral("value"), QStringLiteral("gauge"), QStringLiteral("switch"), QStringLiteral("slider"), QStringLiteral("text")};

static double toNumber(const QString &text, double otherwise)
{
    bool ok = false;
    const double v = QString(text).replace(QLatin1Char(','), QLatin1Char('.')).toDouble(&ok); // a phone may type a comma
    return ok ? v : otherwise;
}

static QString toText(double v) { return std::isnan(v) ? QString() : QString::number(v); }

TileDialog::TileDialog(Hub *hub, int index, const QVariantMap &tile, QWidget *parent)
    : QDialog(parent), m_hub(hub), m_index(index)
{
    setWindowTitle(index < 0 ? tr("New tile") : tr("Tile"));
    auto col = new QVBoxLayout(this);
    auto page = new ScrollPage; // a phone on its side is lower than the form
    auto form = new QWidget;
    m_form.setupUi(form);
    m_form.fields->setContentsMargins(0, 0, 0, 0);
    m_form.fields->setHorizontalSpacing(em());
    m_form.fields->setVerticalSpacing(em(0.5));
    page->column()->addWidget(form);
    col->setContentsMargins(0, 0, 0, em());
    col->addWidget(page, 1);

    auto text = [&tile](const char *key) { return tile.value(QLatin1String(key)).toString(); };
    auto number = [&tile](const char *key, double otherwise) { return tile.contains(QLatin1String(key)) ? tile.value(QLatin1String(key)).toDouble() : otherwise; };
    m_form.kind->setCurrentIndex(qMax(0, int(kKinds.indexOf(text("kind")))));
    m_form.title->setText(text("title"));
    m_form.topic->setText(text("topic"));
    m_form.command->setText(text("command"));
    m_form.field->setText(text("field"));
    m_form.unit->setText(text("unit"));
    m_form.low->setText(toText(number("low", 0)));
    m_form.high->setText(toText(number("high", 100)));
    m_form.above->setText(toText(number("above", std::nan(""))));
    m_form.below->setText(toText(number("below", std::nan(""))));
    m_form.color->setCurrent(QColor(text("color")));
    auto kindChanged = [this](int kind) { m_form.fields->setRowVisible(m_form.command, kind == 2 || kind == 3); };
    kindChanged(m_form.kind->currentIndex());
    connect(m_form.kind, &QComboBox::currentIndexChanged, this, kindChanged);

    auto buttons = new FlowLayout;
    buttons->setContentsMargins(em(), 0, em(), 0);
    auto button = [&](const QString &name, auto action) {
        auto b = new QPushButton(name);
        connect(b, &QPushButton::clicked, this, action);
        buttons->addWidget(b);
        return b;
    };
    QPushButton *ok = button(tr("Save"), [this] { save(); });
    kit::setPrimary(ok);
    ok->setDefault(true);
    button(tr("Cancel"), [this] { reject(); });
    if (index > 0)
        button(tr("Move earlier"), [this] { m_hub->moveTile(m_index, m_index - 1); accept(); });
    if (index >= 0)
        button(tr("Remove"), [this] { m_hub->removeTile(m_index); accept(); });
    col->addLayout(buttons);
    auto topicChanged = [this, ok] { ok->setEnabled(!m_form.topic->text().trimmed().isEmpty()); };
    topicChanged();
    connect(m_form.topic, &QLineEdit::textChanged, this, topicChanged);
    resize(qMin(em(30), parent->width() - em(2)), qMin(em(29), parent->height() - em(2)));
}

void TileDialog::save()
{
    const QString topic = m_form.topic->text().trimmed(), title = m_form.title->text().trimmed();
    m_hub->saveTile(m_index, {{QStringLiteral("kind"), kKinds.at(m_form.kind->currentIndex())},
                              {QStringLiteral("title"), title.isEmpty() ? topic : title},
                              {QStringLiteral("topic"), topic},
                              {QStringLiteral("command"), m_form.command->text().trimmed()},
                              {QStringLiteral("field"), m_form.field->text().trimmed()},
                              {QStringLiteral("unit"), m_form.unit->text()},
                              {QStringLiteral("low"), toNumber(m_form.low->text(), 0)},
                              {QStringLiteral("high"), toNumber(m_form.high->text(), 100)},
                              {QStringLiteral("color"), m_form.color->current().name()},
                              {QStringLiteral("above"), toNumber(m_form.above->text(), std::nan(""))},
                              {QStringLiteral("below"), toNumber(m_form.below->text(), std::nan(""))}});
    accept();
}
