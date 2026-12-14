#include "ProfileStateStore.h"

#include <QCryptographicHash>

namespace ProfileStateStore {

QString settingsKey(const QString &profileName, const QString &setting) {
    const QByteArray digest = QCryptographicHash::hash(
        profileName.trimmed().toUtf8(), QCryptographicHash::Sha256).toHex().left(20);
    return QStringLiteral("profile-state/%1/%2")
        .arg(QString::fromLatin1(digest), setting);
}

void migrateLegacyResume(QSettings &settings) {
    const QString defaultProfile = QStringLiteral("Default");
    const QString legacyLocationKey = QStringLiteral("resume/location");
    const QString defaultLocationKey = settingsKey(defaultProfile, QStringLiteral("resume/location"));

    if (settings.contains(legacyLocationKey) && !settings.contains(defaultLocationKey)) {
        settings.setValue(defaultLocationKey, settings.value(legacyLocationKey));
        settings.setValue(settingsKey(defaultProfile, QStringLiteral("resume/positionMs")),
                          settings.value(QStringLiteral("resume/positionMs"), 0));
        settings.setValue(settingsKey(defaultProfile, QStringLiteral("resume/durationMs")),
                          settings.value(QStringLiteral("resume/durationMs"), 0));
    }

    // The old global keys must never leak into subsequently-created profiles.
    settings.remove(QStringLiteral("resume/location"));
    settings.remove(QStringLiteral("resume/positionMs"));
    settings.remove(QStringLiteral("resume/durationMs"));
    settings.sync();
}

} // namespace ProfileStateStore
