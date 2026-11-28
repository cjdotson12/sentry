#include "oui.h"

#include <QCoreApplication>
#include <QFile>

Oui::Oui(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.size() < 8 || line.startsWith('#'))
            continue;
        m_vendors.insert(line.left(6).toUpper(), line.mid(7));
    }
}

static QString prefixOf(const QString &mac) {
    QString hex = mac;
    hex.remove(':').remove('-');
    return hex.left(6).toUpper();
}

bool Oui::isRandomized(const QString &mac) {
    const QString prefix = prefixOf(mac);
    bool ok = false;
    const int first = prefix.left(2).toInt(&ok, 16);
    return ok && (first & 0x02);
}

QString Oui::vendor(const QString &mac) const {
    if (mac.isEmpty())
        return {};
    const QString known = m_vendors.value(prefixOf(mac));
    if (!known.isEmpty())
        return known;
    if (isRandomized(mac))
        return QCoreApplication::translate("Oui", "Private address (phone or laptop)");
    return {};
}
