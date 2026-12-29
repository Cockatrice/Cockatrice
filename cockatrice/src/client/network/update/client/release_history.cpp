#include "release_history.h"

#include <QRegularExpression>
#include <algorithm>
#include <utility>

namespace ReleaseHistory
{
namespace
{
QString versionTextFromTag(const QString &tag)
{
    static const QRegularExpression dated(QStringLiteral(R"(^\d{4}-\d{2}-\d{2}-(?:Release|Development)-(.+)$)"));
    if (const auto match = dated.match(tag); match.hasMatch()) {
        return match.captured(1);
    }

    static const QRegularExpression embedded(QStringLiteral(R"((\d+\.\d+\.\d+(?:-[0-9A-Za-z]+(?:\.[0-9A-Za-z]+)*)?))"));
    if (const auto match = embedded.match(tag); match.hasMatch()) {
        return match.captured(1);
    }
    return {};
}

int comparePrereleaseIdentifier(const QString &lhs, const QString &rhs)
{
    bool lhsNumeric = false;
    bool rhsNumeric = false;
    const int lhsNumber = lhs.toInt(&lhsNumeric);
    const int rhsNumber = rhs.toInt(&rhsNumeric);
    if (lhsNumeric && rhsNumeric) {
        if (lhsNumber != rhsNumber) {
            return lhsNumber < rhsNumber ? -1 : 1;
        }
        return 0;
    }
    // Numeric identifiers always have lower precedence than alphanumeric ones.
    if (lhsNumeric != rhsNumeric) {
        return lhsNumeric ? -1 : 1;
    }
    const int lexical = QString::compare(lhs, rhs, Qt::CaseSensitive);
    if (lexical < 0) {
        return -1;
    }
    return lexical > 0 ? 1 : 0;
}

int comparePrerelease(const QStringList &lhs, const QStringList &rhs)
{
    const auto count = std::min(lhs.size(), rhs.size());
    for (auto index = 0; index < count; ++index) {
        if (const int compared = comparePrereleaseIdentifier(lhs.at(index), rhs.at(index)); compared != 0) {
            return compared;
        }
    }
    if (lhs.size() == rhs.size()) {
        return 0;
    }
    return lhs.size() < rhs.size() ? -1 : 1;
}
} // namespace

std::optional<Version> parseVersion(const QString &text)
{
    static const QRegularExpression pattern(
        QStringLiteral(R"(^(\d+)\.(\d+)\.(\d+)(?:-([0-9A-Za-z]+(?:\.[0-9A-Za-z]+)*))?(?=\s|$))"));
    const auto match = pattern.match(text.trimmed());
    if (!match.hasMatch()) {
        return std::nullopt;
    }

    Version version;
    version.major = match.captured(1).toInt();
    version.minor = match.captured(2).toInt();
    version.patch = match.captured(3).toInt();
    const QString prerelease = match.captured(4);
    if (!prerelease.isEmpty()) {
        version.prerelease = prerelease.split(QLatin1Char('.'));
    }
    return version;
}

std::optional<Version> versionFromTag(const QString &tag)
{
    const QString versionText = versionTextFromTag(tag.trimmed());
    if (versionText.isEmpty()) {
        return std::nullopt;
    }
    return parseVersion(versionText);
}

int compareVersions(const Version &lhs, const Version &rhs)
{
    if (lhs.major != rhs.major) {
        return lhs.major < rhs.major ? -1 : 1;
    }
    if (lhs.minor != rhs.minor) {
        return lhs.minor < rhs.minor ? -1 : 1;
    }
    if (lhs.patch != rhs.patch) {
        return lhs.patch < rhs.patch ? -1 : 1;
    }

    // A release without a prerelease suffix ranks after any prerelease of the same base version.
    if (lhs.prerelease.isEmpty() && rhs.prerelease.isEmpty()) {
        return 0;
    }
    if (lhs.prerelease.isEmpty()) {
        return 1;
    }
    if (rhs.prerelease.isEmpty()) {
        return -1;
    }
    return comparePrerelease(lhs.prerelease, rhs.prerelease);
}

bool isNewer(const Version &lhs, const Version &rhs)
{
    return compareVersions(lhs, rhs) > 0;
}

QList<Release> releasesBetween(const QList<Release> &candidates, const QString &currentVersion, const Release &latest)
{
    QList<Release> result;
    const auto current = parseVersion(currentVersion);
    const auto latestVersion = versionFromTag(latest.getTagName());
    if (!current || !latestVersion) {
        return result;
    }

    QList<std::pair<Version, Release>> selected;
    for (const Release &candidate : candidates) {
        if (candidate.getTagName() == latest.getTagName()) {
            continue;
        }
        const auto version = versionFromTag(candidate.getTagName());
        if (!version || !isNewer(*version, *current) || !isNewer(*latestVersion, *version)) {
            continue;
        }
        selected.emplace_back(*version, candidate);
    }

    std::stable_sort(selected.begin(), selected.end(),
                     [](const auto &lhs, const auto &rhs) { return isNewer(lhs.first, rhs.first); });
    result.reserve(selected.size());
    for (auto &entry : selected) {
        result.append(std::move(entry.second));
    }
    return result;
}
} // namespace ReleaseHistory
