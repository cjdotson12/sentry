#pragma once

#include <QStringList>

// The only nmap command lines sentry runs. The GUI and the root helper both
// build them here, so the command shown to the user is the one that runs.
namespace NmapArgs {

// Which devices are up. As root nmap uses ARP on the local network, which
// also finds devices that ignore pings, and reports their MACs.
inline QStringList discover(const QString &cidr) {
    return {"-sn", "-T4", "--stats-every", "2s", "-oX", "-", cidr};
}

// Open ports and services on the top 100 ports. As root a SYN scan with OS
// detection; otherwise a connect scan, which needs no privileges.
inline QStringList detail(const QStringList &ips, bool privileged) {
    QStringList args = privileged ? QStringList{"-sS", "-O", "--osscan-guess"} : QStringList{"-sT"};
    args << "-sV" << "--version-light" << "--top-ports" << "100" << "-T4"
         << "--stats-every" << "2s" << "-oX" << "-";
    args << ips;
    return args;
}

}
