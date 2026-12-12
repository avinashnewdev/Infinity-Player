#include "LibraryStore.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QSettings>

LibraryStore::LibraryStore() {
    if (profiles().isEmpty()) {
        QSettings settings;
        settings.setValue("profiles/names", QStringList{QStringLiteral("Default")});
        settings.setValue("profiles/active", QStringLiteral("Default"));
    }
}
QString LibraryStore::dataFile() const {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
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
    QJsonObject root;
    QFile existing(dataFile());
    if (existing.open(QIODevice::ReadOnly)) {
        const auto doc = QJsonDocument::fromJson(existing.readAll());
        if (doc.isObject()) root = doc.object();
    }
    root.insert(key, items);
    QSaveFile file(dataFile());
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        file.commit();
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
QStringList LibraryStore::libraryItems() const { return toStrings(readArray("library")); }
QStringList LibraryStore::historyItems() const { return toStrings(readArray("history")); }
QStringList LibraryStore::favouriteItems() const { return toStrings(readArray("favourites")); }
