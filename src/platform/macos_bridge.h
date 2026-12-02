#pragma once
#include "desktop_bridge.h"
#include <QTimer>

namespace platform {
class MacOSBridge final : public DesktopBridge
{
    Q_OBJECT
public:
    explicit MacOSBridge(QObject* parent = nullptr);
    ~MacOSBridge() override;
    void start() override;
    void stop();
    bool isAvailable() const override { return timer_.isActive(); }
    void prepareToShow() override;
    void clipboardWritten() override;
    bool tracksOwnWrites() const override { return true; }
    void paste() override;
private:
    void poll();
    struct Native;
    std::unique_ptr<Native> native_;
    QTimer timer_;
    qint64 last_change_{0};
    unsigned paste_generation_{0};
    bool permission_requested_{false};
};
}
