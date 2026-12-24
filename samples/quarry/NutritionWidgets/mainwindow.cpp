#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "foodspage.h"
#include "goalspage.h"
#include "historypage.h"
#include "nutrition.h"
#include "planpage.h"
#include "todaypage.h"

#include <QKeyEvent>

MainWindow::MainWindow(Nutrition *nutrition, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_today(new TodayPage(nutrition))
{
    ui->setupUi(this);
    kit::letShrink(this);
    Shell *shell = ui->centralwidget;
    shell->nav()->setLogo(QStringLiteral("🥗"));
    shell->addPage(QStringLiteral("🍽️"), tr("Today"), m_today);
    shell->addPage(QStringLiteral("📈"), tr("History"), new HistoryPage(nutrition));
    shell->addPage(QStringLiteral("📅"), tr("Plan"), new PlanPage(nutrition));
    shell->addPage(QStringLiteral("🍎"), tr("Foods"), new FoodsPage(nutrition));
    shell->addPage(QStringLiteral("🎯"), tr("Goals"), new GoalsPage(nutrition));
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::showPage(int page) { ui->centralwidget->showPage(page); }

void MainWindow::writeMeal(const QString &text) { m_today->write(text); }

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() != Qt::Key_Back || !ui->centralwidget->goBack()) // Android's
        QMainWindow::keyPressEvent(event);
}
