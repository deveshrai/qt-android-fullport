// The app's state for QML: the points (as loaded and as cleaned), the mesh made from them,
// the settings, and the readouts. Loading, cleaning and meshing run on another thread with
// their progress showing; the window stays responsive.
#pragma once

#include "cloud.h"
#include "process.h"
#include "sceneview.h"

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

class Scan : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(SceneView *view READ view WRITE setView NOTIFY viewChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString busyText READ busyText NOTIFY busyChanged)
    Q_PROPERTY(double progress READ progress NOTIFY busyChanged)
    Q_PROPERTY(QString sourceName READ sourceName NOTIFY loaded)
    Q_PROPERTY(QString sourceInfo READ sourceInfo NOTIFY loaded)
    Q_PROPERTY(QStringList sampleNames READ sampleNames CONSTANT)
    Q_PROPERTY(int sample READ sample NOTIFY loaded)
    Q_PROPERTY(bool hasCloud READ hasCloud NOTIFY loaded)
    Q_PROPERTY(bool hasMesh READ hasMesh NOTIFY statsChanged)
    Q_PROPERTY(bool cleaned READ cleaned NOTIFY statsChanged)
    Q_PROPERTY(QVariantList cloudStats READ cloudStats NOTIFY statsChanged)
    Q_PROPERTY(QVariantList meshStats READ meshStats NOTIFY statsChanged)
    Q_PROPERTY(QString summary READ summary NOTIFY statsChanged)
    Q_PROPERTY(QString warning READ warning NOTIFY statsChanged)
    // Settings.
    Q_PROPERTY(double voxel MEMBER m_voxel NOTIFY settingsChanged)        // thin: one point per (× spacing); 0 keeps all
    Q_PROPERTY(int outlierK MEMBER m_outlierK NOTIFY settingsChanged)
    Q_PROPERTY(double outlierSd MEMBER m_outlierSd NOTIFY settingsChanged)
    Q_PROPERTY(int method MEMBER m_method NOTIFY settingsChanged)         // 0 closed surface, 1 terrain
    Q_PROPERTY(int resolution MEMBER m_resolution NOTIFY settingsChanged)
    Q_PROPERTY(int smoothing MEMBER m_smoothing NOTIFY settingsChanged)
    Q_PROPERTY(double pointScale READ pointScale WRITE setPointScale NOTIFY settingsChanged)
    Q_PROPERTY(int colorMode READ colorMode WRITE setColorMode NOTIFY settingsChanged) // their colours, height, normal, one colour
    Q_PROPERTY(int show READ show WRITE setShow NOTIFY settingsChanged)   // points, mesh, both

public:
    explicit Scan(QObject *parent = nullptr);
    ~Scan() override;

    SceneView *view() const { return m_view; }
    void setView(SceneView *v);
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
    QVariantList cloudStats() const { return m_cloudStats; }
    QVariantList meshStats() const { return m_meshStats; }
    QString summary() const { return m_summary; }
    QString warning() const { return m_warning; }
    double pointScale() const { return m_pointScale; }
    void setPointScale(double v);
    int colorMode() const { return m_colorMode; }
    void setColorMode(int v);
    int show() const { return m_show; }
    void setShow(int v);

    Q_INVOKABLE void loadSample(int which, bool thenMesh = false);
    Q_INVOKABLE void openFile(const QUrl &url, bool thenMesh = false);
    Q_INVOKABLE void clean();
    Q_INVOKABLE void resetCloud();
    Q_INVOKABLE void buildMesh();
    Q_INVOKABLE QString suggestedName(int kind) const; // 0 STL, 1 OBJ, 2 PLY mesh, 3 the points as PLY
    Q_INVOKABLE void save(int kind, const QUrl &file);
    Q_INVOKABLE void look(int side); // 0 fit, 1 top, 2 front, 3 side, 4 3D

signals:
    void viewChanged();
    void busyChanged();
    void loaded();
    void statsChanged();
    void settingsChanged();
    void toast(const QString &text);

private:
    struct Done;
    void start(const QString &text, std::function<std::shared_ptr<Done>(const Progress &)> work);
    void finished(std::shared_ptr<Done> done);
    void loadedCloud(Cloud cloud, const QString &name, const QString &info);
    void refresh(); // the scene and the readouts
    void updateStats();

    QPointer<SceneView> m_view;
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
    QVariantList m_cloudStats, m_meshStats;
    double m_voxel = 0, m_outlierSd = 2, m_pointScale = 1;
    int m_outlierK = 16, m_method = 0, m_resolution = 128, m_smoothing = 4, m_colorMode = 0, m_show = 0;
    int m_revision = 0;
};
