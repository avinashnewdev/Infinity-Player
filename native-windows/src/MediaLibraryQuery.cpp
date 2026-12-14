#include "MediaLibraryQuery.h"

#include <QFileInfo>
#include <QDir>
#include <QMap>
#include <QObject>
#include <QSet>
#include <QUrl>
#include <algorithm>

namespace MediaLibraryQuery {
namespace {
bool isHttpUrl(const QUrl &url) {
    return url.isValid()
        && (url.scheme().compare(QStringLiteral("http"), Qt::CaseInsensitive) == 0
            || url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) == 0);
}

QString candidateExtension(const QString &path, const QUrl &url) {
    return QFileInfo(isHttpUrl(url) ? url.path() : path).suffix().toLower();
}

QString candidateDisplayName(const QString &path, const QUrl &url) {
    const QString displayPath = isHttpUrl(url) ? url.path() : path;
    const QString name = QFileInfo(displayPath).fileName();
    return name.isEmpty() ? path : name;
}

QString folderScopeForCandidate(const QString &path, const QUrl &url) {
    if (isHttpUrl(url))
        return QStringLiteral("remote://") + url.host().toLower();
    return QDir::cleanPath(QFileInfo(path).absolutePath());
}

QString folderScopeIdentity(const QString &scope) {
    return scope.toCaseFolded();
}

const QSet<QString> &audioExtensions() {
    static const QSet<QString> extensions{
        QStringLiteral("mp3"), QStringLiteral("flac"), QStringLiteral("wav"),
        QStringLiteral("aac"), QStringLiteral("m4a"), QStringLiteral("ogg"),
        QStringLiteral("opus"), QStringLiteral("wma"), QStringLiteral("aiff"),
        QStringLiteral("alac")
    };
    return extensions;
}

const QSet<QString> &videoExtensions() {
    static const QSet<QString> extensions{
        QStringLiteral("mp4"), QStringLiteral("mkv"), QStringLiteral("mov"),
        QStringLiteral("avi"), QStringLiteral("wmv"), QStringLiteral("flv"),
        QStringLiteral("webm"), QStringLiteral("m4v"), QStringLiteral("ts"),
        QStringLiteral("m2ts"), QStringLiteral("mpg"), QStringLiteral("mpeg"),
        QStringLiteral("m3u8"), QStringLiteral("mpd")
    };
    return extensions;
}
} // namespace

QStringList folderScopes(const QStringList &candidates) {
    QMap<QString, QString> unique;
    for (const QString &candidate : candidates) {
        const QString path = candidate.trimmed();
        if (path.isEmpty())
            continue;
        const QUrl url(path);
        const QString scope = folderScopeForCandidate(path, url);
        const QString identity = folderScopeIdentity(scope);
        if (!unique.contains(identity))
            unique.insert(identity, scope);
    }

    QStringList result = unique.values();
    std::stable_sort(result.begin(), result.end(),
        [](const QString &left, const QString &right) {
            return QString::compare(folderScopeLabel(left), folderScopeLabel(right),
                                    Qt::CaseInsensitive) < 0;
        });
    return result;
}

QString folderScopeLabel(const QString &scope) {
    const QString remotePrefix = QStringLiteral("remote://");
    if (scope.startsWith(remotePrefix, Qt::CaseInsensitive)) {
        const QString host = scope.mid(remotePrefix.size());
        return host.isEmpty() ? QObject::tr("Online streams")
                              : QObject::tr("Online streams · %1").arg(host);
    }
    const QString name = QFileInfo(scope).fileName();
    return name.isEmpty() ? scope : name;
}

bool matchesMediaType(const QString &candidate, const QString &mediaType) {
    const QString kind = mediaType.trimmed().toLower();
    const QUrl url(candidate);
    const QString extension = candidateExtension(candidate, url);
    const bool audio = audioExtensions().contains(extension);
    const bool video = videoExtensions().contains(extension);
    if (kind == QStringLiteral("audio"))
        return audio;
    if (kind == QStringLiteral("video"))
        return video;
    if (kind == QStringLiteral("other"))
        return !audio && !video;
    return true;
}

QStringList filterItems(const QStringList &candidates,
                        const QString &query,
                        const QString &mediaType,
                        const QString &sortOrder,
                        const QString &folderScope) {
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
        const bool networkUrl = isHttpUrl(parsedUrl);
        QString identity = path.toCaseFolded();
        if (networkUrl) {
            // Host/scheme are case-insensitive, but URL paths remain case-sensitive.
            QUrl normalizedUrl = parsedUrl;
            normalizedUrl.setScheme(parsedUrl.scheme().toLower());
            normalizedUrl.setHost(parsedUrl.host().toLower());
            identity = normalizedUrl.toString(QUrl::FullyEncoded);
        }
        if (seen.contains(identity))
            continue;
        seen.insert(identity);

        if (!folderScope.isEmpty()) {
            const QString remotePrefix = QStringLiteral("remote://");
            if (folderScope.startsWith(remotePrefix, Qt::CaseInsensitive)) {
                const QString host = folderScope.mid(remotePrefix.size());
                if (!isHttpUrl(parsedUrl)
                    || parsedUrl.host().compare(host, Qt::CaseInsensitive) != 0)
                    continue;
            } else {
                if (isHttpUrl(parsedUrl)
                    || QDir::cleanPath(QFileInfo(path).absolutePath())
                        .compare(QDir::cleanPath(folderScope), Qt::CaseInsensitive) != 0)
                    continue;
            }
        }

        const QString extension = candidateExtension(path, parsedUrl);
        const bool isAudio = audioExtensions().contains(extension);
        const bool isVideo = videoExtensions().contains(extension);
        if (kind == QStringLiteral("audio") && !isAudio)
            continue;
        if (kind == QStringLiteral("video") && !isVideo)
            continue;
        if (kind == QStringLiteral("other") && (isAudio || isVideo))
            continue;

        const QString displayName = candidateDisplayName(path, parsedUrl);
        if (!needle.isEmpty()
            && !displayName.contains(needle, Qt::CaseInsensitive)
            && !path.contains(needle, Qt::CaseInsensitive))
            continue;

        result.append(path);
    }

    if (ascending || descending) {
        std::stable_sort(result.begin(), result.end(),
            [ascending](const QString &left, const QString &right) {
                const QUrl leftUrl(left), rightUrl(right);
                const QString leftName = candidateDisplayName(left, leftUrl);
                const QString rightName = candidateDisplayName(right, rightUrl);
                int comparison = QString::compare(leftName, rightName, Qt::CaseInsensitive);
                if (comparison == 0)
                    comparison = QString::compare(left, right, Qt::CaseSensitive);
                return ascending ? comparison < 0 : comparison > 0;
            });
    }

    return result;
}

} // namespace MediaLibraryQuery
