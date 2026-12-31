#include "markdown.h"

#include "commands.h"

#include <QRegularExpression>
#include <QSet>
#include <algorithm>

using namespace Qt::StringLiterals;

namespace {
QString field(const Record *r, const char *name) { return r->data.value(QLatin1String(name)).toString(); }
QString oneLine(const QString &s) { return s.simplified(); }

struct Choice {
    const char *key, *title;
};
constexpr Choice States[] = {{"todo", "To do"}, {"doing", "In progress"}, {"testing", "Testing"}, {"done", "Done"}};
constexpr Choice Types[] = {{"task", "Task"}, {"bug", "Bug"}, {"request", "Request"}, {"feedback", "Feedback"},
                            {"upgrade", "Upgrade"}, {"idea", "Idea"}, {"note", "Note"}};

template<size_t N> QString titleOf(const Choice (&list)[N], const QString &key)
{
    for (const Choice &c : list) {
        if (key == QLatin1String(c.key))
            return QLatin1String(c.title);
    }
    return QLatin1String(list[0].title);
}

// ---- Entries: "- [ ] Bug: The title <!-- id:… priority:high -->", with indented details below ----

struct Bullet {
    QString section, text, details;
    QMap<QString, QString> tags;
    bool checked = false, removed = false;
};

// Takes the trailing <!-- key:value key:"two words" --> off a line.
QMap<QString, QString> takeTags(QString &line)
{
    static const QRegularExpression comment(uR"(\s*<!--((?:(?!-->).)*)-->\s*$)"_s);
    static const QRegularExpression tag(uR"re((\w+):(?:"([^"]*)"|(\S+)))re"_s);
    QMap<QString, QString> out;
    const auto m = comment.match(line);
    if (!m.hasMatch())
        return out;
    const QString inside = m.captured(1);
    for (auto it = tag.globalMatch(inside); it.hasNext();) {
        const auto t = it.next();
        out.insert(t.captured(1).toLower(), t.captured(2) + t.captured(3));
    }
    line.truncate(m.capturedStart());
    return out;
}

QString tags(const QList<QPair<QString, QString>> &list)
{
    QStringList out;
    for (auto [key, value] : list) {
        if (value.isEmpty())
            continue;
        value.replace('"', '\'').replace("--", "-");
        out << key + ':' + (value.contains(' ') ? '"' + oneLine(value) + '"' : value);
    }
    return "<!-- " + out.join(' ') + " -->";
}

QString indented(const QString &details)
{
    QString out;
    for (const QString &line : details.split('\n'))
        out += line.trimmed().isEmpty() ? u"\n"_s : "  " + line + '\n';
    return details.trimmed().isEmpty() ? QString() : out;
}

QString dedented(const QStringList &lines)
{
    qsizetype least = 1000;
    const auto indent = [](const QString &l) { return qsizetype(std::find_if(l.begin(), l.end(), [](QChar c) { return !c.isSpace(); }) - l.begin()); };
    for (const QString &l : lines) {
        if (!l.trimmed().isEmpty())
            least = qMin(least, indent(l));
    }
    QStringList out;
    for (const QString &l : lines)
        out << l.mid(qMin(least, l.size()));
    while (!out.isEmpty() && out.constFirst().trimmed().isEmpty())
        out.removeFirst();
    while (!out.isEmpty() && out.constLast().trimmed().isEmpty())
        out.removeLast();
    return out.join('\n');
}

bool generated(const QString &line) // the title and the hint at the top of a file
{
    return line.startsWith("# ") || (line.startsWith("<!--") && line.trimmed().endsWith("-->"));
}

QList<Bullet> readBullets(const QString &text, QString *loose)
{
    static const QRegularExpression bullet(uR"(^(?:[-*+]|\d+[.)])\s+(?:\[([ xX-])\]\s*)?(.*)$)"_s);
    static const QRegularExpression heading(uR"(^#{2,6}\s+(.*?)\s*#*$)"_s);
    QList<Bullet> out;
    QStringList details, other;
    QString section;
    bool open = false;      // the lines belong to the last entry
    bool headed = true;     // the heading above loose text was kept too
    const auto finish = [&] {
        if (open)
            out.last().details = dedented(details);
        details.clear();
        open = false;
    };
    const auto keep = [&](const QString &line) {
        if (open)
            details << line;
        else if (!line.trimmed().isEmpty()) {
            if (!headed)
                other << "## " + section;
            headed = true;
            other << line;
        } else if (!other.isEmpty()) {
            other << line;
        }
    };
    for (const QString &line : text.split('\n')) {
        if (line.isEmpty() || line[0].isSpace()) {
            keep(line);
        } else if (const auto m = bullet.match(line); m.hasMatch()) {
            finish();
            Bullet b;
            b.section = section;
            b.text = m.captured(2);
            b.tags = takeTags(b.text);
            b.text = b.text.trimmed();
            b.checked = m.captured(1).toLower() == "x";
            b.removed = m.captured(1) == "-" || b.tags.contains("delete");
            out << b;
            open = true;
        } else if (const auto h = heading.match(line); h.hasMatch()) {
            finish();
            section = h.captured(1);
            headed = false;
        } else if (!generated(line)) {
            keep(line); // text at the edge continues the entry above it
        }
    }
    finish();
    out.removeIf([](const Bullet &b) { return b.text.isEmpty() && b.details.isEmpty(); });
    *loose = dedented(other);
    return out;
}

// Splits "Bug: the title" into its type and the rest. Unknown words are left alone.
QString takeType(QString &text)
{
    static const QRegularExpression prefix(uR"(^\**(client request|\w+)\**:\**\s+)"_s, QRegularExpression::CaseInsensitiveOption);
    const auto m = prefix.match(text);
    const QString word = m.captured(1).toLower();
    for (const Choice &t : Types) {
        if (word == QLatin1String(t.key) || (word == "client request" && t.key == "request"_L1)) {
            text.remove(0, m.capturedLength());
            return QLatin1String(t.key);
        }
    }
    return {};
}

// ---- Front matter: "key: value" lines between two "---" ----

struct Document {
    QMap<QString, QString> front;
    QString body;
};

Document readDocument(const QString &text)
{
    Document d;
    static const QRegularExpression front(uR"(\A---[ \t]*\n(.*?)(?:^|\n)---[ \t]*(?:\n|\z))"_s,
                                          QRegularExpression::DotMatchesEverythingOption | QRegularExpression::MultilineOption);
    const auto m = front.match(text);
    d.body = text;
    if (!m.hasMatch())
        return d;
    for (const QString &line : m.captured(1).split('\n')) {
        const qsizetype colon = line.indexOf(':');
        if (colon < 1)
            continue;
        QString value = line.mid(colon + 1).trimmed();
        if (value.size() > 1 && (value[0] == '"' || value[0] == '\'') && value.back() == value[0])
            value = value.sliced(1, value.size() - 2);
        d.front.insert(line.left(colon).trimmed().toLower(), value);
    }
    d.body = text.mid(m.capturedLength());
    return d;
}

bool yes(const QString &value) { return value == "yes" || value == "true"; }

constexpr Choice ProjectFields[] = { // in the file, in the record
    {"name", "name"}, {"status", "status"}, {"summary", "summary"}, {"current_version", "currentVersion"},
    {"next_version", "nextVersion"}, {"github", "repo"}, {"folder_linux", "pathLinux"}, {"folder_windows", "pathWindows"}};
}

QString Markdown::shortId(const QString &id)
{
    return id.left(13);
}

QString Markdown::fileName(const QString &title)
{
    static const QRegularExpression unsafe(uR"([<>:"/\\|?*\x00-\x1f])"_s);
    static const QRegularExpression reserved(u"^(con|prn|aux|nul|com\\d|lpt\\d)(\\..*)?$"_s, QRegularExpression::CaseInsensitiveOption);
    QString s = title;
    s = s.replace(unsafe, " ").simplified().left(80);
    while (s.endsWith('.') || s.endsWith(' '))
        s.chop(1);
    while (s.startsWith('.'))
        s.remove(0, 1);
    s = s.trimmed();
    return s.isEmpty() ? u"Untitled"_s : reserved.match(s).hasMatch() ? s + '_' : s;
}

