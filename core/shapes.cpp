#include "shapes.h"

#include <QLineF>
#include <QRectF>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace Shapes {
namespace {

qreal length(const QList<QPointF> &p)
{
    qreal sum = 0;
    for (qsizetype i = 1; i < p.size(); ++i)
        sum += QLineF(p[i - 1], p[i]).length();
    return sum;
}

QRectF bounds(const QList<QPointF> &p)
{
    qreal l = p[0].x(), r = l, t = p[0].y(), b = t;
    for (const QPointF &q : p) {
        l = qMin(l, q.x());
        r = qMax(r, q.x());
        t = qMin(t, q.y());
        b = qMax(b, q.y());
    }
    return QRectF(l, t, r - l, b - t);
}

qreal distance(QPointF p, QPointF a, QPointF b)
{
    const QPointF ab = b - a;
    const qreal len = QPointF::dotProduct(ab, ab);
    const qreal t = len > 0 ? qBound(0.0, QPointF::dotProduct(p - a, ab) / len, 1.0) : 0.0;
    const QPointF d = p - (a + t * ab);
    return std::hypot(d.x(), d.y());
}

// The same line with its points the same distance apart, so a slow part does not count more.
QList<QPointF> resample(const QList<QPointF> &p, int count)
{
    const qreal step = length(p) / (count - 1);
    QList<QPointF> out{p[0]};
    qreal carried = 0;
    for (qsizetype i = 1; i < p.size() && step > 0; ++i) {
        QPointF a = p[i - 1];
        const QPointF b = p[i];
        qreal seg = QLineF(a, b).length();
        while (carried + seg >= step && out.size() < count) {
            const qreal t = (step - carried) / seg;
            a = a + (b - a) * t;
            out.append(a);
            seg = QLineF(a, b).length();
            carried = 0;
        }
        carried += seg;
    }
    while (out.size() < count)
        out.append(p.last());
    return out;
}

// The few corners that keep the line within `tolerance` of the drawing (Douglas–Peucker).
void simplify(const QList<QPointF> &p, qsizetype from, qsizetype to, qreal tolerance, QList<qsizetype> &keep)
{
    qreal worst = 0;
    qsizetype at = -1;
    for (qsizetype i = from + 1; i < to; ++i) {
        const qreal d = distance(p[i], p[from], p[to]);
        if (d > worst) {
            worst = d;
            at = i;
        }
    }
    if (at < 0 || worst <= tolerance)
        return;
    simplify(p, from, at, tolerance, keep);
    keep.append(at);
    simplify(p, at, to, tolerance, keep);
}

QList<QPointF> corners(const QList<QPointF> &p, qreal tolerance)
{
    QList<qsizetype> keep{0};
    simplify(p, 0, p.size() - 1, tolerance, keep);
    keep.append(p.size() - 1);
    QList<QPointF> out;
    for (qsizetype i : keep)
        out.append(p[i]);
    return out;
}

// Drops corners where the line hardly turns.
QList<QPointF> straighten(QList<QPointF> c, bool closed)
{
    for (bool changed = true; changed && c.size() > (closed ? 3 : 2);) {
        changed = false;
        const qsizetype n = c.size();
        for (qsizetype i = closed ? 0 : 1; i < (closed ? n : n - 1); ++i) {
            const QPointF a = c[(i + n - 1) % n], b = c[i], d = c[(i + 1) % n];
            const qreal turn = std::abs(QLineF(a, b).angleTo(QLineF(b, d)));
            if (qMin(turn, 360 - turn) < 25) {
                c.removeAt(i);
                changed = true;
                break;
            }
        }
    }
    return c;
}

// A line close to level, upright or diagonal becomes exactly that.
QPointF snapAngle(QPointF from, QPointF to)
{
    QLineF l(from, to);
    const qreal a = l.angle(), nearest = std::round(a / 45) * 45;
    if (std::abs(a - nearest) >= 7)
        return to;
    const int step = int(nearest) % 180;
    if (step == 0) // level: the same height exactly, which sin() and cos() would miss by a hair
        return {from.x() + (to.x() > from.x() ? 1 : -1) * l.length(), from.y()};
    if (step == 90)
        return {from.x(), from.y() + (to.y() > from.y() ? 1 : -1) * l.length()};
    l.setAngle(nearest);
    return l.p2();
}

QList<QPointF> closedLoop(QList<QPointF> c)
{
    c.append(c.first());
    return c;
}

} // namespace

QList<QPointF> arrow(QPointF from, QPointF tip)
{
    const qreal shaft = QLineF(from, tip).length();
    if (shaft <= 0)
        return {from, tip};
    QLineF back(tip, from);
    back.setLength(qBound(8.0, 0.18 * shaft, 40.0));
    QLineF left = back, right = back;
    left.setAngle(back.angle() + 28);
    right.setAngle(back.angle() - 28);
    return {from, tip, left.p2(), tip, right.p2()};
}

