#pragma once
#include "record.h"

#include <QHash>
#include <QList>
#include <QVariantMap>

// Every question Binark asks its data is in queries.h and queries.cpp, and nowhere else:
//   Sql::     the SQL of the local database
//   Queries:: the lists the interface shows, by name ("openItems", "notes", ...)

namespace Sql {
inline constexpr auto Wal = "PRAGMA journal_mode=WAL";
inline constexpr auto NormalSync = "PRAGMA synchronous=NORMAL";
inline constexpr auto CreateMeta = "CREATE TABLE IF NOT EXISTS meta (key TEXT PRIMARY KEY, value TEXT NOT NULL)";

namespace Local {
inline constexpr auto CreateRecords =
    "CREATE TABLE IF NOT EXISTS records (id TEXT PRIMARY KEY, kind TEXT NOT NULL, "
    "data TEXT NOT NULL, stamps TEXT NOT NULL)";
inline constexpr auto LoadRecords = "SELECT id, kind, data, stamps FROM records";
inline constexpr auto SaveRecord =
    "INSERT INTO records (id, kind, data, stamps) VALUES (?,?,?,?) "
    "ON CONFLICT(id) DO UPDATE SET data=excluded.data, stamps=excluded.stamps";
inline constexpr auto GetMeta = "SELECT value FROM meta WHERE key=?";
inline constexpr auto SetMeta =
    "INSERT INTO meta (key, value) VALUES (?,?) ON CONFLICT(key) DO UPDATE SET value=excluded.value";
// The text of each file in the shared folder as Binark last wrote it, to see what was edited since.
inline constexpr auto CreateFiles = "CREATE TABLE IF NOT EXISTS files (path TEXT PRIMARY KEY, text TEXT NOT NULL)";
inline constexpr auto LoadFiles = "SELECT path, text FROM files";
inline constexpr auto SaveFile =
    "INSERT INTO files (path, text) VALUES (?,?) ON CONFLICT(path) DO UPDATE SET text=excluded.text";
inline constexpr auto RemoveFile = "DELETE FROM files WHERE path=?";
inline constexpr auto ClearFiles = "DELETE FROM files";
}
}

namespace Queries {
using Records = QHash<QString, Record>;
using Found = QList<const Record *>;

// The records sorted by kind, and by kind and project. Built once after a change, so that the many
// small questions on a page ("open bugs of this project") do not each go through every record.
// Leaves out what is deleted, and what belongs to a deleted project.
struct Index {
    Index() = default;
    explicit Index(const Records &all);
    QHash<QString, Found> byKind;
    QHash<std::pair<QString, QString>, Found> byProject;
};

// Runs a named query. `where` narrows it, for example {project: id}. A list means "one of these".
Found run(const Index &index, const QString &name, const QVariantMap &where = {});
int count(const Index &index, const QString &name, const QVariantMap &where = {});

// Every word must appear somewhere in the record; best matches first.
Found search(const Index &index, const QString &text, int limit);
// The links that start or end at a project.
Found linksOf(const Index &index, const QString &project);
// A project with its tasks, notes, sessions, meetings and links.
Found wholeProject(const Index &index, const QString &project);
// For new records, deleted ones included: the next place at the end of the list, and the next PRJ- number.
double nextOrder(const Records &all, const QString &kind);
QString nextProjectCode(const Records &all);
}
