#include "parsers.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QXmlStreamReader>

QList<Host> Parse::nmapXml(const QByteArray &xml, QString *error) {
    QList<Host> hosts;
    QXmlStreamReader reader(xml);
    Host host;
    Port port;
    bool inHost = false, inPort = false;
    while (!reader.atEnd()) {
        reader.readNext();
        const auto name = reader.name();
        const auto attr = reader.attributes();
        if (reader.isStartElement()) {
            if (name == u"host") {
                host = Host();
                inHost = true;
            } else if (!inHost) {
                continue;
            } else if (name == u"status") {
                host.up = attr.value("state") == u"up";
            } else if (name == u"address") {
                if (attr.value("addrtype") == u"ipv4") {
                    host.ip = attr.value("addr").toString();
                } else if (attr.value("addrtype") == u"mac") {
                    host.mac = attr.value("addr").toString().toLower();
                    host.vendor = attr.value("vendor").toString();
                }
            } else if (name == u"hostname") {
                if (host.hostname.isEmpty() || attr.value("type") == u"user")
                    host.hostname = attr.value("name").toString();
            } else if (name == u"port") {
                port = Port();
                port.number = attr.value("portid").toInt();
                port.protocol = attr.value("protocol").toString();
                inPort = true;
            } else if (inPort && name == u"state") {
                port.state = attr.value("state").toString();
            } else if (inPort && name == u"service") {
                port.service = attr.value("name").toString();
                port.product = attr.value("product").toString();
                port.version = attr.value("version").toString();
            } else if (name == u"osmatch" && host.os.isEmpty()) {
                host.os = attr.value("name").toString();
            }
        } else if (reader.isEndElement()) {
            if (name == u"port" && inPort) {
                if (port.state == u"open" || port.state == u"open|filtered")
                    host.ports.append(port);
                inPort = false;
            } else if (name == u"host" && inHost) {
                if (!host.ip.isEmpty())
                    hosts.append(host);
                inHost = false;
            }
        }
    }
    // nmap's XML is only complete once it exits; a premature end with hosts
    // already read still returns them.
    if (reader.hasError() && reader.error() != QXmlStreamReader::PrematureEndOfDocumentError && error)
        *error = reader.errorString();
    return hosts;
}

double Parse::nmapProgress(const QByteArray &chunk) {
    static const QRegularExpression progress(R"re(<taskprogress[^>]*percent="([0-9.]+)")re");
    double last = -1;
    auto it = progress.globalMatch(QString::fromUtf8(chunk));
    while (it.hasNext())
        last = it.next().captured(1).toDouble();
    return last;
}

QStringList Parse::nmcliFields(const QString &line) {
    QStringList fields;
    QString current;
    for (qsizetype i = 0; i < line.size(); ++i) {
        const QChar c = line.at(i);
        if (c == '\\' && i + 1 < line.size()) {
            current += line.at(++i);
        } else if (c == ':') {
            fields.append(current);
            current.clear();
        } else {
            current += c;
        }
    }
    fields.append(current);
    return fields;
}

QList<WifiNetwork> Parse::nmcliWifi(const QString &output) {
    QList<WifiNetwork> networks;
    for (const QString &line : output.split('\n', Qt::SkipEmptyParts)) {
        const QStringList f = nmcliFields(line);
        if (f.size() < 6)
            continue;
        WifiNetwork network;
        network.inUse = f.at(0).trimmed() == "*";
        network.ssid = f.at(1);
        network.bssid = f.at(2).toLower();
        network.channel = f.at(3).toInt();
        network.signal = f.at(4).toInt();
        network.security = f.at(5).trimmed() == "--" ? QString() : f.at(5).trimmed();
        networks.append(network);
    }
    return networks;
}

bool Socket::listening() const {
    return state == "LISTEN" || (protocol == "udp" && state == "UNCONN" && peerPort == 0);
}

void Parse::splitEndpoint(const QString &endpoint, QString *address, int *port) {
    const qsizetype colon = endpoint.lastIndexOf(':');
    QString host = colon < 0 ? endpoint : endpoint.left(colon);
    const QString portText = colon < 0 ? QString() : endpoint.mid(colon + 1);
    if (host.startsWith('[') && host.endsWith(']'))
        host = host.mid(1, host.size() - 2);
    const qsizetype percent = host.indexOf('%');
    if (percent >= 0)
        host = host.left(percent);
    *address = host;
    *port = portText.toInt(); // "*" becomes 0
}

QList<Socket> Parse::ss(const QString &output) {
    QList<Socket> sockets;
    static const QRegularExpression space("\\s+");
    static const QRegularExpression user(R"re(\(\("([^"]+)",pid=(\d+))re");
    for (const QString &line : output.split('\n', Qt::SkipEmptyParts)) {
        const QStringList f = line.trimmed().split(space);
        if (f.size() < 6 || (f.at(0) != "tcp" && f.at(0) != "udp"))
            continue;
        Socket socket;
        socket.protocol = f.at(0);
        socket.state = f.at(1);
        splitEndpoint(f.at(4), &socket.localAddress, &socket.localPort);
        splitEndpoint(f.at(5), &socket.peerAddress, &socket.peerPort);
        if (f.size() > 6) {
            const auto match = user.match(f.mid(6).join(' '));
            if (match.hasMatch()) {
                socket.process = match.captured(1);
                socket.pid = match.captured(2).toInt();
            }
        }
        sockets.append(socket);
    }
    return sockets;
}

QHash<QString, QString> Parse::ipNeighbours(const QByteArray &json) {
    QHash<QString, QString> macs;
    for (const QJsonValue &value : QJsonDocument::fromJson(json).array()) {
        const QJsonObject entry = value.toObject();
        const QString mac = entry.value("lladdr").toString().toLower();
        const QString ip = entry.value("dst").toString();
        const QJsonArray states = entry.value("state").toArray();
        if (mac.isEmpty() || ip.contains(':') || states.contains("FAILED") || states.contains("INCOMPLETE"))
            continue;
        macs.insert(ip, mac);
    }
    return macs;
}
