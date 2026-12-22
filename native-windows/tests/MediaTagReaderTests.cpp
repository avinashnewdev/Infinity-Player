#include "MediaTagReader.h"

#include <QCoreApplication>
#include <QDir>
#include <QTemporaryFile>
#include <algorithm>
#include <cstdio>

namespace {
int fail(int code, const char *message) {
    std::fprintf(stderr, "MediaTagReaderTests: %s (exit %d)\n", message, code);
    return code;
}

void appendBe32(QByteArray *out, quint32 value) {
    out->append(static_cast<char>((value >> 24) & 0xFF));
    out->append(static_cast<char>((value >> 16) & 0xFF));
    out->append(static_cast<char>((value >> 8) & 0xFF));
    out->append(static_cast<char>(value & 0xFF));
}

void appendLe32(QByteArray *out, quint32 value) {
    out->append(static_cast<char>(value & 0xFF));
    out->append(static_cast<char>((value >> 8) & 0xFF));
    out->append(static_cast<char>((value >> 16) & 0xFF));
    out->append(static_cast<char>((value >> 24) & 0xFF));
}

void appendSynchsafe(QByteArray *out, quint32 value) {
    out->append(static_cast<char>((value >> 21) & 0x7F));
    out->append(static_cast<char>((value >> 14) & 0x7F));
    out->append(static_cast<char>((value >> 7) & 0x7F));
    out->append(static_cast<char>(value & 0x7F));
}

QByteArray id3Frame(const QByteArray &name, const QString &value) {
    const QByteArray content = QByteArray(1, char(3)) + value.toUtf8();
    QByteArray frame = name;
    appendBe32(&frame, static_cast<quint32>(content.size()));
    frame.append("\0\0", 2);
    frame.append(content);
    return frame;
}

QByteArray makeId3() {
    QByteArray frames;
    frames += id3Frame("TIT2", QStringLiteral("Test Song"));
    frames += id3Frame("TPE1", QStringLiteral("Test Artist"));
    frames += id3Frame("TALB", QStringLiteral("Test Album"));

    QByteArray result("ID3", 3);
    result.append(char(3));
    result.append(char(0));
    result.append(char(0));
    appendSynchsafe(&result, static_cast<quint32>(frames.size()));
    result += frames;
    return result;
}

QByteArray id3FrameV24Utf16(const QByteArray &name, const QString &value) {
    QByteArray content;
    content.append(char(1)); // UTF-16 with BOM.
    content.append(char(0xFF));
    content.append(char(0xFE));
    for (const QChar character : value) {
        const ushort unit = character.unicode();
        content.append(static_cast<char>(unit & 0xFF));
        content.append(static_cast<char>((unit >> 8) & 0xFF));
    }
    QByteArray frame = name;
    appendSynchsafe(&frame, static_cast<quint32>(content.size()));
    frame.append("\0\0", 2);
    frame += content;
    return frame;
}

QByteArray makeId3V24Utf16() {
    QByteArray frames;
    frames += id3FrameV24Utf16("TIT2", QStringLiteral("Unicode Song"));
    frames += id3FrameV24Utf16("TPE1", QStringLiteral("Björk Artist"));
    frames += id3FrameV24Utf16("TALB", QStringLiteral("Álbum"));
    QByteArray result("ID3", 3);
    result.append(char(4));
    result.append(char(0));
    result.append(char(0));
    appendSynchsafe(&result, static_cast<quint32>(frames.size()));
    result += frames;
    return result;
}

QByteArray makeFlac() {
    QByteArray comments;
    const QByteArray vendor("Infinity Player tests");
    appendLe32(&comments, static_cast<quint32>(vendor.size()));
    comments += vendor;
    const QList<QByteArray> values{
        QByteArray("TITLE=Flac Song"),
        QByteArray("ARTIST=Flac Artist"),
        QByteArray("ALBUM=Flac Album")
    };
    appendLe32(&comments, static_cast<quint32>(values.size()));
    for (const QByteArray &value : values) {
        appendLe32(&comments, static_cast<quint32>(value.size()));
        comments += value;
    }

    QByteArray result("fLaC", 4);
    result.append(char(0x84)); // Last metadata block, type 4 (Vorbis comment).
    result.append(static_cast<char>((comments.size() >> 16) & 0xFF));
    result.append(static_cast<char>((comments.size() >> 8) & 0xFF));
    result.append(static_cast<char>(comments.size() & 0xFF));
    result += comments;
    return result;
}

QByteArray makeFlacWithLargePicture() {
    const QByteArray normal = makeFlac();
    QByteArray result("fLaC", 4);
    const QByteArray picturePayload(8 * 1024 * 1024 + 64, char(0x5A));
    result.append(char(0x06)); // PICTURE metadata block, not the last block.
    result.append(static_cast<char>((picturePayload.size() >> 16) & 0xFF));
    result.append(static_cast<char>((picturePayload.size() >> 8) & 0xFF));
    result.append(static_cast<char>(picturePayload.size() & 0xFF));
    result += picturePayload;
    result += normal.mid(4); // Append the final Vorbis-comment block.
    return result;
}

QByteArray mp4Atom(const QByteArray &type, const QByteArray &payload) {
    QByteArray result;
    appendBe32(&result, static_cast<quint32>(8 + payload.size()));
    result += type;
    result += payload;
    return result;
}

QByteArray mp4Item(const QByteArray &type, const QString &value) {
    QByteArray dataPayload;
    appendBe32(&dataPayload, 1); // UTF-8 data type.
    appendBe32(&dataPayload, 0); // Locale.
    dataPayload += value.toUtf8();
    return mp4Atom(type, mp4Atom("data", dataPayload));
}

QByteArray makeMp4() {
    QByteArray list;
    list += mp4Item(QByteArray(1, char(0xA9)) + "nam", QStringLiteral("MP4 Song"));
    list += mp4Item(QByteArray(1, char(0xA9)) + "ART", QStringLiteral("MP4 Artist"));
    list += mp4Item(QByteArray(1, char(0xA9)) + "alb", QStringLiteral("MP4 Album"));
    const QByteArray ilst = mp4Atom("ilst", list);
    const QByteArray meta = mp4Atom("meta", QByteArray(4, char(0)) + ilst);
    const QByteArray udta = mp4Atom("udta", meta);
    const QByteArray moov = mp4Atom("moov", udta);
    QByteArray ftypPayload("M4A ", 4);
    ftypPayload += QByteArray(4, char(0));
    ftypPayload += QByteArray("M4A ", 4);
    return mp4Atom("ftyp", ftypPayload) + moov;
}


QByteArray testPng() {
    return QByteArray::fromBase64("iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR4nGP4z8DwHwAFAAH/iZk9HQAAAABJRU5ErkJggg==");
}

QByteArray makeId3WithArtwork() {
    QByteArray frames;
    const QByteArray picture = QByteArray(1, char(3)) + QByteArray("image/png\0", 10)
        + QByteArray(1, char(3)) + QByteArray("Front cover\0", 12) + testPng();
    QByteArray frame("APIC", 4);
    appendBe32(&frame, static_cast<quint32>(picture.size()));
    frame.append("\0\0", 2);
    frame += picture;
    frames += id3Frame("TIT2", QStringLiteral("Artwork Song"));
    frames += frame;
    QByteArray result("ID3", 3);
    result.append(char(3));
    result.append(char(0));
    result.append(char(0));
    appendSynchsafe(&result, static_cast<quint32>(frames.size()));
    result += frames;
    return result;
}

QByteArray makeFlacWithArtwork() {
    QByteArray picture;
    appendBe32(&picture, 3);
    appendBe32(&picture, 9);
    picture += QByteArrayLiteral("image/png");
    appendBe32(&picture, 0);
    appendBe32(&picture, 1);
    appendBe32(&picture, 1);
    appendBe32(&picture, 32);
    appendBe32(&picture, 0);
    const QByteArray png = testPng();
    appendBe32(&picture, static_cast<quint32>(png.size()));
    picture += png;
    QByteArray result("fLaC", 4);
    result.append(char(0x06));
    result.append(static_cast<char>((picture.size() >> 16) & 0xFF));
    result.append(static_cast<char>((picture.size() >> 8) & 0xFF));
    result.append(static_cast<char>(picture.size() & 0xFF));
    result += picture;
    result += makeFlac().mid(4);
    return result;
}

QByteArray makeMp4WithArtwork() {
    QByteArray list;
    list += mp4Item(QByteArray(1, char(0xA9)) + "nam", QStringLiteral("MP4 Song"));
    QByteArray coverData;
    appendBe32(&coverData, 14);
    appendBe32(&coverData, 0);
    coverData += testPng();
    list += mp4Atom("covr", mp4Atom("data", coverData));
    const QByteArray ilst = mp4Atom("ilst", list);
    const QByteArray meta = mp4Atom("meta", QByteArray(4, char(0)) + ilst);
    const QByteArray udta = mp4Atom("udta", meta);
    const QByteArray moov = mp4Atom("moov", udta);
    QByteArray ftypPayload("M4A ", 4);
    ftypPayload += QByteArray(4, char(0));
    ftypPayload += QByteArray("M4A ", 4);
    return mp4Atom("ftyp", ftypPayload) + moov;
}

QByteArray readArtworkFixture(const QByteArray &bytes, const QString &suffix) {
    QTemporaryFile file(QDir::tempPath() + QStringLiteral("/infinity-art-XXXXXX.") + suffix);
    if (!file.open() || file.write(bytes) != bytes.size() || !file.flush())
        return {};
    const QString path = file.fileName();
    file.close();
    return MediaTagReader::readEmbeddedArtwork(path);
}

bool readFixture(const QByteArray &bytes, const QString &suffix, MediaTagReader::Tags *tags) {
    QTemporaryFile file(QDir::tempPath() + QStringLiteral("/infinity-tags-XXXXXX.") + suffix);
    if (!file.open())
        return false;
    if (file.write(bytes) != bytes.size() || !file.flush())
        return false;
    const QString path = file.fileName();
    file.close();
    return MediaTagReader::readLocalFile(path, tags);
}
} // namespace

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    MediaTagReader::Tags tags;

    if (!readFixture(makeId3(), QStringLiteral("mp3"), &tags)
        || tags.title != QStringLiteral("Test Song")
        || tags.artist != QStringLiteral("Test Artist")
        || tags.album != QStringLiteral("Test Album"))
        return fail(1, "ID3v2 title/artist/album tags were not parsed");

    const QByteArray expectedArtwork = testPng();
    if (readArtworkFixture(makeId3WithArtwork(), QStringLiteral("mp3")) != expectedArtwork)
        return fail(12, "ID3 APIC embedded cover artwork was not extracted");
    if (readArtworkFixture(makeFlacWithArtwork(), QStringLiteral("flac")) != expectedArtwork)
        return fail(13, "FLAC PICTURE embedded cover artwork was not extracted");
    if (readArtworkFixture(makeMp4WithArtwork(), QStringLiteral("m4a")) != expectedArtwork)
        return fail(14, "MP4 covr embedded cover artwork was not extracted");

    if (!readFixture(makeId3V24Utf16(), QStringLiteral("mp3"), &tags)
        || tags.title != QStringLiteral("Unicode Song")
        || tags.artist != QStringLiteral("Björk Artist")
        || tags.album != QStringLiteral("Álbum"))
        return fail(6, "ID3v2.4 UTF-16 text encoding was not parsed");

    if (!readFixture(makeFlac(), QStringLiteral("flac"), &tags)
        || tags.title != QStringLiteral("Flac Song")
        || tags.artist != QStringLiteral("Flac Artist")
        || tags.album != QStringLiteral("Flac Album"))
        return fail(2, "FLAC Vorbis comments were not parsed");

    if (!readFixture(makeFlacWithLargePicture(), QStringLiteral("flac"), &tags)
        || tags.title != QStringLiteral("Flac Song")
        || tags.artist != QStringLiteral("Flac Artist")
        || tags.album != QStringLiteral("Flac Album"))
        return fail(7, "FLAC Vorbis comments after a large PICTURE block were not parsed");

    if (!readFixture(makeMp4(), QStringLiteral("m4a"), &tags)
        || tags.title != QStringLiteral("MP4 Song")
        || tags.artist != QStringLiteral("MP4 Artist")
        || tags.album != QStringLiteral("MP4 Album"))
        return fail(3, "MP4 iTunes metadata atoms were not parsed");

    if (readFixture(QByteArrayLiteral("not media metadata"), QStringLiteral("bin"), &tags))
        return fail(4, "Unknown binary input was accepted as media tags");

    if (MediaTagReader::readLocalFile(QDir::tempPath(), &tags))
        return fail(5, "Directory path was accepted as a metadata source");

    QHash<QString, MediaTagReader::Tags> tagIndex;
    tagIndex.insert(QStringLiteral("a1"), {QStringLiteral("Song 1"), QStringLiteral("Artist A"), QStringLiteral("Same Album")});
    tagIndex.insert(QStringLiteral("a2"), {QStringLiteral("Song 2"), QStringLiteral("artist a"), QStringLiteral("Same Album")});
    tagIndex.insert(QStringLiteral("b1"), {QStringLiteral("Song 3"), QStringLiteral("Artist B"), QStringLiteral("Same Album")});
    tagIndex.insert(QStringLiteral("b2"), {QStringLiteral("Song 4"), QStringLiteral("Artist B"), QStringLiteral("Live")});
    tagIndex.insert(QStringLiteral("untagged"), {});
    const QStringList groupingPaths{
        QStringLiteral("a1"), QStringLiteral("a2"), QStringLiteral("b1"),
        QStringLiteral("b2"), QStringLiteral("untagged"), QStringLiteral("a1")
    };
    const auto artistGroups = MediaTagReader::groupLocalFiles(
        groupingPaths, tagIndex, MediaTagReader::GroupMode::Artist);
    if (artistGroups.size() != 2)
        return fail(8, "Artist grouping did not collapse case-only names and duplicate paths");
    const auto artistA = std::find_if(artistGroups.cbegin(), artistGroups.cend(), [](const auto &group) {
        return group.key == QStringLiteral("artist||artist a");
    });
    if (artistA == artistGroups.cend() || artistA->paths.size() != 2)
        return fail(9, "Artist group paths were not deduplicated");

    const auto albumGroups = MediaTagReader::groupLocalFiles(
        groupingPaths, tagIndex, MediaTagReader::GroupMode::Album);
    if (albumGroups.size() != 3)
        return fail(10, "Same-name albums by different artists were incorrectly combined");

    const auto combinedGroups = MediaTagReader::groupLocalFiles(
        groupingPaths, tagIndex, MediaTagReader::GroupMode::ArtistsAndAlbums);
    if (combinedGroups.size() != 5)
        return fail(11, "Combined artist/album grouping returned the wrong number of groups");

    std::puts("MediaTagReader tests passed");
    return 0;
}
