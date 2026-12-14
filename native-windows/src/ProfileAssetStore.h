#pragma once

#include <QString>

namespace ProfileAssetStore {
bool saveValidatedAvatar(const QString &sourcePath, const QString &destinationPath);
bool isWithinAllowedDirectories(const QString &filePath, const QStringList &allowedDirectories);
}