QList<QPointF> ellipse(const QRectF &box)
{
    QList<QPointF> out;
    constexpr int Steps = 72;
    for (int i = 0; i <= Steps; ++i) {
        const qreal t = 2 * M_PI * i / Steps;
        out.append(box.center() + QPointF(box.width() / 2 * std::cos(t), box.height() / 2 * std::sin(t)));
    }
    return out;
}

QList<QPointF> rectangle(const QRectF &box)
{
    return closedLoop({box.topLeft(), box.topRight(), box.bottomRight(), box.bottomLeft()});
}

QList<QPointF> diamond(const QRectF &box)
{
    const QPointF c = box.center();
    return closedLoop({{c.x(), box.top()}, {box.right(), c.y()}, {c.x(), box.bottom()}, {box.left(), c.y()}});
}

QList<QPointF> triangle(const QRectF &box)
{
    return closedLoop({{box.center().x(), box.top()}, box.bottomRight(), box.bottomLeft()});
}

Shape drag(const QString &name, QPointF from, QPointF to, bool even)
{
    if (name == QLatin1String("line") || name == QLatin1String("arrow")) {
        if (even) {
            QLineF l(from, to);
            const qreal nearest = std::round(l.angle() / 45) * 45;
            l.setAngle(nearest);
            to = snapAngle(from, l.p2()); // exact when it is level or upright
        }
        return {name, name == QLatin1String("line") ? QList<QPointF>{from, to} : arrow(from, to)};
    }
    QPointF by = to - from;
    if (even) {
        const qreal side = qMax(std::abs(by.x()), std::abs(by.y()));
        by = {by.x() < 0 ? -side : side, by.y() < 0 ? -side : side};
    }
    const QRectF box = QRectF(from, from + by).normalized();
    if (name == QLatin1String("ellipse"))
        return {name, ellipse(box)};
    if (name == QLatin1String("triangle"))
        return {name, triangle(box)};
    if (name == QLatin1String("diamond"))
        return {name, diamond(box)};
    return {QStringLiteral("rectangle"), rectangle(box)};
}

bool surely(const Shape &s)
{
    // Not a triangle or an arrow: a D or an L can be taken for one.
    static const QStringList sharp{QStringLiteral("rectangle"), QStringLiteral("square"), QStringLiteral("diamond")};
    if (!sharp.contains(s.name))
        return false;
    const QRectF box = bounds(s.points);
    return qMax(box.width(), box.height()) >= 60;
}

QList<Shape> sortOut(const QList<QList<QPointF>> &lines)
{
    QList<Shape> out;
    QList<QRectF> boxes;
    for (const QList<QPointF> &l : lines) {
        out.append(l.isEmpty() ? Shape{} : recognize(l));
        boxes.append(l.isEmpty() ? QRectF() : bounds(l));
    }
    const auto biggest = [](const QRectF &r) { return qMax(r.width(), r.height()); };
    QList<bool> certain;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        // Also what has other lines inside it, such as a circle around a word.
        const bool closed = !out[i].name.isEmpty() && out[i].points.first() == out[i].points.last();
        bool around = false;
        for (qsizetype j = 0; j < lines.size() && closed; ++j)
            around = around || (j != i && biggest(boxes[j]) > 8 && biggest(boxes[i]) > 1.6 * biggest(boxes[j]) && boxes[i].contains(boxes[j]));
        certain.append(surely(out[i]) || around);
    }
    for (qsizetype i = 0; i < lines.size(); ++i) {
        if (out[i].name.isEmpty() || certain[i])
            continue;
        // The rest could be a letter: an O, an l, an L. It is one if it is small, or if other writing is
        // next to it. A line much longer than what is around it, such as under a word, is a line.
        const qreal size = biggest(boxes[i]);
        bool letter = size < 60;
        for (qsizetype j = 0; j < lines.size() && !letter; ++j) {
            if (j == i || certain[j])
                continue;
            const qreal reach = 0.5 * qMin(size, qMax(biggest(boxes[j]), 20.0));
            letter = size < 3 * qMax(biggest(boxes[j]), 20.0) && boxes[i].adjusted(-reach, -reach, reach, reach).intersects(boxes[j].adjusted(-1, -1, 1, 1));
        }
        if (letter)
            out[i] = {};
    }
    return out;
}

