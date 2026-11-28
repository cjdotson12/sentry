#include "cli.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>

#include "history.h"
#include "keyedlistmodel.h"
#include "scanner.h"
#include "trafficmonitor.h"
#include "wifimonitor.h"

static QTextStream out(stdout), err(stderr);

bool Cli::isCommand(const QStringList &args) {
    if (args.isEmpty())
        return false;
    static const QStringList commands{"scan", "wifi", "connections", "help", "--help", "-h", "--version"};
    return commands.contains(args.first());
}

void Cli::printHelp() {
    out << "sentry: see what's on your network and what this machine talks to.\n\n"
           "Usage:\n"
           "  sentry                         open the app\n"
           "  sentry scan [--admin] [--json] devices on this machine's network and what they expose\n"
           "  sentry wifi [--json]           nearby Wi-Fi networks and how safe they are\n"
           "  sentry connections [--json]    connections and listening ports\n\n"
           "--admin asks for admin rights (polkit) for OS detection and quiet devices.\n"
           "Sentry only scans private networks this machine is connected to.\n";
    out.flush();
}

static int printJson(const QJsonValue &value) {
    out << QJsonDocument(value.isArray() ? QJsonDocument(value.toArray()) : QJsonDocument(value.toObject()))
               .toJson(QJsonDocument::Indented);
    out.flush();
    return 0;
}

static QJsonArray toJson(const QVariantList &rows) {
    return QJsonArray::fromVariantList(rows);
}

static int scan(bool admin, bool json) {
    History history;
    Scanner scanner(&history);
    scanner.setElevated(admin);
    QEventLoop loop;
    bool ok = false;
    QObject::connect(&scanner, &Scanner::finished, &loop, [&](bool result) {
        ok = result;
        loop.quit();
    });
    if (!json) {
        auto *activity = qobject_cast<KeyedListModel *>(scanner.activity());
        QObject::connect(activity, &QAbstractItemModel::rowsInserted, &loop, [&, activity](auto, int, int last) {
            err << activity->get(last).value("text").toString() << "\n";
            err.flush();
        });
    }
    scanner.scan();
    if (scanner.busy())
        loop.exec();
    if (!ok) {
        err << (scanner.error().isEmpty() ? QString("Scan failed.") : scanner.error()) << "\n";
        return 1;
    }

    const QVariantList devices = scanner.deviceList();
    if (json)
        return printJson(QJsonObject{{"subnet", scanner.subnet()}, {"gateway", scanner.gateway()},
                                     {"devices", toJson(devices)}});
    for (const QVariant &value : devices) {
        const QVariantMap d = value.toMap();
        out << QString("%1  %2  %3%4\n")
                   .arg(d.value("ip").toString(), -15)
                   .arg(d.value("label").toString(), -32)
                   .arg(d.value("risk").toString().toUpper(), -6)
                   .arg(d.value("isNew").toBool() ? "  NEW" : "");
        for (const QVariant &p : d.value("ports").toList()) {
            const QVariantMap port = p.toMap();
            out << QString("    %1/%2  %3\n").arg(port.value("number").toString(), port.value("protocol").toString(),
                                               port.value("name").toString());
        }
    }
    out.flush();
    return 0;
}

static int wifi(bool json) {
    WifiMonitor monitor;
    QEventLoop loop;
    QObject::connect(&monitor, &WifiMonitor::finished, &loop, &QEventLoop::quit);
    monitor.refresh();
    if (monitor.busy())
        loop.exec();
    if (!monitor.error().isEmpty() && monitor.networkList().isEmpty()) {
        err << monitor.error() << "\n";
        return 1;
    }
    if (json)
        return printJson(QJsonObject{{"networks", toJson(monitor.networkList())},
                                     {"channels", toJson(monitor.channels())}});
    for (const QVariant &value : monitor.networkList()) {
        const QVariantMap n = value.toMap();
        out << QString("%1 %2  ch %3  %4%  %5\n")
                   .arg(n.value("inUse").toBool() ? "*" : " ")
                   .arg(n.value("ssid").toString().isEmpty() ? "(hidden)" : n.value("ssid").toString(), -28)
                   .arg(n.value("channel").toInt(), 3)
                   .arg(n.value("signal").toInt(), 3)
                   .arg(n.value("securityName").toString());
    }
    out.flush();
    return 0;
}

static int connections(bool json) {
    TrafficMonitor monitor;
    QEventLoop loop;
    bool ok = false;
    QObject::connect(&monitor, &TrafficMonitor::finished, &loop, [&](bool result) {
        ok = result;
        loop.quit();
    });
    monitor.refresh();
    loop.exec();
    if (!ok) {
        err << monitor.error() << "\n";
        return 1;
    }
    if (json)
        return printJson(QJsonObject{{"connections", toJson(monitor.connectionList())},
                                     {"listening", toJson(monitor.listeningList())}});
    out << "Listening:\n";
    for (const QVariant &value : monitor.listeningList()) {
        const QVariantMap l = value.toMap();
        out << QString("  %1 %2:%3  %4  %5\n").arg(l.value("protocol").toString(), l.value("address").toString(),
                                                 l.value("port").toString(), l.value("process").toString(),
                                                 l.value("exposed").toBool() ? "network" : "this machine only");
    }
    out << "Connections:\n";
    for (const QVariant &value : monitor.connectionList()) {
        const QVariantMap c = value.toMap();
        out << QString("  %1  %2:%3  %4%5\n").arg(c.value("process").toString(), -20)
                   .arg(c.value("peerAddress").toString(), c.value("peerPort").toString(),
                        c.value("reach").toString(), c.value("unusual").toBool() ? "  UNUSUAL PORT" : "");
    }
    out.flush();
    return 0;
}

int Cli::run(const QStringList &args) {
    const QString command = args.value(0);
    const bool json = args.contains("--json");
    for (const QString &arg : args.mid(1))
        if (arg != "--json" && !(command == "scan" && arg == "--admin")) {
            err << "sentry: unknown option " << arg << "\n";
            return 1;
        }
    if (command == "--version") {
        out << QCoreApplication::applicationVersion() << "\n";
        return 0;
    }
    if (command == "scan")
        return scan(args.contains("--admin"), json);
    if (command == "wifi")
        return wifi(json);
    if (command == "connections")
        return connections(json);
    printHelp();
    return 0;
}
