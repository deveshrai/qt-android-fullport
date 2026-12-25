#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "markdown.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QButtonGroup>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFontDatabase>
#include <QFontInfo>
#include <QKeyEvent>
#include <QPainter>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QScrollBar>
#include <QShortcut>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyledItemDelegate>
#include <QTextBlock>
#include <QToolButton>
#include <QUrl>

static constexpr int kHtmlRole = Qt::UserRole + 1;
static constexpr int kPathRole = Qt::UserRole + 2;
// Breakpoints in text heights, not pixels: Android's default font is far larger than a
// desktop's for the same window, so pixel breakpoints would cram the note there.
static constexpr int kNarrowEms = 40; // below: one screen at a time, tabs at the bottom
static constexpr int kSplitEms = 70;  // below: no room for Split

namespace {
// List rows as rich text: the title, where and when, and a snippet with the search words.
class HtmlDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        p->save();
        if (opt.state & QStyle::State_Selected)
            p->fillRect(opt.rect, QColor(0xfd, 0xe9, 0xd7));
        p->setPen(QColor(0xec, 0xe8, 0xe1));
        p->drawLine(opt.rect.bottomLeft(), opt.rect.bottomRight());
        QTextDocument doc;
        doc.setDefaultFont(opt.font);
        doc.setHtml(index.data(kHtmlRole).toString());
        doc.setTextWidth(opt.rect.width() - 24);
        p->translate(opt.rect.topLeft() + QPoint(12, 8));
        doc.drawContents(p);
        p->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        QTextDocument doc;
        doc.setDefaultFont(option.font);
        doc.setHtml(index.data(kHtmlRole).toString());
        // Measure at the list's real width (option.rect can be stale).
        const auto view = qobject_cast<const QAbstractItemView *>(option.widget);
        const int width = view ? view->viewport()->width() : option.rect.width();
        doc.setTextWidth(qMax(120, width - 24));
        return {width, int(doc.size().height()) + 16};
    }
};
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setStyleSheet(QStringLiteral(
        "QMainWindow, QStackedWidget > QWidget { background: #fbfaf7; color: #2b2823; }"
        "QWidget#rail { background: #f1eee8; }"
        "QWidget#rail QToolButton { padding: 10px 14px; border-radius: 8px; color: #4a453d; text-align: left; }"
        "QWidget#rail QToolButton:checked { background: #fde9d7; color: #c2410c; font-weight: 600; }"
        "QWidget#listPane { background: #f7f5f0; border-right: 1px solid #ece8e1; }"
        "QListWidget { background: #f7f5f0; border: none; outline: 0; }"
        "QLineEdit { background: white; border: 1px solid #e2ddd3; border-radius: 8px; padding: 7px 10px; }"
        "QLineEdit#title { border: none; background: transparent; font-size: 18pt; font-weight: 600; padding: 4px 0; }"
        "QToolButton[mode=\"true\"] { padding: 6px 12px; border: 1px solid #e2ddd3; background: white; }"
        "QToolButton[mode=\"true\"]:checked { background: #c2410c; color: white; border-color: #c2410c; }"
        "QPlainTextEdit, QTextBrowser { background: #fbfaf7; border: none; color: #2b2823; }"
        "QFrame#conflict { background: #fff4e5; border: 1px solid #f5c26b; border-radius: 8px; }"
        "QPushButton { background: #c2410c; color: white; border-radius: 8px; padding: 8px 14px; }"
        "QPushButton:pressed { background: #9a3412; }"
        "QPushButton[quiet=\"true\"] { background: white; color: #2b2823; border: 1px solid #e2ddd3; }"));

    // Navigation.
    m_nav = new QButtonGroup(this);
    m_nav->addButton(ui->navNotes, 0);
    m_nav->addButton(ui->navTags, 1);
    m_nav->addButton(ui->navSettings, 2);
    setUpNotes();
    setUpTags();
    setUpSettings();

    // A phone: the pages in a bar along the bottom (as Android apps have), New note as the
    // round button above it, Today beside the search box.
    ui->navBar->setAccent(QColor(0xc2, 0x41, 0x0c));
    ui->navBar->addPage(QStringLiteral("📝"), tr("Notes"));
    ui->navBar->addPage(QStringLiteral("🏷️"), tr("Tags"));
    ui->navBar->addPage(QStringLiteral("⚙️"), tr("Settings"));
    ui->navBar->hide();
    connect(ui->navBar, &NavBar::picked, this, [this](int i) { m_nav->button(i)->click(); });
    m_fab = new QToolButton(ui->centralwidget);
    m_fab->setText(QStringLiteral("+"));
    m_fab->setToolTip(tr("New note"));
    {
        const int e = fontMetrics().height();
        m_fab->setFixedSize(3 * e, 3 * e);
        m_fab->setStyleSheet(QStringLiteral("QToolButton { background: #c2410c; color: white; border: none;"
                                            " border-radius: %1px; font-size: %2px; font-weight: 600; }"
                                            "QToolButton:pressed { background: #9a3412; }")
                                 .arg(int(1.5 * e)).arg(int(1.4 * e)));
    }
    m_fab->hide();
    ui->centralwidget->installEventFilter(this); // the round button keeps to its corner
    // The wide layout's minimum must not keep the window from narrowing to the phone one.
    layout()->setSizeConstraint(QLayout::SetNoConstraint);

    connect(m_nav, &QButtonGroup::idClicked, this, [this](int id) {
        ui->pages->setCurrentIndex(id);
        ui->navBar->setCurrent(id);
        updateFab();
        if (id == 1)
            refreshTags();
        if (id == 2)
            refreshSettings();
    });
    connect(ui->newNote, &QToolButton::clicked, this, [this] {
        showPage(QStringLiteral("notes"));
        openNote(m_vault.create(tr("Untitled")));
        ui->title->setFocus();
        ui->title->selectAll();
    });
    connect(m_fab, &QToolButton::clicked, ui->newNote, &QToolButton::click);
    connect(ui->todayInline, &QToolButton::clicked, ui->today, &QToolButton::click);
    connect(ui->today, &QToolButton::clicked, this, [this] {
        showPage(QStringLiteral("notes"));
        openNote(m_vault.daily(QDate::currentDate()));
    });

    // Saving: a moment after typing stops.
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(700);
    connect(&m_saveTimer, &QTimer::timeout, this, &MainWindow::saveNow);

    connect(&m_vault, &Vault::changed, this, &MainWindow::refreshList);
    connect(&m_vault, &Vault::changedOnDisk, this, &MainWindow::onChangedOnDisk);
    new QShortcut(QKeySequence::New, this, [this] { ui->newNote->click(); });
    new QShortcut(QKeySequence::Find, this, [this] { showPage(QStringLiteral("notes")); ui->search->setFocus(); });

    m_vault.open(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/Notes"));
    if (const Note *welcome = m_vault.resolve(QStringLiteral("Welcome")))
        openNote(welcome->path);
    else if (!m_vault.notes().isEmpty())
        openNote(m_vault.notes().first().path);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setUpNotes()
{
    // The list: search, folder, notes.
    ui->list->setItemDelegate(new HtmlDelegate(ui->list));
    // Rows are as tall as their text at the list's width: measure again when it changes.
    ui->list->viewport()->installEventFilter(this);
    ui->todayInline->hide();
    connect(ui->search, &QLineEdit::textChanged, this, &MainWindow::refreshList);
    connect(ui->folder, &QComboBox::currentIndexChanged, this, &MainWindow::refreshList);
    connect(ui->list, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        openNote(item->data(kPathRole).toString());
    });

    // The note.
    connect(ui->back, &QToolButton::clicked, this, [this] { showNoteOnPhone(false); });
    connect(ui->title, &QLineEdit::editingFinished, this, [this] {
        if (m_current.isEmpty())
            return;
        saveNow();
        const QString renamed = m_vault.rename(m_current, ui->title->text());
        if (renamed != m_current) {
            toast(tr("Renamed; links to it were updated."));
            openNote(renamed);
        } else if (const Note *n = m_vault.note(m_current)) {
            ui->title->setText(n->name);
        }
    });
    m_modes = new QButtonGroup(this);
    m_modes->addButton(ui->editMode, 0);
    m_modes->addButton(ui->splitMode, 1);
    m_modes->addButton(ui->readMode, 2);
    connect(m_modes, &QButtonGroup::idClicked, this, &MainWindow::setMode);
    connect(ui->deleteNote, &QToolButton::clicked, this, [this] {
        if (m_current.isEmpty())
            return;
        m_saveTimer.stop();
        m_vault.trash(m_current);
        toast(tr("Moved to the trash (Settings › Empty the trash)."));
        m_current.clear();
        ui->noteStack->setCurrentIndex(0);
        showNoteOnPhone(false);
    });

    // Another app changed the note while it had unsaved edits here.
    ui->conflict->hide();
    connect(ui->keepMine, &QPushButton::clicked, this, [this] {
        ui->conflict->hide();
        m_saved.clear(); // forces the write
        saveNow();
    });
    connect(ui->useTheirs, &QPushButton::clicked, this, [this] {
        ui->conflict->hide();
        m_saveTimer.stop();
        openNote(m_current);
    });

    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPointSizeF(QFontInfo(font()).pointSizeF()); // the font itself may be sized in pixels
    ui->editor->setFont(mono);
    ui->reader->document()->setDocumentMargin(4);
    connect(ui->reader, &QTextBrowser::anchorClicked, this, &MainWindow::onLink);
    connect(ui->editor, &QPlainTextEdit::textChanged, this, [this] {
        if (m_loading)
            return;
        m_saveTimer.start();
        if (m_mode != 0)
            render();
    });
    setMode(1);
}

