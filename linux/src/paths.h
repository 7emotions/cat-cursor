#pragma once

#include <QDir>
#include <QStandardPaths>
#include <QString>

inline QString storeFolder()
{
    const QByteArray override = qgetenv("CATCURSOR_DIR");
    if (!override.isEmpty())
        return QString::fromLocal8Bit(override);
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/catcursor");
    QDir().mkpath(folder);
    return folder;
}
