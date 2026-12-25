#include "deck_state_manager.h"

#include "../../../client/settings/cache_settings.h"
#include "deck_list_model.h"
#include "libcockatrice/card/card_info.h"
#include "libcockatrice/card/database/card_database_querier.h"
#include "libcockatrice/card/printing/exact_card.h"
#include "libcockatrice/card/printing/printing_info.h"
#include "libcockatrice/card/set/card_set.h"
#include "libcockatrice/deck_list/deck_list.h"
#include "libcockatrice/deck_list/deck_list_memento.h"
#include "libcockatrice/deck_list/deck_list_node_tree.h"
#include "libcockatrice/utility/card_ref.h"
#include "libcockatrice/utility/playmat_params.h"

#include <QList>
#include <QPersistentModelIndex>
#include <QVariant>
#include <algorithm>
#include <libcockatrice/card/database/card_database_manager.h>
#include <libcockatrice/deck_list/deck_list_history_manager.h>
#include <libcockatrice/deck_list/loaded_deck.h>
#include <libcockatrice/deck_list/tree/inner_deck_list_node.h>
#include <libcockatrice/settings/cards_display_settings.h>
#include <optional>
#include <qnamespace.h>

class QModelIndex;

DeckStateManager::DeckStateManager(QObject *parent)
    : QObject(parent), deckList(QSharedPointer<DeckList>(new DeckList)),
      deckListModel(new DeckListModel(this, deckList)), historyManager(new DeckListHistoryManager(this))
{
    deckListModel->setDisplayLanguage(SettingsCache::instance().cardsDisplay().getCardLang());
    connect(&SettingsCache::instance().cardsDisplay(), &CardsDisplaySettings::cardLangChanged, deckListModel,
            [this](const QString &lang) { deckListModel->setDisplayLanguage(lang); });

    connect(historyManager, &DeckListHistoryManager::undoRedoStateChanged, this, [this] {
        setModified(true);
        emit historyChanged();
    });
    connect(deckListModel, &DeckListModel::cardNodesChanged, this, &DeckStateManager::uniqueCardsChanged);
}

const DeckList &DeckStateManager::getDeckList() const
{
    return *deckList.get();
}

LoadedDeck DeckStateManager::toLoadedDeck() const
{
    return {getDeckList(), lastLoadInfo};
}

DeckList::Metadata const &DeckStateManager::getMetadata() const
{
    return deckList->getMetadata();
}

QString DeckStateManager::getSimpleDeckName() const
{
    return deckList->getMetadata().name.simplified();
}

QString DeckStateManager::getDeckHash() const
{
    return deckList->getDeckHash();
}

bool DeckStateManager::isModified() const
{
    return modified;
}

void DeckStateManager::setModified(bool state)
{
    if (state == modified) {
        return;
    }

    modified = state;
    emit isModifiedChanged(modified);
}

bool DeckStateManager::isBlankNewDeck() const
{
    return !isModified() && deckList->isBlankDeck();
}

void DeckStateManager::replaceDeck(const LoadedDeck &deck)
{
    lastLoadInfo = deck.lastLoadInfo;
    deckList = QSharedPointer<DeckList>(new DeckList(deck.deckList));
    deckListModel->setDeckList(deckList);

    historyManager->clear();

    setModified(false);
    emit deckReplaced();
}

void DeckStateManager::clearDeck()
{
    replaceDeck(LoadedDeck());
}

bool DeckStateManager::modifyDeck(const QString &reason, const std::function<bool(DeckListModel *)> &operation)
{
    DeckListMemento memento = deckList->createMemento(reason);
    bool success = operation(deckListModel);

    if (success) {
        historyManager->save(memento);
        doCardModified();
    }

    return success;
}

QModelIndex DeckStateManager::modifyDeck(const QString &reason,
                                         const std::function<QModelIndex(DeckListModel *)> &operation)
{
    DeckListMemento memento = deckList->createMemento(reason);
    QModelIndex idx = operation(deckListModel);

    if (idx.isValid()) {
        historyManager->save(memento);
        doCardModified();
    }

    return idx;
}

void DeckStateManager::setName(const QString &name)
{
    QString previous = deckList->getName();
    if (previous == name) {
        return;
    }

    requestHistorySave(tr("Rename deck to \"%1\" from \"%2\"").arg(name).arg(previous));
    deckList->setName(name);

    doMetadataModified();
}

void DeckStateManager::setComments(const QString &comments)
{
    QString previous = deckList->getComments();
    if (previous == comments) {
        return;
    }

    requestHistorySave(tr("Updated comments (was %1 chars, now %2 chars)").arg(previous.size()).arg(comments.size()));
    deckList->setComments(comments);

    doMetadataModified();
}

