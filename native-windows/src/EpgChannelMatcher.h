#pragma once

#include <QMap>
#include <QString>
#include <QStringList>

struct EpgChannelMatch {
    QString path;
    QString title;
    bool matchedByName = false;
};

QMap<QString, EpgChannelMatch> matchXmltvChannels(
    const QMap<QString, QString> &xmltvChannels,
    const QStringList &playlistPaths,
    const QStringList &playlistTitles,
    const QStringList &playlistTvgIds);
