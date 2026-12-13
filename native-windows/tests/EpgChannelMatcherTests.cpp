#include "EpgChannelMatcher.h"

#include <QCoreApplication>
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

    {
        const auto matches = matchXmltvChannels(
            {{QStringLiteral("xmltv-bbc"), QStringLiteral("BBC One")}},
            {QStringLiteral("https://iptv.example/bbc.m3u8")},
            {QStringLiteral("BBC One HD")},
            {QStringLiteral(" BBC.ONE ")});
        const auto match = matches.value(QStringLiteral("xmltv-bbc"));
        expect(match.path == QStringLiteral("https://iptv.example/bbc.m3u8"),
               "case-insensitive tvg-id match connects the intended channel");
        expect(!match.matchedByName, "tvg-id matching takes priority over display-name matching");
    }

    {
        const auto matches = matchXmltvChannels(
            {{QStringLiteral("xmltv-news"), QStringLiteral("Café News-HD")}},
            {QStringLiteral("https://iptv.example/news.m3u8")},
            {QStringLiteral("Cafe News HD")},
            {QStringLiteral("provider.news")});
        const auto match = matches.value(QStringLiteral("xmltv-news"));
        expect(match.path == QStringLiteral("https://iptv.example/news.m3u8"),
               "normalized display-name fallback connects equivalent names");
        expect(match.matchedByName, "display-name fallback is identified in the result");
    }

    {
        const auto matches = matchXmltvChannels(
            {{QStringLiteral("xmltv-sports"), QStringLiteral("Sports Network")}},
            {QStringLiteral("https://iptv.example/sports-one.m3u8"),
             QStringLiteral("https://iptv.example/sports-two.m3u8")},
            {QStringLiteral("Sports Network"), QStringLiteral("Sports Network")},
            {QStringLiteral("provider.one"), QStringLiteral("provider.two")});
        expect(matches.value(QStringLiteral("xmltv-sports")).path.isEmpty(),
               "ambiguous duplicate playlist names are not guessed");
    }

    {
        const auto matches = matchXmltvChannels(
            {{QStringLiteral("provider-id"), QStringLiteral("Display Name Does Not Match")}},
            {QStringLiteral("https://iptv.example/right-channel.m3u8")},
            {QStringLiteral("Different Playlist Title")},
            {QStringLiteral("PROVIDER-ID")});
        expect(matches.value(QStringLiteral("provider-id")).path
                   == QStringLiteral("https://iptv.example/right-channel.m3u8"),
               "exact tvg-id remains valid when channel display names differ");
    }

    if (failures == 0) {
        std::cout << "EPG channel matcher tests passed\n";
        return 0;
    }
    std::cerr << failures << " EPG channel matcher test(s) failed\n";
    return 1;
}
