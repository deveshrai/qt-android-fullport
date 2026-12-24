#include "assistant.h"

#include "net.h"
#include "tools.h"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QLocale>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStandardPaths>
#include <QTimer>

namespace {

// The models the built-in engine can run: Qwen2.5 GGUF files from Hugging Face.
struct Model
{
    const char *name, *detail, *repo, *file;
    qint64 bytes;
};
const Model kModels[] = {
    {"Qwen2.5 0.5B Instruct", "The quickest; fine for short answers and simple tool calls", "Qwen/Qwen2.5-0.5B-Instruct-GGUF",
     "qwen2.5-0.5b-instruct-q4_k_m.gguf", 491'400'032},
    {"Qwen2.5 1.5B Instruct", "A good all-rounder that calls tools reliably", "Qwen/Qwen2.5-1.5B-Instruct-GGUF",
     "qwen2.5-1.5b-instruct-q4_k_m.gguf", 1'117'320'736},
    {"Qwen2.5 Coder 1.5B Instruct", "Tuned for code: explaining it, writing it, fixing it", "Qwen/Qwen2.5-Coder-1.5B-Instruct-GGUF",
     "qwen2.5-coder-1.5b-instruct-q4_k_m.gguf", 1'117'320'768},
    {"Qwen2.5 3B Instruct", "Smarter answers, about half the speed of 1.5B. For research only: its license rules out commercial use", "Qwen/Qwen2.5-3B-Instruct-GGUF",
     "qwen2.5-3b-instruct-q4_k_m.gguf", 2'104'932'768},
};
constexpr int kModelCount = int(std::size(kModels));

QString sizeText(qint64 bytes)
{
    return bytes >= (1 << 30) ? QStringLiteral("%1 GB").arg(bytes / double(1 << 30), 0, 'f', 1)
                              : QStringLiteral("%1 MB").arg(qRound(bytes / double(1 << 20)));
}

QString pathOf(const QUrl &url) { return url.isLocalFile() ? url.toLocalFile() : url.toString(); }

// A path as people read it: ~ for home; a picked Android folder by its name.
QString shown(const QString &path)
{
    if (path.startsWith(QLatin1String("content:")))
        return QUrl::fromPercentEncoding(path.section('/', -1).toUtf8()).section(':', -1);
    const QString home = QDir::homePath();
    return path.startsWith(home + '/') ? QStringLiteral("~") + path.mid(home.size()) : path;
}

// A message's text as blocks: prose and fenced code.
QVariantList blocks(const QString &text)
{
    QVariantList out;
    auto prose = [&](const QString &t) {
        if (!t.trimmed().isEmpty()) out.append(QVariantMap{{"kind", 0}, {"text", t.trimmed()}});
    };
    qsizetype at = 0;
    for (;;) {
        const qsizetype start = text.indexOf(QLatin1String("```"), at);
        if (start < 0) break;
        prose(text.mid(at, start - at));
        const qsizetype nl = text.indexOf('\n', start + 3);
        const QString lang = nl < 0 ? QString() : text.mid(start + 3, nl - start - 3).trimmed();
        const qsizetype body = nl < 0 ? text.size() : nl + 1;
        const qsizetype end = text.indexOf(QLatin1String("```"), body);
        QString code = text.mid(body, (end < 0 ? text.size() : end) - body);
        while (code.endsWith('\n') || code.endsWith(' ')) code.chop(1);
        out.append(QVariantMap{{"kind", 1}, {"text", code}, {"lang", lang}});
        at = end < 0 ? text.size() : end + 3;
    }
    prose(text.mid(at));
    return out;
}

QString compact(const QJsonObject &o) { return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact)); }

// The rows shown: each person's message, and each speaker's run of answers, calls and
// results together.
QList<QVariantMap> view(const QList<Kept> &shown, bool streaming)
{
    QList<QVariantMap> out;
    QString lastWho;
    for (const Kept &k : shown) {
        const Llm::Msg &m = k.msg;
        const qsizetype bar = k.meta.indexOf('|');
        const QString who = bar < 0 ? QStringLiteral("Assistant") : k.meta.left(bar);
        const QString note = bar < 0 ? (k.meta == QLatin1String("error") ? QString() : k.meta) : k.meta.mid(bar + 1);
        if (m.role == Llm::Role::User) {
            out.append(QVariantMap{{"mine", true}, {"who", QObject::tr("You")}, {"meta", QString()}, {"blocks", blocks(m.content)}});
            lastWho.clear();
            continue;
        }
        if (m.role == Llm::Role::System) continue;
        QVariantList bl;
        if (k.meta == QLatin1String("error")) {
            bl.append(QVariantMap{{"kind", 4}, {"text", m.content}});
        } else if (m.role == Llm::Role::Assistant) {
            bl = blocks(m.content);
            for (const Llm::Call &c : m.calls)
                bl.append(QVariantMap{{"kind", 2}, {"text", compact(c.args)},
                                      {"title", c.name.isEmpty() ? QObject::tr("a tool (a call it wrote wrong)") : c.name}});
        } else {
            bl.append(QVariantMap{{"kind", 3}, {"text", m.content.left(1200)},
                                  {"title", m.name.isEmpty() ? QObject::tr("a call it wrote wrong") : m.name}});
        }
        const bool same = m.role == Llm::Role::Tool || who == lastWho;
        if (same && !out.isEmpty() && !out.last().value("mine").toBool()) {
            QVariantMap &prev = out.last();
            prev["blocks"] = prev.value("blocks").toList() + bl;
            if (!note.isEmpty()) prev["meta"] = note;
        } else {
            out.append(QVariantMap{{"mine", false}, {"who", who}, {"meta", note}, {"blocks", bl}});
        }
        if (m.role == Llm::Role::Assistant) lastWho = who;
    }
    for (QVariantMap &row : out) row["streaming"] = false;
    if (streaming && !out.isEmpty() && !out.last().value("mine").toBool()) out.last()["streaming"] = true;
    return out;
}

} // namespace

// --- MessageList ---

QVariant MessageList::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size()) return {};
    const QVariantMap &r = m_rows[index.row()];
    switch (role) {
    case MineRole: return r.value("mine");
    case WhoRole: return r.value("who");
    case MetaRole: return r.value("meta");
    case BlocksRole: return r.value("blocks");
    case StreamingRole: return r.value("streaming");
    }
    return {};
}

