#include "application.h"
#include "platform.h"
#include "workspace.h"

#include <QApplication>
#include <QClipboard>
#include <QPointingDevice>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

// Opens the real interface with sample data, uses it with a simulated mouse and keyboard, and
// saves pictures to $BINARK_SHOTS if that is set.
class TestUi : public QObject {
    Q_OBJECT
    QQmlApplicationEngine engine;
    QQuickWindow *win = nullptr, *mainWindow = nullptr;
    QHash<QString, QString> id;
    static inline QStringList warnings;

    static void log(QtMsgType type, const QMessageLogContext &, const QString &m)
    {
        fprintf(stderr, "%s\n", qPrintable(m));
        if (type != QtDebugMsg && type != QtInfoMsg && m.contains(".qml"))
            warnings << m;
    }
    void shot(const QString &name)
    {
        QTest::qWait(350);
        const QString dir = qEnvironmentVariable("BINARK_SHOTS");
        if (!dir.isEmpty())
            win->grabWindow().save(dir + '/' + name + ".png");
    }
    QObject *ui() { return engine.singletonInstance<QObject *>("Binark", "Ui"); }
    void go(const char *page)
    {
        ui()->setProperty("page", page);
        QTest::qWait(400); // the page change is animated
    }
    QQuickItem *named(const char *name, QQuickItem *from = nullptr)
    {
        if (!from)
            from = win->contentItem();
        if (!from->isVisible())
            return nullptr;
        if (from->objectName() == name)
            return from;
        for (QQuickItem *c : from->childItems()) {
            if (QQuickItem *f = named(name, c))
                return f;
        }
        return nullptr;
    }
    QPoint mid(const char *name)
    {
        QQuickItem *i = named(name);
        return i ? i->mapToScene(QPointF(i->width() / 2, i->height() / 2)).toPoint() : QPoint();
    }
    void press(const char *name)
    {
        const QPoint p = mid(name);
        QVERIFY2(!p.isNull(), name);
        QTest::mouseClick(win, Qt::LeftButton, {}, p);
        QTest::qWait(60);
    }
    QString page() { return ui()->property("page").toString(); }
    static QString copied() { return QGuiApplication::clipboard()->text(); }
    void dialog(const QString &name, const QVariantMap &args = {})
    {
        QMetaObject::invokeMethod(win, "openDialog", Q_ARG(QVariant, name), Q_ARG(QVariant, args));
    }
    // Finds the item showing this text, so tests click what a person would.
    QQuickItem *text(const QString &t, QQuickItem *from = nullptr)
    {
        if (!from)
            from = win->contentItem();
        if (!from->isVisible() || from->opacity() < 0.1)
            return nullptr;
        if (from->property("text").toString() == t && from->width() > 0)
            return from;
        for (QQuickItem *c : from->childItems()) {
            if (QQuickItem *f = text(t, c))
                return f;
        }
        return nullptr;
    }
    QPoint at(const QString &t)
    {
        QQuickItem *i = text(t);
        return i ? i->mapToScene(QPointF(qMin(i->width() / 2, 40.0), i->height() / 2)).toPoint() : QPoint();
    }
    void click(const QString &t)
    {
        const QPoint p = at(t);
        QVERIFY2(!p.isNull(), qPrintable("not on screen: " + t));
        QTest::mouseClick(win, Qt::LeftButton, {}, p);
        QTest::qWait(60);
    }
    void drag(QPoint from, QPoint to)
    {
        QTest::mousePress(win, Qt::LeftButton, {}, from);
        for (int i = 1; i <= 10; ++i)
            QTest::mouseMove(win, from + (to - from) * i / 10, 10);
        QTest::qWait(200);
    }
    void type(const QString &s)
    {
        for (const QChar c : s)
            QTest::keyClick(win, c.toLatin1());
    }

private slots:
    void initTestCase()
    {
        qInstallMessageHandler(log);
        QCOMPARE(Application::load(engine), "");
        QVERIFY(!engine.rootObjects().isEmpty());
        mainWindow = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        win = mainWindow;
        QVERIFY(QTest::qWaitForWindowExposed(win));
        QTest::qWait(200);
    }
    void emptyBoard()
    {
        // No sign-in: the board is the first thing there is.
        auto *w = Workspace::instance();
        QVERIFY(w->store()->isOpen());
        QVERIFY(mainWindow->isVisible());
        QTRY_VERIFY(text("Start with your first project"));
        shot("02_empty");
        press("newProject");
        QTest::qWait(250);
        type("Dotfile Sync");
        shot("03_new_project");
        QTest::keyClick(win, Qt::Key_Return);
        QTRY_COMPARE(w->count("projects"), 1);
        QTest::qWait(300);
    }
    void sampleData()
    {
        auto *w = Workspace::instance();
        const auto project = [&](const QString &key, const QVariantMap &m) { id[key] = w->add("project", m); };
        project("register", {{"name", "Shop Register"}, {"status", "active"}, {"summary", "Sales & financial tracking"},
                             {"pathLinux", "~/Work/Dev/Shop/Register"}, {"pathWindows", "D:\\Dev\\Shop\\Register"}});
        project("ticketing", {{"name", "Repair Ticketing"}, {"status", "active"}, {"summary", "Repair tickets → open sales"},
                              {"pathLinux", "~/Work/Dev/Shop/Ticketing"}, {"pathWindows", "D:\\Dev\\Shop\\Ticketing"}});
        project("factory", {{"name", "Factory System"}, {"status", "active"}, {"summary", "Client · release every 2–3 weeks"}, {"currentVersion", "v2.13"},
                            {"nextVersion", "v2.14"}, {"repo", "https://github.com/train2128/factory-system"},
                            {"pathLinux", "~/Work/Dev/Clients/Factory"}, {"pathWindows", "D:\\Dev\\Clients\\Factory"}});
        project("game", {{"name", "itch.io Game"}, {"status", "waiting"}, {"summary", "Released · collecting reviews"}});
        project("watch", {{"name", "Parts Price Watcher"}, {"status", "idea"}, {"summary", "Personal idea · for the shop"}});
        project("old", {{"name", "Old Portfolio Site"}, {"status", "archived"}});
        const char *titles[][4] = {{"request", "todo", "Export production log to Excel", "high"}, {"upgrade", "todo", "Move line configuration into a DB table", "low"},
                                   {"bug", "doing", "Shift report totals off by one day (timezone)", "high"}, {"task", "doing", "Build + changelog for v2.14", "normal"},
                                   {"bug", "testing", "Operator login slow on old terminals", "normal"}, {"task", "done", "Prepare demo data", "normal"}};
        for (const auto &t : titles)
            w->add("item", {{"project", id["factory"]}, {"type", t[0]}, {"state", t[1]}, {"title", t[2]}, {"priority", t[3]}, {"release", "v2.14"}});
        for (int i = 0; i < 4; ++i)
            w->add("item", {{"project", id["register"]}, {"type", i ? "task" : "bug"}, {"state", i > 2 ? "done" : "todo"}, {"title", QString("Item %1").arg(i)}});
        w->add("link", {{"a", id["register"]}, {"b", id["ticketing"]}, {"note", "Finished ticket → opens a pending sale"}, {"twoWay", true}});
        w->add("link", {{"a", id["watch"]}, {"b", id["ticketing"]}, {"note", "Part prices"}, {"twoWay", false}});
        id["session"] = w->add("session", {{"project", id["factory"]}, {"label", "v2.14 timezone bug"}, {"sessionId", "e0d4a7c3-5d27-4b1f-9c6e-1a2b3c4d5d27"},
                          {"device", Platform::instance()->deviceName()}, {"usedAt", "2026-12-18T09:00:00Z"}});
        w->add("session", {{"project", id["ticketing"]}, {"label", "Ticket → Sale handoff"}, {"sessionId", "7c1e4b2a"}, {"device", "Surface"}, {"usedAt", "2026-12-17T09:00:00Z"}});
        w->add("note", {{"project", id["factory"]}, {"title", "Deploy steps"}, {"body", "# Deploy\n\n- Stop the **service**\n- Copy the build\n\n```\nsystemctl restart factory\n```\n\nSee [docs](https://example.com)."}});
        w->add("meeting", {{"project", id["factory"]}, {"date", "2026-12-12"}, {"summary", "2 bugs · 2 requests · demo ok"}, {"notes", "They want the shift report as PDF too."}});
        w->add("meeting", {{"project", id["factory"]}, {"date", "2027-01-06"}, {"summary", "Release review"}});
        w->capture("bug: barcode scanner drops the last digit");
        w->capture("idea: reviewer says the jump feels floaty");
        QTRY_VERIFY(text("Factory System"));
        shot("04_board");
    }
    void dragCardToAnotherColumn()
    {
        drag(at("Parts Price Watcher"), at("itch.io Game") + QPoint(20, -10));
        shot("05_dragging");
        QTest::mouseRelease(win, Qt::LeftButton, {}, at("itch.io Game") + QPoint(20, -10));
        QTRY_COMPARE(Workspace::instance()->get(id["watch"])["status"].toString(), "waiting");
        QTest::qWait(400);
        shot("06_dropped");
        click("Undo");
        QTRY_COMPARE(Workspace::instance()->get(id["watch"])["status"].toString(), "idea");
        QTest::qWait(300);
    }
    void dragReorders()
    {
        const auto order = [&](const char *k) { return Workspace::instance()->get(id[k])["order"].toDouble(); };
        QVERIFY(order("register") < order("factory"));
        const QPoint to = at("Shop Register") - QPoint(0, 20);
        drag(at("Factory System"), to);
        QTest::mouseRelease(win, Qt::LeftButton, {}, to);
        QTRY_VERIFY(order("factory") < order("register"));
        QCOMPARE(Workspace::instance()->get(id["factory"])["status"].toString(), "active");
        QTest::qWait(400);
    }
    void holdMovesClickOpens()
    {
        // Held, then let go on the same spot: it was picked up, so it must not open.
        const QPoint p = at("Shop Register");
        QTest::mousePress(win, Qt::LeftButton, {}, p);
        QTest::qWait(350);
        shot("07_held");
        QTest::mouseRelease(win, Qt::LeftButton, {}, p);
        QTest::qWait(500);
        QCOMPARE(page(), "board");
        // A short move that ends on the same card must not open it either.
        drag(p, p + QPoint(12, 4));
        QTest::mouseRelease(win, Qt::LeftButton, {}, p + QPoint(12, 4));
        QTest::qWait(500);
        QCOMPARE(page(), "board");
        click("Shop Register");
        QCOMPARE(page(), "project");
        go("board");
    }
    void copyFromCard()
    {
        click("Copy"); // the first card's
        QVERIFY2(copied().contains("claude --resume "), qPrintable(copied()));
        QVERIFY(text("Copied"));
        QCOMPARE(page(), "board");
    }
    void archive()
    {
        QVERIFY(!text("Old Portfolio Site")); // archived projects are not on the board
        QVERIFY(text("Archive  1"));
        const QPoint to = mid("archive");
        drag(at("itch.io Game"), to);
        shot("08_over_archive");
        QTest::mouseRelease(win, Qt::LeftButton, {}, to);
        QTRY_COMPARE(Workspace::instance()->get(id["game"])["status"].toString(), "archived");
        QVERIFY(text("Archive  2"));
        QTest::qWait(300);
        press("archive");
        QTest::qWait(350);
        QVERIFY(text("Old Portfolio Site"));
        shot("08b_archive");
        click("Restore");
        QTRY_COMPARE(Workspace::instance()->count("projects", {{"status", "archived"}}), 1);
        // Back to the column it came from, whichever of the two was restored.
        const QString game = Workspace::instance()->get(id["game"])["status"].toString();
        QVERIFY(game == "waiting" || game == "archived");
        QTest::keyClick(win, Qt::Key_Escape);
        QTest::qWait(300);
        Workspace::instance()->update(id["game"], {{"status", "waiting"}});
        Workspace::instance()->update(id["old"], {{"status", "archived"}});
        QTest::qWait(300);
    }
    void linksMap()
    {
        click("Links map");
        QTest::qWait(400);
        shot("09_map");
        const QPoint p = at("Repair Ticketing");
        drag(p, p + QPoint(60, 90));
        QTest::mouseRelease(win, Qt::LeftButton, {}, p + QPoint(60, 90));
        QTest::qWait(400);
        QCOMPARE(page(), "board");
        QVERIFY(Workspace::instance()->get(id["ticketing"]).contains("mapX"));
        QVERIFY((at("Repair Ticketing") - p - QPoint(60, 90)).manhattanLength() < 6);
        click("Repair Ticketing");
        QCOMPARE(page(), "project");
        go("board"); // coming back shows the board again
    }
    void projectPage()
    {
        QTest::qWait(300);
        click("Factory System");
        QTest::qWait(400);
        QTRY_VERIFY(text("Tracker"));
        shot("10_project");
        const QPoint to = at("Operator login slow on old terminals") + QPoint(0, -20);
        drag(at("Build + changelog for v2.14"), to);
        QTest::mouseRelease(win, Qt::LeftButton, {}, to);
        QTRY_COMPARE(Workspace::instance()->count("items", {{"state", "testing"}}), 2);
        QTest::qWait(400);
        click("Export production log to Excel");
        shot("11_item");
        QTest::keyClick(win, Qt::Key_Escape);
        QTest::qWait(250);
        for (const auto &[tab, name] : {std::pair{"Notes", "12_notes"}, {"Sessions", "13_project_sessions"}, {"Meetings", "14_meetings"}}) {
            const QPoint tracker = at("Tracker");
            QQuickItem *bar = text("Tracker")->parentItem();
            while (bar && !text(tab, bar))
                bar = bar->parentItem();
            QVERIFY(bar && !tracker.isNull());
            QQuickItem *t = text(tab, bar);
            QTest::mouseClick(win, Qt::LeftButton, {}, t->mapToScene({5, 8}).toPoint());
            QTest::qWait(300);
            shot(name);
        }
    }
    void openFolder()
    {
#ifdef Q_OS_LINUX
        // A stand-in for xdg-open that writes down what it was given.
        QTemporaryDir dir;
        const QString log = dir.filePath("log");
        QFile tool(dir.filePath("xdg-open"));
        QVERIFY(tool.open(QFile::WriteOnly));
        tool.write(("#!/bin/sh\nprintf '%s|%s|%s' \"$1\" \"$LD_LIBRARY_PATH\" \"$QT_QPA_PLATFORM\" > " + log + ".part\nmv " + log + ".part " + log + "\n").toUtf8());
        tool.close();
        tool.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        const QByteArray path = qgetenv("PATH"), libs = qgetenv("LD_LIBRARY_PATH");
        qputenv("PATH", dir.path().toUtf8() + ':' + path);
        qputenv("LD_LIBRARY_PATH", "/some/qt/lib" + (libs.isEmpty() ? QByteArray() : ':' + libs));
        const auto opened = [&] {
            QFile f(log);
            const QString t = QTest::qWaitFor([&] { return f.exists(); }) && f.open(QFile::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
            f.remove();
            return t;
        };
        Workspace::instance()->update(id["factory"], {{"pathLinux", dir.path()}});
        QTest::qWait(100);
        press("openFolder");
        QCOMPARE(opened(), dir.path() + "||");
        click("train2128/factory-system");
        QCOMPARE(opened(), "https://github.com/train2128/factory-system||");
        qputenv("PATH", path);
        libs.isEmpty() ? qunsetenv("LD_LIBRARY_PATH") : qputenv("LD_LIBRARY_PATH", libs);
        QVERIFY(!Platform::instance()->openFolder("/no/such/folder").isEmpty());
        QVERIFY(!Platform::instance()->openLink("file:///etc/passwd").isEmpty());
        Workspace::instance()->update(id["factory"], {{"pathLinux", "~/Work/Dev/Clients/Factory"}});
#endif
    }
    void sessionButton()
    {
        press("copySession");
#ifdef Q_OS_WIN
        QCOMPARE(copied(), "cd /d D:\\Dev\\Clients\\Factory && claude --resume e0d4a7c3-5d27-4b1f-9c6e-1a2b3c4d5d27");
#else
        QCOMPARE(copied(), "cd ~/Work/Dev/Clients/Factory && claude --resume e0d4a7c3-5d27-4b1f-9c6e-1a2b3c4d5d27");
#endif
        shot("14b_copied");
        // Without a session the button leads to the place to save one.
        ui()->setProperty("projectId", id["watch"]);
        ui()->setProperty("projectTab", "tracker");
        QTest::qWait(400);
        QVERIFY(!text("Meetings")); // only for client projects, or those with meetings
        press("setUpSession");
        QTest::qWait(400);
        QCOMPARE(ui()->property("projectTab").toString(), "sessions");
        const QString sid = "9a4f7e10-62cb-4d35-8f01-b7d3c5e2a846";
        QGuiApplication::clipboard()->setText("cd ~/x && claude --resume " + sid);
        QTest::keyClick(win, Qt::Key_V, Qt::ControlModifier);
        QTest::qWait(300);
        QTest::mouseClick(win, Qt::LeftButton, {}, mid("sessionName"));
        type("Price parser");
        shot("14c_add_session");
        QTest::keyClick(win, Qt::Key_Return);
        const auto saved = Workspace::instance()->list("sessions", {{"project", id["watch"]}});
        QCOMPARE(saved.size(), 1);
        QCOMPARE(saved[0].toMap()["sessionId"].toString(), sid);
        QCOMPARE(saved[0].toMap()["label"].toString(), "Price parser");
        QTest::qWait(300);
        QVERIFY(named("copySession"));
        ui()->setProperty("projectId", id["factory"]);
        QTest::qWait(400);
    }
    void writeNote()
    {
        ui()->setProperty("projectTab", "notes");
        QTest::qWait(400);
        click("New note");
        type("Plan");
        QTest::keyClick(win, Qt::Key_Return);
        type("first line");
        QTest::qWait(900);
        const auto notes = Workspace::instance()->list("notes", {{"title", "Plan"}});
        QCOMPARE(notes.size(), 1);
        QCOMPARE(notes[0].toMap()["body"].toString(), "first line");
    }
    void canvas()
    {
        ui()->setProperty("projectId", id["factory"]);
        ui()->setProperty("projectTab", "canvas");
        go("project");
        Workspace *w = Workspace::instance();
        const auto count = [&] { return w->count("strokes", {{"project", id["factory"]}}); };
        const QPoint middle = mid("canvas");
        QVERIFY(!middle.isNull());
        const auto line = [&](QPoint from, QPoint to) {
            drag(from, to);
            QTest::mouseRelease(win, Qt::LeftButton, {}, to);
            QTest::qWait(60);
        };
        press("toolPen");
        line(middle - QPoint(100, 0), middle + QPoint(100, 0));
        QCOMPARE(count(), 1);
        press("toolEraser");
        line(middle - QPoint(0, 40), middle + QPoint(0, 40));
        QCOMPARE(count(), 2); // the middle is gone, both ends are left
        press("canvasUndo");
        QCOMPARE(count(), 1);
        // The buttons lie over the canvas: pressing them, with the mouse or the pen, draws nothing.
        const auto swatch = [&] { return mid("color-ink"); };
        const QPoint zoom = named("canvasZoom")->mapToScene(QPointF(70, 14)).toPoint();
        for (const QPoint &at : {mid("toolPen"), swatch(), zoom}) {
            QTest::mouseClick(win, Qt::LeftButton, {}, at);
            QTest::qWait(60);
            QCOMPARE(count(), 1);
        }
        static const QPointingDevice device("Pen", 77, QInputDevice::DeviceType::Stylus, QPointingDevice::PointerType::Pen,
                                            QInputDevice::Capability::Position | QInputDevice::Capability::Pressure, 1, 1);
        const auto touch = [&](QPoint from, QPoint to, Qt::MouseButton with = Qt::LeftButton) {
            const auto send = [&](QEvent::Type type, QPointF at, Qt::MouseButton button, Qt::MouseButtons buttons) {
                QTabletEvent e(type, &device, at, win->mapToGlobal(at), buttons ? 0.5 : 0, 0, 0, 0, 0, 0, {}, button, buttons);
                QCoreApplication::sendEvent(win, &e);
                QTest::qWait(20);
            };
            send(QEvent::TabletPress, from, with, with);
            for (int i = 1; i <= 4 && from != to; ++i)
                send(QEvent::TabletMove, from + (to - from) * i / 4, Qt::NoButton, with);
            send(QEvent::TabletRelease, to, with, Qt::NoButton);
        };
        for (const QPoint &at : {mid("toolPen"), swatch(), zoom}) {
            touch(at, at);
            QCOMPARE(count(), 1);
        }
        touch(middle + QPoint(-50, 80), middle + QPoint(50, 80)); // while on the canvas it does draw
        QCOMPARE(count(), 2);
        press("canvasUndo");
        QCOMPARE(count(), 1);
        // The pen's side button switches smart drawing on and off, and so does the button for it.
        const auto smart = [&] { return ui()->property("sketchSmart").toBool(); };
        touch(middle, middle, Qt::RightButton);
        QVERIFY(smart());
        QCOMPARE(count(), 1);
        shot("15_canvas_smart");
        QTest::qWait(550);
        touch(middle, middle, Qt::RightButton);
        QVERIFY(!smart());
        press("toolSmart");
        QVERIFY(smart());
        press("toolSmart");
        QVERIFY(!smart());
        QCOMPARE(count(), 1);
        // Holding the shapes button shows the shapes; the chosen one is dragged from corner to corner.
        QVERIFY(!named("shapeMenu"));
        QTest::mousePress(win, Qt::LeftButton, {}, mid("toolShapes"));
        QTest::qWait(1000);
        QTest::mouseRelease(win, Qt::LeftButton, {}, mid("toolShapes"));
        QTest::qWait(60);
        QVERIFY(named("shapeMenu"));
        shot("15_canvas_shapes");
        press("shape-rectangle");
        QVERIFY(!named("shapeMenu"));
        line(middle + QPoint(-60, 20), middle + QPoint(60, 90));
        QCOMPARE(count(), 2);
        QCOMPARE(w->count("strokes", {{"shape", "rectangle"}}), 1);
        press("toolShapes"); // chosen already: shows them again
        QVERIFY(named("shapeMenu"));
        line(middle, middle + QPoint(50, 50)); // closes it, and draws nothing
        QVERIFY(!named("shapeMenu"));
        QCOMPARE(count(), 2);
        press("canvasUndo");
        ui()->setProperty("sketchShape", "free");
        // A new zone asks for its name.
        press("toolZone");
        line(middle - QPoint(150, 60), middle + QPoint(150, 100));
        QCOMPARE(count(), 2);
        QVERIFY(named("canvasText"));
        type("Home");
        QTest::keyClick(win, Qt::Key_Escape);
        QTest::qWait(60);
        QVERIFY(!named("canvasText"));
        QCOMPARE(page(), "project"); // Escape only closed the name
        QVERIFY(text("Home"));       // to go straight to it
        shot("15_canvas");
        click("Home");
        shot("16_canvas_zone");
        for (const QVariant &s : w->list("strokes"))
            w->remove(s.toMap()["id"].toString());
        press("toolPen");
    }
    void sessions()
    {
        go("sessions");
        shot("15_sessions");
        click("Copy");
        QVERIFY(copied().contains("9a4f7e10-62cb")); // the newest one is first
        QVERIFY(text("Ticket → Sale handoff"));
        QTest::mouseClick(win, Qt::LeftButton, {}, mid("sessionFind"));
        type("timezone");
        QTest::qWait(100);
        QVERIFY(text("v2.14 timezone bug") && !text("Ticket → Sale handoff"));
        QTest::keyClick(win, Qt::Key_Escape);
        QTest::qWait(100);
        QVERIFY(text("Ticket → Sale handoff"));
        QTest::mouseClick(win, Qt::LeftButton, {}, mid("sessionPaste"));
        type("hello");
        QVERIFY(text("No session in this text"));
        shot("15b_bad_paste");
    }
    void inbox()
    {
        go("inbox");
        shot("16_inbox");
        const QString t = "barcode scanner drops the last digit";
        drag(at(t), at("Shop Register"));
        shot("17_inbox_drag");
        QTest::mouseRelease(win, Qt::LeftButton, {}, at("Shop Register"));
        QTRY_COMPARE(Workspace::instance()->count("captures"), 1);
        QCOMPARE(Workspace::instance()->count("items", {{"project", id["register"]}, {"title", t}, {"type", "bug"}}), 1);
        QTest::qWait(300);
    }
    void searchJumps()
    {
        QTest::keyClick(win, Qt::Key_K, Qt::ControlModifier);
        type("timezone");
        QTest::qWait(100);
        shot("18_search");
        QTest::keyClick(win, Qt::Key_Return);
        QTest::qWait(400);
        QVERIFY(text("Edit bug"));
        QTest::keyClick(win, Qt::Key_Escape);
        QTest::qWait(250);
    }
    void dialogs()
    {
        dialog("SettingsDialog");
        shot("19_settings");
        dialog("LinkDialog", {{"from", id["factory"]}});
        shot("20_link");
        dialog("SessionDialog", {{"recordId", id["session"]}});
        shot("21_session");
        dialog("ProjectDialog", {{"recordId", id["factory"]}});
        shot("22_edit_project");
        // Saving the details keeps the other system's folder.
        QTest::mouseClick(win, Qt::LeftButton, {}, mid("projectVersion"));
        QTest::keyClick(win, Qt::Key_A, Qt::ControlModifier);
        type("v3");
        QTest::mouseClick(win, Qt::LeftButton, {}, mid("projectRepo"));
        QTest::keyClick(win, Qt::Key_A, Qt::ControlModifier);
        type("github.com/me/app");
        QTest::keyClick(win, Qt::Key_Return);
        const auto saved = Workspace::instance()->get(id["factory"]);
        QCOMPARE(saved["currentVersion"].toString(), "v3");
        QCOMPARE(saved["repo"].toString(), "https://github.com/me/app");
        QCOMPARE(saved["pathWindows"].toString(), "D:\\Dev\\Clients\\Factory");
        QTest::qWait(250);
        dialog("ProjectDialog");
        shot("22b_new_project");
        QTest::keyClick(win, Qt::Key_Escape);
        QTest::qWait(250);
    }
    void copyButtonPrefersThisComputer()
    {
        // A newer session from another computer: the button still copies the one that resumes here.
        auto *w = Workspace::instance();
        const QString other = w->add("session", {{"project", id["factory"]}, {"label", "On the Surface"}, {"sessionId", "aaaaaaaa-1111-4222-8333-444444444444"},
                                                 {"device", "Surface"}, {"usedAt", "2030-01-01T09:00:00Z"}});
        QVariant last;
        QMetaObject::invokeMethod(ui(), "lastSession", Q_RETURN_ARG(QVariant, last), Q_ARG(QVariant, id["factory"]));
        QCOMPARE(last.toMap()["label"].toString(), "v2.14 timezone bug");
        QMetaObject::invokeMethod(ui(), "lastSession", Q_RETURN_ARG(QVariant, last), Q_ARG(QVariant, id["ticketing"]));
        QCOMPARE(last.toMap()["label"].toString(), "Ticket → Sale handoff"); // only one, from elsewhere: still shown
        w->remove(other);
    }
    void deleteProject()
    {
        auto *w = Workspace::instance();
        const QString gone = w->add("project", {{"name", "Failed Experiment"}, {"status", "waiting"}});
        for (int i = 0; i < 3; ++i)
            w->add("item", {{"project", gone}, {"title", QString("X%1").arg(i)}, {"state", "todo"}});
        w->add("note", {{"project", gone}, {"title", "Why"}, {"body", "It failed"}});
        const auto there = [&] { return w->count("projects", {{"name", "Failed Experiment"}}); };
        const int items = w->count("items");
        // From the card's menu, and changing your mind.
        go("board");
        QTest::qWait(300);
        const QPoint card = at("Failed Experiment");
        QQuickItem *c = text("Failed Experiment");
        while (c && !c->property("pid").isValid())
            c = c->parentItem();
        QVERIFY(c);
        QMetaObject::invokeMethod(c->property("more").value<QObject *>(), "clicked");
        QTest::qWait(300);
        shot("28_project_menu");
        click("Delete project…");
        QTest::qWait(300);
        QVERIFY(text("3 tasks  ·  1 note"));
        shot("29_delete_project");
        click("Cancel");
        QTest::qWait(300);
        QCOMPARE(there(), 1);
        // From its page: edit, delete, confirm. Then undo.
        QTest::mouseClick(win, Qt::LeftButton, {}, card);
        QTRY_COMPARE(page(), "project");
        QTest::qWait(400);
        dialog("ProjectDialog", {{"recordId", gone}});
        QTest::qWait(300);
        click("Delete");
        QTest::qWait(400);
        QVERIFY(text("3 tasks  ·  1 note"));
        QCOMPARE(there(), 1);
        QTest::keyClick(win, Qt::Key_Return); // too easy to press by accident
        QCOMPARE(there(), 1);
        click("Delete project");
        QTRY_COMPARE(there(), 0);
        QCOMPARE(page(), "board");
        QCOMPARE(w->count("items"), items - 3);
        QTest::qWait(400);
        shot("30_deleted");
        click("Undo");
        QTRY_COMPARE(there(), 1);
        QCOMPARE(w->count("items"), items);
        // From the archive, for good.
        w->update(gone, {{"status", "archived"}});
        press("archive");
        QTest::qWait(400);
        QVERIFY(text("Failed Experiment"));
        shot("31_archive_delete");
        QQuickItem *row = text("Failed Experiment");
        while (row && !row->property("remove").isValid())
            row = row->parentItem();
        QVERIFY(row);
        QMetaObject::invokeMethod(row->property("remove").value<QObject *>(), "clicked");
        QTest::qWait(400);
        click("Delete project");
        QTest::qWait(400);
        QTRY_COMPARE(there(), 0);
        QTest::qWait(400);
    }
    void nightTheme()
    {
        engine.singletonInstance<QObject *>("Binark", "Platform")->setProperty("theme", "night");
        go("board");
        shot("23_night_board");
        click("Factory System");
        QTest::qWait(400);
        shot("24_night_project");
        win->resize(1024, 680);
        shot("25_small_project");
        go("board");
        shot("26_small_board");
        ui()->setProperty("focusId", "");
        go("sessions");
        shot("27_small_sessions");
    }
    void cleanupTestCase()
    {
        Application::shutdown();
        qInstallMessageHandler(nullptr);
        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join('\n')));
    }
};

int main(int argc, char **argv)
{
    QTemporaryDir home;
    qputenv("BINARK_HOME", home.path().toUtf8());
    QApplication app(argc, argv);
    Application::prepare();
    TestUi t;
    return QTest::qExec(&t, argc, argv);
}
#include "test_ui.moc"
