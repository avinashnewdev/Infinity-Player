#include "DiagnosticRedactor.h"

#include <QPair>
#include <QRegularExpression>
#include <QVector>

namespace {

void replaceCapturedValues(QString &text,
                           const QRegularExpression &expression,
                           int captureGroup,
                           const QString &replacement = QStringLiteral("[REDACTED]")) {
    QVector<QPair<int, int>> ranges;
    auto matches = expression.globalMatch(text);
    while (matches.hasNext()) {
        const QRegularExpressionMatch match = matches.next();
        const int start = match.capturedStart(captureGroup);
        const int length = match.capturedLength(captureGroup);
        if (start >= 0 && length > 0)
            ranges.append(qMakePair(start, length));
    }

    // Replace from right to left so earlier match offsets remain valid.
    for (int index = ranges.size() - 1; index >= 0; --index)
        text.replace(ranges.at(index).first, ranges.at(index).second, replacement);
}

} // namespace

namespace DiagnosticRedactor {

QString redactSensitiveData(const QString &text) {
    QString safe = text;

    // Replace only URL user-info, preserving the scheme and host.
    static const QRegularExpression urlCredentials(
        QStringLiteral(R"(([A-Za-z][A-Za-z0-9+.-]*://)([^/\s@]+)@)"),
        QRegularExpression::CaseInsensitiveOption);
    replaceCapturedValues(safe, urlCredentials, 2);

    // Preserve query parameter names and replace each complete value.
    static const QRegularExpression queryValues(
        QStringLiteral(R"(([?&][^=&#\s"'<>]+=)([^&#\s"'<>]*))"));
    replaceCapturedValues(safe, queryValues, 2);

    // Mask the value after Authorization or Proxy-Authorization, regardless of scheme.
    static const QRegularExpression authorizationValues(
        QStringLiteral(R"((\b(?:authorization|proxy-authorization)\b\s*[:=]\s*)([^\r\n]*))"),
        QRegularExpression::CaseInsensitiveOption);
    replaceCapturedValues(safe, authorizationValues, 2);

    // Also cover Bearer tokens printed outside an Authorization header.
    static const QRegularExpression bearerCredentials(
        QStringLiteral(R"((\bBearer\s+)(\S+))"),
        QRegularExpression::CaseInsensitiveOption);
    replaceCapturedValues(safe, bearerCredentials, 2);

    // Cover secrets printed outside URLs, including environment/config values.
    static const QRegularExpression namedSecrets(
        QStringLiteral(R"(((?:[A-Za-z0-9_.-]+[_-])?(?:cookie|set-cookie|access[_-]?token|refresh[_-]?token|auth[_-]?token|id[_-]?token|api[_-]?(?:key|hash)|client[_-]?secret|token|password|passwd|secret|session[_-]?id)\s*[:=]\s*)([^\s,;&]+))"),
        QRegularExpression::CaseInsensitiveOption);
    replaceCapturedValues(safe, namedSecrets, 2);

    return safe;
}

} // namespace DiagnosticRedactor
