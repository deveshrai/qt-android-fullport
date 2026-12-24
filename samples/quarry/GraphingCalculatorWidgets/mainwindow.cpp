#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "calculator.h"
#include "kit.h"

#include <QMessageBox>
#include <QStyle>

using kit::em;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_calculator(new Calculator(this))
{
    ui->setupUi(this);
    ui->row->setSpacing(em());
    ui->column->setSpacing(em(0.5));
    ui->calculatorCard->setFill(QColor(0x16, 0x1a, 0x22), QColor(255, 255, 255, 16));
    ui->graphCard->setFill(QColor(0x16, 0x1a, 0x22), QColor(255, 255, 255, 16));
    ui->memo->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    ui->result->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    ui->hint->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    ui->result->setElideMode(Qt::ElideLeft);
    ui->memo->setElideMode(Qt::ElideLeft);
    ui->result->setFont(kit::font(2.6, QFont::Bold));
    ui->expression->setFont(kit::font(1.3));
    ui->historyLabel->setFont(kit::font(0.85, QFont::DemiBold));
    for (QLabel *l : {static_cast<QLabel *>(ui->memo), static_cast<QLabel *>(ui->hint), ui->historyLabel})
        kit::setInk(l, kit::colors().muted);
    for (Segmented *s : {ui->angle, ui->mode, ui->pane})
        s->setAccented(true);
    ui->graphBar->setStretch(1, 1); // the hint takes what the buttons leave
    ui->calculatorColumn->setStretch(1, 3);
    ui->calculatorColumn->setStretch(3, 1);
    kit::fingerScroll(ui->history);
    kit::letShrink(this);

    // The calculator: keys go in by their text, and it says what to show.
    ui->angle->setItems({QStringLiteral("DEG"), QStringLiteral("RAD")});
    connect(ui->angle, &Segmented::chosen, this, [this](int i) { m_calculator->setDegrees(i == 0); });
    for (QPushButton *key : ui->calculatorCard->findChildren<QPushButton *>()) {
        key->setMinimumSize(em(2), em(1.9));
        key->setMaximumHeight(em(2.9));
        key->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        connect(key, &QPushButton::clicked, this, [this, key] { m_calculator->keyPressed(key->text()); });
    }
    connect(ui->expression, &QLineEdit::textEdited, m_calculator, &Calculator::setExpression);
    connect(ui->expression, &QLineEdit::returnPressed, m_calculator, &Calculator::evaluate);
    connect(m_calculator, &Calculator::expressionChanged, this, [this] {
        if (ui->expression->text() != m_calculator->expression())
            ui->expression->setText(m_calculator->expression());
    });
    connect(m_calculator, &Calculator::memoChanged, this, [this] { ui->memo->setText(m_calculator->memo()); });
    connect(m_calculator, &Calculator::resultChanged, this, [this] {
        ui->result->setText(m_calculator->result());
        kit::setInk(ui->result, m_calculator->resultError() ? QColor(0xff, 0x8a, 0x8a) : QColor(Qt::white));
        // A message is longer than a number.
        ui->result->setFont(m_calculator->resultError() ? kit::font(1.2, QFont::DemiBold) : kit::font(2.6, QFont::Bold));
    });
    connect(m_calculator, &Calculator::historyChanged, this, [this] {
        ui->history->clear();
        ui->history->addItems(m_calculator->history());
    });
    connect(ui->history, &QListWidget::itemClicked, this, [this] { m_calculator->pickHistory(ui->history->currentRow()); });
    connect(m_calculator, &Calculator::plotRequested, this, [this](const QString &text, bool surface) {
        (surface ? ui->fnZ : ui->fn1)->setText(text);
        setMode(surface ? 1 : 0);
        ui->pane->setCurrent(1);
        placePanes();
    });

    // The graphs: a field that doesn't parse gets a red border (see main.cpp's style sheet).
    auto field = [](QLineEdit *edit, QFrame *box, Dot *dot, const QColor &color, const QString &text, auto change) {
        dot->setColor(color);
        connect(edit, &QLineEdit::textChanged, box, [box, change](const QString &t) {
            box->setProperty("wrong", !change(t));
            box->style()->polish(box);
        });
        edit->setText(text);
    };
    auto curve = [this](int i) { return [this, i](const QString &t) { return ui->graph->setFunction(i, t); }; };
    field(ui->fn1, ui->fn1Box, ui->fn1Dot, QColor(0x4c, 0x8d, 0xff), QStringLiteral("sin(x)"), curve(0));
    field(ui->fn2, ui->fn2Box, ui->fn2Dot, QColor(0xff, 0x9f, 0x43), QStringLiteral("x^2/4 - 2"), curve(1));
    field(ui->fn3, ui->fn3Box, ui->fn3Dot, QColor(0x2e, 0xd4, 0x7a), {}, curve(2));
    field(ui->fnZ, ui->fnZBox, ui->fnZDot, QColor(0xb0, 0x7c, 0xff), QStringLiteral("sin(sqrt(x^2 + y^2))"),
          [this](const QString &t) { return ui->surface->setFunction(t); });
    ui->graph->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->surface->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->surfaceColumn->setContentsMargins(1, 1, 1, 1);
    ui->functions->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    ui->fnZBox->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    for (QLayout *l : {static_cast<QLayout *>(ui->page2dColumn), static_cast<QLayout *>(ui->page3dColumn), static_cast<QLayout *>(ui->functionsGrid)})
        l->setContentsMargins(0, 0, 0, 0);

    ui->mode->setItems({tr("2D graph"), tr("3D surface")});
    ui->mode->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    ui->angle->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    connect(ui->mode, &Segmented::chosen, this, &MainWindow::setMode);
    connect(ui->resetView, &QPushButton::clicked, this, [this] {
        if (ui->modes->currentIndex() == 0)
            ui->graph->resetView();
        else
            ui->surface->resetView();
    });
    connect(ui->about, &QPushButton::clicked, this, &MainWindow::about);
    ui->pane->setItems({tr("Calculator"), tr("Graph")});
    connect(ui->pane, &Segmented::chosen, this, &MainWindow::placePanes);
    setMode(0);
    placePanes();
#ifdef Q_OS_ANDROID
    ui->centralwidget->setFocus(); // no keyboard until the field is tapped
#else
    ui->expression->setFocus();
#endif
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::calculate(const QString &expression)
{
    m_calculator->setExpression(expression);
    m_calculator->evaluate();
}

void MainWindow::showSurface(const QString &function)
{
    if (!function.isEmpty())
        ui->fnZ->setText(function);
    setMode(1);
}

void MainWindow::setMode(int mode)
{
    ui->mode->setCurrent(mode);
    ui->modes->setCurrentIndex(mode);
    ui->hint->setText(mode == 0 ? tr("Drag to pan · scroll or pinch to zoom · double-click to reset")
                                : tr("Drag to turn · two fingers or right-drag to slide · scroll or pinch to zoom"));
}

void MainWindow::placePanes()
{
    ui->pane->setVisible(!m_wide);
    ui->calculatorCard->setVisible(m_wide || ui->pane->current() == 0);
    ui->graphCard->setVisible(m_wide || ui->pane->current() == 1);
    ui->calculatorCard->setMinimumWidth(m_wide ? em(24) : 0);
    ui->calculatorCard->setMaximumWidth(m_wide ? em(24) : QWIDGETSIZE_MAX);
    ui->row->setStretch(0, m_wide ? 0 : 1);
    ui->row->setStretch(1, 1);
    // An empty label still takes the room between the buttons.
    kit::setInk(ui->hint, m_wide ? kit::colors().muted : QColor(Qt::transparent));
    const int margin = m_wide ? em() : em(0.5);
    ui->column->setContentsMargins(margin, margin, margin, margin);
    // The three functions side by side, or one under the other.
    const QList<QWidget *> fields{ui->fn1Box, ui->fn2Box, ui->fn3Box};
    kit::place(ui->functionsGrid, fields, m_wide ? 3 : 1);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    if (const bool wide = width() >= em(45); wide != m_wide) {
        m_wide = wide;
        placePanes();
    }
    // Low windows have no room for the history.
    ui->historyLabel->setVisible(height() > em(40));
    ui->history->setVisible(height() > em(40));
    QMainWindow::resizeEvent(event);
}

void MainWindow::about()
{
    auto box = new QMessageBox(QMessageBox::NoIcon, tr("About Graphing Calculator"),
                               tr("<b>Graphing Calculator</b><br>A scientific calculator, a 2D graph and a 3D surface.<br>"
                                  "The Qt Widgets twin of the Qt Quick sample, ported from PeroxIDE's.<br><br>"
                                  "Free to use in your own apps: MIT or Apache-2.0 license (LICENSE.txt).<br>Made with Qt, under the LGPL version 3."),
                               QMessageBox::Ok, this);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open();
}
