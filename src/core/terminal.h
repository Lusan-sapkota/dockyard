#pragma once

#include <QStringList>

namespace dockyard {

// The terminal command line from $TERMINAL, else the first of konsole, gnome-terminal and xterm found, else empty.
QStringList findTerminal();
// Program and arguments that run command inside terminal, which is a command line as findTerminal returns it.
QStringList terminalCommand(const QStringList &terminal, const QStringList &command);
// docker exec arguments for an interactive shell that prefers bash and falls back to sh.
QStringList execShellCommand(const QString &containerId);

}
