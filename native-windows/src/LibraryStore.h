#pragma once
#include <QJsonArray>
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
    void removeFromLibrary(const QString &location);
    void removeFromHistory(const QString &location);
    void clearHistory();
    void removeFavourite(const QString &location);
    void addToLibrary(const QString &location);
    void addManyToLibrary(const QStringList &locations);
    void addToHistory(const QString &location);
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
};