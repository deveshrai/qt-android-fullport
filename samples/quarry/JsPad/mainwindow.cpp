#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "examples.h"
#include "jshighlighter.h"
#include "jsrunner.h"

#include <QCloseEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFontInfo>
#include <QKeyEvent>
#include <QMessageBox>
#include <QScrollBar>
#include <QTextBlock>

static constexpr int kTimeLimitMs = 5000; // then a running script is stopped

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_runner(new JsRunner)
{
    ui->setupUi(this);

    // JetBrains Mono, bundled (fonts/), for the editor and the console.
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    const int id = QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/JetBrainsMonoNL-Regular.ttf"));
    if (id >= 0)
        mono = QFont(QFontDatabase::applicationFontFamilies(id).value(0));
    mono.setPointSizeF(QFontInfo(font()).pointSizeF() + 1); // the font itself may be sized in pixels
    ui->editor->setFont(mono);
    ui->consoleOutput->setFont(mono);
    ui->consoleInput->setFont(mono);
    new JsHighlighter(ui->editor->document());
    // Code, not prose: no capital first letters or word predictions from a soft keyboard.
    for (QWidget *w : {static_cast<QWidget *>(ui->editor), static_cast<QWidget *>(ui->consoleInput)})
        w->setInputMethodHints(Qt::ImhNoAutoUppercase | Qt::ImhNoPredictiveText);

    setStyleSheet(QStringLiteral(
        "QWidget#consolePanel, QWidget#consoleHeader { background: #16171c; }"
        "QLabel#consoleTitle { color: #9ca3af; font-weight: 600; }"
        "QToolButton#clearButton { color: #9ca3af; }"
        "QPlainTextEdit#consoleOutput { background: #16171c; color: #d8dbe2; padding: 2px 6px; }"
        "QLineEdit#consoleInput { background: #1e1f25; color: #d8dbe2; padding: 6px 10px;"
        "  border-top: 1px solid #2a2c35; }"
        "QSplitter::handle { background: #2a2c35; height: 3px; }"));
    ui->splitter->setStretchFactor(0, 3);
    ui->splitter->setStretchFactor(1, 1);

    // The runner lives on its own thread; output comes back as queued signals.
    m_runner->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_runner, &QObject::deleteLater);
    connect(this, &MainWindow::runRequested, m_runner, &JsRunner::run);
    connect(this, &MainWindow::evaluateRequested, m_runner, &JsRunner::evaluate);
    connect(m_runner, &JsRunner::output, this, &MainWindow::appendOutput);
    connect(m_runner, &JsRunner::started, this, [this] { setRunning(true); });
    connect(m_runner, &JsRunner::finished, this, [this] { setRunning(false); });
    m_thread.start();
    m_watchdog.setSingleShot(true);
    m_watchdog.setInterval(kTimeLimitMs);
    connect(&m_watchdog, &QTimer::timeout, this, [this] { m_runner->interrupt(); });

    // Menus and toolbar.
    connect(ui->actionNew, &QAction::triggered, this, [this] {
        if (maybeSave()) {
            ui->editor->clear();
            setFile({});
        }
    });
    connect(ui->actionOpen, &QAction::triggered, this, [this] {
        if (!maybeSave())
            return;
        const QString path = QFileDialog::getOpenFileName(this, tr("Open"), {},
                                                          tr("JavaScript (*.js *.mjs);;All files (*)"));
        if (!path.isEmpty())
            openFile(path);
    });
    connect(ui->actionSave, &QAction::triggered, this, &MainWindow::save);
    connect(ui->actionSaveAs, &QAction::triggered, this, &MainWindow::saveAs);
    connect(ui->actionQuit, &QAction::triggered, this, &QWidget::close);
    for (const QString &name : Examples::names) {
        ui->menuExamples->addAction(name, this, [this, name] {
            if (maybeSave())
                openExample(name);
        });
    }
    connect(ui->actionRun, &QAction::triggered, this, &MainWindow::run);
    connect(ui->actionStop, &QAction::triggered, this, [this] { m_runner->interrupt(); });
    connect(ui->actionBigger, &QAction::triggered, this, [this] { ui->editor->zoom(1); });
    connect(ui->actionSmaller, &QAction::triggered, this, [this] { ui->editor->zoom(-1); });
    connect(ui->actionConsole, &QAction::toggled, ui->consolePanel, &QWidget::setVisible);
    connect(ui->clearButton, &QToolButton::clicked, ui->consoleOutput, &QPlainTextEdit::clear);
    connect(ui->actionAbout, &QAction::triggered, this, [this] {
        QMessageBox::about(this, tr("About JS Pad"),
                           tr("<b>JS Pad</b><p>A small JavaScript editor with a console, built "
                              "with Qt Widgets; scripts run in Qt's QJSEngine.</p>"
                              "<p>A port of the PeroxIDE sample of the same name. Font: "
                              "JetBrains Mono (SIL Open Font License 1.1).</p>"
                              "<p>Free to use in your own apps: MIT or Apache-2.0 license. "
                              "Made with Qt, under the LGPL version 3.</p>"));
    });

    // The console's input line, with history.
    connect(ui->consoleInput, &QLineEdit::returnPressed, this, [this] {
        const QString line = ui->consoleInput->text().trimmed();
        if (line.isEmpty())
            return;
        m_history.removeAll(line);
        m_history.append(line);
        m_historyPos = m_history.size();
        ui->consoleInput->clear();
        m_watchdog.start();
        emit evaluateRequested(line);
    });
    ui->consoleInput->installEventFilter(this);

    connect(ui->editor->document(), &QTextDocument::modificationChanged, this,
            &QWidget::setWindowModified);
    connect(ui->editor, &QPlainTextEdit::cursorPositionChanged, this, &MainWindow::updateStatus);
    openExample(QStringLiteral("Hello"));
}

