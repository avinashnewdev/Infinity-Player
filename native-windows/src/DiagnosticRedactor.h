#pragma once

#include <QString>

namespace DiagnosticRedactor {

// Remove credentials and secret-bearing values before diagnostic text is persisted.
QString redactSensitiveData(const QString &text);

} // namespace DiagnosticRedactor
