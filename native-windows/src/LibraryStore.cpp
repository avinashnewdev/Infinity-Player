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
#include <QDebug>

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
