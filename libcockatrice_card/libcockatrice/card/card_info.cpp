#include "card_info.h"

#include "game_specific_terms.h"
#include "essence_types.h"
#include "libcockatrice/card/lazy_properties_hash.h"
#include "printing/printing_info.h"
#include "relation/card_relation.h"
#include "set/card_set.h"

#include <QDebug>
#include <QHashIterator>
#include <QRegularExpression>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <utility>

using CardInfoPtr = QSharedPointer<CardInfo>;

const QHash<QString, QString> &CardInfo::getPropertiesHash() const
{
    return properties.getProperties();
}

void CardInfo::notifyChanged()
{
    const CardInfoPtr self = sharedFromThis();
    Q_ASSERT_X(self, "CardInfo::notifyChanged", "every CardInfo is owned by a QSharedPointer");
    if (!self) {
        qCWarning(CardInfoLog) << "notifyChanged() on an unowned CardInfo" << name << "- observers stay stale";
        return;
    }

    emit cardInfoChanged(self);
}

void CardInfo::setProperty(const QString &_name, const QString &_value)
{
    bool changed = properties.insert(_name, _value);
    if (!changed) {
        return;
    }

    notifyChanged();
}

CardInfo::CardInfo(const QString &_name,
                   const QString &_text,
                   bool _isToken,
                   const QHash<QString, QString> &_properties,
                   const QList<CardRelation *> &_relatedCards,
                   const QList<CardRelation *> &_reverseRelatedCards,
                   SetToPrintingsMap _sets,
                   const UiAttributes _uiAttributes,
                   QMap<QString, QString> _localizedNames,
                   QMap<QString, QString> _localizedTexts)
    : name(_name), text(_text), isToken(_isToken), localizedNames(std::move(_localizedNames)),
      localizedTexts(std::move(_localizedTexts)), properties(LazyPropertiesHash(_properties)),
      relatedCards(_relatedCards), reverseRelatedCards(_reverseRelatedCards), setsToPrintings(std::move(_sets)),
      uiAttributes(_uiAttributes)
{
    simpleName = CardInfo::simplifyName(name);

    refreshCachedSets();
}

CardInfo::CardInfo(const QString &_name,
                   const QString &_text,
                   bool _isToken,
                   const QByteArray &_propertiesBlob,
                   const QList<CardRelation *> &_relatedCards,
                   const QList<CardRelation *> &_reverseRelatedCards,
                   SetToPrintingsMap _sets,
                   const UiAttributes _uiAttributes,
                   QString _simpleName,
                   QSet<QString> _altNames,
                   QMap<QString, QString> _localizedNames,
                   QMap<QString, QString> _localizedTexts)
    : name(_name), simpleName(std::move(_simpleName)), text(_text), isToken(_isToken),
      localizedNames(std::move(_localizedNames)), localizedTexts(std::move(_localizedTexts)),
      properties(LazyPropertiesHash(_propertiesBlob)), relatedCards(_relatedCards),
      reverseRelatedCards(_reverseRelatedCards), setsToPrintings(std::move(_sets)), uiAttributes(_uiAttributes),
      altNames(std::move(_altNames))
{
    // propertiesBlob is materialized lazily on first query. The binary cache supplies simpleName
    // and altNames to skip the Unicode normalization and the printing scan; the XML parsers leave
    // them empty and get the same derived state the property-hash constructor computes.
    if (simpleName.isEmpty()) {
        simpleName = simplifyName(name);
    }
    refreshCachedSetNames();
    if (altNames.isEmpty()) {
        refreshCachedAltNames();
    }
}

CardInfoPtr CardInfo::newInstance(const QString &_name)
{
    return newInstance(_name, "", false, {}, {}, {}, {}, {});
}

CardInfoPtr CardInfo::newInstance(const QString &_name,
                                  const QString &_text,
                                  bool _isToken,
                                  const QHash<QString, QString> &_properties,
                                  const QList<CardRelation *> &_relatedCards,
                                  const QList<CardRelation *> &_reverseRelatedCards,
                                  SetToPrintingsMap _sets,
                                  const UiAttributes _uiAttributes,
                                  QMap<QString, QString> _localizedNames,
                                  QMap<QString, QString> _localizedTexts)
{
    CardInfoPtr ptr(new CardInfo(_name, _text, _isToken, _properties, _relatedCards, _reverseRelatedCards, _sets,
                                 _uiAttributes, std::move(_localizedNames), std::move(_localizedTexts)));

    for (const auto &printings : _sets) {
        for (const PrintingInfo &printing : printings) {
            printing.getSet()->append(ptr);
            break;
        }
    }

    return ptr;
}

