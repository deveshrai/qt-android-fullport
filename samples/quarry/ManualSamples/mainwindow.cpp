#include "mainwindow.h"

#include "snippets.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QPainter>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QScroller>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStringListModel>
#include <QTableView>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

// The canvas sample's widget: paintEvent hands its painter to the sample.
class Chart : public QWidget
{
public:
    using QWidget::QWidget;
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        Samples::drawChart(this, p);
    }
};

void fingerScroll(QAbstractScrollArea *area)
{
    QScroller::grabGesture(area->viewport(), QScroller::LeftMouseButtonGesture);
}

QLabel *wrapped(const QString &text, const QString &style = {})
{
    auto *l = new QLabel(text);
    l->setWordWrap(true);
    l->setTextInteractionFlags(Qt::TextSelectableByMouse);
    if (!style.isEmpty()) l->setStyleSheet(style);
    return l;
}

} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(tr("Manual Samples"));
    resize(1100, 760);

    // The widgets the samples use.
    m_ui.window = this;
    m_ui.name = new QLineEdit;
    m_ui.name->setPlaceholderText(tr("Your name"));
    m_ui.greeting = new QLabel;
    m_ui.status = wrapped({}, QStringLiteral("color:#475569"));
    m_ui.progress = new QProgressBar;
    m_ui.progress->setRange(0, 100);
    m_ui.text = new QPlainTextEdit;
    m_ui.text->setPlaceholderText(tr("Type something, then Save; or Open a text file."));
    m_ui.text->setMinimumHeight(fontMetrics().height() * 7);
    m_ui.people = new QTableView;
    m_ui.people->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_ui.people->verticalHeader()->hide();
    m_ui.people->setMinimumHeight(fontMetrics().height() * 8);
    m_ui.names = new QListView;
    m_ui.names->setMaximumHeight(fontMetrics().height() * 5);
    m_ui.picture = new QLabel(tr("(no picture yet)"));
    m_ui.picture->setAlignment(Qt::AlignCenter);
    m_ui.picture->setMinimumHeight(fontMetrics().height() * 10);
    m_ui.picture->setStyleSheet(QStringLiteral("background:#f1f5f9;border-radius:8px;color:#94a3b8"));
    auto *chart = new Chart;
    chart->setMinimumHeight(fontMetrics().height() * 9);
    m_ui.chart = chart;
    m_names = new QStringListModel(this);

    // The status line and progress bar, shared by the pages, live under the page.
    auto *statusBox = new QWidget;
    auto *sl = new QVBoxLayout(statusBox);
    sl->setContentsMargins(0, 0, 0, 0);
    sl->addWidget(m_ui.progress);
    sl->addWidget(m_ui.status);

    m_pages = new QStackedWidget;
    m_pages->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_topics = new QListWidget;
    m_topics->setFrameShape(QFrame::NoFrame);
    m_topics->setFocusPolicy(Qt::NoFocus);
    fingerScroll(m_topics);

    auto add = [&](const QString &title, QWidget *page) {
        m_topics->addItem(title);
        m_pages->addWidget(page);
    };
    using A = QList<Action>;

    // Window.
    {
        auto *out = new QWidget;
        auto *l = new QVBoxLayout(out);
        auto *row = new QHBoxLayout;
        row->addWidget(m_ui.name, 1);
        auto *greet = new QPushButton(tr("Greet"));
        row->addWidget(greet);
        l->addLayout(row);
        l->addWidget(m_ui.greeting);
        auto *price = new QSpinBox;
        price->setRange(0, 1000000);
        price->setValue(1999);
        price->setSuffix(tr(" pence"));
        auto *priceText = new QLabel(Samples::formatPrice(1999));
        auto *prow = new QHBoxLayout;
        prow->addWidget(price);
        prow->addWidget(priceText, 1);
        l->addLayout(prow);
        connect(greet, &QPushButton::clicked, this, [this] { Samples::greet(m_ui); });
        connect(m_ui.name, &QLineEdit::returnPressed, this, [this] { Samples::greet(m_ui); });
        connect(price, &QSpinBox::valueChanged, priceText, [priceText](int v) { priceText->setText(Samples::formatPrice(v)); });
        add(tr("A window"), topicPage(tr("A window"), tr("Widgets in a layout; a button's signal connected to a lambda that reads one widget and writes another."),
                                      {{QStringLiteral("window"), A{{tr("Greet"), [this] { Samples::greet(m_ui); }}}}}, out));
    }
    // Background work.
    {
        auto *out = new QWidget;
        auto *l = new QHBoxLayout(out);
        l->setContentsMargins(0, 0, 0, 0);
        auto *folder = new QLineEdit(QStandardPaths::writableLocation(QStandardPaths::HomeLocation));
        l->addWidget(new QLabel(tr("Folder")));
        l->addWidget(folder, 1);
        add(tr("Background work"),
            topicPage(tr("Background work"), tr("Long work on Qt's thread pool, with its progress shown and a way to stop it."),
                      {{QStringLiteral("run"), A{{tr("Report"), [this] { Samples::report(m_ui); }}}},
                       {QStringLiteral("stop"), A{{tr("Count the files"), [this, folder] { Samples::countFiles(m_ui, folder->text(), m_stop); }},
                                                  {tr("Stop"), [this] { if (m_stop) *m_stop = true; }}}}},
                      out));
    }
    // Drawing.
    {
        auto *out = new QWidget;
        auto *l = new QHBoxLayout(out);
        l->setContentsMargins(0, 0, 0, 0);
        auto *grad = new QLabel;
        grad->setMinimumSize(fontMetrics().height() * 5, fontMetrics().height() * 5);
        grad->setScaledContents(true);
        l->addWidget(m_ui.chart, 3);
        l->addWidget(grad, 1);
        add(tr("Drawing"), topicPage(tr("Drawing"), tr("QPainter, on a widget or into an image; and an image made pixel by pixel."),
                                     {{QStringLiteral("chart"), A{{tr("Draw"), [this] { m_ui.chart->update(); }}}},
                                      {QStringLiteral("rgba"), A{{tr("Make it"), [grad] { grad->setPixmap(QPixmap::fromImage(Samples::gradient(160, 160))); }}}}},
                                     out));
    }
    // Data.
    add(tr("Tables and SQLite"), topicPage(tr("Tables and SQLite"), tr("A model shown by a table view; SQLite through Qt SQL, with a table bound to a query."),
                                           {{QStringLiteral("table"), A{{tr("Show the table"), [this] { Samples::showTable(m_ui); }}}},
                                            {QStringLiteral("database"), A{{tr("Load from SQLite"), [this] { Samples::loadPeople(m_ui); }}}}},
                                           m_ui.people));
    // Dialogs.
    add(tr("Dialogs"), topicPage(tr("Dialogs"), tr("An About box, and a dialog of your own that hands back what was typed."),
                                 {{QStringLiteral("about"), A{{tr("About"), [this] { Samples::about(m_ui); }}}},
                                  {QStringLiteral("settings"), A{{tr("Settings…"), [this] { Samples::settings(m_ui); }}}}},
                                 nullptr));
    // Documents.
    add(tr("Documents"), topicPage(tr("Documents"), tr("Save and Save As, and asking about unsaved changes before closing."),
                                   {{QStringLiteral("save"), A{{tr("Save"), [this] { m_document.save(m_ui); }}, {tr("Save As…"), [this] { m_document.saveAs(m_ui); }}}},
                                    {QStringLiteral("close"), A{{tr("Try closing"), [this] { if (Samples::askBeforeClosing(m_ui)) m_ui.status->setText(tr("It would close now")); }}}}},
                                   m_ui.text));
    // Files.
    add(tr("Files and folders"), topicPage(tr("Files and folders"), tr("The system's own Open, Save and folder pickers (on Android, its document picker)."),
                                           {{QStringLiteral("open"), A{{tr("Open…"), [this] { Samples::openText(m_ui); }}}},
                                            {QStringLiteral("save_as"), A{{tr("Save As…"), [this] { Samples::saveText(m_ui); }}}},
                                            {QStringLiteral("folder"), A{{tr("Choose a folder…"), [this] { Samples::chooseFolder(m_ui); }}}}},
                                           nullptr));
    // Models, pictures, languages.
    {
        auto *out = new QWidget;
        auto *l = new QVBoxLayout(out);
        l->setContentsMargins(0, 0, 0, 0);
        l->addWidget(m_ui.names);
        l->addWidget(m_ui.picture);
        add(tr("Lists, pictures, languages"),
            topicPage(tr("Lists, pictures, languages"), tr("A list model the view follows; a picture chosen at run time; switching the language."),
                      {{QStringLiteral("list_model"), A{{tr("Run"), [this] { Samples::names(m_ui, m_names); }}}},
                       {QStringLiteral("load_image"), A{{tr("Open a picture…"), [this] { Samples::showPicture(m_ui); }}}},
                       {QStringLiteral("language"), A{{tr("Use French"), [this] { Samples::useLanguage(m_ui, QStringLiteral("fr")); }}}}},
                      out));
    }
    // Message boxes.
    add(tr("Message boxes"), topicPage(tr("Message boxes"), tr("Asking, warning and telling: QMessageBox's one-liners, and one with buttons of your own."),
                                       {{QStringLiteral("confirm"), A{{tr("Delete…"), [this] { Samples::confirmDelete(m_ui); }}}},
                                        {QStringLiteral("ask_cancel"), A{{tr("Quit…"), [this] { Samples::quit(m_ui); }}}},
                                        {QStringLiteral("one_liners"), A{{tr("Show them"), [this] { Samples::oneLiners(m_ui); }}}},
                                        {QStringLiteral("custom"), A{{tr("Custom…"), [this] { Samples::custom(m_ui); }}}}},
                                       nullptr));
    // Resources.
    {
        auto *shown = wrapped({}, QStringLiteral("background:#f1f5f9;border-radius:8px;padding:10px"));
        add(tr("Files in the app"), topicPage(tr("Files in the app"), tr("Files shipped inside the app, the same way on every platform."),
                                              {{QStringLiteral("find"), A{{tr("Read hello.txt"), [shown] { shown->setText(Samples::resource(QStringLiteral("hello.txt"))); }}}}},
                                              shown));
    }
    // Snapshot.
    add(tr("Snapshot"), topicPage(tr("Snapshot"), tr("The window as a picture, saved as PNG."),
                                  {{QStringLiteral("snapshot"), A{{tr("Take one"), [this] { Samples::snapshot(m_ui); }}}}}, nullptr));

    // The panes: the list, and the page with the status under it (and a back arrow on a phone).
    m_listPane = new QWidget;
    auto *ll = new QVBoxLayout(m_listPane);
    ll->setContentsMargins(0, 0, 0, 0);
    auto *brand = wrapped(QStringLiteral("<b style='font-size:large'>%1</b><br><span style='color:#64748b'>%2</span>")
                              .arg(tr("Manual Samples"), tr("The PeroxIDE manual's samples, in Qt")));
    brand->setContentsMargins(14, 14, 14, 10);
    ll->addWidget(brand);
    ll->addWidget(m_topics, 1);
    m_listPane->setStyleSheet(QStringLiteral("QListWidget{background:transparent;font-size:15px} QListWidget::item{padding:10px 12px;border-radius:8px}"
                                             " QListWidget::item:selected{background:#e0e7ff;color:#3730a3}"));
    m_listPane->setAutoFillBackground(true);
    QPalette pal = m_listPane->palette();
    pal.setColor(QPalette::Window, QColor(248, 250, 252));
    m_listPane->setPalette(pal);

    m_pagePane = new QWidget;
    auto *pl = new QVBoxLayout(m_pagePane);
    pl->setContentsMargins(0, 0, 0, 0);
    m_back = new QToolButton;
    m_back->setText(tr("← Topics"));
    m_back->setAutoRaise(true);
    m_back->setStyleSheet(QStringLiteral("padding:8px 12px;font-size:15px"));
    connect(m_back, &QToolButton::clicked, this, [this] { m_onPage = false; layoutFor(m_wide); });
    pl->addWidget(m_back, 0, Qt::AlignLeft);
    pl->addWidget(m_pages, 1);
    auto *statusWrap = new QWidget;
    auto *swl = new QVBoxLayout(statusWrap);
    swl->setContentsMargins(16, 6, 16, 10);
    swl->addWidget(statusBox);
    pl->addWidget(statusWrap);

    m_split = new QWidget;
    new QHBoxLayout(m_split);
    m_split->layout()->setContentsMargins(0, 0, 0, 0);
    m_split->layout()->setSpacing(0);
    m_root = new QStackedWidget;
    m_root->addWidget(m_split);
    setCentralWidget(m_root);

    connect(m_topics, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0) return;
        m_pages->setCurrentIndex(row);
        m_ui.status->clear();
        m_ui.progress->setValue(0);
    });
    connect(m_topics, &QListWidget::itemClicked, this, [this] {
        m_onPage = true;
        layoutFor(m_wide);
    });
    m_topics->setCurrentRow(0);
    layoutFor(true);
}

