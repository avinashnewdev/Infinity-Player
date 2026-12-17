#include "XmltvTimeParser.h"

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

    const QDateTime utc = XmltvTimeParser::parseUtc(QStringLiteral("20261215120000"));
    expect(utc.isValid() && utc.timeSpec() == Qt::UTC
               && utc.toString(QStringLiteral("yyyyMMddHHmmss")) == QStringLiteral("20261215120000"),
           "XMLTV timestamp without an offset should be interpreted as UTC");

    const QDateTime india = XmltvTimeParser::parseUtc(QStringLiteral("20261215120000 +0530"));
    expect(india.isValid()
               && india.toString(QStringLiteral("yyyyMMddHHmmss")) == QStringLiteral("20261215063000"),
           "XMLTV +0530 offset should convert local wall time back to UTC");

    const QDateTime eastern = XmltvTimeParser::parseUtc(QStringLiteral("20261215120000 -0400"));
    expect(eastern.isValid()
               && eastern.toString(QStringLiteral("yyyyMMddHHmmss")) == QStringLiteral("20261215160000"),
           "XMLTV -0400 offset should convert local wall time forward to UTC");

    expect(!XmltvTimeParser::parseUtc(QStringLiteral("20261315120000")).isValid(),
           "Invalid calendar dates should be rejected");
    expect(!XmltvTimeParser::parseUtc(QStringLiteral("20261215120000 +2460")).isValid(),
           "Out-of-range timezone offsets should be rejected");
    expect(!XmltvTimeParser::parseUtc(QStringLiteral("20261215120000 +0599")).isValid(),
           "Timezone offset minutes above 59 should be rejected");
    expect(!XmltvTimeParser::parseUtc(QStringLiteral("20261215120000 +0530junk")).isValid(),
           "Trailing timestamp data should be rejected");
    expect(!XmltvTimeParser::parseUtc(QStringLiteral("bad timestamp")).isValid(),
           "Malformed XMLTV timestamps should be rejected");

    return EXIT_SUCCESS;
}
