#pragma once

#include <QObject>
#include <QProcess>
#include <QVariantList>

#include "explain.h"
#include "parsers.h"

class KeyedListModel;

// Surveys nearby Wi-Fi through NetworkManager, which needs no root, and rates
// each network's security in plain words.
class WifiMonitor : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject *networks READ networks CONSTANT)
    Q_PROPERTY(QVariantList channels READ channels NOTIFY changed)
    Q_PROPERTY(QVariantMap current READ current NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString command READ command CONSTANT)

public:
    explicit WifiMonitor(QObject *parent = nullptr);
    ~WifiMonitor() override;

    QObject *networks() const;
    QVariantList channels() const { return m_channels; }
    QVariantMap current() const { return m_current; }
    QString error() const { return m_error; }
    bool busy() const { return m_process.state() != QProcess::NotRunning; }
    QString command() const;
    QVariantList networkList() const;

    Q_INVOKABLE void refresh();
    // Turns parsed networks into the rows the view shows, strongest first.
    QVariantList describe(const QList<WifiNetwork> &networks) const;
    static QVariantList channelUse(const QList<WifiNetwork> &networks);
    static int bandOf(int channel) { return channel > 14 ? 5 : 2; }

signals:
    void changed();
    void busyChanged();
    void finished(bool ok);

private:
    void onFinished(int code, QProcess::ExitStatus status);

    KeyedListModel *m_networks;
    Explain m_explain;
    QProcess m_process;
    QVariantList m_channels;
    QVariantMap m_current;
    QString m_error;
};
