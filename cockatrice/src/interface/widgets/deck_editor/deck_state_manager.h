#ifndef COCKATRICE_DECK_STATE_MANAGER_H
#define COCKATRICE_DECK_STATE_MANAGER_H

#include "deck_list_model.h"

#include <QModelIndex>
#include <QObject>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <functional>
#include <libcockatrice/deck_list/deck_list.h>
#include <libcockatrice/deck_list/loaded_deck.h>
#include <qtmetamacros.h>

class DeckListHistoryManager;
class DeckListModel;
class DecklistNodeTree;
class ExactCard;
struct CardRef;
struct PlaymatInfo;

/**
 * @brief This class centralizes the management of the state of the deck in the deck editor tab.
 * It is responsible for owning and managing the DeckListModel, underlying DeckList, load info, and edit history.
 *
 * Although this class provides getters for the underlying DeckListModel, you should generally refrain from directly
 * modifying the returned model. Outside modifications to the deck state should be done through @link
 * DeckStateManager::modifyDeck and the metadata setters.
 * Those methods ensure that the history is recorded and correct signals are emitted.
 */
class DeckStateManager : public QObject
{
    Q_OBJECT

    LoadedDeck::LoadInfo lastLoadInfo;
    QSharedPointer<DeckList> deckList;
    DeckListModel *deckListModel;
    DeckListHistoryManager *historyManager;

    bool modified = false;

public:
    explicit DeckStateManager(QObject *parent = nullptr);

    /**
     * Gets the underlying HistoryManager.
     * @return The DeckListHistoryManager instance
     */
    DeckListHistoryManager *getHistoryManager() const
    {
        return historyManager;
    }

    /**
     * @brief Gets the underlying DeckListModel.
     * You should generally refrain modifying the returned model directly.
     * However, it's fine (and intended) to perform queries on the returned model.
     * @return The DeckListModel instance
     */
    DeckListModel *getModel() const
    {
        return deckListModel;
    }

    /**
     * @brief Gets a view of the current deck.
     */
    const DeckList &getDeckList() const;

    /**
     * @brief Gets the underlying DeckList.
     */
    QSharedPointer<DeckList> getDeckListShared() const
    {
        return deckList;
    }

    /**
     * @brief Creates a LoadedDeck containing the contents of the current deck and the current LoadInfo.
     *
     * @return A new LoadedDeck instance.
     */
    LoadedDeck toLoadedDeck() const;

    /**
     * @brief Gets a view of the metadata in the DeckList
     */
    DeckList::Metadata const &getMetadata() const;

    /**
     * @brief Gets the deck's simplified name.
     */
    QString getSimpleDeckName() const;

    /**
     * @brief Gets the deck hash.
     */
    QString getDeckHash() const;

    /**
     * @brief Checks if the deck has been modified since it was last saved
     */
    bool isModified() const;

    /**
     * @brief Sets the new isModified state, emitting a signal if the state changed.
     * This class will automatically update its isModified state, but you may need to set it manually to handle, for
     * example, saving.
     * @param state The state
     */
    void setModified(bool state);

    /**
     * @brief Checks if the deck state is as if it was a new deck
     */
    bool isBlankNewDeck() const;

    /**
     * @brief Overwrites the current deck with a new deck, resetting all history
     * @param deck The new deck.
     */
    void replaceDeck(const LoadedDeck &deck);

    /**
     * @brief Resets the deck to a blank new deck, resetting all history.
     */
    void clearDeck();

    /**
     * @brief Sets the lastLoadInfo.
     * @param loadInfo The lastLoadInfo
     */
    void setLastLoadInfo(const LoadedDeck::LoadInfo &loadInfo)
    {
        lastLoadInfo = loadInfo;
    }

    /**
     * @brief Modifies the cards in the deck, in a wrapped operation that is saved to the history.
     *
     * The operation is a function that accepts a DeckListModel that it operates upon, and returns a bool.
     *
     * This method will pass the underlying DeckListModel into the operation function. The function can call methods on
     * the model to modify the deck.
     * The function should return a bool to indicate success/failure.
     *
     * If the operation returns true, the state of the deck before the operation is ran is saved to the history, and the
     * isModified state is updated.
     * If the operation returns false, the history and isModified state is not updated.
     *
     * Note that even if the operation fails, any modifications to the model will already have been made.
     * It's recommended for the operation to always return true if any modification has already been made to the model,
     * as not doing that may cause the state to become desynced.
     *
     * @param reason The reason to display in the history
     * @param operation The modification operation.
     * @return The bool returned from the operation
     */
    bool modifyDeck(const QString &reason, const std::function<bool(DeckListModel *)> &operation);

