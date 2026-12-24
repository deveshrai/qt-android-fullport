#include "airportspage.h"

#include "service.h"
#include "wx.h"

#include <QFontDatabase>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

using kit::em;

static const QColor kQuiet(0x94, 0xa3, 0xb8), kInk(0xe5, 0xe7, 0xeb);

AirportsPage::AirportsPage(Service *service, QWidget *parent)
    : ScrollPage(50, parent), m_service(service), m_ids(new QLineEdit(service->airports())), m_note(kit::wrapped({}, kQuiet)), m_reports(new QVBoxLayout)
{
    column()->setSpacing(em(0.7));
    column()->addWidget(kit::label(tr("Airports"), Qt::white, 1.6, QFont::Bold));
    auto row = new QHBoxLayout;
    m_ids->setPlaceholderText(tr("ICAO codes, e.g. KJFK EGLL"));
    m_ids->setInputMethodHints(Qt::ImhUppercaseOnly | Qt::ImhNoPredictiveText);
    auto get = new QPushButton(tr("Get reports"));
    row->addWidget(m_ids, 1);
    row->addWidget(get);
    column()->addLayout(row);
    column()->addWidget(m_note);
    m_note->hide();
    m_reports->setSpacing(em(0.7));
    column()->addLayout(m_reports);
    connect(get, &QPushButton::clicked, this, &AirportsPage::load);
    connect(m_ids, &QLineEdit::returnPressed, this, &AirportsPage::load);
    connect(service, &Service::changed, this, &AirportsPage::refresh); // the units
}

void AirportsPage::showEvent(QShowEvent *event)
{
    ScrollPage::showEvent(event);
    if (!m_loaded)
        load();
}

void AirportsPage::load()
{
    static const QRegularExpression between(QStringLiteral("[^A-Z0-9]+"));
    const QString ids = m_ids->text().toUpper().split(between, Qt::SkipEmptyParts).join(QLatin1Char(','));
    if (ids.isEmpty())
        return;
    m_loaded = true;
    m_service->setAirports(m_ids->text());
    m_note->setText(tr("Loading…"));
    m_note->show();
    m_service->get(Service::metarUrl(ids), this, [this](const QJsonDocument &json, const QString &error) {
        m_metars = json.array();
        m_note->setText(!error.isEmpty() ? error : tr("No reports for those airports."));
        m_note->setVisible(m_metars.isEmpty());
        refresh();
    });
    m_service->get(Service::tafUrl(ids), this, [this](const QJsonDocument &json, const QString &) {
        m_tafs.clear();
        for (const QJsonValue &t : json.array())
            m_tafs[t[QLatin1String("icaoId")].toString()] = t[QLatin1String("rawTAF")].toString();
        refresh();
    });
}

// VFR, MVFR, IFR or LIFR, from the ceiling (ft) and visibility (statute miles).
static QString category(const QJsonValue &m)
{
    const QString given = m[QLatin1String("fltCat")].toString();
    if (!given.isEmpty())
        return given;
    double ceiling = 99999;
    for (const QJsonValue &c : m[QLatin1String("clouds")].toArray())
        if (c[QLatin1String("cover")] == QLatin1String("BKN") || c[QLatin1String("cover")] == QLatin1String("OVC"))
            ceiling = qMin(ceiling, c[QLatin1String("base")].toDouble());
    const double miles = m[QLatin1String("visib")].toVariant().toString().remove(QLatin1Char('+')).toDouble();
    const double visibility = miles > 0 ? miles : 10;
    return ceiling < 500 || visibility < 1 ? QStringLiteral("LIFR") : ceiling < 1000 || visibility < 3 ? QStringLiteral("IFR")
           : ceiling <= 3000 || visibility <= 5 ? QStringLiteral("MVFR") : QStringLiteral("VFR");
}

void AirportsPage::refresh()
{
    kit::clear(m_reports);
#ifdef Q_OS_ANDROID
    const QString mono = QStringLiteral("Droid Sans Mono");
#else
    const QString mono = QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
#endif
    for (const QJsonValue &m : std::as_const(m_metars)) {
        auto text = [&m](const char *key) { return m[QLatin1String(key)].toVariant().toString(); };
        auto box = new Card;
        box->body()->setSpacing(em(0.3));
        const QString id = text("icaoId"), cat = category(m);
        auto head = new QHBoxLayout;
        head->setSpacing(em(0.5));
        head->addWidget(kit::label(id, Qt::white, 1.3, QFont::Bold));
        head->addWidget(new ElideLabel(text("name"), kQuiet), 1);
        QLabel *badge = kit::label(cat, Qt::white, 1, QFont::Bold);
        const QString color = cat == u"VFR" ? QStringLiteral("#15803d") : cat == u"MVFR" ? QStringLiteral("#2563eb") : cat == u"IFR" ? QStringLiteral("#dc2626")
                              : cat == u"LIFR" ? QStringLiteral("#c026d3") : QStringLiteral("#64748b");
        badge->setStyleSheet(QStringLiteral("background: %1; color: white; border-radius: %2px; padding: %3px %4px;").arg(color).arg(em(0.3)).arg(em(0.15)).arg(em(0.5)));
        head->addWidget(badge);
        box->body()->addLayout(head);

        auto decoded = new FlowLayout(em(0.9), em(0.2));
        auto say = [decoded](const QString &words) { decoded->addWidget(kit::label(words, kInk)); };
        const QString gusts = m[QLatin1String("wgst")].toDouble() > 0 ? tr(", gusts %1").arg(text("wgst")) : QString();
        say(tr("Wind %1° %2 kt%3").arg(text("wdir"), text("wspd"), gusts));
        say(tr("Visibility %1 sm").arg(text("visib")));
        say(tr("Temp %1 · dew %2").arg(Wx::temp(m[QLatin1String("temp")].toDouble()), Wx::temp(m[QLatin1String("dewp")].toDouble())));
        if (m[QLatin1String("altim")].toDouble() > 0)
            say(tr("Altimeter %1").arg(Wx::pressure(m[QLatin1String("altim")].toDouble())));
        QStringList clouds;
        for (const QJsonValue &c : m[QLatin1String("clouds")].toArray()) {
            const int base = c[QLatin1String("base")].toInt();
            clouds << c[QLatin1String("cover")].toString() + (base ? tr(" %1 ft").arg(base) : QString());
        }
        if (!clouds.isEmpty())
            say(clouds.join(QStringLiteral(", ")));
        box->body()->addLayout(decoded);

        for (const auto &[raw, ink] : {std::pair{text("rawOb"), kQuiet}, {m_tafs.value(id), QColor(0x7b, 0x8a, 0xa1)}}) {
            if (raw.isEmpty())
                continue;
            QLabel *l = kit::wrapped(raw, ink);
            QFont f = kit::font(0.88);
            f.setFamily(mono);
            l->setFont(f);
            l->setTextInteractionFlags(Qt::TextSelectableByMouse);
            box->body()->addWidget(l);
        }
        m_reports->addWidget(box);
    }
}
