#include "toolcheck.h"

#include <QCoreApplication>
#include <QProcess>
#include <QStandardPaths>
#include <QVariantMap>

namespace {
struct Tool {
    const char *name, *package, *purpose;
};
// Purposes are translated where they're shown, through qsTr in QML.
const Tool kTools[] = {
    {"nmap", "nmap", QT_TRANSLATE_NOOP("ToolCheck", "Finds devices and the services they run")},
    {"ip", "iproute2", QT_TRANSLATE_NOOP("ToolCheck", "Reads this machine's neighbours and routes")},
    {"ss", "iproute2", QT_TRANSLATE_NOOP("ToolCheck", "Lists this machine's connections")},
    {"nmcli", "networkmanager", QT_TRANSLATE_NOOP("ToolCheck", "Surveys nearby Wi-Fi networks")},
    {"pkexec", "polkit", QT_TRANSLATE_NOOP("ToolCheck", "Asks for admin rights for deeper scans")},
};
}

ToolCheck::ToolCheck(QObject *parent) : QObject(parent) {
    refresh();
}

bool ToolCheck::has(const QString &tool) const {
    for (const QVariant &value : m_tools) {
        const QVariantMap entry = value.toMap();
        if (entry.value("name") == tool)
            return entry.value("installed").toBool();
    }
    return !QStandardPaths::findExecutable(tool).isEmpty();
}

void ToolCheck::refresh() {
    QVariantList tools;
    QStringList missing;
    for (const Tool &tool : kTools) {
        const bool installed = !QStandardPaths::findExecutable(tool.name).isEmpty();
        tools.append(QVariantMap{{"name", tool.name},
                                 {"package", tool.package},
                                 {"purpose", QCoreApplication::translate("ToolCheck", tool.purpose)},
                                 {"installed", installed}});
        if (!installed && !missing.contains(tool.package))
            missing.append(tool.package);
    }
    if (tools != m_tools || missing != m_missing) {
        m_tools = tools;
        m_missing = missing;
        emit changed();
    }
}

bool ToolCheck::installMissing() {
    if (m_missing.isEmpty())
        return true;
    // Package names come from the fixed table above, never from input.
    const QString command = "omarchy-pkg-add " + m_missing.join(' ');
    const QString launcher = QStandardPaths::findExecutable("omarchy-launch-floating-terminal-with-presentation");
    if (launcher.isEmpty() || !QProcess::startDetached(launcher, {command})) {
        emit error(tr("Couldn't open a terminal. Install these packages yourself: %1").arg(m_missing.join(", ")));
        return false;
    }
    return true;
}