void DeckStateManager::setBannerCard(const CardRef &bannerCard)
{
    CardRef previous = deckList->getBannerCard();
    if (previous == bannerCard) {
        return;
    }

    requestHistorySave(tr("Set banner card to %1 (%2)").arg(bannerCard.name).arg(bannerCard.providerId));
    deckList->setBannerCard(bannerCard);

    doMetadataModified();
}

void DeckStateManager::setPlaymat(const PlaymatInfo &playmat)
{
    PlaymatInfo previous = deckList->getPlaymat();
    if (previous == playmat) {
        return;
    }

    requestHistorySave(tr("Set playmat to %1").arg(playmat.card.name));
    deckList->setPlaymat(playmat);

    doMetadataModified();
}

void DeckStateManager::setTags(const QStringList &tags)
{
    QStringList previous = deckList->getTags();
    if (previous == tags) {
        return;
    }

    requestHistorySave(tr("Tags changed"));
    deckList->setTags(tags);

    doMetadataModified();
}

void DeckStateManager::setFormat(const QString &format)
{
    if (deckList->getMetadata().gameFormat == format) {
        return;
    }

    requestHistorySave(tr("Set format to %1").arg(format));
    deckListModel->setActiveFormat(format);

    doMetadataModified();
}

QModelIndex DeckStateManager::addCard(const ExactCard &card, const QString &zoneName)
{
    if (!card) {
        return {};
    }

    QString targetZone = card.getInfo().getIsToken() ? DECK_ZONE_TOKENS : zoneName;

    CardSetPtr set = card.getPrinting().getSet();
    QString setName = set ? set->getCorrectedShortName() : "";

    QString reason =
        tr("Added (%1): %2 (%3) %4").arg(targetZone, card.getName(), setName, card.getPrinting().getProperty("num"));

    QModelIndex idx = modifyDeck(reason, [&card, &targetZone](auto model) { return model->addCard(card, targetZone); });

    if (idx.isValid()) {
        emit focusIndexChanged(idx, true);
    }

    return idx;
}

QModelIndex DeckStateManager::decrementCard(const ExactCard &card, const QString &zoneName)
{
    if (!card) {
        return {};
    }

    QString targetZone = zoneName;

    PrintingRef printingRef = DeckListModel::printingRefOf(card.getPrinting());

    QModelIndex idx = deckListModel->findCard(card.getName(), targetZone, printingRef);

    // Tokens are usually added to the token zone, but it is possible for imported/hand-edited
    // decks to contain them in the main or sideboards. This is why we only try to remove the
    // token from the token zone if it does not exist in the given zone, allowing us to still
    // remove it from there.
    if (!idx.isValid() && card.getInfo().getIsToken() && targetZone != DECK_ZONE_TOKENS) {
        targetZone = DECK_ZONE_TOKENS;
        idx = deckListModel->findCard(card.getName(), targetZone, printingRef);
    }

    if (!idx.isValid()) {
        return {};
    }

    bool success = offsetCountAtIndex(idx, -1);

    if (!success) {
        return {};
    }

    // old index is no longer safe since rows could have been removed
    QModelIndex newIdx = deckListModel->findCard(card.getName(), targetZone, printingRef);
    if (newIdx.isValid()) {
        emit focusIndexChanged(newIdx, true);
    }

    return newIdx;
}

static bool doSwapCard(DeckListModel *model,
                       const QModelIndex &idx,
                       const QString &cardName,
                       const QString &providerId,
                       const QString &otherZone)
{
    bool success = model->offsetCountAtIndex(idx, -1);
    if (!success) {
        return false;
    }

    if (ExactCard card = CardDatabaseManager::query()->getCard({cardName, providerId})) {
        model->addCard(card, otherZone);
    } else {
        // Third argument (true) says create the card no matter what, even if not in DB
        model->addPreferredPrintingCard(cardName, otherZone, true);
    }

    return true;
}

