#include "EpgChannelMatcher.h"

#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>

namespace {
QString normalizeChannelName(QString value) {
    value = value.normalized(QString::NormalizationForm_KD).toCaseFolded();
    value.remove(QRegularExpression(QStringLiteral("\\p{M}")));
    value.remove(QRegularExpression(QStringLiteral("[^\\p{L}\\p{N}]")));
    return value;
}

struct PlaylistChannel {
    QString path;
    QString title;
};
}

QMap<QString, EpgChannelMatch> matchXmltvChannels(
    const QMap<QString, QString> &xmltvChannels,
    const QStringList &playlistPaths,
    const QStringList &playlistTitles,
    const QStringList &playlistTvgIds) {
    QMap<QString, PlaylistChannel> playlistPathByTvgId;
    QMap<QString, PlaylistChannel> playlistPathByName;
    QSet<QString> ambiguousTvgIds;
    QSet<QString> ambiguousPlaylistNames;

    const int count = qMin(playlistPaths.size(), qMax(playlistTitles.size(), playlistTvgIds.size()));
    for (int index = 0; index < playlistPaths.size(); ++index) {
        const QString path = playlistPaths.at(index).trimmed();
        if (path.isEmpty())
            continue;

        QString title = index < playlistTitles.size() ? playlistTitles.at(index).trimmed() : QString();
        if (title.isEmpty())
            title = QFileInfo(path).completeBaseName();
        const PlaylistChannel candidate{path, title};

        const QString tvgId = index < playlistTvgIds.size()
            ? playlistTvgIds.at(index).trimmed().toCaseFolded() : QString();
        if (!tvgId.isEmpty() && !ambiguousTvgIds.contains(tvgId)) {
            const auto existing = playlistPathByTvgId.constFind(tvgId);
            if (existing == playlistPathByTvgId.cend()) {
                playlistPathByTvgId.insert(tvgId, candidate);
            } else if (existing->path != path) {
                playlistPathByTvgId.remove(tvgId);
                ambiguousTvgIds.insert(tvgId);
            }
        }

        const QString nameKey = normalizeChannelName(title);
        if (!nameKey.isEmpty() && !ambiguousPlaylistNames.contains(nameKey)) {
            const auto existing = playlistPathByName.constFind(nameKey);
            if (existing == playlistPathByName.cend()) {
                playlistPathByName.insert(nameKey, candidate);
            } else if (existing->path != path) {
                playlistPathByName.remove(nameKey);
                ambiguousPlaylistNames.insert(nameKey);
            }
        }
    }

    QMap<QString, EpgChannelMatch> matches;
    for (auto it = xmltvChannels.cbegin(); it != xmltvChannels.cend(); ++it) {
        const QString xmltvId = it.key().trimmed().toCaseFolded();
        const auto byId = playlistPathByTvgId.constFind(xmltvId);
        if (!xmltvId.isEmpty() && !ambiguousTvgIds.contains(xmltvId) && byId != playlistPathByTvgId.cend()) {
            matches.insert(it.key(), EpgChannelMatch{byId->path, byId->title, false});
            continue;
        }

        const QString nameKey = normalizeChannelName(it.value());
        const auto byName = playlistPathByName.constFind(nameKey);
        if (!nameKey.isEmpty() && !ambiguousPlaylistNames.contains(nameKey) && byName != playlistPathByName.cend()) {
            matches.insert(it.key(), EpgChannelMatch{byName->path, byName->title, true});
        } else {
            matches.insert(it.key(), EpgChannelMatch{});
        }
    }
    Q_UNUSED(count);
    return matches;
}