void MainWindow::setUpTags()
{
    connect(ui->tags, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        showPage(QStringLiteral("notes"));
        ui->search->setText(QLatin1Char('#') + item->data(Qt::UserRole).toString());
        showNoteOnPhone(false);
    });
}

void MainWindow::setUpSettings()
{
    connect(ui->chooseFolder, &QPushButton::clicked, this, [this] {
        const QString dir = QFileDialog::getExistingDirectory(this, tr("A folder of notes"), m_vault.root());
        if (dir.isEmpty())
            return;
        saveNow();
        m_current.clear();
        m_vault.open(dir);
        ui->noteStack->setCurrentIndex(0);
        refreshSettings();
        toast(tr("Opened %1").arg(QDir::toNativeSeparators(dir)));
    });
    connect(ui->emptyTrash, &QPushButton::clicked, this, [this] {
        m_vault.emptyTrash();
        refreshSettings();
        toast(tr("The trash is empty."));
    });
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    const int em = fontMetrics().height();
    const int width = event->size().width();
    const bool roomForSplit = width >= kSplitEms * em;
    if (ui->splitMode->isEnabled() != roomForSplit) {
        ui->splitMode->setEnabled(roomForSplit);
        if (!roomForSplit && m_mode == 1)
            setMode(2);
    }
    applyLayout(width < kNarrowEms * em);
    updateFab(); // it follows the window's corner
}

