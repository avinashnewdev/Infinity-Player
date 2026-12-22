#pragma once

#include <QByteArray>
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

// Reads local ID3v2, FLAC Vorbis-comment and MP4/iTunes text metadata.
bool readLocalFile(const QString &path, Tags *tags);

// Reads embedded ID3 APIC, FLAC PICTURE or MP4 covr bytes independently from
// text indexing. The returned encoded image is limited to 8 MiB.
QByteArray readEmbeddedArtwork(const QString &path);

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
