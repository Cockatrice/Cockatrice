/**
 * @file card_action_executor.h
 * @ingroup GameMenusCards
 * @brief The one dispatcher that turns a catalog action into a player command.
 *
 * Context menus and the hover panel both call CardActions::performCardAction();
 * only the targets and any surface-specific wrapping differ.
 */

#ifndef COCKATRICE_CARD_ACTION_EXECUTOR_H
#define COCKATRICE_CARD_ACTION_EXECUTOR_H

#include "card_action_catalog.h"

#include <QList>

class CardItem;
class CardState;
class PlayerGraphicsItem;

namespace CardActions
{
/**
 * @brief Runs @p ref against @p targets for @p card and @p player.
 *
 * The caller resolves @p targets at trigger time. ViewRelatedCard is a
 * presentation action and is handled by the surface before calling this.
 */
void performCardAction(const CardActionRef &ref,
                       const CardActionContext &context,
                       PlayerGraphicsItem *player,
                       CardItem *card,
                       const QList<CardState *> &targets);
} // namespace CardActions

#endif // COCKATRICE_CARD_ACTION_EXECUTOR_H
