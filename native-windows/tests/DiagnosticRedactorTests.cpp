#include "DiagnosticRedactor.h"

#include <QCoreApplication>
#include <QString>

#include <cstdlib>
#include <iostream>

static void require(bool condition, const char *message) {
    if (condition)
        return;
    std::cerr << message << '\n';
    std::exit(EXIT_FAILURE);
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);

    const QString signedUrl = QStringLiteral(
        "https://cdn.example/live/index.m3u8?token=stream-secret&expires=12345&sig=signature-value");
    const QString redactedUrl = DiagnosticRedactor::redactSensitiveData(signedUrl);
    require(!redactedUrl.contains(QStringLiteral("stream-secret")), "URL token leaked");
    require(!redactedUrl.contains(QStringLiteral("12345")), "URL expiry value leaked");
    require(!redactedUrl.contains(QStringLiteral("signature-value")), "URL signature leaked");
    require(redactedUrl.contains(QStringLiteral("token=[REDACTED]")), "URL parameter name was not retained");
    require(redactedUrl == QStringLiteral(
                "https://cdn.example/live/index.m3u8?token=[REDACTED]&expires=[REDACTED]&sig=[REDACTED]"),
            "Signed URL should retain parameter names but not query values");

    const QString credentials = QStringLiteral(
        "open https://alice:password123@example.com/live and Authorization: Bearer abc.def.ghi");
    const QString safeCredentials = DiagnosticRedactor::redactSensitiveData(credentials);
    require(!safeCredentials.contains(QStringLiteral("alice:password123")), "URL user-info leaked");
    require(!safeCredentials.contains(QStringLiteral("password123")), "URL password leaked");
    require(safeCredentials.contains(QStringLiteral("https://[REDACTED]@example.com/live")),
            "URL user-info marker missing");
    require(!safeCredentials.contains(QStringLiteral("abc.def.ghi")), "Bearer token leaked");
    require(safeCredentials.contains(QStringLiteral("Authorization: [REDACTED]")),
            "Authorization header marker missing");

    const QString basicCredentials = QStringLiteral("Proxy-Authorization: Basic proxy-secret");
    const QString safeBasicCredentials = DiagnosticRedactor::redactSensitiveData(basicCredentials);
    require(!safeBasicCredentials.contains(QStringLiteral("proxy-secret")), "Proxy authorization leaked");
    require(safeBasicCredentials.contains(QStringLiteral("Proxy-Authorization: [REDACTED]")),
            "Proxy authorization marker missing");

    const QString bareBearer = DiagnosticRedactor::redactSensitiveData(QStringLiteral("stream Bearer standalone-secret"));
    require(!bareBearer.contains(QStringLiteral("standalone-secret")), "Standalone Bearer token leaked");
    require(bareBearer.contains(QStringLiteral("Bearer [REDACTED]")), "Standalone Bearer marker missing");

    const QString named = QStringLiteral(
        "token=plain-secret api_key: key-secret session_id=session-secret OVDT_TELEGRAM_API_HASH=telegram-hash-secret");
    const QString safeNamed = DiagnosticRedactor::redactSensitiveData(named);
    require(!safeNamed.contains(QStringLiteral("plain-secret")), "Named token leaked");
    require(!safeNamed.contains(QStringLiteral("key-secret")), "API key leaked");
    require(!safeNamed.contains(QStringLiteral("session-secret")), "Session ID leaked");
    require(!safeNamed.contains(QStringLiteral("telegram-hash-secret")), "Prefixed API hash leaked");
    require(safeNamed.contains(QStringLiteral("OVDT_TELEGRAM_API_HASH=[REDACTED]")),
            "Prefixed API hash marker missing");

    const QString ordinary = QStringLiteral("decoder warning: unsupported profile, retrying stream");
    require(DiagnosticRedactor::redactSensitiveData(ordinary) == ordinary,
            "Ordinary diagnostic context was unexpectedly changed");

    return EXIT_SUCCESS;
}
