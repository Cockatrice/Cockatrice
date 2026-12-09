#ifndef COCKATRICE_COMBAT_STATS_H
#define COCKATRICE_COMBAT_STATS_H

#include <QString>
#include <QStringList>
#include <QtGlobal>
#include <algorithm>
#include <limits>

// Live card stats are serialized in the existing wire field as attack/armor/HP.
// Two-value saved games are interpreted as attack/HP with zero armor.
struct CombatStats
{
    int attack = 0;
    int armor = 0;
    int hp = 0;
    bool valid = false;

    static CombatStats parse(const QString &value)
    {
        const QStringList parts = value.split(QLatin1Char('/'));
        if (parts.size() != 3 && parts.size() != 2) {
            return {};
        }
        bool attackOk = false, armorOk = true, hpOk = false;
        const int attack = parts.at(0).toInt(&attackOk);
        const int armor = parts.size() == 3 ? parts.at(1).toInt(&armorOk) : 0;
        const int hp = parts.last().toInt(&hpOk);
        return {attack, armor, hp, attackOk && armorOk && hpOk};
    }

    QString toString() const
    {
        return QStringLiteral("%1/%2/%3").arg(attack).arg(armor).arg(hp);
    }

    static QString damaged(const QString &value, int amount, bool *valid)
    {
        QStringList parts = value.split(QLatin1Char('/'));
        if (parts.size() == 2) {
            parts.insert(1, QStringLiteral("0"));
        }
        if (parts.size() != 3) {
            *valid = false;
            return {};
        }
        bool hpOk = false;
        const int currentHp = parts.at(2).toInt(&hpOk);
        if (!hpOk) {
            *valid = false;
            return {};
        }
        const qint64 remaining = std::clamp(qint64(currentHp) - amount, qint64(0),
                                            qint64(std::numeric_limits<int>::max()));
        parts[2] = QString::number(remaining);
        *valid = true;
        return parts.join(QLatin1Char('/'));
    }

    static QString adjustedAttackArmor(const QString &value, int attackDelta, int armorDelta, bool *valid)
    {
        QStringList parts = value.split(QLatin1Char('/'));
        if (parts.size() == 2) {
            parts.insert(1, QStringLiteral("0"));
        }
        if (parts.size() != 3) {
            *valid = false;
            return {};
        }
        const int deltas[] = {attackDelta, armorDelta};
        for (int i = 0; i < 2; ++i) {
            if (deltas[i] == 0) {
                continue;
            }
            bool numeric = false;
            const int current = parts.at(i).toInt(&numeric);
            if (!numeric) {
                *valid = false;
                return {};
            }
            const qint64 adjusted = std::clamp(qint64(current) + deltas[i],
                                               qint64(std::numeric_limits<int>::min()),
                                               qint64(std::numeric_limits<int>::max()));
            parts[i] = QString::number(adjusted);
        }
        *valid = true;
        return parts.join(QLatin1Char('/'));
    }
};

#endif
