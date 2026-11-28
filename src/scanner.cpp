#include "scanner.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTime>
#include <algorithm>

#include "filtermodel.h"
#include "history.h"
#include "keyedlistmodel.h"
#include "nmapargs.h"

// pkexec's exit codes when the user dismisses the prompt or isn't allowed.
static constexpr int kPkexecDismissed = 126;
static constexpr int kPkexecNotAuthorized = 127;

static QString commandLine(const QString &program, const QStringList &args) {
    QStringList parts{QFileInfo(program).fileName()};
    for (const QString &arg : args)
        parts.append(arg.contains(' ') ? "'" + arg + "'" : arg);
    return parts.join(' ');
}

Scanner::Scanner(History *history, QObject *parent)
    : QObject(parent), m_history(history),
      m_devices(new KeyedListModel("id", {"id", "ip", "mac", "vendor", "hostname", "os", "label", "isNew",
                                          "isGateway", "isSelf", "risk", "scanned", "portCount", "ports"},
                                   this)),
      m_filtered(new FilterModel(m_devices, this)),
      m_activity(new KeyedListModel("id", {"id", "time", "text", "kind", "command"}, this)) {
    m_process.setProcessChannelMode(QProcess::SeparateChannels);
    connect(&m_process, &QProcess::readyReadStandardOutput, this, [this] {
        const QByteArray chunk = m_process.readAllStandardOutput();
        m_output += chunk;
        const double percent = Parse::nmapProgress(chunk);
        if (percent >= 0) {
            m_progress = percent / 100.0;
            emit progressChanged();
        }
    });
    connect(&m_process, &QProcess::finished, this, &Scanner::onFinished);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        log(tr("Couldn't start %1. Is it installed?").arg(QFileInfo(m_process.program()).fileName()), "error");
        setMessages(tr("Couldn't start %1. Is it installed?").arg(QFileInfo(m_process.program()).fileName()), {});
        complete(false);
    });
    refreshNetwork();
}

Scanner::~Scanner() {
    if (m_process.state() != QProcess::NotRunning) {
        m_process.kill();
        m_process.waitForFinished(1000);
    }
}

QObject *Scanner::devices() const { return m_filtered; }
QObject *Scanner::activity() const { return m_activity; }

QString Scanner::helperPath() {
    const QString installed = "/usr/lib/sentry/sentry-helper";
    if (QFileInfo(installed).isExecutable())
        return installed;
    return QCoreApplication::applicationDirPath() + "/sentry-helper";
}

void Scanner::setElevated(bool elevated) {
    if (elevated == m_elevated)
        return;
    m_elevated = elevated;
    emit elevatedChanged();
}

bool Scanner::refreshNetwork() {
    Subnet subnet;
    bool narrowed = false;
    const bool found = Scope::primarySubnet(Scope::localSubnets(), Scope::defaultInterface(), &subnet, &narrowed);
    const QString gateway = Scope::defaultGateway();
    if (!found)
        subnet = Subnet();
    if (subnet.cidr() != m_subnet.cidr() || subnet.interface != m_subnet.interface || gateway != m_gateway) {
        m_subnet = subnet;
        m_gateway = gateway;
        emit networkChanged();
    }
    if (narrowed)
        log(tr("This network is large, so sentry scans the part around this machine: %1.").arg(subnet.cidr()));
    return found;
}

void Scanner::scan() {
    if (busy())
        return;
    if (!refreshNetwork()) {
        setMessages(tr("This machine isn't connected to a local network."), {});
        log(m_error, "error");
        setState("error");
        emit finished(false);
        return;
    }
    m_hosts.clear();
    m_detailed.clear();
    m_known = m_history ? m_history->known() : QSet<QString>();
    publish();
    setMessages({}, {});
    run(Step::Discover, {m_subnet.cidr()}, true);
}

void Scanner::scanDevice(const QString &ip) {
    if (busy() || !m_hosts.contains(ip))
        return;
    setMessages({}, {});
    run(Step::Detail, {ip}, false);
}

void Scanner::cancel() {
    if (!busy())
        return;
    m_cancelled = true;
    // The root helper can't be signalled from here; closing its stdin tells
    // it to stop nmap. A plain nmap is ours to kill.
    if (m_runningElevated)
        m_process.closeWriteChannel();
    else
        m_process.kill();
}

