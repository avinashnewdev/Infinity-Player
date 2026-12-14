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
    const QString playlist = QDir::cleanPath(root + QStringLiteral("Movie.m3u"));
    const QStringList candidates{beta, movie, alpha, alpha.toUpper(), subtitle, playlist, QString(), beta};

    const QStringList all = MediaLibraryQuery::filterItems(candidates);
    if (all.size() != 5 || !all.contains(alpha) || !all.contains(beta)
        || !all.contains(movie) || !all.contains(subtitle) || !all.contains(playlist))
        return fail(1, "all-media filtering did not preserve unique candidates");

    const QStringList audio = MediaLibraryQuery::filterItems(candidates, QString(), QStringLiteral("audio"));
    if (audio != QStringList{beta, alpha})
        return fail(2, "audio filtering accepted a non-audio item or changed source order");

    const QStringList video = MediaLibraryQuery::filterItems(candidates, QString(), QStringLiteral("video"));
    if (video != QStringList{movie})
        return fail(3, "video filtering returned an incorrect result");

    const QStringList other = MediaLibraryQuery::filterItems(candidates, QString(), QStringLiteral("other"));
    if (other != QStringList{subtitle, playlist})
        return fail(10, "other media filtering did not include subtitles/playlists only");

    const QStringList search = MediaLibraryQuery::filterItems(candidates, QStringLiteral("ALPHA"), QStringLiteral("audio"));
    if (search != QStringList{alpha})
        return fail(4, "case-insensitive media name search failed");

    const QStringList pathSearch = MediaLibraryQuery::filterItems(candidates, QStringLiteral("C:/infinity/media/movie"), QStringLiteral("video"));
    if (pathSearch != QStringList{movie})
        return fail(5, "full-path search failed");

    const QStringList ascending = MediaLibraryQuery::filterItems(candidates, QStringLiteral(""), QStringLiteral("all"), QStringLiteral("name-asc"));
    if (ascending != QStringList{alpha, beta, playlist, movie, subtitle})
        return fail(6, "name ascending sort failed");

    const QStringList descending = MediaLibraryQuery::filterItems(candidates, QStringLiteral(""), QStringLiteral("all"), QStringLiteral("name-desc"));
    if (descending != QStringList{subtitle, movie, playlist, beta, alpha})
        return fail(7, "name descending sort failed");

    // Unknown type/sort values safely fall back to the default all-media order.
    if (MediaLibraryQuery::filterItems(candidates, QString(), QStringLiteral("unknown"), QStringLiteral("unknown")) != all)
        return fail(8, "unknown filter values did not fall back safely");

    const QString remoteUpper = QStringLiteral("https://example.com/media/A.mp4");
    const QString remoteLower = QStringLiteral("https://example.com/media/a.mp4");
    const QString remoteQuery = QStringLiteral("https://example.com/live/master.M3U8?token=abc");
    const QString remoteAudio = QStringLiteral("https://example.com/audio/song.mp3?token=abc");
    const QStringList remoteCaseSensitive = MediaLibraryQuery::filterItems(
        QStringList{remoteUpper, remoteLower});
    if (remoteCaseSensitive.size() != 2)
        return fail(9, "distinct case-sensitive HTTP URL paths were incorrectly deduplicated");

    const QStringList remoteVideos = MediaLibraryQuery::filterItems(
        QStringList{remoteQuery, remoteAudio}, QString(), QStringLiteral("video"));
    if (remoteVideos != QStringList{remoteQuery})
        return fail(11, "query-string HLS URL was not classified as video");
    const QStringList remoteAudios = MediaLibraryQuery::filterItems(
        QStringList{remoteQuery, remoteAudio}, QString(), QStringLiteral("audio"));
    if (remoteAudios != QStringList{remoteAudio})
        return fail(12, "query-string audio URL was not classified as audio");

    const QString remoteHostUpper = QStringLiteral("HTTPS://EXAMPLE.COM/media/song.mp3");
    const QString remoteHostLower = QStringLiteral("https://example.com/media/song.mp3");
    if (MediaLibraryQuery::filterItems(QStringList{remoteHostUpper, remoteHostLower}).size() != 1)
        return fail(13, "case-insensitive URL scheme/host duplicates were not collapsed");



    const QString nestedSong = QDir::cleanPath(root + QStringLiteral("Albums/Deep.flac"));
    const QString remoteFolderSong = QStringLiteral("https://example.com/music/live.mp3?session=1");
    const QString otherHostSong = QStringLiteral("https://other.example.com/music/track.mp3");
    const QStringList folderCandidates{alpha, beta, nestedSong, remoteFolderSong, otherHostSong};
    const QStringList scopes = MediaLibraryQuery::folderScopes(folderCandidates);
    const QString rootScope = QDir::cleanPath(root);
    const QString nestedScope = QDir::cleanPath(root + QStringLiteral("Albums"));
    const QString remoteScope = QStringLiteral("remote://example.com");
    const QString otherRemoteScope = QStringLiteral("remote://other.example.com");
    if (!scopes.contains(rootScope) || !scopes.contains(nestedScope)
        || !scopes.contains(remoteScope) || !scopes.contains(otherRemoteScope))
        return fail(14, "folder scopes omitted a local directory or remote host");
    if (MediaLibraryQuery::folderScopeLabel(remoteScope)
        != QStringLiteral("Online streams · example.com"))
        return fail(15, "remote folder scope label omitted its host");
    const QStringList rootFolderItems = MediaLibraryQuery::filterItems(
        folderCandidates, QString(), QStringLiteral("all"), QStringLiteral("default"), rootScope);
    if (rootFolderItems != QStringList{alpha, beta})
        return fail(16, "local folder browsing included nested or remote media");
    const QStringList remoteFolderItems = MediaLibraryQuery::filterItems(
        folderCandidates, QString(), QStringLiteral("audio"), QStringLiteral("default"), remoteScope);
    if (remoteFolderItems != QStringList{remoteFolderSong})
        return fail(17, "remote folder browsing failed to isolate the selected host");


    if (!MediaLibraryQuery::matchesMediaType(remoteQuery, QStringLiteral("video"))
        || !MediaLibraryQuery::matchesMediaType(remoteAudio, QStringLiteral("audio")))
        return fail(18, "Audio/Video library type matching rejected query-string remote media");
    if (!MediaLibraryQuery::matchesMediaType(subtitle, QStringLiteral("other"))
        || MediaLibraryQuery::matchesMediaType(movie, QStringLiteral("other")))
        return fail(19, "Other media type matching included or rejected the wrong format");

    std::puts("MediaLibraryQuery tests passed");
    return 0;
}
