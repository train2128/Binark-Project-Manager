#include "canvas.h"

#include "handwriting.h"
#include "shapes.h"
#include "workspace.h"

#include <QFontMetricsF>
#include <QLineF>
#include <QPainter>
#include <QQuickWindow>
#include <QtMath>
#include <algorithm>
#include <cmath>
#include <utility>

static constexpr qreal EraserRadius = 10; // on the screen, so it is the same at every zoom
static constexpr qreal MinZoom = 0.1, MaxZoom = 8;
static constexpr int MaxSteps = 200;
static constexpr int ReadAfter = 900; // ms without the pen before handwriting is read

QHash<QString, SketchCanvas::History> &SketchCanvas::histories()
{
    static QHash<QString, History> h;
    return h;
}

QHash<QString, SketchCanvas::View> &SketchCanvas::views()
{
    static QHash<QString, View> v;
    return v;
}

SketchCanvas::SketchCanvas(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setOpaquePainting(true);
    setAntialiasing(true);
    m_settle.setSingleShot(true);
    m_settle.setInterval(140);
    connect(&m_settle, &QTimer::timeout, this, [this] { update(); });
    m_pause.setSingleShot(true);
    m_pause.setInterval(ReadAfter);
    connect(&m_pause, &QTimer::timeout, this, &SketchCanvas::read);
    connect(this, &SketchCanvas::editingChanged, this, [this] {
        m_stale = true;
        update();
    });
    connect(Workspace::instance()->store(), &Store::changed, this, &SketchCanvas::storeChanged);
    connect(this, &SketchCanvas::lookChanged, this, [this] {
        for (Strokes::Stroke &s : m_strokes) {
            s.bounds = Sketch::measure(s, m_font);
        }
        m_stale = true;
        update();
    });
}

SketchCanvas::~SketchCanvas()
{
    if (holding())
        end();
    // Handwriting not turned into text yet stays as lines rather than being lost.
    if (!m_sent.isEmpty() && m_inkProject == m_project)
        keepInk(std::exchange(m_sent, {}));
    keepInk(std::exchange(m_ink, {}));
}

bool SketchCanvas::canWrite() const
{
    return Handwriting::available();
}

void SketchCanvas::setTool(const QString &tool)
{
    if (tool == m_tool)
        return;
    m_tool = tool;
    readNow();
    emit styleChanged();
}

void SketchCanvas::setProject(const QString &project)
{
    if (project == m_project)
        return;
    if (!m_action.isEmpty())
        end();
    keepInk(std::exchange(m_ink, {})); // on the canvas it was written on
    m_pause.stop();
    emit readingChanged();
    m_project = project;
    m_view = views().value(project);
    load();
    emit projectChanged();
    emit viewChanged();
    emit historyChanged();
}

bool SketchCanvas::canUndo() const
{
    return !histories().value(m_project).undo.isEmpty();
}

bool SketchCanvas::canRedo() const
{
    return !histories().value(m_project).redo.isEmpty();
}

// ---- The strokes ----

void SketchCanvas::load()
{
    QHash<QString, Strokes::Stroke> known;
    for (const Strokes::Stroke &s : std::as_const(m_strokes))
        known.insert(s.id, s);
    m_strokes.clear();
    m_ids.clear();
    Store *store = Workspace::instance()->store();
    if (!m_project.isEmpty() && store->isOpen()) {
        for (const Record *r : Queries::run(store->index(), "strokes", {{"project", m_project}})) {
            // What did not change since is not read again.
            const auto it = known.constFind(r->id);
            if (it != known.cend() && it->stamp == r->stamps.value("updatedAt").toString()) {
                m_strokes.append(*it);
            } else {
                m_strokes.append(Strokes::decode(*r));
                m_strokes.last().bounds = Sketch::measure(m_strokes.last(), m_font);
            }
            m_ids.insert(r->id);
        }
    }
    m_reload = false;
    m_stale = true;
    update();
    loadZones();
    emit strokesChanged();
}

void SketchCanvas::loadZones()
{
    QVariantList zones;
    for (const Strokes::Stroke &s : std::as_const(m_strokes)) {
        if (s.isZone())
            zones.append(QVariantMap{{"id", s.id}, {"title", s.text}});
    }
    if (zones != m_zones) {
        m_zones = zones;
        emit zonesChanged();
    }
}

const Strokes::Stroke *SketchCanvas::stroke(const QString &id) const
{
    const auto it = std::find_if(m_strokes.cbegin(), m_strokes.cend(), [&](const Strokes::Stroke &s) { return s.id == id; });
    return it == m_strokes.cend() ? nullptr : &*it;
}

