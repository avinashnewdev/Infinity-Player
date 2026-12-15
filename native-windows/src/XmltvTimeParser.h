#pragma once

#include <QDateTime>
#include <QString>

namespace XmltvTimeParser {

// Parse XMLTV YYYYMMDDhhmmss timestamps with an optional signed HHMM offset.
// Returned values are always UTC; invalid dates, offsets and trailing data are rejected.
QDateTime parseUtc(const QString &value);

} // namespace XmltvTimeParser
