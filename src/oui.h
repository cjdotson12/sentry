#pragma once

#include <QHash>
#include <QString>

// Maps a MAC address to its manufacturer using the IEEE prefix list nmap
// ships, so devices get a name even when the scan ran without root.
class Oui {
public:
    explicit Oui(const QString &path = "/usr/share/nmap/nmap-mac-prefixes");

    QString vendor(const QString &mac) const;
    // Phones and laptops randomize their MAC per network; such an address
    // has the locally administered bit set and no manufacturer.
    static bool isRandomized(const QString &mac);

private:
    QHash<QString, QString> m_vendors;
};
