#include "sketch.h"

#include <QFontMetricsF>
#include <QMap>
#include <QPainter>
#include <QTextBoundaryFinder>
#include <QTextLayout>
#include <QtMath>

using Strokes::Stroke;

namespace Sketch {

static constexpr qreal ZoneTitleSize = 18;
static constexpr int TextFlags = Qt::AlignLeft | Qt::AlignTop | Qt::TextDontClip;

QColor Look::color(const QString &name) const
{
    const QColor c = colors.value(name, colors.value(QStringLiteral("ink")));
    return c.isValid() ? c : QColor(Qt::black);
}

Look paper()
{
    Look look;
    for (const auto &[name, value] : Strokes::colors())
        look.colors.insert(name, QColor(value));
    look.font = QStringLiteral("Noto Sans");
    return look;
}

QFont font(const QString &family)
{
    QFont f(family.isEmpty() ? QStringLiteral("sans-serif") : family);
    f.setPixelSize(FontPixels);
    f.setHintingPreference(QFont::PreferNoHinting); // or the letters would not scale evenly
    return f;
}

static QRectF measureText(QPointF at, const QString &text, qreal size, const QString &family)
{
    const QFontMetricsF m(font(family));
    const QRectF r = m.boundingRect(QRectF(0, 0, 1e6, 1e6), Qt::AlignLeft | Qt::AlignTop, text.isEmpty() ? QStringLiteral(" ") : text);
    return QRectF(at, r.size() * size / FontPixels);
}

QRectF zoneTitle(const Stroke &zone, const QString &family)
{
    QRectF r = measureText(zone.box().topLeft(), zone.text, ZoneTitleSize, family);
    r.moveBottom(zone.box().top() - 4);
    return r;
}

QRectF measure(const Stroke &s, const QString &family)
{
    if (s.points.isEmpty())
        return {};
    if (s.isText())
        return measureText({s.points[0].x, s.points[0].y}, s.text, s.fontSize, family);
    if (s.isZone())
        return s.box().adjusted(-2, -2, 2, 2).united(zoneTitle(s, family));
    return s.bounds;
}

static void letters(QPainter *p, QPointF at, const QString &text, qreal size, const QColor &color, const QString &family)
{
    p->save();
    p->translate(at);
    p->scale(size / FontPixels, size / FontPixels);
    p->setFont(font(family));
    p->setPen(color);
    p->drawText(QRectF(0, 0, 1, 1), TextFlags, text);
    p->restore();
}

static void drawText(QPainter *p, const Stroke &s, const Look &look)
{
    const QPointF at(s.points[0].x, s.points[0].y);
    if (s.erased.isEmpty())
        return letters(p, at, s.text, s.fontSize, look.color(s.color), look.font);
    // On its own layer first, so the eraser takes away these letters and nothing under them.
    QRectF part = s.bounds.intersected(p->worldTransform().inverted().mapRect(QRectF(p->window())));
    if (p->hasClipping())
        part = part.intersected(p->clipBoundingRect());
    if (part.isEmpty())
        return;
    const QTransform toDevice = p->deviceTransform();
    const QRect pixels = toDevice.mapRect(part).toAlignedRect();
    QImage layer(pixels.size(), QImage::Format_ARGB32_Premultiplied);
    if (layer.isNull())
        return;
    layer.fill(Qt::transparent);
    QPainter q(&layer);
    q.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    q.setTransform(toDevice * QTransform::fromTranslate(-pixels.x(), -pixels.y()));
    letters(&q, at, s.text, s.fontSize, look.color(s.color), look.font);
    q.setCompositionMode(QPainter::CompositionMode_DestinationOut);
    for (const Strokes::Trail &t : s.erased) {
        q.setPen(QPen(Qt::black, 2 * t.radius * s.fontSize, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPolygonF line;
        for (const QPointF &point : t.points)
            line << at + point * s.fontSize;
        if (line.size() == 1)
            q.drawPoint(line.first());
        else
            q.drawPolyline(line);
    }
    q.end();
    p->save();
    p->resetTransform();
    const qreal ratio = p->deviceTransform().m11(); // what is left is the screen's own scale
    layer.setDevicePixelRatio(ratio);
    p->drawImage(QPointF(pixels.topLeft()) / ratio, layer);
    p->restore();
}

static void drawZone(QPainter *p, const Stroke &s, const Look &look)
{
    QColor color = look.color(s.color);
    letters(p, zoneTitle(s, look.font).topLeft(), s.text, ZoneTitleSize, color, look.font);
    QColor fill = color;
    fill.setAlphaF(0.04f);
    color.setAlphaF(0.6f);
    p->save();
    p->setPen(QPen(color, 1.5));
    p->setBrush(fill);
    p->drawRoundedRect(s.box(), 6, 6);
    p->restore();
}

void draw(QPainter *p, const Stroke &s, const Look &look)
{
    if (s.points.isEmpty())
        return;
    if (s.isText())
        return drawText(p, s, look);
    if (s.isZone())
        return drawZone(p, s, look);
    QColor color = look.color(s.color);
    if (s.highlighter())
        color.setAlphaF(0.35f);
    QPen pen(color, s.width(s.points[0].pressure), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    if (s.points.size() == 1) {
        p->setPen(pen);
        p->drawPoint(QPointF(s.points[0].x, s.points[0].y));
        return;
    }
    if (s.highlighter()) {
        // One line, so the see-through colour does not darken where its pieces meet.
        p->setPen(pen);
        QPolygonF line;
        line.reserve(s.points.size());
        for (const Strokes::Point &pt : s.points)
            line << QPointF(pt.x, pt.y);
        p->drawPolyline(line);
        return;
    }
    // The pen gets wider where it was pressed harder.
    for (qsizetype i = 1; i < s.points.size(); ++i) {
        const Strokes::Point &a = s.points[i - 1], &b = s.points[i];
        pen.setWidthF(s.width((a.pressure + b.pressure) / 2));
        p->setPen(pen);
        p->drawLine(QPointF(a.x, a.y), QPointF(b.x, b.y));
    }
}

// Only this text, on nothing. Its corner is the corner of the picture.
static QImage inkOf(const Stroke &text, const Look &look, qreal scale)
{
    QImage image((text.bounds.size() * scale).toSize().expandedTo({1, 1}), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    p.scale(scale, scale);
    p.translate(-text.bounds.topLeft());
    draw(&p, text, look);
    return image;
}

static int inkIn(const QImage &image, const QRect &area)
{
    const QRect r = area.intersected(image.rect());
    int n = 0;
    for (int y = r.top(); y <= r.bottom(); ++y) {
        const QRgb *row = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = r.left(); x <= r.right(); ++x)
            n += qAlpha(row[x]) > 90;
    }
    return n;
}

static qreal scaleFor(const Stroke &text, qreal letter)
{
    return qMin(letter / qMax(1.f, text.fontSize), 3000 / qMax(1.0, qMax(text.bounds.width(), text.bounds.height())));
}

bool inkLeft(const Stroke &text, const Look &look)
{
    const QImage image = inkOf(text, look, scaleFor(text, 48));
    return inkIn(image, image.rect()) >= 4;
}

// The pieces of ink in a picture: for each pixel the number of its piece, or -1.
struct Piece {
    QRect box;
    QList<QPoint> pixels;
};
static QList<Piece> pieces(const QImage &image, QList<int> *of)
{
    const int w = image.width(), h = image.height();
    of->fill(-1, qsizetype(w) * h);
    const auto ink = [&](int x, int y) { return qAlpha(reinterpret_cast<const QRgb *>(image.constScanLine(y))[x]) > 20; };
    QList<Piece> out;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            if (of->at(qsizetype(y) * w + x) >= 0 || !ink(x, y))
                continue;
            const int number = int(out.size());
            Piece piece{QRect(x, y, 1, 1), {QPoint(x, y)}};
            (*of)[qsizetype(y) * w + x] = number;
            for (qsizetype i = 0; i < piece.pixels.size(); ++i) {
                const QPoint p = piece.pixels[i];
                piece.box = piece.box.united(QRect(p, QSize(1, 1)));
                for (int ny = qMax(0, p.y() - 1); ny <= qMin(h - 1, p.y() + 1); ++ny) {
                    for (int nx = qMax(0, p.x() - 1); nx <= qMin(w - 1, p.x() + 1); ++nx) {
                        int &n = (*of)[qsizetype(ny) * w + nx];
                        if (n < 0 && ink(nx, ny)) {
                            n = number;
                            piece.pixels.append({nx, ny});
                        }
                    }
                }
            }
            out.append(piece);
        }
    }
    return out;
}

QList<Strokes::Trail> crumbs(const Stroke &text, const Look &look)
{
    const qreal scale = scaleFor(text, 64), letter = scale * text.fontSize; // in pixels
    Stroke whole = text;
    whole.erased.clear();
    QList<int> of, unused;
    const QList<Piece> before = pieces(inkOf(whole, look, scale), &of);
    const QImage now = inkOf(text, look, scale);
    QList<Strokes::Trail> out;
    for (const Piece &piece : pieces(now, &unused)) {
        // Small, and only a bit of what was there: the dot of an i is small too, but it is whole.
        const QPoint first = piece.pixels.first();
        const int from = of.value(qsizetype(first.y()) * now.width() + first.x(), -1);
        if (from < 0 || qMax(piece.box.width(), piece.box.height()) > 0.17 * letter || piece.pixels.size() > 0.3 * before[from].pixels.size())
            continue;
        // Over its own pixels only, row by row, so the letters next to it stay as they are.
        QMap<int, QPair<int, int>> rows;
        for (const QPoint &p : piece.pixels) {
            const auto row = rows.constFind(p.y());
            rows[p.y()] = row == rows.cend() ? qMakePair(p.x(), p.x()) : qMakePair(qMin(row->first, p.x()), qMax(row->second, p.x()));
        }
        Strokes::Trail t{float(1.6 / letter), {}};
        for (auto it = rows.cbegin(); it != rows.cend(); ++it) {
            t.points.append(QPointF(it->first + 0.5, it.key() + 0.5) / letter);
            if (it->second > it->first)
                t.points.append(QPointF(it->second + 0.5, it.key() + 0.5) / letter);
        }
        out.append(t);
    }
    return out;
}

QString readable(const Stroke &text, const Look &look)
{
    if (text.erased.isEmpty())
        return {};
    const qreal scale = scaleFor(text, 48), unit = scale * text.fontSize / FontPixels;
    Stroke whole = text;
    whole.erased.clear();
    const QImage before = inkOf(whole, look, scale), now = inkOf(text, look, scale);
    const QFont f = font(look.font);
    const qreal lineHeight = QFontMetricsF(f).lineSpacing();
    const QStringList lines = text.text.split(QLatin1Char('\n'));
    QStringList out;
    QString best; // the letter with the most left, if none is really readable
    qreal most = -1;
    bool missing = false;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        QTextLayout layout(lines[i], f);
        layout.beginLayout();
        const QTextLine line = layout.createLine();
        layout.endLayout();
        QString left;
        QTextBoundaryFinder letters(QTextBoundaryFinder::Grapheme, lines[i]);
        for (int from = 0, to = int(letters.toNextBoundary()); to > from; from = to, to = int(letters.toNextBoundary())) {
            const QString one = lines[i].mid(from, to - from);
            const qreal a = line.cursorToX(from), b = line.cursorToX(to);
            const QRect area = QRectF(qMin(a, b) * unit, i * lineHeight * unit, qAbs(b - a) * unit, lineHeight * unit).toRect();
            const int had = inkIn(before, area);
            const qreal part = had > 0 ? qreal(inkIn(now, area)) / had : 1;
            if (had > 0 && part > most) {
                most = part;
                best = one;
            }
            if (part < 0.5)
                missing = true;
            left += part < 0.5 ? QStringLiteral(" ") : one;
        }
        out << left.simplified();
    }
    if (!missing)
        return {};
    const QString all = out.join(QLatin1Char('\n')).trimmed();
    return all.isEmpty() ? best : all;
}

QImage picture(const QList<Stroke> &strokes, const QRectF &area, const Look &look)
{
    const qreal side = qMax(area.width(), area.height());
    if (side <= 0)
        return {};
    const qreal scale = qBound(0.05, 2000 / side, 2.0);
    QImage image((area.size() * scale).toSize().expandedTo({1, 1}), QImage::Format_RGB32);
    if (image.isNull())
        return image;
    image.fill(Qt::white);
    QPainter p(&image);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    p.scale(scale, scale);
    p.translate(-area.topLeft());
    for (const bool zones : {true, false}) { // the zones are behind everything
        for (const Stroke &s : strokes) {
            if (s.isZone() == zones && s.bounds.intersects(area))
                draw(&p, s, look);
        }
    }
    return image;
}

}
