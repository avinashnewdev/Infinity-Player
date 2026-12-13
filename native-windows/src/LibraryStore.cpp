#include "LibraryStore.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QSettings>
#include <QRegularExpression>
#include <QCryptographicHash>
#include <QDateTime>
#include <QBuffer>
#include <QImage>
#include <QImageReader>
#include <QJsonParseError>
#include <QUuid>
#include <QDebug>
#include <QUrl>
#include <QVector>
#include <algorithm>

static bool isValidSavedPlaylistName(const QString &name);
static bool isValidSavedPlaylistEntries(const QJsonArray &entries);

LibraryStore::LibraryStore() {
    if (profiles().isEmpty()) {
        QSettings settings;
        settings.setValue("profiles/names", QStringList{QStringLiteral("Default")});
        settings.setValue("profiles/active", QStringLiteral("Default"));
    }
    // One-time migration from the earlier shared store into the Default profile.
    const QString legacy = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/library.json");
    const QString profileFile = dataFile();
    if (activeProfile() == QStringLiteral("Default") && !QFileInfo::exists(profileFile) && QFileInfo::exists(legacy)) {
        QDir().mkpath(QFileInfo(profileFile).absolutePath());
        QFile::copy(legacy, profileFile);
    }
}
static QString profileDirectoryKey(const QString &name) {
    QString safe = name.trimmed();
    if (safe.isEmpty()) safe = QStringLiteral("Default");
    safe.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]")), QStringLiteral("_"));
    const QByteArray digest = QCryptographicHash::hash(name.trimmed().toUtf8(), QCryptographicHash::Sha256).toHex().left(10);
    return safe + QLatin1Char('-') + QString::fromLatin1(digest);
}
QString LibraryStore::dataFile() const {
    const QString root = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString dir = root + QStringLiteral("/profiles/") + profileDirectoryKey(activeProfile());
    QDir().mkpath(dir);
    return dir + QStringLiteral("/library.json");
}
QJsonArray LibraryStore::readArray(const QString &key) const {
    QFile file(dataFile());
    if (!file.open(QIODevice::ReadOnly)) return {};
    const auto doc = QJsonDocument::fromJson(file.readAll());
    return doc.isObject() ? doc.object().value(key).toArray() : QJsonArray{};
}
QJsonObject LibraryStore::readStoreObject() const {
    QFile file(dataFile());
    if (!file.exists())
        return {};
    if (file.size() > 20 * 1024 * 1024 || !file.open(QIODevice::ReadOnly))
        return {};
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return {};
    return document.object();
}

bool LibraryStore::writeStoreObject(const QJsonObject &root) const {
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (bytes.size() > 20 * 1024 * 1024)
        return false;
    const QString path = dataFile();
    QFile existing(path);
    if (existing.exists()) {
        if (existing.size() > 20 * 1024 * 1024 || !existing.open(QIODevice::ReadOnly))
            return false;
        QJsonParseError parseError;
        const QJsonDocument previous = QJsonDocument::fromJson(existing.readAll(), &parseError);
        existing.close();
        if (parseError.error != QJsonParseError::NoError || !previous.isObject())
            return false;
    }
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly))
        return false;
    if (output.write(bytes) != bytes.size() || !output.commit()) {
        output.cancelWriting();
        return false;
    }
    return true;
}

