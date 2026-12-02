#include "global_hotkey.h"
#include "global_hotkey_socket.h"
#include "app/logging.h"
#import <Carbon/Carbon.h>

namespace platform {
namespace {
class MacHotkey final : public GlobalHotkey {
public:
    explicit MacHotkey(QObject* parent) : GlobalHotkey(parent) {
        connect(&socket_, &GlobalHotkey::activated, this, &GlobalHotkey::activated);
    }
    ~MacHotkey() override {
        if (key_) UnregisterEventHotKey(key_);
        if (handler_) RemoveEventHandler(handler_);
    }
    void start() override {
        if (started_) return;
        started_ = true;
        socket_.start(); // Also permit scripted --trigger and integration checks.
        EventTypeSpec type{kEventClassKeyboard, kEventHotKeyPressed};
        OSStatus status = InstallApplicationEventHandler(handle, 1, &type, this, &handler_);
        if (status == noErr) {
            EventHotKeyID id{0x434C4954, 1};
            status = RegisterEventHotKey(kVK_ANSI_V, cmdKey | shiftKey, id,
                                        GetApplicationEventTarget(), 0, &key_);
        }
        if (status != noErr)
            app::log_warn("Mac shortcut Command+Shift+V unavailable (status %d); use --trigger", int(status));
    }
private:
    static OSStatus handle(EventHandlerCallRef, EventRef event, void* context) {
        EventHotKeyID id{};
        if (GetEventParameter(event, kEventParamDirectObject, typeEventHotKeyID,
                              nullptr, sizeof(id), nullptr, &id) != noErr ||
            id.signature != 0x434C4954 || id.id != 1) return eventNotHandledErr;
        emit static_cast<MacHotkey*>(context)->activated();
        return noErr;
    }
    GlobalHotkeySocket socket_;
    EventHotKeyRef key_ = nullptr;
    EventHandlerRef handler_ = nullptr;
    bool started_ = false;
};
}
std::unique_ptr<GlobalHotkey> GlobalHotkey::create(QObject* parent) {
    return std::make_unique<MacHotkey>(parent);
}
}
