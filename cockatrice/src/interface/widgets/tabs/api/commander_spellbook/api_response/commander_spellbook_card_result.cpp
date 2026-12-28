#include "commander_spellbook_card_result.h"

#include <QJsonValue>

CommanderSpellbookCardResult CommanderSpellbookCardResult::fromJson(const QJsonObject &json)
{
    QString id;
    const QJsonValue idValue = json.value("id");
    if (idValue.isString()) {
        id = idValue.toString();
    } else if (idValue.isDouble()) {
        id = QString::number(idValue.toInteger());
    }

    return CommanderSpellbookCardResult{
        .id = id,
        .name = json.value("name").toString(),
        .oracleId = json.value("oracleId").toString(),
        .spoiler = json.value("spoiler").toBool(),
        .typeLine = json.value("typeLine").toString(),
        .imageUriFrontPng = json.value("imageUriFrontPng").toString(),
        .imageUriFrontLarge = json.value("imageUriFrontLarge").toString(),
        .imageUriFrontNormal = json.value("imageUriFrontNormal").toString(),
        .imageUriFrontSmall = json.value("imageUriFrontSmall").toString(),
        .imageUriFrontArtCrop = json.value("imageUriFrontArtCrop").toString(),
        .imageUriBackPng = json.value("imageUriBackPng").toString(),
        .imageUriBackLarge = json.value("imageUriBackLarge").toString(),
        .imageUriBackNormal = json.value("imageUriBackNormal").toString(),
        .imageUriBackSmall = json.value("imageUriBackSmall").toString(),
        .imageUriBackArtCrop = json.value("imageUriBackArtCrop").toString(),
    };
}