bool SketchCanvas::holding() const
{
    return m_action == QLatin1String("erase") || m_action == QLatin1String("moveZone") || m_action == QLatin1String("sizeZone");
}

void SketchCanvas::storeChanged(const QStringList &ids)
{
    if (m_project.isEmpty())
        return;
    if (holding()) { // a change from the files in the middle of a stroke of the eraser: look again when it is done
        m_reload = true;
        return;
    }
    const Queries::Records &all = Workspace::instance()->store()->records();
    for (const QString &id : ids) {
        if (m_ids.contains(id))
            return load();
        const auto r = all.constFind(id);
        if (r != all.cend() && r->kind == QLatin1String("stroke") && r->data.value("project").toString() == m_project)
            return load();
    }
}

void SketchCanvas::commit(const Fields &changes, const QStringList &added)
{
    Store *store = Workspace::instance()->store();
    Step step;
    for (auto it = changes.cbegin(); it != changes.cend(); ++it) {
        const Record *r = store->find(it.key());
        if (!r)
            continue;
        QJsonObject before;
        for (auto f = it->begin(); f != it->end(); ++f) {
            const QJsonValue old = r->data.value(f.key());
            before.insert(f.key(), !old.isUndefined() ? old : f.key() == QLatin1String(Record::Deleted) ? QJsonValue(false) : QJsonValue(""));
        }
        step.before.insert(it.key(), before);
        step.after.insert(it.key(), *it);
    }
    if (!step.after.isEmpty())
        store->update(step.after);
    for (const QString &id : added) {
        step.before.insert(id, QJsonObject{{Record::Deleted, true}});
        step.after.insert(id, QJsonObject{{Record::Deleted, false}});
    }
    if (step.after.isEmpty())
        return;
    History &h = histories()[m_project];
    h.undo.append(step);
    if (h.undo.size() > MaxSteps)
        h.undo.removeFirst();
    h.redo.clear();
    emit historyChanged();
}

void SketchCanvas::undo()
{
    if (!m_action.isEmpty())
        end();
    History &h = histories()[m_project];
    if (h.undo.isEmpty())
        return;
    const Step step = h.undo.takeLast();
    h.redo.append(step);
    Workspace::instance()->store()->update(step.before);
    emit historyChanged();
}

void SketchCanvas::redo()
{
    if (!m_action.isEmpty())
        end();
    History &h = histories()[m_project];
    if (h.redo.isEmpty())
        return;
    const Step step = h.redo.takeLast();
    h.undo.append(step);
    Workspace::instance()->store()->update(step.after);
    emit historyChanged();
}

// ---- The pointer ----

// A line as it was on the screen, for what looks at how big it was drawn.
static QList<QPointF> onScreen(const Strokes::Stroke &s, qreal zoom)
{
    QList<QPointF> line;
    for (const Strokes::Point &p : s.points)
        line.append(QPointF(p.x, p.y) * zoom);
    return line;
}

static bool surelyShape(const Strokes::Stroke &s, qreal zoom)
{
    return Shapes::surely(Shapes::recognize(onScreen(s, zoom)));
}

void SketchCanvas::begin(QPointF at, qreal pressure, const QString &action)
{
    if (!m_action.isEmpty())
        end();
    m_action = action;
    m_last = at;
    m_start = toCanvas(at);
    if (m_action == QLatin1String("draw") && m_tool == QLatin1String("zone"))
        return beginZone();
    if (m_action == QLatin1String("draw"))
        m_pause.stop(); // still writing
    if (m_action == QLatin1String("draw")) {
        m_live = {};
        m_live.tool = m_tool == QLatin1String("highlighter") ? QStringLiteral("highlighter") : QStringLiteral("pen");
        m_live.color = m_color;
        m_live.size = m_size;
        const QPointF c = toCanvas(at);
        m_live.points.append({float(c.x()), float(c.y()), float(pressure)});
        dirty(at, at, m_live.width(1) * m_view.zoom);
    } else if (m_action == QLatin1String("erase")) {
        m_touched.clear();
        m_trails.clear();
        m_step = 0;
        eraseAt(at);
        dirty(at, at, 2 * EraserRadius);
    }
}

