// qshot: injected into a desktop Qt app (DYLD_INSERT_LIBRARIES / LD_PRELOAD) to check that
// its layout responds to window size. After QSHOT_DELAY ms it resizes the app's first
// top-level window to each of QSHOT_SIZES ("400x860,900x700,1280x800"), saves
// <QSHOT_OUT>-<w>x<h>.png for each, and quits. Works with widgets and Qt Quick windows.
// Use with QT_QPA_PLATFORM=offscreen to run without a display. QSHOT_STATES sets properties
// between rounds (to visit pages); widgets wider than a size asked for are listed.
#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QGuiApplication>
#include <QImage>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QWidget>
#include <QApplication>
#include <QWindow>
#include <QQuickWindow>

static void settle(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

static void shoot()
{
    const QString out = qEnvironmentVariable("QSHOT_OUT", QStringLiteral("qshot"));
    const QStringList sizes = qEnvironmentVariable("QSHOT_SIZES", QStringLiteral("400x860,900x700,1280x800"))
                                  .split(QLatin1Char(','), Qt::SkipEmptyParts);
    QWidget *widget = nullptr;
    if (qobject_cast<QApplication *>(QCoreApplication::instance())) {
        for (QWidget *w : QApplication::topLevelWidgets())
            if (w->isVisible() && !w->inherits("QMenu")) { widget = w; break; }
    }
    QWindow *window = nullptr;
    if (!widget) {
        for (QWindow *w : QGuiApplication::topLevelWindows())
            if (w->isVisible()) { window = w; break; }
    }
    if (!widget && !window) {
        fprintf(stderr, "qshot: no visible window\n");
        QCoreApplication::exit(2);
        return;
    }
    // QSHOT_STATES="nav.currentRow=0;nav.currentRow=1": before each round of shots, set a
    // property on the named child, or on the window itself as "root" (e.g. switch page). The
    // states add up, round by round. "nav/list.click()" presses a button instead. Files get "-s<n>" in their names.
    QStringList states = qEnvironmentVariable("QSHOT_STATES").split(QLatin1Char(';'), Qt::SkipEmptyParts);
    if (states.isEmpty())
        states << QString();
    QObject *root = widget ? static_cast<QObject *>(widget) : static_cast<QObject *>(window);
    for (int n = 0; n < states.size(); ++n) {
    const QString &state = states.at(n);
    if (!state.isEmpty()) {
        const QString target = state.section(QLatin1Char('.'), 0, 0);
        const QString prop = state.section(QLatin1Char('.'), 1).section(QLatin1Char('='), 0, 0);
        const QString value = state.section(QLatin1Char('='), 1);
        // "root" is the window; "nav/list" the child "list" of the child "nav"
        QObject *o = root;
        if (target != QLatin1String("root")) {
            for (const QString &name : target.split(QLatin1Char('/')))
                o = o ? o->findChild<QObject *>(name) : nullptr;
        }
        if (o && prop.endsWith(QLatin1String("()"))) { // "nav/list.click()": calls a slot
            if (!QMetaObject::invokeMethod(o, prop.chopped(2).toLatin1().constData()))
                fprintf(stderr, "qshot: could not call %s\n", qPrintable(state));
        } else if (!o || !o->setProperty(prop.toLatin1(), value))
            fprintf(stderr, "qshot: could not set %s\n", qPrintable(state));
        settle(300);
    }
    for (const QString &s : sizes) {
        const QStringList wh = s.split(QLatin1Char('x'));
        const QSize size(wh.value(0).toInt(), wh.value(1).toInt());
        QImage image;
        if (widget) {
            widget->setMinimumSize(0, 0);
            widget->resize(size);
            settle(400);
            image = widget->grab().toImage();
            if (widget->size() != size) {
                fprintf(stderr, "qshot: %s wanted %dx%d, got %dx%d (minimum size too big?)\n",
                        qPrintable(s), size.width(), size.height(), widget->width(), widget->height());
                // The deepest widgets that are wider than asked for are the ones to fix.
                for (QWidget *c : widget->findChildren<QWidget *>()) {
                    const QSize m = c->minimumSizeHint().expandedTo(c->minimumSize());
                    if (m.width() < size.width())
                        continue;
                    bool child = false;
                    for (QWidget *d : c->findChildren<QWidget *>()) {
                        const QSize dm = d->minimumSizeHint().expandedTo(d->minimumSize());
                        if (dm.width() >= size.width()) { child = true; break; }
                    }
                    if (!child)
                        fprintf(stderr, "qshot:   %s %s minimum %dx%d\n", c->metaObject()->className(),
                                qPrintable(c->objectName()), m.width(), m.height());
                }
            }
        } else {
            window->setMinimumSize(QSize(0, 0));
            window->resize(size);
            settle(600);
            if (auto quick = qobject_cast<QQuickWindow *>(window))
                image = quick->grabWindow();
        }
        const QString file = out + (state.isEmpty() ? QString() : QStringLiteral("-s%1").arg(n))
                             + QLatin1Char('-') + s + QStringLiteral(".png");
        image.save(file);
        fprintf(stderr, "qshot: %s\n", qPrintable(file));
    }
    }
    QCoreApplication::exit(0);
}

static void install()
{
    // Settings as INI files under $HOME (see writableLocation below for the data).
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QDir::homePath() + QStringLiteral("/.config"));
    if (qEnvironmentVariableIsSet("QSHOT_VERBOSE"))
        qWarning("qshot: data in %s", qPrintable(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)));
    QTimer::singleShot(qEnvironmentVariableIntValue("QSHOT_DELAY") ? qEnvironmentVariableIntValue("QSHOT_DELAY") : 2500,
                       QCoreApplication::instance(), shoot);
}
Q_COREAPP_STARTUP_FUNCTION(install)

// Keep the app's data out of the real ~/Library: macOS's standard paths ignore $HOME (and
// Qt's test mode doesn't move them), so the app's calls are interposed and ~/Library/… under
// the real home becomes $HOME/Library/… (the caller's scratch home).
static QString qshotWritableLocation(QStandardPaths::StandardLocation type)
{
    QString path = QStandardPaths::writableLocation(type); // the real one: interposing skips this image
    const QString real = QString::fromLocal8Bit(qgetenv("QSHOT_REALHOME"));
    const QString home = QDir::homePath();
    if (!real.isEmpty() && home != real && path.startsWith(real + QLatin1Char('/')))
        path = home + path.mid(real.size());
    return path;
}
__attribute__((used)) static struct { const void *replacement; const void *replacee; } qshotInterpose
    __attribute__((section("__DATA,__interpose"))) = {reinterpret_cast<const void *>(&qshotWritableLocation),
                                                      reinterpret_cast<const void *>(static_cast<QString (*)(QStandardPaths::StandardLocation)>(&QStandardPaths::writableLocation))};
