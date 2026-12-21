#include "vault.h"

#include "markdown.h"
#include "samples.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

Vault::Vault(QObject *parent)
    : QObject(parent)
{
    // Changes from other apps and devices (a sync service, another editor) show within 2 s.
    m_poll.setInterval(2000);
    connect(&m_poll, &QTimer::timeout, this, &Vault::poll);
}

QString Vault::abs(const QString &path) const
{
    return m_root + QLatin1Char('/') + path;
}

static QString readFile(const QString &file)
{
    QFile f(file);
    return f.open(QIODevice::ReadOnly | QIODevice::Text) ? QString::fromUtf8(f.readAll()) : QString();
}

void Vault::open(const QString &root)
{
    m_root = QDir::cleanPath(root);
    if (!QFileInfo::exists(m_root)) {
        QDir().mkpath(m_root);
        const QDate today = QDate::currentDate();
        for (auto [path, text] : Samples::notes()) {
            path.replace(QLatin1String("{today}"), today.toString(Qt::ISODate));
            text.replace(QLatin1String("{today}"), today.toString(Qt::ISODate));
            text.replace(QLatin1String("{title}"), Samples::dailyTitle(today));
            QDir().mkpath(QFileInfo(abs(path)).absolutePath());
            QFile f(abs(path));
            if (f.open(QIODevice::WriteOnly | QIODevice::Text))
                f.write(text.toUtf8());
        }
    }
    rescan();
    m_poll.start();
}

Note Vault::load(const QString &path) const
{
    Note n;
    n.path = path;
    n.name = QFileInfo(path).completeBaseName();
    n.folder = path.contains(QLatin1Char('/')) ? path.section(QLatin1Char('/'), 0, -2) : QString();
    n.text = readFile(abs(path));
    n.title = Markdown::title(n.text, n.name);
    n.modified = QFileInfo(abs(path)).lastModified();
    n.tags = Markdown::tags(n.text);
    n.links = Markdown::links(n.text);
    return n;
}

void Vault::rescan()
{
    m_notes.clear();
    m_stamps.clear();
    QDirIterator it(m_root, {QStringLiteral("*.md")}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString file = it.next();
        const QString path = QDir(m_root).relativeFilePath(file);
        if (path.startsWith(QLatin1Char('.')) || path.contains(QLatin1String("/.")))
            continue; // .trash, .obsidian, …
        m_notes.append(load(path));
        m_stamps.insert(path, m_notes.last().modified);
    }
    std::sort(m_notes.begin(), m_notes.end(),
              [](const Note &a, const Note &b) { return a.modified > b.modified; });
    emit changed();
}

void Vault::poll()
{
    QHash<QString, QDateTime> now;
    QDirIterator it(m_root, {QStringLiteral("*.md")}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString file = it.next();
        const QString path = QDir(m_root).relativeFilePath(file);
        if (!path.startsWith(QLatin1Char('.')) && !path.contains(QLatin1String("/.")))
            now.insert(path, it.fileInfo().lastModified());
    }
    if (now == m_stamps)
        return;
    QStringList touched;
    for (auto i = now.cbegin(); i != now.cend(); ++i) {
        if (m_stamps.value(i.key()) != i.value())
            touched.append(i.key());
    }
    rescan();
    for (const QString &path : std::as_const(touched))
        emit changedOnDisk(path);
}

const Note *Vault::note(const QString &path) const
{
    for (const Note &n : m_notes)
        if (n.path == path)
            return &n;
    return nullptr;
}

const Note *Vault::resolve(const QString &link) const
{
    const QString target = link.trimmed();
    for (const Note &n : m_notes) // an exact path first: [[Projects/Website relaunch]]
        if (n.path.compare(target + QStringLiteral(".md"), Qt::CaseInsensitive) == 0)
            return &n;
    const QString name = target.section(QLatin1Char('/'), -1);
    for (const Note &n : m_notes)
        if (n.name.compare(name, Qt::CaseInsensitive) == 0)
            return &n;
    return nullptr;
}

QStringList Vault::folders() const
{
    QStringList out;
    for (const Note &n : m_notes)
        if (!n.folder.isEmpty() && !out.contains(n.folder))
            out.append(n.folder);
    out.sort(Qt::CaseInsensitive);
    return out;
}

