#pragma once
#include "record.h"

#include <QList>
#include <QPair>
#include <QRectF>

// What is on a project's canvas. Each line, text and zone is its own record of kind "stroke", so
// drawing on two devices at once keeps both. Its fields:
//   project   the project whose canvas it is on
//   tool      pen, highlighter, text or zone
//   color     a name from Strokes::colors(), so the colour follows the theme
//   size      1, 2 or 3
//   points    "x y p x y p ..." in canvas units; p is the pen pressure from 0 to 1, or -1 without a pen.
//             For text, the one point is its top left corner. For a zone: two opposite corners.
//   shape     set when a line is a clean shape: line, arrow, rectangle, circle and so on
//   text      for text: what it says, lines separated by \n. For a zone: its name
//   fontSize  for text: the height of its letters, in canvas units
//   erased    for text: where the eraser went over it, see encodeTrails()
namespace Strokes {
struct Point {
    float x, y, pressure;
};

// One pass of the eraser over text. Measured from the corner of the text, in letter heights, so it
// stays in place when the text is moved or resized.
struct Trail {
    float radius;
    QList<QPointF> points;
};

struct Stroke {
    QString id, tool, color;
    QString stamp; // changes whenever the record does
    QString shape, text;
    QString seen; // for text the eraser went over: what can still be read, see Sketch::readable(). Not stored
    int size = 2;
    float fontSize = 24;
    double order = 0;
    QList<Point> points;
    QList<Trail> erased;
    QRectF bounds; // with the width of the line; for text and zones only about right, see Sketch::measure()

    bool highlighter() const { return tool == QLatin1String("highlighter"); }
    bool isText() const { return tool == QLatin1String("text"); }
    bool isZone() const { return tool == QLatin1String("zone"); }
    float width(float pressure) const; // in canvas units
    QRectF box() const;                // around the points; for a zone, the zone itself
    void updateBounds();
};

QString encode(const QList<Point> &points);
QString encodeTrails(const QList<Trail> &trails); // "radius x y x y ...;radius x y ..."
Stroke decode(const Record &r);
// The thickest line a stroke of this size can have, in canvas units.
float baseWidth(int size, bool highlighter);
// The letter height the Text tool uses for each size.
float textSize(int size);
// The colour names, with their colours in the Paper theme for the pictures.
const QList<QPair<QString, QString>> &colors();

// What is left of a line when a round eraser at `at` takes away the ink it covers: no pieces, one, or
// several. Bits too short to be a line go too. `hit` tells whether it touched the line at all.
QList<QList<Point>> cut(const Stroke &s, QPointF at, qreal radius, bool *hit);
}