CardInfoPtr CardInfo::newInstance(const QString &_name,
                                  const QString &_text,
                                  bool _isToken,
                                  QByteArray _propertiesBlob,
                                  const QList<CardRelation *> &_relatedCards,
                                  const QList<CardRelation *> &_reverseRelatedCards,
                                  SetToPrintingsMap _sets,
                                  const UiAttributes _uiAttributes,
                                  QString _simpleName,
                                  QSet<QString> _altNames,
                                  bool _appendToSets,
                                  QMap<QString, QString> _localizedNames,
                                  QMap<QString, QString> _localizedTexts)
{
    CardInfoPtr ptr(new CardInfo(_name, _text, _isToken, std::move(_propertiesBlob), _relatedCards,
                                 _reverseRelatedCards, _sets, _uiAttributes, std::move(_simpleName),
                                 std::move(_altNames), std::move(_localizedNames), std::move(_localizedTexts)));

    if (_appendToSets) {
        for (const auto &printings : _sets) {
            for (const PrintingInfo &printing : printings) {
                printing.getSet()->append(ptr);
                break;
            }
        }
    }

    return ptr;
}

QString CardInfo::getCorrectedName() const
{
    // remove all the characters reserved in windows file paths,
    // other oses only disallow a subset of these so it covers all
    static const QRegularExpression rmrx(R"(( // |[*<>:"\\?\x00-\x08\x10-\x1f]))");
    static const QRegularExpression spacerx(R"([/\x09-\x0f])");
    static const QString space(' ');
    QString result = name;
    // Fire // Ice, Circle of Protection: Red, "Ach! Hans, Run!", Who/What/When/Where/Why, Question Elemental?
    return result.remove(rmrx).replace(spacerx, space);
}

QString CardInfo::getLegalityProp(const QString &format) const
{
    return getProperty("format-" + format);
}

bool CardInfo::isLegalInFormat(const QString &format) const
{
    if (format.isEmpty()) {
        return true;
    }

    QString formatLegality = getLegalityProp(format);
    return formatLegality == "legal" || formatLegality == "restricted";
}

void CardInfo::addToSet(const CardSetPtr &_set, const PrintingInfo &_info)
{
    const CardInfoPtr self = sharedFromThis();
    Q_ASSERT_X(self, "CardInfo::addToSet", "every CardInfo is owned by a QSharedPointer");
    if (!self) {
        qCWarning(CardInfoLog) << "addToSet() on an unowned CardInfo" << name << "- the set will not list it";
        return;
    }

    if (!_set->contains(self)) {
        _set->append(self);
    }
    if (!setsToPrintings[_set->getShortName()].contains(_info)) {
        setsToPrintings[_set->getShortName()].append(_info);
    }

    refreshCachedSets();
}

void CardInfo::combineLegalities(const QHash<QString, QString> &props)
{
    QHashIterator it(props);
    while (it.hasNext()) {
        it.next();
        if (it.key().startsWith("format-")) {
            properties.insert(it.key(), it.value());
        }
    }
    notifyChanged();
}

void CardInfo::refreshCachedSets()
{
    refreshCachedSetNames();
    refreshCachedAltNames();
}

void CardInfo::refreshCachedSetNames()
{
    QStringList setList;
    // update the cached list of set names
    for (const auto &printings : setsToPrintings) {
        for (const auto &printing : printings) {
            if (printing.getSet()->getEnabled()) {
                setList << printing.getSet()->getShortName();
            }
            break;
        }
    }
    setsNames = setList.join(", ");
}

void CardInfo::refreshCachedAltNames()
{
    altNames.clear();

    // update the altNames with the flavorNames
    for (const auto &printings : setsToPrintings) {
        for (const auto &printing : printings) {
            QString flavorName = printing.getFlavorName();
            if (!flavorName.isEmpty()) {
                altNames.insert(flavorName);
            }
        }
    }
}

QString CardInfo::simplifyName(const QString &name)
{
    static const QRegularExpression spaceOrSplit("(\\s+|\\/\\/.*)");
    static const QRegularExpression nonAlnum("[^a-z0-9]");

    QString simpleName = name.toLower();

    // remove spaces and right halves of split cards
    simpleName.remove(spaceOrSplit);

    // So Aetherling would work, but not Ætherling since 'Æ' would get replaced
    // with nothing.
    simpleName.replace("æ", "ae");

    // Replace Jötun Grunt with Jotun Grunt.
    simpleName = simpleName.normalized(QString::NormalizationForm_KD);

    // remove all non alphanumeric characters from the name
    simpleName.remove(nonAlnum);
    return simpleName;
}

QChar CardInfo::getColorChar() const
{
    const QString colors = getColors();
    switch (colors.size()) {
        case 0:
            return QChar();
        case 1:
            return colors.at(0);
        default:
            return QChar('m');
    }
}

void CardInfo::resetReverseRelatedCards2Me()
{
    for (CardRelation *cardRelation : this->getReverseRelatedCards2Me()) {
        cardRelation->deleteLater();
    }
    reverseRelatedCardsToMe = QList<CardRelation *>();
}

void CardInfo::clearDirectRelations()
{
    relatedCards = QList<CardRelation *>();
    reverseRelatedCards = QList<CardRelation *>();
    reverseRelatedCardsToMe = QList<CardRelation *>();
}