QHash<int, QByteArray> MessageList::roleNames() const
{
    return {{MineRole, "mine"}, {WhoRole, "who"}, {MetaRole, "meta"}, {BlocksRole, "blocks"}, {StreamingRole, "streaming"}};
}

void MessageList::setRows(const QList<QVariantMap> &rows)
{
    if (rows.size() < m_rows.size()) {
        beginResetModel();
        m_rows = rows;
        endResetModel();
        return;
    }
    const qsizetype old = m_rows.size();
    for (qsizetype i = 0; i < old; ++i) {
        if (m_rows[i] != rows[i]) {
            m_rows[i] = rows[i];
            emit dataChanged(index(int(i)), index(int(i)));
        }
    }
    if (rows.size() > old) {
        beginInsertRows({}, int(old), int(rows.size() - 1));
        for (qsizetype i = old; i < rows.size(); ++i) m_rows.append(rows[i]);
        endInsertRows();
    }
}

// --- Assistant ---

Assistant::Assistant(QObject *parent) : QObject(parent), m_nam(new QNetworkAccessManager(this))
{
    qRegisterMetaType<Job>();
    qRegisterMetaType<QList<Kept>>();
    qRegisterMetaType<QList<ServerInfo>>();
    m_dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(m_dataDir);
    // ASSISTANT_MODELS points at a folder of models already downloaded elsewhere.
    m_modelsDir = qEnvironmentVariable("ASSISTANT_MODELS", m_dataDir + QStringLiteral("/models"));
    QDir().mkpath(m_modelsDir);
    m_settings = Settings::load(m_dataDir + QStringLiteral("/settings.json"));
    m_settings.model = std::clamp(m_settings.model, 0, kModelCount - 1);
    m_store.open(m_dataDir + QStringLiteral("/chats.db"));

    m_worker = new Worker;
    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(this, &Assistant::runJob, m_worker, &Worker::run);
    connect(this, &Assistant::connectServer, m_worker, &Worker::addServer);
    connect(this, &Assistant::disconnectServer, m_worker, &Worker::removeServer);
    connect(m_worker, &Worker::speaker, this, [this](const QString &who) {
        m_shown.append({Llm::Msg(Llm::Role::Assistant, QString()), who + tr("|writing…")});
        render();
    });
    connect(m_worker, &Worker::text, this, [this](const QString &t) {
        if (!m_shown.isEmpty() && m_shown.last().msg.role == Llm::Role::Assistant) {
            m_shown.last().msg.content = t;
            render();
        }
    });
    connect(m_worker, &Worker::call, this, [this](const QString &name, const QJsonObject &args) {
        // The latest answer's (results of its earlier calls may come after it).
        for (qsizetype i = m_shown.size() - 1; i >= 0; --i)
            if (m_shown[i].msg.role == Llm::Role::Assistant) {
                m_shown[i].msg.calls.append({name, args});
                break;
            }
        render();
    });
    connect(m_worker, &Worker::result, this, [this](const QString &name, const QString &text) {
        Llm::Msg t(Llm::Role::Tool, text);
        t.name = name;
        m_shown.append({t, QString()});
        render();
    });
    connect(m_worker, &Worker::note, this, [this](const QString &n) {
        m_note = n;
        emit statusChanged();
    });
    connect(m_worker, &Worker::finished, this, [this](const QList<Kept> &kept) {
        m_busy = false;
        m_note.clear();
        for (const Kept &k : kept) m_store.add(m_session, k.msg, k.meta);
        m_shown = m_store.messages(m_session);
        render();
        emit busyChanged();
        emit statusChanged();
    });
    connect(m_worker, &Worker::failed, this, [this](const QString &e) {
        m_busy = false;
        m_note.clear();
        // Drop the empty message being written; say what went wrong.
        if (!m_shown.isEmpty() && m_shown.last().msg.role == Llm::Role::Assistant && m_shown.last().msg.content.isEmpty()
            && m_shown.last().msg.calls.isEmpty())
            m_shown.removeLast();
        m_shown.append({Llm::Msg(Llm::Role::Assistant, tr("Couldn't answer: %1").arg(e)), QStringLiteral("error")});
        render();
        emit busyChanged();
        emit statusChanged();
    });
    connect(m_worker, &Worker::serversChanged, this, [this](const QList<ServerInfo> &servers, const QString &message) {
        m_servers = servers;
        if (!message.isEmpty()) m_mcpStatus = message;
        emit toolsChanged();
    });
    m_thread.start();
    for (const QString &address : std::as_const(m_settings.servers))
        emit connectServer(address);

    const QList<Session> all = m_store.sessions();
    loadSession(all.isEmpty() ? 0 : all.first().id);
}

