#pragma once
#include "markdown.h"
#include "strokes.h"

#include <QFileSystemWatcher>
#include <QObject>
#include <QThreadPool>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

// Keeps a folder of Markdown files in step with the workspace, so that people and AI agents can
// read and edit projects with any program. The format is in core/markdown.
//
// Binark remembers the text of every file as it last wrote it. When a file differs from that, only
// the fields that were edited in it are taken over; everything else keeps its newer value.
class Mirror : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(QString folder READ folder NOTIFY changed)
    Q_PROPERTY(QString state READ state NOTIFY changed) // off, on, error
    Q_PROPERTY(QString status READ status NOTIFY changed)
public:
    static Mirror *instance();
    static Mirror *create(QQmlEngine *, QJSEngine *);
    explicit Mirror(QObject *parent);

    bool enabled() const;
    void setEnabled(bool on);
    QString folder() const;
    QString state() const { return m_state; }
    QString status() const;

    // Uses another, empty folder from now on. Returns an error, or "".
    Q_INVOKABLE QString moveTo(const QString &folder);
    // What to paste to an AI agent, about one project or (with an empty id) all of them.
    Q_INVOKABLE QString prompt(const QString &project) const;

    // Takes over edits from the files, then writes what changed in the app.
    void run();

signals:
    void changed();
    void imported(const QString &text);

private:
    using Read = Markdown::Page (*)(const QString &);

    void start();
    void stop(const QString &state, const QString &problem = {});
    QString owner() const;
    QString check() const; // why the folder cannot be used, or ""

    void readFiles();
    void readProjectDir(const QString &dir);
    void readNotes(const QString &dir, const QString &project);
    void readPage(const QString &path, const QString &kind, const QString &project, Read read);
    void readCanvas(const QString &path, const QString &project);
    void addLoose(const QString &text, const QString &path, const QString &project);
    bool take(const QString &path, QString *text, QString *before); // the file, if it was edited
    void apply(const QString &id, const QVariantMap &fields);
    void remove(const QString &id);
    QString add(const QString &kind, const QVariantMap &fields);
    const Record *find(const QString &shortId, const QString &kind, bool *deleted = nullptr) const;

    void writeFiles();
    void write(const QString &path, const QString &text);
    void watch();
    // The canvas of a project: Canvas.md, Canvas.png, and a picture of each zone in Canvas/.
    void writeCanvas(const Record &project, const QString &dir, const Queries::Found &strokes, QHash<QString, QString> *files);
    void writePicture(const QString &path, const QString &version);
    void paintPictures();
    void removeEmptyFolders(const QString &path);
    QString full(const QString &path) const { return m_root + '/' + path; }
    void remember(const QString &path, const QString &text);
    void forget(const QString &path);

    QTimer m_soon, m_regular;
    QFileSystemWatcher m_watcher;
    QHash<QString, QString> m_before; // path -> its text as last written
    QHash<QString, QString> m_dirs;   // project id -> its folder, as last written
    QString m_root, m_state = QStringLiteral("off"), m_problem;
    int m_taken = 0;

    struct Canvas { // a canvas as last written, so that it is only worked out again when it changed
        QString version, page;
        QList<Strokes::Stroke> strokes;
        QList<QPair<QString, QRectF>> zones; // name and area
    };
    struct Picture {
        QString version;
        QList<Strokes::Stroke> strokes;
        QRectF area;
    };
    QHash<QString, Canvas> m_canvases;   // project id -> its canvas
    QHash<QString, Picture> m_pictures;  // path -> what to paint, once the drawing stops for a moment
    QTimer m_paint;
    QThreadPool m_painter;
    bool m_running = false;
};