void SketchCanvas::move(QPointF at, qreal pressure)
{
    if (m_action == QLatin1String("pan")) {
        panBy(at - m_last);
        m_last = at;
    } else if (m_action == QLatin1String("erase")) {
        const QPointF from = std::exchange(m_last, at);
        // Also what lies between two samples, when the eraser moves fast.
        const int steps = qMax(1, qCeil(QLineF(from, at).length() / (EraserRadius / 2)));
        for (int i = 1; i <= steps; ++i)
            eraseAt(from + (at - from) * i / steps);
        dirty(from, at, 2 * EraserRadius);
    } else if (m_action == QLatin1String("draw")) {
        if (QLineF(m_last, at).length() < 1.5) // finer than the screen shows: a smaller record, same line
            return;
        const QPointF c = toCanvas(at);
        if (dragsShape()) {
            const auto show = [&] { // where it was, then where it is now; the arrow's head sticks out a little
                const QRectF box = m_live.box();
                dirty(toScreen(box.topLeft()), toScreen(box.bottomRight()), m_live.width(1) * m_view.zoom);
            };
            show();
            makeShape(&m_live, Shapes::drag(m_shape, m_start, c, m_even));
            show();
        } else {
            m_live.points.append({float(c.x()), float(c.y()), float(pressure)});
            dirty(m_last, at, m_live.width(1) * m_view.zoom);
        }
        m_last = at;
    } else if (!m_action.isEmpty()) {
        m_last = at;
        moveZone();
    }
}

void SketchCanvas::end()
{
    if (m_action == QLatin1String("erase"))
        return finishErasing();
    if (m_action.endsWith(QLatin1String("zone"), Qt::CaseInsensitive))
        return finishZone();
    const QString action = std::exchange(m_action, {});
    if (action == QLatin1String("draw") && !m_live.points.isEmpty()) {
        Strokes::Stroke s = std::exchange(m_live, {});
        const auto clean = [&] {
            QList<QPointF> drawn;
            for (const Strokes::Point &p : std::as_const(s.points))
                drawn.append({p.x, p.y});
            return Shapes::recognize(drawn);
        };
        const bool smart = m_tool == QLatin1String("smart");
        if (dragsShape() && QLineF(toScreen(m_start), m_last).length() < 5) {
            // only a tap: no shape
        } else if ((smart || m_tool == QLatin1String("write")) && canWrite()
                   && !(smart && surelyShape(s, m_view.zoom))) {
            m_inkSmart = smart;
            m_ink.append(s); // read once the pen has been away a moment
            m_pause.start();
            emit readingChanged();
        } else {
            if (smart || (m_tool == QLatin1String("shapes") && !dragsShape()))
                makeShape(&s, clean());
            const QString id = addStroke(s);
            if (!id.isEmpty())
                commit({}, {id});
        }
    }
    update();
}

void SketchCanvas::makeShape(Strokes::Stroke *s, const Shapes::Shape &shape)
{
    if (shape.name.isEmpty())
        return;
    s->shape = shape.name;
    s->points.clear();
    for (const QPointF &p : shape.points)
        s->points.append({float(p.x()), float(p.y()), -1});
}

// ---- The eraser: it takes away only what it goes over ----

// Changes m_strokes and the picture of them. The records follow when the eraser lifts.
void SketchCanvas::eraseAt(QPointF at)
{
    const qreal r = EraserRadius / m_view.zoom;
    const QPointF c = toCanvas(at);
    const QRectF reach(c.x() - r, c.y() - r, 2 * r, 2 * r);
    ++m_step;
    qreal widest = -1; // of what was touched
    for (qsizetype i = 0; i < m_strokes.size(); ++i) {
        const Strokes::Stroke s = m_strokes[i];
        // Zones are taken away with their own cross, not by accident.
        if (s.isZone() || s.id == m_editing || !s.bounds.intersects(reach))
            continue;
        if (s.isText()) {
            const QPointF corner(s.points[0].x, s.points[0].y);
            QList<Strokes::Trail> &trails = m_strokes[i].erased;
            const auto last = m_trails.constFind(s.id);
            if (last == m_trails.cend() || *last != m_step - 1 || trails.isEmpty())
                trails.append(Strokes::Trail{float(r / s.fontSize), {}}); // it came onto the text just now
            trails.last().points.append((c - corner) / s.fontSize);
            m_trails.insert(s.id, m_step);
            widest = qMax(widest, 0.0);
        } else {
            bool hit = false;
            const QList<QList<Strokes::Point>> pieces = Strokes::cut(s, c, r, &hit);
            if (!hit)
                continue;
            m_strokes.removeAt(i);
            for (const QList<Strokes::Point> &points : pieces) {
                Strokes::Stroke piece = s;
                piece.points = points;
                piece.shape.clear();
                piece.updateBounds();
                m_strokes.insert(i++, piece);
            }
            --i;
            widest = qMax<qreal>(widest, Strokes::baseWidth(s.size, s.highlighter()));
        }
        m_touched.insert(s.id);
    }
    if (widest < 0)
        return;
    const qreal m = widest + 2 / m_view.zoom;
    const QRectF part = reach.adjusted(-m, -m, m, m);
    if (!m_stale)
        renderCache(part);
    update(QRectF(toScreen(part.topLeft()), part.size() * m_view.zoom).toAlignedRect());
}