QString Markdown::writeTasks(const QString &project, const Queries::Found &items)
{
    QString out = "# Tasks: " + oneLine(project) + "\n\n<!-- Add a line to add a task. Tick it or move it to change its state. Keep the ids. See AGENTS.md -->\n";
    for (const Choice &state : States) {
        out += "\n## "_L1 + QLatin1String(state.title) + '\n';
        bool first = true;
        for (const Record *r : items) {
            if (field(r, "state") != QLatin1String(state.key) && !(state.key == "todo"_L1 && field(r, "state").isEmpty()))
                continue;
            const QString priority = field(r, "priority");
            out += (first ? "\n" : "") + (state.key == "done"_L1 ? "- [x] "_L1 : "- [ ] "_L1) + titleOf(Types, field(r, "type")) + ": "
                + oneLine(field(r, "title")) + ' '
                + tags({{"id", shortId(r->id)}, {"priority", priority == "normal" ? QString() : priority}, {"release", field(r, "release")}})
                + '\n' + indented(field(r, "details"));
            first = false;
        }
    }
    return out;
}

Markdown::Page Markdown::readTasks(const QString &text)
{
    Page page;
    for (Bullet &b : readBullets(text, &page.loose)) {
        QString type = takeType(b.text);
        type = type == "idea" ? u"upgrade"_s : type.isEmpty() || type == "note" ? u"task"_s : type;
        QString section, details = b.details;
        for (const Choice &s : States) {
            if (b.section.compare(QLatin1String(s.title), Qt::CaseInsensitive) == 0)
                section = QLatin1String(s.key);
        }
        if (section.isEmpty()) { // a heading of their own: keep it with the task
            section = u"todo"_s;
            if (!b.section.isEmpty())
                details = b.section + (details.isEmpty() ? QString() : "\n\n" + details);
        }
        const QString priority = b.tags.value("priority");
        page.entries << Entry{b.tags.value("id"),
                              {{"type", type}, {"title", b.text}, {"details", details}, {"section", section}, {"checked", b.checked},
                               {"priority", priority == "high" || priority == "low" ? priority : u"normal"_s}, {"release", b.tags.value("release")}},
                              b.removed};
    }
    return page;
}

