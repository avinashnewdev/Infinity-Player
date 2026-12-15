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
    // every query value rather than relying on a fragile list of provider names.
    static const QRegularExpression queryValues(
        QStringLiteral(R"(([?&][^=&#\s"'<>]+)=([^&#\s"'<>]*))"));
    safe.replace(queryValues, QStringLiteral(R"(\1=[REDACTED])"));

    // Preserve the authentication scheme for readability while masking its token.
    static const QRegularExpression bearerCredentials(
        QStringLiteral(R"(\b(Bearer\s+)[A-Za-z0-9._~+/-]+=*)"),
        QRegularExpression::CaseInsensitiveOption);
    safe.replace(bearerCredentials, QStringLiteral(R"(\1[REDACTED])"));

    // Non-Bearer Authorization values (for example Basic credentials) are also
    // sensitive. The negative lookahead keeps the already-redacted Bearer marker.
    static const QRegularExpression authorizationCredentials(
        QStringLiteral(R"((\b(?:authorization|proxy-authorization)\b\s*[:=]\s*)(?!Bearer\s+\[REDACTED\])([^\r\n,;"'<>]+))"),
        QRegularExpression::CaseInsensitiveOption);
    safe.replace(authorizationCredentials, QStringLiteral(R"(\1[REDACTED])"));

    // Cover secrets printed outside URLs, including environment/config values.
    static const QRegularExpression namedSecrets(
        QStringLiteral(R"((?i)\b(cookie|set-cookie|access[_-]?token|refresh[_-]?token|api[_-]?key|token|password|passwd|secret|session[_-]?id)\b(\s*[:=]\s*)([^\s,;"'<>]+))"));
    safe.replace(namedSecrets, QStringLiteral(R"(\1\2[REDACTED])"));

    return safe;
}

} // namespace DiagnosticRedactor
