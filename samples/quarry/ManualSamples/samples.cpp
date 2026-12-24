#include "samples.h"

#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QImageReader>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QLocale>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QStringListModel>
#include <QTableView>
#include <QThreadPool>
#include <QTranslator>

namespace Samples {

// ANCHOR: window
// A button's clicked signal, connected to a lambda: read one widget, write another.
void greet(const Ui &ui)
{
    const QString name = ui.name->text().trimmed();
    ui.greeting->setText(name.isEmpty() ? QObject::tr("Hello!") : QObject::tr("Hello, %1!").arg(name));
}

// Numbers for people: the system's way of writing money.
QString formatPrice(int pence)
{
    return QLocale().toCurrencyString(pence / 100.0, QStringLiteral("£"));
}
// ANCHOR_END: window

// ANCHOR: run
// Work on another thread: the window stays responsive. Progress and the result come back
// to the window's thread through queued calls (the QPointer guards against a closed window).
void report(const Ui &ui)
{
    ui.status->setText(QObject::tr("Counting…"));
    QPointer<QProgressBar> bar = ui.progress;
    QPointer<QLabel> status = ui.status;
    QThreadPool::globalInstance()->start([bar, status] {
        quint64 total = 0;
        for (quint64 step = 0; step < 100; ++step) {
            for (quint64 n = 0; n < 200000; ++n) total += n % 7;
            total += step;
            QMetaObject::invokeMethod(bar, [bar, status, step] {
                if (bar) bar->setValue(int(step + 1));
                if (status) status->setText(QObject::tr("Step %1 of 100").arg(step + 1));
            });
        }
        QMetaObject::invokeMethod(status, [status, total] {
            if (status) status->setText(QObject::tr("Done: %1").arg(total));
        });
    });
}
// ANCHOR_END: run

// ANCHOR: stop
// Counts the files in a folder on another thread; setting `stop` (from a Stop button)
// ends it early.
void countFiles(const Ui &ui, const QString &folder, std::shared_ptr<std::atomic<bool>> &stop)
{
    auto flag = std::make_shared<std::atomic<bool>>(false);
    stop = flag;
    QPointer<QProgressBar> bar = ui.progress;
    QPointer<QLabel> status = ui.status;
    QThreadPool::globalInstance()->start([folder, flag, bar, status] {
        const QFileInfoList entries = QDir(folder).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot);
        int files = 0;
        for (qsizetype i = 0; i < entries.size(); ++i) {
            if (*flag) {
                QMetaObject::invokeMethod(status, [status] { if (status) status->setText(QObject::tr("Stopped")); });
                return;
            }
            if (entries[i].isFile()) ++files;
            const int percent = int((i + 1) * 100 / entries.size());
            const QString name = entries[i].fileName();
            QMetaObject::invokeMethod(bar, [bar, status, percent, name] {
                if (bar) bar->setValue(percent);
                if (status) status->setText(name);
            });
        }
        QMetaObject::invokeMethod(status, [status, files] { if (status) status->setText(QObject::tr("%n file(s)", nullptr, files)); });
    });
}
// ANCHOR_END: stop

// ANCHOR: chart
// Drawing: a widget's paintEvent gets a QPainter; sizes are in device-independent
// pixels whatever the screen's density.
void drawChart(QWidget *chart, QPainter &p)
{
    const qreal w = chart->width(), h = chart->height();
    p.fillRect(chart->rect(), QColor(250, 250, 250));
    const double values[] = {3, 5, 4, 7, 6, 9};
    QPainterPath path;
    for (int i = 0; i < 6; ++i) {
        const QPointF pt(10 + i * (w - 20) / 5, h - 10 - values[i] / 10 * (h - 20));
        if (i == 0) path.moveTo(pt); else path.lineTo(pt);
    }
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor(194, 96, 47), 2.5));
    p.drawPath(path);
}
// ANCHOR_END: chart

