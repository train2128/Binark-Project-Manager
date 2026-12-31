#include "canvaspage.h"

#include "markdown.h"
#include "shapes.h"

#include <QRegularExpression>
#include <algorithm>

using namespace Qt::StringLiterals;
using Strokes::Stroke;

namespace CanvasPage {
namespace {

const QStringList Boxes{u"zone"_s, u"rectangle"_s, u"diamond"_s, u"ellipse"_s, u"drawing"_s, u"highlighting"_s};
const QStringList Paths{u"line"_s, u"arrow"_s, u"polygon"_s, u"path"_s, u"highlight"_s};

bool byHand(const QString &type)
{
    return type == u"drawing"_s || type == u"highlighting"_s;
}

QString number(double v)
{
    QString out = QString::number(v, 'f', 1);
    if (out.endsWith(u".0"_s))
        out.chop(2);
    return out == u"-0"_s ? u"0"_s : out;
}

QString place(QPointF p)
{
    return number(p.x()) + ',' + number(p.y());
}

// Text on one line: a new line in it is written \n.
QString escaped(QString text)
{
    return text.replace('\\', u"\\\\"_s).replace('\n', u"\\n"_s);
}

QString unescaped(const QString &text)
{
    QString out;
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (text[i] == '\\' && i + 1 < text.size() && (text[i + 1] == 'n' || text[i + 1] == '\\'))
            out += text[++i] == 'n' ? QChar('\n') : QChar('\\');
        else
            out += text[i];
    }
    return out;
}

QString line(const Stroke &s)
{
    QString type, where;
    const QRectF box = s.box();
    const auto points = [&](qsizetype count) {
        QStringList out;
        for (qsizetype i = 0; i < qMin(count, s.points.size()); ++i)
            out << place({s.points[i].x, s.points[i].y});
        return out.join(' ');
    };
    if (s.isText()) {
        type = u"text"_s;
        where = points(1) + u" size:"_s + number(s.fontSize);
        if (!s.seen.isEmpty())
            where += u" erased"_s; // in part: only what is left is written
    } else if (s.isZone()) {
        type = u"zone"_s;
    } else if (s.shape == u"rectangle"_s || s.shape == u"square"_s) {
        type = u"rectangle"_s;
    } else if (s.shape == u"circle"_s || s.shape == u"ellipse"_s) {
        type = u"ellipse"_s;
    } else if (s.shape == u"diamond"_s) {
        type = s.shape;
    } else if (s.shape == u"triangle"_s || s.shape == u"polygon"_s) {
        type = u"polygon"_s;
        where = points(s.points.size() - 1); // it ends where it starts
    } else if (s.shape == u"arrow"_s) {
        type = s.shape;
        where = points(2); // the rest is its head
    } else if (s.shape == u"line"_s || s.shape == u"highlight"_s) {
        type = s.shape;
        where = points(s.points.size());
    } else if (s.shape == u"polyline"_s || s.shape == u"path"_s) {
        type = u"path"_s;
        where = points(s.points.size());
    } else {
        type = s.highlighter() ? u"highlighting"_s : u"drawing"_s;
    }
    if (where.isEmpty())
        where = place(box.topLeft()) + ' ' + number(box.width()) + 'x' + number(box.height());
    QString out = u"- "_s + type + ' ' + where;
    if (s.color != u"ink"_s && !s.color.isEmpty())
        out += ' ' + s.color;
    if (!s.isText() && !s.isZone() && s.size != 2)
        out += s.size < 2 ? u" thin"_s : u" thick"_s;
    if (s.isText() || s.isZone())
        out += u": "_s + escaped(s.seen.isEmpty() ? s.text : s.seen);
    return out + u" <!-- id:"_s + Markdown::shortId(s.id) + u" -->"_s;
}

QString encoded(const QList<QPointF> &points)
{
    QList<Strokes::Point> out;
    for (const QPointF &p : points)
        out.append({float(p.x()), float(p.y()), -1});
    return Strokes::encode(out);
}

} // namespace

