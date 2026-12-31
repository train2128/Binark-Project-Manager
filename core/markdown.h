#pragma once
#include "queries.h"

#include <QMap>

// The Markdown files that people and AI agents can edit: how records are written into them,
// and how they are read back. What the files look like is explained in guide().
namespace Markdown {

// One record as found in a file. The id is the short one written there; empty means new.
struct Entry {
    QString id;
    QJsonObject fields;
    bool removed = false;
};
struct Page {
    QList<Entry> entries;
    QString loose; // text that belongs to no entry
};

QString shortId(const QString &id);
// A title made safe for a file or folder name on Linux and Windows.
QString fileName(const QString &title);

// Tasks: fields type, title, details, priority, release, and state. The state can be changed by
// moving the line or by ticking it, so a page has `section` and `checked`; resolveState() combines them.
QString writeTasks(const QString &project, const Queries::Found &items);
Page readTasks(const QString &text);
QString resolveState(const QJsonObject &now, const QJsonObject &before);

QString writeInbox(const Queries::Found &captures);
Page readInbox(const QString &text);

QString writeSessions(const QString &project, const Queries::Found &sessions);
Page readSessions(const QString &text);

QString writeMeetings(const QString &project, const Queries::Found &meetings);
Page readMeetings(const QString &text);

QString writeNote(const Record &note);
Entry readNote(const QString &text, const QString &fileName);

// `links` are lines such as "Repair Ticketing: opens a pending sale".
QString writeProject(const Record &project, const QStringList &links);
Entry readProject(const QString &text);

struct Summary {
    const Record *project;
    QString dir, folder;
    int open, bugs;
};
QString writeOverview(const QList<Summary> &projects, int captures);
QString guide(); // AGENTS.md

// The lines of `now` that are not in `before`, for text added where Binark has no place for it.
QString addedLines(const QString &now, const QString &before);
}
