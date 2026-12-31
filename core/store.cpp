#include "store.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

static QByteArray compact(const QJsonObject &o)
{
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}

static QString now()
{
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
}

Store::Store(QObject *parent)
    : QObject(parent), m_connection(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
}

Store::~Store()
{
    close();
}

bool Store::exec(const char *sql)
{
    QSqlQuery q(m_db);
    if (q.exec(QLatin1String(sql)))
        return true;
    emit writeFailed(q.lastError().text());
    return false;
}

bool Store::open(const QString &path, QString *error)
{
    close();
    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connection);
    m_db.setDatabaseName(path);
    auto fail = [&](const QString &message) {
        if (error)
            *error = message;
        close();
        return false;
    };
    if (!m_db.open())
        return fail(m_db.lastError().text());
    exec(Sql::Wal);
    exec(Sql::NormalSync);
    if (!exec(Sql::Local::CreateRecords) || !exec(Sql::CreateMeta) || !exec(Sql::Local::CreateFiles))
        return fail(tr("The local database could not be prepared."));

    QString node = meta("node");
    if (node.isEmpty()) {
        node = QUuid::createUuid().toString(QUuid::Id128).left(8);
        setMeta("node", node);
    }
    m_clock = Clock(node);

    QSqlQuery q(m_db);
    if (!q.exec(Sql::Local::LoadRecords))
        return fail(q.lastError().text());
    while (q.next()) {
        Record r;
        r.id = q.value(0).toString();
        r.kind = q.value(1).toString();
        r.data = QJsonDocument::fromJson(q.value(2).toString().toUtf8()).object();
        r.stamps = QJsonDocument::fromJson(q.value(3).toString().toUtf8()).object();
        for (const auto &s : std::as_const(r.stamps))
            m_clock.observe(s.toString());
        m_records.insert(r.id, r);
    }
    m_indexed = false;
    emit changed(m_records.keys());
    return true;
}

void Store::close()
{
    m_records.clear();
    m_indexed = false;
    if (m_db.isValid()) {
        m_db.close();
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(m_connection);
    }
}

const Record *Store::find(const QString &id) const
{
    const auto it = m_records.constFind(id);
    return it == m_records.constEnd() || it->deleted() ? nullptr : &*it;
}

const Queries::Index &Store::index() const
{
    if (!m_indexed) {
        m_index = Queries::Index(m_records);
        m_indexed = true;
    }
    return m_index;
}

bool Store::write(const Record &r)
{
    m_indexed = false;
    QSqlQuery q(m_db);
    q.prepare(Sql::Local::SaveRecord);
    q.addBindValue(r.id);
    q.addBindValue(r.kind);
    q.addBindValue(QString::fromUtf8(compact(r.data)));
    q.addBindValue(QString::fromUtf8(compact(r.stamps)));
    if (q.exec())
        return true;
    emit writeFailed(q.lastError().text());
    return false;
}

QString Store::create(const QString &kind, const QJsonObject &fields)
{
    Record r;
    r.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    r.kind = kind;
    const QString stamp = m_clock.next();
    for (auto it = fields.begin(); it != fields.end(); ++it)
        r.set(it.key(), it.value(), stamp);
    const QString t = now();
    r.set("createdAt", t, stamp);
    r.set("updatedAt", t, stamp);
    m_records.insert(r.id, r);
    write(r);
    emit changed({r.id});
    return r.id;
}

bool Store::update(const QString &id, const QJsonObject &fields)
{
    return m_records.contains(id) && update(QHash<QString, QJsonObject>{{id, fields}});
}

bool Store::update(const QHash<QString, QJsonObject> &records)
{
    QStringList ids;
    bool ok = true;
    m_db.transaction();
    for (auto r = records.begin(); r != records.end(); ++r) {
        const auto it = m_records.find(r.key());
        if (it == m_records.end())
            continue;
        QString stamp;
        for (auto f = r->begin(); f != r->end(); ++f) {
            if (it->data.contains(f.key()) && it->data.value(f.key()) == f.value())
                continue;
            if (stamp.isEmpty())
                stamp = m_clock.next();
            it->set(f.key(), f.value(), stamp);
        }
        if (stamp.isEmpty())
            continue; // nothing really changed
        it->set("updatedAt", now(), stamp);
        ok = write(*it) && ok;
        ids.append(it->id);
    }
    m_db.commit();
    if (!ids.isEmpty())
        emit changed(ids);
    return ok;
}

void Store::addRecords(const QList<Record> &records)
{
    QStringList ids;
    m_db.transaction();
    for (const Record &r : records) {
        for (const auto &s : r.stamps)
            m_clock.observe(s.toString());
        auto it = m_records.find(r.id);
        if (it == m_records.end())
            it = m_records.insert(r.id, r);
        else if (!it->merge(r))
            continue;
        write(*it);
        ids.append(r.id);
    }
    m_db.commit();
    if (!ids.isEmpty())
        emit changed(ids);
}

QString Store::meta(const QString &key, const QString &fallback) const
{
    QSqlQuery q(m_db);
    q.prepare(Sql::Local::GetMeta);
    q.addBindValue(key);
    return q.exec() && q.next() ? q.value(0).toString() : fallback;
}

void Store::setMeta(const QString &key, const QString &value)
{
    QSqlQuery q(m_db);
    q.prepare(Sql::Local::SetMeta);
    q.addBindValue(key);
    q.addBindValue(value.isNull() ? QStringLiteral("") : value);
    if (!q.exec())
        emit writeFailed(q.lastError().text());
}

QHash<QString, QString> Store::files() const
{
    QHash<QString, QString> out;
    QSqlQuery q(m_db);
    if (q.exec(Sql::Local::LoadFiles)) {
        while (q.next())
            out.insert(q.value(0).toString(), q.value(1).toString());
    }
    return out;
}

void Store::saveFile(const QString &path, const QString &text)
{
    QSqlQuery q(m_db);
    q.prepare(Sql::Local::SaveFile);
    q.addBindValue(path);
    q.addBindValue(text.isNull() ? QStringLiteral("") : text);
    if (!q.exec())
        emit writeFailed(q.lastError().text());
}

void Store::forgetFile(const QString &path)
{
    QSqlQuery q(m_db);
    q.prepare(Sql::Local::RemoveFile);
    q.addBindValue(path);
    q.exec();
}

void Store::forgetFiles()
{
    exec(Sql::Local::ClearFiles);
}
