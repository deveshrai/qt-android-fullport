// The app, as the QML sees it: chats, the conversation, the models and their downloads,
// the tools, MCP servers and the project folder. The work happens on a worker thread
// (agent.h); this object keeps what's shown and saves it.
#pragma once

#include "agent.h"
#include "store.h"

#include <QAbstractListModel>
#include <QHash>
#include <QPointer>
#include <QThread>
#include <QtQml/qqmlregistration.h>

class QNetworkAccessManager;
class QNetworkReply;
class QFile;

// The conversation as it's shown: each person's message, and each speaker's run of answers,
// tool calls and results together. Only the rows that change are updated, so a streaming
// answer doesn't rebuild the rest.
class MessageList : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS
public:
    enum Roles { MineRole = Qt::UserRole, WhoRole, MetaRole, BlocksRole, StreamingRole };
    using QAbstractListModel::QAbstractListModel;
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(m_rows.size()); }
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setRows(const QList<QVariantMap> &rows);

private:
    QList<QVariantMap> m_rows;
};

class Assistant : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(MessageList *messages READ messages CONSTANT)
    Q_PROPERTY(QVariantList sessions READ sessions NOTIFY sessionsChanged)
    Q_PROPERTY(qint64 session READ session NOTIFY sessionsChanged)
    Q_PROPERTY(QString chatTitle READ chatTitle NOTIFY sessionsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY statusChanged)
    Q_PROPERTY(QString toast READ toast NOTIFY toastChanged)
    Q_PROPERTY(QVariantList models READ models NOTIFY modelsChanged)
    Q_PROPERTY(QString modelsDir READ modelsDir CONSTANT)
    Q_PROPERTY(int engine READ engine WRITE setEngine NOTIFY settingsChanged)
    Q_PROPERTY(QString serverUrl READ serverUrl WRITE setServerUrl NOTIFY settingsChanged)
    Q_PROPERTY(QString serverModel READ serverModel WRITE setServerModel NOTIFY settingsChanged)
    Q_PROPERTY(QString serverStatus READ serverStatus NOTIFY serverStatusChanged)
    Q_PROPERTY(double temperature READ temperature WRITE setTemperature NOTIFY settingsChanged)
    Q_PROPERTY(bool agents READ agents WRITE setAgents NOTIFY settingsChanged)
    Q_PROPERTY(QVariantList tools READ tools NOTIFY toolsChanged)
    Q_PROPERTY(QVariantList servers READ servers NOTIFY toolsChanged)
    Q_PROPERTY(QString mcpStatus READ mcpStatus NOTIFY toolsChanged)
    Q_PROPERTY(bool canSpawn READ canSpawn CONSTANT)
    Q_PROPERTY(QString projectDir READ projectDir NOTIFY projectChanged)
    Q_PROPERTY(bool projectMode READ projectMode WRITE setProjectMode NOTIFY projectChanged)
    Q_PROPERTY(QString projectSummary READ projectSummary NOTIFY projectChanged)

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

    Q_INVOKABLE void send(const QString &text);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void newChat();
    Q_INVOKABLE void openSession(qint64 id);
    Q_INVOKABLE void removeSession(qint64 id);
    Q_INVOKABLE void modelAction(int index);
    Q_INVOKABLE void testServer();
    Q_INVOKABLE void setTool(const QString &name, bool on);
    Q_INVOKABLE void addServer(const QString &address);
    Q_INVOKABLE void removeServer(int index);
    Q_INVOKABLE void chooseProject(const QUrl &folder);
    Q_INVOKABLE void copy(const QString &text);
    Q_INVOKABLE QString codeFileName(const QString &lang) const;
    Q_INVOKABLE void saveCode(const QString &text, const QUrl &to);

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
