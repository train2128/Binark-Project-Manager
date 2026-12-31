#include "mirror.h"

#include "canvaspage.h"
#include "commands.h"
#include "platform.h"
#include "sketch.h"
#include "workspace.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QGuiApplication>
#include <QPointer>
#include <QQmlEngine>
#include <QSaveFile>
#include <QSet>
#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

static const QString Marker = u".binark"_s;
static const QString OldCopies = u".old"_s;

Mirror *Mirror::instance()
{
    static QPointer<Mirror> m;
    if (!m)
        m = new Mirror(qApp);
    return m;
}

Mirror *Mirror::create(QQmlEngine *, QJSEngine *)
{
    QJSEngine::setObjectOwnership(instance(), QJSEngine::CppOwnership);
    return instance();
}

Mirror::Mirror(QObject *parent) : QObject(parent)
{
    // Wait until a burst of changes is over, so a file is not read while it is still being written.
    m_soon.setSingleShot(true);
    m_soon.setInterval(900);
    connect(&m_soon, &QTimer::timeout, this, &Mirror::run);
    // Some programs and network folders do not announce changes.
    m_regular.setInterval(60000);
    m_painter.setMaxThreadCount(1); // one after the other, so an older picture never replaces a newer one
    m_paint.setSingleShot(true);
    m_paint.setInterval(1500);
    connect(&m_paint, &QTimer::timeout, this, &Mirror::paintPictures);
    connect(&m_regular, &QTimer::timeout, this, &Mirror::run);
    const auto soon = [this] { if (m_state == "on") m_soon.start(); };
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, soon);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, soon);
    connect(Workspace::instance()->store(), &Store::changed, this, soon);
    connect(Workspace::instance(), &Workspace::openChanged, this, &Mirror::start);
}

// ---- On, off, and where ----

bool Mirror::enabled() const
{
    return Platform::instance()->settings()->value("mirror", true).toBool();
}

void Mirror::setEnabled(bool on)
{
    Platform::instance()->settings()->setValue("mirror", on);
    Platform::instance()->saveSettings();
    start();
}

QString Mirror::folder() const
{
    const QString chosen = Platform::instance()->settings()->value("mirrorFolder").toString();
    if (!chosen.isEmpty())
        return chosen;
    const QString home = qEnvironmentVariable("BINARK_HOME"); // tests and portable use
    return QDir::toNativeSeparators((home.isEmpty() ? QDir::homePath() : home) + '/' + Platform::filesFolder());
}

QString Mirror::status() const
{
    if (!m_problem.isEmpty())
        return m_problem;
    if (m_state == "on")
        return tr("Changes made in these files show up here, and the other way around.");
    return {};
}

void Mirror::stop(const QString &state, const QString &problem)
{
    m_soon.stop();
    m_regular.stop();
    m_paint.stop();
    m_painter.waitForDone();
    m_pictures.clear();
    m_canvases.clear();
    if (const QStringList old = m_watcher.files() + m_watcher.directories(); !old.isEmpty())
        m_watcher.removePaths(old);
    m_state = state;
    m_problem = problem;
    emit changed();
}

// Written into the folder. A folder that names anything else belongs to another program and is left alone.
QString Mirror::owner() const
{
    return Platform::id();
}

QString Mirror::check() const
{
    QDir dir(m_root);
    if (!dir.mkpath("."))
        return tr("The folder %1 could not be created.").arg(m_root);
    if (QFile marker(full(Marker)); marker.open(QFile::ReadOnly)) {
        if (QString::fromUtf8(marker.readLine()).trimmed() != owner())
            return tr("%1 belongs to another Binark. Choose another folder.").arg(m_root);
        return {};
    }
    if (!dir.isEmpty(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot))
        return tr("%1 already has other files in it. Choose an empty folder.").arg(m_root);
    return {};
}

void Mirror::start()
{
    Store *store = Workspace::instance()->store();
    if (!enabled() || !store->isOpen())
        return stop(u"off"_s);
    m_root = QDir::cleanPath(Commands::expandHome(QDir::fromNativeSeparators(folder())));
    if (const QString problem = check(); !problem.isEmpty())
        return stop(u"error"_s, problem);
    if (!QFile::exists(full(Marker))) { // a new folder
        store->forgetFiles();
        QFile marker(full(Marker));
        if (!marker.open(QFile::WriteOnly))
            return stop(u"error"_s, tr("The folder %1 cannot be written to.").arg(m_root));
        marker.write((owner() + "\nThis folder is kept in step by Binark.\n").toUtf8());
    }
    m_before = store->files();
    m_dirs.clear();
    for (auto it = m_before.cbegin(); it != m_before.cend(); ++it) {
        if (it.key().endsWith("/Project.md")) {
            if (const Record *p = find(Markdown::readProject(it.value()).id, "project"))
                m_dirs.insert(p->id, it.key().chopped(11));
        }
    }
    m_state = u"on"_s;
    m_problem.clear();
    m_regular.start();
    emit changed();
    run();
}