bool DeckStateManager::swapCardAtIndex(const QModelIndex &idx)
{
    if (!idx.isValid()) {
        return false;
    }

    // The display role holds the localized card name; the edit role always carries the
    // canonical English name needed to look the card up in the database.
    QString displayCardName = idx.siblingAtColumn(DeckListModelColumns::CARD_NAME).data().toString();
    QString cardName = idx.siblingAtColumn(DeckListModelColumns::CARD_NAME).data(Qt::EditRole).toString();
    QString providerId = idx.siblingAtColumn(DeckListModelColumns::CARD_PROVIDER_ID).data().toString();
    QModelIndex gparent = idx.parent().parent();

    if (!gparent.isValid()) {
        return false;
    }

    QString zoneName = gparent.siblingAtColumn(DeckListModelColumns::CARD_NAME).data(Qt::EditRole).toString();
    // tokens have no swap target
    if (zoneName == DECK_ZONE_TOKENS) {
        return false;
    }
    QString otherZoneName = zoneName == DECK_ZONE_MAIN ? DECK_ZONE_SIDE : DECK_ZONE_MAIN;

    QString reason = tr("Moved to %1 1 × \"%2\" (%3)") //
                         .arg(otherZoneName)
                         .arg(displayCardName)
                         .arg(providerId);

    return modifyDeck(reason, [&idx, &cardName, &providerId, &otherZoneName](auto model) {
        return doSwapCard(model, idx, cardName, providerId, otherZoneName);
    });
}

bool DeckStateManager::removeCardAtIndex(const QModelIndex &idx)
{
    if (!idx.isValid() || deckListModel->hasChildren(idx)) {
        return false;
    }

    QString reason =
        tr("Removed \"%1\" (all copies)").arg(idx.siblingAtColumn(DeckListModelColumns::CARD_NAME).data().toString());

    return modifyDeck(reason, [&idx](auto model) { return model->removeRow(idx.row(), idx.parent()); });
}

bool DeckStateManager::incrementCountAtIndex(const QModelIndex &idx)
{
    return offsetCountAtIndex(idx, 1);
}

bool DeckStateManager::decrementCountAtIndex(const QModelIndex &idx)
{
    return offsetCountAtIndex(idx, -1);
}

namespace
{
/**
 * @brief A card row validated for a zone move, with the values needed after the
 * model starts changing.
 */
struct PlannedCardMove
{
    // Persistent so a row reorder or a sibling's removal cannot leave a stale row.
    QPersistentModelIndex index;
    QString cardName;
    PrintingRef printing;
    int copies = 0;
};

/**
 * @brief Validates a card row for a zone move and snapshots its identity.
 * @return The planned move, or nullopt when the row is not a movable card or is
 *         already in the target zone.
 */
std::optional<PlannedCardMove> planCardMove(const QModelIndex &idx, const QString &targetZoneName)
{
    if (!idx.isValid()) {
        return std::nullopt;
    }

    // Only actual card rows can be moved. Group or zone rows report an
    // aggregate amount and must never be deleted by this operation.
    if (!idx.data(DeckRoles::IsCardRole).toBool()) {
        return std::nullopt;
    }

    const QString cardName = idx.siblingAtColumn(DeckListModelColumns::CARD_NAME).data(Qt::EditRole).toString();
    const PrintingRef printing{
        .setCode = idx.siblingAtColumn(DeckListModelColumns::CARD_SET).data(Qt::DisplayRole).toString(),
        .collectorNumber =
            idx.siblingAtColumn(DeckListModelColumns::CARD_COLLECTOR_NUMBER).data(Qt::DisplayRole).toString(),
        .providerId = idx.siblingAtColumn(DeckListModelColumns::CARD_PROVIDER_ID).data(Qt::DisplayRole).toString(),
    };
    const int copies = idx.siblingAtColumn(DeckListModelColumns::CARD_AMOUNT).data(Qt::EditRole).toInt();

    if (copies <= 0) {
        return std::nullopt;
    }

    // Tokens only live in the tokens zone and cannot be moved into decks.
    const CardInfoPtr info = CardDatabaseManager::query()->getCardInfo(cardName);
    if (info && info->getIsToken()) {
        return std::nullopt;
    }

    // Determine the zone the card currently lives in: the enclosing custom
    // zone, or the nearest top-level zone (board zone or legacy zone).
    QString currentZoneName;
    for (QModelIndex ancestor = idx.parent(); ancestor.isValid(); ancestor = ancestor.parent()) {
        const bool isCustomZone = ancestor.data(DeckRoles::IsCustomZoneRole).toBool();
        if (isCustomZone || !ancestor.parent().isValid()) {
            currentZoneName = ancestor.siblingAtColumn(DeckListModelColumns::CARD_NAME).data(Qt::EditRole).toString();
            break;
        }
    }

    if (currentZoneName == targetZoneName) {
        return std::nullopt;
    }

    return PlannedCardMove{QPersistentModelIndex(idx), cardName, printing, copies};
}
} // namespace

bool DeckStateManager::moveCardToZone(const QModelIndex &idx, const QString &targetZoneName)
{
    return moveCardsToZone({idx}, targetZoneName);
}

