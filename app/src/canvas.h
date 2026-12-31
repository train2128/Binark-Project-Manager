#pragma once
#include "shapes.h"
#include "sketch.h"

#include <QJsonObject>
#include <QQuickPaintedItem>
#include <QSet>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// A project's canvas: shows its strokes on drafting paper and takes new ones. The pointer handlers in
// CanvasView.qml pass the pen, mouse and fingers on to begin(), move() and end(), panBy() and zoomAt().
//
// Strokes are drawn once into a picture of the visible part. Only the line being drawn is painted on
// top, and only the bit of the screen it changes, which keeps the Surface cool. While the view moves,
// the old picture is moved along and redrawn sharp a moment after it stops.
class SketchCanvas : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString project READ project WRITE setProject NOTIFY projectChanged)
    // pen, smart, highlighter, shapes, write, text, zone, eraser or hand. Smart is a pen whose shapes come
    // out clean and whose writing becomes text; shapes draws the shape chosen in `shape`; write turns
    // handwriting into text a moment after the pen lifts; text places and edits text; zone draws, moves
    // and resizes zones: named areas of the canvas, like pages.
    Q_PROPERTY(QString tool READ tool WRITE setTool NOTIFY styleChanged)
    // For shapes: line, arrow, rectangle, ellipse, triangle or diamond, dragged from corner to corner; or
    // free, to draw one by hand that snaps to what it looks like.
    Q_PROPERTY(QString shape MEMBER m_shape NOTIFY styleChanged)
    Q_PROPERTY(bool even MEMBER m_even NOTIFY styleChanged)             // squares, circles and level lines (Shift)
    Q_PROPERTY(QString color MEMBER m_color NOTIFY styleChanged)        // a name in colors
    Q_PROPERTY(int size MEMBER m_size NOTIFY styleChanged)              // 1, 2 or 3
    Q_PROPERTY(QVariantMap colors MEMBER m_colors NOTIFY lookChanged)   // colour name -> colour on screen
    Q_PROPERTY(QColor paper MEMBER m_paper NOTIFY lookChanged)
    Q_PROPERTY(QColor grid MEMBER m_grid NOTIFY lookChanged)
    Q_PROPERTY(QColor gridMajor MEMBER m_gridMajor NOTIFY lookChanged)
    Q_PROPERTY(QString font MEMBER m_font NOTIFY lookChanged)           // for text
    Q_PROPERTY(bool canWrite READ canWrite CONSTANT)                    // handwriting can be read here
    Q_PROPERTY(bool reading READ reading NOTIFY readingChanged)         // handwriting waits to become text
    Q_PROPERTY(QString editing MEMBER m_editing NOTIFY editingChanged)  // the text being edited, not drawn meanwhile
    Q_PROPERTY(qreal zoom READ zoom NOTIFY viewChanged)
    Q_PROPERTY(bool empty READ empty NOTIFY strokesChanged)
    Q_PROPERTY(QVariantList zones MEMBER m_zones NOTIFY zonesChanged)   // id and title of each
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)
public:
    explicit SketchCanvas(QQuickItem *parent = nullptr);

    QString project() const { return m_project; }
    void setProject(const QString &project);
    qreal zoom() const { return m_view.zoom; }
    bool empty() const { return m_strokes.isEmpty(); }
    bool canUndo() const;
    bool canRedo() const;
    QString tool() const { return m_tool; }
    void setTool(const QString &tool);
    bool canWrite() const;
    bool reading() const { return !m_ink.isEmpty() || !m_sent.isEmpty(); }
    ~SketchCanvas() override;

    // `action` is draw, erase or pan. `pressure` is from 0 to 1, or -1 without a pen.
    Q_INVOKABLE void begin(QPointF at, qreal pressure, const QString &action);
    Q_INVOKABLE void move(QPointF at, qreal pressure);
    Q_INVOKABLE void end();
    Q_INVOKABLE void panBy(QPointF by);
    Q_INVOKABLE void zoomAt(QPointF at, qreal factor);
    Q_INVOKABLE void zoomBy(qreal factor); // around the middle
    Q_INVOKABLE void fit();                // shows everything
    Q_INVOKABLE void showZone(const QString &id);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    // Text or a zone's name, for the editor: id, x and y of its corner on the screen, text, color, and
    // pixelSize on the screen. Empty if there is none.
    Q_INVOKABLE QVariantMap textAt(QPointF at) const;
    Q_INVOKABLE QVariantMap textOf(const QString &id) const;
    // The letter height new text gets on the screen, for the editor.
    Q_INVOKABLE qreal textPixelSize() const;
    // Saves edited text. No id: new text with its corner at `at` on the screen. No text: deletes it.
    Q_INVOKABLE void setText(const QString &id, QPointF at, const QString &text);
    Q_INVOKABLE void readNow(); // reads waiting handwriting without waiting for the pause

    void paint(QPainter *painter) override;

