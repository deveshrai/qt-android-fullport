// The app's state: the inputs, the design worked out from them (it takes well under
// a millisecond, so it's done on every change), the readouts, the 3D model, and the exports.
#pragma once

#include "nozzle.h"
#include "readouts.h"
#include "scenewidget.h"
#include "solid.h"

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QUrl>

class Designer : public QObject
{
    Q_OBJECT

public:
    struct Inputs
    {
        int propellant = 0, material = 1;
        int sizeMode = 0;        // 0 by thrust, 1 by throat
        int expansionMode = 0;   // 0 best for the altitude, 1 set
        int contour = 0;         // 0 bell, 1 cone
        int cluster = 1;
        double pressure = 70, contraction = 4, lstar = 1.1; // bar, –, m
        double thrust = 50, throat = 60;                   // kN, mm
        double altitude = 0, expansion = 12;               // km, –
        double safety = 2, gap = 20;                       // –, mm between nozzles
    };

    explicit Designer(QObject *parent = nullptr);
    const Inputs &inputs() const { return m_inputs; }
    void setInputs(const Inputs &inputs);

    void setView(SceneWidget *v);
    QStringList propellants() const;
    QStringList materials() const;
    QString summary() const { return m_summary; }
    QString propellantInfo() const { return m_propellantInfo; }
    QList<Reading> performance() const { return m_performance; }
    QList<Reading> geometry() const { return m_geometry; }
    QList<Reading> structure() const { return m_structure; }
    QString warning() const { return m_warning; }
    const Nozzle::Design &design() const { return m_design; }

    QString suggestedName(const QString &ext) const;
    void save(const QString &kind, const QUrl &file); // "stl", "step" or "csv"
    void resetView();
    bool exportTo(const QString &folder); // all three, for scripts

signals:
    void designChanged();
    void toast(const QString &text);

private:
    void update();
    void show3d();
    Solid::Mesh clusterMesh(int segments, int points) const;
    std::vector<std::pair<double, double>> engines() const; // where each one goes, (y, z), mm
    QByteArray csv() const;

    QPointer<SceneWidget> m_view;
    Nozzle::Design m_design;
    Inputs m_inputs;
    QString m_summary, m_propellantInfo, m_warning;
    QList<Reading> m_performance, m_geometry, m_structure;
    int m_revision = 0;
};
