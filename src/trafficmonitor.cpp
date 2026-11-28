#include "trafficmonitor.h"

#include <QHostAddress>
#include <QHostInfo>
#include <algorithm>

#include "keyedlistmodel.h"
#include "scope.h"

TrafficMonitor::TrafficMonitor(QObject *parent)
    : QObject(parent),
      m_connections(new KeyedListModel("id", {"id", "protocol", "state", "process", "pid", "peerAddress",
                                              "peerHost", "peerPort", "service", "reach", "unusual", "count"},
                                       this)),
      m_listening(new KeyedListModel("id", {"id", "protocol", "process", "address", "port", "name", "risk",
                                            "text", "exposed"},
                                     this)) {
    m_timer.setInterval(2000);
    connect(&m_timer, &QTimer::timeout, this, &TrafficMonitor::refresh);
    connect(&m_process, &QProcess::finished, this, &TrafficMonitor::onFinished);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        m_error = tr("Sentry needs ss (from iproute2) to list connections, and it isn't installed.");
        emit changed();
        emit finished(false);
    });
}

TrafficMonitor::~TrafficMonitor() {
    if (m_process.state() != QProcess::NotRunning) {
        m_process.kill();
        m_process.waitForFinished(1000);
    }
}

QObject *TrafficMonitor::connections() const { return m_connections; }
QObject *TrafficMonitor::listening() const { return m_listening; }
QVariantList TrafficMonitor::connectionList() const { return m_connections->items(); }
QVariantList TrafficMonitor::listeningList() const { return m_listening->items(); }

void TrafficMonitor::setActive(bool active) {
    if (active == this->active())
        return;
    if (active) {
        m_timer.start();
        refresh();
    } else {
        m_timer.stop();
    }
    emit activeChanged();
}

void TrafficMonitor::refresh() {
    if (m_process.state() != QProcess::NotRunning)
        return;
    m_process.start("ss", {"-tunapH"});
}

void TrafficMonitor::onFinished(int code, QProcess::ExitStatus status) {
    const QString output = QString::fromUtf8(m_process.readAllStandardOutput());
    if (status != QProcess::NormalExit || code != 0) {
        m_error = tr("ss exited with code %1.").arg(code);
        emit changed();
        emit finished(false);
        return;
    }
    m_error.clear();
    apply(Parse::ss(output));
    emit finished(true);
}

QString TrafficMonitor::reach(const QString &address) {
    const QHostAddress host(address);
    if (address.isEmpty() || address == "*" || host.isLoopback())
        return "this machine";
    if (Scope::isPrivate(host) || host.isLinkLocal() || host.isUniqueLocalUnicast())
        return "local network";
    return "internet";
}

// Ports that ordinary apps use to talk to the internet: the web, mail, DNS,
// time, VPNs, chat and calls. Anything else is worth a second look.
bool TrafficMonitor::isCommonPort(int port) {
    static const QSet<int> common{22,   53,   80,   123,  143,  443,  465,  587,  853,  993,  995,
                                  1194, 3478, 5222, 5223, 5228, 8080, 8443, 9418, 19302, 51820};
    return common.contains(port);
}

QString TrafficMonitor::hostName(const QString &address) {
    if (m_names.contains(address))
        return m_names.value(address);
    if (!m_pendingLookups.contains(address) && reach(address) != "this machine") {
        m_pendingLookups.insert(address);
        QHostInfo::lookupHost(address, this, [this, address](const QHostInfo &info) {
            m_pendingLookups.remove(address);
            QString name = info.error() == QHostInfo::NoError && info.hostName() != address
                               ? info.hostName() : QString();
            // systemd-resolved's name for the default gateway.
            if (name == "_gateway")
                name = tr("router");
            m_names.insert(address, name);
        });
    }
    return {};
}

void TrafficMonitor::apply(const QList<Socket> &sockets) {
    QVariantList connections, listening;
    QHash<QString, QVariantMap> rows;
    int unusual = 0, exposed = 0;
    for (const Socket &s : sockets) {
        const QString process = s.process.isEmpty() ? tr("(system service)") : s.process;
        if (s.listening()) {
            const bool isExposed = reach(s.localAddress) != "this machine";
            const QVariantMap explained = m_explain.port(s.localPort, s.protocol, {});
            const QString id = s.protocol + "|" + s.localAddress + "|" + QString::number(s.localPort);
            listening.append(QVariantMap{{"id", id}, {"protocol", s.protocol}, {"process", process},
                                         {"address", s.localAddress}, {"port", s.localPort},
                                         {"name", explained.value("name")},
                                         {"risk", isExposed ? explained.value("risk") : QVariant("info")},
                                         {"text", explained.value("text")}, {"exposed", isExposed}});
            exposed += isExposed;
            continue;
        }
        if (s.peerPort == 0 || reach(s.peerAddress) == "this machine")
            continue; // loopback chatter between this machine's own apps
        // Only live connections: closed ones linger in TIME-WAIT for a minute
        // and would bury the list in duplicates.
        if (s.state != "ESTAB" && s.state != "SYN-SENT")
            continue;
        // One row per app and destination, with a count, rather than a row
        // per socket: a browser opens many to the same server.
        const QString id = s.protocol + "|" + process + "|" + s.peerAddress + ":" + QString::number(s.peerPort);
        if (rows.contains(id)) {
            QVariantMap &row = rows[id];
            row["count"] = row.value("count").toInt() + 1;
            continue;
        }
        const QString where = reach(s.peerAddress);
        const bool isUnusual = where == "internet" && !isCommonPort(s.peerPort);
        rows.insert(id, QVariantMap{
            {"id", id}, {"protocol", s.protocol}, {"state", s.state}, {"process", process}, {"pid", s.pid},
            {"peerAddress", s.peerAddress}, {"peerHost", hostName(s.peerAddress)}, {"peerPort", s.peerPort},
            {"service", m_explain.port(s.peerPort, s.protocol, {}).value("name")}, {"reach", where},
            {"unusual", isUnusual}, {"count", 1}});
        unusual += isUnusual;
    }
    for (const QVariantMap &row : rows)
        connections.append(row);

    // Grouped by app, so the view can show one heading per process.
    auto byProcess = [](const QVariant &a, const QVariant &b) {
        const QVariantMap x = a.toMap(), y = b.toMap();
        const int c = QString::compare(x.value("process").toString(), y.value("process").toString(),
                                       Qt::CaseInsensitive);
        return c != 0 ? c < 0 : x.value("id").toString() < y.value("id").toString();
    };
    std::sort(connections.begin(), connections.end(), byProcess);
    std::sort(listening.begin(), listening.end(), [](const QVariant &a, const QVariant &b) {
        const QVariantMap x = a.toMap(), y = b.toMap();
        if (x.value("exposed") != y.value("exposed"))
            return x.value("exposed").toBool();
        return x.value("port").toInt() < y.value("port").toInt();
    });

    m_connections->update(connections);
    m_listening->update(listening);
    m_unusual = unusual;
    m_exposed = exposed;
    emit changed();
}
