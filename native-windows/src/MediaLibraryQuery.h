#pragma once

#include <QString>
#include <QStringList>

namespace MediaLibraryQuery {
QStringList folderScopes(const QStringList &candidates);
QString folderScopeLabel(const QString &scope);
bool matchesMediaType(const QString &candidate, const QString &mediaType);
QStringList filterItems(const QStringList &candidates,
                        const QString &query = QString(),
                        const QString &mediaType = QStringLiteral("all"),
                        const QString &sortOrder = QStringLiteral("default"),
                        const QString &folderScope = QString());
}
