#include "scope.h"

#include <QCoreApplication>
#include <QFile>
#include <QNetworkInterface>
#include <QRegularExpression>

static quint32 maskFor(int prefix) {
    return prefix <= 0 ? 0 : prefix >= 32 ? 0xffffffffu : ~((1u << (32 - prefix)) - 1);
}

QHostAddress Subnet::network() const {
    return QHostAddress(address.toIPv4Address() & maskFor(prefix));
}

QString Subnet::cidr() const {
    return network().toString() + "/" + QString::number(prefix);
}

bool Subnet::contains(const QHostAddress &host) const {
    bool ok = false;
    const quint32 value = host.toIPv4Address(&ok);
    return ok && (value & maskFor(prefix)) == (address.toIPv4Address() & maskFor(prefix));
}

bool Scope::isPrivate(const QHostAddress &address) {
    bool ok = false;
    const quint32 v = address.toIPv4Address(&ok);
    if (!ok)
        return false;
    return (v >> 24) == 10                       // 10.0.0.0/8
        || (v >> 20) == ((172u << 4) | 1)        // 172.16.0.0/12
        || (v >> 16) == ((192u << 8) | 168);     // 192.168.0.0/16
}

QList<Subnet> Scope::localSubnets() {
    QList<Subnet> subnets;
    for (const QNetworkInterface &iface : QNetworkInterface::allInterfaces()) {
        const auto flags = iface.flags();
        if (!(flags & QNetworkInterface::IsUp) || !(flags & QNetworkInterface::IsRunning)
            || (flags & QNetworkInterface::IsLoopBack))
            continue;
        for (const QNetworkAddressEntry &entry : iface.addressEntries()) {
            const QHostAddress ip = entry.ip();
            if (ip.protocol() != QAbstractSocket::IPv4Protocol || !isPrivate(ip))
                continue;
            subnets.append({iface.name(), ip, entry.prefixLength(), iface.hardwareAddress().toLower()});
        }
    }
    return subnets;
}

// /proc/net/route prints addresses as the kernel's u32 in host byte order;
// on little-endian machines "0101A8C0" is 192.168.1.1.
static QHostAddress routeAddress(const QString &hex) {
    bool ok = false;
    const quint32 raw = hex.toUInt(&ok, 16);
    if (!ok)
        return {};
    const quint32 value = ((raw & 0xff) << 24) | ((raw & 0xff00) << 8) | ((raw >> 8) & 0xff00) | (raw >> 24);
    return QHostAddress(value);
}

static QStringList defaultRoute(const QString &routeFile) {
    QFile file(routeFile);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    static const QRegularExpression space("\\s+");
    file.readLine(); // header
    while (!file.atEnd()) {
        const QStringList fields = QString::fromUtf8(file.readLine()).trimmed().split(space);
        if (fields.size() >= 3 && fields.at(1) == "00000000")
            return fields;
    }
    return {};
}

QString Scope::defaultInterface(const QString &routeFile) {
    const QStringList route = defaultRoute(routeFile);
    return route.isEmpty() ? QString() : route.at(0);
}

QString Scope::defaultGateway(const QString &routeFile) {
    const QStringList route = defaultRoute(routeFile);
    return route.isEmpty() ? QString() : routeAddress(route.at(2)).toString();
}

bool Scope::primarySubnet(const QList<Subnet> &subnets, const QString &defaultIface, Subnet *out, bool *narrowed) {
    if (subnets.isEmpty())
        return false;
    Subnet chosen = subnets.first();
    for (const Subnet &subnet : subnets)
        if (subnet.interface == defaultIface) {
            chosen = subnet;
            break;
        }
    const bool narrow = chosen.prefix < 22;
    if (narrow)
        chosen.prefix = 24;
    if (narrowed)
        *narrowed = narrow;
    *out = chosen;
    return true;
}

bool Scope::validateTarget(const QString &target, const QList<Subnet> &subnets, QString *error) {
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    // Only dotted IPv4 with an optional prefix: no hostnames, ranges, or
    // anything nmap might read as an option.
    static const QRegularExpression shape(R"(^\d{1,3}(\.\d{1,3}){3}(/\d{1,2})?$)");
    if (!shape.match(target).hasMatch())
        return fail(QCoreApplication::translate("Scope", "%1 is not an IPv4 address or range.").arg(target));

    QHostAddress address;
    int prefix = 32;
    if (target.contains('/')) {
        const auto parsed = QHostAddress::parseSubnet(target);
        if (parsed.first.isNull() || parsed.second < 16 || parsed.second > 32)
            return fail(QCoreApplication::translate("Scope", "%1 is not a range sentry can scan.").arg(target));
        address = parsed.first;
        prefix = parsed.second;
    } else {
        address = QHostAddress(target);
        if (address.isNull())
            return fail(QCoreApplication::translate("Scope", "%1 is not an IPv4 address.").arg(target));
    }

    if (!isPrivate(address))
        return fail(QCoreApplication::translate("Scope", "%1 is not a private address. Sentry only scans "
                                                         "networks this machine is on.").arg(target));
    for (const Subnet &subnet : subnets)
        if (subnet.contains(address) && prefix >= subnet.prefix)
            return true;
    return fail(QCoreApplication::translate("Scope", "%1 is not on a network this machine is connected to.")
                    .arg(target));
}
