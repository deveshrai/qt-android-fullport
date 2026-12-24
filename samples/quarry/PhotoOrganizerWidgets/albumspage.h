#ifndef ALBUMSPAGE_H
#define ALBUMSPAGE_H

#include <QWidget>

class ItemModel;
class Library;

namespace Ui {
class AlbumsPage;
}

// Albums: the favorites first, then yours, each with its newest photo as a cover.
class AlbumsPage : public QWidget
{
    Q_OBJECT

public:
    explicit AlbumsPage(QWidget *parent = nullptr);
    ~AlbumsPage() override;
    void setLibrary(Library *library);
    void setWide(bool wide);

signals:
    void opened(int album);

private:
    void refresh();

    Ui::AlbumsPage *ui;
    Library *m_library = nullptr;
    ItemModel *m_albums;
};
#endif // ALBUMSPAGE_H
