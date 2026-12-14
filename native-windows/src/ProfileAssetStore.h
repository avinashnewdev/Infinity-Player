#pragma once

#include <QString>
#include <QStringList>

namespace ProfileAssetStore {
bool saveValidatedAvatar(const QString &sourcePath, const QString &destinationPath);
bool isWithinAllowedDirectories(const QString &filePath, const QStringList &allowedDirectories);
}
