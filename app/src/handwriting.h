#pragma once
#include <QList>
#include <QObject>
#include <QPointF>
#include <QRectF>
#include <QStringList>
#include <functional>

// Reads handwriting with the recognizer that comes with Windows (the Tablet PC one: offline, in the
// languages Windows has handwriting for). Elsewhere there is none, and available() is false.
namespace Handwriting {
using Ink = QList<QList<QPointF>>; // strokes, in screen pixels at 96 dpi, so the letters have their real size

bool available();
QRectF box(const Ink &ink);
// The lines of writing in some ink: the pen went back to the left, underneath what it wrote before.
QList<Ink> lines(const Ink &ink);
// Calls `done` on `context`'s thread with what each line says, or nothing if one cannot be read.
void recognize(const QList<Ink> &lines, QObject *context, std::function<void(const QStringList &)> done);
}
