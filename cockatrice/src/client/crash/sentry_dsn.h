/**
 * @file sentry_dsn.h
 * @ingroup Core
 */

#ifndef SENTRY_DSN_H
#define SENTRY_DSN_H

#include <QString>

/**
 * @brief Parsed Sentry DSN: `<scheme>://<key>@<host>/<project-id>`.
 *
 * The matcher deliberately mirrors the unanchored pattern in
 * cmake/CrashReporting.cmake, which is what accepts a DSN at configure time, so
 * the client never rejects a DSN the build itself baked in. A path-prefixed DSN
 * (GlitchTip behind a subpath) therefore does not parse, exactly as in the
 * installer parser.
 */
struct SentryDsn
{
    QString scheme;
    QString key;
    QString host;
    QString projectId;
    bool valid = false;

    /**
     * @brief Parse @a dsn. An empty string or a malformed one yields `valid == false`.
     */
    static SentryDsn parse(const QString &dsn);

    /**
     * @brief `<scheme>://<host>/api/<project>/envelope/`, or an empty string when invalid.
     */
    [[nodiscard]] QString envelopeUrl() const;

    /**
     * @brief Human-readable destination, e.g. `o0.ingest.sentry.io (project 1234567)`.
     *
     * Safe to log: the public key is never part of the result.
     */
    [[nodiscard]] QString describe() const;
};

#endif // SENTRY_DSN_H
