// sentry — see what's on your network and what this machine talks to.

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>

#include "cli.h"
#include "history.h"
#include "scanner.h"
#include "theme.h"
#include "toolcheck.h"
#include "trafficmonitor.h"
#include "translator.h"
#include "wifimonitor.h"

int main(int argc, char *argv[]) {
    QStringList args;
    for (int i = 1; i < argc; ++i)
        args.append(QString::fromLocal8Bit(argv[i]));
    if (args.value(0) == "open")
        args.removeFirst();
    const bool headless = Cli::isCommand(args);
    // Headless commands must work over SSH and in scripts, with no display.
    if (headless)
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QGuiApplication app(argc, argv);
    app.setApplicationName("sentry");
    app.setApplicationVersion("0.1.0");

    // Matches the window to sentry.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon.
    app.setDesktopFileName("sentry");
    app.setWindowIcon(QIcon::fromTheme("sentry"));

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    app.installTranslator(&translator);

    if (headless)
        return Cli::run(args);

    QQuickStyle::setStyle("Material");

    Theme theme;
    ToolCheck tools;
    History history;
    Scanner scanner(&history);
    WifiMonitor wifi;
    TrafficMonitor traffic;

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("tools", &tools);
    engine.rootContext()->setContextProperty("history", &history);
    engine.rootContext()->setContextProperty("scanner", &scanner);
    engine.rootContext()->setContextProperty("wifi", &wifi);
    engine.rootContext()->setContextProperty("traffic", &traffic);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
