#include "history.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

History::History(const QString &directory, QObject *parent)
    : QObject(parent),
      m_directory(directory.isEmpty()
                      ? QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/sentry/scans"
                      : directory) {
    loadLast();
}

// A MAC identifies a device across address changes; without one (a scan
// that couldn't see MACs) the IP is the best there is.
QString History::deviceId(const QString &ip, const QString &mac) {
    return mac.isEmpty() ? "ip:" + ip : mac.toLower();
}

static QStringList scanFiles(const QString &directory) {
    QStringList files = QDir(directory).entryList({"*.json"}, QDir::Files, QDir::Name);
    return files; // names are timestamps, so oldest first
}

static QJsonObject readScan(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}

QSet<QString> History::known() const {
    QSet<QString> ids;
    for (const QString &name : scanFiles(m_directory))
        for (const QJsonValue &device : readScan(m_directory + "/" + name).value("devices").toArray()) {
            const QJsonObject d = device.toObject();
            ids.insert(deviceId(d.value("ip").toString(), d.value("mac").toString()));
        }
    return ids;
}

void History::loadLast() {
    const QStringList files = scanFiles(m_directory);
    QVariantMap last;
    if (!files.isEmpty()) {
        const QJsonObject scan = readScan(m_directory + "/" + files.last());
        last = {{"time", QDateTime::fromString(scan.value("time").toString(), Qt::ISODate)},
                {"subnet", scan.value("subnet").toString()},
                {"deviceCount", scan.value("devices").toArray().size()},
                {"newCount", scan.value("newCount").toInt()}};
    }
    if (last != m_last) {
        m_last = last;
        emit changed();
    }
}

bool History::save(const QString &subnet, const QList<Host> &hosts, int newCount, const QDateTime &when, int keep) {
    const QDateTime time = when.isValid() ? when : QDateTime::currentDateTime();
    QJsonArray devices;
    for (const Host &host : hosts) {
        QJsonArray ports;
        for (const Port &port : host.ports)
            ports.append(QJsonObject{{"number", port.number}, {"protocol", port.protocol},
                                     {"service", port.service}, {"product", port.product},
                                     {"version", port.version}});
        devices.append(QJsonObject{{"ip", host.ip}, {"mac", host.mac}, {"vendor", host.vendor},
                                   {"hostname", host.hostname}, {"os", host.os}, {"ports", ports}});
    }
    const QJsonObject scan{{"time", time.toString(Qt::ISODate)}, {"subnet", subnet},
                           {"newCount", newCount}, {"devices", devices}};

    if (!QDir().mkpath(m_directory))
        return false;
    QSaveFile file(m_directory + "/" + time.toString("yyyyMMdd-HHmmss") + ".json");
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(scan).toJson()) < 0 || !file.commit())
        return false;

    QStringList files = scanFiles(m_directory);
    while (files.size() > keep)
        QFile::remove(m_directory + "/" + files.takeFirst());
    loadLast();
    return true;
}
