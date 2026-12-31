#include "application.h"

#include "mirror.h"
#include "visuals.h"
#include "workspace.h"

#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QQuickStyle>

// The library is static, so its resources need this. It only works outside a namespace.
static void initTheme()
{
    Q_INIT_RESOURCE(theme);
}

void Application::prepare()
{
    initTheme();
    QQuickStyle::setStyle("Basic");
    for (const char *f : {"NotoSans-Regular", "NotoSans-Medium", "NotoSans-SemiBold", "NotoSans-Bold",
                          "NotoSansMono-Regular", "NotoSansMono-Bold"})
        QFontDatabase::addApplicationFont(QString(":/theme/fonts/%1.ttf").arg(f));
    QFont font("Noto Sans");
    font.setPixelSize(13);
    QGuiApplication::setFont(font);
    QGuiApplication::setWindowIcon(QIcon(":/theme/images/icon.png"));
}

QString Application::load(QQmlApplicationEngine &engine)
{
    Mirror::instance(); // starts once the database is open
    if (const QString error = Workspace::instance()->open(Workspace::defaultPath()); !error.isEmpty())
        return error;
    engine.addImageProvider("icon", new IconProvider);
    engine.loadFromModule("Binark", "Main");
    return {};
}

void Application::shutdown()
{
    Workspace::instance()->store()->close();
}
