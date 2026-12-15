#include "LyricsParser.h"

#include <QRegularExpression>
#include <QStringList>

#include <algorithm>

namespace LyricsParser {
namespace {

qint64 fractionToMilliseconds(QString fraction) {
    while (fraction.size() < 3)
        fraction.append(QLatin1Char('0'));
    return fraction.left(3).toLongLong();
}

QString cleanCueText(QString text) {
    static const QRegularExpression markup(QStringLiteral(R"(<[^>]*>)"));
    text.remove(markup);
    text.replace(QStringLiteral("&amp;"), QStringLiteral("&"));
    text.replace(QStringLiteral("&lt;"), QStringLiteral("<"));
    text.replace(QStringLiteral("&gt;"), QStringLiteral(">"));
    text.replace(QStringLiteral("&nbsp;"), QStringLiteral(" "));
    return text.trimmed();
}

QVector<TimedLine> parseLrc(const QString &content) {
    QVector<TimedLine> result;
    static const QRegularExpression timestamp(
        QStringLiteral(R"(\[(\d{1,3}):(\d{2})(?:[.:](\d{1,3}))?\])"));

    const QStringList lines = content.split(QRegularExpression(QStringLiteral("[\r\n]+")),
                                            Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        auto matches = timestamp.globalMatch(line);
        QVector<qint64> times;
        while (matches.hasNext()) {
            const QRegularExpressionMatch match = matches.next();
            const qint64 minutes = match.captured(1).toLongLong();
            const qint64 seconds = match.captured(2).toLongLong();
            if (seconds >= 60)
                continue;
            const QString fraction = match.captured(3);
            const qint64 milliseconds = fraction.isEmpty() ? 0 : fractionToMilliseconds(fraction);
            times.append((minutes * 60 + seconds) * 1000 + milliseconds);
        }

        QString lyricText = line;
        lyricText.remove(timestamp);
        lyricText = lyricText.trimmed();
        if (lyricText.isEmpty())
            continue;
        for (const qint64 time : times)
            result.append(qMakePair(time, lyricText));
    }
    return result;
}

QVector<TimedLine> parseSubtitleCues(const QString &content) {
    QVector<TimedLine> result;
    static const QRegularExpression cueStart(
        QStringLiteral(R"(^\s*(?:(\d{1,2}):)?(\d{1,2}):(\d{2})[,.](\d{1,3})\s*-->)"));
    static const QRegularExpression markup(QStringLiteral(R"(<[^>]*>)"));

    const QStringList lines = content.split(QRegularExpression(QStringLiteral(R"(\r\n|\r|\n)")),
                                            Qt::KeepEmptyParts);
    for (int i = 0; i < lines.size(); ++i) {
        const QString trimmed = lines.at(i).trimmed();
        if (trimmed.isEmpty() || trimmed == QStringLiteral("WEBVTT")
            || trimmed.startsWith(QStringLiteral("WEBVTT "), Qt::CaseInsensitive))
            continue;

        if (trimmed.startsWith(QStringLiteral("NOTE"), Qt::CaseInsensitive)
            || trimmed == QStringLiteral("STYLE") || trimmed == QStringLiteral("REGION")) {
            while (i + 1 < lines.size() && !lines.at(i + 1).trimmed().isEmpty())
                ++i;
            continue;
        }

        const QRegularExpressionMatch match = cueStart.match(trimmed);
        if (!match.hasMatch())
            continue;

        const qint64 hours = match.captured(1).isEmpty() ? 0 : match.captured(1).toLongLong();
        const qint64 minutes = match.captured(2).toLongLong();
        const qint64 seconds = match.captured(3).toLongLong();
        if (minutes >= 60 || seconds >= 60)
            continue;
        const qint64 startMs = ((hours * 60 + minutes) * 60 + seconds) * 1000
            + fractionToMilliseconds(match.captured(4));

        QStringList cueLines;
        while (i + 1 < lines.size() && !lines.at(i + 1).trimmed().isEmpty()) {
            ++i;
            QString cueText = lines.at(i);
            cueText.remove(markup);
            cueText = cleanCueText(cueText);
            if (!cueText.isEmpty())
                cueLines.append(cueText);
        }
        if (!cueLines.isEmpty())
            result.append(qMakePair(startMs, cueLines.join(QLatin1Char('\n'))));
    }
    return result;
}

} // namespace

QVector<TimedLine> parseTimedLyrics(const QString &content, const QString &format) {
    QString normalized = format.trimmed().toLower();
    if (normalized.startsWith(QLatin1Char('.')))
        normalized.remove(0, 1);

    QVector<TimedLine> result;
    if (normalized == QStringLiteral("lrc"))
        result = parseLrc(content);
    else if (normalized == QStringLiteral("srt") || normalized == QStringLiteral("vtt"))
        result = parseSubtitleCues(content);

    std::stable_sort(result.begin(), result.end(),
                     [](const TimedLine &left, const TimedLine &right) {
                         return left.first < right.first;
                     });
    return result;
}

} // namespace LyricsParser
