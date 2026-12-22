#include "MediaTagReader.h"

#include <QFile>
#include <QFileInfo>
#include <QObject>
#include <QVector>
#include <QtEndian>
#include <algorithm>
#include <limits>

namespace MediaTagReader {
namespace {

constexpr qint64 kMaxId3Bytes = 8 * 1024 * 1024;
constexpr qint64 kMaxFlacMetadataBytes = 8 * 1024 * 1024;
constexpr qint64 kMaxMp4MoovBytes = 16 * 1024 * 1024;
constexpr qint64 kMaxEmbeddedArtworkBytes = 8 * 1024 * 1024;

bool readAt(QFile &file, qint64 offset, qint64 length, QByteArray *result) {
    if (!result || offset < 0 || length < 0 || length > std::numeric_limits<int>::max())
        return false;
    if (offset > file.size() || length > file.size() - offset || !file.seek(offset))
        return false;
    *result = file.read(length);
    return result->size() == length;
}

quint32 bigEndian32(const char *data) {
    return qFromBigEndian<quint32>(reinterpret_cast<const uchar *>(data));
}

quint64 bigEndian64(const char *data) {
    return qFromBigEndian<quint64>(reinterpret_cast<const uchar *>(data));
}

quint32 littleEndian32(const char *data) {
    return qFromLittleEndian<quint32>(reinterpret_cast<const uchar *>(data));
}

QString decodeUtf16(const QByteArray &bytes, bool littleEndian) {
    const auto *data = reinterpret_cast<const uchar *>(bytes.constData());
    QVector<char16_t> units;
    units.reserve(bytes.size() / 2);
    for (qsizetype index = 0; index + 1 < bytes.size(); index += 2) {
        const ushort unit = littleEndian
            ? qFromLittleEndian<ushort>(data + index)
            : qFromBigEndian<ushort>(data + index);
        units.append(static_cast<char16_t>(unit));
    }
    return QString::fromUtf16(units.constData(), units.size());
}

QString cleanText(QString value) {
    value.remove(QChar::ByteOrderMark);
    value.replace(QChar(0), QStringLiteral(" / "));
    value = value.trimmed();
    while (value.contains(QStringLiteral(" /  / ")))
        value.replace(QStringLiteral(" /  / "), QStringLiteral(" / "));
    return value;
}

QString decodeId3Text(const QByteArray &frame) {
    if (frame.isEmpty())
        return {};
    const uchar encoding = static_cast<uchar>(frame.at(0));
    const QByteArray bytes = frame.mid(1);
    switch (encoding) {
    case 0:
        return cleanText(QString::fromLatin1(bytes));
    case 1:
        if (bytes.size() >= 2
            && static_cast<uchar>(bytes.at(0)) == 0xFE
            && static_cast<uchar>(bytes.at(1)) == 0xFF)
            return cleanText(decodeUtf16(bytes.mid(2), false));
        if (bytes.size() >= 2
            && static_cast<uchar>(bytes.at(0)) == 0xFF
            && static_cast<uchar>(bytes.at(1)) == 0xFE)
            return cleanText(decodeUtf16(bytes.mid(2), true));
        return cleanText(decodeUtf16(bytes, true));
    case 2:
        return cleanText(decodeUtf16(bytes, false));
    case 3:
        return cleanText(QString::fromUtf8(bytes));
    default:
        return {};
    }
}

quint32 synchsafe32(const char *data, bool *valid) {
    const auto *bytes = reinterpret_cast<const uchar *>(data);
    if ((bytes[0] | bytes[1] | bytes[2] | bytes[3]) & 0x80) {
        if (valid) *valid = false;
        return 0;
    }
    if (valid) *valid = true;
    return (static_cast<quint32>(bytes[0]) << 21)
        | (static_cast<quint32>(bytes[1]) << 14)
        | (static_cast<quint32>(bytes[2]) << 7)
        | static_cast<quint32>(bytes[3]);
}

bool parseId3(QFile &file, Tags *tags) {
    QByteArray header;
    if (!readAt(file, 0, 10, &header) || header.left(3) != QByteArrayLiteral("ID3"))
        return false;

    const int majorVersion = static_cast<uchar>(header.at(3));
    if (majorVersion < 2 || majorVersion > 4)
        return false;
    const uchar tagFlags = static_cast<uchar>(header.at(5));
    if ((majorVersion == 2 && (tagFlags & 0x40) != 0)
        || ((majorVersion == 3 || majorVersion == 4) && (tagFlags & 0xC0) != 0))
        return false; // Compression/unsynchronisation and extended headers are not decoded here.

    bool validSize = false;
    const quint32 tagBytes = synchsafe32(header.constData() + 6, &validSize);
    if (!validSize || tagBytes == 0 || tagBytes > kMaxId3Bytes
        || tagBytes > static_cast<quint64>(file.size() - 10))
        return false;

    QByteArray body;
    if (!readAt(file, 10, tagBytes, &body))
        return false;

    qsizetype offset = 0;
    while (offset < body.size()) {
        const int frameHeaderBytes = majorVersion == 2 ? 6 : 10;
        if (offset + frameHeaderBytes > body.size())
            break;

        const QByteArray frameId = body.mid(offset, majorVersion == 2 ? 3 : 4);
        if (frameId.isEmpty() || frameId.trimmed().isEmpty())
            break;

        quint32 frameBytes = 0;
        if (majorVersion == 2) {
            const auto *size = reinterpret_cast<const uchar *>(body.constData() + offset + 3);
            frameBytes = (static_cast<quint32>(size[0]) << 16)
                | (static_cast<quint32>(size[1]) << 8)
                | static_cast<quint32>(size[2]);
        } else if (majorVersion == 4) {
            bool validFrameSize = false;
            frameBytes = synchsafe32(body.constData() + offset + 4, &validFrameSize);
            if (!validFrameSize)
                break;
        } else {
            frameBytes = bigEndian32(body.constData() + offset + 4);
        }

        if (frameBytes == 0 || frameBytes > static_cast<quint64>(body.size() - offset - frameHeaderBytes))
            break;

        bool unsupportedEncodingFlags = false;
        if (majorVersion == 3) {
            const uchar formatFlags = static_cast<uchar>(body.at(offset + 9));
            unsupportedEncodingFlags = (formatFlags & 0xE0) != 0; // compressed, encrypted or grouped
        } else if (majorVersion == 4) {
            const uchar formatFlags = static_cast<uchar>(body.at(offset + 9));
            unsupportedEncodingFlags = (formatFlags & 0x4F) != 0; // grouping, compression, encryption, unsync or DLI
        }

        const QByteArray value = body.mid(offset + frameHeaderBytes, frameBytes);
        if (!unsupportedEncodingFlags) {
            const QString decoded = decodeId3Text(value);
            if (!decoded.isEmpty()) {
                if (frameId == QByteArrayLiteral("TIT2") || frameId == QByteArrayLiteral("TT2")) {
                    if (tags->title.isEmpty()) tags->title = decoded;
                } else if (frameId == QByteArrayLiteral("TPE1") || frameId == QByteArrayLiteral("TP1")) {
                    if (tags->artist.isEmpty()) tags->artist = decoded;
                } else if (frameId == QByteArrayLiteral("TALB") || frameId == QByteArrayLiteral("TAL")) {
                    if (tags->album.isEmpty()) tags->album = decoded;
                }
            }
        }
        offset += frameHeaderBytes + frameBytes;
    }
    return !tags->isEmpty();
}

bool parseFlacComments(const QByteArray &block, Tags *tags) {
    if (block.size() < 8)
        return false;
    qsizetype offset = 0;
    const quint32 vendorLength = littleEndian32(block.constData() + offset);
    offset += 4;
    if (vendorLength > static_cast<quint32>(block.size() - offset))
        return false;
    offset += vendorLength;
    if (offset + 4 > block.size())
        return false;

    const quint32 commentCount = littleEndian32(block.constData() + offset);
    offset += 4;
    if (commentCount > 100000)
        return false;

    for (quint32 index = 0; index < commentCount && offset + 4 <= block.size(); ++index) {
        const quint32 commentLength = littleEndian32(block.constData() + offset);
        offset += 4;
        if (commentLength > static_cast<quint32>(block.size() - offset))
            return false;
        const QString comment = QString::fromUtf8(block.constData() + offset,
                                                   static_cast<qsizetype>(commentLength));
        offset += commentLength;
        const qsizetype separator = comment.indexOf(QLatin1Char('='));
        if (separator <= 0)
            continue;
        const QString key = comment.left(separator).trimmed().toUpper();
        const QString value = cleanText(comment.mid(separator + 1));
        if (value.isEmpty())
            continue;
        if (key == QStringLiteral("TITLE") && tags->title.isEmpty())
            tags->title = value;
        else if (key == QStringLiteral("ARTIST") && tags->artist.isEmpty())
            tags->artist = value;
        else if (key == QStringLiteral("ALBUM") && tags->album.isEmpty())
            tags->album = value;
    }
    return !tags->isEmpty();
}

bool parseFlac(QFile &file, Tags *tags) {
    QByteArray signature;
    if (!readAt(file, 0, 4, &signature) || signature != QByteArrayLiteral("fLaC"))
        return false;

    qint64 offset = 4;
    int blockCount = 0;
    bool lastBlock = false;
    while (!lastBlock && offset + 4 <= file.size() && blockCount < 1024) {
        QByteArray blockHeader;
        if (!readAt(file, offset, 4, &blockHeader))
            return false;
        const uchar flags = static_cast<uchar>(blockHeader.at(0));
        lastBlock = (flags & 0x80) != 0;
        const uchar blockType = flags & 0x7F;
        const quint32 blockBytes = (static_cast<quint32>(static_cast<uchar>(blockHeader.at(1))) << 16)
            | (static_cast<quint32>(static_cast<uchar>(blockHeader.at(2))) << 8)
            | static_cast<quint32>(static_cast<uchar>(blockHeader.at(3)));

        if (blockBytes > static_cast<quint64>(file.size() - offset - 4))
            return false;

        if (blockType == 4) {
            if (blockBytes > static_cast<quint64>(kMaxFlacMetadataBytes))
                return false;
            QByteArray comments;
            if (!readAt(file, offset + 4, blockBytes, &comments))
                return false;
            return parseFlacComments(comments, tags);
        }

        // Skip non-comment metadata blocks by seeking; large PICTURE blocks
        // must not consume memory or prevent a later Vorbis-comment block.
        offset += 4 + blockBytes;
        ++blockCount;
    }
    return false;
}

QString decodeMp4Text(quint32 dataType, const QByteArray &bytes) {
    if (dataType == 2)
        return cleanText(decodeUtf16(bytes, false));
    return cleanText(QString::fromUtf8(bytes));
}

void parseMp4Item(const QByteArray &data, qsizetype start, qsizetype end,
                  const QByteArray &itemType, Tags *tags) {
    qsizetype offset = start;
    while (offset + 8 <= end) {
        quint64 atomBytes = bigEndian32(data.constData() + offset);
        const QByteArray atomType = data.mid(offset + 4, 4);
        qsizetype headerBytes = 8;
        if (atomBytes == 1) {
            if (offset + 16 > end)
                return;
            atomBytes = bigEndian64(data.constData() + offset + 8);
            headerBytes = 16;
        } else if (atomBytes == 0) {
            atomBytes = static_cast<quint64>(end - offset);
        }
        if (atomBytes < static_cast<quint64>(headerBytes)
            || atomBytes > static_cast<quint64>(end - offset))
            return;

        if (atomType == QByteArrayLiteral("data") && atomBytes >= static_cast<quint64>(headerBytes + 8)) {
            const quint32 dataType = bigEndian32(data.constData() + offset + headerBytes) & 0xFFFFFF;
            const qsizetype valueOffset = offset + headerBytes + 8;
            const qsizetype valueLength = static_cast<qsizetype>(atomBytes) - headerBytes - 8;
            if (dataType == 1 || dataType == 2) { // Only UTF-8 or UTF-16 text values.
                const QString value = decodeMp4Text(dataType, data.mid(valueOffset, valueLength));
                if (!value.isEmpty()) {
                if (itemType == (QByteArray(1, char(0xA9)) + QByteArrayLiteral("nam")) && tags->title.isEmpty())
                    tags->title = value;
                else if (itemType == (QByteArray(1, char(0xA9)) + QByteArrayLiteral("ART")) && tags->artist.isEmpty())
                    tags->artist = value;
                else if (itemType == (QByteArray(1, char(0xA9)) + QByteArrayLiteral("alb")) && tags->album.isEmpty())
                    tags->album = value;
                }
            }
        }
        offset += static_cast<qsizetype>(atomBytes);
    }
}

void parseMp4Boxes(const QByteArray &data, qsizetype start, qsizetype end,
                   Tags *tags, int depth) {
    if (depth > 8)
        return;
    qsizetype offset = start;
    while (offset + 8 <= end) {
        quint64 atomBytes = bigEndian32(data.constData() + offset);
        const QByteArray atomType = data.mid(offset + 4, 4);
        qsizetype headerBytes = 8;
        if (atomBytes == 1) {
            if (offset + 16 > end)
                return;
            atomBytes = bigEndian64(data.constData() + offset + 8);
            headerBytes = 16;
        } else if (atomBytes == 0) {
            atomBytes = static_cast<quint64>(end - offset);
        }
        if (atomBytes < static_cast<quint64>(headerBytes)
            || atomBytes > static_cast<quint64>(end - offset))
            return;

        qsizetype payloadStart = offset + headerBytes;
        const qsizetype payloadEnd = offset + static_cast<qsizetype>(atomBytes);
        if (atomType == QByteArrayLiteral("meta")) {
            payloadStart += 4; // FullBox version and flags precede child atoms.
            if (payloadStart <= payloadEnd)
                parseMp4Boxes(data, payloadStart, payloadEnd, tags, depth + 1);
        } else if (atomType == (QByteArray(1, char(0xA9)) + QByteArrayLiteral("nam"))
                   || atomType == (QByteArray(1, char(0xA9)) + QByteArrayLiteral("ART"))
                   || atomType == (QByteArray(1, char(0xA9)) + QByteArrayLiteral("alb"))) {
            parseMp4Item(data, payloadStart, payloadEnd, atomType, tags);
        } else if (atomType == QByteArrayLiteral("moov")
                   || atomType == QByteArrayLiteral("udta")
                   || atomType == QByteArrayLiteral("ilst")) {
            if (payloadStart <= payloadEnd)
                parseMp4Boxes(data, payloadStart, payloadEnd, tags, depth + 1);
        }
        offset += static_cast<qsizetype>(atomBytes);
        if (!tags->title.isEmpty() && !tags->artist.isEmpty() && !tags->album.isEmpty())
            return;
    }
}

bool parseMp4(QFile &file, Tags *tags) {
    qint64 offset = 0;
    while (offset + 8 <= file.size()) {
        QByteArray header;
        if (!readAt(file, offset, 16, &header)) {
            if (!readAt(file, offset, 8, &header))
                return false;
        }
        quint64 atomBytes = bigEndian32(header.constData());
        const QByteArray atomType = header.mid(4, 4);
        qint64 headerBytes = 8;
        if (atomBytes == 1) {
            if (header.size() < 16)
                return false;
            atomBytes = bigEndian64(header.constData() + 8);
            headerBytes = 16;
        } else if (atomBytes == 0) {
            atomBytes = static_cast<quint64>(file.size() - offset);
        }
        if (atomBytes < static_cast<quint64>(headerBytes)
            || atomBytes > static_cast<quint64>(file.size() - offset))
            return false;

        if (atomType == QByteArrayLiteral("moov")) {
            if (atomBytes > static_cast<quint64>(kMaxMp4MoovBytes))
                return false;
            QByteArray moov;
            if (!readAt(file, offset, static_cast<qint64>(atomBytes), &moov))
                return false;
            parseMp4Boxes(moov, headerBytes, moov.size(), tags, 0);
            return !tags->isEmpty();
        }
        offset += static_cast<qint64>(atomBytes);
    }
    return false;
}


QByteArray parseId3PictureFrame(const QByteArray &frame, bool version22) {
    if (frame.size() < 5)
        return {};
    const uchar encoding = static_cast<uchar>(frame.at(0));
    qsizetype offset = 1;
    if (version22) {
        if (frame.size() < 5)
            return {};
        offset += 3; // ID3v2.2 PIC uses a three-byte image format.
    } else {
        const qsizetype mimeEnd = frame.indexOf('\0', offset);
        if (mimeEnd < 0)
            return {};
        offset = mimeEnd + 1;
    }
    if (offset >= frame.size())
        return {};
    ++offset; // Picture type.
    if (encoding == 1 || encoding == 2) {
        const QByteArray terminator(2, char(0));
        const qsizetype descriptionEnd = frame.indexOf(terminator, offset);
        if (descriptionEnd < 0)
            return {};
        offset = descriptionEnd + 2;
    } else if (encoding == 0 || encoding == 3) {
        const qsizetype descriptionEnd = frame.indexOf('\0', offset);
        if (descriptionEnd < 0)
            return {};
        offset = descriptionEnd + 1;
    } else {
        return {};
    }
    if (offset >= frame.size() || frame.size() - offset > kMaxEmbeddedArtworkBytes)
        return {};
    return frame.mid(offset);
}

QByteArray readId3Artwork(QFile &file) {
    QByteArray header;
    if (!readAt(file, 0, 10, &header) || header.left(3) != QByteArrayLiteral("ID3"))
        return {};
    const int majorVersion = static_cast<uchar>(header.at(3));
    if (majorVersion < 2 || majorVersion > 4)
        return {};
    const uchar flags = static_cast<uchar>(header.at(5));
    if ((majorVersion == 2 && (flags & 0x40) != 0)
        || ((majorVersion == 3 || majorVersion == 4) && (flags & 0xC0) != 0))
        return {};
    bool validSize = false;
    const quint32 tagBytes = synchsafe32(header.constData() + 6, &validSize);
    if (!validSize || tagBytes == 0 || tagBytes > kMaxId3Bytes
        || tagBytes > static_cast<quint64>(file.size() - 10))
        return {};
    QByteArray body;
    if (!readAt(file, 10, tagBytes, &body))
        return {};

    qsizetype offset = 0;
    while (offset < body.size()) {
        const int frameHeaderBytes = majorVersion == 2 ? 6 : 10;
        if (offset + frameHeaderBytes > body.size())
            break;
        const QByteArray frameId = body.mid(offset, majorVersion == 2 ? 3 : 4);
        if (frameId.isEmpty() || frameId.trimmed().isEmpty())
            break;
        quint32 frameBytes = 0;
        if (majorVersion == 2) {
            const auto *size = reinterpret_cast<const uchar *>(body.constData() + offset + 3);
            frameBytes = (static_cast<quint32>(size[0]) << 16)
                | (static_cast<quint32>(size[1]) << 8) | static_cast<quint32>(size[2]);
        } else if (majorVersion == 4) {
            bool validFrameSize = false;
            frameBytes = synchsafe32(body.constData() + offset + 4, &validFrameSize);
            if (!validFrameSize)
                break;
        } else {
            frameBytes = bigEndian32(body.constData() + offset + 4);
        }
        if (frameBytes == 0
            || frameBytes > static_cast<quint64>(body.size() - offset - frameHeaderBytes))
            break;
        bool unsupportedFlags = false;
        if (majorVersion == 3) {
            unsupportedFlags = (static_cast<uchar>(body.at(offset + 9)) & 0xE0) != 0;
        } else if (majorVersion == 4) {
            unsupportedFlags = (static_cast<uchar>(body.at(offset + 9)) & 0x4F) != 0;
        }
        const bool pictureFrame = majorVersion == 2
            ? frameId == QByteArrayLiteral("PIC")
            : frameId == QByteArrayLiteral("APIC");
        if (pictureFrame && !unsupportedFlags) {
            const QByteArray artwork = parseId3PictureFrame(
                body.mid(offset + frameHeaderBytes, frameBytes), majorVersion == 2);
            if (!artwork.isEmpty())
                return artwork;
        }
        offset += frameHeaderBytes + frameBytes;
    }
    return {};
}

QByteArray parseFlacPicture(const QByteArray &picture) {
    qsizetype offset = 0;
    const auto readLength = [&picture, &offset](quint32 *length) {
        if (!length || offset < 0 || picture.size() - offset < 4)
            return false;
        *length = bigEndian32(picture.constData() + offset);
        offset += 4;
        return true;
    };

    quint32 ignored = 0;
    quint32 mimeLength = 0;
    if (!readLength(&ignored) || !readLength(&mimeLength)
        || mimeLength > static_cast<quint32>(picture.size() - offset))
        return {};
    offset += mimeLength;
    quint32 descriptionLength = 0;
    if (!readLength(&descriptionLength)
        || descriptionLength > static_cast<quint32>(picture.size() - offset))
        return {};
    offset += descriptionLength;
    if (picture.size() - offset < 16)
        return {};
    offset += 16; // Width, height, colour depth and indexed-colour count.
    quint32 imageLength = 0;
    if (!readLength(&imageLength) || imageLength == 0
        || imageLength > kMaxEmbeddedArtworkBytes
        || imageLength > static_cast<quint32>(picture.size() - offset))
        return {};
    return picture.mid(offset, static_cast<qsizetype>(imageLength));
}

QByteArray readFlacArtwork(QFile &file) {
    QByteArray signature;
    if (!readAt(file, 0, 4, &signature) || signature != QByteArrayLiteral("fLaC"))
        return {};
    qint64 offset = 4;
    int blockCount = 0;
    bool lastBlock = false;
    while (!lastBlock && offset + 4 <= file.size() && blockCount < 1024) {
        QByteArray header;
        if (!readAt(file, offset, 4, &header))
            return {};
        const uchar flags = static_cast<uchar>(header.at(0));
        lastBlock = (flags & 0x80) != 0;
        const uchar blockType = flags & 0x7F;
        const quint32 blockBytes = (static_cast<quint32>(static_cast<uchar>(header.at(1))) << 16)
            | (static_cast<quint32>(static_cast<uchar>(header.at(2))) << 8)
            | static_cast<quint32>(static_cast<uchar>(header.at(3)));
        if (blockBytes > static_cast<quint64>(file.size() - offset - 4))
            return {};
        if (blockType == 6 && blockBytes > 0
            && blockBytes <= static_cast<quint64>(kMaxEmbeddedArtworkBytes + 1024 * 1024)) {
            QByteArray picture;
            if (!readAt(file, offset + 4, blockBytes, &picture))
                return {};
            const QByteArray artwork = parseFlacPicture(picture);
            if (!artwork.isEmpty())
                return artwork;
        }
        offset += 4 + blockBytes;
        ++blockCount;
    }
    return {};
}

QByteArray parseMp4CoverAtom(const QByteArray &data, qsizetype start, qsizetype end) {
    qsizetype offset = start;
    while (offset + 8 <= end) {
        quint64 atomBytes = bigEndian32(data.constData() + offset);
        const QByteArray atomType = data.mid(offset + 4, 4);
        qsizetype headerBytes = 8;
        if (atomBytes == 1) {
            if (offset + 16 > end)
                return {};
            atomBytes = bigEndian64(data.constData() + offset + 8);
            headerBytes = 16;
        } else if (atomBytes == 0) {
            atomBytes = static_cast<quint64>(end - offset);
        }
        if (atomBytes < static_cast<quint64>(headerBytes)
            || atomBytes > static_cast<quint64>(end - offset))
            return {};
        if (atomType == QByteArrayLiteral("data")
            && atomBytes >= static_cast<quint64>(headerBytes + 8)) {
            const quint32 dataType = bigEndian32(data.constData() + offset + headerBytes) & 0xFFFFFF;
            const qsizetype valueOffset = offset + headerBytes + 8;
            const qsizetype valueLength = static_cast<qsizetype>(atomBytes) - headerBytes - 8;
            if ((dataType == 13 || dataType == 14) && valueLength > 0
                && valueLength <= kMaxEmbeddedArtworkBytes)
                return data.mid(valueOffset, valueLength);
        }
        offset += static_cast<qsizetype>(atomBytes);
    }
    return {};
}

QByteArray findMp4Artwork(const QByteArray &data, qsizetype start, qsizetype end, int depth) {
    if (depth > 8)
        return {};
    qsizetype offset = start;
    while (offset + 8 <= end) {
        quint64 atomBytes = bigEndian32(data.constData() + offset);
        const QByteArray atomType = data.mid(offset + 4, 4);
        qsizetype headerBytes = 8;
        if (atomBytes == 1) {
            if (offset + 16 > end)
                return {};
            atomBytes = bigEndian64(data.constData() + offset + 8);
            headerBytes = 16;
        } else if (atomBytes == 0) {
            atomBytes = static_cast<quint64>(end - offset);
        }
        if (atomBytes < static_cast<quint64>(headerBytes)
            || atomBytes > static_cast<quint64>(end - offset))
            return {};
        qsizetype payloadStart = offset + headerBytes;
        const qsizetype payloadEnd = offset + static_cast<qsizetype>(atomBytes);
        if (atomType == QByteArrayLiteral("covr")) {
            const QByteArray artwork = parseMp4CoverAtom(data, payloadStart, payloadEnd);
            if (!artwork.isEmpty())
                return artwork;
        } else if (atomType == QByteArrayLiteral("meta")) {
            payloadStart += 4; // FullBox version and flags.
            if (payloadStart <= payloadEnd) {
                const QByteArray artwork = findMp4Artwork(data, payloadStart, payloadEnd, depth + 1);
                if (!artwork.isEmpty())
                    return artwork;
            }
        } else if (atomType == QByteArrayLiteral("moov")
                   || atomType == QByteArrayLiteral("udta")
                   || atomType == QByteArrayLiteral("ilst")) {
            const QByteArray artwork = findMp4Artwork(data, payloadStart, payloadEnd, depth + 1);
            if (!artwork.isEmpty())
                return artwork;
        }
        offset += static_cast<qsizetype>(atomBytes);
    }
    return {};
}

QByteArray readMp4Artwork(QFile &file) {
    qint64 offset = 0;
    while (offset + 8 <= file.size()) {
        QByteArray header;
        if (!readAt(file, offset, 16, &header)) {
            if (!readAt(file, offset, 8, &header))
                return {};
        }
        quint64 atomBytes = bigEndian32(header.constData());
        const QByteArray atomType = header.mid(4, 4);
        qint64 headerBytes = 8;
        if (atomBytes == 1) {
            if (header.size() < 16)
                return {};
            atomBytes = bigEndian64(header.constData() + 8);
            headerBytes = 16;
        } else if (atomBytes == 0) {
            atomBytes = static_cast<quint64>(file.size() - offset);
        }
        if (atomBytes < static_cast<quint64>(headerBytes)
            || atomBytes > static_cast<quint64>(file.size() - offset))
            return {};
        if (atomType == QByteArrayLiteral("moov")) {
            if (atomBytes > static_cast<quint64>(kMaxMp4MoovBytes))
                return {};
            QByteArray moov;
            if (!readAt(file, offset, static_cast<qint64>(atomBytes), &moov))
                return {};
            return findMp4Artwork(moov, headerBytes, moov.size(), 0);
        }
        offset += static_cast<qint64>(atomBytes);
    }
    return {};
}

} // namespace

QByteArray readEmbeddedArtwork(const QString &path) {
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile() || info.isSymLink() || info.size() <= 0)
        return {};
    QFile file(info.absoluteFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return {};
    QByteArray signature;
    if (!readAt(file, 0, qMin<qint64>(10, file.size()), &signature))
        return {};
    if (signature.startsWith(QByteArrayLiteral("ID3")))
        return readId3Artwork(file);
    if (signature.startsWith(QByteArrayLiteral("fLaC")))
        return readFlacArtwork(file);
    return readMp4Artwork(file);
}

bool readLocalFile(const QString &path, Tags *tags) {
    if (!tags)
        return false;
    *tags = {};
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile() || info.isSymLink())
        return false;

