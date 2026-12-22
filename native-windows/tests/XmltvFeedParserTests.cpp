#include "XmltvFeedParser.h"

#include <QCoreApplication>
#include <QDateTime>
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
    const QDateTime now = QDateTime::fromString(QStringLiteral("20261217090000"),
                                                 QStringLiteral("yyyyMMddHHmmss"));
    QDateTime utcNow = now;
    utcNow.setTimeSpec(Qt::UTC);

    const QByteArray feed = R"xml(<?xml version="1.0" encoding="UTF-8"?>
<tv>
  <channel id="news"><display-name>News One</display-name></channel>
  <channel id="sports"><display-name>Sports</display-name></channel>
  <programme start="20261217130000 +0530" stop="20261217150000 +0530" channel="news">
    <title>Live bulletin</title><desc>Current news</desc>
  </programme>
  <programme start="20261218100000 +0530" stop="20261218110000 +0530" channel="sports">
    <title>Tomorrow sports</title>
  </programme>
  <programme start="20261217100000 +0530" stop="20261217103000 +0530" channel="news">
    <title>Expired</title>
  </programme>
  <programme start="not-a-time" stop="20261217120000 +0530" channel="news">
    <title>Invalid time</title>
  </programme>
</tv>)xml";
    const auto result = XmltvFeedParser::parse(feed, utcNow);
    expect(result.ok, "A well-formed XMLTV document should parse");
    expect(result.channels.size() == 2, "XMLTV channel IDs and display names should be retained");
    expect(result.channels.value(QStringLiteral("news")) == QStringLiteral("News One"),
           "XMLTV channel display name should be parsed");
    expect(result.programmes.size() == 2, "Only current and upcoming valid programmes should be retained");
    expect(result.programmes.at(0).startUtc.toString(QStringLiteral("yyyyMMddHHmmss"))
               == QStringLiteral("20261217073000"),
           "XMLTV programme offset should be normalized to UTC");
    expect(result.programmes.at(0).title == QStringLiteral("Live bulletin")
               && result.programmes.at(0).description == QStringLiteral("Current news"),
           "XMLTV title and description should be retained");
    expect(result.programmes.at(1).title == QStringLiteral("Tomorrow sports"),
           "XMLTV programmes should be sorted by UTC start time");

    const auto limited = XmltvFeedParser::parse(feed, utcNow, 1);
    expect(limited.ok && limited.programmes.size() == 1,
           "XMLTV result programme count should respect the requested cap");

    const auto malformed = XmltvFeedParser::parse(QByteArrayLiteral("<tv><programme>"), utcNow);
    expect(!malformed.ok && !malformed.error.isEmpty(),
           "Malformed XMLTV should return an explicit parse error");

    const auto externalDtd = XmltvFeedParser::parse(
        QByteArrayLiteral("<!DOCTYPE tv SYSTEM \"https://example.invalid/xmltv.dtd\"><tv>"
                          "<channel id=\"external\"><display-name>External DTD feed</display-name></channel>"
                          "</tv>"), utcNow);
    expect(externalDtd.ok && externalDtd.channels.value(QStringLiteral("external"))
               == QStringLiteral("External DTD feed"),
           "External DTD declarations should be accepted without fetching their system identifier");

    const QByteArray oversizedEntity =
        QByteArrayLiteral("<!DOCTYPE tv [<!ENTITY huge '") + QByteArray(300, 'x')
        + QByteArrayLiteral("'>]><tv><channel id=\"x\"><display-name>&huge;</display-name>"
                            "</channel></tv>");
    const auto entityExpansion = XmltvFeedParser::parse(oversizedEntity, utcNow);
    expect(!entityExpansion.ok,
           "Internal entity expansion above the configured safety limit should be rejected");

    const auto tooLarge = XmltvFeedParser::parse(QByteArray(25 * 1024 * 1024 + 1, 'x'), utcNow);
    expect(!tooLarge.ok, "XMLTV parser should enforce the 25 MB input cap");
    return EXIT_SUCCESS;
}
