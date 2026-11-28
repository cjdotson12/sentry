// sentry-helper: the only part of sentry that runs as root, through pkexec.
//
// It accepts two fixed requests, builds the nmap command line itself, and
// refuses any target that isn't a private address on a network this machine
// is connected to. Nothing from the caller is passed to nmap except targets
// that passed that check.
//
//   sentry-helper discover <cidr>
//   sentry-helper detail <ip> [<ip>...]

#include <QCoreApplication>
#include <QStringList>
#include <cstdio>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

#include "nmapargs.h"
#include "scope.h"

// A fixed path, so a PATH entry can't swap in another program as root.
static const char *kNmap = "/usr/bin/nmap";
static constexpr int kMaxTargets = 256;

static int refuse(const QString &message) {
    std::fprintf(stderr, "sentry-helper: %s\n", qPrintable(message));
    return 2;
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments().mid(1);
    if (args.size() < 2)
        return refuse("usage: sentry-helper discover <cidr> | detail <ip>...");

    const QString request = args.first();
    const QStringList targets = args.mid(1);
    const QList<Subnet> subnets = Scope::localSubnets();

    QStringList nmapArgs;
    if (request == "discover") {
        if (targets.size() != 1 || !targets.first().contains('/'))
            return refuse("discover takes one CIDR range");
        QString error;
        if (!Scope::validateTarget(targets.first(), subnets, &error))
            return refuse(error);
        nmapArgs = NmapArgs::discover(targets.first());
    } else if (request == "detail") {
        if (targets.size() > kMaxTargets)
            return refuse(QString("detail takes at most %1 addresses").arg(kMaxTargets));
        for (const QString &target : targets) {
            QString error;
            if (target.contains('/') || !Scope::validateTarget(target, subnets, &error))
                return refuse(error.isEmpty() ? target + " is not a single address" : error);
        }
        nmapArgs = NmapArgs::detail(targets, geteuid() == 0);
    } else {
        return refuse("unknown request " + request);
    }

    // Run nmap as a child rather than replacing this process: once pkexec has
    // made it root, the caller can't signal it. Instead the caller closes
    // stdin to cancel, and the helper stops nmap when it sees that.
    QList<QByteArray> storage{kNmap};
    for (const QString &arg : nmapArgs)
        storage.append(arg.toUtf8());
    std::vector<char *> argvOut;
    for (QByteArray &arg : storage)
        argvOut.push_back(arg.data());
    argvOut.push_back(nullptr);
    std::fflush(stdout);

    const pid_t child = fork();
    if (child < 0)
        return refuse("couldn't start nmap");
    if (child == 0) {
        // nmap gets no stdin; the helper's own stdin is the cancel signal.
        const int null = open("/dev/null", O_RDONLY);
        if (null >= 0)
            dup2(null, STDIN_FILENO);
        execv(kNmap, argvOut.data());
        _exit(3); // not 126 or 127, which the caller reads as pkexec refusing
    }

    for (;;) {
        int status = 0;
        const pid_t done = waitpid(child, &status, WNOHANG);
        if (done == child)
            return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
        pollfd input{STDIN_FILENO, POLLIN, 0};
        if (poll(&input, 1, 200) > 0) {
            char buffer[64];
            const ssize_t got = (input.revents & POLLIN) ? read(STDIN_FILENO, buffer, sizeof buffer) : 0;
            if (got <= 0) {
                kill(child, SIGTERM);
                waitpid(child, &status, 0);
                return refuse("cancelled");
            }
        }
    }
}