void SketchCanvas::finishErasing()
{
    // Still holding(), so that saving does not load the strokes again halfway.
    QHash<QString, QList<Strokes::Stroke>> left;
    for (const Strokes::Stroke &s : std::as_const(m_strokes)) {
        if (m_touched.contains(s.id))
            left[s.id].append(s);
    }
    Fields changes;
    QStringList added;
    for (const QString &id : std::as_const(m_touched)) {
        QList<Strokes::Stroke> pieces = left.value(id);
        if (!pieces.isEmpty() && pieces.first().isText())
            pieces.first().erased += Sketch::crumbs(pieces.first(), look());
        if (pieces.isEmpty() || (pieces.first().isText() && !Sketch::inkLeft(pieces.first(), look()))) {
            changes.insert(id, QJsonObject{{Record::Deleted, true}});
        } else if (pieces.first().isText()) {
            changes.insert(id, QJsonObject{{"erased", Strokes::encodeTrails(pieces.first().erased)}});
        } else { // the first piece keeps the record, the others get their own
            changes.insert(id, QJsonObject{{"points", Strokes::encode(pieces.first().points)}, {"shape", ""}});
            for (qsizetype i = 1; i < pieces.size(); ++i) {
                if (const QString piece = addStroke(pieces[i], true); !piece.isEmpty())
                    added.append(piece);
            }
        }
    }
    commit(changes, added);
    m_action.clear();
    if (!m_touched.isEmpty() || m_reload) {
        m_touched.clear();
        load();
    }
    update();
}

// ---- Zones ----

QRectF SketchCanvas::zoneClose(const Strokes::Stroke &zone) const
{
    const QRectF title = Sketch::zoneTitle(zone, m_font);
    const QPointF at = toScreen({title.right(), title.center().y()});
    return QRectF(at.x() + 6, at.y() - 11, 22, 22);
}

QRectF SketchCanvas::zoneCorner(const Strokes::Stroke &zone) const
{
    const QPointF at = toScreen(zone.box().bottomRight());
    return QRectF(at.x() - 11, at.y() - 11, 22, 22);
}

// With the zone tool: on a name it moves that zone, on a corner it resizes it, anywhere else it draws one.
void SketchCanvas::beginZone()
{
    m_zone.clear();
    m_held.clear();
    m_newZone = {};
    m_action = QStringLiteral("zone");
    for (qsizetype i = m_strokes.size() - 1; i >= 0; --i) {
        const Strokes::Stroke s = m_strokes[i];
        if (!s.isZone())
            continue;
        if (zoneClose(s).contains(m_last)) {
            m_action.clear();
            commit({{s.id, QJsonObject{{Record::Deleted, true}}}});
            emit notice(QStringLiteral("Zone removed. What was in it stays; Ctrl+Z brings the zone back."));
            return;
        }
        const QRectF title = Sketch::zoneTitle(s, m_font);
        QRectF name(toScreen(title.topLeft()), title.size() * m_view.zoom);
        const qreal grow = qMax(0.0, (26 - name.height()) / 2); // easy to hit when it is small
        name.adjust(-4, -grow, 4, grow);
        const bool corner = zoneCorner(s).contains(m_last);
        if (!corner && !name.contains(m_last))
            continue;
        m_zone = s.id;
        m_action = corner ? QStringLiteral("sizeZone") : QStringLiteral("moveZone");
        for (const Strokes::Stroke &other : std::as_const(m_strokes)) {
            const bool inside = other.isZone() ? s.box().contains(other.box()) : s.box().contains(other.bounds.center());
            if (other.id == s.id || (!corner && inside))
                m_held.insert(other.id, other.points);
        }
        return;
    }
}