Assistant::~Assistant()
{
    m_worker->stop = true;
    for (Download &d : m_downloads)
        if (d.reply) d.reply->abort();
    m_thread.quit();
    m_thread.wait();
}

void Assistant::save() { m_settings.save(m_dataDir + QStringLiteral("/settings.json")); }

void Assistant::render() { m_messages.setRows(view(m_shown, m_busy)); }

void Assistant::showToast(const QString &text)
{
    m_toast = text;
    emit toastChanged();
    QTimer::singleShot(3000, this, [this, text] {
        if (m_toast == text) {
            m_toast.clear();
            emit toastChanged();
        }
    });
}

void Assistant::loadSession(qint64 id)
{
    m_session = id;
    m_shown = id ? m_store.messages(id) : QList<Kept>();
    render();
    emit sessionsChanged();
}

QVariantList Assistant::sessions() const
{
    QVariantList out;
    const QDate today = QDate::currentDate();
    const QLocale locale;
    for (const Session &s : m_store.sessions()) {
        const QDateTime d = s.created.toLocalTime();
        const qint64 days = d.date().daysTo(today);
        const QString when = days == 0 ? tr("Today, %1").arg(locale.toString(d.time(), QLocale::ShortFormat))
                             : days == 1 ? tr("Yesterday")
                             : days < 7 ? locale.dayName(d.date().dayOfWeek())
                                        : locale.toString(d.date(), QStringLiteral("MMM d"));
        out.append(QVariantMap{{"id", s.id}, {"title", s.title}, {"when", when}});
    }
    return out;
}