void LibraryStore::writeArray(const QString &key, const QJsonArray &items) const {
    const QString path = dataFile();
    QJsonObject root;
    QFile existing(path);
    if (existing.open(QIODevice::ReadOnly)) {
        const QByteArray bytes = existing.readAll();
        if (!bytes.trimmed().isEmpty()) {
            QJsonParseError parseError;
            const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parseError);
            if (parseError.error == QJsonParseError::NoError && doc.isObject()) {
                root = doc.object();
            } else {
                // Preserve a damaged store before replacing it with a valid one.
                const QString backup = path + QStringLiteral(".corrupt-")
                    + QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz"))
                    + QStringLiteral(".json");
                // Windows does not permit QFile::copy to read a file while this
                // QFile still holds it open. Close it before preserving the
                // damaged bytes; otherwise recovery silently aborts every write.
                existing.close();
                if (!QFile::copy(path, backup)) {
                    qWarning() << "Infinity Player: could not back up damaged library store" << path;
                    return;
                }
                qWarning() << "Infinity Player: damaged library store backed up to" << backup;
            }
        }
    }
    // QSaveFile commits by replacing the destination. Release the read handle
    // first so this atomic replacement also works on Windows.
    existing.close();
    root.insert(key, items);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Infinity Player: could not open library store for writing" << path << file.errorString();
        return;
    }
    const QByteArray json = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(json) != json.size() || !file.commit()) {
        qWarning() << "Infinity Player: failed to commit library store" << path << file.errorString();
        file.cancelWriting();
    }
}
void LibraryStore::appendUnique(const QString &key, const QString &location, int limit) {
    if (location.trimmed().isEmpty()) return;
    QJsonArray items = readArray(key);
    for (int i = items.size() - 1; i >= 0; --i)
        if (items.at(i).toString() == location) items.removeAt(i);
    items.prepend(location);
    if (limit > 0) while (items.size() > limit) items.removeLast();
    writeArray(key, items);
}
QStringList LibraryStore::profiles() const {
    QSettings settings;
    return settings.value("profiles/names", QStringList{QStringLiteral("Default")}).toStringList();
}
QString LibraryStore::activeProfile() const {
    QSettings settings;
    return settings.value("profiles/active", QStringLiteral("Default")).toString();
}
bool LibraryStore::removeProfile(const QString &name) {
    const QString clean = name.trimmed();
    if (clean.isEmpty() || clean == QStringLiteral("Default")) return false;
    QSettings settings;
    QStringList names = profiles();
    if (!names.contains(clean)) return false;
    names.removeAll(clean);
    settings.setValue("profiles/names", names);
    if (activeProfile() == clean) settings.setValue("profiles/active", QStringLiteral("Default"));

    // Profile metadata is stored in QSettings rather than the per-profile JSON.
    // Remove it together with the profile so deleted avatars/bios are not left behind.
    const QString metadataGroup = QStringLiteral("profiles/metadata/") + clean;
    settings.beginGroup(metadataGroup);
    const QString avatar = settings.value(QStringLiteral("avatar")).toString();
    settings.endGroup();
    settings.remove(metadataGroup);

    // Only delete avatar files owned by this application. Never remove an
    // arbitrary external file path that may have been selected as the source.
    const QString avatarRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/profile-avatars");
    const QString canonicalRoot = QDir(avatarRoot).canonicalPath();
    const QString canonicalAvatar = QFileInfo(avatar).canonicalFilePath();
    if (!canonicalRoot.isEmpty() && !canonicalAvatar.isEmpty()) {
#ifdef Q_OS_WIN
        const Qt::CaseSensitivity pathCase = Qt::CaseInsensitive;
#else
        const Qt::CaseSensitivity pathCase = Qt::CaseSensitive;
#endif
        // QFileInfo::canonicalFilePath() uses Qt's forward-slash form on
        // Windows, while QDir::separator() returns a native backslash there.
        // Normalize both paths to the same separator before the ownership check.
        const QString ownedPrefix = QDir::fromNativeSeparators(QDir::cleanPath(canonicalRoot))
            + QLatin1Char('/');
        const QString candidate = QDir::fromNativeSeparators(QDir::cleanPath(canonicalAvatar));
        if (candidate.startsWith(ownedPrefix, pathCase)) {
            QFile::remove(QDir::toNativeSeparators(candidate));
        }
    }

    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/profiles/") + profileDirectoryKey(clean);
    QDir(dir).removeRecursively();
    settings.sync();
    return true;
}
bool LibraryStore::exportActiveProfileBackup(const QString &filePath) const {
    if (filePath.trimmed().isEmpty())
        return false;

    const QString currentDataPath = dataFile();
    const QString playlistPath = QFileInfo(currentDataPath).absolutePath() + QStringLiteral("/playlist.json");
    const QString savedPlaylistsPath = QFileInfo(currentDataPath).absolutePath() + QStringLiteral("/saved-playlists.json");
    const QString outputPath = QDir::cleanPath(QFileInfo(filePath).absoluteFilePath());
#ifdef Q_OS_WIN
    const Qt::CaseSensitivity pathCase = Qt::CaseInsensitive;
#else
    const Qt::CaseSensitivity pathCase = Qt::CaseSensitive;
#endif
    if (QString::compare(outputPath, QDir::cleanPath(QFileInfo(currentDataPath).absoluteFilePath()), pathCase) == 0
        || QString::compare(outputPath, QDir::cleanPath(QFileInfo(playlistPath).absoluteFilePath()), pathCase) == 0
        || QString::compare(outputPath, QDir::cleanPath(QFileInfo(savedPlaylistsPath).absoluteFilePath()), pathCase) == 0)
        return false;

    QJsonObject libraryObject;
    QFile libraryFile(currentDataPath);
    if (libraryFile.exists()) {
        if (libraryFile.size() > 20 * 1024 * 1024 || !libraryFile.open(QIODevice::ReadOnly))
            return false;
        QJsonParseError parseError;
        const QJsonDocument libraryDocument = QJsonDocument::fromJson(libraryFile.readAll(), &parseError);
        libraryFile.close();
        if (parseError.error != QJsonParseError::NoError || !libraryDocument.isObject())
            return false;
        libraryObject = libraryDocument.object();
    }
    for (const QString &key : {QStringLiteral("library"), QStringLiteral("history"), QStringLiteral("favourites")}) {
        if (!libraryObject.value(key).isArray())
            libraryObject.insert(key, QJsonArray{});
    }

    QJsonArray playlist;
    QFile playlistFile(playlistPath);
    if (playlistFile.exists()) {
        if (playlistFile.size() > 20 * 1024 * 1024 || !playlistFile.open(QIODevice::ReadOnly))
            return false;
        QJsonParseError parseError;
        const QJsonDocument playlistDocument = QJsonDocument::fromJson(playlistFile.readAll(), &parseError);
        playlistFile.close();
        if (parseError.error != QJsonParseError::NoError || !playlistDocument.isArray())
            return false;
        playlist = playlistDocument.array();
    }

    QSettings settings;
    settings.beginGroup(QStringLiteral("profiles/metadata/") + activeProfile());
    QJsonObject metadata;
    metadata.insert(QStringLiteral("displayName"), settings.value(QStringLiteral("displayName"), activeProfile()).toString().left(128));
    metadata.insert(QStringLiteral("bio"), settings.value(QStringLiteral("bio")).toString().left(4096));
    const QString avatarPath = settings.value(QStringLiteral("avatar")).toString();
    if (!avatarPath.isEmpty()
        && QString::compare(outputPath, QDir::cleanPath(QFileInfo(avatarPath).absoluteFilePath()), pathCase) == 0) {
        settings.endGroup();
        return false;
    }
    QFile avatarFile(avatarPath);
    if (avatarFile.exists() && avatarFile.size() > 0 && avatarFile.size() <= 4 * 1024 * 1024
        && avatarFile.open(QIODevice::ReadOnly)) {
        QImageReader reader(&avatarFile);
        reader.setAutoTransform(true);
        const QSize avatarSize = reader.size();
        if (avatarSize.isValid() && avatarSize.width() <= 4096 && avatarSize.height() <= 4096
            && static_cast<qint64>(avatarSize.width()) * avatarSize.height() <= 16777216) {
            QImage image = reader.read();
            if (!image.isNull()) {
                image = image.scaled(512, 512, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                QByteArray pngBytes;
                QBuffer buffer(&pngBytes);
                if (buffer.open(QIODevice::WriteOnly) && image.save(&buffer, "PNG")
                    && pngBytes.size() <= 2 * 1024 * 1024)
                    metadata.insert(QStringLiteral("avatarPngBase64"), QString::fromLatin1(pngBytes.toBase64()));
            }
        }
        avatarFile.close();
    }
    settings.endGroup();

    QJsonObject savedPlaylistsObject;
    if (!readSavedPlaylists(&savedPlaylistsObject))
        return false;

    QJsonObject backup;
    backup.insert(QStringLiteral("format"), QStringLiteral("InfinityPlayerProfileBackup"));
    backup.insert(QStringLiteral("version"), 1);
    backup.insert(QStringLiteral("profileName"), activeProfile());
    backup.insert(QStringLiteral("library"), libraryObject);
    backup.insert(QStringLiteral("playlist"), playlist);
    backup.insert(QStringLiteral("savedPlaylists"), savedPlaylistsObject);
    backup.insert(QStringLiteral("metadata"), metadata);

    const QByteArray bytes = QJsonDocument(backup).toJson(QJsonDocument::Indented);
    if (bytes.size() > 20 * 1024 * 1024)
        return false;
    QSaveFile output(filePath);
    if (!output.open(QIODevice::WriteOnly))
        return false;
    if (output.write(bytes) != bytes.size() || !output.commit()) {
        output.cancelWriting();
        return false;
    }
    return true;
}

bool LibraryStore::importProfileBackup(const QString &filePath, const QString &newProfileName) {
    const QString clean = newProfileName.trimmed();
    if (filePath.trimmed().isEmpty() || clean.isEmpty() || clean == QStringLiteral("Default")
        || clean.size() > 64 || clean == QStringLiteral(".") || clean == QStringLiteral(".."))
        return false;
    for (const QChar character : clean) {
        if (character.category() == QChar::Other_Control || character == QLatin1Char('/') || character == QLatin1Char('\\'))
            return false;
    }

    QSettings settings;
    const QString previousActiveProfile = activeProfile();
    if (profiles().contains(clean))
        return false;

    QFile input(filePath);
    if (!input.open(QIODevice::ReadOnly) || input.size() <= 0 || input.size() > 20 * 1024 * 1024)
        return false;
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(input.readAll(), &parseError);
    input.close();
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return false;

    const QJsonObject backup = document.object();
    if (backup.value(QStringLiteral("format")).toString() != QStringLiteral("InfinityPlayerProfileBackup")
        || backup.value(QStringLiteral("version")).toInt(-1) != 1)
        return false;

    const QJsonObject libraryObject = backup.value(QStringLiteral("library")).toObject();
    const QJsonValue playbackStatsValue = libraryObject.value(QStringLiteral("playbackStats"));
    if (!playbackStatsValue.isUndefined()) {
        if (!playbackStatsValue.isObject() || playbackStatsValue.toObject().size() > 5000)
            return false;
        const QJsonObject playbackStats = playbackStatsValue.toObject();
        for (auto it = playbackStats.constBegin(); it != playbackStats.constEnd(); ++it) {
            if (!it.value().isObject())
                return false;
            const QJsonObject entry = it.value().toObject();
            const QString location = entry.value(QStringLiteral("location")).toString();
            const QJsonValue plays = entry.value(QStringLiteral("playCount"));
            const QJsonValue lastPlayed = entry.value(QStringLiteral("lastPlayed"));
            if (location.trimmed().isEmpty() || location.size() > 8192
                || !plays.isDouble() || plays.toDouble() < 0 || plays.toDouble() > 1000000000
                || !lastPlayed.isDouble() || lastPlayed.toDouble() < 0)
                return false;
            const bool hasPosition = entry.contains(QStringLiteral("positionMs"));
            const bool hasDuration = entry.contains(QStringLiteral("durationMs"));
            if (hasPosition != hasDuration)
                return false;
            if (hasPosition) {
                const QJsonValue position = entry.value(QStringLiteral("positionMs"));
                const QJsonValue duration = entry.value(QStringLiteral("durationMs"));
                if (!position.isDouble() || !duration.isDouble()
                    || position.toDouble() < 0 || duration.toDouble() <= 0
                    || position.toDouble() >= duration.toDouble() || duration.toDouble() > 604800000)
                    return false;
            }
        }
    }
    const auto validStringArray = [](const QJsonValue &value, int maximum) {
        if (!value.isArray() || value.toArray().size() > maximum)
            return false;
        for (const QJsonValue &entry : value.toArray()) {
            if (!entry.isString() || entry.toString().size() > 8192)
                return false;
        }
        return true;
    };
    if (!validStringArray(libraryObject.value(QStringLiteral("library")), 10000)
        || !validStringArray(libraryObject.value(QStringLiteral("history")), 500)
        || !validStringArray(libraryObject.value(QStringLiteral("favourites")), 10000))
        return false;

    const QJsonValue playlistValue = backup.value(QStringLiteral("playlist"));
    if (!playlistValue.isArray() || playlistValue.toArray().size() > 10000)
        return false;
    for (const QJsonValue &entry : playlistValue.toArray()) {
        if (entry.isString()) {
            if (entry.toString().isEmpty() || entry.toString().size() > 8192)
                return false;
            continue;
        }
        if (!entry.isObject())
            return false;
        const QJsonObject object = entry.toObject();
        if (!object.value(QStringLiteral("url")).isString()
            || object.value(QStringLiteral("url")).toString().trimmed().isEmpty()
            || object.value(QStringLiteral("url")).toString().size() > 8192)
            return false;
        for (const QString &key : {QStringLiteral("title"), QStringLiteral("group"),
                                   QStringLiteral("logo"), QStringLiteral("tvgId")}) {
            if (object.contains(key) && (!object.value(key).isString() || object.value(key).toString().size() > 2048))
                return false;
        }
    }

    QJsonObject savedPlaylistsObject;
    const QJsonValue savedPlaylistsValue = backup.value(QStringLiteral("savedPlaylists"));
    if (!savedPlaylistsValue.isUndefined()) {
        if (!savedPlaylistsValue.isObject())
            return false;
        const QJsonObject untrustedSavedPlaylists = savedPlaylistsValue.toObject();
        for (const QString &categoryName : {QStringLiteral("audio"), QStringLiteral("video")}) {
            const QJsonValue categoryValue = untrustedSavedPlaylists.value(categoryName);
            if (!categoryValue.isUndefined() && !categoryValue.isObject())
                return false;
            const QJsonObject category = categoryValue.toObject();
            if (category.size() > 500)
                return false;
            for (auto it = category.constBegin(); it != category.constEnd(); ++it) {
                if (!isValidSavedPlaylistName(it.key()) || !it.value().isArray()
                    || !isValidSavedPlaylistEntries(it.value().toArray()))
                    return false;
            }
            if (!category.isEmpty())
                savedPlaylistsObject.insert(categoryName, category);
        }
    }

    const QJsonObject metadata = backup.value(QStringLiteral("metadata")).toObject();
    const QString displayName = metadata.value(QStringLiteral("displayName")).toString(clean).left(128);
    const QString bio = metadata.value(QStringLiteral("bio")).toString().left(4096);
    QByteArray avatarPngBytes;
    if (metadata.contains(QStringLiteral("avatarPngBase64"))) {
        const QJsonValue encodedAvatar = metadata.value(QStringLiteral("avatarPngBase64"));
        if (!encodedAvatar.isString() || encodedAvatar.toString().size() > 3 * 1024 * 1024)
            return false;
        const QByteArray decoded = QByteArray::fromBase64(encodedAvatar.toString().toLatin1(),
                                                            QByteArray::AbortOnBase64DecodingErrors);
        if (decoded.isEmpty() || decoded.size() > 2 * 1024 * 1024)
            return false;
        QBuffer avatarBuffer;
        avatarBuffer.setData(decoded);
        if (!avatarBuffer.open(QIODevice::ReadOnly))
            return false;
        QImageReader avatarReader(&avatarBuffer);
        avatarReader.setDecideFormatFromContent(true);
        const QSize avatarSize = avatarReader.size();
        if (avatarReader.format().toLower() != QByteArrayLiteral("png") || !avatarSize.isValid()
            || avatarSize.width() > 512 || avatarSize.height() > 512)
            return false;
        const QImage avatarImage = avatarReader.read();
        if (avatarImage.isNull())
            return false;
        QBuffer canonicalAvatar(&avatarPngBytes);
        if (!canonicalAvatar.open(QIODevice::WriteOnly) || !avatarImage.save(&canonicalAvatar, "PNG")
            || avatarPngBytes.isEmpty() || avatarPngBytes.size() > 2 * 1024 * 1024)
            return false;
    }

    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString profilesRoot = appData + QStringLiteral("/profiles");
    if (!QDir().mkpath(profilesRoot))
        return false;
    const QString finalDirectory = profilesRoot + QLatin1Char('/') + profileDirectoryKey(clean);
    if (QFileInfo::exists(finalDirectory))
        return false;
    const QString stagingName = QStringLiteral(".import-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString stagingDirectory = profilesRoot + QLatin1Char('/') + stagingName;
    if (!QDir().mkpath(stagingDirectory))
        return false;

    const auto writeJson = [](const QString &path, const QByteArray &bytes) {
        QSaveFile output(path);
        if (!output.open(QIODevice::WriteOnly))
            return false;
        if (output.write(bytes) != bytes.size() || !output.commit()) {
            output.cancelWriting();
            return false;
        }
        return true;
    };
    const QByteArray libraryBytes = QJsonDocument(libraryObject).toJson(QJsonDocument::Indented);
    const QByteArray playlistBytes = QJsonDocument(playlistValue.toArray()).toJson(QJsonDocument::Indented);
    const QByteArray savedPlaylistsBytes = QJsonDocument(savedPlaylistsObject).toJson(QJsonDocument::Indented);
    if (!writeJson(stagingDirectory + QStringLiteral("/library.json"), libraryBytes)
        || !writeJson(stagingDirectory + QStringLiteral("/playlist.json"), playlistBytes)
        || !writeJson(stagingDirectory + QStringLiteral("/saved-playlists.json"), savedPlaylistsBytes)
        || (!avatarPngBytes.isEmpty()
            && !writeJson(stagingDirectory + QStringLiteral("/avatar.png"), avatarPngBytes))) {
        QDir(stagingDirectory).removeRecursively();
        return false;
    }

    QDir profilesDirectory(profilesRoot);
    if (!profilesDirectory.rename(stagingName, profileDirectoryKey(clean))) {
        QDir(stagingDirectory).removeRecursively();
        return false;
    }

    QStringList names = profiles();
    names.append(clean);
    settings.setValue(QStringLiteral("profiles/names"), names);
    settings.setValue(QStringLiteral("profiles/active"), clean);
    settings.beginGroup(QStringLiteral("profiles/metadata/") + clean);
    settings.setValue(QStringLiteral("displayName"), displayName);
    settings.setValue(QStringLiteral("bio"), bio);
    if (!avatarPngBytes.isEmpty())
        settings.setValue(QStringLiteral("avatar"), finalDirectory + QStringLiteral("/avatar.png"));
    else
        settings.remove(QStringLiteral("avatar"));
    settings.endGroup();
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        settings.remove(QStringLiteral("profiles/metadata/") + clean);
        QStringList restoredNames = profiles();
        restoredNames.removeAll(clean);
        settings.setValue(QStringLiteral("profiles/names"), restoredNames);
        settings.setValue(QStringLiteral("profiles/active"), previousActiveProfile);
        settings.sync();
        QDir(finalDirectory).removeRecursively();
        return false;
    }
    return true;
}

bool LibraryStore::setActiveProfile(const QString &name) {
    const QString clean = name.trimmed();
    if (clean.isEmpty()) return false;
    QSettings settings;
    QStringList names = profiles();
    if (!names.contains(clean)) names.append(clean);
    settings.setValue("profiles/names", names);
    settings.setValue("profiles/active", clean);
    return true;
}
void LibraryStore::addToLibrary(const QString &location) { appendUnique("library", location); }
void LibraryStore::addManyToLibrary(const QStringList &locations) {
    QJsonArray items = readArray("library");
    QSet<QString> existing;
    for (const auto &value : items) if (value.isString()) existing.insert(value.toString());
    bool changed = false;
    for (const QString &location : locations) {
        const QString normalized = location.trimmed();
        if (normalized.isEmpty() || existing.contains(normalized)) continue;
        existing.insert(normalized);
        items.append(normalized);
        changed = true;
    }
    if (changed) writeArray("library", items);
}
void LibraryStore::addToHistory(const QString &location) { appendUnique("history", location, 500); }
void LibraryStore::recordPlayback(const QString &location) {
    const QString clean = location.trimmed();
    if (clean.isEmpty() || clean.size() > 8192)
        return;
    QJsonObject root = readStoreObject();
    QJsonObject stats = root.value(QStringLiteral("playbackStats")).toObject();
    const QString key = QString::fromLatin1(
        QCryptographicHash::hash(clean.toUtf8(), QCryptographicHash::Sha256).toHex());
    QJsonObject entry = stats.value(key).toObject();
    entry.insert(QStringLiteral("location"), clean);
    entry.insert(QStringLiteral("playCount"), qMin(1000000000, qBound(0, entry.value(QStringLiteral("playCount")).toInt(), 1000000000) + 1));
    entry.insert(QStringLiteral("lastPlayed"), QDateTime::currentMSecsSinceEpoch());
    stats.insert(key, entry);

    constexpr int maximumEntries = 5000;
    if (stats.size() > maximumEntries) {
        QVector<QPair<QString, qint64>> oldest;
        oldest.reserve(stats.size());
        for (auto it = stats.constBegin(); it != stats.constEnd(); ++it)
            oldest.append(qMakePair(it.key(), static_cast<qint64>(it.value().toObject().value(QStringLiteral("lastPlayed")).toDouble())));
        std::sort(oldest.begin(), oldest.end(), [](const auto &a, const auto &b) { return a.second < b.second; });
        const int removeCount = stats.size() - maximumEntries;
        for (int i = 0; i < removeCount; ++i)
            stats.remove(oldest.at(i).first);
    }
    root.insert(QStringLiteral("playbackStats"), stats);
    writeStoreObject(root);
}

void LibraryStore::savePlaybackProgress(const QString &location, qint64 positionMs, qint64 durationMs) {
    const QString clean = location.trimmed();
    if (clean.isEmpty() || clean.size() > 8192 || durationMs <= 0 || durationMs > 604800000)
        return;
    QJsonObject root = readStoreObject();
    QJsonObject stats = root.value(QStringLiteral("playbackStats")).toObject();
    const QString key = QString::fromLatin1(
        QCryptographicHash::hash(clean.toUtf8(), QCryptographicHash::Sha256).toHex());
    QJsonObject entry = stats.value(key).toObject();
    entry.insert(QStringLiteral("location"), clean);
    if (positionMs < 5000 || positionMs >= durationMs - 10000) {
        entry.remove(QStringLiteral("positionMs"));
        entry.remove(QStringLiteral("durationMs"));
    } else {
        entry.insert(QStringLiteral("positionMs"), static_cast<double>(qBound<qint64>(0, positionMs, durationMs)));
        entry.insert(QStringLiteral("durationMs"), static_cast<double>(durationMs));
    }
    stats.insert(key, entry);
    root.insert(QStringLiteral("playbackStats"), stats);
    writeStoreObject(root);
}

int LibraryStore::playCount(const QString &location) const {
    const QString clean = location.trimmed();
    if (clean.isEmpty())
        return 0;
    const QJsonObject stats = readStoreObject().value(QStringLiteral("playbackStats")).toObject();
    const QString key = QString::fromLatin1(
        QCryptographicHash::hash(clean.toUtf8(), QCryptographicHash::Sha256).toHex());
    return qMax(0, stats.value(key).toObject().value(QStringLiteral("playCount")).toInt());
}

QJsonArray LibraryStore::mostPlayedItems(int limit, bool audioOnly) const {
    struct Item { QString location; int plays; qint64 lastPlayed; qint64 position; qint64 duration; };
    QVector<Item> items;
    const QJsonObject stats = readStoreObject().value(QStringLiteral("playbackStats")).toObject();
    static const QSet<QString> audioExtensions{
        QStringLiteral("mp3"), QStringLiteral("flac"), QStringLiteral("wav"), QStringLiteral("aac"),
        QStringLiteral("m4a"), QStringLiteral("ogg"), QStringLiteral("opus"), QStringLiteral("wma"),
        QStringLiteral("aiff"), QStringLiteral("alac")
    };
    for (auto it = stats.constBegin(); it != stats.constEnd(); ++it) {
        const QJsonObject entry = it.value().toObject();
        const QString location = entry.value(QStringLiteral("location")).toString();
        if (location.isEmpty())
            continue;
        if (audioOnly) {
            const QUrl url(location);
            const QString path = url.isLocalFile() ? url.toLocalFile() : (url.isValid() ? url.path() : location);
            if (!audioExtensions.contains(QFileInfo(path).suffix().toLower()))
                continue;
        }
        items.append({location,
                      qMax(0, entry.value(QStringLiteral("playCount")).toInt()),
                      static_cast<qint64>(entry.value(QStringLiteral("lastPlayed")).toDouble()),
                      static_cast<qint64>(entry.value(QStringLiteral("positionMs")).toDouble()),
                      static_cast<qint64>(entry.value(QStringLiteral("durationMs")).toDouble())});
    }
    std::sort(items.begin(), items.end(), [](const Item &a, const Item &b) {
        return a.plays == b.plays ? a.lastPlayed > b.lastPlayed : a.plays > b.plays;
    });
    QJsonArray result;
    const int count = qBound(0, limit, 100);
    for (int i = 0; i < items.size() && i < count; ++i) {
        const Item &item = items.at(i);
        result.append(QJsonObject{
            {QStringLiteral("location"), item.location},
            {QStringLiteral("playCount"), item.plays},
            {QStringLiteral("lastPlayed"), static_cast<double>(item.lastPlayed)},
            {QStringLiteral("positionMs"), static_cast<double>(item.position)},
            {QStringLiteral("durationMs"), static_cast<double>(item.duration)}
        });
    }
    return result;
}

QJsonArray LibraryStore::dailyMixItems(int limit) const {
    return mostPlayedItems(limit, true);
}

QJsonArray LibraryStore::resumableItems(int limit) const {
    QVector<QJsonObject> items;
    const QJsonObject stats = readStoreObject().value(QStringLiteral("playbackStats")).toObject();
    for (auto it = stats.constBegin(); it != stats.constEnd(); ++it) {
        const QJsonObject entry = it.value().toObject();
        const QString location = entry.value(QStringLiteral("location")).toString();
        const qint64 position = static_cast<qint64>(entry.value(QStringLiteral("positionMs")).toDouble());
        const qint64 duration = static_cast<qint64>(entry.value(QStringLiteral("durationMs")).toDouble());
        if (location.isEmpty() || duration <= 0 || position < 5000 || position >= duration - 10000)
            continue;
        items.append(entry);
    }
    std::sort(items.begin(), items.end(), [](const QJsonObject &a, const QJsonObject &b) {
        return a.value(QStringLiteral("lastPlayed")).toDouble() > b.value(QStringLiteral("lastPlayed")).toDouble();
    });
    QJsonArray result;
    const int count = qBound(0, limit, 100);
    for (int i = 0; i < items.size() && i < count; ++i)
        result.append(items.at(i));
    return result;
}

bool LibraryStore::isFavourite(const QString &location) const {
    const auto items = favouriteItems();
    return items.contains(location);
}
bool LibraryStore::toggleFavourite(const QString &location) {
    if (location.trimmed().isEmpty()) return false;
    QJsonArray items = readArray("favourites");
    bool removed = false;
    for (int i = items.size() - 1; i >= 0; --i) {
        if (items.at(i).toString() == location) { items.removeAt(i); removed = true; }
    }
    if (!removed) items.prepend(location);
    writeArray("favourites", items);
    return !removed;
}
static bool isValidSavedPlaylistName(const QString &name) {
    const QString clean = name.trimmed();
    if (clean.isEmpty() || clean.size() > 64 || clean == QStringLiteral(".") || clean == QStringLiteral(".."))
        return false;
    for (const QChar character : clean) {
        if (character.category() == QChar::Other_Control
            || character == QLatin1Char('/') || character == QLatin1Char('\\'))
            return false;
    }
    return true;
}

static bool isValidSavedPlaylistEntries(const QJsonArray &entries) {
    if (entries.isEmpty() || entries.size() > 10000)
        return false;
    for (const QJsonValue &entry : entries) {
        if (entry.isString()) {
            if (entry.toString().trimmed().isEmpty() || entry.toString().size() > 8192)
                return false;
            continue;
        }
        if (!entry.isObject())
            return false;
        const QJsonObject object = entry.toObject();
        const QJsonValue url = object.value(QStringLiteral("url"));
        if (!url.isString() || url.toString().trimmed().isEmpty() || url.toString().size() > 8192)
            return false;
        for (const QString &key : {QStringLiteral("title"), QStringLiteral("group"),
                                   QStringLiteral("logo"), QStringLiteral("tvgId")}) {
            if (object.contains(key) && (!object.value(key).isString() || object.value(key).toString().size() > 2048))
                return false;
        }
    }
    return true;
}

QString LibraryStore::savedPlaylistsFile() const {
    return QFileInfo(dataFile()).absolutePath() + QStringLiteral("/saved-playlists.json");
}

bool LibraryStore::readSavedPlaylists(QJsonObject *root) const {
    if (!root)
        return false;
    const QString path = savedPlaylistsFile();
    QFile file(path);
    if (!file.exists()) {
        *root = QJsonObject{};
        return true;
    }
    if (file.size() > 20 * 1024 * 1024 || !file.open(QIODevice::ReadOnly))
        return false;
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return false;
    *root = document.object();
    return true;
}

bool LibraryStore::writeSavedPlaylists(const QJsonObject &root) const {
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (bytes.size() > 20 * 1024 * 1024)
        return false;
    QSaveFile file(savedPlaylistsFile());
    if (!file.open(QIODevice::WriteOnly))
        return false;
    if (file.write(bytes) != bytes.size() || !file.commit()) {
        file.cancelWriting();
        return false;
    }
    return true;
}

QStringList LibraryStore::savedPlaylistNames(bool video) const {
    QJsonObject root;
    if (!readSavedPlaylists(&root))
        return {};
    QStringList names = root.value(video ? QStringLiteral("video") : QStringLiteral("audio")).toObject().keys();
    names.sort(Qt::CaseInsensitive);
    return names;
}

QJsonArray LibraryStore::savedPlaylistEntries(const QString &name, bool video) const {
    QJsonObject root;
    if (!readSavedPlaylists(&root))
        return {};
    const QJsonObject category = root.value(video ? QStringLiteral("video") : QStringLiteral("audio")).toObject();
    const QJsonArray entries = category.value(name).toArray();
    return isValidSavedPlaylistEntries(entries) ? entries : QJsonArray{};
}

bool LibraryStore::saveNamedPlaylist(const QString &name, bool video, const QJsonArray &entries, bool overwrite) {
    const QString clean = name.trimmed();
    if (!isValidSavedPlaylistName(clean) || !isValidSavedPlaylistEntries(entries))
        return false;
    QJsonObject root;
    if (!readSavedPlaylists(&root))
        return false;
    const QString key = video ? QStringLiteral("video") : QStringLiteral("audio");
    QJsonObject category = root.value(key).toObject();
    for (const QString &existing : category.keys()) {
        if (existing.compare(clean, Qt::CaseInsensitive) == 0 && existing != clean) {
            return false;
        }
    }
    if (category.contains(clean) && !overwrite)
        return false;
    if (!category.contains(clean) && category.size() >= 500)
        return false;
    category.insert(clean, entries);
    root.insert(key, category);
    return writeSavedPlaylists(root);
}

bool LibraryStore::renameNamedPlaylist(const QString &oldName, const QString &newName, bool video) {
    const QString oldClean = oldName.trimmed();
    const QString newClean = newName.trimmed();
    if (!isValidSavedPlaylistName(oldClean) || !isValidSavedPlaylistName(newClean))
        return false;
    QJsonObject root;
    if (!readSavedPlaylists(&root))
        return false;
    const QString key = video ? QStringLiteral("video") : QStringLiteral("audio");
    QJsonObject category = root.value(key).toObject();
    if (!category.contains(oldClean))
        return false;
    if (oldClean == newClean)
        return true;
    for (const QString &existing : category.keys()) {
        if (existing.compare(newClean, Qt::CaseInsensitive) == 0)
            return false;
    }
    const QJsonValue entries = category.take(oldClean);
    category.insert(newClean, entries);
    root.insert(key, category);
    return writeSavedPlaylists(root);
}

bool LibraryStore::deleteNamedPlaylist(const QString &name, bool video) {
    const QString clean = name.trimmed();
    if (clean.isEmpty())
        return false;
    QJsonObject root;
    if (!readSavedPlaylists(&root))
        return false;
    const QString key = video ? QStringLiteral("video") : QStringLiteral("audio");
    QJsonObject category = root.value(key).toObject();
    if (!category.contains(clean))
        return false;
    category.remove(clean);
    root.insert(key, category);
    return writeSavedPlaylists(root);
}

static QStringList toStrings(const QJsonArray &array) {
    QStringList result;
    for (const auto &value : array) if (value.isString()) result.append(value.toString());
    return result;
}
void LibraryStore::removeFromLibrary(const QString &location) {
    QJsonArray items = readArray("library");
    for (int i = items.size() - 1; i >= 0; --i) if (items.at(i).toString() == location) items.removeAt(i);
    writeArray("library", items);
}
void LibraryStore::removeFromHistory(const QString &location) {
    QJsonArray items = readArray("history");
    for (int i = items.size() - 1; i >= 0; --i) if (items.at(i).toString() == location) items.removeAt(i);
    writeArray("history", items);
}
void LibraryStore::clearHistory() { writeArray("history", QJsonArray{}); }
void LibraryStore::removeFavourite(const QString &location) {
    QJsonArray items = readArray("favourites");
    for (int i = items.size() - 1; i >= 0; --i) if (items.at(i).toString() == location) items.removeAt(i);
    writeArray("favourites", items);
}
QStringList LibraryStore::libraryItems() const { return toStrings(readArray("library")); }
QStringList LibraryStore::historyItems() const { return toStrings(readArray("history")); }
QStringList LibraryStore::favouriteItems() const { return toStrings(readArray("favourites")); }