void MainWindow::showTopic(int index)
{
    m_topics->setCurrentRow(std::clamp(index, 0, m_topics->count() - 1));
    m_onPage = true;
    layoutFor(m_wide);
}

QWidget *MainWindow::card(const QString &anchor, const QList<Action> &actions)
{
    auto *frame = new QFrame;
    frame->setObjectName(QStringLiteral("card"));
    frame->setStyleSheet(QStringLiteral("#card{background:white;border:1px solid #e2e8f0;border-radius:10px}"));
    auto *l = new QVBoxLayout(frame);
    auto *code = new QPlainTextEdit(snippet(anchor));
    code->setReadOnly(true);
    code->setLineWrapMode(QPlainTextEdit::NoWrap);
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    // The system's fixed-pitch font isn't always fixed-pitch (Android reports Roboto): real
    // monospace families first.
    mono.setFamilies({QStringLiteral("Droid Sans Mono"), QStringLiteral("Cutive Mono"), QStringLiteral("Menlo"), QStringLiteral("Consolas"),
                      QStringLiteral("DejaVu Sans Mono"), QStringLiteral("monospace"), mono.family()});
    mono.setStyleHint(QFont::Monospace);
    // A little smaller than the text around it (Android's fonts are sized in pixels).
    if (QApplication::font().pointSizeF() > 0) mono.setPointSizeF(QApplication::font().pointSizeF() * 0.95);
    else mono.setPixelSize(int(QApplication::font().pixelSize() * 0.7));
    code->setFont(mono);
    code->setStyleSheet(QStringLiteral("QPlainTextEdit{background:#0f172a;color:#e2e8f0;border-radius:8px;padding:6px}"
                                      " QScrollBar{background:#0f172a;width:8px;height:8px} QScrollBar::handle{background:#334155;border-radius:4px;min-width:24px;min-height:24px}"
                                      " QScrollBar::add-line,QScrollBar::sub-line{width:0;height:0} QScrollBar::add-page,QScrollBar::sub-page{background:none}"));
    const int lines = int(code->document()->blockCount());
    // Every line, and room for the padding and a horizontal scroll bar.
    code->setFixedHeight(QFontMetrics(mono).lineSpacing() * (std::min(lines, 18) + 1) + 2 * code->frameWidth() + 28);
    code->setVerticalScrollBarPolicy(lines > 18 ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff);
    QScroller::grabGesture(code->viewport(), QScroller::LeftMouseButtonGesture);
    l->addWidget(code);
    auto *row = new QHBoxLayout;
    for (const Action &a : actions) {
        auto *b = new QPushButton(a.label);
        b->setMinimumHeight(fontMetrics().height() * 2);
        connect(b, &QPushButton::clicked, this, a.run);
        row->addWidget(b);
    }
    row->addStretch(1);
    l->addLayout(row);
    return frame;
}

