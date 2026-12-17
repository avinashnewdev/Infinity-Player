#include "LyricsParser.h"

#include <QCoreApplication>
#include <QString>

#include <cstdlib>
#include <iostream>

static void expect(bool condition, const char *message) {
    if (condition)
        return;
    std::cerr << message << '\n';
    std::exit(EXIT_FAILURE);
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);

    const auto lrc = LyricsParser::parseTimedLyrics(
        QStringLiteral("[ar:Artist]\n[00:02.50][00:01.25]Second\n[00:03]Third\n[00:99]Invalid"),
        QStringLiteral("lrc"));
    expect(lrc.size() == 3, "LRC parser should keep valid multi-timestamp lines and ignore metadata");
    expect(lrc.at(0).first == 1250 && lrc.at(0).second == QStringLiteral("Second"),
           "LRC entries should be sorted by timestamp");
    expect(lrc.at(1).first == 2500, "LRC centisecond timestamps should convert to milliseconds");

    const auto srt = LyricsParser::parseTimedLyrics(
        QStringLiteral("1\r\n00:00:01,250 --> 00:00:02,500\r\nFirst line\r\nsecond line\r\n\r\n"
                       "2\r\n00:00:03,000 --> 00:00:04,000\r\nNext line\r\n"),
        QStringLiteral(".srt"));
    expect(srt.size() == 2, "SRT parser should return one entry per cue");
    expect(srt.at(0).first == 1250 && srt.at(0).second == QStringLiteral("First line\nsecond line"),
           "SRT parser should retain multi-line cue text and milliseconds");
    expect(srt.at(1).first == 3000, "SRT parser should parse following cues");

    const auto vtt = LyricsParser::parseTimedLyrics(
        QStringLiteral("WEBVTT\r\n\r\nintro\r\n00:02.250 --> 00:03.000 align:start\r\n"
                       "<c.green>Hello &amp; welcome</c>\r\n"),
        QStringLiteral("vtt"));
    expect(vtt.size() == 1, "WebVTT parser should ignore header and cue identifiers");
    expect(vtt.at(0).first == 2250 && vtt.at(0).second == QStringLiteral("Hello & welcome"),
           "WebVTT parser should strip presentation tags and decode basic entities");

    expect(LyricsParser::parseTimedLyrics(QStringLiteral("plain text"), QStringLiteral("txt")).isEmpty(),
           "Static text should not create synthetic timestamps");
    return EXIT_SUCCESS;
}
