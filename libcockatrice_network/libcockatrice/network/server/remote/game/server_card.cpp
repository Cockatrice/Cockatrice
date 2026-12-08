/***************************************************************************
 *   Copyright (C) 2008 by Max-Wilhelm Bruker   *
 *   brukie@laptop   *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/
#include "server_card.h"

#include "game/server_abstract_player.h"
#include "libcockatrice/protocol/pb/card_attributes.pb.h"
#include "libcockatrice/card/combat_stats.h"
#include "libcockatrice/protocol/pb/serverinfo_cardcounter.pb.h"
#include "libcockatrice/utility/card_ref.h"
#include "server_cardzone.h"

#include <QMapIterator>
#include <QSharedPointer>
#include <QVariant>
#include <QtGlobal>
#include <libcockatrice/protocol/pb/event_set_card_attr.pb.h>
#include <libcockatrice/protocol/pb/event_set_card_counter.pb.h>
#include <libcockatrice/protocol/pb/serverinfo_card.pb.h>
#include <libcockatrice/utility/clamped_arithmetic.h>
#include <libcockatrice/utility/counter_limits.h>
#include <string>

Server_Card::Server_Card(const CardRef &cardRef, int _id, int _coord_x, int _coord_y, Server_CardZone *_zone)
    : zone(_zone), id(_id), coord_x(_coord_x), coord_y(_coord_y), cardRef(cardRef), tapped(false), attacking(false),
      facedown(false), destroyOnZoneChange(false), doesntUntap(false), parentCard(0), stashedCard(nullptr)
{
}

Server_Card::~Server_Card()
{
    // setParentCard(0) leads to the item being removed from our list, so we can't iterate properly
    while (!attachedCards.isEmpty()) {
        attachedCards.first()->setParentCard(0);
    }

    if (parentCard) {
        parentCard->removeAttachedCard(this);
    }

    if (stashedCard) {
        stashedCard->deleteLater();
        stashedCard = nullptr;
    }
}

void Server_Card::resetState(bool keepAnnotations)
{
    counters.clear();
    setTapped(false);
    setAttacking(false);
    setPT(QString());
    if (!keepAnnotations) {
        setAnnotation(QString());
    }
    setDoesntUntap(false);
}

QString Server_Card::setAttribute(CardAttribute attribute, const QString &avalue, bool allCards)
{
    if (attribute == AttrTapped && avalue != "1" && allCards && doesntUntap) {
        return QVariant(tapped).toString();
    }

    return setAttribute(attribute, avalue);
}

QString Server_Card::setAttribute(CardAttribute attribute, const QString &avalue, Event_SetCardAttr *event)
{
    if (event) {
        event->set_attribute(attribute);
    }

    switch (attribute) {
        case AttrTapped: {
            setTapped(avalue == "1");
            break;
        }
        case AttrAttacking:
            setAttacking(avalue == "1");
            break;
        case AttrFaceDown:
            setFaceDown(avalue == "1");
            break;
        case AttrColor:
            setColor(avalue);
            break;
        case AttrPT:
            setPT(avalue);
            if (event) {
                event->set_attr_value(getPT().toStdString());
            }
            return getPT();
        case AttrDamage: {
            const qsizetype separator = avalue.indexOf(QLatin1Char('|'));
            const QString amountText = separator < 0 ? avalue : avalue.left(separator);
            bool amountOk = false;
            const int amount = amountText.toInt(&amountOk);
            bool statsOk = false;
            const QString baseline = separator < 0 ? QString() : avalue.mid(separator + 1);
            const QString currentStats = getPT().isEmpty() ? baseline : getPT();
            const QString damaged = CombatStats::damaged(currentStats, amount, &statsOk);
            if (!amountOk || amount == 0 || !statsOk) {
                return QString();
            }
            setPT(damaged);
            if (event) {
                event->set_attribute(AttrPT);
                event->set_attr_value(getPT().toStdString());
            }
            return getPT();
        }
        case AttrAnnotation:
            setAnnotation(avalue);
            break;
        case AttrDoesntUntap:
            setDoesntUntap(avalue == "1");
            break;
    }
    if (event) {
        event->set_attr_value(avalue.toStdString());
    }
    return avalue;
}

bool Server_Card::setCounter(int _id, int value, Event_SetCardCounter *event)
{
    // Clamp to valid card counter range [0, MAX_COUNTER_VALUE]
    value = qBound(0, value, MAX_COUNTER_VALUE);

    const int oldValue = counters.value(_id, 0);
    if (value == oldValue) {
        return false;
    }

    if (value) {
        counters.insert(_id, value);
    } else {
        counters.remove(_id);
    }

    if (event) {
        event->set_counter_id(_id);
        event->set_counter_value(value);
    }

    return true;
}

bool Server_Card::incrementCounter(int counterId, int delta, Event_SetCardCounter *event)
{
    const int oldValue = counters.value(counterId, 0);
    // Clamp to [0, MAX_COUNTER_VALUE] for card counters
    const int newValue = addClamped(oldValue, delta, 0, MAX_COUNTER_VALUE);

    if (newValue == oldValue) {
        return false;
    }

    if (newValue) {
        counters.insert(counterId, newValue);
    } else {
        counters.remove(counterId);
    }

    if (event) {
        event->set_counter_id(counterId);
        event->set_counter_value(newValue);
    }

    return true;
}

void Server_Card::setParentCard(Server_Card *_parentCard)
{
    if (parentCard) {
        parentCard->removeAttachedCard(this);
    }
    parentCard = _parentCard;
    if (parentCard) {
        parentCard->addAttachedCard(this);
    }
}

void Server_Card::getInfo(ServerInfo_Card *info)
{
    QString displayedName = facedown ? QString() : cardRef.name;

    info->set_id(id);
    info->set_provider_id(cardRef.providerId.toStdString());
    info->set_name(displayedName.toStdString());
    info->set_x(coord_x);
    info->set_y(coord_y);
    if (facedown) {
        info->set_face_down(true);
    }
    info->set_tapped(tapped);
    if (attacking) {
        info->set_attacking(true);
    }
    if (!color.isEmpty()) {
        info->set_color(color.toStdString());
    }
    if (!ptString.isEmpty()) {
        info->set_pt(ptString.toStdString());
    }
    if (!annotation.isEmpty()) {
        info->set_annotation(annotation.toStdString());
    }
    if (destroyOnZoneChange) {
        info->set_destroy_on_zone_change(true);
    }
    if (doesntUntap) {
        info->set_doesnt_untap(true);
    }

    QMapIterator<int, int> cardCounterIterator(counters);
    while (cardCounterIterator.hasNext()) {
        cardCounterIterator.next();
        ServerInfo_CardCounter *counterInfo = info->add_counter_list();
        counterInfo->set_id(cardCounterIterator.key());
        counterInfo->set_value(cardCounterIterator.value());
    }

    if (parentCard) {
        info->set_attach_player_id(parentCard->getZone()->getPlayer()->getPlayerId());
        info->set_attach_zone(parentCard->getZone()->getName().toStdString());
        info->set_attach_card_id(parentCard->getId());
    }
}
