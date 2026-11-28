#pragma once

#include <QStringList>

// Commands that need no display, so scripts and agents can use sentry too:
//
//   sentry scan [--admin] [--json]   devices on this machine's network
//   sentry wifi [--json]             nearby Wi-Fi networks
//   sentry connections [--json]      connections and listening ports
//
// Each exits 0 on success and 1 on failure, with errors on stderr.
namespace Cli {
// True when `args` (without the program name) asks for a headless command.
bool isCommand(const QStringList &args);
int run(const QStringList &args);
void printHelp();
}
