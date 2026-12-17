#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QMap>
#include <QString>

namespace XmltvFeedParser {

struct Programme {
    QDateTime startUtc;
    QDateTime stopUtc;
    QString channelId;
    QString title;
    QString description;
};

struct Result {
    bool ok = false;
    QString error;
    QMap<QString, QString> channels;
    QList<Programme> programmes;
};

// Parse a bounded XMLTV document. DTDs are rejected; only current/upcoming
// programmes within the next 48 hours are retained.
Result parse(const QByteArray &xmlData, const QDateTime &nowUtc,
             int maximumProgrammes = 20000);

} // namespace XmltvFeedParser
