#include "deck_editor_settings_page.h"

#include "../../../client/settings/cache_settings.h"
#include "../tabs/api/commander_spellbook/commander_spellbook_bracket_explainer.h"
#include "../tabs/tab_supervisor.h"
#include "libcockatrice/utility/macros.h"
#include "settings_ui_helpers.h"

#include <QCoreApplication>
#include <QDebug>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QtGlobal>
#include <libcockatrice/settings/cards_display_settings.h>
#include <libcockatrice/settings/deck_editor_settings.h>
#include <libcockatrice/settings/personal_settings.h>
#include <libcockatrice/utility/qt_utils.h>
#include <qnamespace.h>

DeckEditorSettingsPage::DeckEditorSettingsPage()
{
    openDeckInNewTabCheckBox.setChecked(SettingsCache::instance().deckEditor().getOpenDeckInNewTab());
    connect(&openDeckInNewTabCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().deckEditor(),
            &DeckEditorSettings::setOpenDeckInNewTab);

    visualDeckEditorShowCardCountsCheckBox.setChecked(
        SettingsCache::instance().cardsDisplay().getVisualDeckEditorShowCardCounts());
    connect(&visualDeckEditorShowCardCountsCheckBox, &QCheckBox::QT_STATE_CHANGED,
            &SettingsCache::instance().cardsDisplay(), &CardsDisplaySettings::setVisualDeckEditorShowCardCounts);

    defaultDeckEditorTypeSelector.addItem(""); // these will be set in retranslateUI
    defaultDeckEditorTypeSelector.addItem("");
    defaultDeckEditorTypeSelector.setCurrentIndex(SettingsCache::instance().deckEditor().getDefaultDeckEditorType());
    connect(&defaultDeckEditorTypeSelector, QOverload<int>::of(&QComboBox::currentIndexChanged),
            &SettingsCache::instance().deckEditor(), &DeckEditorSettings::setDefaultDeckEditorType);

    vdeStartupTabSelector.addItem(""); // these will be set in retranslateUI
    vdeStartupTabSelector.addItem("");
    vdeStartupTabSelector.addItem("");
    vdeStartupTabSelector.setCurrentIndex(SettingsCache::instance().deckEditor().getVdeStartupTab());
    connect(&vdeStartupTabSelector, QOverload<int>::of(&QComboBox::currentIndexChanged),
            &SettingsCache::instance().deckEditor(), &DeckEditorSettings::setVdeStartupTab);

    commanderSpellbookIntegrationUseOfficialBracketNamesExplainer.setText("?");
    commanderSpellbookIntegrationUseOfficialBracketNamesExplainer.setAutoRaise(true);
    commanderSpellbookIntegrationUseOfficialBracketNamesExplainer.setFocusPolicy(Qt::StrongFocus);
    commanderSpellbookIntegrationUseOfficialBracketNamesExplainer.setCursor(Qt::PointingHandCursor);
    connect(&commanderSpellbookIntegrationUseOfficialBracketNamesExplainer, &QToolButton::clicked, this,
            &DeckEditorSettingsPage::showCommanderSpellbookBracketExplainer);

    // Add items with userData = internal enum
    commanderSpellbookIntegrationEnabledSelector.addItem(
        QCoreApplication::translate("UserInterfaceSettingsPage", "Disabled"),
        commanderSpellbookIntegrationEnabledIndexDisabled);
    commanderSpellbookIntegrationEnabledSelector.addItem(
        QCoreApplication::translate("UserInterfaceSettingsPage", "Enabled"),
        commanderSpellbookIntegrationEnabledIndexEnabled);
    commanderSpellbookIntegrationEnabledSelector.addItem(
        QCoreApplication::translate("UserInterfaceSettingsPage", "Automatic"),
        commanderSpellbookIntegrationEnabledIndexAutomatic);

    int storedMode = SettingsCache::instance().deckEditor().getCommanderSpellbookIntegrationEnabled();
    for (int i = 0; i < commanderSpellbookIntegrationEnabledSelector.count(); ++i) {
        if (commanderSpellbookIntegrationEnabledSelector.itemData(i).toInt() == storedMode) {
            commanderSpellbookIntegrationEnabledSelector.setCurrentIndex(i);
            break;
        }
    }

    connect(&commanderSpellbookIntegrationEnabledSelector, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int index) {
                int mode = commanderSpellbookIntegrationEnabledSelector.itemData(index).toInt();
                SettingsCache::instance().deckEditor().setCommanderSpellbookIntegrationEnabled(mode);
                updateCommanderSpellbookUiState();
            });

    commanderSpellbookIntegrationBracketNamingSelector.addItem(QCoreApplication::translate(
        "UserInterfaceSettingsPage", "CommanderSpellbook bracket names")); // index 0 = false
    commanderSpellbookIntegrationBracketNamingSelector.addItem(QCoreApplication::translate(
        "UserInterfaceSettingsPage", "Official Commander bracket names (approximate)")); // index 1 = true

    commanderSpellbookIntegrationBracketNamingSelector.setCurrentIndex(
        SettingsCache::instance().deckEditor().getCommanderSpellbookIntegrationUseOfficialBracketNames() ? 1 : 0);

    connect(&commanderSpellbookIntegrationBracketNamingSelector, QOverload<int>::of(&QComboBox::currentIndexChanged),
            &SettingsCache::instance(), [](int index) {
                SettingsCache::instance().deckEditor().setCommanderSpellbookIntegrationUseOfficialBracketNames(index ==
                                                                                                               1);
            });

    updateCommanderSpellbookUiState();

    auto *labelLayout = QtUtils::makeLayout<QHBoxLayout>();
    labelLayout->addWidget(&commanderSpellbookIntegrationUseOfficialBracketNamesLabel);
    labelLayout->addWidget(&commanderSpellbookIntegrationUseOfficialBracketNamesExplainer);

    auto *labelWidget = new QWidget;
    labelWidget->setLayout(labelLayout);

    auto *deckEditorGrid = new QGridLayout;
    deckEditorGrid->addWidget(&openDeckInNewTabCheckBox, 0, 0);
    deckEditorGrid->addWidget(&visualDeckEditorShowCardCountsCheckBox, 1, 0);
    deckEditorGrid->addWidget(&defaultDeckEditorTypeLabel, 2, 0);
    deckEditorGrid->addWidget(&defaultDeckEditorTypeSelector, 2, 1);
    deckEditorGrid->addWidget(&vdeStartupTabLabel, 3, 0);
    deckEditorGrid->addWidget(&vdeStartupTabSelector, 3, 1);
    deckEditorGrid->addWidget(&commanderSpellbookIntegrationEnabledLabel, 4, 0);
    deckEditorGrid->addWidget(&commanderSpellbookIntegrationEnabledSelector, 4, 1);
    deckEditorGrid->addWidget(labelWidget, 5, 0);
    deckEditorGrid->addWidget(&commanderSpellbookIntegrationBracketNamingSelector, 5, 1);

    deckEditorGroupBox = new QGroupBox;
    // The catalog entry names this object. The settings dialog adds its "New" badge.
    deckEditorGroupBox->setObjectName(QStringLiteral("deck-editor"));
    deckEditorGroupBox->setLayout(deckEditorGrid);

    // putting it all together
    auto *mainLayout = new QVBoxLayout;
    mainLayout->addWidget(deckEditorGroupBox);
    mainLayout->addStretch();

    setLayout(mainLayout);

    connect(&SettingsCache::instance().personal(), &PersonalSettings::langChanged, this,
            &DeckEditorSettingsPage::retranslateUi);
    retranslateUi();
}

