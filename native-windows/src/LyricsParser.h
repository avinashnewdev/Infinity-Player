#pragma once

#include <QPair>
#include <QString>
#include <QVector>

namespace LyricsParser {

using TimedLine = QPair<qint64, QString>;

// Parse timestamped LRC, SubRip (.srt), or WebVTT (.vtt) text.
QVector<TimedLine> parseTimedLyrics(const QString &content, const QString &format);

} // namespace LyricsParser
