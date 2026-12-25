/**
 * @file card_action_context.h
 * @ingroup GameMenusCards
 * @brief Per-card state that decides which catalog actions apply.
 */

#ifndef COCKATRICE_CARD_ACTION_CONTEXT_H
#define COCKATRICE_CARD_ACTION_CONTEXT_H

#include <QList>
#include <QMap>
#include <QString>
#include <libcockatrice/card/printing/exact_card.h>
#include <libcockatrice/card/relation/card_relation.h>

/** @brief Which of a card's zones it sits in. The view/reveal flags refine these. */
enum class CardZoneKind
{
    NoZone,
    Table,
    Stack,
    GraveOrExile,
    Hand,
    OtherZone
};

/** @brief A relation the card can create or reveal, resolved against the card database. */
struct RelatedCardEntry
{
    /** @brief Index into the card's full getAllRelatedCards() list, for actCreateRelatedCard(). */
    int relationIndex = -1;
    CardRelation relation;
    /** @brief "n/n Name" when the related card has power/toughness, otherwise just its name. */
    QString displayName;

    /**
     * @brief Resolve the card's relations against the database.
     *
     * Unresolvable relations are dropped; relationIndex keeps actCreateRelatedCard()
     * pointed at the original list.
     */
    static QList<RelatedCardEntry> resolve(const ExactCard &card);
};

/** @brief One recipient of a reveal. playerId is the value actReveal() expects on the QAction. */
struct RevealTarget
{
    QString name;
    int playerId = -1;

    bool operator==(const RevealTarget &) const = default;
};

/**
 * @brief Everything CardActionRef::actionsFor() needs to know about the hovered or clicked card.
 *
 * Build it from the card; do not encode availability in the surface. The same
 * context must produce the same list in the menu and the panel.
 */
struct CardActionContext
{
    CardZoneKind zone = CardZoneKind::NoZone;
    /** @brief The card is in a writeable reveal view: actions work but the zone is not the table. */
    bool isViewZone = false;
    /** @brief A read-only reveal view: only Hide and inspect actions make sense. */
    bool isReveal = false;
    bool canModify = false;
    bool faceDown = false;
    bool attachedTo = false;
    QMap<int, int> counters;
    QList<RevealTarget> revealTargets;
    QList<RelatedCardEntry> related;
};

/** @brief Catalog helpers shared by every surface. */
namespace CardActions
{
/** @brief Map a protocol zone name to the catalog's zone kind. Empty name means no zone. */
CardZoneKind zoneKindForName(const QString &zoneName);
} // namespace CardActions

#endif // COCKATRICE_CARD_ACTION_CONTEXT_H
