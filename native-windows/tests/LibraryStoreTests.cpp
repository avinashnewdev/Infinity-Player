#include "LibraryStore.h"

#include <QCoreApplication>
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

    expect(store.setActiveProfile(QStringLiteral("Work")), "named profile can be activated");
    expect(store.libraryItems().isEmpty(), "profiles isolate library contents");
    expect(store.historyItems().isEmpty(), "profiles isolate history contents");
    store.addToLibrary(QStringLiteral("file:///work/demo.mp4"));
    expect(store.setActiveProfile(QStringLiteral("Default")), "Default profile can be restored");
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

    settings.clear();
    settings.sync();
    if (failures == 0) {
        std::cout << "LibraryStore tests passed\n";
        return 0;
    }
    std::cerr << failures << " LibraryStore test(s) failed\n";
    return 1;
}