QList<SearchHit> Vault::search(const QString &query, const QString &folder) const
{
    QStringList words;
    QStringList tagFilter;
    for (const QString &w : query.toLower().split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
        if (w.startsWith(QLatin1Char('#')) && w.size() > 1)
            tagFilter.append(w.mid(1));
        else
            words.append(w);
    }
    QList<SearchHit> hits;
    for (const Note &n : m_notes) {
        if (!folder.isEmpty() && n.folder != folder && !n.folder.startsWith(folder + QLatin1Char('/')))
            continue;
        bool ok = true;
        for (const QString &t : std::as_const(tagFilter))
            ok = ok && std::any_of(n.tags.cbegin(), n.tags.cend(), [&](const QString &x) { return x == t || x.startsWith(t + QLatin1Char('/')); });
        if (!ok)
            continue;
        const QString lowerText = n.text.toLower();
        const QString lowerTitle = n.title.toLower();
        int score = 0;
        for (int i = 0; i < words.size() && ok; ++i) {
            // Every word must appear; the last one as a prefix ("pan" finds "pancakes").
            const bool last = i == words.size() - 1;
            const QRegularExpression re(QStringLiteral("\\b") + QRegularExpression::escape(words[i])
                                        + (last ? QString() : QStringLiteral("\\b")));
            const int inText = int(lowerText.count(re));
            ok = inText > 0;
            score += inText + 10 * int(lowerTitle.count(re));
        }
        if (!ok)
            continue;
        // The snippet: the first line with the first word (or the first line of text).
        QString line;
        for (const QString &l : n.text.split(QLatin1Char('\n'))) {
            const QString t = l.trimmed();
            if (t.isEmpty() || t.startsWith(QLatin1String("# ")))
                continue;
            if (words.isEmpty() || t.contains(words.first(), Qt::CaseInsensitive)) {
                line = t;
                break;
            }
        }
        line = Markdown::plain(line).left(160).toHtmlEscaped();
        for (const QString &w : std::as_const(words)) {
            const QRegularExpression re(QStringLiteral("(\\b") + QRegularExpression::escape(w).toHtmlEscaped() + QStringLiteral("\\w*)"),
                                        QRegularExpression::CaseInsensitiveOption);
            line.replace(re, QStringLiteral("<b>\\1</b>"));
        }
        hits.append({&n, score, line});
    }
    if (!words.isEmpty())
        std::stable_sort(hits.begin(), hits.end(), [](const SearchHit &a, const SearchHit &b) { return a.score > b.score; });
    return hits;
}

QList<QPair<QString, int>> Vault::tagCounts() const
{
    QHash<QString, int> counts;
    for (const Note &n : m_notes)
        for (const QString &t : n.tags)
            ++counts[t];
    QList<QPair<QString, int>> out;
    for (auto i = counts.cbegin(); i != counts.cend(); ++i)
        out.append({i.key(), i.value()});
    std::sort(out.begin(), out.end(), [](const auto &a, const auto &b) {
        return a.second != b.second ? a.second > b.second : a.first < b.first;
    });
    return out;
}

QList<const Note *> Vault::backlinks(const Note &note) const
{
    QList<const Note *> out;
    for (const Note &n : m_notes) {
        if (n.path == note.path)
            continue;
        for (const QString &l : n.links) {
            if (resolve(l) == &note) {
                out.append(&n);
                break;
            }
        }
    }
    return out;
}

QStringList Vault::unwritten(const Note &note) const
{
    QStringList out;
    for (const QString &l : note.links)
        if (!resolve(l))
            out.append(l);
    return out;
}

QString Vault::create(const QString &link, const QString &text)
{
    QString path = link.trimmed();
    path.remove(QRegularExpression(QStringLiteral("[\\\\:*?\"<>|]")));
    if (path.isEmpty())
        path = QStringLiteral("Untitled");
    QString candidate = path + QStringLiteral(".md");
    for (int i = 2; QFileInfo::exists(abs(candidate)); ++i)
        candidate = path + QStringLiteral(" %1.md").arg(i);
    QDir().mkpath(QFileInfo(abs(candidate)).absolutePath());
    write(candidate, text.isEmpty() ? QStringLiteral("# %1\n\n").arg(QFileInfo(candidate).completeBaseName()) : text);
    rescan();
    return candidate;
}

bool Vault::write(const QString &path, const QString &text)
{
    QFile f(abs(path));
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text) || f.write(text.toUtf8()) < 0)
        return false;
    f.close();
    // Our own write is not a change from another app.
    m_stamps.insert(path, QFileInfo(abs(path)).lastModified());
    for (Note &n : m_notes) {
        if (n.path == path) {
            const QString name = n.name;
            n = load(path);
            n.name = name;
        }
    }
    return true;
}

QString Vault::rename(const QString &path, const QString &newName)
{
    const QString clean = newName.trimmed().remove(QRegularExpression(QStringLiteral("[/\\\\:*?\"<>|]")));
    const Note *n = note(path);
    if (!n || clean.isEmpty() || clean == n->name)
        return path;
    const QString oldName = n->name;
    const QString newPath = (n->folder.isEmpty() ? QString() : n->folder + QLatin1Char('/')) + clean + QStringLiteral(".md");
    if (QFileInfo::exists(abs(newPath)) || !QFile::rename(abs(path), abs(newPath)))
        return path;
    // Links to the old name now point at the new one.
    for (const Note &other : std::as_const(m_notes)) {
        if (other.path == path)
            continue;
        const QString updated = Markdown::renameLinks(other.text, oldName, clean);
        if (updated != other.text)
            write(other.path, updated);
    }
    rescan();
    return newPath;
}

bool Vault::trash(const QString &path)
{
    const QString to = abs(QStringLiteral(".trash/") + path);
    QDir().mkpath(QFileInfo(to).absolutePath());
    QFile::remove(to);
    const bool ok = QFile::rename(abs(path), to);
    rescan();
    return ok;
}

int Vault::trashCount() const
{
    int n = 0;
    QDirIterator it(abs(QStringLiteral(".trash")), QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        ++n;
    }
    return n;
}

void Vault::emptyTrash()
{
    QDir(abs(QStringLiteral(".trash"))).removeRecursively();
}

QString Vault::daily(const QDate &date)
{
    const QString path = QStringLiteral("Daily/%1.md").arg(date.toString(Qt::ISODate));
    if (note(path))
        return path;
    QDir().mkpath(abs(QStringLiteral("Daily")));
    write(path, QStringLiteral("# %1\n\n## Today\n- [ ] \n\n## Notes\n\n#daily\n").arg(Samples::dailyTitle(date)));
    rescan();
    return path;
}
