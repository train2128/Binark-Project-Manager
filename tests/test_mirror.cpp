#include "application.h"
#include "canvas.h"
#include "handwriting.h"
#include "mirror.h"
#include "platform.h"
#include "workspace.h"

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QImage>
#include <QPainter>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUuid>

// Uses the shared folder the way an AI agent does: reading and editing files on the disk.
class TestMirror : public QObject {
    Q_OBJECT
    Workspace *w = Workspace::instance();
    Mirror *m = Mirror::instance();
    QString root, project;

    QString read(const QString &path)
    {
        QFile f(root + '/' + path);
        return f.open(QFile::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
    }
    void write(const QString &path, const QString &text)
    {
        QDir().mkpath(QFileInfo(root + '/' + path).path());
        QFile f(root + '/' + path);
        QVERIFY(f.open(QFile::WriteOnly));
        f.write(text.toUtf8());
    }
    void replace(const QString &path, const QString &from, const QString &to)
    {
        QString t = read(path);
        QVERIFY2(t.contains(from), qPrintable(path + " has no: " + from + "\n" + t));
        write(path, t.replace(from, to));
    }
    QVariantMap item(const QString &title)
    {
        for (const QVariant &v : w->list("items"))
            if (v.toMap()["title"] == title)
                return v.toMap();
        return {};
    }
    static constexpr auto Tasks = "Projects/Factory System/Tasks.md";

private slots:
    void initTestCase()
    {
        root = QDir::cleanPath(m->folder());
        QVERIFY(root.startsWith(qEnvironmentVariable("BINARK_HOME")));
        QCOMPARE(m->state(), "off"); // nothing is written before there is a database
        QCOMPARE(w->open(qEnvironmentVariable("BINARK_HOME") + "/m.db"), "");
        QCOMPARE(m->state(), "off"); // switched off in main(), until the records below are in
        QVERIFY(!QDir(root).exists());
        project = w->add("project", {{"name", "Factory System"}, {"status", "active"}, {"pathLinux", "~/Work/Factory"}, {"currentVersion", "v1"}});
        w->add("item", {{"project", project}, {"title", "Export to Excel"}, {"type", "request"}, {"state", "todo"}, {"priority", "high"}, {"details", "With\ntotals"}});
        w->add("item", {{"project", project}, {"title", "Fix timezone"}, {"type", "bug"}, {"state", "doing"}});
        w->add("note", {{"project", project}, {"title", "Deploy: steps?"}, {"body", "# One\n\n- two"}});
        w->add("capture", {{"text", "jump feels floaty\nsays a reviewer"}, {"type", "idea"}, {"device", "Surface"}});
        m->setEnabled(true);
        QCOMPARE(m->state(), "on");
    }
    void init() { m->run(); }
    void cleanup() // whatever happened, the files now say what the app says, and stay quiet
    {
        m->run();
        const auto before = w->revision();
        m->run();
        m->run();
        QCOMPARE(w->revision(), before);
    }
    void writesTheFiles()
    {
        QVERIFY(read(Tasks).contains("- [ ] Request: Export to Excel <!-- id:"));
        QVERIFY(read(Tasks).contains("priority:high -->\n  With\n  totals\n"));
        QVERIFY(read("Projects/Factory System/Notes/Deploy steps.md").contains("# One\n\n- two\n"));
        QVERIFY(read("Inbox.md").contains("- Idea: jump feels floaty <!-- id:"));
        QVERIFY(read("Overview.md").contains("| Factory System | active | 2 | 1 | v1 | Projects/Factory System/ |"));
        QVERIFY(read("AGENTS.md").contains("## Tasks"));
        QCOMPARE(read("CLAUDE.md"), "@AGENTS.md\n");
    }
    void addAndFinish()
    {
        replace(Tasks, "## To do\n", "## To do\n\n- [ ] Bug: New from an agent <!-- priority:high release:v2 -->\n  Why it matters\n- plain line\n");
        replace(Tasks, "- [ ] Bug: Fix timezone", "- [x] Bug: Fix timezone");
        m->run();
        QCOMPARE(w->count("items"), 4);
        const auto i = item("New from an agent");
        QCOMPARE(i["type"].toString(), "bug");
        QCOMPARE(i["priority"].toString(), "high");
        QCOMPARE(i["release"].toString(), "v2");
        QCOMPARE(i["details"].toString(), "Why it matters");
        QCOMPARE(i["state"].toString(), "todo");
        QCOMPARE(item("plain line")["type"].toString(), "task");
        QCOMPARE(item("Fix timezone")["state"].toString(), "done");
        QVERIFY(read(Tasks).contains("New from an agent <!-- id:")); // ids were added
        QVERIFY(read(Tasks).contains("## Done\n\n- [x] Bug: Fix timezone"));
    }
    void bothSidesEdited()
    {
        // The app changes one field while the agent changes another, in the same task.
        const QString id = item("Export to Excel")["id"].toString();
        w->update(id, {{"priority", "low"}});
        replace(Tasks, "Export to Excel", "Export to CSV");
        m->run();
        QCOMPARE(w->get(id)["title"].toString(), "Export to CSV");
        QCOMPARE(w->get(id)["priority"].toString(), "low");
        QCOMPARE(w->get(id)["details"].toString(), "With\ntotals");
    }
    void nothingIsLostByAccident()
    {
        const int items = w->count("items"), notes = w->count("notes");
        write(Tasks, "# Tasks\n\nSome words of mine.\n");
        QFile::remove(root + "/Projects/Factory System/Notes/Deploy steps.md");
        m->run();
        QCOMPARE(w->count("items"), items);
        QVERIFY(read(Tasks).contains("Export to CSV"));
        QVERIFY(!read("Projects/Factory System/Notes/Deploy steps.md").isEmpty());
        QCOMPARE(w->count("notes"), notes + 1); // the words became a note
        write(Tasks, "");
        m->run();
        QCOMPARE(w->count("items"), items);
        QDir(root + "/Projects/Factory System").removeRecursively();
        m->run();
        QCOMPARE(w->count("items"), items);
        QCOMPARE(w->count("projects"), 1);
        QVERIFY(read(Tasks).contains("Export to CSV"));
    }
    void deleteOnPurpose()
    {
        const int items = w->count("items");
        replace(Tasks, "- [ ] Task: plain line", "- [-] Task: plain line");
        m->run();
        QCOMPARE(w->count("items"), items - 1);
        QVERIFY(!read(Tasks).contains("plain line"));
    }
    void notes()
    {
        const QString dir = "Projects/Factory System/";
        write(dir + "Notes/Plan v3.md", "Step one\r\nStep two\r\n");
        write(dir + "ROADMAP.md", "# The roadmap\n\nLater");
        m->run();
        QString id;
        for (const QVariant &v : w->list("notes")) {
            if (v.toMap()["title"] == "Plan v3")
                id = v.toMap()["id"].toString();
        }
        QCOMPARE(w->get(id)["body"].toString(), "Step one\nStep two");
        QVERIFY(read(dir + "Notes/The roadmap.md").contains("Later"));
        QVERIFY(!QFile::exists(root + '/' + dir + "ROADMAP.md"));
        // Renaming the file renames the note.
        QVERIFY(QFile::rename(root + '/' + dir + "Notes/Plan v3.md", root + '/' + dir + "Notes/Plan v4.md"));
        m->run();
        QCOMPARE(w->get(id)["title"].toString(), "Plan v4");
        QCOMPARE(w->get(id)["body"].toString(), "Step one\nStep two");
        // Copying it makes another one.
        const int notes = w->count("notes");
        QVERIFY(QFile::copy(root + '/' + dir + "Notes/Plan v4.md", root + '/' + dir + "Notes/Copy.md"));
        m->run();
        QCOMPARE(w->count("notes"), notes + 1);
        QVERIFY(read(dir + "Notes/Copy.md").contains("title: Copy"));
        replace(dir + "Notes/Plan v4.md", "title: Plan v4", "title: Plan v4\ndelete: yes");
        m->run();
        QVERIFY(w->get(id).isEmpty());
        QCOMPARE(w->count("notes"), notes);
    }
    void newProject()
    {
        write("Projects/Robot arm/Tasks.md", "- [ ] Order motors\n- [x] Draw it\n");
        QDir().mkpath(root + "/Projects/Empty");
        m->run();
        QCOMPARE(w->count("projects"), 2);
        const auto p = w->list("projects", {{"name", "Robot arm"}})[0].toMap();
        QCOMPARE(p["status"].toString(), "idea");
        QCOMPARE(w->count("openItems", {{"project", p["id"]}}), 1);
        QCOMPARE(w->count("doneItems", {{"project", p["id"]}}), 1);
        replace("Projects/Robot arm/Project.md", "status: idea", "status: active");
        replace("Projects/Robot arm/Project.md", "next_version: ", "next_version: v0.1");
        m->run();
        QCOMPARE(w->get(p["id"].toString())["status"].toString(), "active");
        QCOMPARE(w->get(p["id"].toString())["nextVersion"].toString(), "v0.1");
        // Renaming its folder renames the project; archiving it in the app moves the folder.
        QVERIFY(QDir().rename(root + "/Projects/Robot arm", root + "/Projects/Robot hand"));
        m->run();
        QCOMPARE(w->get(p["id"].toString())["name"].toString(), "Robot hand");
        QCOMPARE(w->count("items", {{"project", p["id"]}}), 2);
        w->update(p["id"].toString(), {{"status", "archived"}});
        m->run();
        QVERIFY(read("Archive/Robot hand/Tasks.md").contains("Order motors"));
        QVERIFY(!QDir(root + "/Projects/Robot hand").exists());
        w->update(p["id"].toString(), {{"status", "active"}});
    }
    void linesMoveBetweenFiles()
    {
        // From the inbox to a project: it stops being a capture.
        const QString line = read("Inbox.md").section('\n', 4, 4);
        QVERIFY2(line.startsWith("- Idea: jump"), qPrintable(line));
        replace(Tasks, "## To do\n", "## To do\n" + line + '\n');
        m->run();
        QCOMPARE(w->count("captures"), 0);
        QCOMPARE(item("jump feels floaty")["type"].toString(), "upgrade");
        QCOMPARE(item("jump feels floaty")["project"].toString(), project);
        // To another project: the same task.
        const auto was = item("Export to CSV");
        const QString other = read(Tasks);
        QString moved;
        for (const QString &l : other.split('\n'))
            if (l.contains("Export to CSV"))
                moved = l;
        replace("Projects/Robot hand/Tasks.md", "## To do\n", "## To do\n" + moved + '\n');
        m->run();
        QCOMPARE(item("Export to CSV")["id"], was["id"]);
        QVERIFY(item("Export to CSV")["project"] != was["project"]);
        QVERIFY(!read(Tasks).contains("Export to CSV"));
    }
    void inboxSessionsAndMeetings()
    {
        write("Inbox.md", read("Inbox.md") + "- Bug: printer jams\n- @factory request: PDF export\n");
        const QString sid = "9a4f7e10-62cb-4d35-8f01-b7d3c5e2a846";
        write("Projects/Factory System/Sessions.md", "- Printer work — `claude --resume " + sid + "`\n");
        write("Projects/Factory System/Meetings.md", "## 2026-12-19 — Demo\n\nWent well\n");
        m->run();
        QCOMPARE(w->count("captures"), 1);
        QCOMPARE(item("PDF export")["project"].toString(), project);
        QCOMPARE(w->list("sessions")[0].toMap()["label"].toString(), "Printer work");
        QCOMPARE(w->list("sessions")[0].toMap()["device"].toString(), Platform::instance()->deviceName());
        QCOMPARE(w->list("meetings")[0].toMap()["notes"].toString(), "Went well");
    }
    void changesAreNoticed()
    {
        QSignalSpy said(m, &Mirror::imported);
        replace(Tasks, "PDF export", "PDF report");
        QTRY_VERIFY_WITH_TIMEOUT(!item("PDF report").isEmpty(), 4000);
        QCOMPARE(said.size(), 1);
        w->update(item("PDF report")["id"].toString(), {{"title", "PDF again"}});
        QTRY_VERIFY_WITH_TIMEOUT(read(Tasks).contains("PDF again"), 4000);
        QTest::qWait(1200);
        QCOMPARE(said.size(), 1); // our own writing is not news
    }
    void slowlyMadeProject()
    {
        QDir().mkpath(root + "/Projects/Slow/Notes");
        QTest::qWait(1500); // noticed while it is still empty
        write("Projects/Slow/Notes/Idea.md", "text");
        QTRY_COMPARE_WITH_TIMEOUT(w->count("projects", {{"name", "Slow"}}), 1, 4000);
        w->remove(w->list("projects", {{"name", "Slow"}})[0].toMap()["id"].toString());
        m->run();
        QVERIFY(!QDir(root + "/Projects/Slow").exists());
    }
    void ownInstructionsStay()
    {
        write("AGENTS.md", "Mine");
        m->run();
        m->run();
        QCOMPARE(read("AGENTS.md"), "Mine");
        write("keep.txt", "x");
    }
    void editsWhileClosed()
    {
        w->close();
        QCOMPARE(m->state(), "off");
        replace(Tasks, "PDF again", "PDF offline");
        QVERIFY(w->store()->open(qEnvironmentVariable("BINARK_HOME") + "/m.db"));
        w->update(item("PDF again")["id"].toString(), {{"priority", "high"}}); // another field, changed in the database
        emit w->openChanged();
        QCOMPARE(m->state(), "on");
        QCOMPARE(item("PDF offline")["priority"].toString(), "high");
    }
    void reinstalled()
    {
        // The same records in a fresh database: nothing may be doubled, and old text is kept aside.
        w->store()->forgetFiles();
        const int items = w->count("items"), notes = w->count("notes"), projects = w->count("projects");
        replace(Tasks, "PDF offline", "PDF older text");
        m->setEnabled(false);
        m->setEnabled(true);
        QCOMPARE(w->count("items"), items);
        QCOMPARE(w->count("notes"), notes);
        QCOMPARE(w->count("projects"), projects);
        QVERIFY(read(Tasks).contains("PDF offline"));
        QCOMPARE(QDir(root + "/.old").entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 1);
    }
    void deletedProject()
    {
        const auto add = [&](const char *kind, QVariantMap f) { return w->add(kind, f); };
        const int items = w->count("items"), notes = w->count("notes"), links = w->count("links");
        const QString gone = add("project", {{"name", "Short lived"}, {"status", "active"}, {"summary", "secret plan"}});
        const QString task = add("item", {{"project", gone}, {"title", "Secret task"}, {"type", "task"}, {"state", "todo"}});
        add("note", {{"project", gone}, {"title", "Secret note"}, {"body", "text"}});
        add("link", {{"a", gone}, {"b", project}, {"note", "secret link"}});
        m->run();
        const QString dir = "Projects/Short lived", tasks = dir + "/Tasks.md";
        QVERIFY(read(tasks).contains("Secret task"));
        const QVariantMap erased = w->eraseProject(gone);
        QCOMPARE(erased.size(), 4);
        // An edit that comes too late does not keep the files.
        replace(tasks, "Secret task", "Edited too late");
        m->run();
        QVERIFY(!QDir(root + '/' + dir).exists());
        QCOMPARE(w->count("projects", {{"name", "Short lived"}}), 0);
        QCOMPARE(w->count("items"), items);
        QCOMPARE(w->count("notes"), notes);
        QCOMPARE(w->count("links"), links);
        // Nothing of the text is left in what is stored.
        for (const QString &id : erased.keys()) {
            const Record &r = w->store()->records()[id];
            const QByteArray stored = QJsonDocument(r.data).toJson() + QJsonDocument(r.stamps).toJson();
            QVERIFY2(!stored.toLower().contains("secret") && !stored.contains("Short"), stored.constData());
        }
        // A task that still names it, from an old file: not shown anywhere.
        add("item", {{"project", gone}, {"title", "Late task"}, {"state", "todo"}});
        QCOMPARE(w->count("items"), items);
        QVERIFY(w->search("Late task").isEmpty());
        w->restoreProject(erased);
        m->run();
        QCOMPARE(w->get(task)["title"].toString(), "Secret task");
        QCOMPARE(w->get(gone)["summary"].toString(), "secret plan");
        QCOMPARE(w->count("links"), links + 1);
        QVERIFY(read(tasks).contains("Secret task") && read(tasks).contains("Late task"));
        w->eraseProject(gone);
        m->run();
        QVERIFY(!QDir(root + '/' + dir).exists());
    }
    void canvasForAgents()
    {
        const QString page = "Projects/Factory System/Canvas.md", picture = "Projects/Factory System/Canvas.png";
        write(page, "- zone 0,0 400x300: Login\n- rectangle 40,60 200x48 blue\n- text 50,70: Email\nand a question\n");
        m->run();
        const auto strokes = [&] { return w->list("strokes", {{"project", project}}); };
        QCOMPARE(strokes().size(), 3);
        QVERIFY2(read(page).contains("  - text 50,70 size:24: Email <!-- id:"), qPrintable(read(page)));
        QVERIFY(w->count("notes", {{"title", "Added to Canvas.md"}}) == 1); // what it could not draw
        m->run();
        QCOMPARE(strokes().size(), 3);
        // Pictures of all of it and of the zone.
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(root + '/' + picture), 10000);
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(root + "/Projects/Factory System/Canvas/Login.png"), 10000);
        const QImage image(root + '/' + picture);
        QVERIFY(image.width() > 400 && image.height() > 300);
        // Changed, recoloured and deleted by the agent.
        replace(page, "size:24: Email", "size:30 red: E-mail");
        replace(page, "- rectangle", "- [-] rectangle");
        replace(page, "zone 0,0 400x300: Login", "zone 0,0 500x300: Sign in");
        m->run();
        QCOMPARE(strokes().size(), 2);
        QVERIFY(read(page).contains("zone 0,0 500x300: Sign in"));
        QVERIFY(read(page).contains("size:30 red: E-mail"));
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(root + "/Projects/Factory System/Canvas/Sign in.png"), 10000);
        QVERIFY(!QFile::exists(root + "/Projects/Factory System/Canvas/Login.png"));
        // The example that agents are given can be drawn as it is.
        const QString example = Markdown::guide().section("- zone 0,0", 1).section("```", 0, 0);
        const int notes = w->count("notes"), had = int(strokes().size());
        write(page, read(page) + "\n- zone 0,0" + example);
        m->run();
        QCOMPARE(strokes().size(), had + 10);
        QCOMPARE(w->count("notes"), notes);
        if (const QString to = qEnvironmentVariable("BINARK_SHOW"); !to.isEmpty()) {
            QTest::qWait(3000);
            QFile::remove(to + "/agent.png");
            QFile::copy(root + '/' + picture, to + "/agent.png");
            QFile::remove(to + "/agent.md");
            QFile::copy(root + '/' + page, to + "/agent.md");
        }
        // Nothing left: no files left.
        for (const QVariant &s : strokes())
            w->remove(s.toMap()["id"].toString());
        m->run();
        QVERIFY(!QFile::exists(root + '/' + page) && !QFile::exists(root + '/' + picture));
        QVERIFY(!QFile::exists(root + "/Projects/Factory System/Canvas"));
    }
    void canvasByHand()
    {
        SketchCanvas c;
        c.setSize({800, 600});
        c.setProject(project);
        const auto strokes = [&] { return w->list("strokes", {{"project", project}}); };
        const auto drag = [&](QPointF from, QPointF to, const QString &action) {
            c.begin(from, -1, action);
            for (int i = 1; i <= 20; ++i)
                c.move(from + (to - from) * i / 20, -1);
            c.end();
        };
        // The eraser through the middle of a line leaves both ends, and one step of undo mends it.
        drag({100, 100}, {300, 100}, "draw");
        QCOMPARE(strokes().size(), 1);
        const QVariant whole = strokes().first().toMap()["points"];
        drag({200, 60}, {200, 140}, "erase");
        QCOMPARE(strokes().size(), 2);
        c.undo();
        QCOMPARE(strokes().size(), 1);
        QCOMPARE(strokes().first().toMap()["points"], whole);
        c.redo();
        QCOMPARE(strokes().size(), 2);
        drag({90, 100}, {310, 100}, "erase");
        QCOMPARE(strokes().size(), 0);
        // Text keeps the letters the eraser did not go over, and is gone once all of them are.
        c.setProperty("size", 3);
        c.setProperty("font", "Noto Sans");
        c.setProperty("grid", QColor(Qt::white));
        c.setProperty("gridMajor", QColor(Qt::white));
        c.setText({}, {100, 200}, "HHHHHHHH");
        const QString text = strokes().first().toMap()["id"].toString();
        const auto dark = [&](const QRect &area) {
            QImage image(800, 600, QImage::Format_ARGB32_Premultiplied);
            QPainter p(&image);
            c.paint(&p);
            p.end();
            if (const QString to = qEnvironmentVariable("BINARK_SHOW"); !to.isEmpty())
                image.save(to + "/erased.png"); // to look at it
            int n = 0;
            for (int y = area.top(); y <= area.bottom(); ++y)
                for (int x = area.left(); x <= area.right(); ++x)
                    n += qGray(image.pixel(x, y)) < 100;
            return n;
        };
        const int before = dark({100, 200, 60, 60}), right = dark({170, 200, 80, 60});
        QVERIFY(before > 50 && right > 50);
        drag({130, 190}, {130, 270}, "erase");
        QCOMPARE(strokes().size(), 1);
        const int after = dark({100, 200, 60, 60});
        QVERIFY2(after < before && after > 0, qPrintable(QString("%1 %2").arg(before).arg(after)));
        QCOMPARE(dark({122, 200, 16, 60}), 0);
        QCOMPARE(dark({170, 200, 80, 60}), right);
        for (int y = 200; y < 270; y += 12)
            drag({80, qreal(y)}, {500, qreal(y)}, "erase");
        QCOMPARE(strokes().size(), 0);
        QVERIFY(w->store()->find(text) == nullptr || w->store()->find(text)->deleted());
        // A zone is drawn, and takes what is in it along when it is dragged by its name.
        c.setTool("pen");
        drag({250, 250}, {300, 250}, "draw");
        c.setTool("zone");
        QSignalSpy named(&c, &SketchCanvas::rename);
        drag({200, 200}, {400, 350}, "draw");
        QCOMPARE(named.count(), 1);
        const QString zone = named.first().first().toString();
        c.setText(zone, {}, "Home");
        QCOMPARE(c.property("zones").toList().first().toMap()["title"].toString(), "Home");
        const QVariantMap name = c.textOf(zone);
        const QPointF grab(name["x"].toDouble() + 5, name["y"].toDouble() + 8);
        drag(grab, grab + QPointF(100, 50), "draw");
        QCOMPARE(c.textOf(zone)["x"].toDouble(), name["x"].toDouble() + 100);
        QVERIFY(strokes().first().toMap()["points"].toString().startsWith("350.0 300.0"));
        c.undo();
        QVERIFY(strokes().first().toMap()["points"].toString().startsWith("250.0 250.0"));
        drag({380, 330}, {380, 330}, "erase"); // the eraser leaves zones alone
        QCOMPARE(strokes().size(), 2);
        c.fit();
        for (const QVariant &s : strokes())
            w->remove(s.toMap()["id"].toString());
    }
    void erasedWords()
    {
        SketchCanvas c;
        c.setSize({800, 600});
        c.setProperty("font", "Noto Sans");
        c.setProject(project);
        const Sketch::Look look = Sketch::paper();
        const auto words = [&](const QString &text) {
            Strokes::Stroke s;
            s.tool = "text";
            s.text = text;
            s.fontSize = 100;
            s.points = {{0, 0, -1}};
            s.bounds = Sketch::measure(s, look.font);
            return s;
        };
        Strokes::Stroke s = words("SAY BOM TMI\nhi");
        QCOMPARE(Sketch::readable(s, look), "");
        const QFontMetricsF fm(Sketch::font(look.font));
        const auto across = [&](const QString &before, const QString &over, qreal y) {
            const qreal x = fm.horizontalAdvance(before);
            return Strokes::Trail{0.6f, {{(x + 65) / 100, y}, {(x + fm.horizontalAdvance(over) - 65) / 100, y}}};
        };
        s.erased = {across("SAY ", "BOM TM", 0.7)};
        QCOMPARE(Sketch::readable(s, look), "SAY I\nhi");
        s.erased = {Strokes::Trail{0.02f, {{0.3, 0.7}}}}; // a scratch
        QCOMPARE(Sketch::readable(s, look), "");
        // Whole letters have no crumbs, not even the dots.
        s = words("i. j:");
        QVERIFY(Sketch::crumbs(s, look).isEmpty());
        // All of an H but the foot of its left leg: that goes, and what is next to it does not.
        s = words("H.");
        s.erased = {Strokes::Trail{0.36f, {{0.1, 0.6}, {0.6, 0.6}}}, Strokes::Trail{0.12f, {{0.6, 0.98}, {0.62, 1.0}}}};
        QVERIFY(Sketch::inkLeft(s, look));
        const QList<Strokes::Trail> crumbs = Sketch::crumbs(s, look);
        QCOMPARE(crumbs.size(), 1);
        s.erased += crumbs;
        QVERIFY(Sketch::crumbs(s, look).isEmpty());
        QCOMPARE(Sketch::readable(s, look), ".");
        // In the file.
        c.setProperty("size", 3);
        c.setText({}, {100, 200}, "HELLO YOU");
        const QVariantMap at = c.textOf(w->list("strokes", {{"project", project}}).first().toMap()["id"].toString());
        const double size = at["pixelSize"].toDouble(), x = at["x"].toDouble() + size / 100 * fm.horizontalAdvance("HELLO ");
        for (double y = at["y"].toDouble(); y < at["y"].toDouble() + 1.4 * size; y += 6) {
            c.begin({x + 9, y}, -1, "erase");
            c.move({x + 5 * size, y}, -1);
            c.end();
        }
        m->run();
        const QString page = read("Projects/Factory System/Canvas.md");
        QVERIFY2(page.contains(" erased: HELLO <!--"), qPrintable(page));
        for (const QVariant &v : w->list("strokes", {{"project", project}}))
            w->remove(v.toMap()["id"].toString());
    }
    void writingKeepsItsSize()
    {
        if (!Handwriting::available())
            QSKIP("No handwriting recognizer here");
        SketchCanvas c;
        c.setSize({800, 600});
        c.setProperty("font", "Noto Sans");
        c.setProject(project);
        c.setTool("write");
        for (const qreal scale : {0.5, 2.0}) { // small and large
            const QPointF at(100, 100);
            const auto write = [&](const QList<QPointF> &points) {
                c.begin(at + points.first() * scale, -1, "draw");
                for (const QPointF &p : points)
                    c.move(at + p * scale, -1);
                c.end();
            };
            QList<QPointF> h;
            for (int y = 0; y <= 40; y += 4) h << QPointF(0, y);
            for (int y = 40; y >= 22; y -= 4) h << QPointF(0, y);
            for (int a = 0; a <= 10; ++a) h << QPointF(7 - 7 * std::cos(a * 0.314), 22 - 6 * std::sin(a * 0.314));
            for (int y = 22; y <= 40; y += 4) h << QPointF(14, y);
            write(h);
            QList<QPointF> i;
            for (int y = 22; y <= 40; y += 4) i << QPointF(24, y);
            write(i);
            write({{24, 13}, {24, 16}});
            c.readNow();
            const auto texts = [&] { return w->list("strokes", {{"project", project}, {"tool", "text"}}); };
            QTRY_COMPARE_WITH_TIMEOUT(texts().size(), 1, 10000);
            const QVariantMap t = texts().first().toMap();
            QCOMPARE(t["text"].toString().toLower(), "hi");
            // An h of 40 high is a letter size of about 40 / 0.76 in this font.
            const double size = t["fontSize"].toDouble() * c.zoom(); // on the screen, as it was written
            QVERIFY2(size > 40 * scale && size < 60 * scale, qPrintable(QString("%1 at %2").arg(size).arg(scale)));
            w->remove(t["id"].toString());
        }
    }
    void smartPenDraws()
    {
        SketchCanvas c;
        c.setSize({800, 600});
        c.setProperty("font", "Noto Sans");
        c.setProject(project);
        c.setTool("smart");
        const auto draw = [&](const QList<QPointF> &points) {
            c.begin(points.first(), 0.5, "draw");
            for (qsizetype i = 1; i < points.size(); ++i)
                for (int k = 1; k <= 12; ++k)
                    c.move(points[i - 1] + (points[i] - points[i - 1]) * k / 12, 0.5);
            c.end();
        };
        const auto shapes = [&] {
            QStringList out;
            for (const QVariant &v : w->list("strokes", {{"project", project}}))
                out << v.toMap()["shape"].toString() + v.toMap()["text"].toString().toLower();
            out.sort();
            return out;
        };
        draw({{100, 100}, {300, 102}, {301, 200}, {99, 201}, {101, 103}});
        QCOMPARE(shapes(), QStringList{"rectangle"}); // at once
        draw({{100, 400}, {400, 403}});
        if (Handwriting::available()) {
            draw({{150, 120}, {150, 160}, {150, 142}, {157, 137}, {164, 142}, {164, 160}}); // hi
            draw({{174, 142}, {174, 160}});
            draw({{174, 133}, {174, 135}});
            c.readNow();
            QTRY_COMPARE_WITH_TIMEOUT(shapes(), (QStringList{"hi", "line", "rectangle"}), 10000);
        } else {
            QCOMPARE(shapes(), (QStringList{"line", "rectangle"}));
        }
        c.setTool("shapes");
        c.setProperty("shape", "ellipse");
        draw({{500, 100}, {600, 200}});
        QVERIFY(shapes().contains("ellipse"));
        draw({{500, 300}, {501, 300}}); // a tap
        QVERIFY(!shapes().contains(""));
        for (const QVariant &v : w->list("strokes", {{"project", project}}))
            w->remove(v.toMap()["id"].toString());
    }
    void linesOfWriting()
    {
        const auto word = [](qreal x, qreal y) { return QList<QPointF>{{x, y}, {x + 30, y + 20}}; };
        const Handwriting::Ink ink{word(0, 0), word(40, 2), {{0, 25}, {70, 26}}, word(5, 40), word(50, 38)};
        const auto lines = Handwriting::lines(ink);
        QCOMPARE(lines.size(), 2);
        QCOMPARE(lines[0].size(), 3); // two words and the line under them
    }
    void otherFolders()
    {
        QTemporaryDir full, empty;
        QFile f(full.filePath("x"));
        QVERIFY(f.open(QFile::WriteOnly));
        QVERIFY(!m->moveTo(full.path()).isEmpty());
        QCOMPARE(m->moveTo(empty.path()), "");
        QCOMPARE(m->state(), "on");
        QVERIFY(QFile::exists(empty.filePath("Overview.md")));
        QVERIFY(!QFile::exists(root + "/Overview.md"));
        QVERIFY(QFile::exists(root + "/keep.txt")); // not ours, so it stays
        QVERIFY(m->prompt(project).contains("Factory System"));
        root = empty.path();
        // Somebody else's folder is never touched.
        write(".binark", "eve@http://other\n");
        m->setEnabled(false);
        m->setEnabled(true);
        QCOMPARE(m->state(), "error");
        QVERIFY(!m->status().isEmpty());
        w->close();
    }
    void manyRecords()
    {
        QTemporaryDir dir;
        QVERIFY(w->store()->open(dir.filePath("big.db")));
        QList<Record> list;
        Clock clock("t");
        const QString stamp = clock.next();
        const auto add = [&](const QString &kind, const QJsonObject &o) {
            Record r;
            r.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
            r.kind = kind;
            for (auto it = o.begin(); it != o.end(); ++it)
                r.set(it.key(), it.value(), stamp);
            list.append(r);
            return r.id;
        };
        for (int p = 0; p < 60; ++p) {
            const QString id = add("project", {{"name", QString("Project %1").arg(p)}, {"status", "active"}});
            for (int i = 0; i < 100; ++i)
                add("item", {{"project", id}, {"title", QString("Item %1").arg(i)}, {"state", i % 3 ? "todo" : "done"}, {"type", "task"}});
        }
        w->store()->addRecords(list);
        // Six thousand records: one change, then everything a full board asks, must stay quick.
        QElapsedTimer t;
        t.start();
        w->update(list[1].id, {{"title", "Changed"}});
        for (int i = 0; i < 420; ++i)
            w->count("openItems", {{"project", list[0].id}, {"type", "task"}});
        qInfo("6000 records, one change and 420 counts: %lld ms", t.elapsed());
        QVERIFY(t.elapsed() < 1500);
        QTemporaryDir empty;
        m->setEnabled(false);
        QCOMPARE(m->moveTo(empty.path()), "");
        m->setEnabled(true);
        t.restart();
        emit w->openChanged();
        qInfo("writing the folder the first time: %lld ms", t.restart());
        QCOMPARE(m->state(), "on");
        m->run();
        qInfo("looking again without changes: %lld ms", t.elapsed());
        QVERIFY(t.elapsed() < 1500);
        w->close();
    }
};

int main(int argc, char **argv)
{
    QTemporaryDir home;
    qputenv("BINARK_HOME", home.path().toUtf8());
    QApplication app(argc, argv);
    Application::prepare(); // the fonts
    Platform::instance()->settings()->setValue("mirror", false);
    TestMirror t;
    return QTest::qExec(&t, argc, argv);
}
#include "test_mirror.moc"
