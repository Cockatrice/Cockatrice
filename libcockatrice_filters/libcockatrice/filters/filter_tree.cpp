#include "filter_tree.h"

#include "libcockatrice/utility/latin_search.h"

#include "filter_card.h"
#include "libcockatrice/card/card_localization.h"
#include "libcockatrice/card/game_specific_terms.h"
#include <libcockatrice/card/essence_types.h>
#include "libcockatrice/card/printing/printing_info.h"
#include "libcockatrice/card/set/card_set.h"

#include <QChar>
#include <QList>
#include <QSharedPointer>
#include <QStringList>
#include <QStringView>
#include <algorithm>
#include <qnamespace.h>

namespace
{
/** Separator between the main and sub types of a card type ("Creature — Elf"). */
const QString MAIN_SUB_TYPE_SEPARATOR = QStringLiteral(" — ");
} // namespace

template <class T> FilterTreeNode *FilterTreeBranch<T>::nodeAt(int i) const
{
    return (childNodes.size() > i) ? childNodes.at(i) : nullptr;
}

template <class T> void FilterTreeBranch<T>::deleteAt(int i)
{
    preRemoveChild(this, i);
    delete childNodes.takeAt(i);
    postRemoveChild(this, i);
    nodeChanged();
}

template <class T> int FilterTreeBranch<T>::childIndex(const FilterTreeNode *node) const
{
    auto *unconst = const_cast<FilterTreeNode *>(node);
    auto downcasted = dynamic_cast<T>(unconst);
    return (downcasted) ? childNodes.indexOf(downcasted) : -1;
}

template <class T> FilterTreeBranch<T>::~FilterTreeBranch()
{
    while (!childNodes.isEmpty()) {
        delete childNodes.takeFirst();
    }
}

const FilterItemList *LogicMap::findTypeList(CardFilter::Type type) const
{
    QList<FilterItemList *>::const_iterator i;

    for (i = childNodes.constBegin(); i != childNodes.constEnd(); ++i) {
        if ((*i)->type == type) {
            return *i;
        }
    }

    return nullptr;
}

FilterItemList *LogicMap::typeList(CardFilter::Type type)
{
    QList<FilterItemList *>::iterator i;
    int count = 0;

    for (i = childNodes.begin(); i != childNodes.end(); ++i) {
        if ((*i)->type == type) {
            break;
        }
        count++;
    }

    if (i == childNodes.end()) {
        preInsertChild(this, count);
        i = childNodes.insert(i, new FilterItemList(type, this));
        postInsertChild(this, count);
        nodeChanged();
    }

    return *i;
}

FilterTreeNode *LogicMap::parent() const
{
    return p;
}

int FilterItemList::termIndex(const QString &term) const
{
    for (int i = 0; i < childNodes.count(); i++) {
        if ((childNodes.at(i))->term == term) {
            return i;
        }
    }

    return -1;
}

FilterTreeNode *FilterItemList::termNode(const QString &term)
{
    int i = termIndex(term);
    if (i < 0) {
        FilterItem *fi = new FilterItem(term, this);
        int count = childNodes.count();

        preInsertChild(this, count);
        childNodes.append(fi);
        postInsertChild(this, count);
        nodeChanged();

        return fi;
    }

    return childNodes.at(i);
}

bool FilterItemList::testTypeAnd(const CardInfoPtr &info,
                                 CardFilter::Attr attr,
                                 const CardSearchLanguage &searchLanguage) const
{
    for (auto i = childNodes.constBegin(); i != childNodes.constEnd(); i++) {
        if (!(*i)->isEnabled()) {
            continue;
        }

        if (!(*i)->acceptCardAttr(info, attr, searchLanguage)) {
            return false;
        }
    }

    return true;
}

bool FilterItemList::testTypeAndNot(const CardInfoPtr &info,
                                    CardFilter::Attr attr,
                                    const CardSearchLanguage &searchLanguage) const
{
    // if any one in the list is true, return false
    return !testTypeOr(info, attr, searchLanguage);
}

bool FilterItemList::testTypeOr(const CardInfoPtr &info,
                                CardFilter::Attr attr,
                                const CardSearchLanguage &searchLanguage) const
{
    bool noChildEnabledChild = true;

    for (auto i = childNodes.constBegin(); i != childNodes.constEnd(); i++) {
        if (!(*i)->isEnabled()) {
            continue;
        }

        if (noChildEnabledChild) {
            noChildEnabledChild = false;
        }

        if ((*i)->acceptCardAttr(info, attr, searchLanguage)) {
            return true;
        }
    }

    return noChildEnabledChild;
}