QString Markdown::resolveState(const QJsonObject &now, const QJsonObject &before)
{
    const QString section = now["section"].toString();
    const bool checked = now["checked"].toBool(), ticked = checked && !before["checked"].toBool();
    if (ticked)
        return u"done"_s;
    if (section != before["section"].toString())
        return section;
    if (!checked && before["checked"].toBool())
        return section == "done" ? u"todo"_s : section;
    return section;
}

QString Markdown::writeInbox(const Queries::Found &captures)
{
    QString out = u"# Inbox\n\n<!-- Quick thoughts, not yet in a project. Add a line to add one. Keep the ids. See AGENTS.md -->\n\n"_s;
    for (const Record *r : captures) {
        const QString text = field(r, "text");
        out += "- " + titleOf(Types, field(r, "type").isEmpty() ? u"note"_s : field(r, "type")) + ": " + oneLine(text.section('\n', 0, 0)) + ' '
            + tags({{"id", shortId(r->id)}, {"from", field(r, "device")}}) + '\n' + indented(text.section('\n', 1));
    }
    return out;
}

Markdown::Page Markdown::readInbox(const QString &text)
{
    Page page;
    for (Bullet &b : readBullets(text, &page.loose)) {
        const QString type = takeType(b.text);
        page.entries << Entry{b.tags.value("id"),
                              {{"type", type.isEmpty() ? u"note"_s : type}, {"text", b.details.isEmpty() ? b.text : b.text + '\n' + b.details}},
                              b.removed || b.checked};
    }
    return page;
}

