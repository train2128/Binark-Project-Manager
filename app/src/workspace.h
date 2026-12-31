#pragma once
#include "queries.h"
#include "store.h"

#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

// The data the interface works with. Records reach QML as plain objects ({id, name, status, ...}).
class Workspace : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Goes up on every change. Bindings that call count() or get() read it to stay current.
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)
    // This object again, for QML bindings: Workspace.live.get(id) runs again after every change.
    // (Reading revision next to a plain call is not enough; the QML compiler drops unused reads.)
    Q_PROPERTY(Workspace *live READ live NOTIFY revisionChanged)
public:
    static Workspace *instance();
    static Workspace *create(QQmlEngine *, QJSEngine *);

    Store *store() { return &m_store; }
    // The database everything is kept in. Returns an error, or "" if it opened.
    QString open(const QString &path);
    void close();
    static QString defaultPath(); // binark.db in the app's data folder
    int revision() const { return m_revision; }

    Workspace *live() { return this; }
    Q_INVOKABLE QVariantMap get(const QString &id) const;
    Q_INVOKABLE QString add(const QString &kind, const QVariantMap &fields);
    Q_INVOKABLE void update(const QString &id, const QVariantMap &fields);
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE void restore(const QString &id);
    // Deletes a project and everything in it, and erases what they said.
    // Returns the only copy, for restoreProject().
    Q_INVOKABLE QVariantMap eraseProject(const QString &id);
    Q_INVOKABLE void restoreProject(const QVariantMap &erased);
    // `query` is a name from core/queries.cpp; `where` narrows it, for example {project: id}.
    Q_INVOKABLE QVariantList list(const QString &query, const QVariantMap &where = {}) const;
    Q_INVOKABLE int count(const QString &query, const QVariantMap &where = {}) const;
    Q_INVOKABLE QVariantList search(const QString &text, int limit = 12) const;
    // Every project linked to this one, as {id, link, name, note, twoWay}.
    Q_INVOKABLE QVariantList linksOf(const QString &project) const;

    // Files quick-capture text: straight into a project if it names one, otherwise into the inbox.
    Q_INVOKABLE QVariantMap capture(const QString &text);
    Q_INVOKABLE QVariantMap previewCapture(const QString &text) const;
    Q_INVOKABLE QString fileCapture(const QString &capture, const QString &project, const QString &type);

    static QVariantMap toMap(const Record &r);

signals:
    void revisionChanged();
    void openChanged();
    void failed(const QString &message);

private:
    explicit Workspace(QObject *parent = nullptr);
    static QVariantList toList(const Queries::Found &found);
    QString addToProject(const QString &project, const QString &type, const QString &text, const QString &source);
    QList<QPair<QString, QString>> projectNames() const;

    Store m_store;
    int m_revision = 0;
};
