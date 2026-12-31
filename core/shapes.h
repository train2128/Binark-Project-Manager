#pragma once
#include <QList>
#include <QPointF>
#include <QRectF>
#include <QString>

// Turns a hand-drawn line into the clean shape it looks like: a line, an arrow, a few joined lines, a
// triangle, rectangle, square, diamond, other closed outline, circle or ellipse. Used by the canvas's
// Shapes tool and its smart pen.
namespace Shapes {
struct Shape {
    QString name;          // line, arrow, polyline, triangle, rectangle, square, diamond, polygon, circle,
                           // ellipse; empty when the line looks like none of them
    QList<QPointF> points; // the clean shape as a line through these points; closed ones end where they start
};

Shape recognize(const QList<QPointF> &drawn);

// For the smart pen: which of the lines drawn together are shapes, and which are writing. Gives a shape
// for each line, without a name for writing. The lines are as they were on the screen, in pixels: an O
// and a circle differ only in their size and in what is next to them.
QList<Shape> sortOut(const QList<QList<QPointF>> &lines);
// Whether a line is a shape whatever is drawn around it: no letter looks like it.
bool surely(const Shape &shape);

// A shape dragged from one corner to the other: line, arrow, rectangle, ellipse, triangle or diamond.
// `even` makes it as wide as high, and lines level, upright or diagonal.
Shape drag(const QString &name, QPointF from, QPointF to, bool even);

// The clean shapes themselves.
QList<QPointF> arrow(QPointF from, QPointF tip); // the shaft first: from, tip, then the head
QList<QPointF> ellipse(const QRectF &box);
QList<QPointF> rectangle(const QRectF &box);
QList<QPointF> diamond(const QRectF &box);
QList<QPointF> triangle(const QRectF &box);
}