QString Markdown::writeSessions(const QString &project, const Queries::Found &sessions)
{
    QString out = "# Claude sessions: " + oneLine(project) + "\n\n<!-- To save one, add: - Name — `claude --resume <session id>` -->\n\n";
    for (const Record *r : sessions)
        out += "- " + oneLine(field(r, "label")) + " — `claude --resume " + oneLine(field(r, "sessionId")) + "` "
            + tags({{"id", shortId(r->id)}, {"computer", field(r, "device")}}) + '\n';
    return out;
}

Markdown::Page Markdown::readSessions(const QString &text)
{
    static const QRegularExpression code(u"`([^`]+)`"_s);
    static const QRegularExpression dash(u"[\\s—–:-]+$"_s);
    Page page;
    for (const Bullet &b : readBullets(text, &page.loose)) {
        const auto m = code.match(b.text);
        const QString id = Commands::sessionId(m.hasMatch() ? m.captured(1) : b.text);
        QString label = m.hasMatch() ? b.text.left(m.capturedStart()) : b.text.section("claude", 0, 0);
        label.remove(dash);
        if (!id.isEmpty())
            page.entries << Entry{b.tags.value("id"), {{"label", label.isEmpty() ? "Session " + id.left(8) : label}, {"sessionId", id}}, b.removed};
        else if (!b.tags.contains("id"))
            page.loose += (page.loose.isEmpty() ? "" : "\n") + b.text;
    }
    return page;
}

QString Markdown::writeMeetings(const QString &project, const Queries::Found &meetings)
{
    QString out = "# Meetings: " + oneLine(project) + "\n\n<!-- Each meeting is a heading: ## YYYY-MM-DD — summary. Notes go below it. Keep the ids. -->\n";
    for (const Record *r : meetings) {
        const QString notes = field(r, "notes").trimmed();
        out += "\n## " + field(r, "date") + " — " + oneLine(field(r, "summary")) + ' ' + tags({{"id", shortId(r->id)}}) + '\n'
            + (notes.isEmpty() ? QString() : '\n' + notes + '\n');
    }
    return out;
}

Markdown::Page Markdown::readMeetings(const QString &text)
{
    static const QRegularExpression heading(uR"(^#{1,3}\s+(\d{4}-\d\d-\d\d)\s*[—–:-]*\s*(.*)$)"_s);
    Page page;
    QStringList notes;
    const auto finish = [&] {
        if (page.entries.isEmpty())
            page.loose = dedented(notes);
        else
            page.entries.last().fields["notes"] = notes.join('\n').trimmed();
        notes.clear();
    };
    for (QString line : text.split('\n')) {
        const auto tag = line.startsWith('#') ? takeTags(line) : QMap<QString, QString>();
        if (const auto m = heading.match(line); m.hasMatch()) {
            finish();
            page.entries << Entry{tag.value("id"), {{"date", m.captured(1)}, {"summary", m.captured(2).trimmed()}}, tag.contains("delete")};
        } else if (!(page.entries.isEmpty() && generated(line))) {
            notes << line;
        }
    }
    finish();
    return page;
}

QString Markdown::writeNote(const Record &note)
{
    return "---\nid: " + shortId(note.id) + "\ntitle: " + oneLine(field(&note, "title")) + "\n---\n\n" + field(&note, "body").trimmed() + '\n';
}