void Scanner::run(Step step, const QStringList &targets, bool fullScan) {
    m_step = step;
    m_targets = targets;
    m_fullScan = fullScan;
    m_cancelled = false;
    m_output.clear();
    m_progress = -1;
    emit progressChanged();

    m_runningElevated = m_elevated && !QStandardPaths::findExecutable("pkexec").isEmpty();
    if (m_elevated && !m_runningElevated)
        setMessages({}, tr("Admin scans need polkit (pkexec), so this one runs without admin rights."));

    const QStringList nmapArgs = step == Step::Discover ? NmapArgs::discover(targets.first())
                                                        : NmapArgs::detail(targets, m_runningElevated);
    QString program;
    QStringList args;
    if (m_runningElevated) {
        program = "pkexec";
        args = QStringList{helperPath(), step == Step::Discover ? "discover" : "detail"} + targets;
    } else {
        program = "nmap";
        args = nmapArgs;
    }

    const QString shown = commandLine(m_runningElevated ? "sudo nmap" : "nmap", nmapArgs);
    if (step == Step::Discover)
        log(tr("Finding devices on %1…").arg(targets.first()), "info", shown);
    else if (targets.size() == 1)
        log(tr("Checking what %1 exposes…").arg(targets.first()), "info", shown);
    else
        log(tr("Checking what %n devices expose. This can take a few minutes…", "", int(targets.size())),
            "info", shown);

    setState(step == Step::Discover ? "discovering" : "detailing");
    m_process.start(program, args);
}

void Scanner::onFinished(int code, QProcess::ExitStatus status) {
    const QByteArray errors = m_process.readAllStandardError();
    m_output += m_process.readAllStandardOutput();

    if (m_cancelled) {
        log(tr("Scan stopped."), "warn");
        setMessages({}, tr("Scan stopped."));
        complete(false);
        return;
    }

    // Declining the password prompt isn't an error: run the same step
    // without admin rights and say what that leaves out.
    if (m_runningElevated && (code == kPkexecDismissed || code == kPkexecNotAuthorized)) {
        setElevated(false);
        const QString notice = tr("Admin rights weren't granted, so this scan runs without them. "
                                  "It can miss quiet devices and can't guess operating systems.");
        log(notice, "warn");
        setMessages({}, notice);
        run(m_step, m_targets, m_fullScan);
        return;
    }

    if (status != QProcess::NormalExit || code != 0) {
        QString detail = QString::fromUtf8(errors).trimmed().section('\n', -1);
        if (detail.isEmpty())
            detail = tr("nmap exited with code %1.").arg(code);
        setMessages(tr("The scan failed: %1").arg(detail), m_notice);
        log(m_error, "error");
        complete(false);
        return;
    }

    QString parseError;
    const QList<Host> found = Parse::nmapXml(m_output, &parseError);
    if (!parseError.isEmpty())
        log(tr("Part of nmap's output couldn't be read: %1").arg(parseError), "warn");

    if (m_step == Step::Discover) {
        for (const Host &host : found)
            if (host.up)
                m_hosts.insert(host.ip, host);
        mergeNeighbours();
        publish();
        log(tr("Found %n devices.", "", int(m_hosts.size())), "ok");
        if (m_fullScan && !m_hosts.isEmpty()) {
            run(Step::Detail, m_hosts.keys(), true);
            return;
        }
    } else {
        for (const Host &host : found) {
            if (!m_hosts.contains(host.ip))
                continue;
            Host &known = m_hosts[host.ip];
            known.ports = host.ports;
            if (!host.os.isEmpty())
                known.os = host.os;
            if (known.hostname.isEmpty())
                known.hostname = host.hostname;
            if (known.mac.isEmpty() && !host.mac.isEmpty())
                known.mac = host.mac;
            // nmap's own vendor lookup (as root) beats the prefix-list guess.
            if (!host.vendor.isEmpty())
                known.vendor = host.vendor;
            else if (known.vendor.isEmpty())
                known.vendor = m_oui.vendor(known.mac);
            m_detailed.insert(host.ip);
        }
        // Hosts nmap reported nothing for still count as checked: no open
        // ports among the top 100.
        for (const QString &ip : m_targets)
            m_detailed.insert(ip);
        publish();
        int open = 0;
        for (const QString &ip : m_targets)
            open += m_hosts.value(ip).ports.size();
        log(tr("Found %n open ports.", "", open), "ok");
    }

    if (m_fullScan && m_history) {
        if (!m_history->save(m_subnet.cidr(), m_hosts.values(), int(m_newIds.size())))
            log(tr("Couldn't save this scan to %1.").arg(m_history->directory()), "warn");
    }
    complete(true);
}

