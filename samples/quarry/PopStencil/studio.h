// The app's state for QML: the picture, its subject, the pop art and stencils made from
// it, and the settings. The slow parts (opening, finding the subject, tracing) run on
// Qt's thread pool; the results are swapped in whole, so the previews never see half.
#pragma once

#include "pop.h"
#include "segmenter.h"
#include "trace.h"

#include <QImage>
#include <QMutex>
#include <QObject>
#include <QQuickImageProvider>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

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
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool hasPicture READ hasPicture NOTIFY pictureChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY pictureChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString busyText READ busyText NOTIFY busyChanged)
    Q_PROPERTY(QString info READ info NOTIFY madeChanged)
    Q_PROPERTY(QVariantList layers READ layers NOTIFY madeChanged)
    Q_PROPERTY(double aspect READ aspect NOTIFY madeChanged)        // the pop art's width / height
    Q_PROPERTY(double stencilAspect READ stencilAspect NOTIFY madeChanged)
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)   // previews: ask again
    Q_PROPERTY(QString modelStatus READ modelStatus NOTIFY modelChanged)
    Q_PROPERTY(bool modelReady READ modelReady NOTIFY modelChanged)
    Q_PROPERTY(QVariantList palettes READ palettes CONSTANT)
    Q_PROPERTY(int palette MEMBER m_palette WRITE setPalette NOTIFY settingsChanged)
    Q_PROPERTY(int tones MEMBER m_tones WRITE setTones NOTIFY settingsChanged)
    Q_PROPERTY(bool cutOut MEMBER m_cutOut WRITE setCutOut NOTIFY settingsChanged)
    Q_PROPERTY(double sensitivity MEMBER m_sensitivity WRITE setSensitivity NOTIFY settingsChanged)
    Q_PROPERTY(double detail MEMBER m_detail WRITE setDetail NOTIFY settingsChanged)
    Q_PROPERTY(bool grid MEMBER m_grid WRITE setGrid NOTIFY settingsChanged)
    Q_PROPERTY(int view MEMBER m_view WRITE setView NOTIFY settingsChanged) // 0 original, 1 subject, 2 pop art, 3 stencils
    Q_PROPERTY(QString suggestedName READ suggestedName NOTIFY pictureChanged)

public:
    explicit Studio(QObject *parent = nullptr);
    ~Studio() override;
    static Studio *instance();

    bool hasPicture() const { return m_picture != nullptr; }
    QString fileName() const { return m_fileName; }
    bool busy() const { return !m_busyText.isEmpty(); }
    QString busyText() const { return m_busyText; }
    QString info() const { return m_info; }
    QVariantList layers() const { return m_layerCards; }
    double aspect() const;
    double stencilAspect() const;
    int revision() const { return m_revision; }
    QString modelStatus() const { return m_modelStatus; }
    bool modelReady() const { return m_segmenter != nullptr; }
    QVariantList palettes() const;
    QString suggestedName() const;

    void setPalette(int v);
    void setTones(int v);
    void setCutOut(bool v);
    void setSensitivity(double v);
    void setDetail(double v);
    void setGrid(bool v);
    void setView(int v);

    Q_INVOKABLE void open(const QUrl &url);
    Q_INVOKABLE void openSample();
    Q_INVOKABLE void autoSensitivity();
    Q_INVOKABLE bool exportSvg(const QUrl &file);
    Q_INVOKABLE bool exportStencils(const QUrl &folder);

    // For the previews (any thread).
    QImage render(const QString &id, QSize requested);

signals:
    void pictureChanged();
    void busyChanged();
    void madeChanged();
    void revisionChanged();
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
    int m_revision = 0;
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

class PopImages : public QQuickImageProvider
{
public:
    PopImages() : QQuickImageProvider(QQuickImageProvider::Image) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &requested) override;
};