void SketchCanvas::moveZone()
{
    const QPointF now = toCanvas(m_last);
    if (m_action == QLatin1String("zone")) {
        m_newZone = QRectF(m_start, now).normalized();
    } else {
        const QPointF by = now - m_start;
        for (Strokes::Stroke &s : m_strokes) {
            const auto it = m_held.constFind(s.id);
            if (it == m_held.cend())
                continue;
            s.points = *it;
            if (m_action == QLatin1String("moveZone")) {
                for (Strokes::Point &p : s.points) {
                    p.x += float(by.x());
                    p.y += float(by.y());
                }
            } else if (s.points.size() > 1) {
                const QRectF box = s.box();
                s.points = {{float(box.left()), float(box.top()), -1},
                            {float(qMax(box.left() + 40, box.right() + by.x())), float(qMax(box.top() + 40, box.bottom() + by.y())), -1}};
            }
            s.updateBounds();
            s.bounds = Sketch::measure(s, m_font);
        }
        m_stale = true;
    }
    update();
}

void SketchCanvas::finishZone()
{
    const bool moved = QLineF(toScreen(m_start), m_last).length() > 4;
    if (m_action == QLatin1String("zone")) {
        m_action.clear();
        if (m_newZone.width() * m_view.zoom > 24 && m_newZone.height() * m_view.zoom > 24) {
            Strokes::Stroke z;
            z.tool = QStringLiteral("zone");
            z.color = m_color;
            z.size = m_size;
            z.text = QStringLiteral("Zone %1").arg(m_zones.size() + 1);
            z.points = {{float(m_newZone.left()), float(m_newZone.top()), -1}, {float(m_newZone.right()), float(m_newZone.bottom()), -1}};
            if (const QString id = addStroke(z); !id.isEmpty()) {
                commit({}, {id});
                emit rename(id);
            }
        }
    } else {
        Fields changes;
        for (const Strokes::Stroke &s : std::as_const(m_strokes)) {
            if (moved && m_held.contains(s.id))
                changes.insert(s.id, QJsonObject{{"points", Strokes::encode(s.points)}});
        }
        commit(changes);
        const bool tapped = !moved && m_action == QLatin1String("moveZone");
        m_action.clear();
        load();
        if (tapped)
            emit rename(m_zone);
    }
    update();
}

void SketchCanvas::dirty(QPointF a, QPointF b, qreal width)
{
    const qreal m = width / 2 + 3;
    update(QRectF(a, b).normalized().adjusted(-m, -m, m, m).toAlignedRect());
}

// ---- Moving around ----

void SketchCanvas::setView(const View &view)
{
    m_view = view;
    views()[m_project] = view;
    m_stale = true;
    m_settle.start();
    emit viewChanged();
    update();
}

void SketchCanvas::panBy(QPointF by)
{
    View v = m_view;
    v.origin -= by / v.zoom;
    setView(v);
}

void SketchCanvas::zoomAt(QPointF at, qreal factor)
{
    View v = m_view;
    v.zoom = qBound(MinZoom, m_view.zoom * factor, MaxZoom);
    v.origin = toCanvas(at) - at / v.zoom; // the point under the pointer stays where it is
    setView(v);
}

void SketchCanvas::zoomBy(qreal factor)
{
    zoomAt(QPointF(width() / 2, height() / 2), factor);
}

void SketchCanvas::fitTo(const QRectF &area, qreal closest)
{
    View v;
    if (!area.isNull() && width() > 0 && height() > 0) {
        v.zoom = qBound(MinZoom, qMin(width() / qMax(area.width(), 1.0), height() / qMax(area.height(), 1.0)) * 0.85, closest);
        v.origin = area.center() - QPointF(width(), height()) / (2 * v.zoom);
    }
    setView(v);
}

void SketchCanvas::fit()
{
    QRectF all;
    for (const Strokes::Stroke &s : std::as_const(m_strokes))
        all = all.isNull() ? s.bounds : all.united(s.bounds);
    fitTo(all, 2);
}

void SketchCanvas::showZone(const QString &id)
{
    if (const Strokes::Stroke *zone = stroke(id))
        fitTo(zone->bounds, 4);
}

void SketchCanvas::geometryChange(const QRectF &now, const QRectF &old)
{
    QQuickPaintedItem::geometryChange(now, old);
    m_stale = true;
    update();
}

// ---- Painting ----

Sketch::Look SketchCanvas::look() const
{
    Sketch::Look look;
    for (auto it = m_colors.cbegin(); it != m_colors.cend(); ++it)
        look.colors.insert(it.key(), it->value<QColor>());
    look.font = m_font;
    return look;
}

