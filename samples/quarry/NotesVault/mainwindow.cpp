#include "mainwindow.h"
#include "navbar.h"

#include "markdown.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QButtonGroup>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFontDatabase>
#include <QFontInfo>
#include <QFrame>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QScrollBar>
#include <QShortcut>
#include <QSplitter>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyledItemDelegate>
#include <QTextBrowser>
#include <QTextBlock>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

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

static QToolButton *navButton(const QString &text)
{
    auto b = new QToolButton;
    b->setText(text);
    b->setCheckable(true);
    b->setAutoRaise(true);
    b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    return b;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Notes Vault"));
    resize(1200, 780);
    setStyleSheet(QStringLiteral(
        "QMainWindow, QStackedWidget > QWidget { background: #fbfaf7; color: #2b2823; }"
        "QWidget#rail { background: #f1eee8; }"
        "QWidget#rail QToolButton { padding: 10px 14px; border-radius: 8px; color: #4a453d; text-align: left; }"
        "QWidget#rail QToolButton:checked { background: #fde9d7; color: #c2410c; font-weight: 600; }"
        "QWidget#listPane { background: #f7f5f0; border-right: 1px solid #ece8e1; }"
        "QListWidget { background: #f7f5f0; border: none; outline: 0; }"
        "QLineEdit { background: white; border: 1px solid #e2ddd3; border-radius: 8px; padding: 7px 10px; }"
        "QLineEdit#title { border: none; background: transparent; font-size: 18pt; font-weight: 600; padding: 4px 0; }"
        "QToolButton#mode { padding: 6px 12px; border: 1px solid #e2ddd3; background: white; }"
        "QToolButton#mode:checked { background: #c2410c; color: white; border-color: #c2410c; }"
        "QPlainTextEdit, QTextBrowser { background: #fbfaf7; border: none; color: #2b2823; }"
        "QFrame#conflict { background: #fff4e5; border: 1px solid #f5c26b; border-radius: 8px; }"
        "QPushButton { background: #c2410c; color: white; border-radius: 8px; padding: 8px 14px; }"
        "QPushButton:pressed { background: #9a3412; }"
        "QPushButton#quiet { background: white; color: #2b2823; border: 1px solid #e2ddd3; }"));

    auto central = new QWidget;
    m_root = new QBoxLayout(QBoxLayout::LeftToRight, central);
    m_root->setContentsMargins(0, 0, 0, 0);
    m_root->setSpacing(0);

    // Navigation.
    m_rail = new QWidget;
    m_rail->setObjectName(QStringLiteral("rail"));
    m_railLayout = new QBoxLayout(QBoxLayout::TopToBottom, m_rail);
    m_railLayout->setContentsMargins(8, 12, 8, 12);
    m_railLayout->setSpacing(4);
    m_nav = new QButtonGroup(this);
    const QStringList pages = {tr("Notes"), tr("Tags"), tr("Settings")};
    for (int i = 0; i < pages.size(); ++i) {
        auto b = navButton(pages[i]);
        m_nav->addButton(b, i);
        m_railLayout->addWidget(b);
    }
    m_railLayout->addStretch();
    auto newButton = navButton(tr("+ New note"));
    m_newButton = newButton;
    newButton->setCheckable(false);
    auto todayButton = navButton(tr("Today"));
    todayButton->setCheckable(false);
    m_railLayout->addWidget(newButton);
    m_railLayout->addWidget(todayButton);
    m_root->addWidget(m_rail);

    m_pages = new QStackedWidget;
    m_pages->addWidget(buildNotesPage());
    m_pages->addWidget(buildTagsPage());
    m_pages->addWidget(buildSettingsPage());
    m_root->addWidget(m_pages, 1);

    // A phone: the pages in a bar along the bottom (as Android apps have), New note as the
    // round button above it, Today beside the search box.
    m_navBar = new NavBar;
    m_navBar->setAccent(QColor(0xc2, 0x41, 0x0c));
    m_navBar->addPage(QStringLiteral("📝"), tr("Notes"));
    m_navBar->addPage(QStringLiteral("🏷️"), tr("Tags"));
    m_navBar->addPage(QStringLiteral("⚙️"), tr("Settings"));
    m_navBar->hide();
    m_root->insertWidget(0, m_navBar); // bottom, as the root runs bottom to top on a phone
    connect(m_navBar, &NavBar::picked, this, [this](int i) { m_nav->button(i)->click(); });
    m_fab = new QToolButton(central);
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
    setCentralWidget(central);
    central->installEventFilter(this); // the round button keeps to its corner
    // The wide layout's minimum must not keep the window from narrowing to the phone one.
    layout()->setSizeConstraint(QLayout::SetNoConstraint);

    connect(m_nav, &QButtonGroup::idClicked, this, [this](int id) {
        m_pages->setCurrentIndex(id);
        m_navBar->setCurrent(id);
        updateFab();
        if (id == 1)
            refreshTags();
        if (id == 2)
            refreshSettings();
    });
    m_nav->button(0)->setChecked(true);
    connect(newButton, &QToolButton::clicked, this, [this] {
        showPage(QStringLiteral("notes"));
        openNote(m_vault.create(tr("Untitled")));
        m_title->setFocus();
        m_title->selectAll();
    });
    connect(m_fab, &QToolButton::clicked, newButton, &QToolButton::click);
    connect(m_todayInline, &QToolButton::clicked, todayButton, &QToolButton::click);
    connect(todayButton, &QToolButton::clicked, this, [this] {
        showPage(QStringLiteral("notes"));
        openNote(m_vault.daily(QDate::currentDate()));
    });

    // Saving: a moment after typing stops.
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(700);
    connect(&m_saveTimer, &QTimer::timeout, this, &MainWindow::saveNow);

    connect(&m_vault, &Vault::changed, this, &MainWindow::refreshList);
    connect(&m_vault, &Vault::changedOnDisk, this, &MainWindow::onChangedOnDisk);
    new QShortcut(QKeySequence::New, this, [newButton] { newButton->click(); });
    new QShortcut(QKeySequence::Find, this, [this] { showPage(QStringLiteral("notes")); m_search->setFocus(); });

    m_vault.open(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/Notes"));
    if (const Note *welcome = m_vault.resolve(QStringLiteral("Welcome")))
        openNote(welcome->path);
    else if (!m_vault.notes().isEmpty())
        openNote(m_vault.notes().first().path);
}

QWidget *MainWindow::buildNotesPage()
{
    auto page = new QWidget;
    m_notesLayout = new QBoxLayout(QBoxLayout::LeftToRight, page);
    m_notesLayout->setContentsMargins(0, 0, 0, 0);
    m_notesLayout->setSpacing(0);

    // The list: search, folder, notes.
    m_listPane = new QWidget;
    m_listPane->setObjectName(QStringLiteral("listPane"));
    auto lv = new QVBoxLayout(m_listPane);
    lv->setContentsMargins(10, 10, 10, 0);
    m_search = new QLineEdit;
    m_search->setPlaceholderText(tr("Search notes, or #tag"));
    m_search->setClearButtonEnabled(true);
    m_folder = new QComboBox;
    m_list = new QListWidget;
    m_list->setItemDelegate(new HtmlDelegate(m_list));
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // Rows are as tall as their text at the list's width: measure again when it changes.
    m_list->viewport()->installEventFilter(this);
    m_todayInline = new QToolButton;
    m_todayInline->setObjectName(QStringLiteral("mode"));
    m_todayInline->setText(QStringLiteral("📅 ") + tr("Today"));
    m_todayInline->hide();
    auto searchRow = new QHBoxLayout;
    searchRow->addWidget(m_search, 1);
    searchRow->addWidget(m_todayInline);
    lv->addLayout(searchRow);
    lv->addWidget(m_folder);
    lv->addWidget(m_list, 1);
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::refreshList);
    connect(m_folder, &QComboBox::currentIndexChanged, this, &MainWindow::refreshList);
    connect(m_list, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        openNote(item->data(kPathRole).toString());
    });
    m_notesLayout->addWidget(m_listPane);

    // The note.
    m_notePane = new QWidget;
    auto nv = new QVBoxLayout(m_notePane);
    nv->setContentsMargins(16, 8, 16, 8);
    auto header = new QHBoxLayout;
    m_back = new QToolButton;
    m_back->setText(QStringLiteral("‹ ") + tr("Notes"));
    m_back->setAutoRaise(true);
    connect(m_back, &QToolButton::clicked, this, [this] { showNoteOnPhone(false); });
    m_title = new QLineEdit;
    m_title->setObjectName(QStringLiteral("title"));
    m_title->setToolTip(tr("The note's file name: renaming it updates the links to it"));
    connect(m_title, &QLineEdit::editingFinished, this, [this] {
        if (m_current.isEmpty())
            return;
        saveNow();
        const QString renamed = m_vault.rename(m_current, m_title->text());
        if (renamed != m_current) {
            toast(tr("Renamed; links to it were updated."));
            openNote(renamed);
        } else if (const Note *n = m_vault.note(m_current)) {
            m_title->setText(n->name);
        }
    });
    header->addWidget(m_back);
    header->addWidget(m_title, 1);
    m_modes = new QButtonGroup(this);
    const QStringList modes = {tr("Edit"), tr("Split"), tr("Read")};
    for (int i = 0; i < 3; ++i) {
        auto b = new QToolButton;
        b->setObjectName(QStringLiteral("mode"));
        b->setText(modes[i]);
        b->setCheckable(true);
        m_modes->addButton(b, i);
        header->addWidget(b);
        if (i == 1)
            m_splitButton = b;
    }
    connect(m_modes, &QButtonGroup::idClicked, this, &MainWindow::setMode);
    auto trashButton = new QToolButton;
    trashButton->setText(tr("Delete"));
    trashButton->setAutoRaise(true);
    connect(trashButton, &QToolButton::clicked, this, [this] {
        if (m_current.isEmpty())
            return;
        m_saveTimer.stop();
        m_vault.trash(m_current);
        toast(tr("Moved to the trash (Settings › Empty the trash)."));
        m_current.clear();
        m_noteStack->setCurrentIndex(0);
        showNoteOnPhone(false);
    });
    header->addWidget(trashButton);
    nv->addLayout(header);

    // Another app changed the note while it had unsaved edits here.
    m_conflict = new QFrame;
    m_conflict->setObjectName(QStringLiteral("conflict"));
    auto cl = new QHBoxLayout(m_conflict);
    auto clabel = new QLabel(tr("This note changed on disk while you were editing it."));
    clabel->setWordWrap(true);
    auto keepMine = new QPushButton(tr("Keep mine"));
    auto useTheirs = new QPushButton(tr("Use the other version"));
    useTheirs->setObjectName(QStringLiteral("quiet"));
    cl->addWidget(clabel, 1);
    cl->addWidget(keepMine);
    cl->addWidget(useTheirs);
    m_conflict->hide();
    connect(keepMine, &QPushButton::clicked, this, [this] {
        m_conflict->hide();
        m_saved.clear(); // forces the write
        saveNow();
    });
    connect(useTheirs, &QPushButton::clicked, this, [this] {
        m_conflict->hide();
        m_saveTimer.stop();
        openNote(m_current);
    });
    nv->addWidget(m_conflict);

    m_noteStack = new QStackedWidget;
    auto empty = new QLabel(tr("Pick a note, or write a new one."));
    empty->setAlignment(Qt::AlignCenter);
    empty->setStyleSheet(QStringLiteral("color: #8a8478;"));
    m_noteStack->addWidget(empty);
    m_body = new QSplitter(Qt::Horizontal);
    m_editor = new QPlainTextEdit;
    m_editor->setTabChangesFocus(false);
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPointSizeF(QFontInfo(font()).pointSizeF()); // the font itself may be sized in pixels
    m_editor->setFont(mono);
    m_reader = new QTextBrowser;
    m_reader->setOpenLinks(false);
    m_reader->document()->setDocumentMargin(4);
    connect(m_reader, &QTextBrowser::anchorClicked, this, &MainWindow::onLink);
    m_body->addWidget(m_editor);
    m_body->addWidget(m_reader);
    m_noteStack->addWidget(m_body);
    nv->addWidget(m_noteStack, 1);
    connect(m_editor, &QPlainTextEdit::textChanged, this, [this] {
        if (m_loading)
            return;
        m_saveTimer.start();
        if (m_mode != 0)
            render();
    });
    m_notesLayout->addWidget(m_notePane, 1);
    setMode(1);
    return page;
}

