#include "tally_menu.h"

#include "../../../client/settings/cache_settings.h"
#include "../../tally/tally.h"
#include "libcockatrice/settings/interface_settings.h"

#include <QAction>
#include <QActionGroup>

TallyMenu::TallyMenu()
{
    actionGroup = new QActionGroup(this);
    actionGroup->setExclusive(true);

    aTallyNone = createTallyAction(TallyType::None);
    aTallySubtypes = createTallyAction(TallyType::Subtypes);
    aTallyTotalPower = createTallyAction(TallyType::TotalPower);
    aTallyTotalToughness = createTallyAction(TallyType::TotalToughness);
    aTallyTotalHp = createTallyAction(TallyType::TotalHp);

    addAction(aTallyNone);
    addSeparator();
    addAction(aTallySubtypes);
    addAction(aTallyTotalPower);
    addAction(aTallyTotalToughness);
    addAction(aTallyTotalHp);

    retranslateUi();
}

QAction *TallyMenu::createTallyAction(TallyType tallyType)
{
    TallyType currentType = Tally::intToType(SettingsCache::instance().userInterface().getTallyType());

    QAction *action = new QAction(this);
    action->setCheckable(true);
    action->setChecked(tallyType == currentType);

    connect(action, &QAction::triggered, &SettingsCache::instance().userInterface(),
            [tallyType] { SettingsCache::instance().userInterface().setTallyType(static_cast<int>(tallyType)); });

    actionGroup->addAction(action);

    return action;
}

void TallyMenu::setShortcutsActive()
{
    // no-op because we haven't decided if we're adding shortcuts for tally types
}

void TallyMenu::setShortcutsInactive()
{
    // no-op because we haven't decided if we're adding shortcuts for tally types
}

void TallyMenu::retranslateUi()
{
    setTitle(tr("Tally"));

    aTallyNone->setText(tr("None"));
    aTallySubtypes->setText(tr("Subtypes"));
    aTallyTotalPower->setText(tr("Total Attack"));
    aTallyTotalToughness->setText(tr("Total Armour"));
    aTallyTotalHp->setText(tr("Total Health"));
}