// ANCHOR: rgba
// A picture computed pixel by pixel: a gradient, as RGBA.
QImage gradient(int width, int height)
{
    QImage img(width, height, QImage::Format_RGBA8888);
    for (int y = 0; y < height; ++y) {
        uchar *line = img.scanLine(y);
        for (int x = 0; x < width; ++x) {
            const uchar px[4] = {uchar(x * 255 / width), uchar(y * 255 / height), 160, 255};
            memcpy(line + x * 4, px, 4);
        }
    }
    return img;
}
// ANCHOR_END: rgba

// ANCHOR: table
// A table: a model with rows and columns, shown by a QTableView.
void showTable(const Ui &ui)
{
    auto *model = new QStandardItemModel(0, 2, ui.people);
    model->setHorizontalHeaderLabels({QObject::tr("Name"), QObject::tr("Born")});
    model->appendRow({new QStandardItem(QStringLiteral("Ada Lovelace")), new QStandardItem(QStringLiteral("1815"))});
    model->appendRow({new QStandardItem(QStringLiteral("Grace Hopper")), new QStandardItem(QStringLiteral("1906"))});
    ui.people->setModel(model);
}
// ANCHOR_END: table

// ANCHOR: database
// SQLite with Qt SQL: a database in memory (or a file's name), and a table view bound to
// a query.
void loadPeople(const Ui &ui)
{
    QSqlDatabase db = QSqlDatabase::contains(QStringLiteral("people"))
                          ? QSqlDatabase::database(QStringLiteral("people"))
                          : QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("people"));
    db.setDatabaseName(QStringLiteral(":memory:")); // or "people.db"
    if (!db.open()) {
        QMessageBox::critical(ui.window, QObject::tr("Database"), db.lastError().text());
        return;
    }
    QSqlQuery q(db);
    q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS people (name TEXT, born INTEGER)"));
    q.exec(QStringLiteral("DELETE FROM people"));
    q.exec(QStringLiteral("INSERT INTO people VALUES ('Ada Lovelace', 1815), ('Grace Hopper', 1906), ('Katherine Johnson', 1918)"));
    auto *model = new QSqlQueryModel(ui.people);
    model->setQuery(QStringLiteral("SELECT name, born FROM people ORDER BY born"), db);
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("Name"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Born"));
    ui.people->setModel(model);
    ui.status->setText(QObject::tr("%n people", nullptr, model->rowCount()));
}
// ANCHOR_END: database

// ANCHOR: about
void about(const Ui &ui)
{
    QMessageBox::about(ui.window, QObject::tr("About Manual Samples"),
                       QObject::tr("Every sample of the PeroxIDE manual, done in plain Qt.\n\n"
                                   "Free to use in your own apps: MIT or Apache-2.0 license. "
                                   "Made with Qt, under the LGPL version 3."));
}
// ANCHOR_END: about

// ANCHOR: settings
// A dialog of your own: a form, OK and Cancel. open() shows it without blocking (as
// phones need); the lambda runs when it's accepted.
void settings(const Ui &ui)
{
    auto *dialog = new QDialog(ui.window);
    dialog->setWindowTitle(QObject::tr("Settings"));
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    auto *form = new QFormLayout(dialog);
    auto *name = new QLineEdit(ui.name->text(), dialog);
    form->addRow(QObject::tr("Your name"), name);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, dialog);
    form->addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    QLineEdit *field = ui.name;
    QObject::connect(dialog, &QDialog::accepted, field, [field, name] { field->setText(name->text()); });
    dialog->open();
}
// ANCHOR_END: settings

// ANCHOR: save
// Save: to the document's file, or (the first time) where the person chooses.
void Document::save(const Ui &ui)
{
    if (path.isEmpty())
        path = QFileDialog::getSaveFileName(ui.window, QObject::tr("Save"), QStringLiteral("Untitled.txt"), QObject::tr("Text (*.txt)"));
    if (path.isEmpty())
        return; // cancelled
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text) || f.write(ui.text->toPlainText().toUtf8()) < 0) {
        QMessageBox::critical(ui.window, QObject::tr("Couldn't save"), f.errorString());
        path.clear();
        return;
    }
    ui.text->document()->setModified(false);
    ui.status->setText(QObject::tr("Saved"));
}

