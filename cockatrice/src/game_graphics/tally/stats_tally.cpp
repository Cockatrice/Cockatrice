#include "stats_tally.h"

#include "../board/card_item.h"

#include <QCoreApplication>
#include <QList>
#include <QSharedPointer>
#include <QString>
#include <QVariant>
#include <QVariantList>
#include <QtGlobal>
#include <libcockatrice/card/combat_stats.h>
#include <algorithm>

static QList<TallyRow> sumStat(const QList<CardItem *> &cards, int CombatStats::*member, const char *name)
{
    int total = 0;
    bool hasStats = false;
    for (auto card : cards) {
        const CombatStats stats = CombatStats::parse(card->getPT());
        if (stats.valid) {
            hasStats = true;
            total += qMax(stats.*member, 0);
        }
    }
    return hasStats ? QList<TallyRow>{{QCoreApplication::translate("StatsTally", name), QString::number(total)}}
                    : QList<TallyRow>{};
}

QList<TallyRow> StatsTally::computeTotalPower(const QList<CardItem *> &cards)
{
    return sumStat(cards, &CombatStats::attack, "Total Attack");
}

QList<TallyRow> StatsTally::computeTotalToughness(const QList<CardItem *> &cards)
{
    return sumStat(cards, &CombatStats::armor, "Total Armour");
}

QList<TallyRow> StatsTally::computeTotalHp(const QList<CardItem *> &cards)
{
    return sumStat(cards, &CombatStats::hp, "Total Health");
}
