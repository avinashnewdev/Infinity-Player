#include "XmltvTimeParser.h"

#include <QRegularExpression>

namespace XmltvTimeParser {

QDateTime parseUtc(const QString &value) {
    static const QRegularExpression pattern(
        QStringLiteral(R"(^(\d{14})(?:\s*([+-])(\d{2})(\d{2}))?$)"));
    const QRegularExpressionMatch match = pattern.match(value.trimmed());
    if (!match.hasMatch())
        return {};

    QDateTime result = QDateTime::fromString(match.captured(1), QStringLiteral("yyyyMMddHHmmss"));
    if (!result.isValid())
        return {};
    result.setTimeSpec(Qt::UTC);

    if (!match.captured(2).isEmpty()) {
        const int hours = match.captured(3).toInt();
        const int minutes = match.captured(4).toInt();
        if (hours > 23 || minutes > 59)
            return {};
        const qint64 offsetSeconds = static_cast<qint64>(hours * 60 + minutes) * 60;
        // XMLTV local wall time at +HHMM is ahead of UTC; convert it back.
        result = result.addSecs(match.captured(2) == QStringLiteral("+")
                                    ? -offsetSeconds : offsetSeconds);
    }

    return result;
}

} // namespace XmltvTimeParser