bool FilterItemList::testTypeOrNot(const CardInfoPtr &info,
                                   CardFilter::Attr attr,
                                   const CardSearchLanguage &searchLanguage) const
{
    // if any one in the list is false, return true
    return !testTypeAnd(info, attr, searchLanguage);
}

FilterItem::FilterItem(QString trm, FilterItemList *parent) : p(parent), term(std::move(trm))
{
    lowercaseTerm = term.toLower();

    switch (attr()) {
        case CardFilter::AttrColor:
        case CardFilter::AttrColorIdentity: {
            // The old MTG color-name conversions are invalid for Essence.
            // N is explicitly colorless; an unspecified identity is not N.
            QString converted = term.trimmed().toUpper();
            if (converted == QStringLiteral("COLORLESS") || converted == QStringLiteral("COLOURLESS")) {
                converted = QStringLiteral("N");
            }
            converted.remove(QLatin1Char(' '));
            converted.remove(QLatin1Char(','));
            converted.remove(QLatin1Char('{'));
            converted.remove(QLatin1Char('}'));
            convertedColorTerm = converted;
            break;
        }
        case CardFilter::AttrRarity: {
            QString converted = term.trimmed();

            /*
             * The purpose of this loop is to only apply one of the replacement
             * policies and then escape. If we attempt to layer them on top of
             * each other, we will get awkward results (i.e. comythic rare mythic rareon)
             * Conditional statement will exit once a case is successful in
             * replacement OR we go through all possible cases.
             * Will also need to replace just "mythic"
             */
            for (int i = 0; converted.length() <= 3 && i <= 6; i++) {
                switch (i) {
                    case 0:
                        converted.replace("mr", "mythic", Qt::CaseInsensitive);
                        break;
                    case 1:
                        converted.replace("m r", "mythic", Qt::CaseInsensitive);
                        break;
                    case 2:
                        converted.replace("m", "mythic", Qt::CaseInsensitive);
                        break;
                    case 3:
                        converted.replace("c", "common", Qt::CaseInsensitive);
                        break;
                    case 4:
                        converted.replace("u", "uncommon", Qt::CaseInsensitive);
                        break;
                    case 5:
                        converted.replace("r", "rare", Qt::CaseInsensitive);
                        break;
                    case 6:
                        converted.replace("s", "special", Qt::CaseInsensitive);
                        break;
                    default:
                        break;
                }
            }

            convertedRarityTerm = converted;
            break;
        }
        case CardFilter::AttrManaCost:
            sortedManaCostTerm = Essence::parseCost(term.toUpper()).join(QString());
            std::sort(sortedManaCostTerm.begin(), sortedManaCostTerm.end());
            break;
        case CardFilter::AttrLoyalty:
            uppercaseLoyaltyTerm = term.trimmed().toUpper();
            break;
        default:
            break;
    }

    // Parse the numeric relation used by cmc, power, toughness and loyalty once.
    // If the term is not numeric, it probably starts with an operator.
    const QString trimmedTerm = term.trimmed();
    bool converted = false;
    const int value = trimmedTerm.toInt(&converted);
    if (converted) {
        numericOperator = NumericOperator::Equal;
        numericOperand = value;
    } else if (trimmedTerm.size() > 1) {
        if (trimmedTerm.at(1) == '=') {
            numericOperand = trimmedTerm.mid(2).toInt();
            if (trimmedTerm.startsWith('<')) {
                numericOperator = NumericOperator::LessEqual;
            } else if (trimmedTerm.startsWith('>')) {
                numericOperator = NumericOperator::GreaterEqual;
            } else {
                numericOperator = NumericOperator::Equal;
            }
        } else {
            numericOperand = trimmedTerm.mid(1).toInt();
            if (trimmedTerm.startsWith('<')) {
                numericOperator = NumericOperator::Less;
            } else if (trimmedTerm.startsWith('>')) {
                numericOperator = NumericOperator::Greater;
            } else if (trimmedTerm.startsWith('=')) {
                numericOperator = NumericOperator::Equal;
            }
        }
    }
}

bool FilterItem::acceptName(const CardInfoPtr &info, const CardSearchLanguage &searchLanguage) const
{
    const QString &englishName = info->getName();
    const QString &localizedName = info->getLocalizedName(searchLanguage.language);
    const QString normalizedTerm = latinSearchForm(term);
    const auto matches = [&normalizedTerm](const QString &text) {
        return latinSearchForm(text).contains(normalizedTerm);
    };

    switch (searchLanguage.mode) {
        case SearchLanguageMode::English:
            return matches(englishName);
        case SearchLanguageMode::Both:
            if (matches(englishName)) {
                return true;
            }
            return !searchLanguage.isEnglishOnly() && matches(localizedName);
        case SearchLanguageMode::Selected:
            if (searchLanguage.isEnglishOnly()) {
                return matches(englishName);
            }
            return matches(localizedName);
    }

    return false;
}