void MainWindow::applyLayout(bool narrow)
{
    if (m_narrow == int(narrow))
        return;
    m_narrow = int(narrow);
    // The rail down the left side, or (phone) the NavBar along the bottom.
    ui->rail->setVisible(!narrow);
    ui->navBar->setVisible(narrow);
    ui->todayInline->setVisible(narrow);
    // Notes: the list beside the note, or one of them at a time.
    ui->listPane->setFixedWidth(narrow ? QWIDGETSIZE_MAX : 16 * fontMetrics().height());
    if (narrow)
        ui->listPane->setMinimumWidth(0);
    ui->back->setVisible(narrow);
    ui->splitMode->setVisible(!narrow);
    if (narrow && m_mode == 1)
        setMode(2);
    showNoteOnPhone(narrow && !m_current.isEmpty() && ui->notePane->isVisible() && ui->listPane->isHidden());
    if (!narrow) {
        ui->listPane->show();
        ui->notePane->show();
    }
    updateFab();
}

// The round New note button: on a phone, over the list of notes, above the NavBar.
void MainWindow::updateFab()
{
    const bool show = m_narrow == 1 && ui->pages->currentIndex() == 0 && !ui->listPane->isHidden();
    m_fab->setVisible(show);
    if (!show)
        return;
    const int e = fontMetrics().height();
    QWidget *c = centralWidget();
    m_fab->move(c->width() - m_fab->width() - e, c->height() - ui->navBar->height() - m_fab->height() - e);
    m_fab->raise();
}

