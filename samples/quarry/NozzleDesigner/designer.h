// The app's state for QML: the inputs, the design worked out from them (it takes well under
// a millisecond, so it's done on every change), the readouts, the 3D model, and the exports.
#pragma once

#include "nozzle.h"
#include "sceneview.h"
#include "solid.h"

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class Designer : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(SceneView *view READ view WRITE setView NOTIFY viewChanged)
    Q_PROPERTY(QStringList propellants READ propellants CONSTANT)
    Q_PROPERTY(QStringList materials READ materials CONSTANT)
    Q_PROPERTY(QString monoFont READ monoFont CONSTANT) // the system's, for numbers
    // Inputs.
    Q_PROPERTY(int propellant MEMBER m_propellant NOTIFY inputsChanged)
    Q_PROPERTY(double pc MEMBER m_pc NOTIFY inputsChanged)
    Q_PROPERTY(double contraction MEMBER m_contraction NOTIFY inputsChanged)
    Q_PROPERTY(double lstar MEMBER m_lstar NOTIFY inputsChanged)
    Q_PROPERTY(int sizeMode MEMBER m_sizeMode NOTIFY inputsChanged)   // 0 by thrust, 1 by throat
    Q_PROPERTY(double thrust MEMBER m_thrust NOTIFY inputsChanged)    // kN
    Q_PROPERTY(double throat MEMBER m_throat NOTIFY inputsChanged)    // mm
    Q_PROPERTY(double altitude MEMBER m_altitude NOTIFY inputsChanged) // km
    Q_PROPERTY(int expMode MEMBER m_expMode NOTIFY inputsChanged)     // 0 best for the altitude, 1 set
    Q_PROPERTY(double eps MEMBER m_eps NOTIFY inputsChanged)
    Q_PROPERTY(int contour MEMBER m_contour NOTIFY inputsChanged)     // 0 bell, 1 cone
    Q_PROPERTY(int material MEMBER m_material NOTIFY inputsChanged)
    Q_PROPERTY(double safety MEMBER m_safety NOTIFY inputsChanged)
    Q_PROPERTY(int cluster MEMBER m_cluster NOTIFY inputsChanged)
    Q_PROPERTY(double spacing MEMBER m_spacing NOTIFY inputsChanged)  // mm between nozzles
    // Results.
    Q_PROPERTY(QString summary READ summary NOTIFY designChanged)
    Q_PROPERTY(QString propellantInfo READ propellantInfo NOTIFY designChanged)
    Q_PROPERTY(QVariantList performance READ performance NOTIFY designChanged)
    Q_PROPERTY(QVariantList geometry READ geometry NOTIFY designChanged)
    Q_PROPERTY(QVariantList structure READ structure NOTIFY designChanged)
    Q_PROPERTY(QString warning READ warning NOTIFY designChanged)
    Q_PROPERTY(double throatAt READ throatAt NOTIFY designChanged) // where the throat is along the nozzle, 0–1

public:
    explicit Designer(QObject *parent = nullptr);
    static Designer *instance();

    SceneView *view() const { return m_view; }
    void setView(SceneView *v);
    QStringList propellants() const;
    QStringList materials() const;
    QString monoFont() const;
    QString summary() const { return m_summary; }
    QString propellantInfo() const { return m_propellantInfo; }
    QVariantList performance() const { return m_performance; }
    QVariantList geometry() const { return m_geometry; }
    QVariantList structure() const { return m_structure; }
    QString warning() const { return m_warning; }
    double throatAt() const { return m_design.length > 0 ? m_design.xThroat / m_design.length : 0.5; }
    const Nozzle::Design &design() const { return m_design; }

    Q_INVOKABLE QString suggestedName(const QString &ext) const;
    Q_INVOKABLE void save(const QString &kind, const QUrl &file); // "stl", "step" or "csv"
    Q_INVOKABLE void resetView();
    bool exportTo(const QString &folder); // all three, for scripts

signals:
    void viewChanged();
    void inputsChanged();
    void designChanged();
    void toast(const QString &text);

private:
    void update();
    void show3d();
    Solid::Mesh clusterMesh(int segments, int points) const;
    std::vector<std::pair<double, double>> engines() const; // where each one goes, (y, z), mm
    QByteArray csv() const;

    QPointer<SceneView> m_view;
    Nozzle::Design m_design;
    int m_propellant = 0, m_sizeMode = 0, m_expMode = 0, m_contour = 0, m_material = 1, m_cluster = 1;
    double m_pc = 70, m_contraction = 4, m_lstar = 1.1, m_thrust = 50, m_throat = 60, m_altitude = 0, m_eps = 12, m_safety = 2, m_spacing = 20;
    QString m_summary, m_propellantInfo, m_warning;
    QVariantList m_performance, m_geometry, m_structure;
    int m_revision = 0;
};
