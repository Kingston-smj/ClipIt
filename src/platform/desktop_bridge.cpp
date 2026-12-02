#include "desktop_bridge.h"
#ifdef Q_OS_MACOS
#include "macos_bridge.h"
#else
#include "gnome_shell_bridge.h"
#endif
namespace platform {
std::unique_ptr<DesktopBridge> DesktopBridge::create()
{
#ifdef Q_OS_MACOS
    return std::make_unique<MacOSBridge>();
#else
    return std::make_unique<GnomeShellBridge>();
#endif
}
}
