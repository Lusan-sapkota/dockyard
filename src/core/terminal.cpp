#include "terminal.h"

#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

namespace dockyard {

QStringList findTerminal()
{
    const QStringList fromEnv = QProcess::splitCommand(qEnvironmentVariable("TERMINAL"));
    if (!fromEnv.isEmpty() && !QStandardPaths::findExecutable(fromEnv.first()).isEmpty())
        return fromEnv;
    for (const QString &name : {"konsole", "gnome-terminal", "xterm"}) {
        if (!QStandardPaths::findExecutable(name).isEmpty())
            return {name};
    }
    return {};
}

QStringList terminalCommand(const QStringList &terminal, const QStringList &command)
{
    if (terminal.isEmpty())
        return {};
    const QString name = QFileInfo(terminal.first()).fileName();
    // Most terminals take the command after -e, these ones after -- or with no flag at all.
    QStringList separator{"-e"};
    if (name == "gnome-terminal" || name == "kgx" || name == "ptyxis")
        separator = {"--"};
    else if (name == "kitty")
        separator = {};
    else if (name == "wezterm")
        separator = {"start", "--"};
    return terminal + separator + command;
}

QStringList execShellCommand(const QString &containerId)
{
    return {"docker", "exec", "-it", containerId, "sh", "-c", "command -v bash >/dev/null && exec bash || exec sh"};
}

}
