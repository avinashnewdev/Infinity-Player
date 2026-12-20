#pragma once

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

namespace MediaTagReader {

struct Tags {
    QString title;
    QString artist;
    QString album;

    bool isEmpty() const noexcept {
        return title.isEmpty() && artist.isEmpty() && album.isEmpty();
    }
};

// Reads local ID3v2, FLAC Vorbis-comment and MP4/iTunes metadata.
// Embedded artwork and arbitrary remote URLs are intentionally not read.
bool readLocalFile(const QString &path, Tags *tags);

enum class GroupMode {
    Artist,
    Album,
    ArtistsAndAlbums
};

struct Group {
    QString key;
    QString label;
    QStringList paths;
};

// Groups an already parsed set of local audio paths. Duplicate paths and
// case-only tag variations collapse into one group; same-name albums by
// different artists remain distinct.
QVector<Group> groupLocalFiles(const QStringList &paths,
                               const QHash<QString, Tags> &tagsByPath,
                               GroupMode mode);

} // namespace MediaTagReader
