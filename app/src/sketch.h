#pragma once
#include "strokes.h"

#include <QColor>
#include <QFont>
#include <QHash>
#include <QImage>

class QPainter;

// How the things on a canvas look: used on the screen and for the pictures in the folder for AI agents.
namespace Sketch {
struct Look {
    QHash<QString, QColor> colors; // colour name -> colour
    QString font;                  // for text
    QColor color(const QString &name) const;
};
Look paper(); // the Paper theme, for pictures

// Text is laid out at this size and scaled, so it looks the same at every zoom.
constexpr int FontPixels = 100;
QFont font(const QString &family);

QRectF zoneTitle(const Strokes::Stroke &zone, const QString &family); // where its name is, above the zone
// What a stroke covers, with text and zone names measured exactly.
QRectF measure(const Strokes::Stroke &s, const QString &family);

void draw(QPainter *p, const Strokes::Stroke &s, const Look &look);
// Whether the eraser left anything of some text to see.
bool inkLeft(const Strokes::Stroke &text, const Look &look);
// What the eraser left between the letters it took away: marks that cover it.
QList<Strokes::Trail> crumbs(const Strokes::Stroke &text, const Look &look);
// The letters that can still be read, with a space for those that cannot. Empty if none are missing.
QString readable(const Strokes::Stroke &text, const Look &look);
// Part of a canvas as a picture, big enough to read.
QImage picture(const QList<Strokes::Stroke> &strokes, const QRectF &area, const Look &look);
}
