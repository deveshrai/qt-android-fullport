#ifndef LIBRARYPAGE_H
#define LIBRARYPAGE_H

#include <QVariantList>
#include <QWidget>

class Library;

namespace Ui {
class LibraryPage;
}

// The library (or an album, or the favorites): a heading per month and the photos under it, as
// many to a row as fit. Select picks several to add to an album, take out or delete.
class LibraryPage : public QWidget
{
    Q_OBJECT

public:
    explicit LibraryPage(QWidget *parent = nullptr);
    ~LibraryPage() override;
    void setLibrary(Library *library);
    void setWide(bool wide);

signals:
    void opened(int id);
    void albumWanted(const QVariantList &ids); // to put them in
    void toast(const QString &text);

private:
    void refresh();
    void arm(bool armed); // Delete asks twice
    void importPhotos();
    void addFolder();

    Ui::LibraryPage *ui;
    Library *m_library = nullptr;
    bool m_wide = true, m_armed = false;
};
#endif // LIBRARYPAGE_H
