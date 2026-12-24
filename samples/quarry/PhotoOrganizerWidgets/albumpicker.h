#ifndef ALBUMPICKER_H
#define ALBUMPICKER_H

#include <QDialog>
#include <QVariantList>

class Library;

namespace Ui {
class AlbumPicker;
}

// Adds photos to an album: one of yours, or a new one.
class AlbumPicker : public QDialog
{
    Q_OBJECT

public:
    explicit AlbumPicker(QWidget *parent = nullptr);
    ~AlbumPicker() override;
    void ask(Library *library, const QVariantList &ids);

signals:
    void added(const QString &text);

private:
    void add(const QString &album);

    Ui::AlbumPicker *ui;
    Library *m_library = nullptr;
    QVariantList m_ids;
};
#endif // ALBUMPICKER_H
