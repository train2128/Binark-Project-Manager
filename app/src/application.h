#pragma once
#include <QQmlApplicationEngine>

// Sets up fonts, icons and the engine. Shared by the app and the interface tests.
namespace Application {
void prepare();
// Opens the database and the interface. Returns an error, or "".
QString load(QQmlApplicationEngine &engine);
void shutdown();
}
