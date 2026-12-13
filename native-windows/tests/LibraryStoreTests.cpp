#include "LibraryStore.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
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
    const QString testDataRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir(testDataRoot).removeRecursively();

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

    const QString backupPath = QDir::tempPath() + QStringLiteral("/InfinityPlayer-profile-backup-test.ipprofile");
    QFile::remove(backupPath);
    const QString defaultKey = QStringLiteral("Default-")
        + QString::fromLatin1(QCryptographicHash::hash(QByteArrayLiteral("Default"), QCryptographicHash::Sha256).toHex().left(10));
    const QString defaultDirectory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/profiles/") + defaultKey;
    expect(QDir().mkpath(defaultDirectory), "default profile directory exists for playlist backup fixture");
    QFile playlistFixture(defaultDirectory + QStringLiteral("/playlist.json"));
    expect(playlistFixture.open(QIODevice::WriteOnly | QIODevice::Truncate), "playlist backup fixture can be created");
    if (playlistFixture.isOpen()) {
        playlistFixture.write(QByteArrayLiteral("[{\"url\":\"file:///music/track-a.flac\",\"title\":\"Track A\"}]"));
        playlistFixture.close();
    }
    expect(!store.exportActiveProfileBackup(defaultDirectory + QStringLiteral("/library.json")),
           "profile backup export cannot overwrite the live library store");
    expect(!store.exportActiveProfileBackup(defaultDirectory + QStringLiteral("/playlist.json")),
           "profile backup export cannot overwrite the live playlist store");
    expect(store.exportActiveProfileBackup(backupPath), "active profile backup exports successfully");
    expect(QFileInfo::exists(backupPath), "profile backup file is created");
    const QString invalidBackupPath = QDir::tempPath() + QStringLiteral("/InfinityPlayer-invalid-profile-backup.json");
    QFile invalidBackup(invalidBackupPath);
    expect(invalidBackup.open(QIODevice::WriteOnly | QIODevice::Truncate), "invalid backup fixture can be created");
    if (invalidBackup.isOpen()) { invalidBackup.write(QByteArrayLiteral("{invalid")); invalidBackup.close(); }
    expect(!store.importProfileBackup(invalidBackupPath, QStringLiteral("InvalidRestore")),
           "malformed profile backup is rejected");
    expect(!store.importProfileBackup(backupPath, QStringLiteral("../Unsafe")),
           "path-like profile name is rejected");
    QFile::remove(invalidBackupPath);


    expect(store.setActiveProfile(QStringLiteral("Work")), "named profile can be activated");
    expect(store.libraryItems().isEmpty(), "profiles isolate library contents");
    expect(store.historyItems().isEmpty(), "profiles isolate history contents");
    expect(store.favouriteItems().isEmpty(), "profiles isolate favourites");
    store.addToLibrary(QStringLiteral("file:///work/demo.mp4"));
    expect(!store.removeProfile(QStringLiteral("Default")), "Default profile cannot be deleted");
    expect(store.setActiveProfile(QStringLiteral("Default")), "Default profile can be restored");
    expect(store.isFavourite(QStringLiteral("file:///music/track-a.flac")),
           "switching profiles restores original profile favourites");

    expect(store.importProfileBackup(backupPath, QStringLiteral("Restored")), "valid profile backup imports under a new name");
    expect(store.activeProfile() == QStringLiteral("Restored"), "import activates the newly restored profile");
    expect(store.libraryItems().contains(QStringLiteral("file:///music/track-a.flac")), "profile backup restores library entries");
    expect(store.historyItems().contains(QStringLiteral("file:///music/track-a.flac")), "profile backup restores playback history");
    expect(store.favouriteItems().contains(QStringLiteral("file:///music/track-a.flac")), "profile backup restores favourites");
    const QString restoredKey = QStringLiteral("Restored-")
        + QString::fromLatin1(QCryptographicHash::hash(QByteArrayLiteral("Restored"), QCryptographicHash::Sha256).toHex().left(10));
    const QString restoredPlaylistPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/profiles/") + restoredKey + QStringLiteral("/playlist.json");
    QFile restoredPlaylist(restoredPlaylistPath);
    expect(restoredPlaylist.open(QIODevice::ReadOnly), "profile backup restores playlist storage");
    if (restoredPlaylist.isOpen()) {
        QJsonParseError playlistError;
        const QJsonDocument playlistDoc = QJsonDocument::fromJson(restoredPlaylist.readAll(), &playlistError);
        expect(playlistError.error == QJsonParseError::NoError && playlistDoc.isArray()
                   && playlistDoc.array().size() == 1,
               "restored playlist JSON remains valid");
        restoredPlaylist.close();
    }
    expect(!store.importProfileBackup(backupPath, QStringLiteral("Restored")),
           "existing profile cannot be overwritten by profile import");
    expect(store.setActiveProfile(QStringLiteral("Default")), "original Default profile remains accessible after import");
    expect(store.removeProfile(QStringLiteral("Restored")), "temporary restored profile can be removed cleanly");
    QFile::remove(backupPath);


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