// Save As: always asks.
void Document::saveAs(const Ui &ui)
{
    path.clear();
    save(ui);
}
// ANCHOR_END: save

// ANCHOR: close
// Asks about unsaved changes (call it from closeEvent: false keeps the window open).
bool askBeforeClosing(const Ui &ui)
{
    if (!ui.text->document()->isModified())
        return true; // nothing to lose
    const auto answer = QMessageBox::question(ui.window, QObject::tr("Quit"), QObject::tr("Save your changes first?"),
                                              QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (answer == QMessageBox::Save) {
        // Save here, then close.
        return true;
    }
    return answer == QMessageBox::Discard;
}
// ANCHOR_END: close

// ANCHOR: open
// On Android the name is a content:// address, which QFile opens all the same.
void openText(const Ui &ui)
{
    const QString path = QFileDialog::getOpenFileName(ui.window, QObject::tr("Open"), {}, QObject::tr("Text (*.txt *.md);;All files (*)"));
    if (path.isEmpty())
        return; // cancelled
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(ui.window, QObject::tr("Couldn't open"), f.errorString());
        return;
    }
    ui.text->setPlainText(QString::fromUtf8(f.readAll()));
}
// ANCHOR_END: open

// ANCHOR: save_as
void saveText(const Ui &ui)
{
    const QString path = QFileDialog::getSaveFileName(ui.window, QObject::tr("Save As"), QStringLiteral("notes.txt"), QObject::tr("Text (*.txt)"));
    if (path.isEmpty())
        return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text) || f.write(ui.text->toPlainText().toUtf8()) < 0)
        QMessageBox::critical(ui.window, QObject::tr("Couldn't save"), f.errorString());
}
// ANCHOR_END: save_as

// ANCHOR: folder
void chooseFolder(const Ui &ui)
{
    const QString dir = QFileDialog::getExistingDirectory(ui.window, QObject::tr("Choose a folder"));
    if (dir.isEmpty())
        return;
    const qsizetype count = QDir(dir).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size();
    ui.status->setText(QObject::tr("%1 has %n item(s)", nullptr, int(count)).arg(QDir::toNativeSeparators(dir)));
}
// ANCHOR_END: folder

// ANCHOR: list_model
// A list model: the view follows every change made to it.
void names(const Ui &ui, QStringListModel *model)
{
    ui.names->setModel(model);
    model->setStringList({});
    model->insertRows(0, 2);
    model->setData(model->index(0), QStringLiteral("Ada Lovelace"));
    model->setData(model->index(1), QStringLiteral("Grace Hopper"));
    model->setData(model->index(0), QStringLiteral("Ada King"));
    model->removeRows(1, 1);
    Q_ASSERT(model->rowCount() == 1);
}
// ANCHOR_END: list_model

// ANCHOR: load_image
// A picture chosen at run time (QImageReader reads PNG, JPEG, WebP, GIF, SVG…; turned as
// the camera says).
void showPicture(const Ui &ui)
{
    const QString path = QFileDialog::getOpenFileName(ui.window, QObject::tr("Open a picture"), {}, QObject::tr("Pictures (*.png *.jpg *.jpeg *.webp *.gif *.svg)"));
    if (path.isEmpty())
        return;
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QImage img = reader.read();
    if (img.isNull()) {
        ui.status->setText(QObject::tr("That isn't a picture: %1").arg(reader.errorString()));
        return;
    }
    ui.picture->setPixmap(QPixmap::fromImage(img.scaled(ui.picture->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation)));
}
// ANCHOR_END: load_image

