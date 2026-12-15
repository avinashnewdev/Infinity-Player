#include "DiagnosticRedactor.h"

#include <QRegularExpression>

namespace DiagnosticRedactor {

QString redactSensitiveData(const QString &text) {
    QString safe = text;

    // Credentials embedded in URLs must not be written to the local log.
    static const QRegularExpression urlCredentials(
        QStringLiteral(R"(([A-Za-z][A-Za-z0-9+.-]*://)[^/\s@]+@)"),
        QRegularExpression::CaseInsensitiveOption);
    safe.replace(urlCredentials, QStringLiteral(R"(\1[REDACTED]@)"));

    // Signed stream URLs commonly put credentials in query parameters. Redact
    // every query value rather than relying on a fragile provider-specific list.
    static const QRegularExpression queryValues(
        QStringLiteral(R"(([?&][^=&#\s"'<>]+)=([^&#\s"'<>]*))"));
    safe.replace(queryValues, QStringLiteral(R"(\1=[REDACTED])"));

    // Mask entire Authorization headers (including Bearer and Basic schemes)
    // so no credential payload is retained in diagnostic output.
    static const QRegularExpression authorizationValues(
        QStringLiteral(R"((\b(?:authorization|proxy-authorization)\b\s*[:=]\s*)[^\r\n]*)"),
        QRegularExpression::CaseInsensitiveOption);
    safe.replace(authorizationValues, QStringLiteral(R"(\1[REDACTED])"));

    // Also cover bearer tokens logged outside an Authorization header.
    static const QRegularExpression bearerCredentials(
        QStringLiteral(R"((\bBearer\s+)\S+)"),
        QRegularExpression::CaseInsensitiveOption);
    safe.replace(bearerCredentials, QStringLiteral(R"(\1[REDACTED])"));

    // Cover secrets printed outside URLs, including environment/config values.
    static const QRegularExpression namedSecrets(
        QStringLiteral(R"((\b(cookie|set-cookie|access[_-]?token|refresh[_-]?token|api[_-]?key|token|password|passwd|secret|session[_-]?id)\b\s*[:=]\s*)[^\s,;]+)"),
        QRegularExpression::CaseInsensitiveOption);
    safe.replace(namedSecrets, QStringLiteral(R"(\1[REDACTED])"));

    return safe;
}

} // namespace DiagnosticRedactor
