#pragma once
#include "strokes.h"

// Canvas.md: a project's canvas as lines of text, so an AI agent can read what is on it, change it, and
// draw on it. One line for each thing on the canvas:
//
//   - zone 0,0 800x600: Login page <!-- id:3f2a9c1e-77b0 -->
//     - rectangle 40,60 320x48 blue <!-- id:... -->
//     - text 52,72 size:24: Email <!-- id:... -->
//
// Lines drawn by hand are listed with where they are and how big; the picture shows what they look like.
// The format is explained to agents in Markdown::guide().
namespace CanvasPage {
struct Line {
    QString raw; // as written in the file, without spaces around it
    QString id;  // the short one; empty for something new
    bool removed = false;
    QString type;          // zone, text, rectangle, diamond, ellipse, line, arrow, polygon, path, highlight,
                           // or, drawn by hand: drawing, highlighting
    QList<QPointF> points; // for zones, text and shapes with a box, only the top left corner
    QSizeF size{-1, -1};   // of the box, if it has one
    double fontSize = 0;
    QString color, text;
    int thickness = 2;
};
struct Page {
    QList<Line> lines;
    QString loose; // what could not be understood
};

// The strokes with their right bounds, in the order they were drawn.
QString write(const QString &project, const QList<Strokes::Stroke> &strokes);
Page read(const QString &text);

// A record for a new line, without its project. Empty if a line cannot make one (a hand drawing).
QJsonObject fields(const Line &line);
// What to change in a stroke for a line that was edited.
QJsonObject edits(const Strokes::Stroke &stroke, const Line &before, const Line &now);
}