bool DeckStateManager::canMoveCardsToZone(const QModelIndexList &indices, const QString &targetZoneName) const
{
    return std::any_of(indices.cbegin(), indices.cend(), [&targetZoneName](const QModelIndex &idx) {
        return planCardMove(idx, targetZoneName).has_value();
    });
}

bool DeckStateManager::moveCardsToZone(const QModelIndexList &indices, const QString &targetZoneName)
{
    QList<PlannedCardMove> plannedMoves;
    plannedMoves.reserve(indices.size());

    for (const QModelIndex &idx : indices) {
        if (auto planned = planCardMove(idx, targetZoneName)) {
            plannedMoves.append(*planned);
        }
    }

    if (plannedMoves.isEmpty()) {
        return false;
    }

    // Remove higher rows first: a removal only shifts later rows in the same
    // parent, so the earlier planned indexes stay valid. Cards are added after
    // every removal, so an insertion never shifts a pending source row either.
    std::sort(plannedMoves.begin(), plannedMoves.end(), [](const PlannedCardMove &left, const PlannedCardMove &right) {
        return left.index.row() > right.index.row();
    });

    int totalCopies = 0;
    for (const PlannedCardMove &move : plannedMoves) {
        totalCopies += move.copies;
    }

    QString reason;
    if (plannedMoves.size() == 1) {
        const PlannedCardMove &move = plannedMoves.first();
        reason = tr("Moved %1 × \"%2\" (%3) to %4")
                     .arg(move.copies)
                     .arg(move.cardName)
                     .arg(move.printing.providerId)
                     .arg(InnerDecklistNode::visibleNameFromName(targetZoneName));
    } else {
        reason =
            tr("Moved %n card(s) to %1", "", totalCopies).arg(InnerDecklistNode::visibleNameFromName(targetZoneName));
    }

    const DeckListMemento memento = deckList->createMemento(reason);

    for (const PlannedCardMove &move : plannedMoves) {
        if (!deckListModel->removeRow(move.index.row(), move.index.parent())) {
            // Restore the pre-move state so a failed batch never leaves a
            // partial edit that was not recorded in history.
            deckList->restoreMemento(memento);
            deckListModel->rebuildTree();
            emit deckListModel->layoutChanged();
            emit deckReplaced();
            return false;
        }
    }

    for (const PlannedCardMove &move : plannedMoves) {
        if (ExactCard card = CardDatabaseManager::query()->getCard({move.cardName, move.printing.providerId})) {
            for (int i = 0; i < move.copies; ++i) {
                deckListModel->addCard(card, targetZoneName);
            }
        } else {
            for (int i = 0; i < move.copies; ++i) {
                deckListModel->addPreferredPrintingCard(move.cardName, targetZoneName, true);
            }
        }
    }

    historyManager->save(memento);
    doCardModified();
    return true;
}

bool DeckStateManager::createCustomZone(const QString &boardZoneName, const QString &zoneName)
{
    const QString trimmedZoneName = zoneName.trimmed();
    if (trimmedZoneName.isEmpty()) {
        return false;
    }

    QString reason =
        tr("Created zone \"%1\" in %2").arg(trimmedZoneName, InnerDecklistNode::visibleNameFromName(boardZoneName));

    return modifyTree(reason, [&boardZoneName, &trimmedZoneName](DecklistNodeTree *tree) {
        return tree->addCustomZone(boardZoneName, trimmedZoneName) != nullptr;
    });
}

bool DeckStateManager::renameCustomZone(const QString &oldZoneName, const QString &newZoneName)
{
    const QString trimmedNewZoneName = newZoneName.trimmed();
    if (trimmedNewZoneName.isEmpty() || oldZoneName == trimmedNewZoneName) {
        return false;
    }

    QString reason = tr("Renamed zone \"%1\" to \"%2\"").arg(oldZoneName, trimmedNewZoneName);

    return modifyTree(reason, [&oldZoneName, &trimmedNewZoneName](DecklistNodeTree *tree) {
        return tree->renameCustomZone(oldZoneName, trimmedNewZoneName);
    });
}

bool DeckStateManager::moveCustomZone(const QString &zoneName, const QString &newBoardZoneName)
{
    const auto *tree = deckList->getTree();

    // Locate the zone through the tree's own lookup, which walks every top-level
    // zone (not just the standard boards) and covers the same-board no-op below.
    const auto *zone = tree->findCustomZoneByName(zoneName);
    if (!zone) {
        return false;
    }

    // Same-board moves are no-ops and must not pollute the history.
    const QString currentBoardName = zone->getParent() ? zone->getParent()->getName() : QString();
    if (currentBoardName == newBoardZoneName) {
        return true;
    }

    // Zone names are deck-unique among zones created through this manager, so a
    // same-named zone on the target board can only come from an imported deck.
    // Refuse the move instead of silently stacking same-named zones.
    for (const auto *targetZone : tree->getCustomZones(newBoardZoneName)) {
        if (targetZone->getName() == zoneName) {
            return false;
        }
    }

    QString reason =
        tr("Moved zone \"%1\" to %2").arg(zoneName, InnerDecklistNode::visibleNameFromName(newBoardZoneName));

    return modifyTree(reason, [&zoneName, &newBoardZoneName](DecklistNodeTree *tree) {
        return tree->moveCustomZone(zoneName, newBoardZoneName);
    });
}

