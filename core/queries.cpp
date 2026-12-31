#include "queries.h"

#include <algorithm>

namespace {
struct Query {
    QString kind;
    QVariantMap filter = {};
    QString sortBy = QStringLiteral("order");
    bool descending = false;
};

const Query *find(const QString &name)
{
    static const QHash<QString, Query> all{
        {"projects", {"project"}},
        {"projectsByName", {"project", {}, "name"}},
        {"openProjects", {"project", {{"status", QStringList{"idea", "active", "waiting"}}}}},
        {"archivedProjects", {"project", {{"status", "archived"}}}},
        {"links", {"link"}},
        {"items", {"item"}},
        {"openItems", {"item", {{"state", QStringList{"todo", "doing", "testing"}}}}},
        {"doneItems", {"item", {{"state", "done"}}}},
        {"notes", {"note", {}, "updatedAt", true}},
        {"meetings", {"meeting", {}, "date", true}},
        {"sessions", {"session", {}, "usedAt", true}},
        {"captures", {"capture", {}, "createdAt", true}},
        {"strokes", {"stroke"}}, // in the order they were drawn
    };
    const auto it = all.constFind(name);
    if (it == all.constEnd()) {
        qWarning("Unknown query: %s", qPrintable(name));
        return nullptr;
    }
    return &*it;
}

// A filter made ready once, so checking a record is only a few string comparisons.
class Filter {
public:
    Filter(const Query &query, const QVariantMap &where)
    {
        for (const QVariantMap &part : {query.filter, where}) {
            for (auto it = part.begin(); it != part.end(); ++it) {
                const bool list = it->typeId() == QMetaType::QVariantList || it->typeId() == QMetaType::QStringList;
                m_fields.append({it.key(), list ? it->toStringList() : QStringList{it->toString()}});
            }
        }
    }
    bool matches(const Record &r) const
    {
        return std::all_of(m_fields.begin(), m_fields.end(), [&](const auto &f) {
            return f.second.contains(r.data.value(f.first).toString());
        });
    }

private:
    QList<QPair<QString, QStringList>> m_fields;
};

bool less(const Record &a, const Record &b, const QString &field, bool descending)
{
    const QJsonValue x = a.data.value(field), y = b.data.value(field);
    int c = 0;
    if (x.isDouble() || y.isDouble())
        c = x.toDouble() < y.toDouble() ? -1 : x.toDouble() > y.toDouble() ? 1 : 0;
    else
        c = QString::compare(x.toString(), y.toString(), Qt::CaseInsensitive);
    if (c == 0)
        return a.id < b.id;
    return descending ? c > 0 : c < 0;
}
}

Queries::Index::Index(const Records &all)
{
    const auto gone = [&all](const Record &r, const char *field) {
        const auto project = all.constFind(r.data.value(QLatin1String(field)).toString());
        return project != all.constEnd() && project->deleted();
    };
    for (const Record &r : all) {
        if (r.deleted() || gone(r, "project") || gone(r, "a") || gone(r, "b"))
            continue;
        byKind[r.kind].append(&r);
        if (const QString project = r.data.value("project").toString(); !project.isEmpty())
            byProject[{r.kind, project}].append(&r);
    }
}

// The smallest list that holds every possible match.
static Queries::Found candidates(const Queries::Index &index, const Query &query, const QVariantMap &where)
{
    const auto project = where.constFind("project");
    return project != where.constEnd() && !project->toString().isEmpty()
        ? index.byProject.value({query.kind, project->toString()}) : index.byKind.value(query.kind);
}

Queries::Found Queries::run(const Index &index, const QString &name, const QVariantMap &where)
{
    const Query *q = find(name);
    if (!q)
        return {};
    const Filter filter(*q, where);
    Found out = candidates(index, *q, where);
    out.removeIf([&](const Record *r) { return !filter.matches(*r); });
    std::sort(out.begin(), out.end(), [&](auto *a, auto *b) { return less(*a, *b, q->sortBy, q->descending); });
    return out;
}

int Queries::count(const Index &index, const QString &name, const QVariantMap &where)
{
    const Query *q = find(name);
    if (!q)
        return 0;
    const Filter filter(*q, where);
    const Found found = candidates(index, *q, where);
    return int(std::count_if(found.begin(), found.end(), [&](const Record *r) { return filter.matches(*r); }));
}

Queries::Found Queries::search(const Index &index, const QString &text, int limit)
{
    const QStringList words = text.simplified().toLower().split(' ', Qt::SkipEmptyParts);
    if (words.isEmpty())
        return {};
    // Kinds in the order they are listed, and the fields to look in. The first field is the title.
    static const QList<QPair<QString, QStringList>> places{
        {"project", {"name", "code", "summary", "repo"}},
        {"item", {"title", "details", "release"}},
        {"note", {"title", "body"}},
        {"session", {"label", "sessionId"}},
        {"meeting", {"summary", "notes"}},
        {"capture", {"text"}}};

    QList<QPair<int, const Record *>> hits;
    for (int i = 0; i < places.size(); ++i) {
        const QStringList &fields = places[i].second;
        for (const Record *r : index.byKind.value(places[i].first)) {
            const QString title = r->data.value(fields.constFirst()).toString().toLower();
            QString everything;
            for (const QString &field : fields)
                everything += r->data.value(field).toString().toLower() + QLatin1Char('\n');
            if (!std::all_of(words.begin(), words.end(), [&](const QString &w) { return everything.contains(w); }))
                continue;
            const int fit = title.startsWith(words[0]) ? 0 : title.contains(words[0]) ? 10 : 20;
            hits.append({fit + i, r});
        }
    }
    std::sort(hits.begin(), hits.end(), [](const auto &a, const auto &b) {
        return a.first != b.first ? a.first < b.first : less(*a.second, *b.second, "updatedAt", true);
    });
    Found out;
    for (qsizetype i = 0; i < qMin<qsizetype>(limit, hits.size()); ++i)
        out.append(hits[i].second);
    return out;
}

Queries::Found Queries::linksOf(const Index &index, const QString &project)
{
    Found out = run(index, "links");
    out.removeIf([&](const Record *l) {
        return l->data.value("a").toString() != project && l->data.value("b").toString() != project;
    });
    return out;
}

Queries::Found Queries::wholeProject(const Index &index, const QString &project)
{
    Found out = linksOf(index, project);
    for (const Record *r : index.byKind.value("project")) {
        if (r->id == project)
            out.append(r);
    }
    for (auto it = index.byProject.cbegin(); it != index.byProject.cend(); ++it) {
        if (it.key().second == project)
            out.append(*it);
    }
    return out;
}

double Queries::nextOrder(const Records &all, const QString &kind)
{
    double top = 0;
    for (const Record &r : all) {
        if (r.kind == kind)
            top = qMax(top, r.data.value("order").toDouble());
    }
    return top + 1;
}

QString Queries::nextProjectCode(const Records &all)
{
    int top = 0;
    for (const Record &r : all) {
        const QString code = r.kind == "project" ? r.data.value("code").toString() : QString();
        if (code.startsWith("PRJ-"))
            top = qMax(top, code.mid(4).toInt());
    }
    return QString("PRJ-%1").arg(top + 1, 2, 10, QLatin1Char('0'));
}