// Back-compatibility methods. Remove ASAP
QString CardInfo::getCardType() const
{
    return getProperty(Mtg::CardType);
}
void CardInfo::setCardType(const QString &value)
{
    setProperty(Mtg::CardType, value);
}
QString CardInfo::getEssenceValue() const
{
    return hasProperty(EssenceProperties::Value) ? getProperty(EssenceProperties::Value)
                                                : getProperty(Mtg::ConvertedManaCost);
}
QString CardInfo::getEssenceTypes() const
{
    const QString value = hasProperty(EssenceProperties::Types)
                              ? getProperty(EssenceProperties::Types)
                              : getProperty(Mtg::Colors);
    return Essence::normalizeIdentity(value);
}
QString CardInfo::getEssenceCost() const
{
    return hasProperty(EssenceProperties::Cost) ? getProperty(EssenceProperties::Cost)
                                               : getProperty(Mtg::ManaCost);
}
QString CardInfo::getCmc() const
{
    return getEssenceValue();
}
QString CardInfo::getColors() const
{
    return getEssenceTypes();
}
void CardInfo::setColors(const QString &value)
{
    setProperty(EssenceProperties::Types, Essence::normalizeIdentity(value));
}
QString CardInfo::getColorIdentity() const
{
    return getProperty(Mtg::ColorIdentity);
}
QString CardInfo::getLoyalty() const
{
    return getProperty(Mtg::Loyalty);
}
QString CardInfo::getMainCardType() const
{
    return getProperty(Mtg::MainCardType);
}
QString CardInfo::getManaCost() const
{
    return getEssenceCost();
}
QString CardInfo::getIdentity() const
{
    return hasProperty(ContinuumCardProperties::Identity) ? getProperty(ContinuumCardProperties::Identity)
                                                          : getProperty(ContinuumCardProperties::Alias);
}
QString CardInfo::getAttack() const
{
    if (hasProperty(ContinuumCardProperties::Attack)) {
        return getProperty(ContinuumCardProperties::Attack);
    }
    if (hasProperty(ContinuumCardProperties::Strength)) {
        return getProperty(ContinuumCardProperties::Strength);
    }
    const QString legacyStats = getProperty(Mtg::PowTough);
    const qsizetype slash = legacyStats.indexOf(QLatin1Char('/'));
    return slash < 0 ? QString() : legacyStats.left(slash);
}
QString CardInfo::getArmour() const
{
    if (hasProperty(ContinuumCardProperties::Armour)) {
        return getProperty(ContinuumCardProperties::Armour);
    }
    if (hasProperty(ContinuumCardProperties::Armor)) {
        return getProperty(ContinuumCardProperties::Armor);
    }
    const QStringList parts = getProperty(Mtg::PowTough).split(QLatin1Char('/'));
    return parts.size() == 3 ? parts.at(1) : QString();
}
QString CardInfo::getHealth() const
{
    if (hasProperty(ContinuumCardProperties::Hp)) {
        return getProperty(ContinuumCardProperties::Hp);
    }
    if (hasProperty(ContinuumCardProperties::Health)) {
        return getProperty(ContinuumCardProperties::Health);
    }
    const QString legacyStats = getProperty(Mtg::PowTough);
    const qsizetype slash = legacyStats.indexOf(QLatin1Char('/'));
    return slash < 0 ? QString() : legacyStats.mid(legacyStats.lastIndexOf(QLatin1Char('/')) + 1);
}
QString CardInfo::getAtkHp() const
{
    const QString attack = getAttack();
    const QString health = getHealth();
    if (attack.isEmpty() && health.isEmpty()) {
        return QString();
    }
    return (attack.isEmpty() ? QStringLiteral("?") : attack) + QLatin1Char('/') +
           (health.isEmpty() ? QStringLiteral("?") : health);
}
QString CardInfo::getCombatStats() const
{
    const QString attack = getAttack();
    const QString armour = getArmour();
    const QString health = getHealth();
    if (attack.isEmpty() && armour.isEmpty() && health.isEmpty()) {
        return QString();
    }
    // The middle value is armour. Old two-value card definitions have none.
    return (attack.isEmpty() ? QStringLiteral("?") : attack) + QLatin1Char('/') +
           (armour.isEmpty() ? QStringLiteral("0") : armour) + QLatin1Char('/') +
           (health.isEmpty() ? QStringLiteral("?") : health);
}
QString CardInfo::getPowTough() const
{
    // Compatibility accessor for older callers. Live stats use getCombatStats().
    return getAtkHp();
}
void CardInfo::setPowTough(const QString &value)
{
    setProperty(Mtg::PowTough, value);
    const QStringList parts = value.split(QLatin1Char('/'));
    if (parts.size() == 3) {
        setProperty(ContinuumCardProperties::Attack, parts.at(0));
        setProperty(ContinuumCardProperties::Armour, parts.at(1));
        setProperty(ContinuumCardProperties::Health, parts.at(2));
        setProperty(ContinuumCardProperties::Hp, parts.at(2));
    }
}