// What the zone tool can take hold of. Only shown while it is chosen.
void SketchCanvas::drawZoneTools(QPainter *p) const
{
    const Sketch::Look look = this->look();
    p->save();
    for (const Strokes::Stroke &s : std::as_const(m_strokes)) {
        if (!s.isZone() || s.id == m_editing)
            continue;
        const QColor color = look.color(s.color);
        p->setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap));
        const QRectF x = zoneClose(s).adjusted(7, 7, -7, -7);
        p->drawLine(x.topLeft(), x.bottomRight());
        p->drawLine(x.topRight(), x.bottomLeft());
        p->setBrush(m_paper);
        p->drawEllipse(zoneCorner(s).center(), 6, 6);
        p->setBrush(Qt::NoBrush);
    }
    if (m_action == QLatin1String("zone") && !m_newZone.isNull()) {
        p->setPen(QPen(look.color(m_color), 1.5, Qt::DashLine));
        p->drawRoundedRect(QRectF(toScreen(m_newZone.topLeft()), m_newZone.size() * m_view.zoom), 6, 6);
    }
    p->restore();
}

void SketchCanvas::drawGrid(QPainter *p, const QRectF &area) const
{
    // Canvas units like the board's paper: a line every 24, a stronger one every 120.
    for (const qreal unit : {24.0, 120.0}) {
        const qreal step = unit * m_view.zoom;
        if (step < 6) // too dense to help
            continue;
        p->setPen(QPen(unit > 24 ? m_gridMajor : m_grid, 1));
        const qreal x0 = std::floor(toCanvas(area.topLeft()).x() / unit) * unit;
        for (qreal x = toScreen({x0, 0}).x(); x <= area.right(); x += step)
            p->drawLine(QPointF(std::floor(x) + 0.5, area.top()), QPointF(std::floor(x) + 0.5, area.bottom()));
        const qreal y0 = std::floor(toCanvas(area.topLeft()).y() / unit) * unit;
        for (qreal y = toScreen({0, y0}).y(); y <= area.bottom(); y += step)
            p->drawLine(QPointF(area.left(), std::floor(y) + 0.5), QPointF(area.right(), std::floor(y) + 0.5));
    }
}

void SketchCanvas::renderCache(const QRectF &part)
{
    if (part.isNull()) {
        const qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;
        const QSize pixels(qCeil(width() * dpr), qCeil(height() * dpr));
        m_cacheView = m_view;
        m_stale = false;
        if (pixels.isEmpty()) {
            m_cache = {};
            return;
        }
        if (m_cache.size() != pixels)
            m_cache = QImage(pixels, QImage::Format_ARGB32_Premultiplied);
        m_cache.setDevicePixelRatio(dpr);
        m_cache.fill(Qt::transparent);
    } else if (m_cache.isNull()) {
        return;
    }
    QPainter q(&m_cache);
    q.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    if (!part.isNull()) { // whole pixels, or a seam would show around it
        const qreal dpr = m_cache.devicePixelRatio();
        const QRect pixels = QRectF(toScreen(part.topLeft()) * dpr, part.size() * m_view.zoom * dpr).toAlignedRect();
        const QRectF clip(QPointF(pixels.topLeft()) / dpr, QSizeF(pixels.size()) / dpr);
        q.setClipRect(clip);
        q.setCompositionMode(QPainter::CompositionMode_Clear);
        q.fillRect(clip, Qt::transparent);
        q.setCompositionMode(QPainter::CompositionMode_SourceOver);
    }
    q.scale(m_view.zoom, m_view.zoom);
    q.translate(-m_view.origin);
    const QRectF visible = part.isNull() ? QRectF(m_view.origin, QSizeF(width(), height()) / m_view.zoom) : part;
    const Sketch::Look look = this->look();
    for (const bool zones : {true, false}) { // the zones are behind everything
        for (const Strokes::Stroke &s : std::as_const(m_strokes)) {
            if (s.isZone() == zones && s.bounds.intersects(visible) && s.id != m_editing)
                Sketch::draw(&q, s, look);
        }
    }
}