bool DeckStateManager::removeCustomZone(const QString &zoneName)
{
    QString reason = tr("Deleted zone \"%1\"").arg(zoneName);

    return modifyTree(reason, [&zoneName](DecklistNodeTree *tree) { return tree->removeCustomZone(zoneName); });
}

QString DeckStateManager::validateNewZoneName(const QString &zoneName) const
{
    if (zoneName.trimmed().isEmpty()) {
        return tr("Enter a zone name.");
    }

    const QString trimmedZoneName = zoneName.trimmed();

    // The standard zone names are reserved even before they exist.
    if (trimmedZoneName == DECK_ZONE_MAIN || trimmedZoneName == DECK_ZONE_SIDE ||
        trimmedZoneName == DECK_ZONE_MAYBEBOARD || trimmedZoneName == DECK_ZONE_TOKENS) {
        return tr("This name is reserved.");
    }

    const auto *tree = deckList->getTree();

    // Reuse the tree's own uniqueness contract: any top-level zone and any
    // custom zone on *every* board claims the name (hasZoneName also reserves
    // the standard board names, which we already rejected with a dedicated
    // message above). Scanning only the standard boards here would miss a
    // custom zone an imported deck carries under `tokens`.
    if (tree->hasZoneName(trimmedZoneName)) {
        return tr("A zone with this name already exists.");
    }

    return {};
}

bool DeckStateManager::offsetCountAtIndex(const QModelIndex &idx, int offset)
{
    if (!idx.isValid()) {
        return false;
    }

    QString cardName = idx.siblingAtColumn(DeckListModelColumns::CARD_NAME).data(Qt::EditRole).toString();
    QString providerId = idx.siblingAtColumn(DeckListModelColumns::CARD_PROVIDER_ID).data(Qt::DisplayRole).toString();

    QString reason = tr("%1 1 × \"%2\" (%3)") //
                         .arg(offset > 0 ? tr("Added") : tr("Removed"))
                         .arg(cardName)
                         .arg(providerId);

    return modifyDeck(reason, [&idx, &offset](auto model) { return model->offsetCountAtIndex(idx, offset); });
}

void DeckStateManager::undo(int steps)
{
    if (!historyManager->canUndo()) {
        return;
    }

    for (int i = 0; i < steps; i++) {
        if (!historyManager->canUndo()) {
            continue;
        }
        historyManager->undo(deckList.get());
    }

    deckListModel->rebuildTree();

    emit deckListModel->layoutChanged();
    emit deckReplaced();
}

void DeckStateManager::redo(int steps)
{
    if (!historyManager->canRedo()) {
        return;
    }

    for (int i = 0; i < steps; i++) {
        if (!historyManager->canRedo()) {
            continue;
        }
        historyManager->redo(deckList.get());
    }

    deckListModel->rebuildTree();

    emit deckListModel->layoutChanged();
    emit deckReplaced();
}

void DeckStateManager::requestHistorySave(const QString &reason)
{
    historyManager->save(deckList->createMemento(reason));
}

bool DeckStateManager::modifyTree(const QString &reason, const std::function<bool(DecklistNodeTree *)> &operation)
{
    DeckListMemento memento = deckList->createMemento(reason);
    bool success = operation(deckList->getTree());

    if (success) {
        historyManager->save(memento);
        deckListModel->rebuildTree();
        deckList->refreshDeckHash();
        emit deckListModel->deckHashChanged();
        // removeCustomZone can drop whole card sets the model never notified
        // about (rebuildTree emits no cardNodesChanged), so tell the consumers.
        emit deckListModel->cardNodesChanged();
        doCardModified();
    }

    return success;
}

/**
 * @brief Handles updating state and emitting signals whenever the cards are modified
 */
void DeckStateManager::doCardModified()
{
    setModified(true);
    emit cardModified();
    emit deckModified();
}

/**
 * @brief Handles updating state and emitting signals whenever the metadata is modified
 */
void DeckStateManager::doMetadataModified()
{
    setModified(true);
    emit metadataModified();
    emit deckModified();
}
