#pragma once

#include <QByteArray>
#include <QDBusContext>
#include "desktop_bridge.h"
#include <QString>

namespace platform {

// Only the GNOME Shell extension uses this session-bus endpoint. The Qt
// watcher remains available on other desktops.
class GnomeShellBridge : public DesktopBridge, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.clipit.Bridge")

public:
    explicit GnomeShellBridge(QObject* parent = nullptr);
    void start() override;
    void paste() override;
    bool isAvailable() const override { return extension_available_; }

public slots:
    void CaptureText(const QString& text);
    void CapturePng(const QByteArray& png);
    void BridgeReady();
    void BridgeStopping();

private:
    bool isShellSender() const;
    void setExtensionAvailable(bool available);
    bool registered_{false};
    bool extension_available_{false};
    bool missing_extension_logged_{false};
};

} // namespace platform
