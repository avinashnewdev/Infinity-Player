#pragma once

#include <QString>
#include <QStringList>

namespace MediaLibraryQuery {
QStringList filterItems(const QStringList &candidates,
                        const QString &query = QString(),
                        const QString &mediaType = QStringLiteral("all"),
                        const QString &sortOrder = QStringLiteral("default"));
QString folderKeyForPath(const QString &path);
QStringList foldersForItems(const QStringList &candidates);
QStringList filterByFolder(const QStringList &candidates, const QString &folderKey);
QString onlineStreamsFolderKey();
}
