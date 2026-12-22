#include "LibraryStore.h"
#include "ProfileStateStore.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QImage>
#include <QImageReader>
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
    expect(!store.setActiveProfile(QStringLiteral("../Unsafe")), "profile names reject path-like values");
    expect(!store.setActiveProfile(QStringLiteral("Team/Share")), "profile names reject settings path separators");
    expect(!store.setActiveProfile(QString(65, QLatin1Char('A'))), "profile names are limited to 64 characters");
    expect(!store.setActiveProfile(QStringLiteral("..")), "profile names reject dot path components");
    store.addToLibrary(QStringLiteral("file:///music/track-a.flac"));
    store.addToLibrary(QStringLiteral("file:///music/track-a.flac"));
    expect(store.libraryItems().size() == 1, "library entries are unique");
    store.addToHistory(QStringLiteral("file:///music/track-a.flac"));
    expect(store.historyItems().size() == 1, "history records playback");
    store.recordPlayback(QStringLiteral("file:///music/track-a.flac"));
    store.recordPlayback(QStringLiteral("file:///music/track-a.flac"));
    store.recordPlayback(QStringLiteral("file:///music/track-b.mp3"));
    expect(store.playbackCount(QStringLiteral("file:///music/track-a.flac")) == 2,
           "per-track playback count increments and persists");
    expect(store.mostPlayedItems(1) == QStringList{QStringLiteral("file:///music/track-a.flac")},
           "Most played ranking orders tracks by real play count");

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
    const QString avatarFixturePath = defaultDirectory + QStringLiteral("/profile-avatar-source.png");
    QImage avatarFixture(64, 64, QImage::Format_ARGB32);
    avatarFixture.fill(qRgba(40, 90, 150, 255));
    expect(avatarFixture.save(avatarFixturePath, "PNG"), "avatar backup fixture can be written");
    QSettings avatarMetadata;
    avatarMetadata.beginGroup(QStringLiteral("profiles/metadata/Default"));
    avatarMetadata.setValue(QStringLiteral("displayName"), QStringLiteral("Default profile"));
    avatarMetadata.setValue(QStringLiteral("bio"), QStringLiteral("Profile backup regression"));
    avatarMetadata.setValue(QStringLiteral("avatar"), avatarFixturePath);
    avatarMetadata.endGroup();
    avatarMetadata.sync();

    const QString savedFolderRoot = QDir::cleanPath(QDir::temp().filePath(QStringLiteral("InfinityPlayer-profile-folder-backup")));
    expect(QDir().mkpath(savedFolderRoot), "profile folder backup fixture directory can be created");
    settings.setValue(ProfileStateStore::settingsKey(QStringLiteral("Default"), QStringLiteral("library/folders")),
                      QStringList{savedFolderRoot});
    settings.sync();

    const QJsonArray namedEntries{QJsonObject{{QStringLiteral("url"), QStringLiteral("file:///music/track-a.flac")},
                                             {QStringLiteral("title"), QStringLiteral("Track A")}}};
    expect(store.saveNamedPlaylist(QStringLiteral("Road Trip"), false, namedEntries),
           "profile-scoped saved playlist can be created");
    expect(!store.saveNamedPlaylist(QStringLiteral("road trip"), false, namedEntries),
           "saved playlist names are unique case-insensitively");
    expect(store.savedPlaylistEntries(QStringLiteral("Road Trip"), false).size() == 1,
           "saved playlist entries can be retrieved");
    expect(store.saveNamedPlaylist(QStringLiteral("Empty Draft"), false, QJsonArray{}),
           "new empty audio playlist can be created");
    expect(store.savedPlaylistNames(false).contains(QStringLiteral("Empty Draft")),
           "empty audio playlist appears in profile list");
    expect(store.savedPlaylistEntries(QStringLiteral("Empty Draft"), false).isEmpty(),
           "empty playlist remains empty until tracks are added");
    expect(store.saveNamedPlaylist(QStringLiteral("Empty Draft"), false, namedEntries, true)
               && store.savedPlaylistEntries(QStringLiteral("Empty Draft"), false).size() == 1,
           "tracks can be added to an empty playlist by replacing its entries");
    expect(store.renameNamedPlaylist(QStringLiteral("Road Trip"), QStringLiteral("Morning Mix"), false),
           "saved playlist can be renamed");
    expect(store.savedPlaylistNames(false).contains(QStringLiteral("Morning Mix")),
           "renamed saved playlist appears in profile list");

    const QJsonArray updatedAudioEntries{QJsonObject{{QStringLiteral("url"), QStringLiteral("file:///music/track-a.flac")},
                                                    {QStringLiteral("title"), QStringLiteral("Track A - Updated")}}};
    expect(store.saveNamedPlaylist(QStringLiteral("Morning Mix"), false, updatedAudioEntries, true),
           "existing named playlist can be replaced when overwrite is explicit");
    expect(store.savedPlaylistEntries(QStringLiteral("Morning Mix"), false).first().toObject()
               .value(QStringLiteral("title")).toString() == QStringLiteral("Track A - Updated"),
           "saved playlist overwrite replaces its entries");

    const QJsonArray videoEntries{QJsonObject{{QStringLiteral("url"), QStringLiteral("file:///videos/demo.mp4")},
                                              {QStringLiteral("title"), QStringLiteral("Demo video")}}};
    expect(store.saveNamedPlaylist(QStringLiteral("Road Trip"), true, videoEntries),
           "video playlist can reuse an audio playlist name");
    expect(store.savedPlaylistNames(true).contains(QStringLiteral("Road Trip")),
           "audio and video playlist collections are stored separately");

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
    expect(!store.exportActiveProfileBackup(defaultDirectory + QStringLiteral("/saved-playlists.json")),
           "profile backup export cannot overwrite the saved playlist collection");
    expect(!store.exportActiveProfileBackup(avatarFixturePath),
           "profile backup export cannot overwrite the source avatar image");
    expect(store.exportActiveProfileBackup(backupPath), "active profile backup exports successfully");
    expect(QFileInfo::exists(backupPath), "profile backup file is created");
    const QString invalidBackupPath = QDir::tempPath() + QStringLiteral("/InfinityPlayer-invalid-profile-backup.json");
    QFile invalidBackup(invalidBackupPath);
    expect(invalidBackup.open(QIODevice::WriteOnly | QIODevice::Truncate), "invalid backup fixture can be created");
    if (invalidBackup.isOpen()) { invalidBackup.write(QByteArrayLiteral("{invalid")); invalidBackup.close(); }
    expect(!store.importProfileBackup(invalidBackupPath, QStringLiteral("InvalidRestore")),
           "malformed profile backup is rejected");
    expect(!store.importProfileBackup(backupPath, QStringLiteral("default")), "case-insensitive Default profile name is reserved");
    expect(!store.importProfileBackup(backupPath, QStringLiteral("../Unsafe")),
           "path-like profile name is rejected");
    QFile::remove(invalidBackupPath);


    expect(store.setActiveProfile(QStringLiteral("Work")), "named profile can be activated");
    expect(store.setActiveProfile(QStringLiteral("work")), "case-insensitive profile selection reuses the existing profile");
    expect(store.activeProfile() == QStringLiteral("Work"), "profile selection preserves the canonical stored name");
    expect(store.profiles().count(QStringLiteral("Work")) == 1, "case variants do not create duplicate profiles");
    expect(store.libraryItems().isEmpty(), "profiles isolate library contents");
    expect(store.historyItems().isEmpty(), "profiles isolate history contents");
    expect(store.playbackCount(QStringLiteral("file:///music/track-a.flac")) == 0
               && store.mostPlayedItems().isEmpty(),
           "profiles isolate play counts and Most played ranking");
    expect(store.favouriteItems().isEmpty(), "profiles isolate favourites");
    expect(store.savedPlaylistNames(false).isEmpty(), "profiles isolate saved playlist collections");
    store.addToLibrary(QStringLiteral("file:///work/demo.mp4"));
    expect(!store.removeProfile(QStringLiteral("Default")), "Default profile cannot be deleted");
    expect(!store.removeProfile(QStringLiteral("default")), "case variants of Default cannot be deleted");
    expect(store.setActiveProfile(QStringLiteral("Default")), "Default profile can be restored");
    expect(store.isFavourite(QStringLiteral("file:///music/track-a.flac")),
           "switching profiles restores original profile favourites");

    expect(store.importProfileBackup(backupPath, QStringLiteral("Restored")), "valid profile backup imports under a new name");
    expect(!store.importProfileBackup(backupPath, QStringLiteral("restored")), "profile import rejects case-insensitive duplicate names");
    expect(store.activeProfile() == QStringLiteral("Restored"), "import activates the newly restored profile");
    settings.sync();
    expect(settings.value(ProfileStateStore::settingsKey(QStringLiteral("Restored"), QStringLiteral("library/folders"))).toStringList()
               == QStringList{savedFolderRoot},
           "profile backup restores saved library folder roots without scanning them");
    expect(store.libraryItems().contains(QStringLiteral("file:///music/track-a.flac")), "profile backup restores library entries");
    expect(store.historyItems().contains(QStringLiteral("file:///music/track-a.flac")), "profile backup restores playback history");
    expect(store.favouriteItems().contains(QStringLiteral("file:///music/track-a.flac")), "profile backup restores favourites");
    expect(store.playbackCount(QStringLiteral("file:///music/track-a.flac")) == 2
               && store.mostPlayedItems(1) == QStringList{QStringLiteral("file:///music/track-a.flac")},
           "profile backup preserves per-track play counts and Most played ordering");
    expect(store.savedPlaylistNames(false).contains(QStringLiteral("Morning Mix")),
           "profile backup restores named playlists");
    expect(store.savedPlaylistEntries(QStringLiteral("Morning Mix"), false).size() == 1,
           "profile backup restores named playlist items");
    expect(store.savedPlaylistNames(true).contains(QStringLiteral("Road Trip")),
           "profile backup restores the separate video playlist collection");
    expect(store.savedPlaylistEntries(QStringLiteral("Road Trip"), true).first().toObject()
               .value(QStringLiteral("title")).toString() == QStringLiteral("Demo video"),
           "profile backup preserves video playlist metadata independently");
    expect(store.savedPlaylistEntries(QStringLiteral("Morning Mix"), false).first().toObject()
               .value(QStringLiteral("title")).toString() == QStringLiteral("Track A - Updated"),
           "profile backup retains updated named playlist metadata");
    expect(store.deleteNamedPlaylist(QStringLiteral("Morning Mix"), false),
           "audio named playlist can be deleted independently");
    expect(store.savedPlaylistNames(true).contains(QStringLiteral("Road Trip")),
           "deleting audio playlist leaves same-name video playlist intact");
    expect(!store.savedPlaylistNames(false).contains(QStringLiteral("Morning Mix")),
           "deleted audio named playlist is removed from the profile");
    expect(store.deleteNamedPlaylist(QStringLiteral("Road Trip"), true),
           "video named playlist can be deleted independently");
    const QString restoredKey = QStringLiteral("Restored-")
        + QString::fromLatin1(QCryptographicHash::hash(QByteArrayLiteral("Restored"), QCryptographicHash::Sha256).toHex().left(10));
    const QString restoredAvatarPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/profiles/") + restoredKey + QStringLiteral("/avatar.png");
    QImageReader restoredAvatarReader(restoredAvatarPath);
    expect(!restoredAvatarReader.read().isNull(), "profile backup restores a validated avatar image");
    QSettings restoredMetadata;
    restoredMetadata.beginGroup(QStringLiteral("profiles/metadata/Restored"));
    expect(restoredMetadata.value(QStringLiteral("displayName")).toString() == QStringLiteral("Default profile")
               && restoredMetadata.value(QStringLiteral("bio")).toString() == QStringLiteral("Profile backup regression"),
           "profile backup restores display name and bio");
    expect(restoredMetadata.value(QStringLiteral("avatar")).toString() == restoredAvatarPath,
           "restored profile avatar points to its app-owned image");
    restoredMetadata.endGroup();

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
    settings.sync();
    expect(!settings.contains(ProfileStateStore::settingsKey(QStringLiteral("Restored"), QStringLiteral("library/folders"))),
           "deleting a profile removes its saved folder roots");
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
    expect(store.removeProfile(QStringLiteral("disposable")), "profile deletion resolves names case-insensitively");
    settings.beginGroup(QStringLiteral("profiles/metadata/Disposable"));
    expect(settings.allKeys().isEmpty(), "deleting a profile removes its saved metadata");
    settings.endGroup();
    expect(!QFileInfo::exists(avatarPath), "deleting a profile removes its app-owned avatar file");
    expect(store.activeProfile() == QStringLiteral("Default"), "deleting active profile returns to Default");
    expect(!store.profiles().contains(QStringLiteral("Disposable")), "deleted profile is removed from profile list");
    QStringList legacyProfiles = store.profiles();
    legacyProfiles.append(QStringLiteral("Legacy/Unsafe"));
    settings.setValue(QStringLiteral("profiles/names"), legacyProfiles);
    settings.setValue(QStringLiteral("profiles/active"), QStringLiteral("Legacy/Unsafe"));
    settings.sync();
    expect(store.removeProfile(QStringLiteral("Legacy/Unsafe")),
           "legacy profile names rejected for creation can still be deleted");
    expect(store.activeProfile() == QStringLiteral("Default"),
           "deleting a legacy active profile restores Default");
    expect(!store.profiles().contains(QStringLiteral("Legacy/Unsafe")),
           "legacy profile entry is removed from the profile list");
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
    store.addToHistory(QStringLiteral("file:///privacy/recent.mp3"));
    expect(store.toggleFavourite(QStringLiteral("file:///privacy/favourite.mp3")),
           "privacy fixture can add a favourite");
    store.recordPlayback(QStringLiteral("file:///privacy/recent.mp3"));
    expect(store.playbackCount(QStringLiteral("file:///privacy/recent.mp3")) == 1,
           "privacy fixture records a play count");
    store.clearPersonalActivity();
    expect(store.historyItems().isEmpty(), "clear personal activity removes history");
    expect(store.favouriteItems().isEmpty(), "clear personal activity removes favourites");
    expect(store.playbackCount(QStringLiteral("file:///privacy/recent.mp3")) == 0,
           "clear personal activity removes play counts");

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
