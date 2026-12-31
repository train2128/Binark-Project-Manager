#pragma once
#include <QString>

// Builds the shell command that reopens a Claude Code session in a project's folder.
// Paths and ids are quoted for the target shell, so spaces and symbols are safe.
namespace Commands {
enum Shell { Bash, Cmd, PowerShell };
QString resume(Shell shell, const QString &path, const QString &session);
// Finds the session in what was pasted: the whole command, with or without cd, or just the id.
QString sessionId(const QString &pasted);
QString quote(Shell shell, const QString &text);
QString expandHome(const QString &path);
}
