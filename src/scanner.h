#pragma once

#include <QMap>
#include <QObject>
#include <QProcess>
#include <QSet>

#include "explain.h"
#include "oui.h"
#include "parsers.h"
#include "scope.h"

class FilterModel;
class History;
class KeyedListModel;

// Runs "Scan my network": finds the devices on this machine's network, then
// what each one exposes, and explains it. The user never sees a command
// unless they ask to; the Activity log says in words what is happening.
class Scanner : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(int step READ step NOTIFY stateChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString subnet READ subnet NOTIFY networkChanged)
    Q_PROPERTY(QString interfaceName READ interfaceName NOTIFY networkChanged)
    Q_PROPERTY(QString gateway READ gateway NOTIFY networkChanged)
    Q_PROPERTY(QString selfAddress READ selfAddress NOTIFY networkChanged)
    Q_PROPERTY(bool elevated READ elevated WRITE setElevated NOTIFY elevatedChanged)
    Q_PROPERTY(QString error READ error NOTIFY messageChanged)
    Q_PROPERTY(QString notice READ notice NOTIFY messageChanged)
    Q_PROPERTY(int revision READ revision NOTIFY devicesChanged)
    Q_PROPERTY(int deviceCount READ deviceCount NOTIFY devicesChanged)
    Q_PROPERTY(int newCount READ newCount NOTIFY devicesChanged)
    Q_PROPERTY(QObject *devices READ devices CONSTANT)
    Q_PROPERTY(QObject *activity READ activity CONSTANT)

public:
    explicit Scanner(History *history, QObject *parent = nullptr);
    ~Scanner() override;

    QString state() const { return m_state; }
    bool busy() const { return m_state == "discovering" || m_state == "detailing"; }
    int step() const { return m_state == "discovering" ? 1 : m_state == "detailing" ? 2 : 0; }
    double progress() const { return m_progress; }
    QString subnet() const { return m_subnet.prefix ? m_subnet.cidr() : QString(); }
    QString interfaceName() const { return m_subnet.interface; }
    QString gateway() const { return m_gateway; }
    QString selfAddress() const { return m_subnet.address.toString(); }
    bool elevated() const { return m_elevated; }
    void setElevated(bool elevated);
    QString error() const { return m_error; }
    QString notice() const { return m_notice; }
    int revision() const { return m_revision; }
    int deviceCount() const { return int(m_hosts.size()); }
    int newCount() const { return int(m_newIds.size()); }
    QObject *devices() const;
    QObject *activity() const;

    QList<Host> hosts() const { return m_hosts.values(); }
    QVariantList deviceList() const;

    // Looks up this machine's network again; false when it has none.
    Q_INVOKABLE bool refreshNetwork();
    Q_INVOKABLE void scan();
    Q_INVOKABLE void scanDevice(const QString &ip);
    Q_INVOKABLE void cancel();

    // Where the root helper is: the installed one, else next to this binary.
    static QString helperPath();

signals:
    void stateChanged();
    void progressChanged();
    void networkChanged();
    void elevatedChanged();
    void messageChanged();
    void devicesChanged();
    void finished(bool ok);

private:
    enum class Step { Discover, Detail };

    void run(Step step, const QStringList &targets, bool fullScan);
    void onFinished(int code, QProcess::ExitStatus status);
    void mergeNeighbours();
    void publish();
    void complete(bool ok);
    void setState(const QString &state);
    void setMessages(const QString &error, const QString &notice);
    void log(const QString &text, const QString &kind = "info", const QString &command = {});
    QVariantMap describe(const Host &host) const;

    History *m_history;
    KeyedListModel *m_devices;
    FilterModel *m_filtered;
    KeyedListModel *m_activity;
    Explain m_explain;
    Oui m_oui;
    QProcess m_process;
    QByteArray m_output;

    QString m_state = "idle";
    double m_progress = -1;
    Subnet m_subnet;
    QString m_gateway;
    bool m_elevated = false;
    bool m_runningElevated = false;
    QString m_error, m_notice;
    int m_revision = 0, m_logId = 0;

    Step m_step = Step::Discover;
    QStringList m_targets;
    bool m_fullScan = false;
    bool m_cancelled = false;
    QMap<QString, Host> m_hosts; // by IP
    QSet<QString> m_known, m_newIds, m_detailed;
};
