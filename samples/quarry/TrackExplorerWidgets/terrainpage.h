// The activity in 3D: the ground from elevation tiles (or the track's own heights offline).
#pragma once

#include <QWidget>

class Library;
class QTimer;
class Terrain;

namespace Ui {
class TerrainPage;
}

class TerrainPage : public QWidget
{
    Q_OBJECT

public:
    explicit TerrainPage(QWidget *parent = nullptr);
    ~TerrainPage() override;
    void setLibrary(Library *library);
    void setMarker(int point);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void setFlying(bool flying);
    void load(); // only when it can be seen: the ground takes a moment
    Ui::TerrainPage *ui;
    Library *m_library = nullptr;
    Terrain *m_terrain;
    QTimer *m_fly;
};
