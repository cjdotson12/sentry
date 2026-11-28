#pragma once

#include <QHostAddress>
#include <QList>
#include <QString>

// One IPv4 network this machine is on.
struct Subnet {
    QString interface;
    QHostAddress address; // this machine's address on it
    int prefix = 0;
    QString hardwareAddress;

    QHostAddress network() const;
    QString cidr() const;
    bool contains(const QHostAddress &host) const;
};

// What sentry is allowed to scan: only private IPv4 addresses on networks
// this machine is directly connected to. The GUI uses it to pick a target and
// the root helper uses the same code to refuse anything else, so a bug or a
// hostile caller cannot point a privileged scan at someone else's network.
namespace Scope {
bool isPrivate(const QHostAddress &address);
QList<Subnet> localSubnets();

// The interface and gateway of the default route, from /proc/net/route.
QString defaultInterface(const QString &routeFile = "/proc/net/route");
QString defaultGateway(const QString &routeFile = "/proc/net/route");

// The subnet to scan: the default route's, else the first private one. A
// network larger than a /22 is narrowed to the /24 around this machine, so a
// scan stays minutes long rather than hours.
bool primarySubnet(const QList<Subnet> &subnets, const QString &defaultInterface, Subnet *out,
                   bool *narrowed = nullptr);

// An IPv4 address or CIDR range, private and inside one of `subnets`.
bool validateTarget(const QString &target, const QList<Subnet> &subnets, QString *error = nullptr);
}
