#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

struct Port {
    int number = 0;
    QString protocol, state, service, product, version;
};

struct Host {
    QString ip, mac, vendor, hostname, os;
    bool up = false;
    QList<Port> ports;
};

struct WifiNetwork {
    bool inUse = false;
    QString ssid, bssid, security;
    int channel = 0, signal = 0;
};

struct Socket {
    QString protocol, state, localAddress, peerAddress, process;
    int localPort = 0, peerPort = 0, pid = 0;
    bool listening() const;
};

// Turns each tool's machine-readable output into plain structs. Kept free of
// QProcess so tests feed it saved output from real runs.
namespace Parse {
QList<Host> nmapXml(const QByteArray &xml, QString *error = nullptr);
// The latest percentage from nmap's --stats-every <taskprogress> lines, or -1.
double nmapProgress(const QByteArray &chunk);

// nmcli -t separates fields with ':' and escapes literal ':' and '\'.
QStringList nmcliFields(const QString &line);
// From `nmcli -t -f IN-USE,SSID,BSSID,CHAN,SIGNAL,SECURITY dev wifi list`.
QList<WifiNetwork> nmcliWifi(const QString &output);

// From `ss -tunapH`.
QList<Socket> ss(const QString &output);
// Splits "192.168.1.5%wlan0:443", "[::1]:631" or "*:*" into address and port.
void splitEndpoint(const QString &endpoint, QString *address, int *port);

// IP to MAC from `ip -j neigh show`, so unprivileged scans still learn MACs.
QHash<QString, QString> ipNeighbours(const QByteArray &json);
}
