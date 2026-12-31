#include "commands.h"

#include <QDir>
#include <QRegularExpression>

namespace Commands {

static QString oneLine(QString s)
{
    static const QRegularExpression control(QStringLiteral("[\\x00-\\x1f\\x7f]"));
    return s.remove(control).trimmed();
}

QString quote(Shell shell, const QString &raw)
{
    static const QRegularExpression plain(QStringLiteral("\\A[A-Za-z0-9_./:\\\\@+,=-]+\\z"));
    static const QRegularExpression plainUnix(QStringLiteral("\\A[A-Za-z0-9_./:@+,=-]+\\z"));
    QString s = oneLine(raw);
    if ((shell == Bash ? plainUnix : plain).match(s).hasMatch())
        return s;
    switch (shell) {
    case Bash:
        return QLatin1Char('\'') + s.replace(QLatin1String("'"), QLatin1String("'\\''")) + QLatin1Char('\'');
    case PowerShell:
        return QLatin1Char('\'') + s.replace(QLatin1String("'"), QLatin1String("''")) + QLatin1Char('\'');
    case Cmd:
        // cmd has no way to escape these inside quotes, and Windows paths cannot contain a quote.
        s.remove(QLatin1Char('"')).remove(QLatin1Char('%'));
        return QLatin1Char('"') + s + QLatin1Char('"');
    }
    return s;
}

QString resume(Shell shell, const QString &rawPath, const QString &session)
{
    const QString path = oneLine(rawPath);
    const QString claude = QStringLiteral("claude --resume ") + quote(shell, session);
    if (path.isEmpty())
        return claude;
    if (shell == Bash) {
        // Keep a leading ~ outside the quotes so the shell still expands it.
        if (path == QLatin1String("~") || path == QLatin1String("~/"))
            return QStringLiteral("cd ~ && ") + claude;
        if (path.startsWith(QLatin1String("~/")))
            return QStringLiteral("cd ~/") + quote(shell, path.mid(2)) + QStringLiteral(" && ") + claude;
        return QStringLiteral("cd ") + quote(shell, path) + QStringLiteral(" && ") + claude;
    }
    if (shell == Cmd)
        return QStringLiteral("cd /d ") + quote(shell, path) + QStringLiteral(" && ") + claude;
    return QStringLiteral("Set-Location -LiteralPath ") + quote(shell, path) + QStringLiteral("; ") + claude;
}

QString sessionId(const QString &pasted)
{
    static const QRegularExpression option(QStringLiteral("(?:^|\\s)(?:--resume|-r)(?:\\s+|=)(?:\"([^\"]+)\"|'([^']+)'|([^\\s;&|\"'-][^\\s;&|\"']*))"));
    static const QRegularExpression uuid(QStringLiteral("[0-9a-fA-F]{8}(?:-[0-9a-fA-F]{4}){3}-[0-9a-fA-F]{12}"));
    if (const auto m = option.match(pasted); m.hasMatch())
        return oneLine(m.captured(1) + m.captured(2) + m.captured(3));
    return uuid.match(pasted).captured();
}

QString expandHome(const QString &path)
{
    if (path == QLatin1String("~"))
        return QDir::homePath();
    if (path.startsWith(QLatin1String("~/")) || path.startsWith(QLatin1String("~\\")))
        return QDir::homePath() + path.mid(1);
    return path;
}

}
