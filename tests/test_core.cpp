#include "canvaspage.h"
#include "capture.h"
#include "commands.h"
#include "markdown.h"
#include "shapes.h"
#include "store.h"

#include <QDirIterator>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QtMath>

using namespace Commands;

class TestCore : public QObject {
    Q_OBJECT
private slots:
    void clockMovesForward()
    {
        Clock c("aa");
        const QString a = c.next(), b = c.next();
        QVERIFY(a < b);
        c.observe("9999999999999-0005-bb");
        QVERIFY(c.next() > QString("9999999999999-0005-bb"));
        QVERIFY(Clock::valid(a));
        QVERIFY(!Clock::valid("zzz"));
    }
    void mergeKeepsBothEdits()
    {
        Record a;
        a.id = "11111111";
        a.kind = "project";
        a.set("name", "Old", "1000000000000-0000-a");
        a.set("status", "idea", "1000000000000-0000-a");
        Record b = a;
        a.set("name", "New", "1000000000001-0000-a");
        b.set("status", "active", "1000000000001-0000-b");
        Record ab = a, ba = b;
        QVERIFY(ab.merge(b));
        QVERIFY(ba.merge(a));
        QCOMPARE(ab.data, ba.data);
        QCOMPARE(ab.data["name"].toString(), "New");
        QCOMPARE(ab.data["status"].toString(), "active");
        QVERIFY(!ab.merge(b));
    }
    void storeSurvivesReopen()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("t.db");
        QString id;
        {
            Store s;
            QVERIFY(s.open(path));
            id = s.create("project", {{"name", "Café ✓"}});
            QVERIFY(s.update(id, {{"status", "active"}}));
            QSignalSpy changed(&s, &Store::changed);
            s.update(id, {{"status", "active"}}); // the same value: nothing to save
            QCOMPARE(changed.count(), 0);
        }
        Store s;
        QVERIFY(s.open(path));
        QVERIFY(s.find(id));
        QCOMPARE(s.find(id)->data["name"].toString(), "Café ✓");
        s.update(id, {{Record::Deleted, true}});
        QVERIFY(!s.find(id));
    }
    void resumeCommands()
    {
        QCOMPARE(resume(Bash, "~/Work/App", "abc-1"), "cd ~/Work/App && claude --resume abc-1");
        QCOMPARE(resume(Bash, "~/My Work/it's", "a"), "cd ~/'My Work/it'\\''s' && claude --resume a");
        QCOMPARE(resume(Bash, "/srv/x", "a; rm -rf ~"), "cd /srv/x && claude --resume 'a; rm -rf ~'");
        QCOMPARE(resume(Bash, "/srv/x\nls", "$(id)"), "cd /srv/xls && claude --resume '$(id)'");
        QCOMPARE(resume(Cmd, "D:\\Dev\\App", "abc"), "cd /d D:\\Dev\\App && claude --resume abc");
        QCOMPARE(resume(Cmd, "D:\\My Dev", "a\" & del x"), "cd /d \"D:\\My Dev\" && claude --resume \"a & del x\"");
        QCOMPARE(resume(PowerShell, "D:\\My Dev's", "abc"),
                 "Set-Location -LiteralPath 'D:\\My Dev''s'; claude --resume abc");
        QCOMPARE(resume(Bash, "", "abc"), "claude --resume abc");
    }
    void sessionFromPaste()
    {
        const QString id = "9a4f7e10-62cb-4d35-8f01-b7d3c5e2a846";
        QCOMPARE(sessionId("claude --resume " + id), id);
        QCOMPARE(sessionId("  cd ~/Work/App && claude --resume " + id + "\n"), id);
        QCOMPARE(sessionId("Resume this session with:\nclaude --resume " + id), id);
        QCOMPARE(sessionId("claude -r " + id + " --model opus"), id);
        QCOMPARE(sessionId("claude --resume=\"my session\""), "my session");
        QCOMPARE(sessionId("claude --resume fix-login; ls"), "fix-login");
        QCOMPARE(sessionId(id), id);
        QCOMPARE(sessionId("claude --resume"), "");
        QCOMPARE(sessionId("claude --resume --continue"), "");
        QCOMPARE(sessionId("just some text"), "");
    }
    void captureParsing()
    {
        const QList<QPair<QString, QString>> p{{"1", "Factory System"}, {"2", "Shop Register"}, {"3", "Shop Tickets"}};
        auto c = Capture::parse("bug: login is slow", p);
        QCOMPARE(c.type, "bug");
        QCOMPARE(c.text, "login is slow");
        c = Capture::parse("Factory: request: PDF export", p);
        QCOMPARE(c.project, "1");
        QCOMPARE(c.type, "request");
        QCOMPARE(c.text, "PDF export");
        c = Capture::parse("@shopreg idea: scan barcodes", p);
        QCOMPARE(c.project, "2");
        QCOMPARE(c.type, "idea");
        c = Capture::parse("@shop look at this", p); // two matches: left alone
        QCOMPARE(c.project, "");
        QCOMPARE(c.text, "@shop look at this");
        c = Capture::parse("Remember: buy cable", p);
        QCOMPARE(c.text, "Remember: buy cable");
        QCOMPARE(c.type, "note");
    }
    void namedQueries()
    {
        Store s;
        QTemporaryDir dir;
        QVERIFY(s.open(dir.filePath("q.db")));
        const QString p = s.create("project", {{"name", "B"}, {"status", "active"}, {"order", 2}});
        s.create("project", {{"name", "A"}, {"status", "archived"}, {"order", 1}, {"code", "PRJ-07"}});
        s.create("item", {{"title", "Fix login"}, {"project", p}, {"state", "todo"}});
        s.create("item", {{"title", "Ship"}, {"project", p}, {"state", "done"}});
        const auto &all = s.index();
        QCOMPARE(Queries::run(all, "projectsByName")[0]->data["name"].toString(), "A");
        QCOMPARE(Queries::run(all, "projects")[0]->data["name"].toString(), "A");
        QCOMPARE(Queries::count(all, "openProjects"), 1);
        QCOMPARE(Queries::count(all, "openItems", {{"project", p}}), 1);
        QCOMPARE(Queries::count(all, "items", {{"project", "x"}}), 0);
        QCOMPARE(Queries::search(all, "login fix", 5).size(), 1);
        QCOMPARE(Queries::nextProjectCode(s.records()), "PRJ-08");
        QCOMPARE(Queries::nextOrder(s.records(), "project"), 3.0);
    }
    void taskFile()
    {
        Record r;
        r.id = "3f2a9c1e-77b0-4c00-8000-000000000000";
        r.kind = "item";
        r.data = {{"type", "bug"}, {"title", "Login: slow [old]"}, {"state", "doing"}, {"priority", "high"}, {"release", "v2 beta"},
                  {"details", "First\n\n- nested\n  - deeper\n```\ncode\n```"}};
        const QString text = Markdown::writeTasks("X", {&r});
        const auto page = Markdown::readTasks(text);
        QCOMPARE(page.entries.size(), 1);
        QVERIFY2(page.loose.isEmpty(), qPrintable(page.loose));
        const auto &e = page.entries[0];
        QCOMPARE(e.id, "3f2a9c1e-77b0");
        for (const char *f : {"type", "title", "priority", "release", "details"})
            QCOMPARE(e.fields[QLatin1String(f)], r.data[QLatin1String(f)]);
        QCOMPARE(Markdown::resolveState(e.fields, {}), "doing");
    }
    void taskFileAsPeopleWriteIt()
    {
        const auto page = Markdown::readTasks("# My list\nLoose words\n\n## To do\n* buy cable\n1. **Bug:** crash\n   more about it\nand more\n"
                                              "- [X] Request: PDF\n- [-] Task: gone <!-- id:12345678 -->\n\n## Phase 2\n- plan\n\nfree text\n## Other\nlast words\n");
        QCOMPARE(page.entries.size(), 5);
        QCOMPARE(page.entries[0].fields["title"].toString(), "buy cable");
        QCOMPARE(page.entries[0].fields["type"].toString(), "task");
        QCOMPARE(page.entries[1].fields["type"].toString(), "bug");
        QCOMPARE(page.entries[1].fields["title"].toString(), "crash");
        QVERIFY(page.entries[1].fields["details"].toString().contains("more about it"));
        QVERIFY(page.entries[1].fields["details"].toString().contains("and more"));
        QCOMPARE(Markdown::resolveState(page.entries[2].fields, {}), "done");
        QVERIFY(page.entries[3].removed);
        QCOMPARE(page.entries[4].fields["details"].toString(), "Phase 2\n\nfree text");
        QVERIFY(page.loose.contains("Loose words") && page.loose.contains("## Other\nlast words"));
    }
    void otherFiles()
    {
        const QString sid = "9a4f7e10-62cb-4d35-8f01-b7d3c5e2a846";
        const auto s = Markdown::readSessions("- Price parser — `cd ~/x && claude --resume " + sid + "` <!-- id:12345678 -->\n- Other claude --resume abc\n- nothing\n");
        QCOMPARE(s.entries.size(), 2);
        QCOMPARE(s.entries[0].fields["label"].toString(), "Price parser");
        QCOMPARE(s.entries[0].fields["sessionId"].toString(), sid);
        QCOMPARE(s.entries[1].fields["label"].toString(), "Other");
        QCOMPARE(s.loose, "nothing");
        const auto m = Markdown::readMeetings("# Meetings\n\n## 2026-12-12 — Demo went well <!-- id:12345678 -->\n\n### Bugs\n- one\n\n## 2026-12-20: Next\n");
        QCOMPARE(m.entries.size(), 2);
        QCOMPARE(m.entries[0].fields["notes"].toString(), "### Bugs\n- one");
        QCOMPARE(m.entries[1].fields["summary"].toString(), "Next");
        const auto n = Markdown::readNote("# Plan\n\nStep 1", "file");
        QCOMPARE(n.fields["title"].toString(), "Plan");
        QCOMPARE(n.fields["body"].toString(), "Step 1");
        QCOMPARE(Markdown::readNote("---\nid: 1\n---\n---\nrule", "file").fields["body"].toString(), "---\nrule");
        const auto p = Markdown::readProject("---\nstatus: nonsense\nname: \nnext_version: 'v3'\n---\n");
        QCOMPARE(p.fields, (QJsonObject{{"nextVersion", "v3"}}));
        QCOMPARE(Markdown::fileName(" a/b: c?. "), "a b c");
        QCOMPARE(Markdown::fileName("../.."), "Untitled");
        QCOMPARE(Markdown::fileName("con"), "con_");
    }
    // The project's own rules: SQL only in core/queries.h, colours only in theme.json, and forms
    // that only describe how things look, so they open in Qt Design Studio.
    void codeIsWhereItBelongs()
    {
        static const QRegularExpression sql("\"\\s*(SELECT|INSERT|UPDATE|DELETE FROM|CREATE|PRAGMA|VACUUM)\\s");
        static const QRegularExpression color("#[0-9A-Fa-f]{6}");
        static const QRegularExpression logic("\\bfunction\\b|=>|\\bon[A-Z]\\w*\\s*:|:\\s*\\{\\s*$|\\b(Behavior|Binding|Component|Connections|Timer|Transition)\\b|\\b(?!Math\\.)\\w+(\\.\\w+)*\\.\\w+\\(");
        QDirIterator it(BINARK_SOURCE, {"*.h", "*.cpp", "*.qml"}, QDir::Files, QDirIterator::Subdirectories);
        int forms = 0;
        while (it.hasNext()) {
            const QString path = it.next(), name = QDir(BINARK_SOURCE).relativeFilePath(path);
            if (!name.startsWith("core/") && !name.startsWith("app/"))
                continue;
            QFile f(path);
            QVERIFY(f.open(QFile::ReadOnly));
            static const QRegularExpression comments("//[^\n]*");
            const QString text = QString::fromUtf8(f.readAll());
            QVERIFY2(name == "core/queries.h" || !sql.match(text).hasMatch(), qPrintable("SQL outside core/queries.h: " + name));
            QVERIFY2(!name.endsWith(".qml") || !color.match(text).hasMatch(), qPrintable("Colour outside theme.json: " + name));
            if (!name.endsWith(".ui.qml"))
                continue;
            ++forms;
            QString code = text;
            code.remove(comments);
            const auto m = logic.match(code);
            QVERIFY2(!m.hasMatch(), qPrintable("Logic in a form: " + name + ": " + m.captured()));
        }
        QVERIFY(forms > 30);
    }
    void shapesComeOutClean()
    {
        // Hand-drawn: straight pieces with a little wobble, the end a little off the start.
        const auto drawn = [](const QList<QPointF> &corners) {
            QList<QPointF> out;
            int n = 0;
            for (qsizetype i = 1; i < corners.size(); ++i) {
                for (int k = 0; k < 30; ++k, ++n)
                    out.append(corners[i - 1] + (corners[i] - corners[i - 1]) * (k / 30.0) + QPointF((n % 5) - 2, (n % 3) - 1));
            }
            out.append(corners.last());
            return out;
        };
        const auto round = [](qreal rx, qreal ry) {
            QList<QPointF> out;
            for (int i = 0; i <= 100; ++i) {
                const qreal a = 2 * M_PI * i / 100 * 1.03;
                out.append(QPointF(rx * std::cos(a) + (i % 5) - 2, ry * std::sin(a) + (i % 3) - 1));
            }
            return out;
        };
        QCOMPARE(Shapes::recognize(drawn({{0, 0}, {300, 12}})).name, "line");
        QCOMPARE(Shapes::recognize(drawn({{0, 0}, {300, 100}, {270, 70}, {300, 100}, {265, 115}})).name, "arrow");
        QCOMPARE(Shapes::recognize(drawn({{0, 0}, {200, 0}, {200, 150}})).name, "polyline");
        QCOMPARE(Shapes::recognize(drawn({{0, 0}, {300, 0}, {300, 160}, {0, 160}, {4, 6}})).name, "rectangle");
        QCOMPARE(Shapes::recognize(drawn({{0, 0}, {200, 0}, {205, 200}, {0, 195}, {3, 8}})).name, "square");
        QCOMPARE(Shapes::recognize(drawn({{0, 200}, {120, 0}, {240, 200}, {6, 196}})).name, "triangle");
        QCOMPARE(Shapes::recognize(drawn({{100, 0}, {200, 120}, {100, 240}, {0, 120}, {96, 6}})).name, "diamond");
        QCOMPARE(Shapes::recognize(round(100, 100)).name, "circle");
        QCOMPARE(Shapes::recognize(round(180, 80)).name, "ellipse");
        QList<QPointF> wave;
        for (int i = 0; i < 200; ++i)
            wave.append(QPointF(i * 2, 40 * std::sin(i / 8.0)));
        QCOMPARE(Shapes::recognize(wave).name, QString()); // stays as drawn
        // A level line comes out exactly level, and a closed shape ends where it starts.
        const Shapes::Shape line = Shapes::recognize(drawn({{0, 0}, {300, 12}}));
        QCOMPARE(line.points.first().y(), line.points.last().y());
        const Shapes::Shape box = Shapes::recognize(drawn({{0, 0}, {300, 0}, {300, 160}, {0, 160}, {4, 6}}));
        QCOMPARE(box.points.first(), box.points.last());
    }
    void eraserCutsLines()
    {
        Strokes::Stroke s;
        s.tool = "pen";
        s.points = {{0, 0, -1}, {100, 0, -1}}; // 3 wide, so the ink within 10 + 1.5 of the eraser goes
        bool hit = false;
        QCOMPARE(Strokes::cut(s, {50, 40}, 10, &hit).size(), 1);
        QVERIFY(!hit);
        const auto middle = Strokes::cut(s, {50, 0}, 10, &hit);
        QVERIFY(hit);
        QCOMPARE(middle.size(), 2);
        QCOMPARE(middle[0].last().x, 38.5f);
        QCOMPARE(middle[1].first().x, 61.5f);
        QCOMPARE(middle[1].last().x, 100.f);
        const auto end = Strokes::cut(s, {100, 0}, 10, &hit);
        QCOMPARE(end.size(), 1);
        QCOMPARE(end[0].last().x, 88.5f);
        QVERIFY(Strokes::cut(s, {50, 0}, 80, &hit).isEmpty());
        QCOMPARE(Strokes::cut(s, {16, 0}, 10, &hit).size(), 1); // the 4.5 before it is a speck
        s.points = {{5, 5, 0.5}}; // a dot
        QVERIFY(Strokes::cut(s, {8, 5}, 10, &hit).isEmpty());
        QVERIFY(hit);
    }
    void smartPen()
    {
        const auto path = [](const QList<QPointF> &corners) { // drawn slowly
            QList<QPointF> out;
            for (qsizetype i = 1; i < corners.size(); ++i)
                for (int k = 0; k < 12; ++k)
                    out << corners[i - 1] + (corners[i] - corners[i - 1]) * k / 12;
            return out << corners.last();
        };
        const auto name = [](const QList<QList<QPointF>> &lines) {
            QStringList out;
            for (const Shapes::Shape &s : Shapes::sortOut(lines))
                out << (s.name.isEmpty() ? "-" : s.name);
            return out.join(' ');
        };
        const auto box = [&](double x, double y, double w, double h) { return path(Shapes::rectangle({x, y, w, h})); };
        const auto round = [](double x, double y, double d) { return Shapes::ellipse({x, y, d, d}); };
        // Alone, big things are shapes and small ones are letters.
        QCOMPARE(name({box(0, 0, 200, 100)}), "rectangle");
        QCOMPARE(name({round(0, 0, 120)}), "circle");
        QCOMPARE(name({round(0, 0, 30)}), "-");
        QCOMPARE(name({path({{0, 0}, {200, 0}})}), "line");
        QCOMPARE(name({path({{0, 0}, {0, 40}})}), "-");
        // "lo" written large is writing, and two boxes next to each other are not.
        QCOMPARE(name({path({{0, 0}, {0, 110}}), round(25, 45, 65)}), "- -");
        QCOMPARE(name({box(0, 0, 100, 80), box(120, 0, 100, 80)}), "rectangle rectangle");
        // A box or a circle around a word, and a line under it.
        const QList<QPointF> l = path({{60, 40}, {60, 80}}), o = round(70, 60, 20);
        QCOMPARE(name({l, o, box(0, 0, 200, 120)}), "- - rectangle");
        QCOMPARE(name({l, o, round(0, 0, 150)}), "- - circle");
        QCOMPARE(name({l, o, path({{40, 90}, {220, 90}})}), "- - line");
        // Dragged from corner to corner, in any direction.
        QCOMPARE(Shapes::drag("rectangle", {100, 50}, {0, 0}, false).points, Shapes::rectangle({0, 0, 100, 50}));
        QCOMPARE(Shapes::drag("rectangle", {0, 0}, {100, -50}, true).points, Shapes::rectangle({0, -100, 100, 100}));
        QCOMPARE(Shapes::drag("line", {0, 0}, {100, 9}, true).points.last().y(), 0.0);
        QCOMPARE(Shapes::drag("triangle", {0, 0}, {100, 80}, false).points.first(), QPointF(50, 0));
        QCOMPARE(Shapes::drag("arrow", {0, 0}, {100, 0}, false).points.size(), 5);
    }
    void canvasAsText()
    {
        const QString drawn = "# Canvas\n\n<!-- a comment\n - rectangle over two lines -->\n"
                              "- zone 0,0 800x600: Login: the page\n"
                              "  - rectangle 40,60 320x48 blue thick\n"
                              "  - text 52,70 size:20: Say \"hi\": twice\\\\\n\n"
                              "  - text -5,70.5 red: Two\\nlines\n"
                              "- circle 40,200 80x80\n- arrow 0,0 100,0 orange\n- polygon 0,0 10,0 0,10\n- path 0,0 5,5 9,0\n"
                              "- highlight 0,0 90,0 green\n- drawing 0,0 5x5\n- rectangle 5,5\n- blob 5,5\nwhat is this\n";
        const CanvasPage::Page page = CanvasPage::read(drawn);
        QCOMPARE(page.loose, "- rectangle 5,5\n- blob 5,5\nwhat is this");
        QCOMPARE(page.lines.size(), 10);
        QCOMPARE(page.lines[0].text, "Login: the page");
        QCOMPARE(page.lines[3].text, "Two\nlines");
        // Into records and back: the same lines, now with ids and sorted by zone.
        QList<Strokes::Stroke> strokes;
        for (const CanvasPage::Line &l : page.lines) {
            Record r;
            r.id = QString("%1-0000-0000").arg(strokes.size(), 8, 10, QChar('0'));
            r.kind = "stroke";
            r.data = CanvasPage::fields(l);
            if (!r.data.isEmpty())
                strokes.append(Strokes::decode(r));
        }
        QCOMPARE(strokes.size(), 9); // a hand drawing cannot be written
        const QString text = CanvasPage::write("P", strokes);
        const CanvasPage::Page again = CanvasPage::read(text);
        QVERIFY2(again.loose.isEmpty() && again.lines.size() == 9, qPrintable(text));
        QVERIFY(text.contains("\n  - rectangle 40,60 320x48 blue thick <!-- id:00000001"));
        QVERIFY(text.contains("- ellipse 40,200 80x80 <!--"));
        QVERIFY(text.contains("- arrow 0,0 100,0 orange <!--"));
        QVERIFY(text.contains("red: Two\\nlines <!--"));
        QCOMPARE(CanvasPage::write("P", strokes), text);
        // Text that was erased in part: moving it keeps the rest erased, new words are whole.
        Strokes::Stroke words;
        words.id = "abcdefgh-9999";
        words.tool = "text";
        words.text = "SAY BOM";
        words.seen = "SAY";
        words.points = {{5, 6, -1}};
        const QString part = CanvasPage::write("P", {words});
        QVERIFY2(part.contains("- text 5,6 size:24 erased: SAY <!--"), qPrintable(part));
        const CanvasPage::Line had = CanvasPage::read(part).lines.value(0);
        QCOMPARE(had.text, "SAY");
        CanvasPage::Line then = had;
        QVERIFY(CanvasPage::edits(words, had, then).isEmpty());
        then.points = {{50, 60}};
        QCOMPARE(CanvasPage::edits(words, had, then).keys(), QStringList{"points"});
        then.text = "SAY HI";
        QCOMPARE(CanvasPage::edits(words, had, then)["text"].toString(), "SAY HI");
        QCOMPARE(CanvasPage::edits(words, had, then)["erased"].toString(), "");
        // A hand drawing can be moved and stretched.
        Strokes::Stroke pen;
        pen.id = "abcdefgh-1234";
        pen.tool = "pen";
        pen.points = {{10, 10, 0.5}, {30, 20, 0.7f}};
        const CanvasPage::Line was = CanvasPage::read(CanvasPage::write("P", {pen})).lines.value(0);
        QCOMPARE(was.type, "drawing");
        CanvasPage::Line now = was;
        QVERIFY(CanvasPage::edits(pen, was, now).isEmpty());
        now.points = {{100, 0}};
        now.size = {40, 10};
        QCOMPARE(CanvasPage::edits(pen, was, now), (QJsonObject{{"points", "100.0 0.0 0.50 140.0 10.0 0.70"}}));
    }
};
QTEST_GUILESS_MAIN(TestCore)
#include "test_core.moc"