void SketchCanvas::paint(QPainter *p)
{
    QRectF area = p->clipBoundingRect();
    if (area.isEmpty())
        area = boundingRect();
    p->fillRect(area, m_paper);
    drawGrid(p, area);
    if ((m_stale || m_cache.isNull()) && !m_settle.isActive())
        renderCache();
    if (!m_cache.isNull()) {
        if (m_cacheView.zoom == m_view.zoom && m_cacheView.origin == m_view.origin) {
            const qreal dpr = m_cache.devicePixelRatio();
            p->drawImage(area, m_cache, QRectF(area.topLeft() * dpr, area.size() * dpr));
        } else { // still moving: the last picture, moved along until it is redrawn
            p->save();
            p->translate((m_cacheView.origin - m_view.origin) * m_view.zoom);
            p->scale(m_view.zoom / m_cacheView.zoom, m_view.zoom / m_cacheView.zoom);
            p->drawImage(QPointF(0, 0), m_cache);
            p->restore();
        }
    }
    p->setRenderHint(QPainter::Antialiasing);
    if (!m_ink.isEmpty() || !m_sent.isEmpty()) { // handwriting, until it becomes text
        p->save();
        p->scale(m_view.zoom, m_view.zoom);
        p->translate(-m_view.origin);
        for (const Strokes::Stroke &s : std::as_const(m_sent))
            Sketch::draw(p, s, look());
        for (const Strokes::Stroke &s : std::as_const(m_ink))
            Sketch::draw(p, s, look());
        p->restore();
    }
    if (m_action == QLatin1String("draw")) {
        p->save();
        p->scale(m_view.zoom, m_view.zoom);
        p->translate(-m_view.origin);
        Sketch::draw(p, m_live, look());
        p->restore();
    } else if (m_action == QLatin1String("erase")) {
        QColor ring = look().color("ink");
        ring.setAlphaF(0.5f);
        p->setPen(QPen(ring, 1.5));
        p->setBrush(Qt::NoBrush);
        p->drawEllipse(m_last, EraserRadius, EraserRadius);
    }
    if (m_tool == QLatin1String("zone"))
        drawZoneTools(p);
}

// ---- Text and handwriting ----

QString SketchCanvas::addStroke(const Strokes::Stroke &s, bool keepOrder)
{
    QVariantMap fields{{"project", m_project}, {"tool", s.tool}, {"color", s.color}, {"size", s.size},
                       {"points", Strokes::encode(s.points)}};
    if (!s.shape.isEmpty())
        fields.insert("shape", s.shape);
    if (keepOrder)
        fields.insert("order", s.order);
    if (s.isZone())
        fields.insert("text", s.text);
    if (s.isText()) {
        fields.insert("text", s.text);
        fields.insert("fontSize", qRound(s.fontSize * 10) / 10.0);
    }
    return Workspace::instance()->add("stroke", fields);
}

QVariantMap SketchCanvas::textAt(QPointF at) const
{
    const qreal slack = 6 / m_view.zoom;
    for (qsizetype i = m_strokes.size() - 1; i >= 0; --i) { // the newest is on top
        const Strokes::Stroke &s = m_strokes[i];
        const QRectF where = s.isText() ? s.bounds : s.isZone() ? Sketch::zoneTitle(s, m_font) : QRectF();
        if (!where.isNull() && where.adjusted(-slack, -slack, slack, slack).contains(toCanvas(at)))
            return textOf(s.id);
    }
    return {};
}

QVariantMap SketchCanvas::textOf(const QString &id) const
{
    const Strokes::Stroke *s = stroke(id);
    if (!s || !(s->isText() || s->isZone()))
        return {};
    const QRectF where = s->isText() ? s->bounds : Sketch::zoneTitle(*s, m_font);
    const QPointF corner = toScreen(where.topLeft());
    // The letters are as high as the zone's name is drawn: its box is that much higher than its letters.
    const qreal size = s->isText() ? s->fontSize : where.height() * Sketch::FontPixels / QFontMetricsF(Sketch::font(m_font)).height();
    return {{"id", s->id}, {"x", corner.x()}, {"y", corner.y()}, {"text", s->text}, {"color", s->color},
            {"pixelSize", size * m_view.zoom}, {"zone", s->isZone()}};
}

qreal SketchCanvas::textPixelSize() const
{
    return Strokes::textSize(m_size) * m_view.zoom;
}

void SketchCanvas::setText(const QString &id, QPointF at, const QString &text)
{
    const QString clean = text.trimmed().isEmpty() ? QString() : text;
    if (id.isEmpty()) {
        if (clean.isEmpty())
            return;
        Strokes::Stroke s;
        s.tool = QStringLiteral("text");
        s.color = m_color;
        s.size = m_size;
        s.fontSize = Strokes::textSize(m_size);
        s.text = clean;
        const QPointF c = toCanvas(at);
        s.points.append({float(c.x()), float(c.y()), -1});
        const QString made = addStroke(s);
        if (!made.isEmpty())
            commit({}, {made});
        return;
    }
    const Strokes::Stroke *s = stroke(id);
    if (!s || s->text == clean)
        return;
    if (!clean.isEmpty())
        commit({{id, QJsonObject{{"text", clean}, {"erased", ""}}}}); // the eraser's marks were for the old letters
    else if (!s->isZone()) // a zone keeps its name instead
        commit({{id, QJsonObject{{Record::Deleted, true}}}});
}