bool FilterItem::acceptNameExact(const CardInfoPtr &info, const CardSearchLanguage &searchLanguage) const
{
    const QString &englishName = info->getName();
    const QString &localizedName = info->getLocalizedName(searchLanguage.language);
    const QString normalizedTerm = latinSearchForm(term);
    const auto matches = [&normalizedTerm](const QString &text) { return latinSearchForm(text) == normalizedTerm; };

    switch (searchLanguage.mode) {
        case SearchLanguageMode::English:
            return matches(englishName);
        case SearchLanguageMode::Both:
            if (matches(englishName)) {
                return true;
            }
            return !searchLanguage.isEnglishOnly() && matches(localizedName);
        case SearchLanguageMode::Selected:
            if (searchLanguage.isEnglishOnly()) {
                return matches(englishName);
            }
            return matches(localizedName);
    }

    return false;
}

bool FilterItem::acceptType(const CardInfoPtr &info) const
{
    return latinSearchForm(info->getCardType()).contains(latinSearchForm(term));
}

bool FilterItem::acceptMainType(const CardInfoPtr &info) const
{
    const QString type = info->getCardType();
    const qsizetype separator = type.indexOf(MAIN_SUB_TYPE_SEPARATOR);
    if (separator >= 0) {
        return latinSearchForm(QStringView(type).left(separator).toString()).contains(latinSearchForm(term));
    }
    return latinSearchForm(type).contains(latinSearchForm(term));
}

bool FilterItem::acceptSubType(const CardInfoPtr &info) const
{
    const QString type = info->getCardType();
    const qsizetype separator = type.indexOf(MAIN_SUB_TYPE_SEPARATOR);
    if (separator < 0) {
        return false;
    }

    const qsizetype subTypeStart = separator + MAIN_SUB_TYPE_SEPARATOR.size();
    const qsizetype nextSeparator = type.indexOf(MAIN_SUB_TYPE_SEPARATOR, subTypeStart);
    const QStringView subType = nextSeparator < 0 ? QStringView(type).mid(subTypeStart)
                                                  : QStringView(type).mid(subTypeStart, nextSeparator - subTypeStart);
    return latinSearchForm(subType.toString()).contains(latinSearchForm(term));
}

bool FilterItem::acceptGender(const CardInfoPtr &info) const
{
    // MSE exports the full option value (e.g. "sex male", "duos siblings").
    // Do not substring-match "male" against "artificial masculine".
    return info->getProperty(QStringLiteral("gender")).trimmed().compare(term.trimmed(), Qt::CaseInsensitive) == 0;
}

static bool matchesEssence(const QString &term, const QString &identity)
{
    if (term.isEmpty()) {
        return false;
    }
    for (const QChar code : term) {
        if (!Essence::isSymbol(code) || !identity.contains(code)) {
            return false;
        }
    }
    return true;
}

bool FilterItem::acceptColor(const CardInfoPtr &info) const
{
    return matchesEssence(convertedColorTerm, info->getEssenceTypes());
}

bool FilterItem::acceptColorIdentity(const CardInfoPtr &info) const
{
    const QString identity = info->hasProperty(EssenceProperties::Types) ? info->getEssenceTypes()
                                                                         : info->getColorIdentity();
    return matchesEssence(convertedColorTerm, identity);
}

bool FilterItem::acceptText(const CardInfoPtr &info, const CardSearchLanguage &searchLanguage) const
{
    const QString &englishText = info->getText();
    const QString &localizedText = info->getLocalizedText(searchLanguage.language);
    const QString normalizedTerm = latinSearchForm(term);
    const auto matches = [&normalizedTerm](const QString &text) {
        return latinSearchForm(text).contains(normalizedTerm);
    };

    switch (searchLanguage.mode) {
        case SearchLanguageMode::English:
            return matches(englishText);
        case SearchLanguageMode::Both:
            if (matches(englishText)) {
                return true;
            }
            return !searchLanguage.isEnglishOnly() && matches(localizedText);
        case SearchLanguageMode::Selected:
            if (searchLanguage.isEnglishOnly()) {
                return matches(englishText);
            }
            return matches(localizedText);
    }

    return false;
}

