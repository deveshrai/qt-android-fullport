// The library: every photo in your folders (and the folders inside them), newest first,
// read once and cached; favourites, albums and turns kept by the app (the photos are never
// changed); the trash, import, duplicates and the sample photos. A QML singleton.
#pragma once

#include <QAbstractListModel>
#include <QObject>
#include <QQmlEngine>
#include <QSet>
#include <QSize>
#include <QStringList>
#include <QUrl>
#include <QVariant>

#include <atomic>

struct Photo
{
    QString path;
    qint64 taken = 0;       // seconds, the camera's clock read as UTC
    bool fromExif = false;
    int width = 0, height = 0; // as stored (before EXIF orientation)
    qint64 size = 0, modified = 0;
    QString camera, lens, exposure;
    int orientation = 1;
    bool hasGps = false;
    double lat = 0, lon = 0;
    QSize shown() const { return orientation >= 5 ? QSize(height, width) : QSize(width, height); }
};

struct Album
{
    QString name;
    QStringList photos; // paths
};

// The grid as rows: a heading per month, then rows of up to `columns` photos.
class PhotoRows : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role { HeaderRole = Qt::UserRole + 1, TitleRole, NoteRole, IdsRole };
    struct Row
    {
        bool header = false;
        QString title, note;
        QVariantList ids;
    };
    using QAbstractListModel::QAbstractListModel;
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(m_rows.size()); }
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void set(QList<Row> rows);

private:
    QList<Row> m_rows;
};

class Library : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int count READ count NOTIFY photosChanged)
    Q_PROPERTY(QString note READ note NOTIFY photosChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString busyNote READ busyNote NOTIFY busyChanged)
    Q_PROPERTY(PhotoRows *rows READ rows CONSTANT)
    Q_PROPERTY(int columns READ columns WRITE setColumns NOTIFY columnsChanged)
    // What the grid shows: -1 the library, 0 favourites, n album n.
    Q_PROPERTY(int scope READ scope WRITE setScope NOTIFY scopeChanged)
    Q_PROPERTY(QString title READ title NOTIFY scopeChanged)
    Q_PROPERTY(int scopeCount READ scopeCount NOTIFY scopeChanged)
    // Bumped when a favourite, turn or album changes: bindings that read it re-run.
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)
    Q_PROPERTY(QVariantList albums READ albums NOTIFY revisionChanged)
    Q_PROPERTY(bool picking READ picking NOTIFY pickedChanged)
    Q_PROPERTY(int pickedCount READ pickedCount NOTIFY pickedChanged)
    Q_PROPERTY(QStringList folders READ folders NOTIFY foldersChanged)
    Q_PROPERTY(QString thumbsNote READ thumbsNote NOTIFY thumbsChanged)
    Q_PROPERTY(QVariantList dups READ dups NOTIFY dupsChanged)
    Q_PROPERTY(bool dupsBusy READ dupsBusy NOTIFY dupsChanged)
    Q_PROPERTY(QString dupsNote READ dupsNote NOTIFY dupsChanged)

public:
    explicit Library(QObject *parent = nullptr);
    ~Library() override;

    int count() const { return int(m_photos.size()); }
    QString note() const;
    bool busy() const { return m_busy; }
    QString busyNote() const { return m_busyNote; }
    PhotoRows *rows() { return &m_rows; }
    int columns() const { return m_columns; }
    void setColumns(int columns);
    int scope() const { return m_scope; }
    void setScope(int scope);
    QString title() const;
    int scopeCount() const { return int(m_scoped.size()); }
    int revision() const { return m_revision; }
    QVariantList albums() const;
    bool picking() const { return m_picking; }
    int pickedCount() const { return int(m_picked.size()); }
    QStringList folders() const;
    QString thumbsNote() const;
    QVariantList dups() const { return m_dups; }
    bool dupsBusy() const { return m_dupsBusy; }
    QString dupsNote() const { return m_dupsNote; }

    // A photo, by id (its place in the library, newest first).
    Q_INVOKABLE QString thumb(int id) const;
    Q_INVOKABLE QUrl url(int id) const;
    Q_INVOKABLE QVariantMap info(int id) const;
    Q_INVOKABLE bool isFavorite(int id) const;
    Q_INVOKABLE int turns(int id) const;
    // The viewer walks the grid's photos: the id at a place in it, and a photo's place.
    Q_INVOKABLE int idAt(int position) const;
    Q_INVOKABLE int positionOf(int id) const;

    Q_INVOKABLE void toggleFavorite(int id);
    Q_INVOKABLE void turn(int id);
    Q_INVOKABLE int trash(const QVariantList &ids);
    Q_INVOKABLE int addToAlbum(const QString &name, const QVariantList &ids);
    Q_INVOKABLE int takeOut(const QVariantList &ids); // from the album (or favourites) shown

    Q_INVOKABLE void startPicking();
    Q_INVOKABLE void stopPicking();
    Q_INVOKABLE void togglePicked(int id);
    Q_INVOKABLE bool isPicked(int id) const { return m_picked.contains(id); }
    Q_INVOKABLE QVariantList picked() const;

    Q_INVOKABLE void addFolder(const QUrl &folder);
    Q_INVOKABLE void removeFolder(int index);
    Q_INVOKABLE void rescan();
    Q_INVOKABLE void importFrom(const QUrl &folder);
    Q_INVOKABLE void clearThumbs();
    Q_INVOKABLE void addSamples();

    Q_INVOKABLE void findDuplicates();
    Q_INVOKABLE void setKeep(int row, bool keep);
    Q_INVOKABLE int trashDuplicates();

    Q_INVOKABLE void openExternal(int id) const;
    Q_INVOKABLE void reveal(int id) const;
    Q_INVOKABLE void openMap(int id) const;
    Q_INVOKABLE bool canReveal() const;

    // For the thumbnails' cache.
    static QString thumbsDir();

signals:
    void photosChanged();
    void busyChanged();
    void columnsChanged();
    void scopeChanged();
    void revisionChanged();
    void pickedChanged();
    void foldersChanged();
    void thumbsChanged();
    void dupsChanged();
    void toast(const QString &text);

private:
    void load();
    void save() const;
    void scan(const QString &afterwards = {});
    void applyScan(QList<Photo> photos, const QString &afterwards);
    void rebuild();      // the scope's photos and the rows
    void changed();      // a favourite, turn or album: save, bump the revision
    QList<int> scopePhotos() const;
    void forget(const QString &path);
    QString tilde(const QString &path) const;
    void setBusy(bool busy, const QString &note = {});

    QString m_dir; // the app's data
    QList<Photo> m_photos;
    QHash<QString, int> m_byPath;
    QStringList m_folders;
    QSet<QString> m_favorites;
    QList<Album> m_albums;
    QHash<QString, int> m_turns;

    PhotoRows m_rows;
    int m_columns = 4;
    int m_scope = -1;
    QList<int> m_scoped;
    int m_revision = 0;
    bool m_picking = false;
    QSet<int> m_picked;
    bool m_busy = false;
    QString m_busyNote;
    QVariantList m_dups;
    bool m_dupsBusy = false;
    bool m_dupsAfterScan = false; // asked for while the folders were being read
    QString m_dupsNote;
    std::atomic<bool> m_quit{false};
    QList<QThread *> m_workers;
};
