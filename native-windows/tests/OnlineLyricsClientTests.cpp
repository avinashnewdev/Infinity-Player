#include "OnlineLyricsClient.h"

#include <QCoreApplication>
#include <QNetworkRequest>
#include <QUrlQuery>

#include <cstdlib>
#include <iostream>

static void expect(bool condition, const char *message)
{
    if (condition)
        return;
    std::cerr << message << '\n';
    std::exit(EXIT_FAILURE);
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    const QUrl search = OnlineLyricsClient::searchUrl(QStringLiteral("Still Alive Portal"));
    expect(search.host() == QStringLiteral("lrclib.net"), "Search must use the LRCLIB HTTPS host");
    expect(search.scheme() == QStringLiteral("https"), "Search must use HTTPS");
    expect(search.path() == QStringLiteral("/api/search"), "Search must use the stable v1 endpoint");
    expect(QUrlQuery(search).queryItemValue(QStringLiteral("q")) == QStringLiteral("Still Alive Portal"),
           "Search query must be URL encoded and recoverable");
    expect(OnlineLyricsClient::isTrustedResponseUrl(search), "LRCLIB HTTPS host must be trusted");
    expect(!OnlineLyricsClient::isTrustedResponseUrl(QUrl(QStringLiteral("http://lrclib.net/api/search"))), "Plain HTTP must be rejected");
    expect(!OnlineLyricsClient::isTrustedResponseUrl(QUrl(QStringLiteral("https://lrclib.net.evil.example/api/search"))), "Lookalike hosts must be rejected");
    expect(!OnlineLyricsClient::isTrustedResponseUrl(QUrl(QStringLiteral("https://evil.example@lrclib.net/api/search"))), "User-info URLs must be rejected");
    expect(!OnlineLyricsClient::isTrustedResponseUrl(QUrl(QStringLiteral("https://lrclib.net:8443/api/search"))), "Non-standard ports must be rejected");
    const QNetworkRequest request = OnlineLyricsClient::makeRequest(search);
    expect(request.url() == search, "Request builder must preserve the validated URL");
    expect(request.header(QNetworkRequest::UserAgentHeader).toString().startsWith(QStringLiteral("InfinityPlayer/")), "Request must set an identifying User-Agent");
    expect(request.transferTimeout() == 15000, "Request must enforce a 15-second transfer timeout");
    expect(request.attribute(QNetworkRequest::RedirectPolicyAttribute).toInt() == static_cast<int>(QNetworkRequest::ManualRedirectPolicy), "Request must not automatically follow redirects");
    expect(!OnlineLyricsClient::makeRequest(QUrl(QStringLiteral("https://evil.example/api/search"))).url().isValid(), "Untrusted URLs must not create requests");

    expect(OnlineLyricsClient::lyricsUrl(0).isEmpty(), "Invalid record IDs must not create a fetch URL");
    expect(OnlineLyricsClient::lyricsUrl(9007199254740992LL).isEmpty(), "IDs outside the exact JSON integer range must not create a fetch URL");
    expect(OnlineLyricsClient::lyricsUrl(42).path() == QStringLiteral("/api/get/42"),
           "Fetch URL must use the stable ID endpoint");

    const QByteArray searchJson = R"([
      {"id":42,"trackName":"Still Alive","artistName":"Jonathan Coulton","albumName":"Portal","instrumental":false},
      {"id":43,"trackName":"Silence","artistName":"Unknown","instrumental":true},
      {"id":0,"trackName":"Bad ID","artistName":"Unknown","instrumental":false},
      {"id":44,"trackName":"Missing Artist","artistName":"","instrumental":false},
      {"id":45.5,"trackName":"Fractional ID","artistName":"Unknown","instrumental":false},
      {"id":9007199254740992,"trackName":"Unsafe integer ID","artistName":"Unknown","instrumental":false}
    ])";
    QString error;
    const auto results = OnlineLyricsClient::parseSearchResults(searchJson, &error);
    expect(error.isEmpty(), "Valid search arrays must not return an error");
    expect(results.size() == 1, "Search parsing must reject instrumental and incomplete records");
    expect(results.first().id == 42 && results.first().trackName == QStringLiteral("Still Alive"),
           "Search parsing must preserve the selected track metadata");

    expect(OnlineLyricsClient::parseSearchResults(QByteArrayLiteral("{bad json"), &error).isEmpty(),
           "Malformed search JSON must be rejected");
    expect(!error.isEmpty(), "Malformed search JSON must provide a useful error");

    const QByteArray syncedRecord = R"({
      "id":42,"trackName":"Still Alive","artistName":"Jonathan Coulton","instrumental":false,
      "plainLyrics":"Plain fallback","syncedLyrics":"[00:01.20]Hello\n[00:02.40]World"
    })";
    QString lyrics;
    QString format;
    expect(OnlineLyricsClient::parseLyricsRecord(syncedRecord, &lyrics, &format, &error),
           "A valid synchronized lyrics record must parse");
    expect(format == QStringLiteral("lrc") && lyrics.startsWith(QStringLiteral("[00:01.20]")),
           "Synchronized lyrics must be preferred and identified as LRC");

    const QByteArray plainRecord = R"({
      "id":45,"trackName":"Track","artistName":"Artist","instrumental":false,
      "plainLyrics":"First line\nSecond line","syncedLyrics":null
    })";
    expect(OnlineLyricsClient::parseLyricsRecord(plainRecord, &lyrics, &format, &error),
           "A valid plain lyrics record must parse");
    expect(format == QStringLiteral("txt") && lyrics.contains(QStringLiteral("Second line")),
           "Plain lyrics must remain static text rather than synthetic timestamps");

    const QByteArray instrumentalRecord = R"({"id":46,"instrumental":true,"plainLyrics":null,"syncedLyrics":null})";
    expect(!OnlineLyricsClient::parseLyricsRecord(instrumentalRecord, &lyrics, &format, &error),
           "Instrumental records must not be presented as lyrics");

    const QByteArray oversizedRecord = QByteArrayLiteral("{\"id\":47,\"instrumental\":false,\"plainLyrics\":\"")
        + QByteArray(2 * 1024 * 1024 + 1, 'x') + QByteArrayLiteral("\",\"syncedLyrics\":null}");
    expect(!OnlineLyricsClient::parseLyricsRecord(oversizedRecord, &lyrics, &format, &error),
           "Lyrics above the 2 MB safety limit must be rejected");

    return EXIT_SUCCESS;
}