QWidget *MainWindow::topicPage(const QString &title, const QString &intro, const QList<QPair<QString, QList<Action>>> &samples, QWidget *output)
{
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    fingerScroll(scroll);
    auto *page = new QWidget;
    page->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto *l = new QVBoxLayout(page);
    l->setContentsMargins(16, 12, 16, 16);
    l->setSpacing(12);
    l->addWidget(wrapped(QStringLiteral("<span style='font-size:x-large;font-weight:600'>%1</span>").arg(title)));
    l->addWidget(wrapped(intro, QStringLiteral("color:#475569")));
    if (output) l->addWidget(output);
    for (const auto &[anchor, actions] : samples) l->addWidget(card(anchor, actions));
    l->addStretch(1);
    scroll->setWidget(page);
    return scroll;
}

void MainWindow::layoutFor(bool wide)
{
    m_wide = wide;
    auto *row = static_cast<QHBoxLayout *>(m_split->layout());
    while (row->count()) row->takeAt(0);
    m_listPane->hide();
    m_pagePane->hide();
    if (wide) {
        m_listPane->setFixedWidth(fontMetrics().height() * 15);
        row->addWidget(m_listPane);
        row->addWidget(m_pagePane, 1);
        m_listPane->show();
        m_pagePane->show();
        m_back->hide();
    } else {
        m_listPane->setMinimumWidth(0);
        m_listPane->setMaximumWidth(QWIDGETSIZE_MAX);
        QWidget *shown = m_onPage ? m_pagePane : m_listPane;
        row->addWidget(shown, 1);
        shown->show();
        m_back->setVisible(m_onPage);
    }
}

void MainWindow::resizeEvent(QResizeEvent *e)
{
    QMainWindow::resizeEvent(e);
    // An unfolded Fold is about 42 of Android's (large) Widgets lines wide; a phone about 16.
    const bool wide = width() >= fontMetrics().height() * 34;
    if (wide != m_wide) layoutFor(wide);
}

void MainWindow::closeEvent(QCloseEvent *e)
{
    if (Samples::askBeforeClosing(m_ui)) e->accept();
    else e->ignore();
}
