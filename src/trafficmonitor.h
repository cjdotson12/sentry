#pragma once

#include <QHash>
#include <QObject>
#include <QProcess>
#include <QSet>
#include <QTimer>

#include "explain.h"
#include "parsers.h"

class KeyedListModel;

// What this machine is talking to, and what it is listening on, from `ss`
// every two seconds while the view is open.
class TrafficMonitor : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(QObject *connections READ connections CONSTANT)
    Q_PROPERTY(QObject *listening READ listening CONSTANT)
    Q_PROPERTY(int unusualCount READ unusualCount NOTIFY changed)
    Q_PROPERTY(int exposedCount READ exposedCount NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString command READ command CONSTANT)

public:
    explicit TrafficMonitor(QObject *parent = nullptr);
    ~TrafficMonitor() override;

    bool active() const { return m_timer.isActive(); }
    void setActive(bool active);
    QObject *connections() const;
    QObject *listening() const;
    int unusualCount() const { return m_unusual; }
    int exposedCount() const { return m_exposed; }
    QString error() const { return m_error; }
    QString command() const { return "ss -tunapH"; }
    QVariantList connectionList() const;
    QVariantList listeningList() const;

    Q_INVOKABLE void refresh();
    // Splits sockets into the two lists. Public so tests and the CLI use it.
    void apply(const QList<Socket> &sockets);

    // "this machine", "local network", or "internet".
    static QString reach(const QString &address);
    static bool isCommonPort(int port);

signals:
    void activeChanged();
    void changed();
    void finished(bool ok);

private:
    void onFinished(int code, QProcess::ExitStatus status);
    QString hostName(const QString &address);

    KeyedListModel *m_connections, *m_listening;
    Explain m_explain;
    QProcess m_process;
    QTimer m_timer;
    QHash<QString, QString> m_names;
    QSet<QString> m_pendingLookups;
    int m_unusual = 0, m_exposed = 0;
    QString m_error;
};
