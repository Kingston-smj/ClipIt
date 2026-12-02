#pragma once
#include <QDir>
#include <QStandardPaths>
#include <QString>
#include <unistd.h>

namespace platform {
inline QString triggerSocketPath()
{
    QString base = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (base.isEmpty()) {
        base = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
        return base + QStringLiteral("/clipit-%1.sock").arg(::getuid());
    }
    return base + QStringLiteral("/clipit.sock");
}
}
