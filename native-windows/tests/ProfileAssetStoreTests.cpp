#include "ProfileAssetStore.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QImage>
#include <QImageReader>
#include <QLibraryInfo>
#include <QTemporaryDir>
#include <cstdio>

static int fail(int code, const char *message) {
    std::fprintf(stderr, "ProfileAssetStoreTests: %s (exit %d)\n", message, code);
    return code;
}

static bool writeImage(const QString &path, const QSize &size) {
    QImage image(size, QImage::Format_ARGB32);
    if (image.isNull())
        return false;
    image.fill(qRgba(25, 90, 160, 255));
    return image.save(path, "PNG");
}

static bool writeBytes(const QString &path, const QByteArray &bytes) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

static QByteArray readBytes(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return file.readAll();
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    // The workflow runs CTest before windeployqt. Point Qt directly at the
    // image-format plugins shipped with the installed Qt SDK.
    QCoreApplication::addLibraryPath(QLibraryInfo::path(QLibraryInfo::PluginsPath));

    QTemporaryDir directory;
    if (!directory.isValid())
        return fail(1, "could not create temporary test directory");

    const QString source = directory.filePath(QStringLiteral("source.png"));
    const QString destination = directory.filePath(QStringLiteral("avatar.png"));
    if (!writeImage(source, QSize(1024, 512)))
        return fail(2, "could not generate the PNG fixture (imageformats plugin unavailable)");
    if (!ProfileAssetStore::saveValidatedAvatar(source, destination))
        return fail(3, "a valid avatar was not accepted");

    QImageReader savedReader(destination);
    const QImage saved = savedReader.read();
    const QByteArray originalAvatar = readBytes(destination);
    const QByteArray pngSignature = QByteArray::fromHex("89504e470d0a1a0a");
    const qint64 savedBytes = QFileInfo(destination).size();
    if (saved.isNull() || !originalAvatar.startsWith(pngSignature)
        || saved.size() != QSize(512, 256) || savedBytes <= 0
        || savedBytes > 2 * 1024 * 1024) {
        std::fprintf(stderr, "Avatar output diagnostics: null=%d pngSignature=%d dimensions=%dx%d bytes=%lld\n",
                     saved.isNull() ? 1 : 0, originalAvatar.startsWith(pngSignature) ? 1 : 0,
                     saved.width(), saved.height(), static_cast<long long>(savedBytes));
        return fail(4, "avatar was not normalized to a bounded 512px PNG");
    }
    if (originalAvatar.isEmpty())
        return fail(5, "normalized avatar output could not be read");

    const QString oversizedFile = directory.filePath(QStringLiteral("oversized.bin"));
    if (!writeBytes(oversizedFile, QByteArray(8 * 1024 * 1024 + 1, 'x')))
        return fail(6, "could not generate oversized file fixture");
    if (ProfileAssetStore::saveValidatedAvatar(oversizedFile, destination)
        || readBytes(destination) != originalAvatar)
        return fail(7, "oversized source was accepted or replaced the existing avatar");

    const QString oversizedImage = directory.filePath(QStringLiteral("oversized-dimensions.png"));
    if (!writeImage(oversizedImage, QSize(4097, 2)))
        return fail(8, "could not generate oversized-dimensions fixture");
    if (ProfileAssetStore::saveValidatedAvatar(oversizedImage, destination)
        || readBytes(destination) != originalAvatar)
        return fail(9, "image beyond the dimension limit was accepted or replaced the current avatar");

    const QString corruptImage = directory.filePath(QStringLiteral("corrupt.png"));
    if (!writeBytes(corruptImage, QByteArrayLiteral("not an image")))
        return fail(10, "could not generate corrupt-image fixture");
    if (ProfileAssetStore::saveValidatedAvatar(corruptImage, destination)
        || readBytes(destination) != originalAvatar)
        return fail(11, "corrupt source was accepted or changed the existing avatar");


    // Artwork metadata paths are accepted only inside canonical VLC cache roots.
    const QString artCache = directory.filePath(QStringLiteral("vlc/art"));
    if (!QDir().mkpath(artCache))
        return fail(12, "could not create fake VLC artwork cache");
    const QString trustedArtwork = QDir(artCache).filePath(QStringLiteral("cover.jpg"));
    const QString outsideArtwork = directory.filePath(QStringLiteral("private.png"));
    if (!writeBytes(trustedArtwork, QByteArrayLiteral("local artwork"))
        || !writeBytes(outsideArtwork, QByteArrayLiteral("private local file")))
        return fail(13, "could not create artwork path fixtures");
    if (!ProfileAssetStore::isWithinAllowedDirectories(trustedArtwork, QStringList{artCache}))
        return fail(14, "valid file inside VLC artwork cache was rejected");
    if (ProfileAssetStore::isWithinAllowedDirectories(outsideArtwork, QStringList{artCache}))
        return fail(15, "arbitrary local file outside VLC artwork cache was accepted");
    if (ProfileAssetStore::isWithinAllowedDirectories(artCache, QStringList{artCache}))
        return fail(16, "artwork cache directory itself was accepted as an artwork file");

    std::puts("ProfileAssetStore tests passed");
    return 0;
}
