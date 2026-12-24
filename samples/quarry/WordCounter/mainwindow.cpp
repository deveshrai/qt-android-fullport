#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <QMessageBox>
#include <QRegularExpression>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
}

MainWindow::~MainWindow()
{
    delete ui;
}

int MainWindow::countWords(const QString &text, bool skipNumbers)
{
    static const QRegularExpression digitsOnly(QStringLiteral("^\\d+$"));
    int words = 0;
    for (const QString &w : text.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts)) {
        if (!skipNumbers || !digitsOnly.match(w).hasMatch())
            ++words;
    }
    return words;
}

void MainWindow::update()
{
    const int words = countWords(ui->input->toPlainText(), ui->ignoreNumbers->isChecked());
    ui->result->setText(words == 1 ? tr("1 word") : tr("%1 words").arg(words));
}

void MainWindow::on_input_textChanged() { update(); }

void MainWindow::on_ignoreNumbers_toggled(bool) { update(); }

void MainWindow::on_clear_clicked()
{
    if (ui->input->toPlainText().isEmpty()
        || QMessageBox::question(this, tr("Clear"), tr("Clear the text?")) == QMessageBox::Yes) {
        ui->input->clear();
        update();
    }
}

void MainWindow::on_about_clicked()
{
    QMessageBox::about(this, tr("About Word Counter"),
                       tr("<b>Word Counter</b><p>An example app made with Quarry, "
                          "ported from PeroxIDE's word-counter sample.</p>"
                          "<p>Free to use in your own apps: MIT or Apache-2.0 license. "
                          "Made with Qt, under the LGPL version 3.</p>"));
}