bool FilterItem::acceptSet(const CardInfoPtr &info) const
{
    for (const auto &printings : info->getSets()) {
        for (const auto &printing : printings) {
            const CardSetPtr set = printing.getSet();
            if (set && (set->getShortName().compare(term, Qt::CaseInsensitive) == 0 ||
                        set->getLongName().compare(term, Qt::CaseInsensitive) == 0)) {
                return true;
            }
        }
    }

    return false;
}

bool FilterItem::acceptManaCost(const CardInfoPtr &info) const
{
    if (sortedManaCostTerm.isEmpty()) {
        return false;
    }
    for (const QString &costPart : info->getManaCost().split(QStringLiteral("//"))) {
        QString sortedCost = Essence::parseCost(costPart).join(QString());
        std::sort(sortedCost.begin(), sortedCost.end());
        if (sortedCost.contains(sortedManaCostTerm)) {
            return true;
        }
    }
    return false;
}

bool FilterItem::acceptCmc(const CardInfoPtr &info) const
{
    const QString cmc = info->getCmc();
    bool convertSuccess;
    int cmcInt = cmc.toInt(&convertSuccess);
    // if conversion failed, check for the "//" separator used in split cards
    if (!convertSuccess) {
        int cmcSum = 0;
        for (const QString &cmcPart : cmc.split("//")) {
            cmcInt = cmcPart.toInt();
            cmcSum += cmcInt;
            if (relationCheck(cmcInt)) {
                return true;
            }
        }
        return relationCheck(cmcSum);
    } else {
        return relationCheck(cmcInt);
    }
}

bool FilterItem::acceptFormat(const CardInfoPtr &info) const
{
    return info->getLegalityProp(lowercaseTerm) == "legal";
}

bool FilterItem::acceptLoyalty(const CardInfoPtr &info) const
{
    const QString loyaltyString = info->getLoyalty();
    if (loyaltyString.isEmpty()) {
        return false;
    }

    bool success;
    // if loyalty can't be converted to "int" it must be "X"
    int loyalty = loyaltyString.toInt(&success);
    if (success) {
        return relationCheck(loyalty);
    }
    return uppercaseLoyaltyTerm == loyaltyString;
}

bool FilterItem::acceptPowerToughness(const CardInfoPtr &info, CardFilter::Attr attr) const
{
    const QString valueString = attr == CardFilter::AttrPow ? info->getAttack()
                                : attr == CardFilter::AttrArmor ? info->getArmour()
                                                                : info->getHealth();
    if (valueString.isEmpty()) {
        return false;
    }
    if (term == valueString) {
        return true;
    }
    // advanced filtering should only happen after fast string comparison failed
    bool conversion;
    int value = valueString.toInt(&conversion);
    return conversion ? relationCheck(value) : false;
}

bool FilterItem::acceptRarity(const CardInfoPtr &info) const
{
    for (const auto &printings : info->getSets()) {
        for (const auto &printing : printings) {
            if (printing.getProperty("rarity").compare(convertedRarityTerm, Qt::CaseInsensitive) == 0) {
                return true;
            }
        }
    }
    return false;
}

bool FilterItem::relationCheck(int cardInfo) const
{
    switch (numericOperator) {
        case NumericOperator::Equal:
            return cardInfo == numericOperand;
        case NumericOperator::Less:
            return cardInfo < numericOperand;
        case NumericOperator::LessEqual:
            return cardInfo <= numericOperand;
        case NumericOperator::Greater:
            return cardInfo > numericOperand;
        case NumericOperator::GreaterEqual:
            return cardInfo >= numericOperand;
        case NumericOperator::Invalid:
            return false;
    }

    return false;
}

bool FilterItem::acceptCardAttr(const CardInfoPtr &info,
                                CardFilter::Attr attr,
                                const CardSearchLanguage &searchLanguage) const
{
    switch (attr) {
        case CardFilter::AttrName:
            return acceptName(info, searchLanguage);
        case CardFilter::AttrNameExact:
            return acceptNameExact(info, searchLanguage);
        case CardFilter::AttrType:
            return acceptType(info);
        case CardFilter::AttrColor:
            return acceptColor(info);
        case CardFilter::AttrColorIdentity:
            return acceptColorIdentity(info);
        case CardFilter::AttrText:
            return acceptText(info, searchLanguage);
        case CardFilter::AttrSet:
            return acceptSet(info);
        case CardFilter::AttrManaCost:
            return acceptManaCost(info);
        case CardFilter::AttrCmc:
            return acceptCmc(info);
        case CardFilter::AttrRarity:
            return acceptRarity(info);
        case CardFilter::AttrPow:
        case CardFilter::AttrTough:
        case CardFilter::AttrArmor:
            // intentional fallthrough
            return acceptPowerToughness(info, attr);
        case CardFilter::AttrLoyalty:
            return acceptLoyalty(info);
        case CardFilter::AttrFormat:
            return acceptFormat(info);
        case CardFilter::AttrMainType:
            return acceptMainType(info);
        case CardFilter::AttrSubType:
            return acceptSubType(info);
        case CardFilter::AttrGender:
            return acceptGender(info);
        default:
            return true; /* ignore this attribute */
    }
}

