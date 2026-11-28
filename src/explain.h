#pragma once

#include <QJsonObject>
#include <QString>
#include <QVariantMap>

// Plain-language explanations for ports, services, and Wi-Fi security, from
// catalogs compiled into the binary. Every answer is a map with a short
// `name`, a `risk` ("high", "medium", "low", or "info") and a sentence of
// `text`, translated through the app's Translator.
class Explain {
public:
    explicit Explain(const QString &catalogDirectory = ":/catalog");

    QVariantMap port(int number, const QString &protocol, const QString &service) const;
    QVariantMap wifiSecurity(const QString &security) const;

    static int riskRank(const QString &risk);
    static QString worstRisk(const QString &a, const QString &b);

private:
    QJsonObject m_ports, m_services, m_wifi;
};