MainWindow::~MainWindow()
{
    m_runner->interrupt();
    m_thread.quit();
    m_thread.wait();
    delete ui;
}

void MainWindow::run()
{
    ui->actionConsole->setChecked(true);
    appendOutput(-1, tr("Running %1").arg(windowTitle().section(QStringLiteral("[*]"), 0, 0)));
    m_watchdog.start();
    emit runRequested(ui->editor->toPlainText());
}

void MainWindow::setRunning(bool running)
{
    ui->actionRun->setEnabled(!running);
    ui->actionStop->setEnabled(running);
    if (!running)
        m_watchdog.stop();
}

void MainWindow::appendOutput(int kind, const QString &text)
{
    static const char *const colors[] = {"#d8dbe2", "#61afef", "#e5c07b", "#f87171", "#98c379", "#9ca3af"};
    const char *color = kind < 0 ? "#6b7280" : colors[qBound(0, kind, 5)];
    QString line = text.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br>"));
    if (kind == JsRunner::Echo)
        line = QStringLiteral("› ") + line;
    else if (kind == JsRunner::Result)
        line = QStringLiteral("← ") + line;
    else if (kind < 0)
        line = QStringLiteral("— %1 —").arg(line);
    ui->consoleOutput->appendHtml(QStringLiteral("<span style='color:%1; white-space:pre-wrap'>%2</span>")
                                      .arg(QLatin1String(color), line));
    ui->consoleOutput->verticalScrollBar()->setValue(ui->consoleOutput->verticalScrollBar()->maximum());
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == ui->consoleInput && event->type() == QEvent::KeyPress && !m_history.isEmpty()) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if (key == Qt::Key_Up || key == Qt::Key_Down) {
            m_historyPos = qBound(0, m_historyPos + (key == Qt::Key_Up ? -1 : 1), int(m_history.size()));
            ui->consoleInput->setText(m_history.value(m_historyPos));
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::updateStatus()
{
    const QTextCursor c = ui->editor->textCursor();
    statusBar()->showMessage(tr("Line %1, column %2").arg(c.blockNumber() + 1).arg(c.positionInBlock() + 1));
}

void MainWindow::setFile(const QString &path)
{
    m_path = path;
    ui->editor->document()->setModified(false);
    setWindowModified(false);
    setWindowTitle(QStringLiteral("%1[*] — JS Pad").arg(path.isEmpty() ? tr("untitled.js") : QFileInfo(path).fileName()));
}

bool MainWindow::openFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("Open"), tr("Can't open %1: %2").arg(path, f.errorString()));
        return false;
    }
    ui->editor->setPlainText(QString::fromUtf8(f.readAll()));
    setFile(path);
    return true;
}

void MainWindow::openExample(const QString &name)
{
    ui->editor->setPlainText(Examples::get(name));
    setFile({});
    setWindowTitle(QStringLiteral("%1.js[*] — JS Pad").arg(name));
}

bool MainWindow::save()
{
    if (m_path.isEmpty())
        return saveAs();
    QFile f(m_path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text) || f.write(ui->editor->toPlainText().toUtf8()) < 0) {
        QMessageBox::warning(this, tr("Save"), tr("Can't save %1: %2").arg(m_path, f.errorString()));
        return false;
    }
    setFile(m_path);
    statusBar()->showMessage(tr("Saved %1").arg(m_path), 3000);
    return true;
}

bool MainWindow::saveAs()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Save As"), m_path,
                                                      tr("JavaScript (*.js);;All files (*)"));
    if (path.isEmpty())
        return false;
    m_path = path;
    return save();
}

bool MainWindow::maybeSave()
{
    if (!ui->editor->document()->isModified())
        return true;
    const auto answer = QMessageBox::question(this, tr("Unsaved changes"),
                                              tr("Save the changes to this file first?"),
                                              QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (answer == QMessageBox::Save)
        return save();
    return answer == QMessageBox::Discard;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}