QWidget *MainWindow::buildTagsPage()
{
    auto page = new QWidget;
    auto v = new QVBoxLayout(page);
    v->setContentsMargins(20, 16, 20, 16);
    auto title = new QLabel(tr("Tags"));
    title->setStyleSheet(QStringLiteral("font-size: 18pt; font-weight: 600;"));
    v->addWidget(title);
    m_tags = new QListWidget;
    m_tags->setStyleSheet(QStringLiteral("QListWidget { background: #fbfaf7; font-size: 13pt; }"
                                         "QListWidget::item { padding: 10px 4px; border-bottom: 1px solid #ece8e1; }"));
    v->addWidget(m_tags, 1);
    connect(m_tags, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        showPage(QStringLiteral("notes"));
        m_search->setText(QLatin1Char('#') + item->data(Qt::UserRole).toString());
        showNoteOnPhone(false);
    });
    return page;
}

QWidget *MainWindow::buildSettingsPage()
{
    auto page = new QWidget;
    auto v = new QVBoxLayout(page);
    v->setContentsMargins(20, 16, 20, 16);
    v->setSpacing(12);
    auto title = new QLabel(tr("Settings"));
    title->setStyleSheet(QStringLiteral("font-size: 18pt; font-weight: 600;"));
    v->addWidget(title);
    m_vaultPath = new QLabel;
    m_vaultPath->setWordWrap(true);
    m_vaultPath->setTextInteractionFlags(Qt::TextSelectableByMouse);
    v->addWidget(m_vaultPath);
    auto choose = new QPushButton(tr("Choose a folder of notes…"));
    connect(choose, &QPushButton::clicked, this, [this] {
        const QString dir = QFileDialog::getExistingDirectory(this, tr("A folder of notes"), m_vault.root());
        if (dir.isEmpty())
            return;
        saveNow();
        m_current.clear();
        m_vault.open(dir);
        m_noteStack->setCurrentIndex(0);
        refreshSettings();
        toast(tr("Opened %1").arg(QDir::toNativeSeparators(dir)));
    });
    m_emptyTrash = new QPushButton;
    m_emptyTrash->setObjectName(QStringLiteral("quiet"));
    connect(m_emptyTrash, &QPushButton::clicked, this, [this] {
        m_vault.emptyTrash();
        refreshSettings();
        toast(tr("The trash is empty."));
    });
    auto about = new QLabel(tr("Notes are plain Markdown files: open them in any editor and sync the "
                               "folder with any service. A Qt Widgets port of the PeroxIDE sample "
                               "Notes Vault. Free to use in your own apps: MIT or Apache-2.0 "
                               "license. Made with Qt, under the LGPL version 3."));
    about->setWordWrap(true);
    about->setStyleSheet(QStringLiteral("color: #8a8478;"));
    for (QWidget *w : {static_cast<QWidget *>(choose), static_cast<QWidget *>(m_emptyTrash)})
        w->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    v->addWidget(choose);
    v->addWidget(m_emptyTrash);
    v->addWidget(about);
    v->addStretch();
    return page;
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    const int em = fontMetrics().height();
    const int width = event->size().width();
    const bool roomForSplit = width >= kSplitEms * em;
    if (m_splitButton->isEnabled() != roomForSplit) {
        m_splitButton->setEnabled(roomForSplit);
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
    m_root->setDirection(narrow ? QBoxLayout::BottomToTop : QBoxLayout::LeftToRight);
    m_rail->setVisible(!narrow);
    m_navBar->setVisible(narrow);
    m_todayInline->setVisible(narrow);
    // Notes: the list beside the note, or one of them at a time.
    m_listPane->setFixedWidth(narrow ? QWIDGETSIZE_MAX : 16 * fontMetrics().height());
    if (narrow)
        m_listPane->setMinimumWidth(0);
    m_back->setVisible(narrow);
    m_splitButton->setVisible(!narrow);
    if (narrow && m_mode == 1)
        setMode(2);
    showNoteOnPhone(narrow && !m_current.isEmpty() && m_notePane->isVisible() && m_listPane->isHidden());
    if (!narrow) {
        m_listPane->show();
        m_notePane->show();
    }
    updateFab();
}

// The round New note button: on a phone, over the list of notes, above the NavBar.
void MainWindow::updateFab()
{
    const bool show = m_narrow == 1 && m_pages->currentIndex() == 0 && !m_listPane->isHidden();
    m_fab->setVisible(show);
    if (!show)
        return;
    const int e = fontMetrics().height();
    QWidget *c = centralWidget();
    m_fab->move(c->width() - m_fab->width() - e, c->height() - m_navBar->height() - m_fab->height() - e);
    m_fab->raise();
}

void MainWindow::showNoteOnPhone(bool show)
{
    if (m_narrow != 1)
        return;
    m_listPane->setVisible(!show);
    m_notePane->setVisible(show);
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
    const QString folder = m_folder->currentData().toString();
    m_folder->blockSignals(true);
    m_folder->clear();
    m_folder->addItem(tr("All folders"), QString());
    for (const QString &f : m_vault.folders())
        m_folder->addItem(f, f);
    m_folder->setCurrentIndex(qMax(0, m_folder->findData(folder)));
    m_folder->blockSignals(false);

    m_list->clear();
    const QLocale locale;
    for (const SearchHit &hit : m_vault.search(m_search->text(), m_folder->currentData().toString())) {
        const Note &n = *hit.note;
        const QString when = n.modified.date() == QDate::currentDate()
                                 ? locale.toString(n.modified.time(), QLocale::ShortFormat)
                                 : locale.toString(n.modified.date(), QLocale::ShortFormat);
        auto item = new QListWidgetItem(m_list);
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
    m_editor->setPlainText(n->text);
    m_loading = false;
    m_title->setText(n->name);
    m_conflict->hide();
    m_noteStack->setCurrentIndex(1);
    render();
    for (int i = 0; i < m_list->count(); ++i)
        m_list->item(i)->setSelected(m_list->item(i)->data(kPathRole).toString() == path);
    showNoteOnPhone(true);
}

void MainWindow::saveNow()
{
    m_saveTimer.stop();
    if (m_current.isEmpty() || m_conflict->isVisible())
        return;
    const QString text = m_editor->toPlainText();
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
    QString md = Markdown::forReading(m_editor->toPlainText());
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
    const int scroll = m_reader->verticalScrollBar()->value();
    m_reader->document()->setDefaultStyleSheet(QStringLiteral("a { color: #c2410c; text-decoration: none; }"));
    m_reader->setMarkdown(md);
    m_reader->verticalScrollBar()->setValue(scroll);
}

void MainWindow::setMode(int mode)
{
    m_mode = mode;
    m_modes->button(mode)->setChecked(true);
    m_editor->setVisible(mode != 2);
    m_reader->setVisible(mode != 0);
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
        m_search->setText(QLatin1Char('#') + target);
        showNoteOnPhone(false);
    } else {
        QDesktopServices::openUrl(url);
    }
}

void MainWindow::toggleTask(int line)
{
    QTextBlock block = m_editor->document()->findBlockByNumber(line);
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
    if (!n || n->text == m_editor->toPlainText())
        return;
    if (m_editor->toPlainText() != m_saved) {
        m_saveTimer.stop();
        m_conflict->show(); // edits here, and another version on disk: ask
    } else {
        const int pos = m_editor->textCursor().position();
        openNote(path);
        QTextCursor c = m_editor->textCursor();
        c.setPosition(qMin(pos, m_editor->document()->characterCount() - 1));
        m_editor->setTextCursor(c);
        toast(tr("Updated from disk."));
    }
}

void MainWindow::refreshTags()
{
    m_tags->clear();
    for (const auto &[tag, count] : m_vault.tagCounts()) {
        auto item = new QListWidgetItem(QStringLiteral("#%1    %2").arg(tag).arg(count), m_tags);
        item->setData(Qt::UserRole, tag);
    }
}

void MainWindow::refreshSettings()
{
    m_vaultPath->setText(tr("Notes are in <b>%1</b>").arg(QDir::toNativeSeparators(m_vault.root()).toHtmlEscaped()));
    const int n = m_vault.trashCount();
    m_emptyTrash->setText(n ? tr("Empty the trash (%n note(s))", nullptr, n) : tr("The trash is empty"));
    m_emptyTrash->setEnabled(n > 0);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == centralWidget() && event->type() == QEvent::Resize)
        updateFab();
    if (watched == m_list->viewport() && event->type() == QEvent::Resize) {
        auto resize = static_cast<QResizeEvent *>(event);
        if (resize->size().width() != resize->oldSize().width())
            QTimer::singleShot(0, m_list, [this] { emit m_list->model()->layoutChanged(); });
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    // Android's Back (or Escape) goes from a note back to the list on a phone.
    if ((event->key() == Qt::Key_Back || event->key() == Qt::Key_Escape) && m_narrow == 1 && m_notePane->isVisible()) {
        showNoteOnPhone(false);
        return;
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::toast(const QString &text)
{
    statusBar()->showMessage(text, 4000);
}