    /**
     * @brief Modifies the cards in the deck, in a wrapped operation that is saved to the history.
     *
     * The operation is a function that accepts a DeckListModel that it operates upon, and returns a QModelIndex.
     * If the index is invalid, then the operation is considered to be a failure.
     *
     * See the other @link DeckStateManager::modifyDeck for more info about the behavior of this method.
     *
     * @param reason The reason to display in the history
     * @param operation The modification operation.
     * @return The QModelIndex returned from the operation
     */
    QModelIndex modifyDeck(const QString &reason, const std::function<QModelIndex(DeckListModel *)> &operation);

    /**
     * @name Metadata setters
     * @brief These methods set the metadata. Will no-op if the new value is the same as the current value.
     * Saves the operation to history if successful.
     */
    ///@{
    void setName(const QString &name);
    void setComments(const QString &comments);
    void setBannerCard(const CardRef &bannerCard);
    void setPlaymat(const PlaymatInfo &playmat);
    void setTags(const QStringList &tags);
    void setFormat(const QString &format);
    ///@}

    /**
     * @brief Adds the given card to the given zone. Tokens always go to DECK_ZONE_TOKENS, ignoring the given zone.
     * Saves the operation to history if successful.
     *
     * @param card The card to add
     * @param zoneName The zone to add the card to if the card is not a token
     * @return The index of the added card
     */
    QModelIndex addCard(const ExactCard &card, const QString &zoneName);

    /**
     * @brief Removes 1 copy of the given card from the given zone.
     * If the card is a token and is not in the given zone, then it is removed from DECK_ZONE_TOKENS instead.
     * Saves the operation to history if successful.
     *
     * @param card The card to remove
     * @param zoneName The zone to remove the card from
     * @return The index of the removed card. Will be invalid if the last copy was removed.
     */
    QModelIndex decrementCard(const ExactCard &card, const QString &zoneName);

    /**
     * @brief Swaps one copy of the card at the given index between the maindeck and sideboard.
     * No-ops if index is invalid or not a card node.
     * Saves the operation to history if successful.
     *
     * @param idx The model index
     * @return Whether the operation was successfully performed
     */
    bool swapCardAtIndex(const QModelIndex &idx);

    /**
     * @brief Removes all copies of the card at the given index.
     * No-ops if index is invalid or not a card node.
     * Saves the operation to history if successful.
     *
     * @param idx The model index
     * @return Whether the operation was successfully performed
     */
    bool removeCardAtIndex(const QModelIndex &idx);

    /**
     * @brief Increments the number of copies of the card at the given index by 1.
     * No-ops if index is invalid or not a card node.
     * Saves the operation to history if successful.
     *
     * @param idx The model index
     * @return Whether the operation was successfully performed
     */
    bool incrementCountAtIndex(const QModelIndex &idx);

    /**
     * @brief Decrements the number of copies of the card at the given index by 1.
     * No-ops if index is invalid or not a card node.
     * Saves the operation to history if successful.
     *
     * @param idx The model index
     * @return Whether the operation was successfully performed
     */
    bool decrementCountAtIndex(const QModelIndex &idx);

    /**
     * @brief Moves all copies of the card at the given index to the given zone.
     * No-ops if the index is invalid, not a card node, the card is a token, or the
     * card is already in the target zone.
     * Saves the operation to history if successful.
     *
     * @param idx The model index of the card to move
     * @param targetZoneName The zone to move the card to (board zone or custom zone name)
     * @return Whether the operation was successfully performed
     */
    bool moveCardToZone(const QModelIndex &idx, const QString &targetZoneName);

