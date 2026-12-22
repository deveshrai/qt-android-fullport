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
#include <QtQml/qqmlregistration.h>

class Store : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Bumped on every change: bindings that read the store re-evaluate.
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(QString me READ me WRITE setMe NOTIFY settingsChanged)
    Q_PROPERTY(QString folder READ folder NOTIFY settingsChanged)

public:
    explicit Store(QObject *parent = nullptr);

    int revision() const { return m_revision; }
    QString me() const { return m_me; }
    void setMe(const QString &me);
    QString folder() const { return m_folder; }

    Q_INVOKABLE QVariantList boards() const;
    Q_INVOKABLE QVariantMap board(const QString &id) const;            // columns with their cards
    Q_INVOKABLE QString newBoard(const QString &name, int templateIndex);
    Q_INVOKABLE void deleteBoard(const QString &id);
    Q_INVOKABLE void renameBoard(const QString &id, const QString &name);

    Q_INVOKABLE QString addCard(const QString &boardId, const QString &columnId, const QString &title);
    Q_INVOKABLE void updateCard(const QString &boardId, const QString &cardId, const QVariantMap &fields);
    Q_INVOKABLE void moveCard(const QString &boardId, const QString &cardId, const QString &columnId, int index);
    Q_INVOKABLE void moveCardToNextColumn(const QString &boardId, const QString &cardId, int step);
    Q_INVOKABLE void deleteCard(const QString &boardId, const QString &cardId);

    Q_INVOKABLE QString addColumn(const QString &boardId, const QString &name);
    Q_INVOKABLE void updateColumn(const QString &boardId, const QString &columnId, const QString &name, int wip);
    Q_INVOKABLE void moveColumn(const QString &boardId, const QString &columnId, int step);
    Q_INVOKABLE void deleteColumn(const QString &boardId, const QString &columnId);

    Q_INVOKABLE QVariantList myWork() const; // [{group, cards: [...]}]
    Q_INVOKABLE QString exportMarkdown(const QString &boardId);
    Q_INVOKABLE void chooseFolder(const QUrl &folder);
    Q_INVOKABLE QString memberIdForMe(const QString &boardId) const;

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
    int m_revision = 0;
};
