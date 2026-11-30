#ifndef COCKATRICE_ARCHIDEKT_API_RESPONSE_DECK_H
#define COCKATRICE_ARCHIDEKT_API_RESPONSE_DECK_H

#include "../card/archidekt_api_response_card_entry.h"
#include "../deck_listings/archidekt_api_response_deck_owner.h"
#include "archidekt_api_response_deck_category.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

class ArchidektApiResponseDeck
{
public:
    // Constructor
    ArchidektApiResponseDeck() = default;

    // Parse deck-related data from JSON
    void fromJson(const QJsonObject &json);

    // Debug method for logging
    void debugPrint() const;

    QList<ArchidektApiResponseCardEntry> getCards() const
    {
        return cards;
    }

    QList<ArchidektApiResponseDeckCategory> getCategories() const
    {
        return categories;
    }

    QString getDeckName() const
    {
        return name;
    }

    int getDeckFormat() const
    {
        return deckFormat;
    }

private:
    int id;
    QString name;
    int size;
    QString updatedAt;
    QString createdAt;
    int deckFormat;
    int edhBracket;
    QString featured;
    QString customFeatured;
    int viewCount;
    bool privateDeck;
    bool unlisted;
    bool theoryCrafted;
    int points;
    int userInput;
    ArchidektApiResponseDeckOwner owner;
    int commentRoot;
    QString editors;
    int parentFolderId;
    bool bookmarked;
    QList<ArchidektApiResponseDeckCategory> categories;
    QStringList deckTags;
    QString playgroupDeckUrl;
    QString cardPackage;
    QList<ArchidektApiResponseCardEntry> cards;
    QStringList customCards;
};

#endif // COCKATRICE_ARCHIDEKT_API_RESPONSE_DECK_H