QString Assistant::chatTitle() const
{
    for (const Session &s : m_store.sessions())
        if (s.id == m_session) return s.title;
    return tr("New chat");
}

QString Assistant::modelPath(int index) const { return m_modelsDir + QLatin1Char('/') + QLatin1String(kModels[index].file); }

bool Assistant::modelReady(int index) const { return QFileInfo(modelPath(index)).size() > 1'000'000; }

bool Assistant::ready() const
{
    return m_settings.engine != 0 || modelReady(m_settings.model);
}

QString Assistant::status() const
{
    if (m_busy) return m_note.isEmpty() ? tr("Thinking…") : m_note;
    switch (m_settings.engine) {
    case 0: {
        const QString name = QLatin1String(kModels[m_settings.model].name);
        return modelReady(m_settings.model) ? tr("%1 · on this device").arg(name) : tr("%1: download it (Model tab)").arg(name);
    }
    case 1: return tr("Ollama · %1").arg(m_settings.serverModel);
    default: return tr("Server · %1").arg(m_settings.serverModel);
    }
}

QVariantList Assistant::models() const
{
    QVariantList out;
    for (int i = 0; i < kModelCount; ++i) {
        const bool ready = modelReady(i);
        const auto dl = m_downloads.constFind(i);
        out.append(QVariantMap{{"name", QLatin1String(kModels[i].name)}, {"detail", QLatin1String(kModels[i].detail)},
                               {"size", sizeText(kModels[i].bytes)},
                               // 0 download, 1 downloading, 2 ready
                               {"state", dl != m_downloads.cend() ? 1 : ready ? 2 : 0},
                               {"progress", dl != m_downloads.cend() ? dl->progress : 0.0},
                               {"active", ready && m_settings.model == i && m_settings.engine == 0}});
    }
    return out;
}

QString Assistant::modelsDir() const { return shown(m_modelsDir); }

void Assistant::setEngine(int e)
{
    if (e == m_settings.engine) return;
    m_settings.engine = std::clamp(e, 0, 2);
    if (e == 1 && !m_settings.serverUrl.contains(QLatin1String("11434")))
        m_settings.serverUrl = QStringLiteral("http://127.0.0.1:11434");
    else if (e == 2 && m_settings.serverUrl.contains(QLatin1String("11434")))
        m_settings.serverUrl = QStringLiteral("http://127.0.0.1:8080");
    m_serverStatus.clear();
    save();
    emit settingsChanged();
    emit serverStatusChanged();
    emit modelsChanged();
    emit statusChanged();
}

void Assistant::setServerUrl(const QString &u)
{
    if (u.trimmed() == m_settings.serverUrl) return;
    m_settings.serverUrl = u.trimmed();
    save();
    emit settingsChanged();
}

