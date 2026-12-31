#include "application.h"
#include "platform.h"

#include <QAbstractNativeEventFilter>
#include <QApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMenu>
#include <QMessageBox>
#include <QQuickWindow>
#include <QSystemTrayIcon>
#include <functional>

#ifdef Q_OS_WIN
#include <qt_windows.h>

class Hotkey : public QAbstractNativeEventFilter {
public:
    explicit Hotkey(std::function<void()> action) : m_action(std::move(action))
    {
        RegisterHotKey(nullptr, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'N');
        qApp->installNativeEventFilter(this);
    }
    ~Hotkey() override { UnregisterHotKey(nullptr, 1); }
    bool nativeEventFilter(const QByteArray &, void *message, qintptr *) override
    {
        if (static_cast<MSG *>(message)->message != WM_HOTKEY)
            return false;
        m_action();
        return true;
    }

private:
    std::function<void()> m_action;
};
#endif

// Only one Binark runs at a time. A second start passes its request to the first and exits.
static QString socketName()
{
    return "binark-" + QString::number(qHash(Platform::dataDir()), 16);
}

static bool handOver(const QByteArray &command)
{
    QLocalSocket s;
    s.connectToServer(socketName());
    if (!s.waitForConnected(300))
        return false;
    // On Wayland this token lets the running window come to the front.
    s.write(command + '\n' + qgetenv("XDG_ACTIVATION_TOKEN"));
    s.flush();
    s.waitForBytesWritten(1000);
    s.disconnectFromServer();
    return true;
}

int main(int argc, char **argv)
{
#ifdef Q_OS_LINUX
    // Use the desktop's own window for choosing folders.
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORMTHEME"))
        qputenv("QT_QPA_PLATFORMTHEME", "xdgdesktopportal");
#endif
    QApplication app(argc, argv);
    QApplication::setApplicationName(Platform::name());
    QApplication::setDesktopFileName(Platform::id());
    const bool capture = app.arguments().contains("--capture");
    if (handOver(capture ? "capture" : "show"))
        return 0;

    Application::prepare();
    QObject::connect(&app, &QApplication::aboutToQuit, &Application::shutdown);
    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
                     Qt::QueuedConnection);
    engine.setInitialProperties({{"startHidden", capture}});
    if (const QString error = Application::load(engine); !error.isEmpty()) {
        QMessageBox::critical(nullptr, Platform::name(), error);
        return 1;
    }
    if (engine.rootObjects().isEmpty())
        return 1;
    QObject *root = engine.rootObjects().constFirst();
    const auto call = [root](const char *method) { QMetaObject::invokeMethod(root, method); };

    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    QLocalServer::removeServer(socketName());
    server.listen(socketName());
    QObject::connect(&server, &QLocalServer::newConnection, &app, [&] {
        QLocalSocket *s = server.nextPendingConnection();
        QObject::connect(s, &QLocalSocket::disconnected, s, [s, call] {
            const QList<QByteArray> parts = s->readAll().split('\n');
            if (parts.size() > 1 && !parts[1].isEmpty())
                qputenv("XDG_ACTIVATION_TOKEN", parts[1]);
            call(parts[0] == "capture" ? "showCapture" : "showMain");
            s->deleteLater();
        });
    });

    QMenu menu;
    menu.addAction(QObject::tr("Open %1").arg(Platform::name()), [=] { call("showMain"); });
    menu.addAction(QObject::tr("Quick capture"), [=] { call("showCapture"); });
    menu.addSeparator();
    menu.addAction(QObject::tr("Quit"), &app, &QApplication::quit);
    QSystemTrayIcon tray(QIcon(":/theme/images/icon.png"));
    tray.setToolTip(Platform::name());
    tray.setContextMenu(&menu);
    QObject::connect(&tray, &QSystemTrayIcon::activated, &app, [=](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::Trigger)
            call("showMain");
    });
    const auto applyTray = [&] {
        const bool on = Platform::instance()->closeToTray() && QSystemTrayIcon::isSystemTrayAvailable();
        tray.setVisible(on);
        QApplication::setQuitOnLastWindowClosed(!on);
    };
    applyTray();
    QObject::connect(Platform::instance(), &Platform::settingsChanged, &app, applyTray);

#ifdef Q_OS_WIN
    Hotkey hotkey([=] { call("showCapture"); });
#endif
    if (capture)
        call("showCapture");
    return app.exec();
}
