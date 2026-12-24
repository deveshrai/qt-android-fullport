// The app, as its pages see it: chats, the conversation, the models and their downloads,
// the tools, MCP servers and the project folder. The work happens on a worker thread
// (agent.h); this object keeps what's shown and saves it.
#pragma once

#include "agent.h"
#include "store.h"

#include <QAbstractListModel>
#include <QHash>
#include <QPointer>
#include <QThread>

class QNetworkAccessManager;
class QNetworkReply;
class QFile;

// The conversation as it's shown: each person's message, and each speaker's run of answers,
// tool calls and results together. Only the rows that change are updated, so a streaming
// answer doesn't rebuild the rest.
class MessageList : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Roles { MineRole = Qt::UserRole, WhoRole, MetaRole, BlocksRole, StreamingRole };
    using QAbstractListModel::QAbstractListModel;
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(m_rows.size()); }
    QVariant data(const QModelIndex &index, int role) const override;
    void setRows(const QList<QVariantMap> &rows);

private:
    QList<QVariantMap> m_rows;
};

class Assistant : public QObject
{
    Q_OBJECT

public:
    explicit Assistant(QObject *parent = nullptr);
    ~Assistant() override;

    MessageList *messages() { return &m_messages; }
    QVariantList sessions() const;
    qint64 session() const { return m_session; }
    QString chatTitle() const;
    bool busy() const { return m_busy; }
    QString status() const;
    bool ready() const;
    QString toast() const { return m_toast; }
    QVariantList models() const;
    QString modelsDir() const;
    int engine() const { return m_settings.engine; }
    void setEngine(int e);
    QString serverUrl() const { return m_settings.serverUrl; }
    void setServerUrl(const QString &u);
    QString serverModel() const { return m_settings.serverModel; }
    void setServerModel(const QString &m);
    QString serverStatus() const { return m_serverStatus; }
    double temperature() const { return m_settings.temperature; }
    void setTemperature(double t);
    bool agents() const { return m_settings.agents; }
    void setAgents(bool on);
    QVariantList tools() const;
    QVariantList servers() const;
    QString mcpStatus() const { return m_mcpStatus; }
    bool canSpawn() const;
    QString projectDir() const;
    bool projectMode() const { return m_settings.projectMode; }
    void setProjectMode(bool on);
    QString projectSummary() const;

    void send(const QString &text);
    void stop();
    void newChat();
    void openSession(qint64 id);
    void removeSession(qint64 id);
    void modelAction(int index);
    void testServer();
    void setTool(const QString &name, bool on);
    void addServer(const QString &address);
    void removeServer(int index);
    void chooseProject(const QUrl &folder);
    void copy(const QString &text);
    QString codeFileName(const QString &lang) const;
    void saveCode(const QString &text, const QUrl &to);

signals:
    void sessionsChanged();
    void busyChanged();
    void statusChanged();
    void toastChanged();
    void modelsChanged();
    void settingsChanged();
    void serverStatusChanged();
    void toolsChanged();
    void projectChanged();
    void runJob(const Job &job);
    void connectServer(const QString &address);
    void disconnectServer(const QString &address);

private:
    struct Download
    {
        QPointer<QNetworkReply> reply;
        QFile *file = nullptr;
        double progress = 0;
    };
    QString modelPath(int index) const;
    bool modelReady(int index) const;
    QList<QPair<Llm::ToolSpec, QString>> allTools() const;
    QString systemPrompt() const;
    void loadSession(qint64 id);
    void render();
    void save();
    void showToast(const QString &text);
    void finishDownload(int index);

    Store m_store;
    Settings m_settings;
    QString m_dataDir, m_modelsDir;
    MessageList m_messages;
    QList<Kept> m_shown;
    qint64 m_session = 0;
    bool m_busy = false;
    QString m_note, m_toast, m_serverStatus, m_mcpStatus;
    QList<ServerInfo> m_servers;
    QHash<int, Download> m_downloads;
    QNetworkAccessManager *m_nam = nullptr;
    QThread m_thread;
    Worker *m_worker = nullptr;
};
