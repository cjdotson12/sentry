#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantMap>

// Follows the Omarchy theme live: the accent, the whole terminal palette from
// colors.toml (so the app can look like a TUI in the user's colors), the
// monospace font fontconfig resolves, and Hyprland's window rounding.
class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
    Q_PROPERTY(QString accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(QVariantMap colors READ colors NOTIFY changed)
    Q_PROPERTY(QString font READ font NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)

public:
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr, const QString &hyprctl = {},
                   const QString &fcMatch = {});
    ~Theme() override;

    QString accent() const { return m_colors.value("accent").toString(); }
    QString accentForeground() const;
    QVariantMap colors() const { return m_colors; }
    QString font() const { return m_font; }
    int radius() const { return m_radius; }

    static QString readAccent(const QString &path);
    // Every color key in colors.toml over a dark fallback palette, so a theme
    // that leaves a key out still gets a sensible color for it.
    static QVariantMap readColors(const QString &path);
    static QVariantMap fallbackColors();

signals:
    void changed();

private:
    void reload();
    void refreshRounding();
    void refreshFont();

    QString m_directory;
    QVariantMap m_colors = fallbackColors();
    QString m_font = "monospace";
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QString m_hyprctl;
    QString m_fcMatch;
    int m_radius = 0;
    QProcess m_roundingProcess;
    QProcess m_fontProcess;
    QTimer m_roundingPoll, m_roundingTimeout;
};
