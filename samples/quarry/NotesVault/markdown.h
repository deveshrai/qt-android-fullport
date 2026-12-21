// What the app reads from a note's Markdown: its title, tags and [[links]], and the
// Markdown the reading view shows (links, tags and tasks made clickable).
#pragma once

#include <QStringList>

namespace Markdown {

QString title(const QString &text, const QString &fallback);
QStringList tags(const QString &text);  // without '#', lower case, unique
QStringList links(const QString &text); // [[Target]] and [[Target|label]] → "Target"
// Markdown for QTextDocument::setMarkdown: [[x|y]] → [y](note:x), #tag → [#tag](tag:tag),
// "- [ ] item" on line n → "- [☐](task:n) item". Code spans and blocks are left alone.
QString forReading(const QString &text);
// One line as plain text, for snippets: no list markers, emphasis, code ticks or link syntax.
QString plain(const QString &line);
// "[[Old]]", "[[Old|label]]", "[[dir/Old]]" → the same with New.
QString renameLinks(const QString &text, const QString &oldName, const QString &newName);

} // namespace Markdown
