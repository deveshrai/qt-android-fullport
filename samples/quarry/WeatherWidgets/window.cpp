#include "window.h"

#include "airportspage.h"
#include "alertspage.h"
#include "historypage.h"
#include "overviewpage.h"
#include "placespane.h"
#include "radarpage.h"
#include "service.h"
#include "settingspage.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QStackedWidget>
#include <QTabBar>

using kit::em;

static const char *const kNames[] = {"places", "overview", "alerts", "radar", "airports", "history", "settings"};

Window::Window(Service *service, QWidget *parent)
    : QWidget(parent), m_service(service), m_places(new PlacesPane(service)), m_sidebar(new QFrame), m_placesPage(new QWidget), m_tabs(new QTabBar), m_pages(new QStackedWidget)
{
    setWindowTitle(tr("Weather"));
    resize(1280, 820);
    const QString strip = QStringLiteral("#0f172a");
    auto row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    m_sidebar->setObjectName(QStringLiteral("sidebar"));
    m_sidebar->setStyleSheet(QStringLiteral("#sidebar { background: %1; }").arg(strip));
    m_sidebar->setFixedWidth(em(17));
    auto side = new QVBoxLayout(m_sidebar);
    side->setContentsMargins(em(0.8), em(0.8), em(0.8), em(0.8));
    side->addWidget(kit::label(tr("Weather"), Qt::white, 1.6, QFont::Bold));
    side->addWidget(m_places, 1);
    row->addWidget(m_sidebar);
    kit::letShrink(this);

    auto main = new QVBoxLayout;
    main->setSpacing(0);
    // Places comes first; a wide window has them at the side instead.
    for (const QString &name : {tr("Places"), tr("Overview"), tr("Alerts"), tr("Radar"), tr("Airports"), tr("History"), tr("Settings")})
        m_tabs->addTab(name);
    m_tabs->setTabVisible(0, false);
    m_tabs->setCurrentIndex(1);
    QScrollArea *tabs = kit::strip(m_tabs);
    tabs->setObjectName(QStringLiteral("tabs"));
    tabs->setStyleSheet(QStringLiteral("#tabs { background: %1; }").arg(strip));
    main->addWidget(tabs);
    m_error = kit::wrapped({}, Qt::white);
    m_error->setAlignment(Qt::AlignCenter);
    m_error->setContentsMargins(em(0.5), em(0.3), em(0.5), em(0.3));
    m_error->setStyleSheet(QStringLiteral("background: #7f1d1d; color: white;"));
    main->addWidget(m_error);
    auto placesCol = new QVBoxLayout(m_placesPage);
    placesCol->setContentsMargins(em(), em(), em(), em());
    m_pages->addWidget(m_placesPage);
    m_pages->addWidget(new OverviewPage(service));
    m_pages->addWidget(new AlertsPage(service));
    m_pages->addWidget(new RadarPage(service));
    m_pages->addWidget(new AirportsPage(service));
    m_pages->addWidget(new HistoryPage(service));
    m_pages->addWidget(new SettingsPage(service));
    m_pages->setCurrentIndex(1);
    main->addWidget(m_pages, 1);
    row->addLayout(main, 1);

    connect(m_tabs, &QTabBar::currentChanged, m_pages, &QStackedWidget::setCurrentIndex);
    connect(m_places, &PlacesPane::picked, this, [this] {
        if (m_tabs->currentIndex() == 0)
            m_tabs->setCurrentIndex(1);
    });
    connect(service, &Service::changed, this, &Window::showError);
    showError();
}

void Window::showPage(const QString &name)
{
    for (int i = 1; i < m_tabs->count(); ++i)
        if (name.compare(QLatin1String(kNames[i]), Qt::CaseInsensitive) == 0)
            m_tabs->setCurrentIndex(i);
}

void Window::showError()
{
    QString text = m_service->error();
    m_error->setVisible(!text.isEmpty());
    if (const qint64 fetched = m_service->entry().fetched; fetched && !text.isEmpty())
        text += QStringLiteral(" · ") + tr("showing the forecast from %1").arg(Service::age(fetched));
    m_error->setText(text);
}

void Window::setWide(bool wide)
{
    m_wide = wide;
    m_sidebar->setVisible(wide);
    if (wide && m_tabs->currentIndex() == 0)
        m_tabs->setCurrentIndex(1);
    m_tabs->setTabVisible(0, !wide);
    if (wide)
        static_cast<QVBoxLayout *>(m_sidebar->layout())->addWidget(m_places, 1);
    else
        m_placesPage->layout()->addWidget(m_places);
}

void Window::resizeEvent(QResizeEvent *event)
{
    if (const bool wide = width() >= em(44); wide != m_wide)
        setWide(wide);
    QWidget::resizeEvent(event);
}

void Window::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Back && m_tabs->currentIndex() != 1) // Android's Back
        m_tabs->setCurrentIndex(1);
    else
        QWidget::keyPressEvent(event);
}
