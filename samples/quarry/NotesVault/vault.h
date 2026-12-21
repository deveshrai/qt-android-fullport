// The vault: a folder of Markdown notes (and folders of them). Keeps an in-memory index
// for search, tags and links, notices changes made by other apps, and moves deleted notes
// to .trash.
#pragma once

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QStringList>
#include <QTimer>

struct Note
{
    QString path;  // relative to the vault, with ".md"
    QString name;  // file name without ".md": what [[links]] use
    QString folder;
    QString title;
    QString text;
    QDateTime modified;
    QStringList tags;
    QStringList links;
};

struct SearchHit
{
    const Note *note;
    int score;
    QString snippet; // HTML, matching words in bold
};

class Vault : public QObject
{
    Q_OBJECT
public:
    explicit Vault(QObject *parent = nullptr);

    QString root() const { return m_root; }
    void open(const QString &root); // creates it with the sample notes if it's new
    void rescan();

    const QList<Note> &notes() const { return m_notes; }
    const Note *note(const QString &path) const;
    const Note *resolve(const QString &link) const; // "Name" or "Folder/Name"
    QStringList folders() const;

    QList<SearchHit> search(const QString &query, const QString &folder) const;
    QList<QPair<QString, int>> tagCounts() const;
    QList<const Note *> backlinks(const Note &note) const;
    QStringList unwritten(const Note &note) const; // its links to notes that don't exist

    QString create(const QString &link, const QString &text = {}); // returns the path
    bool write(const QString &path, const QString &text);
    QString rename(const QString &path, const QString &newName); // rewrites links; new path
    bool trash(const QString &path);
    int trashCount() const;
    void emptyTrash();
    QString daily(const QDate &date); // makes or finds Daily/<date>.md

signals:
    void changed();                       // the list of notes or their texts changed
    void changedOnDisk(const QString &path); // by another app

private:
    QString abs(const QString &path) const;
    Note load(const QString &path) const;
    void poll();

    QString m_root;
    QList<Note> m_notes;
    QHash<QString, QDateTime> m_stamps; // what we last saw or wrote
    QTimer m_poll;
};