// ANCHOR: language
// Switches the app's language to one of its translations (made with lupdate and
// lrelease, bundled as resources).
void useLanguage(const Ui &ui, const QString &code)
{
    static QTranslator *translator = new QTranslator(qApp);
    QCoreApplication::removeTranslator(translator);
    if (translator->load(QLocale(code), QStringLiteral("manualsamples"), QStringLiteral("_"), QStringLiteral(":/i18n")))
        QCoreApplication::installTranslator(translator);
    else
        ui.status->setText(QObject::tr("No %1 translation; keeping the system's language").arg(code));
}
// ANCHOR_END: language

// ANCHOR: confirm
void confirmDelete(const Ui &ui)
{
    if (QMessageBox::question(ui.window, QObject::tr("Delete"), QObject::tr("Delete the selected file?"),
                              QMessageBox::Ok | QMessageBox::Cancel) == QMessageBox::Ok) {
        // OK was pressed: delete it.
        ui.status->setText(QObject::tr("Deleted"));
    }
}
// ANCHOR_END: confirm

// ANCHOR: ask_cancel
void quit(const Ui &ui)
{
    switch (QMessageBox::question(ui.window, QObject::tr("Quit"), QObject::tr("Save your changes before quitting?"),
                                  QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel)) {
    case QMessageBox::Yes: /* save, then quit */ break;
    case QMessageBox::No: /* quit without saving */ break;
    default: return; // Cancel: stay
    }
    QApplication::quit();
}
// ANCHOR_END: ask_cancel

// ANCHOR: one_liners
void oneLiners(const Ui &ui)
{
    QMessageBox::information(ui.window, QObject::tr("Saved"), QObject::tr("Your changes were saved."));
    QMessageBox::warning(ui.window, QObject::tr("Low space"), QObject::tr("Less than 1 GB is free on this disk."));
    QMessageBox::critical(ui.window, QObject::tr("Couldn't open"), QObject::tr("The file is missing."));
    if (QMessageBox::question(ui.window, QObject::tr("Updates"), QObject::tr("Check for updates now?")) == QMessageBox::Yes) {
        // Yes
    }
}
// ANCHOR_END: one_liners

// ANCHOR: custom
void custom(const Ui &ui)
{
    QMessageBox box(QMessageBox::Warning, QObject::tr("Unsaved changes"), QObject::tr("Save “notes.txt” before closing?"),
                    QMessageBox::NoButton, ui.window);
    QPushButton *save = box.addButton(QObject::tr("Save"), QMessageBox::AcceptRole);
    QPushButton *discard = box.addButton(QObject::tr("Don't Save"), QMessageBox::DestructiveRole);
    box.addButton(QMessageBox::Cancel);
    box.exec();
    if (box.clickedButton() == save) ui.status->setText(QObject::tr("Saved"));
    else if (box.clickedButton() == discard) ui.status->setText(QObject::tr("Discarded"));
    else ui.status->setText(QObject::tr("Cancelled"));
}
// ANCHOR_END: custom

// ANCHOR: find
// Files shipped with the app are compiled into it (qt_add_resources, or RESOURCES in
// qt_add_qml_module) and read with a ":/" path, on every platform alike; files the app
// writes go where QStandardPaths says.
QString resource(const QString &name)
{
    QFile f(QStringLiteral(":/data/") + name);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QString::fromUtf8(f.readAll()) + QObject::tr("\n(Your own files go in %1.)")
                                                .arg(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
}
// ANCHOR_END: find

// ANCHOR: snapshot
void snapshot(const Ui &ui)
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QDir().mkpath(dir);
    const QString path = dir + QStringLiteral("/window.png");
    if (ui.window->grab().save(path))
        ui.status->setText(QObject::tr("Saved %1").arg(QDir::toNativeSeparators(path)));
    else
        QMessageBox::critical(ui.window, QObject::tr("Snapshot"), QObject::tr("Couldn't write %1").arg(path));
}
// ANCHOR_END: snapshot

} // namespace Samples
