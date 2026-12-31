#include "capture.h"

#include <QHash>
#include <QRegularExpression>

static QString squash(const QString &s)
{
    QString out;
    for (const QChar c : s) {
        if (c.isLetterOrNumber())
            out += c.toLower();
    }
    return out;
}

static QString matchProject(const QString &word, const QList<QPair<QString, QString>> &projects)
{
    const QString key = squash(word);
    if (key.size() < 2)
        return {};
    QString found;
    for (const auto &[id, name] : projects) {
        const QString full = squash(name);
        if (full == key)
            return id;
        if (full.startsWith(key)) {
            if (!found.isEmpty())
                return {}; // matches several projects: do not guess
            found = id;
        }
    }
    return found;
}

Capture Capture::parse(const QString &input, const QList<QPair<QString, QString>> &projects)
{
    static const QHash<QString, QString> types{
        {"bug", "bug"}, {"idea", "idea"}, {"task", "task"}, {"todo", "task"},
        {"note", "note"}, {"feedback", "feedback"}, {"request", "request"}, {"req", "request"},
        {"upgrade", "upgrade"}, {"up", "upgrade"}};
    static const QRegularExpression at(QStringLiteral("\\A@(\\S+)\\s+"));
    static const QRegularExpression prefix(QStringLiteral("\\A([^:\\n]{2,40}):\\s+"));

    Capture c;
    QString rest = input.trimmed();
    for (;;) {
        if (const auto m = at.match(rest); m.hasMatch() && c.project.isEmpty()) {
            QString word = m.captured(1);
            while (word.endsWith(QLatin1Char(':')))
                word.chop(1);
            const QString id = matchProject(word, projects);
            if (id.isEmpty())
                break;
            c.project = id;
            rest = rest.mid(m.capturedLength());
            continue;
        }
        if (const auto m = prefix.match(rest); m.hasMatch()) {
            const QString word = m.captured(1).trimmed();
            if (const auto it = types.find(word.toLower()); it != types.end()) {
                c.type = *it;
                rest = rest.mid(m.capturedLength());
                continue;
            }
            const QString id = c.project.isEmpty() ? matchProject(word, projects) : QString();
            if (!id.isEmpty()) {
                c.project = id;
                rest = rest.mid(m.capturedLength());
                continue;
            }
        }
        break;
    }
    c.text = rest.trimmed();
    return c;
}
