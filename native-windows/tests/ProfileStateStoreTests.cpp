#include "ProfileStateStore.h"

#include <QCoreApplication>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <cstdio>

static int fail(int code, const char *message) {
    std::fprintf(stderr, "ProfileStateStoreTests: %s (exit %d)\n", message, code);
    return code;
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir directory;
    if (!directory.isValid())
        return fail(1, "could not create temporary settings directory");

    const QString iniPath = directory.filePath(QStringLiteral("state.ini"));
    QSettings settings(iniPath, QSettings::IniFormat);
    settings.setFallbacksEnabled(false);

    const QString defaultLocation = ProfileStateStore::settingsKey(
        QStringLiteral("Default"), QStringLiteral("resume/location"));
    const QString secondLocation = ProfileStateStore::settingsKey(
        QStringLiteral("Second"), QStringLiteral("resume/location"));
    if (defaultLocation == secondLocation)
        return fail(2, "different profiles generated the same settings key");

    settings.setValue(QStringLiteral("resume/location"), QStringLiteral("legacy-media.mp4"));
    settings.setValue(QStringLiteral("resume/positionMs"), 125000);
    settings.setValue(QStringLiteral("resume/durationMs"), 900000);
    settings.sync();

    ProfileStateStore::migrateLegacyResume(settings);
    if (settings.value(defaultLocation).toString() != QStringLiteral("legacy-media.mp4")
        || settings.value(ProfileStateStore::settingsKey(
               QStringLiteral("Default"), QStringLiteral("resume/positionMs"))).toLongLong() != 125000
        || settings.value(ProfileStateStore::settingsKey(
               QStringLiteral("Default"), QStringLiteral("resume/durationMs"))).toLongLong() != 900000)
        return fail(3, "legacy resume values were not copied into Default");
    if (settings.contains(QStringLiteral("resume/location"))
        || settings.contains(QStringLiteral("resume/positionMs"))
        || settings.contains(QStringLiteral("resume/durationMs")))
        return fail(4, "legacy global keys were not removed after migration");
    if (settings.contains(secondLocation))
        return fail(5, "legacy resume data leaked into another profile");

    // A pre-existing Default profile value must win over stale legacy global state.
    settings.setValue(defaultLocation, QStringLiteral("new-default-media.mp4"));
    settings.setValue(QStringLiteral("resume/location"), QStringLiteral("stale-legacy-media.mp4"));
    settings.setValue(QStringLiteral("resume/positionMs"), 1000);
    settings.setValue(QStringLiteral("resume/durationMs"), 2000);
    settings.sync();
    ProfileStateStore::migrateLegacyResume(settings);
    if (settings.value(defaultLocation).toString() != QStringLiteral("new-default-media.mp4"))
        return fail(6, "migration overwrote an existing Default resume record");
    if (settings.contains(QStringLiteral("resume/location")))
        return fail(7, "stale legacy location key survived the second migration");

    // Profile-specific writes stay isolated even when another profile is active.
    settings.setValue(ProfileStateStore::settingsKey(
        QStringLiteral("Second"), QStringLiteral("resume/location")), QStringLiteral("second.mp4"));
    if (settings.value(defaultLocation).toString() != QStringLiteral("new-default-media.mp4")
        || settings.value(secondLocation).toString() != QStringLiteral("second.mp4"))
        return fail(8, "profile-specific resume settings crossed profile boundaries");

    std::puts("ProfileStateStore tests passed");
    return 0;
}
