#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>

// Which of the tools sentry drives are installed. A missing tool is shown in
// the window with what it's for, and installing opens a terminal so the user
// sees and confirms the install; sentry never installs anything by itself.
class ToolCheck : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList tools READ tools NOTIFY changed)
    Q_PROPERTY(QStringList missingPackages READ missingPackages NOTIFY changed)

public:
    explicit ToolCheck(QObject *parent = nullptr);

    QVariantList tools() const { return m_tools; }
    QStringList missingPackages() const { return m_missing; }
    Q_INVOKABLE bool has(const QString &tool) const;
    Q_INVOKABLE void refresh();
    // Returns false, with the reason in `error`, when no terminal can be opened.
    Q_INVOKABLE bool installMissing();

signals:
    void changed();
    void error(const QString &message);

private:
    QVariantList m_tools;
    QStringList m_missing;
};
