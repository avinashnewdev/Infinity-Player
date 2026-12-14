#include "MediaLibraryQuery.h"

#include <QFileInfo>
#include <QDir>
#include <QSet>
#include <QUrl>
#include <algorithm>

namespace MediaLibraryQuery {

QStringList filterItems(const QStringList &candidates,
                        const QString &query,
                        const QString &mediaType,
                        const QString &sortOrder) {
    static const QSet<QString> audioExtensions{
        QStringLiteral("mp3"), QStringLiteral("flac"), QStringLiteral("wav"),
        QStringLiteral("aac"), QStringLiteral("m4a"), QStringLiteral("ogg"),
        QStringLiteral("opus"), QStringLiteral("wma"), QStringLiteral("aiff"),
        QStringLiteral("alac")
    };
    static const QSet<QString> videoExtensions{
        QStringLiteral("mp4"), QStringLiteral("mkv"), QStringLiteral("mov"),
        QStringLiteral("avi"), QStringLiteral("wmv"), QStringLiteral("flv"),
        QStringLiteral("webm"), QStringLiteral("m4v"), QStringLiteral("ts"),
        QStringLiteral("m2ts"), QStringLiteral("mpg"), QStringLiteral("mpeg")
    };

    const QString needle = query.trimmed();
    const QString kind = mediaType.trimmed().toLower();
    const bool ascending = sortOrder == QStringLiteral("name-asc");
    const bool descending = sortOrder == QStringLiteral("name-desc");
    QStringList result;
    QSet<QString> seen;

    for (const QString &candidate : candidates) {
        const QString path = candidate.trimmed();
        if (path.isEmpty())
            continue;

        // Windows paths are case-insensitive. Deduplicate the merged source lists
        // without rewriting URLs or changing the value used to open the media.
        const QUrl parsedUrl(path);
        const bool networkUrl = parsedUrl.isValid()
            && (parsedUrl.scheme().compare(QStringLiteral("http"), Qt::CaseInsensitive) == 0
                || parsedUrl.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) == 0);
        const QString identity = networkUrl ? path : path.toCaseFolded();
        if (seen.contains(identity))
            continue;
        seen.insert(identity);

        const QString extension = QFileInfo(path).suffix().toLower();
        if (kind == QStringLiteral("audio") && !audioExtensions.contains(extension))
            continue;
        if (kind == QStringLiteral("video") && !videoExtensions.contains(extension))
            continue;

        const QString displayName = QFileInfo(path).fileName().isEmpty()
            ? path : QFileInfo(path).fileName();
        if (!needle.isEmpty()
            && !displayName.contains(needle, Qt::CaseInsensitive)
            && !path.contains(needle, Qt::CaseInsensitive))
            continue;

        result.append(path);
    }

    if (ascending || descending) {
        std::stable_sort(result.begin(), result.end(),
            [ascending](const QString &left, const QString &right) {
                const QString leftName = QFileInfo(left).fileName().isEmpty()
                    ? left : QFileInfo(left).fileName();
                const QString rightName = QFileInfo(right).fileName().isEmpty()
                    ? right : QFileInfo(right).fileName();
                int comparison = QString::compare(leftName, rightName, Qt::CaseInsensitive);
                if (comparison == 0)
                    comparison = QString::compare(left, right, Qt::CaseSensitive);
                return ascending ? comparison < 0 : comparison > 0;
            });
    }

    return result;
}

QString onlineStreamsFolderKey() {
    return QStringLiteral("@online-streams");
}

QString folderKeyForPath(const QString &path) {
    const QString value = path.trimmed();
    if (value.isEmpty())
        return {};

    const bool windowsDrivePath = value.size() >= 3
        && value.at(1) == QLatin1Char(':')
        && (value.at(2) == QLatin1Char('/') || value.at(2) == QLatin1Char('\\\\'));
    const QUrl url(value);
    const QString scheme = url.scheme().toLower();
    if (!windowsDrivePath && url.isValid() && !scheme.isEmpty()
        && scheme != QStringLiteral("file")) {
        return onlineStreamsFolderKey();
    }

    const QString localPath = url.isLocalFile() ? url.toLocalFile() : value;
    const QString absolute = QFileInfo(localPath).absolutePath();
    return QDir::fromNativeSeparators(QDir::cleanPath(absolute));
}

QStringList foldersForItems(const QStringList &candidates) {
    QSet<QString> seen;
    QStringList folders;
    for (const QString &candidate : candidates) {
        const QString folder = folderKeyForPath(candidate);
        if (folder.isEmpty())
            continue;
        const QString identity = folder.toCaseFolded();
        if (seen.contains(identity))
            continue;
        seen.insert(identity);
        folders.append(folder);
    }
    std::stable_sort(folders.begin(), folders.end(), [](const QString &left, const QString &right) {
        return QString::compare(left, right, Qt::CaseInsensitive) < 0;
    });
    return folders;
}

QStringList filterByFolder(const QStringList &candidates, const QString &folderKey) {
    if (folderKey.trimmed().isEmpty() || folderKey == QStringLiteral("all"))
        return candidates;
    QStringList result;
    for (const QString &candidate : candidates) {
        if (folderKeyForPath(candidate).compare(folderKey, Qt::CaseInsensitive) == 0)
            result.append(candidate);
    }
    return result;
}

} // namespace MediaLibraryQuery
