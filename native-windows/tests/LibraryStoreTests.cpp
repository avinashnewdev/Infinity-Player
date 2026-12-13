#include "LibraryStore.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <iostream>

namespace {
int failures = 0;
void expect(bool condition, const char *message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("InfinityPlayerTests"));
    QCoreApplication::setApplicationName(QStringLiteral("LibraryStoreTests"));
    QStandardPaths::setTestModeEnabled(true);

    QSettings settings;
    settings.clear();
    settings.sync();

    LibraryStore store;
    expect(store.activeProfile() == QStringLiteral("Default"), "fresh store starts in Default profile");
    store.addToLibrary(QStringLiteral("file:///music/track-a.flac"));
    store.addToLibrary(QStringLiteral("file:///music/track-a.flac"));
    expect(store.libraryItems().size() == 1, "library entries are unique");
    store.addToHistory(QStringLiteral("file:///music/track-a.flac"));
    expect(store.historyItems().size() == 1, "history records playback");

    expect(store.toggleFavourite(QStringLiteral("file:///music/track-a.flac")), "favourite toggle adds item");
    expect(store.isFavourite(QStringLiteral("file:///music/track-a.flac")), "favourite lookup finds added item");
    expect(!store.toggleFavourite(QStringLiteral("file:///music/track-a.flac")), "favourite toggle removes item");
    expect(!store.isFavourite(QStringLiteral("file:///music/track-a.flac")), "favourite lookup reflects removal");
    // Re-add the item so the profile-switch assertion verifies persistence,
    // rather than expecting an item that the test explicitly removed.
    expect(store.toggleFavourite(QStringLiteral("file:///music/track-a.flac")), "favourite can be re-added before profile switch");

    expect(store.setActiveProfile(QStringLiteral("Work")), "named profile can be activated");
    expect(store.libraryItems().isEmpty(), "profiles isolate library contents");
    expect(store.historyItems().isEmpty(), "profiles isolate history contents");
    expect(store.favouriteItems().isEmpty(), "profiles isolate favourites");
    store.addToLibrary(QStringLiteral("file:///work/demo.mp4"));
    expect(!store.removeProfile(QStringLiteral("Default")), "Default profile cannot be deleted");
    expect(store.setActiveProfile(QStringLiteral("Default")), "Default profile can be restored");
    expect(store.isFavourite(QStringLiteral("file:///music/track-a.flac")),
           "switching profiles restores original profile favourites");

    expect(store.setActiveProfile(QStringLiteral("Disposable")), "temporary profile can be created");
    store.addToLibrary(QStringLiteral("file:///temporary/discard-me.mp3"));
    const QString avatarDirectory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/profile-avatars");
    expect(QDir().mkpath(avatarDirectory), "profile avatar directory can be created");
    const QString avatarPath = avatarDirectory + QStringLiteral("/disposable-avatar.png");
    QFile avatarFile(avatarPath);
    expect(avatarFile.open(QIODevice::WriteOnly), "test avatar can be created");
    if (avatarFile.isOpen()) { avatarFile.write(QByteArrayLiteral("test-avatar")); avatarFile.close(); }
    settings.beginGroup(QStringLiteral("profiles/metadata/Disposable"));
    settings.setValue(QStringLiteral("displayName"), QStringLiteral("Disposable Profile"));
    settings.setValue(QStringLiteral("avatar"), avatarPath);
    settings.setValue(QStringLiteral("bio"), QStringLiteral("Temporary bio"));
    settings.endGroup();
    settings.sync();
    expect(store.removeProfile(QStringLiteral("Disposable")), "non-default profile can be deleted");
    settings.beginGroup(QStringLiteral("profiles/metadata/Disposable"));
    expect(settings.allKeys().isEmpty(), "deleting a profile removes its saved metadata");
    settings.endGroup();
    expect(!QFileInfo::exists(avatarPath), "deleting a profile removes its app-owned avatar file");
    expect(store.activeProfile() == QStringLiteral("Default"), "deleting active profile returns to Default");
    expect(!store.profiles().contains(QStringLiteral("Disposable")), "deleted profile is removed from profile list");
    expect(store.libraryItems() == QStringList{QStringLiteral("file:///music/track-a.flac")},
           "switching back restores original profile library");

    for (int i = 0; i < 510; ++i)
        store.addToHistory(QStringLiteral("file:///history/%1.mp3").arg(i));
    const QStringList history = store.historyItems();
    expect(history.size() == 500, "history is capped at 500 entries");
    expect(!history.isEmpty() && history.first() == QStringLiteral("file:///history/509.mp3"),
           "history keeps newest entry first");
    store.clearHistory();
    expect(store.historyItems().isEmpty(), "clear history removes all entries");

    // A damaged profile store must be backed up before the next write replaces it.
    const QString profileDirectory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/profiles/Default-")
        + QString::fromLatin1(QCryptographicHash::hash(QByteArrayLiteral("Default"), QCryptographicHash::Sha256).toHex().left(10));
    const QString storePath = profileDirectory + QStringLiteral("/library.json");
    QFile damagedStore(storePath);
    expect(damagedStore.open(QIODevice::WriteOnly | QIODevice::Truncate), "test can create a damaged store fixture");
    if (damagedStore.isOpen()) {
        damagedStore.write(QByteArrayLiteral("{ definitely-not-valid-json"));
        damagedStore.close();
        store.addToHistory(QStringLiteral("file:///recovery/recovered.mp3"));
        const QStringList backups = QDir(profileDirectory).entryList(
            QStringList{QStringLiteral("library.json.corrupt-*.json")}, QDir::Files);
        expect(!backups.isEmpty(), "damaged store is preserved in a timestamped backup");
        if (!backups.isEmpty()) {
            QFile backup(profileDirectory + QLatin1Char('/') + backups.first());
            expect(backup.open(QIODevice::ReadOnly)
                   && backup.readAll() == QByteArrayLiteral("{ definitely-not-valid-json"),
                   "corrupt backup retains original bytes");
        }
        expect(store.historyItems().contains(QStringLiteral("file:///recovery/recovered.mp3")),
               "store accepts new writes after preserving damaged data");
    }

    settings.clear();
    settings.sync();
    if (failures == 0) {
        std::cout << "LibraryStore tests passed\n";
        return 0;
    }
    std::cerr << failures << " LibraryStore test(s) failed\n";
    return 1;
}
