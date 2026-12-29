/**
 * @file release_history.h
 * @ingroup ClientUpdate
 * @brief Orders releases and picks those between the installed and offered version.
 */

#ifndef RELEASE_HISTORY_H
#define RELEASE_HISTORY_H

#include "release_channel.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <optional>

namespace ReleaseHistory
{
/**
 * @brief A release version parsed from VERSION_STRING or a release tag.
 *
 * The prerelease identifiers are compared with SemVer rules, so a stable
 * release sorts after a beta of the same version and beta.10 after beta.2.
 */
struct Version
{
    int major = 0;
    int minor = 0;
    int patch = 0;
    QStringList prerelease;

    [[nodiscard]] bool isPrerelease() const
    {
        return !prerelease.isEmpty();
    }
};

/** Parses a version such as "3.2.0", "3.2.0-beta.10", or VERSION_STRING with its date suffix. */
[[nodiscard]] std::optional<Version> parseVersion(const QString &text);
/** Parses the version embedded in a dated release tag such as 2026-10-25-Release-3.1.2. */
[[nodiscard]] std::optional<Version> versionFromTag(const QString &tag);
[[nodiscard]] int compareVersions(const Version &lhs, const Version &rhs);
[[nodiscard]] bool isNewer(const Version &lhs, const Version &rhs);

/**
 * @brief Picks the releases newer than @p currentVersion and older than @p latest.
 *
 * @p candidates may be in any order; the result is newest first. Releases whose
 * tag carries no parseable version are ignored. @p latest itself is never included.
 */
[[nodiscard]] QList<Release>
releasesBetween(const QList<Release> &candidates, const QString &currentVersion, const Release &latest);
} // namespace ReleaseHistory

#endif // RELEASE_HISTORY_H