void Assistant::setServerModel(const QString &m)
{
    if (m.trimmed() == m_settings.serverModel) return;
    m_settings.serverModel = m.trimmed();
    save();
    emit settingsChanged();
    emit statusChanged();
}

void Assistant::setTemperature(double t)
{
    t = qRound(t * 10) / 10.0;
    if (qFuzzyCompare(t, m_settings.temperature)) return;
    m_settings.temperature = t;
    save();
    emit settingsChanged();
}

void Assistant::setAgents(bool on)
{
    if (on == m_settings.agents) return;
    m_settings.agents = on;
    save();
    emit settingsChanged();
}

QList<QPair<Llm::ToolSpec, QString>> Assistant::allTools() const
{
    const bool project = m_settings.projectMode && !m_settings.projectDir.isEmpty();
    QList<QPair<Llm::ToolSpec, QString>> out;
    for (const Llm::ToolSpec &t : Tools::general())
        // In project mode, the web reader only tempts a small model away from the files.
        if (!(project && t.name == QLatin1String("read_web_page"))) out.append({t, tr("built in")});
    if (project)
        for (const Llm::ToolSpec &t : Tools::project()) out.append({t, tr("project")});
    for (const ServerInfo &s : m_servers)
        for (Llm::ToolSpec t : s.tools) {
            t.name = Mcp::exposed(s.name, t.name);
            out.append({t, s.name});
        }
    return out;
}

QVariantList Assistant::tools() const
{
    QVariantList out;
    for (const auto &[t, source] : allTools())
        out.append(QVariantMap{{"name", t.name}, {"detail", t.description.left(120)}, {"source", source},
                               {"on", !m_settings.disabledTools.contains(t.name)}});
    return out;
}

QVariantList Assistant::servers() const
{
    QVariantList out;
    for (const ServerInfo &s : m_servers)
        out.append(QVariantMap{{"name", s.name}, {"address", s.address.section(' ', 0, 0)}, {"tools", s.tools.size()}});
    return out;
}

bool Assistant::canSpawn() const { return Mcp::canSpawn(); }

QString Assistant::projectDir() const { return m_settings.projectDir.isEmpty() ? QString() : shown(m_settings.projectDir); }

QString Assistant::projectSummary() const
{
    if (m_settings.projectDir.isEmpty()) return tr("Choose a folder to talk about its code.");
    const int n = Tools::entryCount(m_settings.projectDir);
    if (n < 0) return tr("The folder can't be read any more: choose it again.");
    return tr("%n entries at the top.", nullptr, n) + QLatin1Char(' ')
           + (m_settings.projectMode ? tr("The assistant can list, read and search its files.")
                                     : tr("Turn this on to let the assistant read them."));
}

void Assistant::setProjectMode(bool on)
{
    m_settings.projectMode = on && !m_settings.projectDir.isEmpty();
    save();
    emit projectChanged();
    emit toolsChanged();
}

void Assistant::chooseProject(const QUrl &folder)
{
    if (folder.isEmpty()) return;
    m_settings.projectDir = pathOf(folder);
    m_settings.projectMode = true;
    save();
    emit projectChanged();
    emit toolsChanged();
}

QString Assistant::systemPrompt() const
{
    QString s = QStringLiteral(
                    "You are a helpful assistant running on the user's own device. Today is %1. Be clear and concise; use Markdown "
                    "code blocks for code. Use a tool when it helps. For any arithmetic, even adding two numbers, call the calculator: "
                    "don't work it out yourself. Never guess what a tool will return: call it, then answer from its result. If a "
                    "result doesn't answer the question yet, call another tool; don't ask the user for what a tool can find. If a call "
                    "fails, fix it and try again.")
                    .arg(QLocale(QLocale::English).toString(QDate::currentDate(), QStringLiteral("dddd, MMMM d, yyyy")));
    if (m_settings.projectMode && !m_settings.projectDir.isEmpty())
        s += QStringLiteral("\n\nYou are the project assistant for a folder of code. Look at the files with list_files, read_file and "
                            "search_files before answering about them; say which files you looked at.\n\n")
             + Tools::overview(m_settings.projectDir);
    return s;
}

