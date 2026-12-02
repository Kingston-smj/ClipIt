#include "global_hotkey_socket.h"
#include "trigger_path.h"
#include "app/logging.h"
#include <QLocalSocket>
#include <QStandardPaths>
#include <QDir>
#include <cstdlib>

namespace platform {

GlobalHotkeySocket::GlobalHotkeySocket(QObject* parent)
    : GlobalHotkey(parent)
    , server_(new QLocalServer(this))
{
    socket_path_ = triggerSocketPath();
}

void GlobalHotkeySocket::start()
{
    // Remove any leftover socket from a previous crash.
    QLocalServer::removeServer(socket_path_);

    if (!server_->listen(socket_path_))
    {
        app::log_warn("GlobalHotkeySocket: could not listen on %s — %s",
                      qPrintable(socket_path_),
                      qPrintable(server_->errorString()));
        return;
    }

    app::log_info("GlobalHotkeySocket: listening on %s", qPrintable(socket_path_));

    // Each incoming connection = one trigger; drain and close immediately.
    QObject::connect(server_, &QLocalServer::newConnection, this, [this]() {
        if (QLocalSocket* conn = server_->nextPendingConnection())
        {
            conn->close();
            conn->deleteLater();
        }
        emit activated();
    });
}

QString GlobalHotkeySocket::socketPath() const
{
    return socket_path_;
}

} // namespace platform
