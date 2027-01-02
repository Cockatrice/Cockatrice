#ifndef COCKATRICE_TESTS_COMMANDER_SPELLBOOK_TEST_DATA_H
#define COCKATRICE_TESTS_COMMANDER_SPELLBOOK_TEST_DATA_H

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace CommanderSpellbookTestData
{
/**
 * @brief A complete estimate-bracket response covering the 7.7.3 field shape.
 */
inline QJsonObject fullEstimateResponse()
{
    static const QByteArray json = R"json(
    {
      "bracketTag": "R",
      "cards": [
        {
          "card": {
            "id": 123,
            "name": "Ancient Tomb",
            "oracleId": "oracle-123",
            "spoiler": false,
            "faces": 1,
            "typeLine": "Land",
            "imageUriFrontPng": "https://img/ancient-tomb.png",
            "imageUriFrontLarge": "https://img/ancient-tomb-large.jpg",
            "imageUriFrontNormal": "https://img/ancient-tomb-normal.jpg",
            "imageUriFrontSmall": "https://img/ancient-tomb-small.jpg",
            "imageUriFrontArtCrop": "https://img/ancient-tomb-art.png",
            "layoutRotationFront": null,
            "imageUriBackPng": null,
            "imageUriBackLarge": null,
            "imageUriBackNormal": null,
            "imageUriBackSmall": null,
            "imageUriBackArtCrop": null
          },
          "quantity": 1,
          "banned": false,
          "gameChanger": true,
          "massLandDenial": false,
          "extraTurn": false
        },
        {
          "card": {
            "id": 124,
            "name": "Gaea's Cradle",
            "typeLine": "Land"
          },
          "quantity": 2,
          "banned": false,
          "gameChanger": false,
          "massLandDenial": true,
          "extraTurn": false
        }
      ],
      "combos": [
        {
          "combo": {
            "id": "variant-1",
            "status": "OK",
            "identity": "WUBRG",
            "spoiler": true,
            "bracketTag": "R",
            "variantCount": 12,
            "uses": [
              {
                "card": {
                  "id": 201,
                  "name": "Thassa's Oracle",
                  "typeLine": "Creature"
                },
                "zoneLocations": ["B", "H"],
                "quantity": 1,
                "mustBeCommander": false,
                "usedFace": 1,
                "battlefieldCardState": "untapped",
                "exileCardState": null,
                "libraryCardState": null,
                "graveyardCardState": null
              },
              {
                "card": {
                  "id": 202,
                  "name": "Demonic Consultation",
                  "typeLine": "Instant"
                },
                "zoneLocations": ["H"],
                "quantity": 1,
                "mustBeCommander": true,
                "usedFace": null,
                "battlefieldCardState": null,
                "exileCardState": null,
                "libraryCardState": null,
                "graveyardCardState": null
              }
            ],
            "requires": [
              {
                "template": {
                  "id": 42,
                  "name": "A card that exiles your library",
                  "scryfallQuery": "o:\"exile your library\"",
                  "scryfallApi": "https://api.scryfall.com/cards/search?q=exile"
                },
                "zoneLocations": ["H"],
                "quantity": 2,
                "mustBeCommander": true,
                "battlefieldCardState": null,
                "exileCardState": null,
                "libraryCardState": null,
                "graveyardCardState": null
              }
            ],
            "produces": [
              {
                "feature": {
                  "id": 7,
                  "name": "Win the game",
                  "uncountable": false,
                  "status": "S"
                },
                "quantity": 1
              },
              {
                "feature": {
                  "id": 8,
                  "name": "Infinite mana",
                  "uncountable": true,
                  "status": "C"
                },
                "quantity": 3
              }
            ],
            "of": [{"id": 11}],
            "includes": [{"id": 12}, {"id": 13}],
            "manaNeeded": "{U}{U}",
            "manaValueNeeded": 2,
            "easyPrerequisites": "Cast Demonic Consultation.",
            "notablePrerequisites": "Your commander must be on the battlefield.",
            "description": "Exile your library then win the game.",
            "notes": "Requires an empty library.",
            "popularity": 4321,
            "salt": 0.37,
            "saltVoteCount": 87,
            "legalities": {"commander": true, "vintage": false},
            "prices": {"tcgplayer": "12.34"}
          },
          "relevant": true,
          "borderlineRelevant": false,
          "arguablyTwoCard": true,
          "definitelyTwoCard": false,
          "speed": 4,
          "massLandDenial": false,
          "extraTurn": false,
          "lock": false,
          "skipTurns": false,
          "controlAllOpponents": false,
          "controlSomeOpponents": false
        }
      ]
    }
    )json";
    return QJsonDocument::fromJson(json).object();
}

/**
 * @brief An EXAMPLE status variant whose nullable fields are null in the response.
 */
inline QJsonObject exampleVariantResponse()
{
    static const QByteArray json = R"json(
    {
      "bracketTag": "E",
      "cards": [],
      "combos": [
        {
          "combo": {
            "id": "variant-example",
            "status": "E",
            "identity": "",
            "spoiler": false,
            "bracketTag": "E",
            "variantCount": 0,
            "uses": [
              {
                "card": {"id": 1, "name": "Some Card"},
                "zoneLocations": [],
                "quantity": 1,
                "mustBeCommander": false,
                "usedFace": null,
                "battlefieldCardState": null,
                "exileCardState": null,
                "libraryCardState": null,
                "graveyardCardState": null
              }
            ],
            "requires": [],
            "produces": [],
            "of": [],
            "includes": [],
            "manaNeeded": null,
            "manaValueNeeded": null,
            "easyPrerequisites": null,
            "notablePrerequisites": null,
            "description": null,
            "notes": null,
            "popularity": null,
            "salt": null,
            "saltVoteCount": 0,
            "legalities": {},
            "prices": {}
          },
          "relevant": false,
          "borderlineRelevant": false,
          "arguablyTwoCard": false,
          "definitelyTwoCard": false,
          "speed": 1,
          "massLandDenial": false,
          "extraTurn": false,
          "lock": false,
          "skipTurns": false,
          "controlAllOpponents": false,
          "controlSomeOpponents": false
        }
      ]
    }
    )json";
    return QJsonDocument::fromJson(json).object();
}
} // namespace CommanderSpellbookTestData

#endif // COCKATRICE_TESTS_COMMANDER_SPELLBOOK_TEST_DATA_H
