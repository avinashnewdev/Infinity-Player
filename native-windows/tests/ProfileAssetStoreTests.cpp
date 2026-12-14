#include "ProfileAssetStore.h"

#include <QCoreApplication>
#include <QFile>
#include <QImage>
#include <QImageReader>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QDebug>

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
    QTemporaryDir directory;
    if (!directory.isValid()) {
        qCritical() << "Could not create temporary test directory";
        return 1;
    }

    const QString source = directory.filePath(QStringLiteral("source.png"));
    const QString destination = directory.filePath(QStringLiteral("avatar.png"));
    if (!writeImage(source, QSize(1024, 512))
        || !ProfileAssetStore::saveValidatedAvatar(source, destination)) {
        qCritical() << "A valid avatar was not accepted";
        return 1;
    }

    QImageReader savedReader(destination);
    const QImage saved = savedReader.read();
    if (saved.isNull() || savedReader.format().toLower() != QByteArrayLiteral("png")
        || saved.size() != QSize(512, 256) || QFileInfo(destination).size() > 2 * 1024 * 1024) {
        qCritical() << "Avatar was not normalized to a bounded 512px PNG";
        return 1;
    }

    const QByteArray originalAvatar = readBytes(destination);
    const QString oversizedFile = directory.filePath(QStringLiteral("oversized.bin"));
    if (!writeBytes(oversizedFile, QByteArray(8 * 1024 * 1024 + 1, 'x'))
        || ProfileAssetStore::saveValidatedAvatar(oversizedFile, destination)
        || readBytes(destination) != originalAvatar) {
        qCritical() << "Oversized source changed the existing avatar";
        return 1;
    }

    const QString oversizedImage = directory.filePath(QStringLiteral("oversized-dimensions.png"));
    if (!writeImage(oversizedImage, QSize(4097, 2))
        || ProfileAssetStore::saveValidatedAvatar(oversizedImage, destination)
        || readBytes(destination) != originalAvatar) {
        qCritical() << "Image beyond the dimension limit was accepted or replaced the current avatar";
        return 1;
    }

    const QString corruptImage = directory.filePath(QStringLiteral("corrupt.png"));
    if (!writeBytes(corruptImage, QByteArrayLiteral("not an image"))
        || ProfileAssetStore::saveValidatedAvatar(corruptImage, destination)
        || readBytes(destination) != originalAvatar) {
        qCritical() << "Corrupt source changed the existing avatar";
        return 1;
    }

    qInfo() << "ProfileAssetStore tests passed";
    return 0;
}