signals:
    void projectChanged();
    void styleChanged();
    void lookChanged();
    void viewChanged();
    void strokesChanged();
    void historyChanged();
    void readingChanged();
    void editingChanged();
    void zonesChanged();
    void rename(const QString &zone); // its name should be edited now
    void notice(const QString &message); // for a toast

protected:
    void geometryChange(const QRectF &now, const QRectF &old) override;

private:
    struct View {
        QPointF origin; // the canvas point at the top left corner
        qreal zoom = 1;
    };
    using Fields = QHash<QString, QJsonObject>; // record id -> fields
    struct Step { // one step to undo
        Fields before, after;
    };
    struct History {
        QList<Step> undo, redo;
    };
    static QHash<QString, History> &histories(); // per project, kept while Binark runs
    static QHash<QString, View> &views();

    void load();
    void storeChanged(const QStringList &ids);
    void loadZones();
    // Saves changes as one step to undo, together with strokes that were just added.
    void commit(const Fields &changes, const QStringList &added = {});
    const Strokes::Stroke *stroke(const QString &id) const;
    void setView(const View &view);
    void fitTo(const QRectF &area, qreal closest);
    bool holding() const; // strokes are being changed by the pointer and not saved yet
    void eraseAt(QPointF at);
    void finishErasing();
    void beginZone();
    void moveZone();
    void finishZone();
    QRectF zoneClose(const Strokes::Stroke &zone) const;  // the cross after its name, on the screen
    QRectF zoneCorner(const Strokes::Stroke &zone) const; // where it is resized, on the screen
    void dirty(QPointF a, QPointF b, qreal width);
    void read();
    bool dragsShape() const { return m_tool == QLatin1String("shapes") && m_shape != QLatin1String("free"); }
    // Makes a line drawn by hand the clean shape it was recognized as.
    static void makeShape(Strokes::Stroke *s, const Shapes::Shape &shape);
    void keepInk(const QList<Strokes::Stroke> &ink); // saves handwriting that could not be read as lines
    // Its order says what it is drawn over; without one it goes on top.
    QString addStroke(const Strokes::Stroke &s, bool keepOrder = false);
    void renderCache(const QRectF &part = {}); // all of it, or one part of the canvas
    void drawGrid(QPainter *p, const QRectF &area) const;
    void drawZoneTools(QPainter *p) const;
    Sketch::Look look() const;
    QPointF toCanvas(QPointF screen) const { return screen / m_view.zoom + m_view.origin; }
    QPointF toScreen(QPointF canvas) const { return (canvas - m_view.origin) * m_view.zoom; }

    QString m_project, m_tool = QStringLiteral("pen"), m_color = QStringLiteral("ink");
    QString m_shape = QStringLiteral("free");
    bool m_even = false;
    int m_size = 2;
    QVariantMap m_colors;
    QColor m_paper = Qt::white, m_grid, m_gridMajor;
    QString m_font, m_editing;

    QList<Strokes::Stroke> m_strokes; // oldest first
    QSet<QString> m_ids;
    View m_view;

    QString m_action;        // what the pointer is doing now: draw, erase, pan, zone, moveZone, sizeZone or nothing
    Strokes::Stroke m_live;  // the line being drawn
    QPointF m_last;          // where the pointer was, on the screen
    QPointF m_start;         // where it touched down, on the canvas
    bool m_reload = false;   // the store changed while m_strokes was being changed by the pointer
    QSet<QString> m_touched; // strokes the eraser changed since it touched down
    QHash<QString, int> m_trails; // text -> the eraser's step that last touched it
    int m_step = 0;
    QString m_zone;          // the zone being moved or resized
    QHash<QString, QList<Strokes::Point>> m_held; // what moves along with it, as it was
    QRectF m_newZone;        // the zone being drawn
    QVariantList m_zones;
    QList<Strokes::Stroke> m_ink, m_sent; // handwriting not read yet, and being read now
    bool m_inkSmart = false; // m_ink can have shapes in it
    QString m_inkProject;    // whose canvas m_sent was written on
    QTimer m_pause;          // reads the handwriting once the pen has been away a moment

    QImage m_cache;          // the strokes as m_cacheView showed them
    View m_cacheView;
    bool m_stale = true;
    QTimer m_settle;         // redraws the strokes sharp once the view stops moving
};
