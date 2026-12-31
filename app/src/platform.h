#pragma once
#include <QObject>
#include <QSettings>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

// What depends on this computer: its name, clipboard, folders and local settings.
class Platform : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(bool windows READ windows CONSTANT)
    Q_PROPERTY(QString deviceName READ deviceName WRITE setDeviceName NOTIFY settingsChanged)
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY settingsChanged)
    Q_PROPERTY(bool closeToTray READ closeToTray WRITE setCloseToTray NOTIFY settingsChanged)
    Q_PROPERTY(QString shell READ shell WRITE setShell NOTIFY settingsChanged) // bash, cmd or powershell
    // Bigger buttons and fields for fingers. The setting is auto, on or off; auto follows Windows tablet mode.
    Q_PROPERTY(QString tabletSetting READ tabletSetting WRITE setTabletSetting NOTIFY tabletChanged)
    Q_PROPERTY(bool tablet READ tablet NOTIFY tabletChanged)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString dataFolder READ dataFolder CONSTANT)
    Q_PROPERTY(QString hotkeyHelp READ hotkeyHelp CONSTANT)
public:
    static Platform *instance();
    static Platform *create(QQmlEngine *, QJSEngine *);

    static QString name() { return QStringLiteral("Binark"); }
    // The command, desktop entry and data folder.
    static QString id() { return QStringLiteral("binark-project-manager"); }
    static QString filesFolder() { return QStringLiteral("Binark"); } // in the home folder, for AI agents

    static QString dataDir();
    QString dataFolder() const; // dataDir(), written the way this system writes paths
    QSettings *settings() { return &m_settings; }
    void saveSettings(); // also keeps the file readable by this user only

    bool windows() const;
    QString deviceName() const;
    void setDeviceName(const QString &name);
    QString theme() const;
    void setTheme(const QString &theme);
    bool closeToTray() const;
    void setCloseToTray(bool on);
    QString shell() const;
    void setShell(const QString &shell);
    QString tabletSetting() const;
    void setTabletSetting(const QString &setting);
    bool tablet() const;
    QString version() const { return QStringLiteral(BINARK_VERSION); }
    QString hotkeyHelp() const;

    Q_INVOKABLE void copy(const QString &text);
    Q_INVOKABLE QString resumeCommand(const QString &path, const QString &session) const; // for the chosen shell
    Q_INVOKABLE QString sessionId(const QString &pasted) const;
    // Both return an error message, or an empty string if it worked.
    Q_INVOKABLE QString openFolder(const QString &path);
    Q_INVOKABLE QString openLink(const QString &link);
    // Between the folder window's urls and the paths people read.
    Q_INVOKABLE QString folderPath(const QUrl &url) const;
    Q_INVOKABLE QUrl folderUrl(const QString &path) const; // the home folder if it does not exist

signals:
    void settingsChanged();
    void tabletChanged();

private:
    Platform();
    void checkTabletMode();
    QSettings m_settings;
    bool m_windowsTablet = false;
};