void MainWindow::showNoteOnPhone(bool show)
{
    if (m_narrow != 1)
        return;
    ui->listPane->setVisible(!show);
    if (!show)
        ui->list->setFocus(); // not the search box: that would bring the keyboard up
    ui->notePane->setVisible(show);
    updateFab();
}

void MainWindow::showPage(const QString &page)
{
    const int i = page == QLatin1String("tags") ? 1 : page == QLatin1String("settings") ? 2 : 0;
    m_nav->button(i)->click();
}

bool MainWindow::openNamedNote(const QString &name)
{
    const Note *n = m_vault.resolve(name);
    if (n)
        openNote(n->path);
    return n;
}

void MainWindow::refreshList()
{
    // Folders.
    const QString folder = ui->folder->currentData().toString();
    ui->folder->blockSignals(true);
    ui->folder->clear();
    ui->folder->addItem(tr("All folders"), QString());
    for (const QString &f : m_vault.folders())
        ui->folder->addItem(f, f);
    ui->folder->setCurrentIndex(qMax(0, ui->folder->findData(folder)));
    ui->folder->blockSignals(false);

    ui->list->clear();
    const QLocale locale;
    for (const SearchHit &hit : m_vault.search(ui->search->text(), ui->folder->currentData().toString())) {
        const Note &n = *hit.note;
        const QString when = n.modified.date() == QDate::currentDate()
                                 ? locale.toString(n.modified.time(), QLocale::ShortFormat)
                                 : locale.toString(n.modified.date(), QLocale::ShortFormat);
        auto item = new QListWidgetItem(ui->list);
        item->setData(kPathRole, n.path);
        item->setData(kHtmlRole, QStringLiteral("<div style='font-weight:600; font-size:large'>%1</div>"
                                                "<div style='color:#8a8478'>%2%3</div>"
                                                "<div style='color:#5b564d'>%4</div>")
                                     .arg(n.title.toHtmlEscaped(),
                                          n.folder.isEmpty() ? QString() : n.folder.toHtmlEscaped() + QStringLiteral(" · "),
                                          when, hit.snippet));
        if (n.path == m_current)
            item->setSelected(true);
    }
}

void MainWindow::openNote(const QString &path)
{
    if (!m_current.isEmpty() && path != m_current)
        saveNow();
    const Note *n = m_vault.note(path);
    if (!n)
        return;
    m_current = path;
    m_saved = n->text;
    m_loading = true;
    ui->editor->setPlainText(n->text);
    m_loading = false;
    ui->title->setText(n->name);
    ui->conflict->hide();
    ui->noteStack->setCurrentIndex(1);
    render();
    for (int i = 0; i < ui->list->count(); ++i)
        ui->list->item(i)->setSelected(ui->list->item(i)->data(kPathRole).toString() == path);
    showNoteOnPhone(true);
}

void MainWindow::saveNow()
{
    m_saveTimer.stop();
    if (m_current.isEmpty() || ui->conflict->isVisible())
        return;
    const QString text = ui->editor->toPlainText();
    if (text == m_saved)
        return;
    if (m_vault.write(m_current, text))
        m_saved = text;
    else
        toast(tr("Couldn't save %1").arg(m_current));
}

void MainWindow::render()
{
    const Note *n = m_vault.note(m_current);
    if (!n)
        return;
    QString md = Markdown::forReading(ui->editor->toPlainText());
    // Below the note: who links here, and links to notes not written yet.
    QStringList from;
    for (const Note *b : m_vault.backlinks(*n))
        from << QStringLiteral("[%1](note:%2)").arg(b->title, QString::fromLatin1(QUrl::toPercentEncoding(b->name)));
    QStringList todo;
    for (const QString &l : m_vault.unwritten(*n))
        todo << QStringLiteral("[%1](new:%2)").arg(l, QString::fromLatin1(QUrl::toPercentEncoding(l)));
    if (!from.isEmpty() || !todo.isEmpty())
        md += QStringLiteral("\n\n---\n\n");
    if (!from.isEmpty())
        md += QStringLiteral("**Linked from** · ") + from.join(QStringLiteral(" · ")) + QStringLiteral("\n\n");
    if (!todo.isEmpty())
        md += QStringLiteral("**Not written yet** · ") + todo.join(QStringLiteral(" · ")) + QStringLiteral("\n");
    const int scroll = ui->reader->verticalScrollBar()->value();
    ui->reader->document()->setDefaultStyleSheet(QStringLiteral("a { color: #c2410c; text-decoration: none; }"));
    ui->reader->setMarkdown(md);
    ui->reader->verticalScrollBar()->setValue(scroll);
}