void Assistant::send(const QString &textIn)
{
    const QString text = textIn.trimmed();
    if (m_busy || text.isEmpty()) return;
    if (!m_session) m_session = m_store.newSession(text.left(48));
    const Llm::Msg user(Llm::Role::User, text);
    m_store.add(m_session, user, QString());
    m_shown.append({user, QString()});

    Job job;
    job.engine = m_settings.engine;
    if (modelReady(m_settings.model)) {
        job.modelPath = modelPath(m_settings.model);
        job.modelName = QLatin1String(kModels[m_settings.model].name);
    }
    job.serverUrl = m_settings.serverUrl;
    job.serverModel = m_settings.serverModel;
    job.history.append(Llm::Msg(Llm::Role::System, systemPrompt()));
    for (const Kept &k : std::as_const(m_shown))
        if (k.meta != QLatin1String("error")) job.history.append(k.msg);
    // At most 24: a long list of tools fills a small model's prompt.
    for (const auto &[t, source] : allTools())
        if (!m_settings.disabledTools.contains(t.name) && job.tools.size() < 24) job.tools.append(t);
    if (m_settings.projectMode) job.project = m_settings.projectDir;
    job.agents = m_settings.agents;
    job.opts = {m_settings.temperature, m_settings.maxTokens};

    m_busy = true;
    m_worker->stop = false;
    render();
    emit busyChanged();
    emit statusChanged();
    emit sessionsChanged();
    emit runJob(job);
}

void Assistant::stop() { m_worker->stop = true; }

void Assistant::newChat()
{
    if (!m_busy) loadSession(0);
}

void Assistant::openSession(qint64 id)
{
    if (!m_busy) loadSession(id);
}

void Assistant::removeSession(qint64 id)
{
    if (m_busy) return;
    m_store.remove(id);
    if (id == m_session) {
        const QList<Session> all = m_store.sessions();
        loadSession(all.isEmpty() ? 0 : all.first().id);
    } else {
        emit sessionsChanged();
    }
}

void Assistant::modelAction(int i)
{
    if (i < 0 || i >= kModelCount) return;
    if (m_downloads.contains(i)) { // downloading: stop
        if (m_downloads[i].reply) m_downloads[i].reply->abort();
        return;
    }
    if (modelReady(i)) {
        m_settings.model = i;
        m_settings.engine = 0;
        save();
        emit settingsChanged();
        emit modelsChanged();
        emit statusChanged();
        showToast(tr("Using %1").arg(QLatin1String(kModels[i].name)));
        return;
    }
    // Downloaded into a .part file that's renamed when complete, so a broken download is
    // never taken for a model.
    auto *file = new QFile(modelPath(i) + QStringLiteral(".part"), this);
    if (!file->open(QIODevice::WriteOnly)) {
        showToast(tr("Couldn't write in %1").arg(shown(m_modelsDir)));
        delete file;
        return;
    }
    QNetworkRequest req(QUrl(QStringLiteral("https://huggingface.co/%1/resolve/main/%2")
                                 .arg(QLatin1String(kModels[i].repo), QLatin1String(kModels[i].file))));
    req.setHeader(QNetworkRequest::UserAgentHeader, Net::userAgent);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = m_nam->get(req);
    m_downloads.insert(i, {reply, file, 0});
    connect(reply, &QNetworkReply::readyRead, this, [reply, file] { file->write(reply->readAll()); });
    connect(reply, &QNetworkReply::downloadProgress, this, [this, i](qint64 got, qint64 total) {
        if (total <= 0) total = kModels[i].bytes;
        const double p = double(got) / double(total);
        if (std::abs(p - m_downloads[i].progress) >= 0.005) {
            m_downloads[i].progress = p;
            emit modelsChanged();
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, i] { finishDownload(i); });
    emit modelsChanged();
}

void Assistant::finishDownload(int i)
{
    Download d = m_downloads.take(i);
    QNetworkReply *reply = d.reply;
    d.file->write(reply->readAll());
    d.file->close();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() == QNetworkReply::NoError && status < 400 && d.file->size() > 1'000'000) {
        QFile::remove(modelPath(i));
        d.file->rename(modelPath(i));
        m_settings.model = i;
        m_settings.engine = 0;
        save();
        emit settingsChanged();
        showToast(tr("%1 is ready").arg(QLatin1String(kModels[i].name)));
    } else {
        d.file->remove();
        if (reply->error() != QNetworkReply::OperationCanceledError)
            showToast(tr("Couldn't download it: %1").arg(reply->errorString()));
    }
    d.file->deleteLater();
    reply->deleteLater();
    emit modelsChanged();
    emit statusChanged();
}