    /**
     * @brief Checks whether at least one of the given indexes can be moved to the target zone.
     * Mirrors the validation used by moveCardsToZone without modifying the deck.
     *
     * @param indices The model indexes to check
     * @param targetZoneName The zone the cards would be moved to
     * @return Whether any index holds a card that can be moved there
     */
    [[nodiscard]] bool canMoveCardsToZone(const QModelIndexList &indices, const QString &targetZoneName) const;

    /**
     * @brief Moves all copies of every movable card in the given indexes to the target zone.
     * Invalid indexes, non-card rows, tokens, and cards already in the target zone are
     * skipped. The whole operation is saved to history as a single step.
     *
     * @param indices The model indexes of the cards to move
     * @param targetZoneName The zone to move the cards to (board zone or custom zone name)
     * @return Whether at least one card was moved
     */
    bool moveCardsToZone(const QModelIndexList &indices, const QString &targetZoneName);

    /**
     * @brief Creates a new custom zone nested under a board zone.
     * Saves the operation to history if successful.
     *
     * @param boardZoneName The board zone to nest the custom zone under
     * @param zoneName The name of the new custom zone. Gets trimmed and must be
     *        unique across the deck.
     * @return Whether the zone was created
     */
    bool createCustomZone(const QString &boardZoneName, const QString &zoneName);

    /**
     * @brief Renames a custom zone.
     * Saves the operation to history if successful.
     *
     * @param oldZoneName The current name of the custom zone
     * @param newZoneName The new name. Gets trimmed and must be unique across the deck.
     * @return Whether the rename succeeded
     */
    bool renameCustomZone(const QString &oldZoneName, const QString &newZoneName);

    /**
     * @brief Moves a custom zone (and its cards) to a different board zone.
     * Same-board moves succeed without creating a history entry.
     * Saves the operation to history if successful.
     *
     * @param zoneName The custom zone to move
     * @param newBoardZoneName The board zone to move the custom zone under
     * @return Whether the move succeeded
     */
    bool moveCustomZone(const QString &zoneName, const QString &newBoardZoneName);

    /**
     * @brief Removes a custom zone and all its cards.
     * Saves the operation to history if successful.
     *
     * @param zoneName The custom zone to remove
     * @return Whether the zone was removed
     */
    bool removeCustomZone(const QString &zoneName);

    /**
     * @brief Checks whether a candidate name is usable for a new custom zone.
     *
     * @param zoneName The candidate name
     * @return An empty string when the name is usable, otherwise a user-facing
     *         error message describing the problem
     */
    [[nodiscard]] QString validateNewZoneName(const QString &zoneName) const;

    /**
     * Undoes n steps of the history, setting the decklist state and updating the current step in the historyManager.
     * @param steps Number of steps to undo.
     */
    void undo(int steps = 1);

    /**
     * Redoes n steps of the history, setting the decklist state and updating the current step in the historyManager.
     * @param steps Number of steps to redo.
     */
    void redo(int steps = 1);

public slots:
    /**
     * Saves the current decklist state to history.
     * @param reason The reason that is shown in the history.
     */
    void requestHistorySave(const QString &reason);

private:
    bool offsetCountAtIndex(const QModelIndex &idx, int offset);
    bool modifyTree(const QString &reason, const std::function<bool(DecklistNodeTree *)> &operation);
    void doCardModified();
    void doMetadataModified();

signals:
    /**
     * A modification has been made to the cards in the deck
     */
    void cardModified();

    /**
     * A card that wasn't previously in the deck was added to the deck, or the last copy of a card was removed from the
     * deck.
     */
    void uniqueCardsChanged();

    /**
     * A modification has been made to the metadata in the deck
     */
    void metadataModified();

    /**
     * A modification has been made to the cards or metadata in the deck
     */
    void deckModified();

    /**
     * The history has been greatly changed and needs to be reloaded.
     */
    void historyChanged();

    /**
     * The deck has been completely changed.
     */
    void deckReplaced();

    /**
     * The isModified state of the deck has changed
     * @param isModified the new state
     */
    void isModifiedChanged(bool isModified);

    /**
     * The selected card on any views connected to this deck should be changed to this index.
     * @param index The model index
     * @param preserveWidgetFocus Whether to keep the widget focus unchanged
     */
    void focusIndexChanged(QModelIndex index, bool preserveWidgetFocus);
};

#endif // COCKATRICE_DECK_STATE_MANAGER_H