    QFile file(info.absoluteFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return false;

    QByteArray signature;
    if (!readAt(file, 0, qMin<qint64>(10, file.size()), &signature))
        return false;
    if (signature.startsWith(QByteArrayLiteral("ID3")))
        return parseId3(file, tags);
    if (signature.startsWith(QByteArrayLiteral("fLaC")))
        return parseFlac(file, tags);
    return parseMp4(file, tags);
}

QVector<Group> groupLocalFiles(const QStringList &paths,
                               const QHash<QString, Tags> &tagsByPath,
                               GroupMode mode) {
    QHash<QString, Group> grouped;
    const auto addGroup = [&grouped](const QString &path, const QString &type,
                                     const QString &name, const QString &artist) {
        if (name.trimmed().isEmpty())
            return;
        const QString identity = type + QLatin1Char('|')
            + artist.toCaseFolded() + QLatin1Char('|') + name.toCaseFolded();
        auto it = grouped.find(identity);
        if (it == grouped.end()) {
            Group group;
            group.key = identity;
            if (type == QStringLiteral("artist")) {
                group.label = QObject::tr("Artist · %1").arg(name);
            } else {
                group.label = artist.isEmpty()
                    ? QObject::tr("Album · %1").arg(name)
                    : QObject::tr("Album · %1 — %2").arg(name, artist);
            }
            it = grouped.insert(identity, group);
        }
        if (!it->paths.contains(path))
            it->paths.append(path);
    };

    for (const QString &path : paths) {
        const auto tags = tagsByPath.constFind(path);
        if (tags == tagsByPath.cend() || tags->isEmpty())
            continue;
        if (mode == GroupMode::Artist || mode == GroupMode::ArtistsAndAlbums)
            addGroup(path, QStringLiteral("artist"), tags->artist, QString());
        if (mode == GroupMode::Album || mode == GroupMode::ArtistsAndAlbums)
            addGroup(path, QStringLiteral("album"), tags->album, tags->artist);
    }

    QVector<Group> result;
    result.reserve(grouped.size());
    for (auto it = grouped.cbegin(); it != grouped.cend(); ++it)
        result.append(it.value());
    std::stable_sort(result.begin(), result.end(), [](const Group &left, const Group &right) {
        return QString::compare(left.label, right.label, Qt::CaseInsensitive) < 0;
    });
    return result;
}

} // namespace MediaTagReader
