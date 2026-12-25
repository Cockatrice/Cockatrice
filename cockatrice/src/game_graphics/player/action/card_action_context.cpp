#include "card_action_context.h"

#include <libcockatrice/card/card_info.h>
#include <libcockatrice/card/database/card_database_manager.h>
#include <libcockatrice/card/database/card_database_querier.h>
#include <libcockatrice/card/printing/printing_info.h>
#include <libcockatrice/utility/card_ref.h>
#include <libcockatrice/utility/zone_names.h>

QList<RelatedCardEntry> RelatedCardEntry::resolve(const ExactCard &card)
{
    QList<RelatedCardEntry> resolved;
    if (card.isEmpty()) {
        return resolved;
    }

    const QList<CardRelation> relations = card.getInfo().getAllRelatedCards();
    for (int i = 0; i < relations.size(); ++i) {
        ExactCard related = CardDatabaseManager::query()->getCardFromSameSet(relations[i].name, card.getPrinting());
        if (!related) {
            related = CardDatabaseManager::query()->getCard(CardRef{relations[i].name});
        }
        if (!related) {
            continue;
        }
        const QString displayName = related.getInfo().getPowTough().isEmpty()
                                        ? related.getName()
                                        : related.getInfo().getPowTough() + " " + related.getName();
        resolved.append({.relationIndex = i, .relation = relations[i], .displayName = displayName});
    }
    return resolved;
}

namespace CardActions
{
CardZoneKind zoneKindForName(const QString &zoneName)
{
    if (zoneName.isEmpty()) {
        return CardZoneKind::NoZone;
    }
    if (zoneName == QLatin1String(ZoneNames::TABLE)) {
        return CardZoneKind::Table;
    }
    if (zoneName == QLatin1String(ZoneNames::STACK)) {
        return CardZoneKind::Stack;
    }
    if (zoneName == QLatin1String(ZoneNames::GRAVE) || zoneName == QLatin1String(ZoneNames::EXILE)) {
        return CardZoneKind::GraveOrExile;
    }
    if (zoneName == QLatin1String(ZoneNames::HAND)) {
        return CardZoneKind::Hand;
    }
    return CardZoneKind::OtherZone;
}
} // namespace CardActions