QString Mirror::moveTo(const QString &path)
{
    const QString to = QDir::cleanPath(Commands::expandHome(QDir::fromNativeSeparators(path.trimmed())));
    if (path.trimmed().isEmpty() || to == m_root)
        return {};
    if (QDir dir(to); dir.exists() && !dir.isEmpty(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot))
        return tr("Choose an empty folder, so Binark does not mix with other files.");
    if (m_state == "on") {
        run();
        // Take our own files along. Anything else that was put there stays.
        const QStringList paths = m_before.keys();
        for (const QString &p : paths)
            write(p, {});
        QFile::remove(full(Marker));
        stop(u"off"_s);
        QDir().rmdir(m_root);
        Workspace::instance()->store()->forgetFiles();
    }
    Platform::instance()->settings()->setValue("mirrorFolder", path.trimmed());
    Platform::instance()->saveSettings();
    start();
    return {};
}

QString Mirror::prompt(const QString &project) const
{
    const QString root = QDir::toNativeSeparators(m_root.isEmpty() ? folder() : m_root);
    const auto path = [&](const QString &p) { return QDir::toNativeSeparators(root + '/' + p); };
    QString out = tr("My projects, tasks, plans and notes are Markdown files in %1. Read %2 first; it explains how to read and edit them.")
                      .arg(root, path("AGENTS.md"));
    if (const QString dir = m_dirs.value(project); !dir.isEmpty())
        out += ' ' + tr("This is about the project \"%1\": its files are in %2. Read its Project.md, Tasks.md and Notes, and look at Canvas.png if there is one.")
                         .arg(Workspace::instance()->get(project).value("name").toString(), path(dir));
    return out + ' ' + tr("When you are done, update the tasks there and add what is left to do.");
}

void Mirror::run()
{
    if (m_state != "on" || m_running || !Workspace::instance()->store()->isOpen())
        return;
    if (!QFile::exists(full(Marker)))
        return start(); // the folder was removed or is not mounted: check it again
    m_running = true;
    m_taken = 0;
    readFiles();
    writeFiles();
    watch();
    m_running = false;
    m_soon.stop(); // what we just did ourselves needs no second look
    if (m_taken)
        emit imported(tr("%n change(s) from your files", nullptr, m_taken));
}

// ---- From the files into the workspace ----

static bool readText(const QString &path, QString *text)
{
    QFile f(path);
    if (!f.open(QFile::ReadOnly))
        return false;
    *text = QString::fromUtf8(f.readAll());
    text->remove(u'\r');
    if (text->startsWith(QChar::ByteOrderMark))
        text->remove(0, 1);
    return true;
}

void Mirror::remember(const QString &path, const QString &text)
{
    m_before.insert(path, text);
    Workspace::instance()->store()->saveFile(path, text);
}

void Mirror::forget(const QString &path)
{
    m_before.remove(path);
    Workspace::instance()->store()->forgetFile(path);
}

bool Mirror::take(const QString &path, QString *text, QString *before)
{
    if (!readText(full(path), text))
        return false;
    *before = m_before.value(path);
    if (m_before.contains(path) && *text == *before)
        return false;
    // Remember it before using it. Should anything go wrong later, a new line is not added twice.
    remember(path, *text);
    return true;
}

const Record *Mirror::find(const QString &shortId, const QString &kind, bool *deleted) const
{
    if (shortId.size() < 8)
        return nullptr;
    for (const Record &r : Workspace::instance()->store()->records()) {
        if (r.id.startsWith(shortId) && (kind.isEmpty() || r.kind == kind)) {
            if (!r.deleted())
                return &r;
            if (deleted)
                *deleted = true;
        }
    }
    return nullptr;
}

void Mirror::apply(const QString &id, const QVariantMap &fields)
{
    if (fields.isEmpty())
        return;
    Workspace::instance()->update(id, fields);
    ++m_taken;
}

