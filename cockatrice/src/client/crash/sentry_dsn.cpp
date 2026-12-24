#include "sentry_dsn.h"

#include <QRegularExpression>

namespace
{
/**
 * @brief DSN matcher shared with the installer parser in cmake/CrashReporting.cmake.
 *
 * Kept unanchored on purpose, mirroring the MATCHES there (CMake searches rather
 * than anchoring). Compiled once because both the crash reporter and the
 * feedback submitter parse a DSN at startup.
 */
const QRegularExpression &dsnPattern()
{
    static const QRegularExpression pattern(QStringLiteral("(https?)://([^@]+)@([^/]+)/([0-9]+)"));
    return pattern;
}
} // namespace

SentryDsn SentryDsn::parse(const QString &dsn)
{
    SentryDsn parsed;
    const QRegularExpressionMatch match = dsnPattern().match(dsn);
    if (!match.hasMatch()) {
        return parsed;
    }
    parsed.scheme = match.captured(1);
    parsed.key = match.captured(2);
    parsed.host = match.captured(3);
    parsed.projectId = match.captured(4);
    parsed.valid = true;
    return parsed;
}

QString SentryDsn::envelopeUrl() const
{
    if (!valid) {
        return QString();
    }
    // Scheme comes from the DSN, not an assumption: self-hosted (GlitchTip) DSNs
    // may be plain http.
    return QStringLiteral("%1://%2/api/%3/envelope/").arg(scheme, host, projectId);
}

QString SentryDsn::describe() const
{
    if (!valid) {
        return QString();
    }
    // Host and project id only: the key must never reach a log line.
    return QStringLiteral("%1 (project %2)").arg(host, projectId);
}
