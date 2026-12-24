#ifndef VIEWER_H
#define VIEWER_H

#include <QVariantList>
#include <QWidget>

class Library;

namespace Ui {
class Viewer;
}

// A photo at full size, upright. Favorite, turn, add to an album, details, delete (it asks
// twice). The arrow keys, Escape, F and I work. Details beside it on a wide screen, under it on
// a phone.
class Viewer : public QWidget
{
    Q_OBJECT

public:
    explicit Viewer(QWidget *parent = nullptr);
    ~Viewer() override;
    void setLibrary(Library *library);
    void setWide(bool wide);
    void showPhoto(int id, bool details);
    int photo() const { return m_id; }

signals:
    void closed();
    void albumWanted(const QVariantList &ids);
    void toast(const QString &text);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void refresh();
    void step(int by);
    void arm(bool armed);
    void removePhoto();

    Ui::Viewer *ui;
    Library *m_library = nullptr;
    int m_id = -1;
    bool m_armed = false;
};
#endif // VIEWER_H