void SketchCanvas::readNow()
{
    if (m_ink.isEmpty())
        return;
    m_pause.stop();
    read();
}

void SketchCanvas::keepInk(const QList<Strokes::Stroke> &ink)
{
    if (ink.isEmpty() || m_project.isEmpty())
        return;
    QStringList ids;
    for (const Strokes::Stroke &s : ink) {
        const QString id = addStroke(s);
        if (!id.isEmpty())
            ids.append(id);
    }
    if (!ids.isEmpty())
        commit({}, ids);
}

void SketchCanvas::read()
{
    if (m_ink.isEmpty())
        return;
    if (!m_sent.isEmpty()) { // one at a time: try again when the last one is back
        m_pause.start();
        return;
    }
    m_sent = std::exchange(m_ink, {});
    m_inkProject = m_project;
    if (m_inkSmart) { // the shapes come out clean, and only the rest is read
        QList<QList<QPointF>> drawn;
        for (const Strokes::Stroke &s : std::as_const(m_sent))
            drawn.append(onScreen(s, m_view.zoom));
        const QList<Shapes::Shape> found = Shapes::sortOut(drawn);
        QStringList added;
        for (qsizetype i = found.size() - 1; i >= 0; --i) {
            if (found[i].name.isEmpty())
                continue;
            Shapes::Shape shape = found[i];
            for (QPointF &p : shape.points)
                p /= m_view.zoom;
            Strokes::Stroke s = m_sent.takeAt(i);
            makeShape(&s, shape);
            if (const QString id = addStroke(s); !id.isEmpty())
                added.append(id);
        }
        if (!added.isEmpty())
            commit({}, added);
        if (m_sent.isEmpty()) {
            emit readingChanged();
            update();
            return;
        }
    }
    // The recognizer wants the letters about as big as they were written on the screen.
    Handwriting::Ink ink;
    for (const Strokes::Stroke &s : std::as_const(m_sent)) {
        ink.append(onScreen(s, m_view.zoom));
    }
    const QList<Handwriting::Ink> lines = Handwriting::lines(ink);
    QList<QRectF> boxes; // of each line, on the canvas
    for (const Handwriting::Ink &line : lines) {
        const QRectF b = Handwriting::box(line);
        boxes.append(QRectF(b.topLeft() / m_view.zoom, b.size() / m_view.zoom));
    }
    Handwriting::recognize(lines, this, [this, boxes](const QStringList &text) {
        const QList<Strokes::Stroke> sent = std::exchange(m_sent, {});
        if (m_inkProject != m_project) { // the canvas moved on to another project meanwhile
            emit readingChanged();
            return;
        }
        if (text.isEmpty()) {
            keepInk(sent);
            emit notice(QStringLiteral("Could not read that, so it stays as drawn."));
        } else {
            // The typed letters get the size of the written ones: "one" is lower than "All", so compare
            // the ink with exactly these words. Handwriting is often narrower than type, so the width only
            // matters for a line that slants, which would otherwise grow far too tall.
            const QFontMetricsF m(Sketch::font(m_font));
            qreal size = 0;
            QRectF first;
            for (qsizetype i = 0; i < text.size(); ++i) {
                const QRectF typed = m.tightBoundingRect(text[i]);
                if (i == 0)
                    first = typed;
                const qreal high = boxes[i].height() / qMax(typed.height(), 1.0), wide = boxes[i].width() / qMax(typed.width(), 1.0);
                size += qMin(high, 2.5 * wide) / text.size();
            }
            size = qBound(4.0, size * Sketch::FontPixels, 400.0);
            Strokes::Stroke t;
            t.tool = QStringLiteral("text");
            t.color = sent.first().color;
            t.size = sent.first().size;
            t.fontSize = float(size);
            t.text = text.join(QLatin1Char('\n'));
            // And their place: the ink of the first line is where its letters go.
            const QPointF at = boxes.first().topLeft() - QPointF(first.left(), m.ascent() + first.top()) * size / Sketch::FontPixels;
            t.points.append({float(at.x()), float(at.y()), -1});
            const QString id = addStroke(t);
            if (!id.isEmpty())
                commit({}, {id});
        }
        if (!m_ink.isEmpty())
            m_pause.start();
        emit readingChanged();
        update();
    });
    update();
}