void Mirror::remove(const QString &id)
{
    Workspace::instance()->remove(id);
    ++m_taken;
}

QString Mirror::add(const QString &kind, const QVariantMap &fields)
{
    ++m_taken;
    return Workspace::instance()->add(kind, fields);
}

// The fields that were edited: those that differ from what Binark wrote.
static QVariantMap edited(const QJsonObject &now, const QJsonObject &before)
{
    QVariantMap out;
    for (auto it = now.begin(); it != now.end(); ++it) {
        if (before.value(it.key()) != it.value())
            out.insert(it.key(), it.value().toVariant());
    }
    return out;
}

void Mirror::addLoose(const QString &text, const QString &path, const QString &project)
{
    if (text.trimmed().isEmpty())
        return;
    if (project.isEmpty())
        add("capture", {{"text", text.trimmed()}, {"type", "note"}, {"device", Platform::instance()->deviceName()}});
    else
        add("note", {{"project", project}, {"title", tr("Added to %1").arg(path.section('/', -1))}, {"body", text.trimmed()}});
}

// Tasks, the inbox, sessions and meetings: files with many entries.
void Mirror::readPage(const QString &path, const QString &kind, const QString &project, Read read)
{
    QString text, old;
    const bool known = m_before.contains(path);
    if (!take(path, &text, &old))
        return;
    const Markdown::Page page = read(text), was = read(old);
    QHash<QString, QJsonObject> before;
    QList<QJsonObject> newBefore; // lines without an id that were already there
    for (const auto &e : was.entries)
        e.id.isEmpty() ? newBefore.append(e.fields) : void(before.insert(e.id, e.fields));

    QSet<QString> seen;
    bool skipped = false;
    for (const Markdown::Entry &e : page.entries) {
        bool deleted = false;
        const bool repeated = seen.contains(e.id) && !e.id.isEmpty();
        seen.insert(e.id);
        const Record *r = repeated ? nullptr : find(e.id, {}, &deleted);
        if (deleted && !r)
            continue;
        if (r) {
            if (!known) {
                skipped = true; // nothing to compare with, so the workspace is right
                continue;
            }
            if (e.removed) {
                remove(r->id);
                continue;
            }
            const bool moved = !before.contains(e.id);
            if (r->kind != kind && !moved)
                continue;
            const QJsonObject old = before.value(e.id);
            QVariantMap fields = edited(e.fields, old);
            if (fields.contains("section") || fields.contains("checked"))
                fields.insert("state", Markdown::resolveState(e.fields, old));
            fields.remove("section");
            fields.remove("checked");
            if (!moved) {
                apply(r->id, fields);
                continue;
            }
            // The line came from another file. Within one kind it only changes project.
            if (r->kind == kind) {
                if (!project.isEmpty())
                    fields.insert("project", project);
                apply(r->id, fields);
                continue;
            }
            remove(r->id); // a thought from the inbox that became a task, or the other way around
        }
        if (e.removed || (e.id.isEmpty() && newBefore.removeOne(e.fields)))
            continue;
        QVariantMap fields = e.fields.toVariantMap();
        if (kind == "capture") {
            // The same as typing it in the app, so "@project" sorts it too.
            const QString type = fields["type"].toString();
            Workspace::instance()->capture((type == "note" ? QString() : type + ": ") + fields["text"].toString());
            ++m_taken;
            continue;
        }
        fields.insert("project", project);
        if (kind == "item") {
            fields.insert("state", Markdown::resolveState(e.fields, {}));
            fields.remove("section");
            fields.remove("checked");
            fields.insert("source", tr("Added from its file"));
        } else if (kind == "session") {
            if (Workspace::instance()->count("sessions", {{"sessionId", fields["sessionId"]}}))
                continue;
            fields.insert("device", Platform::instance()->deviceName());
            fields.insert("usedAt", QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
        }
        add(kind, fields);
    }
    if (page.loose != was.loose)
        addLoose(page.loose, path, project);
    if (skipped) { // left from an earlier installation: keep a copy of what will be replaced
        const QString copy = full(OldCopies + '/' + QDateTime::currentDateTime().toString("yyyy-MM-dd HHmm") + '/' + path);
        QDir().mkpath(QFileInfo(copy).path());
        QFile::copy(full(path), copy);
    }
}

void Mirror::readNotes(const QString &dir, const QString &project)
{
    // Notes belong in Notes/, but a plan saved next to Tasks.md is welcome too.
    QStringList paths;
    for (const QString &f : QDir(full(dir + "/Notes")).entryList({"*.md"}, QDir::Files))
        paths << dir + "/Notes/" + f;
    for (const QString &f : QDir(full(dir)).entryList({"*.md"}, QDir::Files)) {
        if (!QStringList{"Project.md", "Tasks.md", "Meetings.md", "Sessions.md", "Canvas.md", "AGENTS.md", "CLAUDE.md"}.contains(f))
            paths << dir + '/' + f;
    }
    for (const QString &path : std::as_const(paths)) {
        QString text, old;
        const bool known = m_before.contains(path);
        if (!take(path, &text, &old))
            continue;
        const QString name = path.section('/', -1).chopped(3);
        const Markdown::Entry e = Markdown::readNote(text, name);
        bool deleted = false;
        const Record *r = find(e.id, "note", &deleted);
        if (deleted && !r)
            continue;
        // The same note in another file that is still there: this one is a copy, so it is a new note.
        QString homePath;
        for (auto it = m_before.cbegin(); r && it != m_before.cend(); ++it) {
            if (it.key() != path && it.value().startsWith("---\nid: " + e.id + '\n'))
                homePath = it.key();
        }
        const bool copy = r && !known && !homePath.isEmpty() && QFile::exists(full(homePath));
        if (copy)
            r = nullptr;
        if (!r) {
            if (!e.removed && !(e.fields["body"].toString().isEmpty() && text.trimmed().isEmpty())) {
                QVariantMap fields = e.fields.toVariantMap();
                fields.insert("project", project);
                if (copy)
                    fields.insert("title", name);
                add("note", fields);
            }
            continue;
        }
        if (e.removed) {
            remove(r->id);
            continue;
        }
        if (!known && homePath.isEmpty())
            continue;
        const QJsonObject before = Markdown::readNote(known ? old : m_before.value(homePath), name).fields;
        QVariantMap fields = edited(e.fields, before);
        if (!known) { // the file was renamed or moved
            if (!fields.contains("title") && name != Markdown::fileName(before["title"].toString()))
                fields.insert("title", name);
            if (r->data["project"].toString() != project)
                fields.insert("project", project);
        }
        apply(r->id, fields);
    }
}

// What an agent drew on the canvas, or changed there.
void Mirror::readCanvas(const QString &path, const QString &project)
{
    QString text, old;
    const bool known = m_before.contains(path);
    if (!take(path, &text, &old))
        return;
    const CanvasPage::Page page = CanvasPage::read(text), was = CanvasPage::read(old);
    QHash<QString, CanvasPage::Line> before;
    QStringList newBefore; // lines without an id that were already there
    for (const CanvasPage::Line &l : was.lines)
        l.id.isEmpty() ? newBefore.append(l.raw) : void(before.insert(l.id, l));
    QSet<QString> seen;
    for (const CanvasPage::Line &l : page.lines) {
        bool deleted = false;
        const bool repeated = !l.id.isEmpty() && seen.contains(l.id); // a copied line is a new one
        seen.insert(l.id);
        const Record *r = repeated ? nullptr : find(l.id, "stroke", &deleted);
        if (deleted && !r)
            continue;
        if (r) {
            if (!known)
                continue; // nothing to compare with, so the workspace is right
            if (l.removed) {
                remove(r->id);
                continue;
            }
            if (!before.contains(l.id)) { // the line came from another project's canvas
                apply(r->id, {{"project", project}});
                continue;
            }
            apply(r->id, CanvasPage::edits(Strokes::decode(*r), before.value(l.id), l).toVariantMap());
            continue;
        }
        if (l.removed || (l.id.isEmpty() && newBefore.removeOne(l.raw)))
            continue;
        QVariantMap fields = CanvasPage::fields(l).toVariantMap();
        if (fields.isEmpty())
            continue;
        fields.insert("project", project);
        add("stroke", fields);
    }
    if (page.loose != was.loose) // nothing is lost: what could not be drawn becomes a note
        addLoose(Markdown::addedLines(page.loose, was.loose), path, project);
}

void Mirror::readProjectDir(const QString &dir)
{
    const QString path = dir + "/Project.md";
    const bool archived = dir.startsWith("Archive/");
    QString text, onDisk;
    const bool has = readText(full(path), &onDisk);
    const Markdown::Entry e = Markdown::readProject(has ? onDisk : m_before.value(path));
    bool deleted = false;
    const Record *p = find(e.id, "project", &deleted);
    if (deleted && !p) {
        // Deleted in the app. Count late edits as read, or its files could not be removed.
        for (const QString &known : m_before.keys()) {
            if (known.startsWith(dir + '/') && !known.endsWith(".png"))
                take(known, &text, &onDisk);
        }
        return;
    }
    QString at = dir;
    if (p) {
        const QString home = m_dirs.value(p->id);
        if (!home.isEmpty() && home != dir) {
            if (QFileInfo::exists(full(home)))
                return; // a copy of a project's folder: leave it alone
            // Its folder was renamed or moved. Put it back under the name we know, then rename the project.
            if (!QDir().rename(full(dir), full(home)))
                return;
            const QString id = p->id;
            if (dir.section('/', 1) != home.section('/', 1))
                apply(id, {{"name", dir.section('/', 1)}});
            if (archived != home.startsWith("Archive/"))
                apply(id, {{"status", archived ? "archived" : "active"}});
            at = home;
        }
    }
    QString id = p ? p->id : QString(), old;
    if (!p) {
        // A folder somebody made: it becomes a project once there is something in it.
        const QDir d(full(dir));
        if (d.entryList({"*.md"}, QDir::Files).isEmpty() && QDir(full(dir + "/Notes")).entryList({"*.md"}, QDir::Files).isEmpty())
            return;
        QVariantMap fields{{"status", archived ? "archived" : "idea"}, {"name", dir.section('/', 1)}, {"summary", ""}};
        fields.insert(e.fields.toVariantMap());
        id = add("project", fields);
        take(path, &text, &old);
        addLoose(has ? Markdown::addedLines(text.section("\n---", 1).section('\n', 1), "# " + fields["name"].toString()) : QString(), path, id);
        m_dirs.insert(id, dir);
    } else if (const bool known = m_before.contains(at + "/Project.md"); take(at + "/Project.md", &text, &old) && known) {
        if (e.removed)
            return remove(id);
        QVariantMap fields = edited(e.fields, Markdown::readProject(old).fields);
        if (fields.value("status") == "archived")
            fields.insert({{"archivedFrom", p->data["status"].toString()},
                           {"archivedAt", QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}});
        apply(id, fields);
        addLoose(Markdown::addedLines(text.section("\n---", 1).section('\n', 1), old), path, id);
    }
    readPage(at + "/Tasks.md", "item", id, Markdown::readTasks);
    readPage(at + "/Sessions.md", "session", id, Markdown::readSessions);
    readPage(at + "/Meetings.md", "meeting", id, Markdown::readMeetings);
    readNotes(at, id);
    readCanvas(at + "/Canvas.md", id);
    if (m_before.contains(at + "/Canvas.svg")) // from an earlier version: count edits as read, so it can go
        take(at + "/Canvas.svg", &text, &old);
}

void Mirror::readFiles()
{
    readPage("Inbox.md", "capture", {}, Markdown::readInbox);
    QString text, old;
    if (m_before.contains("Overview.md") && take("Overview.md", &text, &old))
        addLoose(Markdown::addedLines(text, old), "Overview.md", {});
    for (const char *top : {"Projects", "Archive"}) {
        for (const QString &d : QDir(full(top)).entryList(QDir::Dirs | QDir::NoDotAndDotDot))
            readProjectDir(QString(top) + '/' + d);
    }
}

// ---- From the workspace into the files ----

void Mirror::writeCanvas(const Record &project, const QString &dir, const Queries::Found &strokes, QHash<QString, QString> *files)
{
    const QString title = project.data["name"].toString();
    QCryptographicHash hash(QCryptographicHash::Sha1);
    hash.addData(title.toUtf8());
    for (const Record *r : strokes)
        hash.addData((r->id + r->stamps["updatedAt"].toString()).toUtf8());
    Canvas &c = m_canvases[project.id];
    if (const QString version = QString::fromLatin1(hash.result().toHex()); c.version != version) {
        c = {version, {}, {}, {}};
        const QString font = Sketch::paper().font;
        QSet<QString> names;
        for (const Record *r : strokes) {
            Strokes::Stroke s = Strokes::decode(*r);
            s.bounds = Sketch::measure(s, font);
            s.seen = Sketch::readable(s, Sketch::paper());
            if (s.points.isEmpty())
                continue;
            if (s.isZone()) {
                QString name = Markdown::fileName(s.text);
                if (names.contains(name.toLower()))
                    name += " (" + Markdown::shortId(s.id).left(8) + ')';
                names.insert(name.toLower());
                c.zones.append({name, s.bounds});
            }
            c.strokes.append(s);
        }
        c.page = CanvasPage::write(title, c.strokes);
    }
    if (c.strokes.isEmpty())
        return;
    files->insert(dir + "/Canvas.md", c.page);
    QRectF all;
    for (const Strokes::Stroke &s : std::as_const(c.strokes))
        all = all.isNull() ? s.bounds : all.united(s.bounds);
    const auto picture = [&](const QString &path, const QRectF &area) {
        files->insert(path, c.version); // for a picture, its text is the version of the canvas it shows
        if (m_before.value(path) != c.version || !QFile::exists(full(path)))
            m_pictures.insert(path, {c.version, c.strokes, area.adjusted(-20, -20, 20, 20)});
    };
    picture(dir + "/Canvas.png", all);
    for (const auto &[name, area] : std::as_const(c.zones))
        picture(dir + "/Canvas/" + name + ".png", area);
}

void Mirror::writePicture(const QString &path, const QString &version)
{
    if (!version.isNull()) {
        if (m_pictures.contains(path))
            m_paint.start(); // not while somebody is still drawing
        return;
    }
    m_pictures.remove(path);
    m_painter.waitForDone();
    if (QFile::exists(full(path)) && !QFile::remove(full(path)))
        return;
    forget(path);
    removeEmptyFolders(path);
}

void Mirror::paintPictures()
{
    const auto pictures = std::exchange(m_pictures, {});
    for (auto it = pictures.cbegin(); it != pictures.cend(); ++it) {
        QDir().mkpath(QFileInfo(full(it.key())).path());
        remember(it.key(), it->version);
        m_painter.start([to = full(it.key()), picture = *it] {
            const QImage image = Sketch::picture(picture.strokes, picture.area, Sketch::paper());
            QSaveFile f(to);
            if (!image.isNull() && f.open(QFile::WriteOnly) && image.save(&f, "PNG"))
                f.commit();
        });
    }
}

void Mirror::removeEmptyFolders(const QString &path)
{
    QDir root(m_root);
    for (QString dir = path; (dir = dir.section('/', 0, -2)) != "";) {
        m_watcher.removePath(full(dir)); // Windows does not remove a folder that is being watched
        if (!root.rmdir(dir))
            break;
    }
}

void Mirror::write(const QString &path, const QString &text)
{
    if (path.endsWith(".png"))
        return writePicture(path, text);
    QString now;
    const bool there = readText(full(path), &now);
    if (there && m_before.contains(path) && now != m_before.value(path)) {
        m_soon.start(); // edited just now: read it first
        return;
    }
    if (text.isNull()) { // not needed any more
        m_watcher.removePath(full(path));
        if (there && !QFile::remove(full(path)))
            return;
        forget(path);
        removeEmptyFolders(path);
        return;
    }
    if (there && now == text) {
        if (m_before.value(path) != text)
            remember(path, text);
        return;
    }
    QDir().mkpath(QFileInfo(full(path)).path());
    QSaveFile f(full(path));
    if (!f.open(QFile::WriteOnly) || f.write(text.toUtf8()) < 0 || !f.commit()) {
        m_problem = tr("%1 could not be written: %2").arg(full(path), f.errorString());
        return;
    }
    remember(path, text);
}

void Mirror::writeFiles()
{
    const Queries::Records &all = Workspace::instance()->store()->records();
    const Queries::Index &index = Workspace::instance()->store()->index();
    QHash<QString, QString> files;
    QSet<QString> taken;
    const auto unique = [&taken](const QString &dir, const QString &title, const QString &extra) {
        QString name = dir + Markdown::fileName(title);
        if (taken.contains(name.toLower()))
            name += " (" + extra + ')';
        taken.insert(name.toLower());
        return name;
    };

    // Sort the records by project once, instead of searching through all of them for every project.
    QHash<QString, Queries::Found> items, notes, sessions, meetings, strokes, links;
    const auto group = [&](const char *query, QHash<QString, Queries::Found> &into) {
        for (const Record *r : Queries::run(index, query))
            into[r->data["project"].toString()].append(r);
    };
    group("items", items);
    group("notes", notes);
    group("sessions", sessions);
    group("meetings", meetings);
    group("strokes", strokes);
    for (const Record *l : Queries::run(index, "links")) {
        links[l->data["a"].toString()].append(l);
        links[l->data["b"].toString()].append(l);
    }
    const auto name = [&](const QString &id) { return all.value(id).data["name"].toString(); };

    m_dirs.clear();
    QList<Markdown::Summary> summaries;
    for (const Record *p : Queries::run(index, "projects")) {
        const bool archived = p->data["status"].toString() == "archived";
        const QString code = p->data["code"].toString(), title = p->data["name"].toString();
        const QString dir = unique(archived ? "Archive/" : "Projects/", title, code);
        m_dirs.insert(p->id, dir);

        QStringList lines;
        for (const Record *l : links.value(p->id)) {
            const QString a = l->data["a"].toString(), other = a == p->id ? l->data["b"].toString() : a;
            const QString note = l->data["note"].toString().simplified();
            if (Workspace::instance()->store()->find(other))
                lines << name(other) + (note.isEmpty() ? QString() : ": " + note);
        }
        files[dir + "/Project.md"] = Markdown::writeProject(*p, lines);
        files[dir + "/Tasks.md"] = Markdown::writeTasks(title, items.value(p->id));
        if (sessions.contains(p->id))
            files[dir + "/Sessions.md"] = Markdown::writeSessions(title, sessions.value(p->id));
        if (meetings.contains(p->id))
            files[dir + "/Meetings.md"] = Markdown::writeMeetings(title, meetings.value(p->id));
        if (strokes.contains(p->id))
            writeCanvas(*p, dir, strokes.value(p->id), &files);
        Queries::Found own = notes.value(p->id); // oldest first, so a file name does not change hands
        std::sort(own.begin(), own.end(), [](auto *a, auto *b) {
            const QString x = a->data["createdAt"].toString(), y = b->data["createdAt"].toString();
            return x != y ? x < y : a->id < b->id;
        });
        for (const Record *n : std::as_const(own))
            files[unique(dir + "/Notes/", n->data["title"].toString(), Markdown::shortId(n->id).left(8)) + ".md"] = Markdown::writeNote(*n);

        int open = 0, bugs = 0;
        for (const Record *i : items.value(p->id)) {
            const bool counts = i->data["state"].toString() != "done";
            open += counts;
            bugs += counts && i->data["type"].toString() == "bug";
        }
        summaries.append({p, dir, p->data[Platform::instance()->windows() ? "pathWindows" : "pathLinux"].toString(), open, bugs});
    }
    const Queries::Found captures = Queries::run(index, "captures");
    files["Inbox.md"] = Markdown::writeInbox(captures);
    files["Overview.md"] = Markdown::writeOverview(summaries, int(captures.size()));

    const QString problem = std::exchange(m_problem, {});
    const QStringList old = m_before.keys();
    for (const QString &path : old) { // first, so that renaming "a" to "A" works on Windows
        if (!files.contains(path) && path != "AGENTS.md" && path != "CLAUDE.md")
            write(path, {});
    }
    for (auto it = files.cbegin(); it != files.cend(); ++it)
        write(it.key(), it.value());
    // The instructions are yours to change: after that Binark leaves them alone.
    for (const auto &[path, text] : {std::pair{u"AGENTS.md"_s, Markdown::guide()}, {u"CLAUDE.md"_s, u"@AGENTS.md\n"_s}}) {
        QString now;
        if (!readText(full(path), &now) || now == m_before.value(path))
            write(path, text);
    }
    if (m_problem != problem)
        emit changed();
}

void Mirror::watch()
{
    QStringList want{m_root};
    for (const char *top : {"Projects", "Archive"}) { // every folder, also those somebody just made
        if (!QFileInfo::exists(full(top)))
            continue;
        want << full(top);
        for (QDirIterator it(full(top), QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDirIterator::Subdirectories); it.hasNext();)
            want << it.next();
    }
    for (auto it = m_before.cbegin(); it != m_before.cend(); ++it) {
        if (!it.key().endsWith(".png"))
            want << full(it.key());
    }
    // A file that was replaced is no longer watched, so ask again for those that are missing.
    const QStringList list = m_watcher.files() + m_watcher.directories();
    const QSet<QString> have(list.begin(), list.end());
    want.removeIf([&](const QString &p) { return have.contains(p); });
    if (!want.isEmpty())
        m_watcher.addPaths(want);
}
