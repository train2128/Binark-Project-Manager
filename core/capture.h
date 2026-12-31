#pragma once
#include <QList>
#include <QPair>
#include <QString>

// Understands quick-capture text such as "bug: login is slow" or "@factory request: PDF export".
struct Capture {
    QString text;
    QString type = QStringLiteral("note"); // note, idea, task, bug, feedback, request, upgrade
    QString project;                       // project id, empty if none was named

    // `projects` holds (id, name) pairs.
    static Capture parse(const QString &input, const QList<QPair<QString, QString>> &projects);
};