void Assistant::testServer()
{
    m_serverStatus = tr("Trying…");
    emit serverStatusChanged();
    const QString url = m_settings.serverUrl, model = m_settings.serverModel;
    const bool isOllama = m_settings.engine == 1;
    // On the worker's thread: it waits for the answer.
    QMetaObject::invokeMethod(m_worker, [this, url, model, isOllama] {
        const auto [ok, message] = Llm::testServer(url, model, isOllama);
        QMetaObject::invokeMethod(this, [this, message] {
            m_serverStatus = message;
            emit serverStatusChanged();
        });
    });
}

void Assistant::setTool(const QString &name, bool on)
{
    m_settings.disabledTools.removeAll(name);
    if (!on) m_settings.disabledTools.append(name);
    save();
    emit toolsChanged();
}

void Assistant::addServer(const QString &addressIn)
{
    const QString address = addressIn.trimmed();
    if (address.isEmpty()) return;
    m_mcpStatus = tr("Connecting to %1…").arg(address.section(' ', 0, 0));
    if (!m_settings.servers.contains(address)) {
        m_settings.servers.append(address);
        save();
    }
    emit toolsChanged();
    emit connectServer(address);
}

void Assistant::removeServer(int index)
{
    if (index < 0 || index >= m_servers.size()) return;
    const QString address = m_servers[index].address;
    m_settings.servers.removeAll(address);
    save();
    emit disconnectServer(address);
}

void Assistant::copy(const QString &text)
{
    QGuiApplication::clipboard()->setText(text);
    showToast(tr("Copied"));
}

QString Assistant::codeFileName(const QString &langIn) const
{
    static const QHash<QString, QString> ext = {
        {"rust", "rs"}, {"rs", "rs"}, {"python", "py"}, {"py", "py"}, {"javascript", "js"}, {"js", "js"}, {"typescript", "ts"},
        {"ts", "ts"}, {"bash", "sh"}, {"sh", "sh"}, {"shell", "sh"}, {"json", "json"}, {"toml", "toml"}, {"html", "html"},
        {"css", "css"}, {"c", "c"}, {"cpp", "cpp"}, {"c++", "cpp"}, {"qml", "qml"}, {"cmake", "cmake"}, {"java", "java"},
        {"kotlin", "kt"}, {"go", "go"}, {"sql", "sql"}, {"yaml", "yaml"}, {"markdown", "md"}};
    return QStringLiteral("snippet.") + ext.value(langIn.toLower(), QStringLiteral("txt"));
}

void Assistant::saveCode(const QString &text, const QUrl &to)
{
    QFile f(pathOf(to));
    if (f.open(QIODevice::WriteOnly) && f.write(text.toUtf8()) >= 0)
        showToast(tr("Saved %1").arg(shown(pathOf(to))));
    else
        showToast(tr("Couldn't save it: %1").arg(f.errorString()));
}
