#pragma once

#include <QSettings>
#include <QString>

namespace ProfileStateStore {
QString settingsKey(const QString &profileName, const QString &setting);
void migrateLegacyResume(QSettings &settings);
}
