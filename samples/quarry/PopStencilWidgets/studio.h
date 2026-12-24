// The app's state: the picture, its subject, the pop art and stencils made from
// it, and the settings. The slow parts (opening, finding the subject, tracing) run on
// Qt's thread pool; the results are swapped in whole, so the previews never see half.
#pragma once

#include "pop.h"
#include "segmenter.h"
#include "trace.h"

#include <QImage>
#include <QMutex>
#include <QObject>
#include <QUrl>
#include <QVariantList>

#include <memory>

class QNetworkAccessManager;
class QNetworkReply;

struct Picture
{
    QImage image; // RGB888, at most 1600 px a side
    QImage mask;  // Grayscale8, the same size: how likely each pixel is the subject
    bool found = false; // the mask is the model's (not the whole picture)
};

struct Made
{
    Pop::Levels levels;
    QList<Trace::Layer> layers;
};

class Studio : public QObject
{
    Q_OBJECT

public:
    explicit Studio(QObject *parent = nullptr);
    ~Studio() override;

    bool hasPicture() const { return m_picture != nullptr; }
    QString fileName() const { return m_fileName; }
    bool busy() const { return !m_busyText.isEmpty(); }
    QString busyText() const { return m_busyText; }
    QString info() const { return m_info; }
    QVariantList layers() const { return m_layerCards; }
    double aspect() const;
    double stencilAspect() const;
    QString modelStatus() const { return m_modelStatus; }
    bool modelReady() const { return m_segmenter != nullptr; }
    QVariantList palettes() const;
    QString suggestedName() const;

    int palette() const { return m_palette; }
    int tones() const { return m_tones; }
    bool cutOut() const { return m_cutOut; }
    double sensitivity() const { return m_sensitivity; }
    double detail() const { return m_detail; }
    bool grid() const { return m_grid; }
    int view() const { return m_view; } // 0 original, 1 subject, 2 pop art, 3 stencils

    void setPalette(int v);
    void setTones(int v);
    void setCutOut(bool v);
    void setSensitivity(double v);
    void setDetail(double v);
    void setGrid(bool v);
    void setView(int v);

    void open(const QUrl &url);
    void openSample();
    void autoSensitivity();
    bool exportSvg(const QUrl &file);
    bool exportStencils(const QUrl &folder);

    // A preview, no larger than `size`: "original", "subject", "pop" or "stencil/<layer>".
    QImage render(const QString &id, QSize size);

signals:
    void pictureChanged();
    void busyChanged();
    void madeChanged();
    void previewChanged(); // draw it again
    void modelChanged();
    void settingsChanged();
    void message(const QString &text); // a note for the person: saved, couldn't open…

private:
    void openFile(const QString &path, const QString &name);
    void setBusy(const QString &text);
    void loadModel();
    void downloadModel();
    void findSubject();
    void remake();
    void updateInfo();
    void touch();
    QString svg() const;
    Pop::Settings settings() const;

    std::shared_ptr<const Picture> m_picture;
    std::shared_ptr<const Made> m_made;
    mutable QMutex m_lock; // guards the two pointers for the previews
    QString m_fileName, m_busyText, m_info, m_modelStatus;
    QVariantList m_layerCards;
    int m_palette = 0, m_tones = 4, m_view = 2;
    bool m_cutOut = true, m_grid = false;
    double m_sensitivity = 0.5, m_detail = 2;

    std::shared_ptr<Segmenter> m_segmenter; // null until the model is loaded
    QMutex m_modelLock; // one inference at a time
    QNetworkAccessManager *m_net = nullptr;
    QNetworkReply *m_download = nullptr;
    bool m_loadingModel = false;
    bool m_modelFailed = false;
    int m_making = 0;          // jobs running
    bool m_remakeAgain = false; // settings changed while one ran
    int m_opening = 0;          // which open is current
};
