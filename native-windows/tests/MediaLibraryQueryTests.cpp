#include "MediaLibraryQuery.h"

#include <QCoreApplication>
#include <QDir>
#include <cstdio>

static int fail(int code, const char *message) {
    std::fprintf(stderr, "MediaLibraryQueryTests: %s (exit %d)\n", message, code);
    return code;
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const QString root = QStringLiteral("C:/Infinity/Media/");
    const QString alpha = QDir::cleanPath(root + QStringLiteral("Alpha.flac"));
    const QString beta = QDir::cleanPath(root + QStringLiteral("beta.mp3"));
    const QString movie = QDir::cleanPath(root + QStringLiteral("Movie.mkv"));
    const QString subtitle = QDir::cleanPath(root + QStringLiteral("Movie.srt"));
    const QStringList candidates{beta, movie, alpha, alpha.toUpper(), subtitle, QString(), beta};

    const QStringList all = MediaLibraryQuery::filterItems(candidates);
    if (all.size() != 4 || !all.contains(alpha) || !all.contains(beta)
        || !all.contains(movie) || !all.contains(subtitle))
        return fail(1, "all-media filtering did not preserve unique candidates");

    const QStringList audio = MediaLibraryQuery::filterItems(candidates, QString(), QStringLiteral("audio"));
    if (audio != QStringList{beta, alpha})
        return fail(2, "audio filtering accepted a non-audio item or changed source order");

    const QStringList video = MediaLibraryQuery::filterItems(candidates, QString(), QStringLiteral("video"));
    if (video != QStringList{movie})
        return fail(3, "video filtering returned an incorrect result");

    const QStringList search = MediaLibraryQuery::filterItems(candidates, QStringLiteral("ALPHA"), QStringLiteral("audio"));
    if (search != QStringList{alpha})
        return fail(4, "case-insensitive media name search failed");

    const QStringList pathSearch = MediaLibraryQuery::filterItems(candidates, QStringLiteral("C:/infinity/media/movie"), QStringLiteral("video"));
    if (pathSearch != QStringList{movie})
        return fail(5, "full-path search failed");

    const QStringList ascending = MediaLibraryQuery::filterItems(candidates, QStringLiteral(""), QStringLiteral("all"), QStringLiteral("name-asc"));
    if (ascending != QStringList{alpha, beta, movie, subtitle})
        return fail(6, "name ascending sort failed");

    const QStringList descending = MediaLibraryQuery::filterItems(candidates, QStringLiteral(""), QStringLiteral("all"), QStringLiteral("name-desc"));
    if (descending != QStringList{subtitle, movie, beta, alpha})
        return fail(7, "name descending sort failed");

    // Unknown type/sort values safely fall back to the default all-media order.
    if (MediaLibraryQuery::filterItems(candidates, QString(), QStringLiteral("unknown"), QStringLiteral("unknown")) != all)
        return fail(8, "unknown filter values did not fall back safely");

    const QString remoteUpper = QStringLiteral("https://example.com/media/A.mp4");
    const QString remoteLower = QStringLiteral("https://example.com/media/a.mp4");
    const QStringList remoteCaseSensitive = MediaLibraryQuery::filterItems(
        QStringList{remoteUpper, remoteLower});
    if (remoteCaseSensitive.size() != 2)
        return fail(9, "distinct case-sensitive HTTP URL paths were incorrectly deduplicated");


    const QString musicFolder = QStringLiteral("C:/Infinity/Media/Music");
    const QString subFolder = QStringLiteral("C:/Infinity/Media/Music/Sub");
    const QString videoFolder = QStringLiteral("D:/Videos");
    const QString streamFolder = MediaLibraryQuery::onlineStreamsFolderKey();
    const QString musicOne = QStringLiteral("C:/Infinity/Media/Music/track.mp3");
    const QString musicTwo = QStringLiteral("C:/Infinity/Media/Music/Sub/album.flac");
    const QString videoOne = QStringLiteral("D:/Videos/movie.mkv");
    const QString streamOne = QStringLiteral("https://tv.example/live/channel.m3u8");
    if (MediaLibraryQuery::folderKeyForPath(streamOne) != streamFolder)
        return fail(10, "network URL did not map to the Online streams folder");
    if (MediaLibraryQuery::folderKeyForPath(musicOne) != QDir::fromNativeSeparators(musicFolder))
        return fail(11, "local file folder key was incorrect");
    const QStringList folderCandidates{musicOne, musicTwo, videoOne, streamOne, musicOne.toUpper()};
    const QStringList folders = MediaLibraryQuery::foldersForItems(folderCandidates);
    if (folders.size() != 4 || !folders.contains(QDir::fromNativeSeparators(musicFolder))
        || !folders.contains(QDir::fromNativeSeparators(subFolder))
        || !folders.contains(QDir::fromNativeSeparators(videoFolder)) || !folders.contains(streamFolder))
        return fail(12, "folder enumeration failed to return distinct local and online folders");
    if (MediaLibraryQuery::filterByFolder(folderCandidates, musicFolder) != QStringList{musicOne, musicOne.toUpper()})
        return fail(13, "folder filter failed for local music folder");
    if (MediaLibraryQuery::filterByFolder(folderCandidates, streamFolder) != QStringList{streamOne})
        return fail(14, "folder filter failed for online streams");
    if (MediaLibraryQuery::filterByFolder(folderCandidates, QStringLiteral("all")) != folderCandidates)
        return fail(15, "All folders did not preserve every candidate");

    std::puts("MediaLibraryQuery tests passed");
    return 0;
}
