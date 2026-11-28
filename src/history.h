#pragma once

#include <QDateTime>
#include <QObject>
#include <QSet>
#include <QVariantMap>

#include "parsers.h"

// Past network scans, one JSON file each under ~/.local/share/sentry/scans,
// so sentry can say which devices it has never seen before.
class History : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap last READ last NOTIFY changed)

public:
    explicit History(const QString &directory = {}, QObject *parent = nullptr);

    // {time, subnet, deviceCount, newCount}, or empty before the first scan.
    QVariantMap last() const { return m_last; }
    // Devices from every saved scan, by deviceId().
    QSet<QString> known() const;
    // Writes atomically and keeps the newest `keep` scans. `newCount` is how
    // many of `hosts` were not in known() beforehand.
    bool save(const QString &subnet, const QList<Host> &hosts, int newCount, const QDateTime &time = {},
              int keep = 50);

    static QString deviceId(const QString &ip, const QString &mac);
    QString directory() const { return m_directory; }

signals:
    void changed();

private:
    void loadLast();

    QString m_directory;
    QVariantMap m_last;
};
