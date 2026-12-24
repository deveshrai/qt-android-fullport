// The elevation profile, linked to the map: drag along it and the point moves on the map,
// with its distance, height, time and heart rate.
#pragma once

#include <QVariantList>
#include <QWidget>

class Library;

class ProfileView : public QWidget
{
    Q_OBJECT

public:
    explicit ProfileView(QWidget *parent = nullptr);
    void setLibrary(Library *library);
    void setMarker(int point); // of the track; -1 none

signals:
    void moved(int point);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override { follow(event); }
    void mouseMoveEvent(QMouseEvent *event) override { follow(event); }

private:
    void follow(QMouseEvent *event);
    Library *m_library = nullptr;
    QVariantList m_rows; // Library::profile()
    int m_marker = -1;
};
