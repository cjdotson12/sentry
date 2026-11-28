#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "explain.h"
#include "filtermodel.h"
#include "history.h"
#include "keyedlistmodel.h"
#include "oui.h"
#include "parsers.h"
#include "scope.h"
#include "theme.h"
#include "trafficmonitor.h"
#include "translator.h"
#include "wifimonitor.h"

static QByteArray fixture(const char *name) {
    QFile file(QString(FIXTURES) + "/" + name);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

static void write(const QString &path, const QByteArray &contents) {
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(contents);
}

static Subnet subnet(const char *ip, int prefix) {
    return {"wlan0", QHostAddress(ip), prefix, "aa:bb:cc:dd:ee:ff"};
}

class SentryTests : public QObject {
    Q_OBJECT

private slots:
    // Theme ------------------------------------------------------------------

    void themeFallsBack() {
        QTemporaryDir dir;
        Theme theme(dir.path(), nullptr, {}, "/nonexistent-fc-match");
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
        QCOMPARE(theme.colors().value("red").toString(), Theme::fallbackColors().value("red").toString());
    }

    void themeReadsThePalette() {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml",
              "mode = \"dark\"\naccent = \"#112233\"\nbackground = \"#000001\"\nred = '#ff0000'\n");
        Theme theme(dir.path(), nullptr, {}, "/nonexistent-fc-match");
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
        QCOMPARE(theme.colors().value("background").toString(), QString("#000001"));
        QCOMPARE(theme.colors().value("red").toString(), QString("#ff0000"));
        // Keys the theme leaves out keep the fallback.
        QCOMPARE(theme.colors().value("green").toString(), Theme::fallbackColors().value("green").toString());
    }

    void themeFollowsHyprlandRoundingAndTheFont() {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json"), hyprctl = dir.filePath("hyprctl"),
                      fc = dir.filePath("fc-match");
        write(hyprctl, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n");
        write(fc, "#!/bin/sh\necho 'Test Mono Nerd Font,Test Mono NF'\n");
        for (const QString &path : {hyprctl, fc})
            QVERIFY(QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        write(response, "{\"int\":0}");

        Theme theme(dir.path(), nullptr, hyprctl, fc);
        QTRY_COMPARE(theme.font(), QString("Test Mono Nerd Font"));
        QCOMPARE(theme.radius(), 0);
        write(response, "{\"int\":6}");
        QTRY_COMPARE(theme.radius(), 6);
    }

    // Translator -------------------------------------------------------------

    void translatorFallsBackToEnglish() {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile() {
        QTemporaryDir dir;
        write(dir.path() + "/language", "pt-BR\n");
        write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})");
        write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})");
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void shippedCatalogsParse() {
        // Every catalog compiled into the binary must be valid JSON objects.
        for (const QString &name : QDir(":/i18n").entryList({"*.json"})) {
            QFile file(":/i18n/" + name);
            QVERIFY(file.open(QIODevice::ReadOnly));
            QJsonParseError error;
            const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
            QVERIFY2(error.error == QJsonParseError::NoError && doc.isObject(), qPrintable(name));
        }
    }

    // nmap -------------------------------------------------------------------

    void parsesNmapXml() {
        QString error;
        const QList<Host> hosts = Parse::nmapXml(fixture("nmap-detail.xml"), &error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QCOMPARE(hosts.size(), 3);

        const Host router = hosts.at(0);
        QCOMPARE(router.ip, QString("10.0.0.1"));
        QVERIFY(router.up);
        QCOMPARE(router.mac, QString("00:11:22:33:44:55"));
        QCOMPARE(router.vendor, QString("Example Routers"));
        QCOMPARE(router.hostname, QString("router.lan"));
        QCOMPARE(router.os, QString("Linux 5.0 - 5.14")); // the best match only
        QCOMPARE(router.ports.size(), 2);                 // the closed 443 is left out
        QCOMPARE(router.ports.at(0).number, 53);
        QCOMPARE(router.ports.at(0).product, QString("dnsmasq"));
        QCOMPARE(router.ports.at(1).service, QString("http"));

        QCOMPARE(hosts.at(1).ports.size(), 1);
        QCOMPARE(hosts.at(1).ports.at(0).service, QString("telnet"));
        QVERIFY(!hosts.at(2).up);
    }

    void readsTruncatedNmapXml() {
        // A cancelled scan leaves the XML unfinished; hosts read so far count.
        const QByteArray xml = fixture("nmap-detail.xml");
        const QByteArray cut = xml.left(xml.indexOf("<host><status state=\"down\""));
        QString error;
        QCOMPARE(Parse::nmapXml(cut, &error).size(), 2);
        QVERIFY(error.isEmpty());
    }

    void readsNmapProgress() {
        QCOMPARE(Parse::nmapProgress(fixture("nmap-detail.xml")), 66.67);
        QCOMPARE(Parse::nmapProgress("no progress here"), -1.0);
    }

    // nmcli ------------------------------------------------------------------

    void splitsNmcliFields() {
        QCOMPARE(Parse::nmcliFields(R"(a\:b:c\\d:)"), (QStringList{"a:b", "c\\d", ""}));
    }

    void parsesNmcliWifi() {
        const QList<WifiNetwork> networks = Parse::nmcliWifi(QString::fromUtf8(fixture("nmcli-wifi.txt")));
        QCOMPARE(networks.size(), 5);
        QVERIFY(networks.at(0).inUse);
        QCOMPARE(networks.at(0).ssid, QString("Home:Net"));
        QCOMPARE(networks.at(0).bssid, QString("aa:bb:cc:00:00:01"));
        QCOMPARE(networks.at(0).channel, 36);
        QCOMPARE(networks.at(0).signal, 80);
        QCOMPARE(networks.at(0).security, QString("WPA2 WPA3"));
        QCOMPARE(networks.at(1).ssid, QString()); // hidden
        QCOMPARE(networks.at(2).security, QString()); // "--" means open
        QCOMPARE(networks.at(4).ssid, QString("Back\\slash"));
    }

    void ratesWifiSecurity() {
        Explain explain;
        auto kind = [&](const char *s) { return explain.wifiSecurity(s).value("kind").toString(); };
        auto risk = [&](const char *s) { return explain.wifiSecurity(s).value("risk").toString(); };
        QCOMPARE(kind(""), QString("open"));
        QCOMPARE(risk(""), QString("high"));
        QCOMPARE(kind("WEP"), QString("wep"));
        QCOMPARE(kind("WPA1"), QString("wpa1"));
        QCOMPARE(kind("WPA2"), QString("wpa2"));
        QCOMPARE(risk("WPA2"), QString("medium"));
        QCOMPARE(kind("WPA2 WPA3"), QString("wpa2-wpa3"));
        QCOMPARE(kind("WPA3"), QString("wpa3"));
        QCOMPARE(kind("WPA2 802.1X"), QString("enterprise"));
        QVERIFY(!explain.wifiSecurity("WPA3").value("text").toString().isEmpty());
    }

    void sortsWifiAndCountsChannels() {
        WifiMonitor monitor;
        const QList<WifiNetwork> networks = Parse::nmcliWifi(QString::fromUtf8(fixture("nmcli-wifi.txt")));
        const QVariantList rows = monitor.describe(networks);
        QCOMPARE(rows.first().toMap().value("ssid").toString(), QString("Home:Net")); // connected first
        QCOMPARE(rows.at(1).toMap().value("signal").toInt(), 94);                    // then by signal
        QCOMPARE(rows.first().toMap().value("band").toInt(), 5);

        const QVariantList channels = WifiMonitor::channelUse(networks);
        QCOMPARE(channels.size(), 4); // 1, 6, 11, 36
        for (const QVariant &c : channels)
            if (c.toMap().value("channel").toInt() == 6)
                QCOMPARE(c.toMap().value("count").toInt(), 2);
    }

    // ss ---------------------------------------------------------------------

    void splitsEndpoints() {
        QString address;
        int port = -1;
        Parse::splitEndpoint("192.168.1.5%wlan0:443", &address, &port);
        QCOMPARE(address, QString("192.168.1.5"));
        QCOMPARE(port, 443);
        Parse::splitEndpoint("[::1]:631", &address, &port);
        QCOMPARE(address, QString("::1"));
        QCOMPARE(port, 631);
        Parse::splitEndpoint("0.0.0.0:*", &address, &port);
        QCOMPARE(address, QString("0.0.0.0"));
        QCOMPARE(port, 0);
    }

    void parsesSs() {
        const QList<Socket> sockets = Parse::ss(QString::fromUtf8(fixture("ss.txt")));
        QCOMPARE(sockets.size(), 11);
        QCOMPARE(sockets.at(0).process, QString("sshd"));
        QCOMPARE(sockets.at(0).pid, 812);
        QVERIFY(sockets.at(0).listening());
        QVERIFY(sockets.at(1).process.isEmpty());
        QVERIFY(sockets.at(3).listening());  // UDP with no peer
        QVERIFY(!sockets.at(4).listening()); // UDP talking to the DHCP server
        QCOMPARE(sockets.at(4).localAddress, QString("10.0.0.5"));
    }

    void summarizesTraffic() {
        TrafficMonitor monitor;
        monitor.apply(Parse::ss(QString::fromUtf8(fixture("ss.txt"))));

        const QVariantList listening = monitor.listeningList();
        QCOMPARE(listening.size(), 4);
        // Reachable from the network first.
        QVERIFY(listening.at(0).toMap().value("exposed").toBool());
        QCOMPARE(monitor.exposedCount(), 2); // sshd on 0.0.0.0, avahi on 0.0.0.0
        for (const QVariant &l : listening)
            if (l.toMap().value("port").toInt() == 631) {
                QVERIFY(!l.toMap().value("exposed").toBool());
                QCOMPARE(l.toMap().value("risk").toString(), QString("info"));
            }

        const QVariantList connections = monitor.connectionList();
        // Firefox's two sockets to one server collapse into a row; TIME-WAIT
        // and loopback are dropped; DHCP, weechat and curl stay.
        QCOMPARE(connections.size(), 4);
        int firefox = 0;
        for (const QVariant &c : connections) {
            const QVariantMap row = c.toMap();
            if (row.value("process") == "firefox") {
                ++firefox;
                QCOMPARE(row.value("count").toInt(), 2);
                QCOMPARE(row.value("reach").toString(), QString("internet"));
                QVERIFY(!row.value("unusual").toBool());
            }
            if (row.value("process") == "weechat")
                QVERIFY(row.value("unusual").toBool());
            if (row.value("peerPort").toInt() == 67)
                QCOMPARE(row.value("reach").toString(), QString("local network"));
        }
        QCOMPARE(firefox, 1);
        QCOMPARE(monitor.unusualCount(), 1);
    }

    // ip neigh / OUI -----------------------------------------------------------

    void readsNeighbours() {
        const auto macs = Parse::ipNeighbours(fixture("neigh.json"));
        QCOMPARE(macs.size(), 2);
        QCOMPARE(macs.value("10.0.0.1"), QString("00:11:22:33:44:55"));
        QCOMPARE(macs.value("10.0.0.7"), QString("aa:bb:cc:dd:ee:07"));
        QVERIFY(!macs.contains("10.0.0.9"));
    }

    void looksUpVendors() {
        Oui oui(QString(FIXTURES) + "/mac-prefixes.txt");
        QCOMPARE(oui.vendor("00:11:22:aa:bb:cc"), QString("Example Routers"));
        QCOMPARE(oui.vendor("dc-0b-34-00-00-01"), QString("Example Phones Inc"));
        QVERIFY(Oui::isRandomized("da:a1:19:00:00:01"));
        QVERIFY(!Oui::isRandomized("00:11:22:33:44:55"));
        QVERIFY(!oui.vendor("da:a1:19:00:00:01").isEmpty()); // explained as a private address
        QVERIFY(oui.vendor("00:99:99:00:00:01").isEmpty());
    }

    // Scope --------------------------------------------------------------------

    void knowsPrivateAddresses() {
        QVERIFY(Scope::isPrivate(QHostAddress("10.1.2.3")));
        QVERIFY(Scope::isPrivate(QHostAddress("172.16.0.1")));
        QVERIFY(Scope::isPrivate(QHostAddress("172.31.255.255")));
        QVERIFY(!Scope::isPrivate(QHostAddress("172.32.0.1")));
        QVERIFY(Scope::isPrivate(QHostAddress("192.168.0.1")));
        QVERIFY(!Scope::isPrivate(QHostAddress("8.8.8.8")));
        QVERIFY(!Scope::isPrivate(QHostAddress("::1")));
    }

    void validatesTargets() {
        const QList<Subnet> subnets{subnet("192.168.1.20", 24)};
        QString error;
        QVERIFY(Scope::validateTarget("192.168.1.0/24", subnets, &error));
        QVERIFY(Scope::validateTarget("192.168.1.77", subnets));
        QVERIFY(Scope::validateTarget("192.168.1.64/26", subnets));
        QVERIFY(!Scope::validateTarget("8.8.8.8", subnets, &error));
        QVERIFY(error.contains("not a private"));
        QVERIFY(!Scope::validateTarget("192.168.2.1", subnets));   // another private network
        QVERIFY(!Scope::validateTarget("192.168.0.0/16", subnets)); // wider than ours
        QVERIFY(!Scope::validateTarget("10.0.0.0/8", subnets));
        QVERIFY(!Scope::validateTarget("-oN", subnets));
        QVERIFY(!Scope::validateTarget("192.168.1.1 -oN /tmp/x", subnets));
        QVERIFY(!Scope::validateTarget("router.lan", subnets));
        QVERIFY(!Scope::validateTarget("192.168.1.300", subnets));
        QVERIFY(!Scope::validateTarget("192.168.1.0/33", subnets));
        QVERIFY(!Scope::validateTarget("192.168.1.1", {}));
    }

    void picksAndNarrowsTheSubnet() {
        Subnet chosen;
        bool narrowed = true;
        QVERIFY(Scope::primarySubnet({subnet("172.17.0.1", 16), subnet("192.168.1.20", 24)}, "wlan0", &chosen,
                                     &narrowed));
        // Both are on "wlan0" in this fixture, so the first wins and, being a
        // /16, is narrowed to the /24 around this machine.
        QCOMPARE(chosen.cidr(), QString("172.17.0.0/24"));
        QVERIFY(narrowed);

        Subnet docker{"docker0", QHostAddress("172.17.0.1"), 16, {}};
        QVERIFY(Scope::primarySubnet({docker, subnet("192.168.1.20", 24)}, "wlan0", &chosen, &narrowed));
        QCOMPARE(chosen.cidr(), QString("192.168.1.0/24"));
        QVERIFY(!narrowed);
        QVERIFY(!Scope::primarySubnet({}, "wlan0", &chosen));
    }

    void readsTheDefaultRoute() {
        const QString route = QString(FIXTURES) + "/route.txt";
        QCOMPARE(Scope::defaultInterface(route), QString("wlan0"));
        QCOMPARE(Scope::defaultGateway(route), QString("192.168.1.1"));
        QCOMPARE(Scope::defaultGateway("/nonexistent"), QString());
    }

    // Explanations -----------------------------------------------------------

    void explainsPorts() {
        Explain explain;
        QCOMPARE(explain.port(23, "tcp", "telnet").value("risk").toString(), QString("high"));
        QCOMPARE(explain.port(22, "tcp", "ssh").value("risk").toString(), QString("low"));
        // Unknown port numbers fall back to the service nmap identified.
        QCOMPARE(explain.port(2222, "tcp", "ssh").value("name").toString(), QString("SSH remote login"));
        const QVariantMap unknown = explain.port(4444, "tcp", "");
        QCOMPARE(unknown.value("risk").toString(), QString("info"));
        QVERIFY(!unknown.value("text").toString().isEmpty());
        QCOMPARE(Explain::worstRisk("low", "high"), QString("high"));
        QCOMPARE(Explain::worstRisk("medium", "info"), QString("medium"));
    }

    // Models -----------------------------------------------------------------

    void keyedModelKeepsRowsInPlace() {
        KeyedListModel model("id", {"id", "value"});
        auto row = [](const char *id, int value) { return QVariant(QVariantMap{{"id", id}, {"value", value}}); };
        model.update({row("a", 1), row("b", 2), row("c", 3)});
        QCOMPARE(model.count(), 3);

        QSignalSpy resets(&model, &QAbstractItemModel::modelReset);
        QSignalSpy changes(&model, &QAbstractItemModel::dataChanged);
        QSignalSpy removes(&model, &QAbstractItemModel::rowsRemoved);
        QSignalSpy inserts(&model, &QAbstractItemModel::rowsInserted);
        model.update({row("a", 1), row("c", 30), row("d", 4)});
        QCOMPARE(resets.count(), 0);
        QCOMPARE(removes.count(), 1); // b
        QCOMPARE(inserts.count(), 1); // d
        QCOMPARE(changes.count(), 1); // c's value
        QCOMPARE(model.get(1).value("value").toInt(), 30);
        QCOMPARE(model.indexOf("d"), 2);

        model.update({row("d", 4), row("a", 1), row("c", 30)}); // reorder only
        QCOMPARE(model.get(0).value("id").toString(), QString("d"));
        QCOMPARE(model.items().size(), 3);
    }

    void filterModelSearchesEveryField() {
        KeyedListModel model("id", {"id", "label"});
        model.update({QVariantMap{{"id", "10.0.0.1"}, {"label", "Router"}},
                      QVariantMap{{"id", "10.0.0.2"}, {"label", "Kitchen speaker"}}});
        FilterModel filter(&model);
        filter.setText("kitchen");
        QCOMPARE(filter.count(), 1);
        QCOMPARE(filter.get(0).value("id").toString(), QString("10.0.0.2"));
        filter.setText("10.0.0");
        QCOMPARE(filter.count(), 2);
        QCOMPARE(filter.indexOf("10.0.0.2"), 1);
    }

    // History ----------------------------------------------------------------

    void historyRemembersDevices() {
        QTemporaryDir dir;
        History history(dir.path() + "/scans");
        QVERIFY(history.last().isEmpty());
        QVERIFY(history.known().isEmpty());

        Host router;
        router.ip = "10.0.0.1";
        router.mac = "00:11:22:33:44:55";
        Host printer;
        printer.ip = "10.0.0.9"; // no MAC known
        const QDateTime first(QDate(2026, 1, 2), QTime(10, 0));
        QVERIFY(history.save("10.0.0.0/24", {router, printer}, 0, first));
        QCOMPARE(history.last().value("deviceCount").toInt(), 2);
        QCOMPARE(history.last().value("subnet").toString(), QString("10.0.0.0/24"));
        QCOMPARE(history.known(), (QSet<QString>{"00:11:22:33:44:55", "ip:10.0.0.9"}));

        // Keeps only the newest scans.
        for (int i = 1; i <= 3; ++i)
            QVERIFY(history.save("10.0.0.0/24", {router}, 1, first.addSecs(i * 60), 2));
        QCOMPARE(QDir(dir.path() + "/scans").entryList({"*.json"}).size(), 2);
        QCOMPARE(history.last().value("newCount").toInt(), 1);
        QVERIFY(!history.known().contains("ip:10.0.0.9")); // its scan was pruned
    }
};

QTEST_MAIN(SentryTests)
#include "sentry_tests.moc"
