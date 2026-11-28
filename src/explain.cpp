#include "explain.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>

static QJsonObject readCatalog(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}

// Catalog text is English source text, so the Translator finds it the same
// way it finds a qsTr() string.
static QString tr(const QString &text) {
    return QCoreApplication::translate("catalog", text.toUtf8().constData());
}

static QVariantMap entry(const QJsonObject &object) {
    return {{"name", tr(object.value("name").toString())},
            {"risk", object.value("risk").toString("info")},
            {"text", tr(object.value("text").toString())}};
}

Explain::Explain(const QString &directory) {
    const QJsonObject ports = readCatalog(directory + "/ports.json");
    m_ports = ports.value("ports").toObject();
    m_services = ports.value("services").toObject();
    m_wifi = readCatalog(directory + "/wifi.json");
}

QVariantMap Explain::port(int number, const QString &protocol, const QString &service) const {
    const QString key = QString::number(number) + "/" + protocol;
    if (m_ports.contains(key))
        return entry(m_ports.value(key).toObject());
    if (m_services.contains(service))
        return entry(m_services.value(service).toObject());
    const QString name = service.isEmpty() || service == "unknown"
                             ? QCoreApplication::translate("catalog", "Unknown service")
                             : service;
    return {{"name", name},
            {"risk", "info"},
            {"text", QCoreApplication::translate("catalog", "Sentry has no description for this one yet. If you "
                                                            "don't recognize it, find out which app opened it.")}};
}

QVariantMap Explain::wifiSecurity(const QString &security) const {
    const QString s = security.toUpper();
    QString key;
    if (s.isEmpty())
        key = "open";
    else if (s.contains("WEP"))
        key = "wep";
    else if (s.contains("802.1X"))
        key = "enterprise";
    else if (s.contains("WPA3") || s.contains("SAE"))
        key = s.contains("WPA2") ? "wpa2-wpa3" : "wpa3";
    else if (s.contains("WPA2"))
        key = "wpa2";
    else
        key = "wpa1";
    QVariantMap result = entry(m_wifi.value(key).toObject());
    result.insert("kind", key);
    return result;
}

int Explain::riskRank(const QString &risk) {
    if (risk == "high")
        return 3;
    if (risk == "medium")
        return 2;
    if (risk == "low")
        return 1;
    return 0;
}

QString Explain::worstRisk(const QString &a, const QString &b) {
    return riskRank(a) >= riskRank(b) ? a : b;
}