void DeckEditorSettingsPage::updateCommanderSpellbookUiState()
{
    const int mode = SettingsCache::instance().deckEditor().getCommanderSpellbookIntegrationEnabled();

    const bool enabled = mode != commanderSpellbookIntegrationEnabledIndexDisabled &&
                         mode != commanderSpellbookIntegrationEnabledIndexUnprompted;

    commanderSpellbookIntegrationBracketNamingSelector.setEnabled(enabled);
    commanderSpellbookIntegrationUseOfficialBracketNamesLabel.setVisible(enabled);
    commanderSpellbookIntegrationUseOfficialBracketNamesExplainer.setVisible(enabled);
    commanderSpellbookIntegrationBracketNamingSelector.setVisible(enabled);

    if (enabled) {
        // Sync selector with the current stored bool
        const bool useOfficial =
            SettingsCache::instance().deckEditor().getCommanderSpellbookIntegrationUseOfficialBracketNames();
        commanderSpellbookIntegrationBracketNamingSelector.setCurrentIndex(useOfficial ? 1 : 0);
    }
}

void DeckEditorSettingsPage::showCommanderSpellbookBracketExplainer()
{
    QMessageBox::information(this, QCoreApplication::translate("UserInterfaceSettingsPage", "About bracket names"),
                             QCoreApplication::translate("CommanderBracketNames", CommanderBracketNames::Explainer));
}

