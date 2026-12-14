#include "ProfileAssetStore.h"

#include <QFileInfo>
#include <QDir>
#include <QImage>
#include <QImageReader>
#include <QSaveFile>
#include <QSize>

namespace ProfileAssetStore {

bool saveValidatedAvatar(const QString &sourcePath, const QString &destinationPath) {
    const QFileInfo source(sourcePath);
    constexpr qint64 maximumSourceBytes = 8 * 1024 * 1024;
    constexpr qint64 maximumPixels = 16'000'000;
    constexpr int maximumEdge = 4096;
    constexpr int maximumAvatarEdge = 512;
    constexpr qint64 maximumOutputBytes = 2 * 1024 * 1024;

    if (!source.exists() || !source.isFile()
        || source.size() <= 0 || source.size() > maximumSourceBytes)
        return false;

    QImageReader reader(sourcePath);
    reader.setAutoTransform(true);
    const QSize dimensions = reader.size();
    if (!dimensions.isValid() || dimensions.width() <= 0 || dimensions.height() <= 0
        || dimensions.width() > maximumEdge || dimensions.height() > maximumEdge
        || static_cast<qint64>(dimensions.width()) * dimensions.height() > maximumPixels)
        return false;

    QImage image = reader.read();
    if (image.isNull() || image.width() <= 0 || image.height() <= 0
        || image.width() > maximumEdge || image.height() > maximumEdge
        || static_cast<qint64>(image.width()) * image.height() > maximumPixels)
        return false;

    if (image.width() > maximumAvatarEdge || image.height() > maximumAvatarEdge) {
        image = image.scaled(QSize(maximumAvatarEdge, maximumAvatarEdge),
                             Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    if (image.isNull())
        return false;

    // QSaveFile keeps the existing avatar intact unless the normalized PNG is complete.
    QSaveFile output(destinationPath);
    if (!output.open(QIODevice::WriteOnly))
        return false;
    if (!image.save(&output, "PNG") || output.size() > maximumOutputBytes) {
        output.cancelWriting();
        return false;
    }
    return output.commit();
}

bool isWithinAllowedDirectories(const QString &filePath, const QStringList &allowedDirectories) {
    const QFileInfo fileInfo(filePath);
    if (!fileInfo.exists() || !fileInfo.isFile())
        return false;

    const QString canonicalFile = QDir::fromNativeSeparators(fileInfo.canonicalFilePath());
    if (canonicalFile.isEmpty())
        return false;

    for (const QString &allowedDirectory : allowedDirectories) {
        const QFileInfo directoryInfo(allowedDirectory);
        if (!directoryInfo.exists() || !directoryInfo.isDir())
            continue;
        const QString canonicalDirectory =
            QDir::fromNativeSeparators(directoryInfo.canonicalFilePath());
        if (canonicalDirectory.isEmpty())
            continue;

        QString prefix = canonicalDirectory;
        if (!prefix.endsWith(QLatin1Char('/')))
            prefix.append(QLatin1Char('/'));
#ifdef Q_OS_WIN
        if (canonicalFile.startsWith(prefix, Qt::CaseInsensitive))
            return true;
#else
        if (canonicalFile.startsWith(prefix, Qt::CaseSensitive))
            return true;
#endif
    }
    return false;
}

} // namespace ProfileAssetStore
