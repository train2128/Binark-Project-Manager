#include "platform.h"

#include "commands.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QProcess>
#include <QProcessEnvironment>
#include <QQmlEngine>
#include <QStandardPaths>
#include <QSysInfo>

#ifdef Q_OS_WIN
#include <QAbstractNativeEventFilter>
#include <QCoreApplication>
#include <functional>
#include <qt_windows.h>

// Windows tells every window when it goes into or out of tablet mode.
class TabletModeWatch : public QAbstractNativeEventFilter {
public:
    explicit TabletModeWatch(std::function<void()> changed) : m_changed(std::move(changed)) {}
    bool nativeEventFilter(const QByteArray &, void *message, qintptr *) override
    {
        const MSG *m = static_cast<const MSG *>(message);
        if (m->message == WM_SETTINGCHANGE && m->lParam) {
            const QString what = QString::fromWCharArray(reinterpret_cast<const wchar_t *>(m->lParam));
            if (what == QLatin1String("UserInteractionMode") || what == QLatin1String("ConvertibleSlateMode"))
                m_changed();
        }
        return false;
    }

private:
    std::function<void()> m_changed;
};
#endif

static bool windowsTabletMode()
{
#ifdef Q_OS_WIN
    const QSettings shell("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\ImmersiveShell", QSettings::NativeFormat);
    return shell.value("TabletMode", 0).toInt() == 1;
#else
    return false;
#endif
}

Platform *Platform::instance()
{
    static Platform p;
    return &p;
}

Platform *Platform::create(QQmlEngine *, QJSEngine *)
{
    QJSEngine::setObjectOwnership(instance(), QJSEngine::CppOwnership);
    return instance();
}

QString Platform::dataDir()
{
    static const QString dir = [] {
        QString d = qEnvironmentVariable("BINARK_HOME"); // for tests and portable use
        if (d.isEmpty())
            d = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + '/' + id();
        QDir().mkpath(d);
        QFile::setPermissions(d, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        return d;
    }();
    return dir;
}

QString Platform::dataFolder() const
{
    return QDir::toNativeSeparators(dataDir());
}

Platform::Platform() : m_settings(QDir(dataDir()).filePath("settings.ini"), QSettings::IniFormat)
{
    m_windowsTablet = windowsTabletMode();
#ifdef Q_OS_WIN
    if (QCoreApplication::instance()) {
        static TabletModeWatch watch([this] { checkTabletMode(); });
        QCoreApplication::instance()->installNativeEventFilter(&watch);
    }
#endif
}

void Platform::checkTabletMode()
{
    const bool now = windowsTabletMode();
    if (now == m_windowsTablet)
        return;
    m_windowsTablet = now;
    emit tabletChanged();
}

QString Platform::tabletSetting() const
{
    return m_settings.value("tablet", "auto").toString();
}

void Platform::setTabletSetting(const QString &setting)
{
    if (setting == tabletSetting())
        return;
    m_settings.setValue("tablet", setting);
    saveSettings();
    emit tabletChanged();
}

bool Platform::tablet() const
{
    const QString s = tabletSetting();
    return s == QLatin1String("on") || (s == QLatin1String("auto") && m_windowsTablet);
}

void Platform::saveSettings()
{
    m_settings.sync();
    QFile::setPermissions(m_settings.fileName(), QFile::ReadOwner | QFile::WriteOwner);
    emit settingsChanged();
}

bool Platform::windows() const
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

QString Platform::deviceName() const
{
    return m_settings.value("device", QSysInfo::machineHostName()).toString();
}

void Platform::setDeviceName(const QString &name)
{
    if (name.trimmed().isEmpty())
        m_settings.remove("device");
    else
        m_settings.setValue("device", name.trimmed());
    saveSettings();
}

QString Platform::theme() const
{
    return m_settings.value("theme", "paper").toString();
}

void Platform::setTheme(const QString &theme)
{
    m_settings.setValue("theme", theme);
    saveSettings();
}

bool Platform::closeToTray() const
{
    return m_settings.value("closeToTray", false).toBool();
}

void Platform::setCloseToTray(bool on)
{
    m_settings.setValue("closeToTray", on);
    saveSettings();
}

QString Platform::hotkeyHelp() const
{
#ifdef Q_OS_WIN
    return tr("Press Ctrl+Alt+N anywhere while Binark is running.");
#else
    return tr("In your desktop's keyboard settings, add a shortcut that runs this:\n%1 --capture").arg(id());
#endif
}

void Platform::copy(const QString &text)
{
    QGuiApplication::clipboard()->setText(text);
}

QString Platform::shell() const
{
    return windows() ? m_settings.value("shell", "cmd").toString() : QStringLiteral("bash");
}

void Platform::setShell(const QString &shell)
{
    m_settings.setValue("shell", shell);
    saveSettings();
}

QString Platform::resumeCommand(const QString &path, const QString &session) const
{
    const QString s = shell();
    return Commands::resume(s == "cmd" ? Commands::Cmd : s == "powershell" ? Commands::PowerShell : Commands::Bash, path, session);
}

QString Platform::sessionId(const QString &pasted) const
{
    return Commands::sessionId(pasted);
}

// Hands something to the desktop's own program for it.
static bool openOutside(const QUrl &url)
{
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
    // Started from Qt Creator or an AppImage, Binark runs with its own Qt libraries in the
    // environment. A file manager that inherits them crashes on start, so leave them out.
    QProcess p;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char *name : {"LD_LIBRARY_PATH", "QT_PLUGIN_PATH", "QML_IMPORT_PATH", "QML2_IMPORT_PATH",
                             "QT_QPA_PLATFORM", "QT_QPA_PLATFORM_PLUGIN_PATH", "QT_QPA_PLATFORMTHEME"})
        env.remove(name);
    p.setProcessEnvironment(env);
    p.setProgram(QStandardPaths::findExecutable("xdg-open"));
    p.setArguments({url.isLocalFile() ? url.toLocalFile() : url.toString(QUrl::FullyEncoded)});
    p.setStandardOutputFile(QProcess::nullDevice());
    p.setStandardErrorFile(QProcess::nullDevice());
    if (!p.program().isEmpty())
        return p.startDetached();
#endif
    return QDesktopServices::openUrl(url);
}

QString Platform::openFolder(const QString &path)
{
    if (path.trimmed().isEmpty())
        return tr("This project has no folder set for this computer.");
    const QString full = QDir::cleanPath(Commands::expandHome(path.trimmed()));
    if (!QFileInfo(full).isDir())
        return tr("Folder not found on this computer: %1").arg(path);
    return openOutside(QUrl::fromLocalFile(full)) ? QString() : tr("The folder could not be opened.");
}

QString Platform::openLink(const QString &link)
{
    const QUrl url(link);
    if (!url.isValid() || url.host().isEmpty() || (url.scheme() != "https" && url.scheme() != "http"))
        return tr("This is not a web link: %1").arg(link);
    return openOutside(url) ? QString() : tr("The link could not be opened.");
}

QString Platform::folderPath(const QUrl &url) const
{
    const QString path = url.toLocalFile();
    if (windows())
        return QDir::toNativeSeparators(path);
    const QString home = QDir::homePath();
    return path == home || path.startsWith(home + '/') ? '~' + path.mid(home.size()) : path;
}

QUrl Platform::folderUrl(const QString &path) const
{
    const QString full = QDir::cleanPath(Commands::expandHome(path.trimmed()));
    return QUrl::fromLocalFile(!path.trimmed().isEmpty() && QFileInfo(full).isDir() ? full : QDir::homePath());
}
