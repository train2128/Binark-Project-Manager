#include "workspace.h"

#include "capture.h"
#include "platform.h"

#include <QDir>
#include <QQmlEngine>

Workspace *Workspace::instance()
{
    static Workspace w;
    return &w;
}

Workspace *Workspace::create(QQmlEngine *, QJSEngine *)
{
    QJSEngine::setObjectOwnership(instance(), QJSEngine::CppOwnership);
    return instance();
}

Workspace::Workspace(QObject *parent) : QObject(parent)
{
    connect(&m_store, &Store::changed, this, [this] {
        ++m_revision;
        emit revisionChanged();
    });
    connect(&m_store, &Store::writeFailed, this, &Workspace::failed);
}

QString Workspace::defaultPath()
{
    return QDir(Platform::dataDir()).filePath("binark.db");
}

QString Workspace::open(const QString &path)
{
    QString error;
    if (!m_store.open(path, &error))
        return tr("The database %1 could not be opened: %2").arg(QDir::toNativeSeparators(path), error);
    emit openChanged();
    return {};
}

void Workspace::close()
{
    if (!m_store.isOpen())
        return;
    m_store.close();
    emit m_store.changed({});
    emit openChanged();
}

QVariantMap Workspace::toMap(const Record &r)
{
    QVariantMap m = r.data.toVariantMap();
    m.insert("id", r.id);
    m.insert("kind", r.kind);
    return m;
}

QVariantMap Workspace::get(const QString &id) const
{
    const Record *r = m_store.find(id);
    return r ? toMap(*r) : QVariantMap();
}

QString Workspace::add(const QString &kind, const QVariantMap &fields)
{
    if (!m_store.isOpen())
        return {};
    QJsonObject o = QJsonObject::fromVariantMap(fields);
    o.remove("id");
    o.remove("kind");
    if (!o.contains("order"))
        o["order"] = Queries::nextOrder(m_store.records(), kind);
    if (kind == "project" && o.value("code").toString().isEmpty())
        o["code"] = Queries::nextProjectCode(m_store.records());
    return m_store.create(kind, o);
}

void Workspace::update(const QString &id, const QVariantMap &fields)
{
    QJsonObject o = QJsonObject::fromVariantMap(fields);
    o.remove("id");
    o.remove("kind");
    m_store.update(id, o);
}

void Workspace::remove(const QString &id)
{
    m_store.update(id, {{Record::Deleted, true}});
}

void Workspace::restore(const QString &id)
{
    m_store.update(id, {{Record::Deleted, false}});
}

QVariantMap Workspace::eraseProject(const QString &id)
{
    QVariantMap copy;
    QHash<QString, QJsonObject> changes;
    for (const Record *r : Queries::wholeProject(m_store.index(), id)) {
        copy.insert(r->id, r->data.toVariantMap());
        QJsonObject blank;
        for (const QString &field : r->data.keys()) {
            // The PRJ- number stays taken, so it never means two projects.
            if (!QStringList{"code", "order", "createdAt", "updatedAt"}.contains(field))
                blank[field] = QJsonValue::Null;
        }
        blank[QLatin1String(Record::Deleted)] = true;
        changes.insert(r->id, blank);
    }
    m_store.update(changes);
    return copy;
}

void Workspace::restoreProject(const QVariantMap &erased)
{
    QHash<QString, QJsonObject> changes;
    for (auto it = erased.begin(); it != erased.end(); ++it) {
        QJsonObject data = QJsonObject::fromVariantMap(it->toMap());
        data[QLatin1String(Record::Deleted)] = false;
        changes.insert(it.key(), data);
    }
    m_store.update(changes);
}

QVariantList Workspace::toList(const Queries::Found &found)
{
    QVariantList out;
    out.reserve(found.size());
    for (const Record *r : found)
        out.append(toMap(*r));
    return out;
}

QVariantList Workspace::list(const QString &query, const QVariantMap &where) const
{
    return toList(Queries::run(m_store.index(), query, where));
}

int Workspace::count(const QString &query, const QVariantMap &where) const
{
    return Queries::count(m_store.index(), query, where);
}

QVariantList Workspace::search(const QString &text, int limit) const
{
    return toList(Queries::search(m_store.index(), text, limit));
}

QVariantList Workspace::linksOf(const QString &project) const
{
    QVariantList out;
    for (const Record *l : Queries::linksOf(m_store.index(), project)) {
        const QVariantMap link = toMap(*l);
        const bool from = link["a"].toString() == project;
        if (const Record *other = m_store.find(link[from ? "b" : "a"].toString()))
            out.append(QVariantMap{{"id", other->id}, {"link", link["id"]}, {"name", other->data.value("name").toString()},
                                   {"note", link["note"]}, {"twoWay", link["twoWay"]}, {"outgoing", from}});
    }
    return out;
}

QList<QPair<QString, QString>> Workspace::projectNames() const
{
    QList<QPair<QString, QString>> out;
    for (const Record *p : Queries::run(m_store.index(), "projects"))
        out.append({p->id, p->data.value("name").toString()});
    return out;
}

QVariantMap Workspace::previewCapture(const QString &text) const
{
    const Capture c = Capture::parse(text, projectNames());
    return {{"text", c.text}, {"type", c.type}, {"project", c.project}, {"projectName", get(c.project).value("name")}};
}

QString Workspace::addToProject(const QString &project, const QString &type, const QString &text, const QString &source)
{
    const QString title = text.section('\n', 0, 0);
    const QString rest = text.section('\n', 1).trimmed();
    if (type == "note")
        return add("note", {{"project", project}, {"title", title.left(80)}, {"body", text}});
    return add("item", {{"project", project}, {"type", type == "idea" ? "upgrade" : type}, {"title", title},
                        {"details", rest}, {"state", "todo"}, {"priority", "normal"}, {"release", ""}, {"source", source}});
}

QVariantMap Workspace::capture(const QString &text)
{
    const Capture c = Capture::parse(text, projectNames());
    if (c.text.isEmpty())
        return {};
    const QString device = Platform::instance()->deviceName();
    QVariantMap out{{"type", c.type}, {"projectName", get(c.project).value("name")}};
    out["id"] = c.project.isEmpty() ? add("capture", {{"text", c.text}, {"type", c.type}, {"device", device}})
                                    : addToProject(c.project, c.type, c.text, "Captured on " + device);
    return out;
}

QString Workspace::fileCapture(const QString &id, const QString &project, const QString &type)
{
    const Record *c = m_store.find(id);
    if (!c || !m_store.find(project))
        return {};
    const QString text = c->data.value("text").toString();
    const QString device = c->data.value("device").toString();
    const QString made = addToProject(project, type, text, "Captured on " + device);
    remove(id);
    return made;
}
