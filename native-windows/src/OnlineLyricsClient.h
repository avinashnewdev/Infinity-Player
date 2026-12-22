#pragma once

#include <QByteArray>
#include <QString>
#include <QUrl>
#include <QNetworkRequest>
#include <QVector>

struct OnlineLyricSearchResult {
    qint64 id = 0;
    QString trackName;
    QString artistName;
    QString albumName;
};

namespace OnlineLyricsClient {

// LRCLIB v1 search and record endpoints. Search results are capped at 20 by the service.
QUrl searchUrl(const QString &query);
bool isTrustedResponseUrl(const QUrl &url);
QNetworkRequest makeRequest(const QUrl &url);
QUrl lyricsUrl(qint64 id);
QVector<OnlineLyricSearchResult> parseSearchResults(const QByteArray &json, QString *errorMessage = nullptr);
bool parseLyricsRecord(const QByteArray &json, QString *lyrics, QString *format,
                       QString *errorMessage = nullptr);

} // namespace OnlineLyricsClient
