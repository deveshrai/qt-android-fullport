// The library: every photo in your folders (and the folders inside them), newest first,
// read once and cached; favorites, albums and turns kept by the app (the photos are never
// changed); the trash, import, duplicates and the sample photos.
#pragma once

#include <QAbstractListModel>
#include <QObject>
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
    void set(QList<Row> rows);

private:
    QList<Row> m_rows;
};

class Library : public QObject
{
    Q_OBJECT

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
    // What the grid shows: -1 the library, 0 favorites, n album n.
    int scope() const { return m_scope; }
    void setScope(int scope);
    QString title() const;
    int scopeCount() const { return int(m_scoped.size()); }
    QVariantList albums() const;
    bool picking() const { return m_picking; }
    int pickedCount() const { return int(m_picked.size()); }
    QStringList folders() const;
    QString thumbsNote() const;
    QVariantList dups() const { return m_dups; }
    bool dupsBusy() const { return m_dupsBusy; }
    QString dupsNote() const { return m_dupsNote; }

    // A photo, by id (its place in the library, newest first).
    QString thumb(int id) const;
    QUrl url(int id) const;
    QVariantMap info(int id) const;
    bool isFavorite(int id) const;
    int turns(int id) const;
    // The viewer walks the grid's photos: the id at a place in it, and a photo's place.
    int idAt(int position) const;
    int positionOf(int id) const;

    void toggleFavorite(int id);
    void turn(int id);
    int trash(const QVariantList &ids);
    int addToAlbum(const QString &name, const QVariantList &ids);
    int takeOut(const QVariantList &ids); // from the album (or favorites) shown

    void startPicking();
    void stopPicking();
    void togglePicked(int id);
    bool isPicked(int id) const { return m_picked.contains(id); }
    QVariantList picked() const;

    void addFolder(const QUrl &folder);
    void removeFolder(int index);
    void rescan();
    void importFrom(const QUrl &folder);
    void clearThumbs();
    void addSamples();

    void findDuplicates();
    void setKeep(int row, bool keep);
    int trashDuplicates();

    void openExternal(int id) const;
    void reveal(int id) const;
    void openMap(int id) const;
    bool canReveal() const;

    static QString photoCount(qsizetype n); // "3 photos"
    // For the thumbnails' cache.
    static QString thumbsDir();

signals:
    void photosChanged();
    void busyChanged();
    void columnsChanged();
    void scopeChanged();
    void revisionChanged(); // a favorite, turn or album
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
    void changed();      // a favorite, turn or album: save and say so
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
