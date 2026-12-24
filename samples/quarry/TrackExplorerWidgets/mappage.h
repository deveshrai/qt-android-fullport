// The open activity: its map, colored by speed, heart rate or height, its profile, and the
// numbers, splits and heart-rate zones.
#pragma once

#include <QWidget>

class Library;

namespace Ui {
class MapPage;
}

class MapPage : public QWidget
{
    Q_OBJECT

public:
    explicit MapPage(QWidget *parent = nullptr);
    ~MapPage() override;
    void setLibrary(Library *library);
    void setMarker(int point);

signals:
    void markerMoved(int point);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void refresh();
    void colorTrack();
    Ui::MapPage *ui;
    Library *m_library = nullptr;
    bool m_sure = false; // Delete was pressed once
};
