#include "strokes.h"

#include <QJsonValue>
#include <QStringList>
#include <cmath>
#include <utility>

namespace Strokes {

float baseWidth(int size, bool highlighter)
{
    static const float pen[] = {2, 4, 8}, marker[] = {12, 20, 32};
    const int i = qBound(1, size, 3) - 1;
    return highlighter ? marker[i] : pen[i];
}

float textSize(int size)
{
    static const float sizes[] = {16, 24, 36};
    return sizes[qBound(1, size, 3) - 1];
}

float Stroke::width(float pressure) const
{
    const float base = baseWidth(size, highlighter());
    if (highlighter())
        return base;
    // Without a pen the line is a little thinner than the thickest a pen can press.
    return base * (pressure < 0 ? 0.75f : 0.3f + 0.7f * qBound(0.f, pressure, 1.f));
}

QString encode(const QList<Point> &points)
{
    QString out;
    out.reserve(points.size() * 16);
    for (const Point &p : points) {
        if (!out.isEmpty())
            out += QLatin1Char(' ');
        out += QString::number(p.x, 'f', 1) + QLatin1Char(' ') + QString::number(p.y, 'f', 1) + QLatin1Char(' ')
             + (p.pressure < 0 ? QStringLiteral("-1") : QString::number(p.pressure, 'f', 2));
    }
    return out;
}

QString encodeTrails(const QList<Trail> &trails)
{
    const auto number = [](double v) { return QString::number(v, 'f', 3); };
    QStringList out;
    for (const Trail &t : trails) {
        QString one = number(t.radius);
        for (const QPointF &p : t.points)
            one += QLatin1Char(' ') + number(p.x()) + QLatin1Char(' ') + number(p.y());
        out += one;
    }
    return out.join(QLatin1Char(';'));
}

static QList<Trail> decodeTrails(const QString &text)
{
    QList<Trail> out;
    for (QStringView one : QStringView(text).split(QLatin1Char(';'), Qt::SkipEmptyParts)) {
        const QList<QStringView> parts = one.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        Trail t{parts.value(0).toFloat(), {}};
        for (qsizetype i = 1; i + 1 < parts.size(); i += 2)
            t.points.append({parts[i].toDouble(), parts[i + 1].toDouble()});
        if (!t.points.isEmpty())
            out.append(t);
    }
    return out;
}

QRectF Stroke::box() const
{
    if (points.isEmpty())
        return {};
    float left = points[0].x, right = left, top = points[0].y, bottom = top;
    for (const Point &p : points) {
        left = qMin(left, p.x);
        right = qMax(right, p.x);
        top = qMin(top, p.y);
        bottom = qMax(bottom, p.y);
    }
    return QRectF(left, top, right - left, bottom - top);
}

void Stroke::updateBounds()
{
    bounds = box();
    if (isText()) {
        qsizetype longest = 1;
        const QStringList lines = text.split(QLatin1Char('\n'));
        for (const QString &l : lines)
            longest = qMax(longest, l.size());
        bounds.setSize(QSizeF(0.6 * fontSize * longest, 1.35 * fontSize * lines.size()));
    } else if (!isZone()) {
        float widest = 0;
        for (const Point &p : std::as_const(points))
            widest = qMax(widest, width(p.pressure));
        bounds.adjust(-widest / 2, -widest / 2, widest / 2, widest / 2);
    }
}

Stroke decode(const Record &r)
{
    Stroke s;
    s.id = r.id;
    s.tool = r.data.value("tool").toString();
    s.color = r.data.value("color").toString();
    s.size = r.data.value("size").toInt(2);
    s.order = r.data.value("order").toDouble();
    s.stamp = r.stamps.value("updatedAt").toString(); // the clock's stamp: the time itself can be the same twice
    s.shape = r.data.value("shape").toString();
    s.text = r.data.value("text").toString();
    s.fontSize = float(r.data.value("fontSize").toDouble(textSize(s.size)));
    s.erased = decodeTrails(r.data.value("erased").toString());
    const QString text = r.data.value("points").toString();
    const QList<QStringView> parts = QStringView(text).split(QLatin1Char(' '), Qt::SkipEmptyParts);
    s.points.reserve(parts.size() / 3);
    for (qsizetype i = 0; i + 2 < parts.size(); i += 3)
        s.points.append({parts[i].toFloat(), parts[i + 1].toFloat(), parts[i + 2].toFloat()});
    s.updateBounds();
    return s;
}

QList<QList<Point>> cut(const Stroke &s, QPointF at, qreal radius, bool *hit)
{
    *hit = false;
    const auto reach = [&](float pressure) { return radius + s.width(pressure) / 2; };
    if (s.points.size() == 1) { // a dot
        const Point &p = s.points[0];
        *hit = std::hypot(p.x - at.x(), p.y - at.y()) <= reach(p.pressure);
        return *hit ? QList<QList<Point>>{} : QList<QList<Point>>{s.points};
    }
    QList<QList<Point>> pieces;
    QList<Point> piece;
    const auto finish = [&] {
        qreal length = 0;
        for (qsizetype i = 1; i < piece.size(); ++i)
            length += std::hypot(piece[i].x - piece[i - 1].x, piece[i].y - piece[i - 1].y);
        // Shorter than this it is a speck next to the eraser, not a line.
        if (length > 0.5 * radius + 0.25 * baseWidth(s.size, s.highlighter()))
            pieces.append(piece);
        piece.clear();
    };
    for (qsizetype i = 1; i < s.points.size(); ++i) {
        const Point &a = s.points[i - 1], &b = s.points[i];
        // Where the line from a to b, as a + t(b - a), is inside the circle: between t0 and t1.
        const double dx = b.x - a.x, dy = b.y - a.y, fx = a.x - at.x(), fy = a.y - at.y();
        const double r = reach((a.pressure + b.pressure) / 2);
        const double qa = dx * dx + dy * dy, qb = fx * dx + fy * dy, qc = fx * fx + fy * fy - r * r;
        double t0 = 0, t1 = qc <= 0 ? 1 : -1;
        if (qa > 0) {
            const double root = qb * qb - qa * qc;
            t0 = root < 0 ? 0 : (-qb - std::sqrt(root)) / qa;
            t1 = root < 0 ? -1 : (-qb + std::sqrt(root)) / qa;
        }
        if (t1 <= 0 || t0 >= 1) { // not touched
            if (piece.isEmpty())
                piece.append(a);
            piece.append(b);
            continue;
        }
        *hit = true;
        const auto between = [&](double t) {
            return Point{float(a.x + t * dx), float(a.y + t * dy), float(a.pressure + t * (b.pressure - a.pressure))};
        };
        if (t0 > 0) {
            if (piece.isEmpty())
                piece.append(a);
            piece.append(between(t0));
        }
        finish();
        if (t1 < 1)
            piece = {between(t1), b};
    }
    if (!*hit)
        return {s.points};
    finish();
    return pieces;
}

const QList<QPair<QString, QString>> &colors()
{
    // The same as the Paper theme in app/theme/theme.json.
    static const QList<QPair<QString, QString>> all{
        {"ink", "#14213D"}, {"blue", "#2963EA"}, {"orange", "#EF5C11"},
        {"red", "#DC3B40"}, {"green", "#1E9E5A"}, {"purple", "#7C4DEB"}};
    return all;
}

}
