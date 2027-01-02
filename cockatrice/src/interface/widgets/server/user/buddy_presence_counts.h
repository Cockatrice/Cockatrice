/**
 * @file buddy_presence_counts.h
 * @ingroup Lobby
 */

#ifndef COCKATRICE_BUDDY_PRESENCE_COUNTS_H
#define COCKATRICE_BUDDY_PRESENCE_COUNTS_H

#include <QSet>
#include <QString>
#include <QStringList>

struct BuddyPresenceCounts
{
    int online = 0;
    int offline = 0;
};

/**
 * @brief Folds @p buddyNames into online and offline counts against @p onlineNames.
 *
 * Matching is case-insensitive, mirroring UserListManager::getOnlineUser().
 */
static inline BuddyPresenceCounts countBuddyPresence(const QStringList &buddyNames, const QStringList &onlineNames)
{
    QSet<QString> onlineLower;
    onlineLower.reserve(onlineNames.size());
    for (const QString &name : onlineNames) {
        onlineLower.insert(name.toLower());
    }

    BuddyPresenceCounts counts;
    for (const QString &buddy : buddyNames) {
        if (onlineLower.contains(buddy.toLower())) {
            ++counts.online;
        } else {
            ++counts.offline;
        }
    }
    return counts;
}

#endif // COCKATRICE_BUDDY_PRESENCE_COUNTS_H
