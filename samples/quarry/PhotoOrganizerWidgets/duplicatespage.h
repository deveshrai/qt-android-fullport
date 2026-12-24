#ifndef DUPLICATESPAGE_H
#define DUPLICATESPAGE_H

#include <QWidget>

class ItemModel;
class Library;

namespace Ui {
class DuplicatesPage;
}

// Duplicates: files that are the same photo, byte for byte, wherever they are. The original (the
// shortest name) is kept; the others go to the trash unless ticked.
class DuplicatesPage : public QWidget
{
    Q_OBJECT

public:
    explicit DuplicatesPage(QWidget *parent = nullptr);
    ~DuplicatesPage() override;
    void setLibrary(Library *library);
    void setWide(bool wide);

private:
    void refresh();

    Ui::DuplicatesPage *ui;
    Library *m_library = nullptr;
    ItemModel *m_copies;
    bool m_wide = true;
};
#endif // DUPLICATESPAGE_H
