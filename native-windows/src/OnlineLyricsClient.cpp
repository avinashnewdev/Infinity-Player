#include "OnlineLyricsClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QUrlQuery>

#include <cmath>

namespace OnlineLyricsClient {
namespace {

// JSON numbers are IEEE-754 doubles; keep IDs within the exact integer range.
constexpr qint64 kMaxSafeJsonInteger = 9007199254740991LL;

void setError(QString *target, const QString &message)
{
    if (target)
        *target = message;
}

QString firstNonEmpty(const QJsonObject &object, const QString &primary, const QString &fallback)
{
    const QString value = object.value(primary).toString().trimmed();
    return value.isEmpty() ? object.value(fallback).toString().trimmed() : value;
}

} // namespace

bool isTrustedResponseUrl(const QUrl &url)
{
    return url.isValid()
        && url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) == 0
        && url.host().compare(QStringLiteral("lrclib.net"), Qt::CaseInsensitive) == 0
        && (url.port(-1) == -1 || url.port(-1) == 443)
        && url.userInfo().isEmpty()
        && url.fragment().isEmpty();
}

QNetworkRequest makeRequest(const QUrl &url)
{
    if (!isTrustedResponseUrl(url))
        return {};
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader,
        QStringLiteral("InfinityPlayer/0.1.0 (https://github.com/avinashnewdev/Infinity-Player)"));
    request.setTransferTimeout(15000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::ManualRedirectPolicy);
    return request;
}

QUrl searchUrl(const QString &query)
{
    QUrl url(QStringLiteral("https://lrclib.net/api/search"));
    QUrlQuery parameters;
    parameters.addQueryItem(QStringLiteral("q"), query.trimmed().left(240));
    url.setQuery(parameters);
    return url;
}

QUrl lyricsUrl(qint64 id)
{
    if (id <= 0 || id > kMaxSafeJsonInteger)
        return {};
    return QUrl(QStringLiteral("https://lrclib.net/api/get/%1").arg(id));
}

QVector<OnlineLyricSearchResult> parseSearchResults(const QByteArray &json, QString *errorMessage)
{
    if (errorMessage)
        errorMessage->clear();

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isArray()) {
        setError(errorMessage, QStringLiteral("The lyrics service returned an invalid search response."));
        return {};
    }

    const QJsonArray entries = document.array();
    if (entries.size() > 20) {
        setError(errorMessage, QStringLiteral("The lyrics service returned more than 20 results."));
        return {};
    }

    QVector<OnlineLyricSearchResult> results;
    results.reserve(entries.size());
    for (const QJsonValue &value : entries) {
        if (!value.isObject())
            continue;
        const QJsonObject object = value.toObject();
        const QJsonValue idValue = object.value(QStringLiteral("id"));
        const double numericId = idValue.toDouble();
        if (!idValue.isDouble() || !std::isfinite(numericId) || numericId <= 0.0
            || std::floor(numericId) != numericId
            || numericId > static_cast<double>(kMaxSafeJsonInteger)
            || object.value(QStringLiteral("instrumental")).toBool())
            continue;

        OnlineLyricSearchResult result;
        result.id = static_cast<qint64>(numericId);
        result.trackName = firstNonEmpty(object, QStringLiteral("trackName"), QStringLiteral("name"));
        result.artistName = object.value(QStringLiteral("artistName")).toString().trimmed();
        result.albumName = object.value(QStringLiteral("albumName")).toString().trimmed();
        if (result.trackName.isEmpty() || result.artistName.isEmpty())
            continue;
        results.append(result);
    }
    return results;
}

bool parseLyricsRecord(const QByteArray &json, QString *lyrics, QString *format, QString *errorMessage)
{
    if (lyrics)
        lyrics->clear();
    if (format)
        format->clear();
    if (errorMessage)
        errorMessage->clear();

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        setError(errorMessage, QStringLiteral("The lyrics service returned an invalid lyrics record."));
        return false;
    }

    const QJsonObject object = document.object();
    if (object.value(QStringLiteral("instrumental")).toBool()) {
        setError(errorMessage, QStringLiteral("This recording is marked as instrumental."));
        return false;
    }

    const QString synced = object.value(QStringLiteral("syncedLyrics")).toString().trimmed();
    const QString plain = object.value(QStringLiteral("plainLyrics")).toString().trimmed();
    const QString selected = synced.isEmpty() ? plain : synced;
    if (selected.isEmpty()) {
        setError(errorMessage, QStringLiteral("No lyrics are available for this recording."));
        return false;
    }
    if (selected.toUtf8().size() > 2 * 1024 * 1024) {
        setError(errorMessage, QStringLiteral("The lyrics response exceeds the 2 MB safety limit."));
        return false;
    }

    if (lyrics)
        *lyrics = selected;
    if (format)
        *format = synced.isEmpty() ? QStringLiteral("txt") : QStringLiteral("lrc");
    return true;
}

} // namespace OnlineLyricsClient
