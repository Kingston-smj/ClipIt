#pragma once
#include <QObject>
#include <QByteArray>
#include <QString>
#include <memory>

namespace platform {
// One capture provider is active at a time. The Qt watcher is the fallback.
class DesktopBridge : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    virtual void start() = 0;
    virtual void paste() = 0;
    virtual bool isAvailable() const = 0;
    virtual void prepareToShow() {}
    virtual void clipboardWritten() {}
    virtual bool tracksOwnWrites() const { return false; }
    static std::unique_ptr<DesktopBridge> create();
signals:
    void textCaptured(const QString& text);
    void pngCaptured(const QByteArray& png);
    void availabilityChanged(bool available);
};
}