Shape recognize(const QList<QPointF> &drawn)
{
    if (drawn.size() < 3)
        return {};
    const qreal total = length(drawn);
    const QRectF box = bounds(drawn);
    const qreal size = std::hypot(box.width(), box.height());
    if (size < 8 || total < 10) // a dot or a tick
        return {};
    const QList<QPointF> p = resample(drawn, 96);
    const QPointF first = p.first(), last = p.last();
    const qreal gap = QLineF(first, last).length();

    // ---- Open lines ----
    if (gap > 0.22 * total) {
        if (gap / total > 0.93)
            return {"line", {first, snapAngle(first, last)}};
        // An arrow: a long shaft, then the head drawn around its end without lifting the pen.
        const QList<QPointF> c = straighten(corners(p, 0.04 * size), false);
        if (c.size() >= 3) {
            const QPointF tip = c[1];
            const qreal shaft = QLineF(c[0], tip).length();
            const bool headNearTip = std::all_of(c.begin() + 2, c.end(), [&](QPointF q) { return QLineF(q, tip).length() < 0.4 * shaft; });
            if (shaft > 0.45 * total && headNearTip) {
                return {"arrow", arrow(c[0], snapAngle(c[0], tip))};
            }
        }
        if (c.size() <= 5) {
            QList<QPointF> clean{c[0]};
            for (qsizetype i = 1; i < c.size(); ++i)
                clean.append(snapAngle(clean.last(), c[i]));
            return {"polyline", clean};
        }
        return {};
    }

    // ---- Closed outlines ----
    // How far each point is from the ellipse that fills the box, as a share of the box.
    const QPointF centre = box.center();
    const qreal rx = qMax(box.width() / 2, 1.0), ry = qMax(box.height() / 2, 1.0);
    qreal off = 0;
    for (const QPointF &q : p) {
        const QPointF d = q - centre;
        off += std::abs(std::hypot(d.x() / rx, d.y() / ry) - 1);
    }
    off /= p.size();
    // How far each point is from the nearest side of the box: small for a rectangle, even a wobbly one.
    qreal edge = 0;
    for (const QPointF &q : p)
        edge += qMin(qMin(q.x() - box.left(), box.right() - q.x()), qMin(q.y() - box.top(), box.bottom() - q.y()));
    edge /= p.size() * qMin(rx, ry);
    if (edge < 0.06) {
        if (qAbs(box.width() - box.height()) < 0.12 * qMax(box.width(), box.height())) {
            const qreal side = (box.width() + box.height()) / 2;
            return {"square", rectangle(QRectF(centre - QPointF(side, side) / 2, QSizeF(side, side)))};
        }
        return {"rectangle", rectangle(box)};
    }

    // Corners of the loop, found from the point farthest from where it started, so no corner is split.
    qsizetype far = 0;
    for (qsizetype i = 1; i < p.size(); ++i) {
        if (QLineF(p[i], first).length() > QLineF(p[far], first).length())
            far = i;
    }
    QList<QPointF> loop = p.mid(far) + p.mid(1, far);
    loop.append(loop.first());
    QList<QPointF> c = corners(loop, 0.06 * size);
    c.removeLast(); // the same as the first
    c = straighten(c, true);

    if (c.size() <= 4 || off > 0.16) {
        if (c.size() == 3)
            return {"triangle", closedLoop(c)};
        if (c.size() == 4) {
            // Square to the page: a rectangle from the box. Corners on the middle of the sides: a diamond.
            bool level = true, middle = true;
            for (qsizetype i = 0; i < 4; ++i) {
                const QLineF side(c[i], c[(i + 1) % 4]);
                const qreal a = std::fmod(side.angle(), 90);
                level = level && qMin(a, 90 - a) < 14;
                const qreal dx = std::abs(c[i].x() - centre.x()) / rx, dy = std::abs(c[i].y() - centre.y()) / ry;
                middle = middle && qMin(dx, dy) < 0.3;
            }
            if (level) {
                if (qAbs(box.width() - box.height()) < 0.12 * qMax(box.width(), box.height())) {
                    const qreal side = (box.width() + box.height()) / 2;
                    return {"square", rectangle(QRectF(centre - QPointF(side, side) / 2, QSizeF(side, side)))};
                }
                return {"rectangle", rectangle(box)};
            }
            if (middle)
                return {"diamond", diamond(box)};
            return {"polygon", closedLoop(c)};
        }
        if (c.size() >= 5 && c.size() <= 8)
            return {"polygon", closedLoop(c)};
    }
    if (off < 0.16) {
        if (qAbs(rx - ry) < 0.12 * qMax(rx, ry)) {
            const qreal r = (rx + ry) / 2;
            return {"circle", ellipse(QRectF(centre - QPointF(r, r), QSizeF(2 * r, 2 * r)))};
        }
        return {"ellipse", ellipse(QRectF(centre - QPointF(rx, ry), QSizeF(2 * rx, 2 * ry)))};
    }
    return {};
}

}
