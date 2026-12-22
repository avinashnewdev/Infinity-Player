#pragma once
#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

class LibraryStore final {
public:
    LibraryStore();
    QStringList profiles() const;
    QString activeProfile() const;
    bool setActiveProfile(const QString &name);
    bool removeProfile(const QString &name);
    bool exportActiveProfileBackup(const QString &filePath) const;
    bool importProfileBackup(const QString &filePath, const QString &newProfileName);
    QStringList savedPlaylistNames(bool video) const;
    QJsonArray savedPlaylistEntries(const QString &name, bool video) const;
    bool saveNamedPlaylist(const QString &name, bool video, const QJsonArray &entries, bool overwrite = false);
    bool renameNamedPlaylist(const QString &oldName, const QString &newName, bool video);
    bool deleteNamedPlaylist(const QString &name, bool video);
    void removeFromLibrary(const QString &location);
    void removeFromHistory(const QString &location);
    void clearHistory();
    void clearPersonalActivity();
    void removeFavourite(const QString &location);
    void addToLibrary(const QString &location);
    void addManyToLibrary(const QStringList &locations);
    void addToHistory(const QString &location);
    void recordPlayback(const QString &location);
    int playbackCount(const QString &location) const;
    QStringList mostPlayedItems(int limit = 3) const;
    bool isFavourite(const QString &location) const;
    bool toggleFavourite(const QString &location);
    QStringList libraryItems() const;
    QStringList historyItems() const;
    QStringList favouriteItems() const;
private:
    QString dataFile() const;
    QJsonArray readArray(const QString &key) const;
    void writeArray(const QString &key, const QJsonArray &items) const;
    void appendUnique(const QString &key, const QString &location, int limit = 0);
    QString savedPlaylistsFile() const;
    bool readSavedPlaylists(QJsonObject *root) const;
    bool writeSavedPlaylists(const QJsonObject &root) const;
};