// nmap only reports MACs when it runs as root, but the kernel's neighbour
// table already knows them for every device that just answered.
void Scanner::mergeNeighbours() {
    QProcess ip;
    ip.start("ip", {"-j", "neigh", "show"});
    QHash<QString, QString> macs;
    if (ip.waitForFinished(2000) && ip.exitCode() == 0)
        macs = Parse::ipNeighbours(ip.readAllStandardOutput());

    const QString self = m_subnet.address.toString();
    if (!m_hosts.contains(self)) {
        Host host;
        host.ip = self;
        host.up = true;
        m_hosts.insert(self, host);
    }
    Host &me = m_hosts[self];
    if (me.mac.isEmpty())
        me.mac = m_subnet.hardwareAddress;
    if (me.hostname.isEmpty())
        me.hostname = QSysInfo::machineHostName();

    for (auto it = m_hosts.begin(); it != m_hosts.end(); ++it) {
        Host &host = it.value();
        if (host.mac.isEmpty())
            host.mac = macs.value(host.ip);
        if (host.vendor.isEmpty())
            host.vendor = m_oui.vendor(host.mac);
    }

    m_newIds.clear();
    // On the first scan everything would be "new", which says nothing.
    if (!m_known.isEmpty())
        for (const Host &host : m_hosts)
            if (!m_known.contains(History::deviceId(host.ip, host.mac)))
                m_newIds.insert(History::deviceId(host.ip, host.mac));
}

QVariantMap Scanner::describe(const Host &host) const {
    QVariantList ports;
    // A checked device with nothing risky open is fine ("low"); the worst
    // open port raises it from there.
    QString risk = m_detailed.contains(host.ip) ? "low" : QString();
    for (const Port &port : host.ports) {
        const QVariantMap explained = m_explain.port(port.number, port.protocol, port.service);
        const QString product = QStringList{port.product, port.version}.join(' ').trimmed();
        ports.append(QVariantMap{{"number", port.number}, {"protocol", port.protocol}, {"service", port.service},
                                 {"product", product}, {"name", explained.value("name")},
                                 {"risk", explained.value("risk")}, {"text", explained.value("text")}});
        risk = Explain::worstRisk(risk, explained.value("risk").toString());
    }
    const bool isSelf = host.ip == m_subnet.address.toString();
    const bool isGateway = host.ip == m_gateway;
    // systemd-resolved names the default gateway "_gateway".
    QString label = host.hostname == "_gateway" ? QString() : host.hostname;
    if (label.isEmpty())
        label = isGateway ? tr("Router") : host.vendor;
    if (label.isEmpty())
        label = tr("Unknown device");
    return {{"id", host.ip}, {"ip", host.ip}, {"mac", host.mac}, {"vendor", host.vendor},
            {"hostname", host.hostname}, {"os", host.os}, {"label", label},
            {"isNew", m_newIds.contains(History::deviceId(host.ip, host.mac))},
            {"isGateway", isGateway}, {"isSelf", isSelf}, {"risk", risk},
            {"scanned", m_detailed.contains(host.ip)}, {"portCount", int(host.ports.size())}, {"ports", ports}};
}

QVariantList Scanner::deviceList() const {
    QList<Host> hosts = m_hosts.values();
    const QString gateway = m_gateway, self = m_subnet.address.toString();
    std::sort(hosts.begin(), hosts.end(), [&](const Host &a, const Host &b) {
        auto rank = [&](const Host &h) { return h.ip == gateway ? 0 : h.ip == self ? 1 : 2; };
        if (rank(a) != rank(b))
            return rank(a) < rank(b);
        return QHostAddress(a.ip).toIPv4Address() < QHostAddress(b.ip).toIPv4Address();
    });
    QVariantList list;
    for (const Host &host : hosts)
        list.append(describe(host));
    return list;
}

void Scanner::publish() {
    m_devices->update(deviceList());
    ++m_revision;
    emit devicesChanged();
}

void Scanner::complete(bool ok) {
    m_progress = -1;
    emit progressChanged();
    setState(ok ? "done" : m_cancelled || m_error.isEmpty() ? "idle" : "error");
    m_cancelled = false;
    emit finished(ok);
}

void Scanner::setState(const QString &state) {
    if (state == m_state)
        return;
    m_state = state;
    emit stateChanged();
}

void Scanner::setMessages(const QString &error, const QString &notice) {
    if (error == m_error && notice == m_notice)
        return;
    m_error = error;
    m_notice = notice;
    emit messageChanged();
}

void Scanner::log(const QString &text, const QString &kind, const QString &command) {
    QVariantList items = m_activity->items();
    items.append(QVariantMap{{"id", ++m_logId}, {"time", QTime::currentTime().toString("HH:mm:ss")},
                             {"text", text}, {"kind", kind}, {"command", command}});
    while (items.size() > 200)
        items.removeFirst();
    m_activity->update(items);
}