Markdown::Entry Markdown::readNote(const QString &text, const QString &fileName)
{
    static const QRegularExpression heading(uR"(\A#\s+(.+?)\s*(?:\n|\z))"_s);
    const Document d = readDocument(text);
    QString body = d.body.trimmed(), title = d.front.value("title");
    if (const auto m = heading.match(body); title.isEmpty() && m.hasMatch()) {
        title = m.captured(1);
        body = body.mid(m.capturedLength()).trimmed();
    }
    return {d.front.value("id"), {{"title", title.isEmpty() ? fileName : title}, {"body", body}}, yes(d.front.value("delete"))};
}

QString Markdown::writeProject(const Record &project, const QStringList &links)
{
    QString out = "---\nid: " + shortId(project.id) + "\ncode: " + field(&project, "code") + '\n';
    for (const Choice &f : ProjectFields)
        out += QLatin1String(f.key) + ": "_L1 + oneLine(field(&project, f.title)) + '\n';
    out += "---\n\n# " + oneLine(field(&project, "name"))
        + "\n\nThe project's details are the lines above. Its work is in Tasks.md, its plans and notes are in Notes/.\n";
    if (!links.isEmpty())
        out += "\n## Linked projects\n\n- " + links.join("\n- ") + '\n';
    return out;
}

Markdown::Entry Markdown::readProject(const QString &text)
{
    const Document d = readDocument(text);
    Entry e{d.front.value("id"), {}, yes(d.front.value("delete"))};
    for (const Choice &f : ProjectFields) {
        const auto it = d.front.constFind(QLatin1String(f.key));
        if (it == d.front.constEnd())
            continue;
        const QString key = QLatin1String(f.title);
        if ((key == "name" && it->isEmpty()) || (key == "status" && !QStringList{"idea", "active", "waiting", "archived"}.contains(*it)))
            continue;
        e.fields.insert(key, *it);
    }
    return e;
}

QString Markdown::writeOverview(const QList<Summary> &projects, int captures)
{
    QString out = u"# All projects\n\n<!-- Written by Binark; edit the files it points to instead. See AGENTS.md -->\n\n"
                  "| Project | Status | Open | Bugs | Version | Files | Its folder on this computer |\n|---|---|---|---|---|---|---|\n"_s;
    const auto cell = [](QString s) { return s.replace('|', '/'); };
    for (const Summary &s : projects) {
        const QString now = field(s.project, "currentVersion"), next = field(s.project, "nextVersion");
        out += "| " + cell(oneLine(field(s.project, "name"))) + " | " + field(s.project, "status") + " | " + QString::number(s.open) + " | "
            + QString::number(s.bugs) + " | " + cell(now + (next.isEmpty() ? QString() : " → " + next)) + " | " + s.dir + "/ | "
            + (s.folder.isEmpty() ? QString() : '`' + s.folder + '`') + " |\n";
    }
    return out + "\nThoughts waiting in Inbox.md: " + QString::number(captures) + '\n';
}

QString Markdown::addedLines(const QString &now, const QString &before)
{
    const QStringList list = before.split('\n');
    const QSet<QString> known(list.begin(), list.end());
    QStringList out;
    for (const QString &line : now.split('\n')) {
        if (!known.contains(line) || (line.isEmpty() && !out.isEmpty()))
            out << line;
    }
    return out.join('\n').trimmed();
}