/*
 * Need to define these here to make QT happy, otherwise
 * moc doesnt find some of the FilterTreeBranch symbols.
 */
FilterTree::FilterTree() = default;
FilterTree::~FilterTree() = default;

LogicMap *FilterTree::attrLogicMap(CardFilter::Attr attr)
{
    QList<LogicMap *>::iterator i;

    int count = 0;
    for (i = childNodes.begin(); i != childNodes.end(); i++) {
        if ((*i)->attr == attr) {
            break;
        }
        count++;
    }

    if (i == childNodes.end()) {
        preInsertChild(this, count);
        i = childNodes.insert(i, new LogicMap(attr, this));
        postInsertChild(this, count);
        nodeChanged();
    }

    return *i;
}

FilterItemList *FilterTree::attrTypeList(CardFilter::Attr attr, CardFilter::Type type)
{
    return attrLogicMap(attr)->typeList(type);
}

FilterTreeNode *FilterTree::termNode(CardFilter::Attr attr, CardFilter::Type type, const QString &term)
{
    return attrTypeList(attr, type)->termNode(term);
}

FilterTreeNode *FilterTree::termNode(const CardFilter *f)
{
    return termNode(f->attr(), f->type(), f->term());
}

bool FilterTree::testAttr(const CardInfoPtr &info, const LogicMap *lm, const CardSearchLanguage &searchLanguage) const
{
    const FilterItemList *fil;
    bool status = true;

    fil = lm->findTypeList(CardFilter::TypeAnd);
    if (fil && fil->isEnabled() && !fil->testTypeAnd(info, lm->attr, searchLanguage)) {
        return false;
    }

    fil = lm->findTypeList(CardFilter::TypeAndNot);
    if (fil && fil->isEnabled() && !fil->testTypeAndNot(info, lm->attr, searchLanguage)) {
        return false;
    }

    fil = lm->findTypeList(CardFilter::TypeOr);
    if (fil && fil->isEnabled()) {
        status = false;

        // if this is true we can return because it is OR'd with the OrNot list
        if (fil->testTypeOr(info, lm->attr, searchLanguage)) {
            return true;
        }
    }

    fil = lm->findTypeList(CardFilter::TypeOrNot);
    if (fil && fil->isEnabled() && fil->testTypeOrNot(info, lm->attr, searchLanguage)) {
        return true;
    }

    return status;
}

bool FilterTree::acceptsCard(const CardInfoPtr &info, const CardSearchLanguage &searchLanguage) const
{
    for (auto i = childNodes.constBegin(); i != childNodes.constEnd(); i++) {
        if ((*i)->isEnabled() && !testAttr(info, *i, searchLanguage)) {
            return false;
        }
    }

    return true;
}

void FilterTree::removeFiltersByAttr(CardFilter::Attr filterType)
{
    for (int i = childNodes.size() - 1; i >= 0; --i) {
        auto *child = dynamic_cast<LogicMap *>(childNodes.at(i));

        if (child && child->attr == filterType) {
            deleteAt(i);
        }
    }
}

void FilterTree::removeFilter(const CardFilter *toRemove)
{
    for (int i = childNodes.size() - 1; i >= 0; --i) {
        auto *logicMap = dynamic_cast<LogicMap *>(childNodes.at(i));
        if (!logicMap || logicMap->attr != toRemove->attr()) {
            continue;
        }

        FilterItemList *typeList = logicMap->typeList(toRemove->type());
        if (!typeList) {
            continue;
        }

        int termIdx = typeList->termIndex(toRemove->term());
        if (termIdx != -1) {
            typeList->deleteAt(termIdx);
            emit typeList->nodeChanged();
            if (typeList->childCount() == 0) {
                int logicIndex = logicMap->childIndex(typeList);
                if (logicIndex != -1) {
                    logicMap->deleteAt(logicIndex);
                }
            }
        }
    }
}

void FilterTree::clear()
{
    while (childCount() > 0) {
        deleteAt(0);
    }
    emit changed();
}
