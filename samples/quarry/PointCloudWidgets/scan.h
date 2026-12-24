// The app's state: the points (as loaded and as cleaned), the mesh made from them,
// the settings, and the readouts. Loading, cleaning and meshing run on another thread with
// their progress showing; the window stays responsive.
#pragma once

#include "cloud.h"
#include "process.h"
#include "readouts.h"
#include "scenewidget.h"

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QUrl>

#include <functional>

class Scan : public QObject
{
    Q_OBJECT

public:
    struct Settings
    {
        double voxel = 0;       // thin: one point per (× spacing); 0 keeps all
        int outlierK = 16;
        double outlierSd = 2;
        int method = 0;         // 0 closed surface, 1 terrain
        int resolution = 128;
        int smoothing = 4;
    };

    explicit Scan(QObject *parent = nullptr);
    ~Scan() override;

    void setView(SceneWidget *v);
    bool busy() const { return !m_busyText.isEmpty(); }
    QString busyText() const { return m_busyText; }
    double progress() const { return m_progress; }
    QString sourceName() const { return m_sourceName; }
    QString sourceInfo() const { return m_sourceInfo; }
    QStringList sampleNames() const;
    int sample() const { return m_sample; }
    bool hasCloud() const { return !m_cloud.empty(); }
    bool hasMesh() const { return !m_mesh.empty(); }
    bool cleaned() const { return m_cloud.size() != m_original.size() || m_removed > 0; }
    QList<Reading> cloudStats() const { return m_cloudStats; }
    QList<Reading> meshStats() const { return m_meshStats; }
    QString summary() const { return m_summary; }
    QString warning() const { return m_warning; }
    const Settings &settings() const { return m_settings; }
    void setSettings(const Settings &settings) { m_settings = settings; }
    double pointScale() const { return m_pointScale; }
    void setPointScale(double v);
    int colorMode() const { return m_colorMode; }
    void setColorMode(int v);
    int show() const { return m_show; }
    void setShow(int v);

    void loadSample(int which, bool thenMesh = false);
    void openFile(const QUrl &url, bool thenMesh = false);
    void clean();
    void resetCloud();
    void buildMesh();
    QString suggestedName(int kind) const; // 0 STL, 1 OBJ, 2 PLY mesh, 3 the points as PLY
    void save(int kind, const QUrl &file);
    void look(int side); // 0 fit, 1 top, 2 front, 3 side, 4 3D

signals:
    void busyChanged();
    void loaded();
    void statsChanged();
    void settingsChanged(); // by the app: loading picks a method, meshing shows the mesh
    void toast(const QString &text);

private:
    struct Done;
    void start(const QString &text, std::function<std::shared_ptr<Done>(const Progress &)> work);
    void finished(std::shared_ptr<Done> done);
    void loadedCloud(Cloud cloud, const QString &name, const QString &info);
    void refresh(); // the scene and the readouts
    void updateStats();

    QPointer<SceneWidget> m_view;
    Cloud m_cloud, m_original;
    Mesh m_mesh;
    float m_spacing = 0;
    size_t m_removed = 0;
    double m_meshSecs = 0;
    QString m_busyText, m_sourceName, m_sourceInfo, m_summary, m_warning;
    double m_progress = 0;
    int m_sample = -1;
    bool m_thenMesh = false;
    int m_job = 0;
    QList<Reading> m_cloudStats, m_meshStats;
    Settings m_settings;
    double m_pointScale = 1;
    int m_colorMode = 0, m_show = 0;
    int m_revision = 0;
};