void MainWindow::setMode(int mode)
{
    m_mode = mode;
    m_modes->button(mode)->setChecked(true);
    ui->editor->setVisible(mode != 2);
    ui->reader->setVisible(mode != 0);
    if (mode != 0)
        render();
}

void MainWindow::onLink(const QUrl &url)
{
    const QString scheme = url.scheme();
    const QString target = QUrl::fromPercentEncoding(url.path().toUtf8());
    if (scheme == QLatin1String("task")) {
        toggleTask(target.toInt());
    } else if (scheme == QLatin1String("note")) {
        if (!openNamedNote(target))
            openNote(m_vault.create(target)); // a link to a note not written yet writes it
    } else if (scheme == QLatin1String("new")) {
        openNote(m_vault.create(target));
        setMode(m_narrow == 1 ? 0 : 1);
    } else if (scheme == QLatin1String("tag")) {
        ui->search->setText(QLatin1Char('#') + target);
        showNoteOnPhone(false);
    } else {
        QDesktopServices::openUrl(url);
    }
}

void MainWindow::toggleTask(int line)
{
    QTextBlock block = ui->editor->document()->findBlockByNumber(line);
    if (!block.isValid())
        return;
    QString text = block.text();
    static const QRegularExpression box(QStringLiteral("\\[( |x|X)\\]"));
    const auto m = box.match(text);
    if (!m.hasMatch())
        return;
    QTextCursor c(block);
    c.setPosition(block.position() + m.capturedStart(1));
    c.setPosition(block.position() + m.capturedEnd(1), QTextCursor::KeepAnchor);
    c.insertText(m.captured(1) == QLatin1String(" ") ? QStringLiteral("x") : QStringLiteral(" "));
    saveNow();
}

void MainWindow::onChangedOnDisk(const QString &path)
{
    if (path != m_current)
        return;
    const Note *n = m_vault.note(path);
    if (!n || n->text == ui->editor->toPlainText())
        return;
    if (ui->editor->toPlainText() != m_saved) {
        m_saveTimer.stop();
        ui->conflict->show(); // edits here, and another version on disk: ask
    } else {
        const int pos = ui->editor->textCursor().position();
        openNote(path);
        QTextCursor c = ui->editor->textCursor();
        c.setPosition(qMin(pos, ui->editor->document()->characterCount() - 1));
        ui->editor->setTextCursor(c);
        toast(tr("Updated from disk."));
    }
}

void MainWindow::refreshTags()
{
    ui->tags->clear();
    for (const auto &[tag, count] : m_vault.tagCounts()) {
        auto item = new QListWidgetItem(QStringLiteral("#%1    %2").arg(tag).arg(count), ui->tags);
        item->setData(Qt::UserRole, tag);
    }
}

void MainWindow::refreshSettings()
{
    ui->vaultPath->setText(tr("Notes are in <b>%1</b>").arg(QDir::toNativeSeparators(m_vault.root()).toHtmlEscaped()));
    const int n = m_vault.trashCount();
    ui->emptyTrash->setText(n ? tr("Empty the trash (%n note(s))", nullptr, n) : tr("The trash is empty"));
    ui->emptyTrash->setEnabled(n > 0);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == centralWidget() && event->type() == QEvent::Resize)
        updateFab();
    if (watched == ui->list->viewport() && event->type() == QEvent::Resize) {
        auto resize = static_cast<QResizeEvent *>(event);
        if (resize->size().width() != resize->oldSize().width())
            QTimer::singleShot(0, ui->list, [this] { emit ui->list->model()->layoutChanged(); });
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    // Android's Back (or Escape) goes from a note back to the list on a phone.
    if ((event->key() == Qt::Key_Back || event->key() == Qt::Key_Escape) && m_narrow == 1 && ui->notePane->isVisible()) {
        showNoteOnPhone(false);
        return;
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::toast(const QString &text)
{
    statusBar()->showMessage(text, 4000);
}