QString write(const QString &project, const QList<Stroke> &strokes)
{
    QList<const Stroke *> zones;
    for (const Stroke &s : strokes) {
        if (s.isZone())
            zones.append(&s);
    }
    // Each thing goes under the smallest zone that has its middle.
    QHash<const Stroke *, QStringList> inside;
    for (const Stroke &s : strokes) {
        if (s.isZone() || s.points.isEmpty())
            continue;
        const Stroke *in = nullptr;
        const auto area = [](const Stroke *z) { const QRectF b = z->box(); return b.width() * b.height(); };
        for (const Stroke *z : zones) {
            if (z->box().contains(s.bounds.center()) && (!in || area(z) < area(in)))
                in = z;
        }
        inside[in] << line(s);
    }
    QString out = u"# Canvas: "_s + project + u"\n\n"
                  "<!-- Places are x,y from the top left: x grows to the right, y grows down. Canvas.png shows what it\n"
                  "     looks like. AGENTS.md explains how to draw here. -->\n"_s;
    for (const Stroke *z : std::as_const(zones)) {
        out += '\n' + line(*z) + '\n';
        for (const QString &l : inside.value(z))
            out += u"  "_s + l + '\n';
    }
    if (const QStringList rest = inside.value(nullptr); !rest.isEmpty())
        out += '\n' + rest.join('\n') + '\n';
    return out;
}

Page read(const QString &text)
{
    static const QRegularExpression head(u"^[-*]\\s+(\\[-\\]\\s+)?(\\w+)\\s*"_s);
    static const QRegularExpression tail(u"\\s*<!--((?:(?!-->).)*)-->$"_s);
    static const QRegularExpression id(u"\\bid:(\\S+)"_s);
    static const QRegularExpression pair(u"^(-?\\d+(?:\\.\\d+)?),(-?\\d+(?:\\.\\d+)?)$"_s);
    static const QRegularExpression size(u"^(\\d+(?:\\.\\d+)?)x(\\d+(?:\\.\\d+)?)$"_s);
    Page page;
    QStringList loose;
    bool comment = false;
    for (const QString &full : text.split('\n')) {
        const QString raw = full.trimmed();
        if (comment || raw.startsWith(u"<!--"_s)) {
            comment = !raw.contains(u"-->"_s);
            continue;
        }
        if (raw.isEmpty() || raw.startsWith('#') || raw.startsWith(u"```"_s))
            continue;
        const auto start = head.match(raw);
        Line l;
        l.raw = raw;
        l.type = start.captured(2).toLower();
        l.removed = !start.captured(1).isEmpty();
        QString rest = raw.mid(start.capturedLength());
        if (const auto t = tail.match(rest); t.hasMatch()) {
            l.id = id.match(t.captured(1)).captured(1);
            rest.truncate(t.capturedStart());
        }
        if (l.type == u"square"_s)
            l.type = u"rectangle"_s;
        if (l.type == u"circle"_s)
            l.type = u"ellipse"_s;
        bool good = start.hasMatch() && (l.type == u"text"_s || Boxes.contains(l.type) || Paths.contains(l.type));
        if (l.type == u"text"_s || l.type == u"zone"_s) { // what it says comes after the first ": "
            const qsizetype colon = rest.endsWith(':') && !rest.contains(u": "_s) ? rest.size() - 1 : rest.indexOf(u": "_s);
            if (colon >= 0) {
                l.text = unescaped(rest.mid(colon + 1).trimmed());
                rest.truncate(colon);
            }
        }
        l.color = u"ink"_s;
        for (const QString &word : rest.split(' ', Qt::SkipEmptyParts)) {
            const auto known = [&](const auto &c) { return c.first == word; };
            if (const auto m = pair.match(word); m.hasMatch())
                l.points.append({m.captured(1).toDouble(), m.captured(2).toDouble()});
            else if (const auto m = size.match(word); m.hasMatch())
                l.size = {m.captured(1).toDouble(), m.captured(2).toDouble()};
            else if (word.startsWith(u"size:"_s))
                l.fontSize = word.mid(5).toDouble();
            else if (std::any_of(Strokes::colors().begin(), Strokes::colors().end(), known))
                l.color = word;
            else if (word == u"thin"_s || word == u"thick"_s)
                l.thickness = word == u"thin"_s ? 1 : 3;
            else if (word != u"normal"_s && !(word == u"erased"_s && l.type == u"text"_s))
                good = false;
        }
        const qsizetype needs = l.type == u"polygon"_s ? 3 : Paths.contains(l.type) ? 2 : 1;
        good = good && l.points.size() >= needs && (!Boxes.contains(l.type) || l.size.isValid())
               && (l.type != u"text"_s || !l.text.isEmpty());
        if (good || (l.removed && !l.id.isEmpty()))
            page.lines.append(l);
        else
            loose << raw;
    }
    page.loose = loose.join('\n');
    return page;
}

