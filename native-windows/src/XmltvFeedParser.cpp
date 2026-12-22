#include "XmltvFeedParser.h"

#include "XmltvTimeParser.h"

#include <QXmlStreamReader>

#include <algorithm>

namespace XmltvFeedParser {

Result parse(const QByteArray &xmlData, const QDateTime &nowUtc, int maximumProgrammes) {
    Result result;
    if (xmlData.isEmpty() || xmlData.size() > 25 * 1024 * 1024) {
        result.error = QStringLiteral("XMLTV data is empty or exceeds the 25 MB limit.");
        return result;
    }
    if (!nowUtc.isValid() || maximumProgrammes < 1 || maximumProgrammes > 20000) {
        result.error = QStringLiteral("Invalid XMLTV parser options.");
        return result;
    }

    QXmlStreamReader xml(xmlData);
    // QXmlStreamReader does not resolve external parsed entities. Keep that default,
    // but bound expansion of any internal entities declared by an untrusted feed.
    xml.setEntityExpansionLimit(256);
    const QDateTime now = nowUtc.toUTC();
    const QDateTime horizon = now.addDays(2);

    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement())
            continue;

        if (xml.name() == QStringLiteral("channel")) {
            const QString id = xml.attributes().value(QStringLiteral("id")).toString().trimmed();
            QString displayName;
            while (xml.readNextStartElement()) {
                if (xml.name() == QStringLiteral("display-name")) {
                    const QString candidate = xml.readElementText().trimmed();
                    if (displayName.isEmpty())
                        displayName = candidate;
                } else {
                    xml.skipCurrentElement();
                }
            }
            if (!id.isEmpty() && result.channels.size() < 50000)
                result.channels.insert(id, displayName.isEmpty() ? id : displayName);
        } else if (xml.name() == QStringLiteral("programme")) {
            Programme item;
            item.channelId = xml.attributes().value(QStringLiteral("channel")).toString().trimmed();
            item.startUtc = XmltvTimeParser::parseUtc(xml.attributes().value(QStringLiteral("start")).toString());
            item.stopUtc = XmltvTimeParser::parseUtc(xml.attributes().value(QStringLiteral("stop")).toString());
            while (xml.readNextStartElement()) {
                if (xml.name() == QStringLiteral("title"))
                    item.title = xml.readElementText().trimmed();
                else if (xml.name() == QStringLiteral("desc"))
                    item.description = xml.readElementText().trimmed();
                else
                    xml.skipCurrentElement();
            }
            if (item.startUtc.isValid() && item.stopUtc.isValid()
                && item.stopUtc > now && item.startUtc < horizon
                && item.stopUtc > item.startUtc && !item.title.isEmpty()
                && !item.channelId.isEmpty()
                && result.programmes.size() < maximumProgrammes) {
                result.programmes.append(item);
            }
        }
    }

    if (xml.hasError()) {
        result.error = xml.errorString();
        return result;
    }
    std::stable_sort(result.programmes.begin(), result.programmes.end(),
                     [](const Programme &left, const Programme &right) {
                         return left.startUtc < right.startUtc;
                     });
    result.ok = true;
    return result;
}

} // namespace XmltvFeedParser
