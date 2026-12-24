// The boards: one JSON file each, in a folder that can be shared (Dropbox, iCloud Drive,
// Syncthing…). Every column, card, person and label carries when it last changed and by
// which device; saving merges with the file's copy first, item by item, so two people
// changing different cards both keep their work. The folder is checked every 3 seconds.
#pragma once

#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariant>

class Store : public QObject
{
    Q_OBJECT
public:
    explicit Store(QObject *parent = nullptr);

    QString me() const { return m_me; }
    void setMe(const QString &me);
    QString folder() const { return m_folder; }

    QVariantList boards() const;
    QVariantMap board(const QString &id) const;            // columns with their cards
    QString newBoard(const QString &name, int templateIndex);
    void deleteBoard(const QString &id);
    void renameBoard(const QString &id, const QString &name);

    QString addCard(const QString &boardId, const QString &columnId, const QString &title);
    void updateCard(const QString &boardId, const QString &cardId, const QVariantMap &fields);
    void moveCard(const QString &boardId, const QString &cardId, const QString &columnId, int index);
    void moveCardToNextColumn(const QString &boardId, const QString &cardId, int step);
    void deleteCard(const QString &boardId, const QString &cardId);

    QString addColumn(const QString &boardId, const QString &name);
    void updateColumn(const QString &boardId, const QString &columnId, const QString &name, int wip);
    void moveColumn(const QString &boardId, const QString &columnId, int step);
    void deleteColumn(const QString &boardId, const QString &columnId);

    QVariantList myWork() const; // [{group, cards: [...]}]
    QString exportMarkdown(const QString &boardId);
    void chooseFolder(const QUrl &folder);
    QString memberIdForMe(const QString &boardId) const;

signals:
    void changed();
    void settingsChanged();

private:
    QString path(const QString &id) const;
    void loadAll();
    void save(const QString &id); // merge with the file's copy, then write
    void poll();
    void bump();
    QJsonObject stamp() const;
    QString newId() const;
    QJsonObject *find(const QString &id);
    static QJsonObject merge(const QJsonObject &mine, const QJsonObject &theirs);

    QString m_folder;
    QString m_me;
    QString m_device;
    QHash<QString, QJsonObject> m_boards;
    QHash<QString, QDateTime> m_stamps; // file times we last read or wrote
    QTimer m_poll;
};