QJsonObject fields(const Line &l)
{
    if (byHand(l.type) || l.points.isEmpty())
        return {};
    QJsonObject out{{"tool", "pen"}, {"color", l.color}, {"size", l.thickness}, {"shape", l.type}};
    const QRectF box(l.points.first(), l.size);
    if (l.type == u"text"_s) {
        out["tool"] = "text";
        out["shape"] = "";
        out["text"] = l.text;
        out["fontSize"] = l.fontSize > 0 ? qBound(4.0, l.fontSize, 400.0) : 24.0;
        out["points"] = encoded({box.topLeft()});
    } else if (l.type == u"zone"_s) {
        out["tool"] = "zone";
        out["shape"] = "";
        out["text"] = l.text.isEmpty() ? u"Zone"_s : l.text;
        out["points"] = encoded({box.topLeft(), box.bottomRight()});
    } else if (l.type == u"rectangle"_s) {
        out["points"] = encoded(Shapes::rectangle(box));
    } else if (l.type == u"diamond"_s) {
        out["points"] = encoded(Shapes::diamond(box));
    } else if (l.type == u"ellipse"_s) {
        out["points"] = encoded(Shapes::ellipse(box));
    } else if (l.type == u"arrow"_s) {
        out["points"] = encoded(Shapes::arrow(l.points[0], l.points[1]));
    } else if (l.type == u"polygon"_s) {
        QList<QPointF> closed = l.points;
        if (closed.first() != closed.last())
            closed.append(closed.first());
        out["points"] = encoded(closed);
    } else {
        if (l.type == u"highlight"_s)
            out["tool"] = "highlighter";
        out["points"] = encoded(l.points);
    }
    return out;
}

QJsonObject edits(const Stroke &s, const Line &before, const Line &now)
{
    const bool moved = now.points != before.points || now.size != before.size;
    QJsonObject out;
    if (byHand(now.type)) {
        if (now.type != before.type)
            return {}; // a clean shape cannot be turned into a hand drawing
        if (moved) { // the same drawing, moved and stretched to its new box
            const QRectF from = s.box(), to(now.points.first(), now.size);
            const auto scale = [](double a, double b) { return a > 0.05 && b > 0 ? b / a : 1.0; };
            const double sx = scale(before.size.width(), now.size.width()), sy = scale(before.size.height(), now.size.height());
            QList<Strokes::Point> points = s.points;
            for (Strokes::Point &p : points) {
                p.x = float(to.x() + (p.x - from.x()) * sx);
                p.y = float(to.y() + (p.y - from.y()) * sy);
            }
            out["points"] = Strokes::encode(points);
        }
    } else {
        const QJsonObject all = fields(now);
        if (now.type != before.type)
            out = all;
        if (moved)
            out["points"] = all["points"];
        if (now.fontSize != before.fontSize)
            out["fontSize"] = all["fontSize"];
        if (now.text != before.text) {
            out["text"] = all["text"];
            out["erased"] = ""; // the eraser's marks were for the old letters
        }
    }
    if (now.color != before.color)
        out["color"] = now.color;
    if (now.thickness != before.thickness)
        out["size"] = now.thickness;
    return out;
}

}
