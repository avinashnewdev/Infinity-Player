#pragma once

#include <QString>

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

} // namespace MediaTagReader