QString Markdown::guide()
{
    return uR"(# Binark: projects, plans and tasks

These files are the user's projects, tasks, plans, notes and ideas from the app Binark. You can read
and edit them like any other files. Binark notices each change within a few seconds and shows it in
the app. If Binark is closed, it picks up your changes the next time it starts.

## Where things are

- `Overview.md`: every project with its status and its code folder. Start here. To find the project
  for the code you are working in, look for that folder in the last column.
- `Inbox.md`: quick thoughts that are not in a project yet.
- `Projects/<name>/Project.md`: status, versions, GitHub link, folders.
- `Projects/<name>/Tasks.md`: tasks, bugs, requests, feedback and upgrades.
- `Projects/<name>/Notes/*.md`: plans, ideas and notes, one per file.
- `Projects/<name>/Meetings.md` and `Sessions.md`: only where there are any. You may create them.
- `Projects/<name>/Canvas.png`: what is drawn on the project's canvas. Look at it: sketches often say
  what the notes do not. `Canvas/<zone>.png` shows one zone (a page or a part) up close.
- `Projects/<name>/Canvas.md`: the same canvas as text. Edit it to draw. You may create it.
- `Archive/<name>/`: finished projects.

## Tasks

```
## To do

- [ ] Bug: Login is slow on old terminals <!-- id:3f2a9c1e-77b0 priority:high release:v2.14 -->
  Details go below, indented by two spaces.
```

- **Add:** write a new line without an id, for example `- [ ] Task: Update the changelog`. Start it
  with Task, Bug, Request, Feedback or Upgrade. Priority and release are optional:
  `<!-- priority:high release:v2.14 -->`. Priority is high, normal or low.
- **Start or finish:** move the line under `## In progress`, `## Testing` or `## Done`, or tick it
  with `[x]` to finish it.
- **Edit:** change the text and leave the id as it is.
- **Delete:** write `[-]` in the box. A line that is only removed comes back, so nothing is lost by
  accident. Delete only what the user asked you to delete.

## Notes and plans

Add a file to `Notes/`, such as `Notes/Plan for v3.md`. Its name becomes the title. Binark adds the
lines at the top; keep them when you edit. To delete a note, add the line `delete: yes` there.

## The canvas

Every line of `Canvas.md` is one thing on the canvas. Places are `x,y` from the top left: x grows to the
right, y grows down, and both may be negative. Sizes are `width x height`, written `320x48`.

```
- zone 0,0 800x600: Login page
  - rectangle 40,60 320x48 blue
  - text 52,70 size:24: Email
  - ellipse 40,200 120x80 green thick
  - diamond 200,200 100x100
  - line 40,320 360,320
  - arrow 360,84 520,84 orange
  - polygon 40,400 140,400 90,340
  - path 200,400 240,360 280,400 320,360
  - highlight 52,84 180,84 orange
```

- **Draw:** add lines like these, without an id. `polygon` closes itself, `path` does not, and `arrow`
  goes from its start to its tip. A `zone` is a named area, like a page or a screen.
- **Colours:** ink (when left out), blue, orange, red, green, purple. Lines are `thin`, normal or `thick`.
- **Text:** `size` is the height of a line in the same units: 16 is small, 24 normal, 36 large. A letter
  is about 0.55 of that wide, so leave room for it. A new line in the text is written `\n`.
- **Change:** edit the line and keep its id. A new place or size moves or stretches it. Moving a zone does
  not move what is in it: change those lines too.
- **Delete:** write `[-]` after the dash, as in `- [-] rectangle ...`. Only what the user asked for.
- `erased` after a text's size means the user erased part of it: the line has only the letters that are left.
  If you change the words, the new ones are whole again.
- `drawing` and `highlighting` are lines the user drew by hand: see the picture for what they are. You can
  move, stretch, recolour or delete them, but not make new ones; use `path` instead.
- The indent only shows what lies in which zone. Things are drawn in the order you add them, over what was
  there, and zones are always behind the rest.
- Put your drawing in a free spot or a new zone, not over the user's. A few seconds after you save,
  `Canvas.png` shows the result: look at it, and fix what overlaps.

## A new project

Create `Projects/<name>/Tasks.md`, a `Canvas.md`, or a note in `Projects/<name>/Notes/`. Binark makes the project and
its `Project.md`.

## Good to know

- Binark rewrites a file about a second after you save it, to add ids and tidy it. Read the file again
  before you edit it a second time.
- Keep every id. An id on a line in another project's Tasks.md moves the task there.
- Do not edit `Overview.md`; it is written by Binark.
- When you finish work for the user, update its tasks and write down what is left to do.
)"_s;
}