void DeckEditorSettingsPage::retranslateUi()
{
    deckEditorGroupBox->setTitle(QCoreApplication::translate("UserInterfaceSettingsPage", "Deck editor settings"));
    openDeckInNewTabCheckBox.setText(
        QCoreApplication::translate("UserInterfaceSettingsPage", "Open deck in new tab by default"));
    visualDeckEditorShowCardCountsCheckBox.setText(
        QCoreApplication::translate("UserInterfaceSettingsPage", "Show card counts in Visual Deck Editor"));
    defaultDeckEditorTypeLabel.setText(
        QCoreApplication::translate("UserInterfaceSettingsPage", "Default deck editor type"));
    associateSettingsLabel(&defaultDeckEditorTypeLabel, &defaultDeckEditorTypeSelector);
    defaultDeckEditorTypeSelector.setItemText(
        TabSupervisor::ClassicDeckEditor,
        QCoreApplication::translate("UserInterfaceSettingsPage", "Classic Deck Editor"));
    defaultDeckEditorTypeSelector.setItemText(
        TabSupervisor::VisualDeckEditor,
        QCoreApplication::translate("UserInterfaceSettingsPage", "Visual Deck Editor"));
    vdeStartupTabLabel.setText(
        QCoreApplication::translate("UserInterfaceSettingsPage", "Visual deck editor startup tab"));
    associateSettingsLabel(&vdeStartupTabLabel, &vdeStartupTabSelector);
    vdeStartupTabSelector.setItemText(VdeStartupTabContext,
                                      QCoreApplication::translate("UserInterfaceSettingsPage", "Context"));
    vdeStartupTabSelector.setItemText(VdeStartupTabDeckDisplay,
                                      QCoreApplication::translate("UserInterfaceSettingsPage", "Deck display"));
    vdeStartupTabSelector.setItemText(VdeStartupTabDatabaseDisplay,
                                      QCoreApplication::translate("UserInterfaceSettingsPage", "Database display"));
    vdeStartupTabSelector.setToolTip(QCoreApplication::translate(
        "UserInterfaceSettingsPage",
        "Context mode: New decks open on the database display, existing decks open on the deck view."));

    commanderSpellbookIntegrationEnabledLabel.setText(QCoreApplication::translate(
        "UserInterfaceSettingsPage", "CommanderSpellbook integration to estimate commander bracket"));
    associateSettingsLabel(&commanderSpellbookIntegrationEnabledLabel, &commanderSpellbookIntegrationEnabledSelector);
    commanderSpellbookIntegrationEnabledSelector.setItemText(
        commanderSpellbookIntegrationEnabledIndexDisabled,
        QCoreApplication::translate("UserInterfaceSettingsPage", "Disabled"));
    commanderSpellbookIntegrationEnabledSelector.setItemText(
        commanderSpellbookIntegrationEnabledIndexEnabled,
        QCoreApplication::translate("UserInterfaceSettingsPage", "Enabled"));
    commanderSpellbookIntegrationEnabledSelector.setItemText(
        commanderSpellbookIntegrationEnabledIndexAutomatic,
        QCoreApplication::translate("UserInterfaceSettingsPage", "Automatic"));
    commanderSpellbookIntegrationUseOfficialBracketNamesLabel.setText(
        QCoreApplication::translate("UserInterfaceSettingsPage", "Bracket names shown:"));
    associateSettingsLabel(&commanderSpellbookIntegrationUseOfficialBracketNamesLabel,
                           &commanderSpellbookIntegrationBracketNamingSelector);
    commanderSpellbookIntegrationBracketNamingSelector.setItemText(
        0, QCoreApplication::translate("CommanderBracketNames", CommanderBracketNames::CommanderSpellbookBracketNames));
    commanderSpellbookIntegrationBracketNamingSelector.setItemText(
        1, QCoreApplication::translate("CommanderBracketNames", CommanderBracketNames::OfficialCommanderBracketNames));
    commanderSpellbookIntegrationBracketNamingSelector.setToolTip(QCoreApplication::translate(
        "UserInterfaceSettingsPage",
        "CommanderSpellbook names follow the service's own bracket system; official names are a rough map to "
        "the standard Commander brackets."));
    const QString bracketExplainer =
        QCoreApplication::translate("CommanderBracketNames", CommanderBracketNames::Explainer);
    updateSettingsInfoButton(&commanderSpellbookIntegrationUseOfficialBracketNamesExplainer,
                             QCoreApplication::translate("UserInterfaceSettingsPage", "About bracket names"),
                             bracketExplainer);
}
