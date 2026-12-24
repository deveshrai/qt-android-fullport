#include "placespane.h"

#include "service.h"
#include "wx.h"

#include <QJsonArray>
#include <QLineEdit>
#include <QListWidget>
#include <QToolButton>
#include <QVBoxLayout>

using kit::em;

PlacesPane::PlacesPane(Service *service, QWidget *parent)
    : QWidget(parent), m_service(service), m_search(new QLineEdit), m_results(new QListWidget), m_note(kit::wrapped({}, QColor(0xfc, 0xa5, 0xa5), 0.9)), m_rows(new QVBoxLayout)
{
    auto col = new QVBoxLayout(this);
    col->setContentsMargins(0, 0, 0, 0);
    col->setSpacing(em(0.5));
    m_search->setPlaceholderText(tr("Add a city…"));
    m_search->setClearButtonEnabled(true);
    col->addWidget(m_search);
    m_note->hide();
    col->addWidget(m_note);
    m_results->setFrameShape(QFrame::NoFrame);
    m_results->setStyleSheet(QStringLiteral("QListWidget { background: %1; border-radius: %2px; } QListWidget::item { padding: %3px; }")
                                 .arg(kit::colors().button.name()).arg(em(0.4)).arg(em(0.4)));
    m_results->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_results->setTextElideMode(Qt::ElideRight);
    m_results->hide();
    kit::fingerScroll(m_results);
    col->addWidget(m_results);
    auto list = new ScrollPage;
    list->column()->addLayout(m_rows);
    m_rows->setSpacing(em(0.2));
    col->addWidget(list, 1);
    list->setPadded(false);

    connect(m_search, &QLineEdit::returnPressed, this, &PlacesPane::search);
    connect(m_search, &QLineEdit::textChanged, this, [this](const QString &text) {
        if (text.isEmpty())
            m_results->hide();
    });
    auto take = [this](QListWidgetItem *item) {
        const QJsonObject found = item->data(Qt::UserRole).toJsonObject();
        m_search->clear();
        m_service->add(found);
        emit picked();
    };
    connect(m_results, &QListWidget::itemClicked, this, take);
    connect(m_results, &QListWidget::itemActivated, this, take);
    connect(service, &Service::changed, this, &PlacesPane::refresh);
    refresh();
}

void PlacesPane::search()
{
    const QString city = m_search->text().trimmed();
    if (city.isEmpty())
        return;
    m_service->get(Service::searchUrl(city), this, [this](const QJsonDocument &json, const QString &error) {
        m_results->clear();
        const QJsonArray found = json[QLatin1String("results")].toArray();
        for (const QJsonValue &v : found) {
            const QJsonObject place = v.toObject();
            QStringList region{place[QLatin1String("admin1")].toString(), place[QLatin1String("country")].toString()};
            region.removeAll(QString());
            auto item = new QListWidgetItem(place[QLatin1String("name")].toString() + QStringLiteral(" · ") + region.join(QStringLiteral(", ")), m_results);
            item->setData(Qt::UserRole, place);
        }
        m_note->setText(!error.isEmpty() ? error : tr("No city by that name."));
        m_note->setVisible(found.isEmpty());
        m_results->setVisible(!found.isEmpty());
        if (!found.isEmpty())
            m_results->setFixedHeight(qMin(em(14), int(found.size()) * m_results->sizeHintForRow(0) + 2));
    });
}

void PlacesPane::refresh()
{
    kit::clear(m_rows);
    const QList<Place> places = m_service->places();
    const QColor quiet(0x94, 0xa3, 0xb8);
    for (int i = 0; i < places.size(); ++i) {
        const Place &place = places.at(i);
        const QJsonValue now = m_service->entry(place.id).forecast[QLatin1String("current")];
        const bool known = now.isObject();
        const Wx::Sky sky = Wx::describe(now[QLatin1String("weather_code")].toInt(3), now[QLatin1String("is_day")].toInt(1));
        auto box = new Card;
        box->setCursor(Qt::PointingHandCursor);
        box->setFill(i == m_service->current() ? QColor(0x1e, 0x29, 0x3b) : QColor(Qt::transparent), Qt::transparent, 0);
        box->body()->setContentsMargins(em(0.5), em(0.4), em(0.2), em(0.4));
        auto row = new QHBoxLayout;
        row->setSpacing(em(0.5));
        auto words = new QVBoxLayout;
        words->setSpacing(0);
        words->addWidget(new ElideLabel(place.name, QColor(0xf1, 0xf5, 0xf9), 1, QFont::Bold));
        words->addWidget(new ElideLabel(known ? sky.words + QStringLiteral(" · ") + now[QLatin1String("time")].toString().mid(11, 5) : place.region, quiet, 0.85));
        auto remove = new QToolButton;
        remove->setText(QStringLiteral("×"));
        remove->setToolTip(tr("Remove %1").arg(place.name));
        kit::setInk(remove, quiet);
        row->addWidget(kit::label(Wx::icon(sky.kind), {}, 1.6));
        row->addLayout(words, 1);
        row->addWidget(kit::label(known ? Wx::temp(now[QLatin1String("temperature_2m")].toDouble()) : QStringLiteral("–"), Qt::white, 1.5));
        row->addWidget(remove);
        box->body()->addLayout(row);
        connect(box, &Card::clicked, this, [this, i] { m_service->pick(i); emit picked(); });
        connect(remove, &QToolButton::clicked, this, [this, i] { m_service->remove(i); });
        m_rows->addWidget(box);
    }
}
