// The samples: each a few lines of plain Qt doing one everyday task, the way the PeroxIDE
// manual's samples do them with perox_ui. Each sits between "// ANCHOR: name" and
// "// ANCHOR_END: name" in samples.cpp, and the app shows that text beside its Run button
// (snippets.cpp reads it from the source compiled into the app), so what you read is
// what runs.
#pragma once

#include <QImage>
#include <QString>

#include <atomic>
#include <memory>

class QLabel;
class QLineEdit;
class QListView;
class QPlainTextEdit;
class QProgressBar;
class QStringListModel;
class QTableView;
class QWidget;

namespace Samples {

// The widgets the samples work with, as the original's MainWindow properties.
struct Ui
{
    QWidget *window = nullptr;
    QLineEdit *name = nullptr;
    QLabel *greeting = nullptr, *status = nullptr, *picture = nullptr;
    QProgressBar *progress = nullptr;
    QPlainTextEdit *text = nullptr;
    QTableView *people = nullptr;
    QListView *names = nullptr;
    QWidget *chart = nullptr;
};

void greet(const Ui &ui);
QString formatPrice(int pence);
void report(const Ui &ui);
void countFiles(const Ui &ui, const QString &folder, std::shared_ptr<std::atomic<bool>> &stop);
void drawChart(QWidget *chart, class QPainter &p);
QImage gradient(int width, int height);
void showTable(const Ui &ui);
void loadPeople(const Ui &ui);
void about(const Ui &ui);
void settings(const Ui &ui);
struct Document
{
    QString path; // empty until it's first saved
    void save(const Ui &ui);
    void saveAs(const Ui &ui);
};
bool askBeforeClosing(const Ui &ui);
void openText(const Ui &ui);
void saveText(const Ui &ui);
void chooseFolder(const Ui &ui);
void names(const Ui &ui, QStringListModel *model);
void showPicture(const Ui &ui);
void useLanguage(const Ui &ui, const QString &code);
void confirmDelete(const Ui &ui);
void quit(const Ui &ui);
void oneLiners(const Ui &ui);
void custom(const Ui &ui);
QString resource(const QString &name);
void snapshot(const Ui &ui);

} // namespace Samples
