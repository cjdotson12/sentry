#include "wifimonitor.h"

#include <QMap>
#include <algorithm>

#include "keyedlistmodel.h"

static const QStringList kArgs{"-t", "-f", "IN-USE,SSID,BSSID,CHAN,SIGNAL,SECURITY", "dev", "wifi", "list",
                               "--rescan", "auto"};

WifiMonitor::WifiMonitor(QObject *parent)
    : QObject(parent),
      m_networks(new KeyedListModel("bssid", {"bssid", "ssid", "channel", "band", "signal", "security",
                                              "inUse", "kind", "securityName", "risk", "text"},
                                    this)) {
    connect(&m_process, &QProcess::finished, this, &WifiMonitor::onFinished);
    connect(&m_process, &QProcess::stateChanged, this, &WifiMonitor::busyChanged);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        m_error = tr("Sentry needs NetworkManager (nmcli) to survey Wi-Fi, and it isn't installed.");
        emit changed();
        emit finished(false);
    });
}

WifiMonitor::~WifiMonitor() {
    if (m_process.state() != QProcess::NotRunning) {
        m_process.kill();
        m_process.waitForFinished(1000);
    }
}

QObject *WifiMonitor::networks() const { return m_networks; }
QVariantList WifiMonitor::networkList() const { return m_networks->items(); }

QString WifiMonitor::command() const {
    return "nmcli " + kArgs.join(' ');
}

void WifiMonitor::refresh() {
    if (busy())
        return;
    m_process.start("nmcli", kArgs);
}

void WifiMonitor::onFinished(int code, QProcess::ExitStatus status) {
    const QString output = QString::fromUtf8(m_process.readAllStandardOutput());
    const QString errors = QString::fromUtf8(m_process.readAllStandardError()).trimmed();
    QString error;
    QList<WifiNetwork> networks;
    if (status != QProcess::NormalExit || code != 0) {
        error = errors.isEmpty() ? tr("nmcli exited with code %1.").arg(code) : errors;
    } else {
        networks = Parse::nmcliWifi(output);
        if (networks.isEmpty()) {
            // Tell "radio off" apart from "nothing in range".
            QProcess radio;
            radio.start("nmcli", {"radio", "wifi"});
            const bool off = radio.waitForFinished(2000)
                             && QString::fromUtf8(radio.readAllStandardOutput()).trimmed() == "disabled";
            error = off ? tr("Wi-Fi is turned off.") : tr("No Wi-Fi networks in range.");
        }
    }

    m_networks->update(describe(networks));
    m_channels = channelUse(networks);
    m_current.clear();
    for (const QVariant &row : m_networks->items())
        if (row.toMap().value("inUse").toBool())
            m_current = row.toMap();
    m_error = error;
    emit changed();
    emit finished(error.isEmpty() || !networks.isEmpty());
}

QVariantList WifiMonitor::describe(const QList<WifiNetwork> &networks) const {
    QList<WifiNetwork> sorted = networks;
    std::stable_sort(sorted.begin(), sorted.end(), [](const WifiNetwork &a, const WifiNetwork &b) {
        if (a.inUse != b.inUse)
            return a.inUse;
        return a.signal > b.signal;
    });
    QVariantList rows;
    for (const WifiNetwork &n : sorted) {
        const QVariantMap security = m_explain.wifiSecurity(n.security);
        rows.append(QVariantMap{{"bssid", n.bssid}, {"ssid", n.ssid}, {"channel", n.channel},
                                {"band", bandOf(n.channel)}, {"signal", n.signal}, {"security", n.security},
                                {"inUse", n.inUse}, {"kind", security.value("kind")},
                                {"securityName", security.value("name")}, {"risk", security.value("risk")},
                                {"text", security.value("text")}});
    }
    return rows;
}

// How many access points share each channel, which is what makes Wi-Fi slow
// in apartment buildings.
QVariantList WifiMonitor::channelUse(const QList<WifiNetwork> &networks) {
    QMap<int, int> counts;
    QMap<int, bool> mine;
    for (const WifiNetwork &n : networks) {
        if (n.channel <= 0)
            continue;
        ++counts[n.channel];
        if (n.inUse)
            mine[n.channel] = true;
    }
    QVariantList list;
    for (auto it = counts.cbegin(); it != counts.cend(); ++it)
        list.append(QVariantMap{{"channel", it.key()}, {"count", it.value()}, {"band", bandOf(it.key())},
                                {"inUse", mine.value(it.key())}});
    return list;
}
