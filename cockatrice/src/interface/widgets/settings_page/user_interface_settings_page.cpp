#include "user_interface_settings_page.h"

#include "../../../client/settings/cache_settings.h"
#include "../interface/widgets/tabs/tab_supervisor.h"
#include "../tabs/api/commander_spellbook/commander_spellbook_bracket_explainer.h"
#include "libcockatrice/utility/macros.h"
#include "settings_ui_helpers.h"

#include <QDebug>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QVariant>
#include <QWidget>
#include <QtGlobal>
#include <libcockatrice/settings/cards_display_settings.h>
#include <libcockatrice/settings/deck_editor_settings.h>
#include <libcockatrice/settings/interface_settings.h>
#include <libcockatrice/settings/personal_settings.h>
#include <libcockatrice/settings/visual_deck_storage_settings.h>
#include <libcockatrice/utility/qt_utils.h>
#include <qnamespace.h>

enum visualDeckStoragePromptForConversionIndex
{
    visualDeckStoragePromptForConversionIndexNone,
    visualDeckStoragePromptForConversionIndexPrompt,
    visualDeckStoragePromptForConversionIndexAlways
};

// A corrupt or out-of-range stored trigger would otherwise select index -1 and leave
// the row half-hidden; clamp it back into the known trigger range.
static int clampHoverTrigger(int trigger)
{
    return qBound(static_cast<int>(CardsDisplaySettings::HoverPanelTriggerHover), trigger,
                  static_cast<int>(CardsDisplaySettings::HoverPanelTriggerOff));
}

UserInterfaceSettingsPage::UserInterfaceSettingsPage()
{
    // general settings
    doubleClickToPlayCheckBox.setChecked(SettingsCache::instance().userInterface().getDoubleClickToPlay());
    connect(&doubleClickToPlayCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setDoubleClickToPlay);

    clickPlaysAllSelectedCheckBox.setChecked(SettingsCache::instance().userInterface().getClickPlaysAllSelected());
    connect(&clickPlaysAllSelectedCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setClickPlaysAllSelected);

    playToStackCheckBox.setChecked(SettingsCache::instance().userInterface().getPlayToStack());
    connect(&playToStackCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setPlayToStack);

    doNotDeleteArrowsInSubPhasesCheckBox.setChecked(
        SettingsCache::instance().userInterface().getDoNotDeleteArrowsInSubPhases());
    connect(&doNotDeleteArrowsInSubPhasesCheckBox, &QCheckBox::QT_STATE_CHANGED,
            &SettingsCache::instance().userInterface(), &InterfaceSettings::setDoNotDeleteArrowsInSubPhases);

    closeEmptyCardViewCheckBox.setChecked(SettingsCache::instance().userInterface().getCloseEmptyCardView());
    connect(&closeEmptyCardViewCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setCloseEmptyCardView);

    focusCardViewSearchBarCheckBox.setChecked(SettingsCache::instance().userInterface().getFocusCardViewSearchBar());
    connect(&focusCardViewSearchBarCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setFocusCardViewSearchBar);

    annotateTokensCheckBox.setChecked(SettingsCache::instance().userInterface().getAnnotateTokens());
    connect(&annotateTokensCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setAnnotateTokens);

    showDragSelectionCountCheckBox.setChecked(SettingsCache::instance().userInterface().getShowDragSelectionCount());
    connect(&showDragSelectionCountCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setShowDragSelectionCount);

    showTotalSelectionCountCheckBox.setChecked(SettingsCache::instance().userInterface().getShowTotalSelectionCount());
    connect(&showTotalSelectionCountCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setShowTotalSelectionCount);

    useTearOffMenusCheckBox.setChecked(SettingsCache::instance().userInterface().getUseTearOffMenus());
    connect(&useTearOffMenusCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            [](const QT_STATE_CHANGED_T state) {
                SettingsCache::instance().userInterface().setUseTearOffMenus(state == Qt::Checked);
            });

    keepGameChatFocusCheckBox.setChecked(SettingsCache::instance().userInterface().getKeepGameChatFocus());
    connect(&keepGameChatFocusCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setKeepGameChatFocus);

    auto *generalGrid = new QGridLayout;
    generalGrid->addWidget(&doubleClickToPlayCheckBox, 0, 0);
    generalGrid->addWidget(&clickPlaysAllSelectedCheckBox, 1, 0);
    generalGrid->addWidget(&playToStackCheckBox, 2, 0);
    generalGrid->addWidget(&doNotDeleteArrowsInSubPhasesCheckBox, 3, 0);
    generalGrid->addWidget(&closeEmptyCardViewCheckBox, 4, 0);
    generalGrid->addWidget(&focusCardViewSearchBarCheckBox, 5, 0);
    generalGrid->addWidget(&annotateTokensCheckBox, 6, 0);
    generalGrid->addWidget(&showDragSelectionCountCheckBox, 7, 0);
    generalGrid->addWidget(&showTotalSelectionCountCheckBox, 8, 0);
    generalGrid->addWidget(&useTearOffMenusCheckBox, 9, 0);
    generalGrid->addWidget(&keepGameChatFocusCheckBox, 10, 0);

    generalGroupBox = new QGroupBox;
    generalGroupBox->setLayout(generalGrid);

    // notification settings
    notificationsEnabledCheckBox.setChecked(SettingsCache::instance().userInterface().getNotificationsEnabled());
    connect(&notificationsEnabledCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setNotificationsEnabled);
    connect(&notificationsEnabledCheckBox, &QCheckBox::QT_STATE_CHANGED, this,
            &UserInterfaceSettingsPage::setNotificationEnabled);

    specNotificationsEnabledCheckBox.setChecked(
        SettingsCache::instance().userInterface().getSpectatorNotificationsEnabled());
    specNotificationsEnabledCheckBox.setEnabled(SettingsCache::instance().userInterface().getNotificationsEnabled());
    connect(&specNotificationsEnabledCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setSpectatorNotificationsEnabled);

    buddyConnectNotificationsEnabledCheckBox.setChecked(
        SettingsCache::instance().userInterface().getBuddyConnectNotificationsEnabled());
    buddyConnectNotificationsEnabledCheckBox.setEnabled(
        SettingsCache::instance().userInterface().getNotificationsEnabled());
    connect(&buddyConnectNotificationsEnabledCheckBox, &QCheckBox::QT_STATE_CHANGED,
            &SettingsCache::instance().userInterface(), &InterfaceSettings::setBuddyConnectNotificationsEnabled);

    auto *notificationsGrid = new QGridLayout;
    notificationsGrid->addWidget(&notificationsEnabledCheckBox, 0, 0);
    notificationsGrid->addWidget(&specNotificationsEnabledCheckBox, 1, 0);
    notificationsGrid->addWidget(&buddyConnectNotificationsEnabledCheckBox, 2, 0);

    notificationsGroupBox = new QGroupBox;
    notificationsGroupBox->setLayout(notificationsGrid);

    // animation settings
    tapAnimationCheckBox.setChecked(SettingsCache::instance().cardsDisplay().getTapAnimation());
    connect(&tapAnimationCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().cardsDisplay(),
            &CardsDisplaySettings::setTapAnimation);

    arrowDrawAnimationCheckBox.setChecked(SettingsCache::instance().cardsDisplay().getArrowDrawAnimation());
    connect(&arrowDrawAnimationCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().cardsDisplay(),
            &CardsDisplaySettings::setArrowDrawAnimation);

    lifeCounterAnimationsCheckBox.setChecked(
        SettingsCache::instance().userInterface().getLifeCounterAnimationsEnabled());
    connect(&lifeCounterAnimationsCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setLifeCounterAnimationsEnabled);

    battlefieldFlashCheckBox.setChecked(SettingsCache::instance().userInterface().getBattlefieldFlashEnabled());
    connect(&battlefieldFlashCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setBattlefieldFlashEnabled);

    connect(&enableAllAnimationsButton, &QPushButton::clicked, this, &UserInterfaceSettingsPage::enableAllAnimations);
    connect(&disableAllAnimationsButton, &QPushButton::clicked, this, &UserInterfaceSettingsPage::disableAllAnimations);

    auto *animationGrid = new QGridLayout;
    animationGrid->addWidget(&enableAllAnimationsButton, 0, 0);
    animationGrid->addWidget(&disableAllAnimationsButton, 0, 1);
    animationGrid->addWidget(&tapAnimationCheckBox, 1, 0);
    animationGrid->addWidget(&arrowDrawAnimationCheckBox, 2, 0);
    animationGrid->addWidget(&lifeCounterAnimationsCheckBox, 3, 0);
    animationGrid->addWidget(&battlefieldFlashCheckBox, 4, 0);

    animationGroupBox = new QGroupBox;
    animationGroupBox->setLayout(animationGrid);

    // hover panel settings
    hoverFirstTriggerSelector.addItem(QString());
    hoverFirstTriggerSelector.addItem(QString());
    hoverFirstTriggerSelector.addItem(QString());
    hoverFirstTriggerSelector.addItem(QString());
    hoverFirstTriggerSelector.addItem(QString());
    hoverFirstTriggerSelector.setCurrentIndex(
        clampHoverTrigger(SettingsCache::instance().cardsDisplay().getHoverFirstTrigger()));
    connect(&hoverFirstTriggerSelector, &QComboBox::currentIndexChanged, &SettingsCache::instance().cardsDisplay(),
            &CardsDisplaySettings::setHoverFirstTrigger);

    hoverSecondTriggerSelector.addItem(QString());
    hoverSecondTriggerSelector.addItem(QString());
    hoverSecondTriggerSelector.addItem(QString());
    hoverSecondTriggerSelector.addItem(QString());
    hoverSecondTriggerSelector.addItem(QString());
    hoverSecondTriggerSelector.setCurrentIndex(
        clampHoverTrigger(SettingsCache::instance().cardsDisplay().getHoverSecondTrigger()));
    connect(&hoverSecondTriggerSelector, &QComboBox::currentIndexChanged, &SettingsCache::instance().cardsDisplay(),
            &CardsDisplaySettings::setHoverSecondTrigger);

    hoverFirstOpensFlyoutCheckBox.setChecked(SettingsCache::instance().cardsDisplay().getHoverFirstOpensFlyout());
    connect(&hoverFirstOpensFlyoutCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().cardsDisplay(),
            &CardsDisplaySettings::setHoverFirstOpensFlyout);

    hoverPanelOpacitySlider.setOrientation(Qt::Horizontal);
    hoverPanelOpacitySlider.setRange(CardsDisplaySettings::HoverPanelOpacityMin,
                                     CardsDisplaySettings::HoverPanelOpacityMax);
    hoverPanelOpacitySlider.setSingleStep(5);
    hoverPanelOpacitySlider.setPageStep(10);
    hoverPanelOpacitySlider.setValue(SettingsCache::instance().cardsDisplay().getHoverPanelOpacity());
    hoverPanelOpacitySpinBox.setRange(CardsDisplaySettings::HoverPanelOpacityMin,
                                      CardsDisplaySettings::HoverPanelOpacityMax);
    hoverPanelOpacitySpinBox.setSingleStep(5);
    hoverPanelOpacitySpinBox.setValue(SettingsCache::instance().cardsDisplay().getHoverPanelOpacity());
    connect(&hoverPanelOpacitySlider, &QSlider::valueChanged, &SettingsCache::instance().cardsDisplay(),
            &CardsDisplaySettings::setHoverPanelOpacity);
    connect(&hoverPanelOpacitySlider, &QSlider::valueChanged, this,
            &UserInterfaceSettingsPage::updateHoverPanelButtonBoostRange);
    connect(&hoverPanelOpacitySlider, &QSlider::valueChanged, &hoverPanelOpacitySpinBox, &QSpinBox::setValue);
    connect(&hoverPanelOpacitySpinBox, qOverload<int>(&QSpinBox::valueChanged), &hoverPanelOpacitySlider,
            &QSlider::setValue);

    hoverPanelButtonOpacityBoostSlider.setOrientation(Qt::Horizontal);
    hoverPanelButtonOpacityBoostSlider.setSingleStep(5);
    hoverPanelButtonOpacityBoostSlider.setPageStep(10);
    hoverPanelButtonOpacityBoostSpinBox.setSingleStep(5);
    connect(&hoverPanelButtonOpacityBoostSlider, &QSlider::valueChanged, &SettingsCache::instance().cardsDisplay(),
            &CardsDisplaySettings::setHoverPanelButtonOpacityBoost);
    connect(&hoverPanelButtonOpacityBoostSlider, &QSlider::valueChanged, &hoverPanelButtonOpacityBoostSpinBox,
            &QSpinBox::setValue);
    connect(&hoverPanelButtonOpacityBoostSpinBox, qOverload<int>(&QSpinBox::valueChanged),
            &hoverPanelButtonOpacityBoostSlider, &QSlider::setValue);
    updateHoverPanelButtonBoostRange();

    hoverZoomDelayBox.setRange(0, 5000);
    hoverZoomDelayBox.setSingleStep(50);
    hoverZoomDelayBox.setSuffix(" ms");
    hoverZoomDelayBox.setValue(SettingsCache::instance().cardsDisplay().getHoverZoomDelayMs());
    connect(&hoverZoomDelayBox, qOverload<int>(&QSpinBox::valueChanged), &SettingsCache::instance().cardsDisplay(),
            &CardsDisplaySettings::setHoverZoomDelayMs);

    hoverPanelDelayBox.setRange(0, 5000);
    hoverPanelDelayBox.setSingleStep(50);
    hoverPanelDelayBox.setSuffix(" ms");
    hoverPanelDelayBox.setValue(SettingsCache::instance().cardsDisplay().getHoverPanelDelayMs());
    connect(&hoverPanelDelayBox, qOverload<int>(&QSpinBox::valueChanged), &SettingsCache::instance().cardsDisplay(),
            &CardsDisplaySettings::setHoverPanelDelayMs);

    auto *hoverPanelGrid = new QGridLayout;
    hoverPanelGrid->addWidget(&hoverFirstTriggerLabel, 0, 0);
    hoverPanelGrid->addWidget(&hoverFirstTriggerSelector, 0, 1);
    hoverPanelGrid->addWidget(&hoverFirstOpensFlyoutCheckBox, 1, 0, 1, 2);
    hoverPanelGrid->addWidget(&hoverSecondTriggerLabel, 2, 0);
    hoverPanelGrid->addWidget(&hoverSecondTriggerSelector, 2, 1);
    hoverPanelGrid->addWidget(&hoverZoomDelayLabel, 3, 0);
    hoverPanelGrid->addWidget(&hoverZoomDelayBox, 3, 1);
    hoverPanelGrid->addWidget(&hoverPanelDelayLabel, 4, 0);
    hoverPanelGrid->addWidget(&hoverPanelDelayBox, 4, 1);
    hoverWheelNoteLabel.setWordWrap(true);
    hoverWheelNoteInfoButton = createSettingsInfoButton();
    auto *hoverWheelNoteLayout = QtUtils::makeLayout<QHBoxLayout>();
    hoverWheelNoteLayout->addWidget(&hoverWheelNoteLabel, 1);
    hoverWheelNoteLayout->addWidget(hoverWheelNoteInfoButton);
    hoverPanelGrid->addLayout(hoverWheelNoteLayout, 5, 0, 1, 2);

    auto *hoverPanelOpacityGrid = new QGridLayout;
    hoverPanelOpacityGrid->addWidget(&hoverPanelOpacityLabel, 0, 0);
    hoverPanelOpacityGrid->addWidget(&hoverPanelOpacitySlider, 0, 1);
    hoverPanelOpacityGrid->addWidget(&hoverPanelOpacitySpinBox, 0, 2);
    hoverPanelOpacityGrid->addWidget(&hoverPanelButtonOpacityBoostLabel, 1, 0);
    hoverPanelOpacityGrid->addWidget(&hoverPanelButtonOpacityBoostSlider, 1, 1);
    hoverPanelOpacityGrid->addWidget(&hoverPanelButtonOpacityBoostSpinBox, 1, 2);

    auto *hoverPanelLayout = new QGridLayout;
    hoverPanelLayout->addLayout(hoverPanelGrid, 0, 0);
    hoverPanelLayout->addLayout(hoverPanelOpacityGrid, 1, 0);
    connect(&hoverFirstTriggerSelector, &QComboBox::currentIndexChanged, this,
            &UserInterfaceSettingsPage::updateHoverPanelUiState);
    connect(&hoverSecondTriggerSelector, &QComboBox::currentIndexChanged, this,
            &UserInterfaceSettingsPage::updateHoverPanelUiState);
    connect(&hoverFirstOpensFlyoutCheckBox, &QCheckBox::QT_STATE_CHANGED, this,
            &UserInterfaceSettingsPage::updateHoverPanelUiState);
    updateHoverPanelUiState();

    hoverPanelGroupBox = new QGroupBox;
    // The catalog entry names this object. The settings dialog adds its "New" badge.
    hoverPanelGroupBox->setObjectName(QStringLiteral("hover-panel"));
    hoverPanelGroupBox->setLayout(hoverPanelLayout);

    // deck editor settings
    openDeckInNewTabCheckBox.setChecked(SettingsCache::instance().deckEditor().getOpenDeckInNewTab());
    connect(&openDeckInNewTabCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().deckEditor(),
            &DeckEditorSettings::setOpenDeckInNewTab);

    visualDeckEditorShowCardCountsCheckBox.setChecked(
        SettingsCache::instance().cardsDisplay().getVisualDeckEditorShowCardCounts());
    connect(&visualDeckEditorShowCardCountsCheckBox, &QCheckBox::QT_STATE_CHANGED,
            &SettingsCache::instance().cardsDisplay(), &CardsDisplaySettings::setVisualDeckEditorShowCardCounts);

    visualDeckStorageInGameCheckBox.setChecked(
        SettingsCache::instance().visualDeckStorage().getVisualDeckStorageInGame());
    connect(&visualDeckStorageInGameCheckBox, &QCheckBox::QT_STATE_CHANGED,
            &SettingsCache::instance().visualDeckStorage(), &VisualDeckStorageSettings::setVisualDeckStorageInGame);

    visualDeckStorageSelectionAnimationCheckBox.setChecked(
        SettingsCache::instance().visualDeckStorage().getVisualDeckStorageSelectionAnimation());
    connect(&visualDeckStorageSelectionAnimationCheckBox, &QCheckBox::QT_STATE_CHANGED,
            &SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::setVisualDeckStorageSelectionAnimation);

    // How a deck is drawn. The quick settings menu writes the same key, so the page
    // follows the setting instead of assuming it is the only writer.
    visualDeckStorageDeckPreviewStyleSelector.addItem(""); // these will be set in retranslateUI
    visualDeckStorageDeckPreviewStyleSelector.addItem("");
    visualDeckStorageDeckPreviewStyleSelector.setItemData(0, VisualDeckStorageSettings::DeckPreviewStyleBox);
    visualDeckStorageDeckPreviewStyleSelector.setItemData(1, VisualDeckStorageSettings::DeckPreviewStyleBanner);
    syncDeckPreviewStyleSelector(SettingsCache::instance().visualDeckStorage().getVisualDeckStorageDeckPreviewStyle());
    connect(&visualDeckStorageDeckPreviewStyleSelector, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int index) {
                SettingsCache::instance().visualDeckStorage().setVisualDeckStorageDeckPreviewStyle(
                    visualDeckStorageDeckPreviewStyleSelector.itemData(index).toInt());
            });
    connect(&SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::visualDeckStorageDeckPreviewStyleChanged, this,
            &UserInterfaceSettingsPage::syncDeckPreviewStyleSelector);

    visualDeckStoragePromptForConversionSelector.addItem(""); // these will be set in retranslateUI
    visualDeckStoragePromptForConversionSelector.addItem("");
    visualDeckStoragePromptForConversionSelector.addItem("");
    if (SettingsCache::instance().visualDeckStorage().getVisualDeckStoragePromptForConversion()) {
        visualDeckStoragePromptForConversionSelector.setCurrentIndex(visualDeckStoragePromptForConversionIndexPrompt);
    } else if (SettingsCache::instance().visualDeckStorage().getVisualDeckStorageAlwaysConvert()) {
        visualDeckStoragePromptForConversionSelector.setCurrentIndex(visualDeckStoragePromptForConversionIndexAlways);
    } else {
        visualDeckStoragePromptForConversionSelector.setCurrentIndex(visualDeckStoragePromptForConversionIndexNone);
    }
    connect(&visualDeckStoragePromptForConversionSelector, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [](int index) {
                SettingsCache::instance().visualDeckStorage().setVisualDeckStoragePromptForConversion(
                    index == visualDeckStoragePromptForConversionIndexPrompt);
                SettingsCache::instance().visualDeckStorage().setVisualDeckStorageAlwaysConvert(
                    index == visualDeckStoragePromptForConversionIndexAlways);
            });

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
    commanderSpellbookIntegrationUseOfficialBracketNamesExplainer.setEnabled(false);

    // Add items with userData = internal enum
    commanderSpellbookIntegrationEnabledSelector.addItem(tr("Disabled"),
                                                         commanderSpellbookIntegrationEnabledIndexDisabled);
    commanderSpellbookIntegrationEnabledSelector.addItem(tr("Enabled"),
                                                         commanderSpellbookIntegrationEnabledIndexEnabled);
    commanderSpellbookIntegrationEnabledSelector.addItem(tr("Automatic"),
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

    commanderSpellbookIntegrationBracketNamingSelector.addItem(
        tr("CommanderSpellbook bracket names")); // index 0 = false
    commanderSpellbookIntegrationBracketNamingSelector.addItem(
        tr("Official Commander bracket names (approximate)")); // index 1 = true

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
    deckEditorGrid->addWidget(&visualDeckStorageInGameCheckBox, 2, 0);
    deckEditorGrid->addWidget(&visualDeckStorageSelectionAnimationCheckBox, 3, 0);
    deckEditorGrid->addWidget(&visualDeckStorageDeckPreviewStyleLabel, 4, 0);
    deckEditorGrid->addWidget(&visualDeckStorageDeckPreviewStyleSelector, 4, 1);
    deckEditorGrid->addWidget(&visualDeckStoragePromptForConversionLabel, 5, 0);
    deckEditorGrid->addWidget(&visualDeckStoragePromptForConversionSelector, 5, 1);
    deckEditorGrid->addWidget(&defaultDeckEditorTypeLabel, 6, 0);
    deckEditorGrid->addWidget(&defaultDeckEditorTypeSelector, 6, 1);
    deckEditorGrid->addWidget(&vdeStartupTabLabel, 7, 0);
    deckEditorGrid->addWidget(&vdeStartupTabSelector, 7, 1);
    deckEditorGrid->addWidget(&commanderSpellbookIntegrationEnabledLabel, 8, 0);
    deckEditorGrid->addWidget(&commanderSpellbookIntegrationEnabledSelector, 8, 1);
    deckEditorGrid->addWidget(labelWidget, 9, 0);
    deckEditorGrid->addWidget(&commanderSpellbookIntegrationBracketNamingSelector, 9, 1);

    deckEditorGroupBox = new QGroupBox;
    // The catalog entry names this object. The settings dialog adds its "New" badge.
    deckEditorGroupBox->setObjectName(QStringLiteral("deck-editor"));
    deckEditorGroupBox->setLayout(deckEditorGrid);

    // replay settings
    rewindBufferingMsBox.setRange(0, 9999);
    rewindBufferingMsBox.setValue(SettingsCache::instance().userInterface().getRewindBufferingMs());
    connect(&rewindBufferingMsBox, qOverload<int>(&QSpinBox::valueChanged), &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setRewindBufferingMs);

    auto *replayGrid = new QGridLayout;
    replayGrid->addWidget(&rewindBufferingMsLabel, 0, 0, 1, 1);
    replayGrid->addWidget(&rewindBufferingMsBox, 0, 1, 1, 1);

    replayGroupBox = new QGroupBox;
    replayGroupBox->setLayout(replayGrid);

    // putting it all together
    auto *mainLayout = new QVBoxLayout;
    mainLayout->addWidget(generalGroupBox);
    mainLayout->addWidget(notificationsGroupBox);
    mainLayout->addWidget(animationGroupBox);
    mainLayout->addWidget(hoverPanelGroupBox);
    mainLayout->addWidget(deckEditorGroupBox);
    mainLayout->addWidget(replayGroupBox);
    mainLayout->addStretch();

    setLayout(mainLayout);

    connect(&SettingsCache::instance().personal(), &PersonalSettings::langChanged, this,
            &UserInterfaceSettingsPage::retranslateUi);
    retranslateUi();
}

void UserInterfaceSettingsPage::setNotificationEnabled(QT_STATE_CHANGED_T i)
{
    specNotificationsEnabledCheckBox.setEnabled(i != 0);
    buddyConnectNotificationsEnabledCheckBox.setEnabled(i != 0);
    if (i == 0) {
        specNotificationsEnabledCheckBox.setChecked(false);
        buddyConnectNotificationsEnabledCheckBox.setChecked(false);
    }
}

void UserInterfaceSettingsPage::enableAllAnimations()
{
    tapAnimationCheckBox.setChecked(true);
    arrowDrawAnimationCheckBox.setChecked(true);
    lifeCounterAnimationsCheckBox.setChecked(true);
    battlefieldFlashCheckBox.setChecked(true);
}

void UserInterfaceSettingsPage::disableAllAnimations()
{
    tapAnimationCheckBox.setChecked(false);
    arrowDrawAnimationCheckBox.setChecked(false);
    lifeCounterAnimationsCheckBox.setChecked(false);
    battlefieldFlashCheckBox.setChecked(false);
}

void UserInterfaceSettingsPage::updateCommanderSpellbookUiState()
{
    const int mode = SettingsCache::instance().deckEditor().getCommanderSpellbookIntegrationEnabled();

    const bool enabled = mode != commanderSpellbookIntegrationEnabledIndexDisabled &&
                         mode != commanderSpellbookIntegrationEnabledIndexUnprompted;

    commanderSpellbookIntegrationBracketNamingSelector.setEnabled(enabled);
    commanderSpellbookIntegrationUseOfficialBracketNamesExplainer.setEnabled(enabled);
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

void UserInterfaceSettingsPage::updateHoverPanelUiState()
{
    const auto hoverTrigger = CardsDisplaySettings::HoverPanelTriggerHover;
    const auto wheelTrigger = CardsDisplaySettings::HoverPanelTriggerWheel;
    const auto offTrigger = CardsDisplaySettings::HoverPanelTriggerOff;
    const int firstTrigger = hoverFirstTriggerSelector.currentIndex();
    const int secondTrigger = hoverSecondTriggerSelector.currentIndex();
    // The dwell drives the first stage when the first trigger hovers, or the full panel
    // directly when only the second trigger hovers.
    const bool hoverBound = firstTrigger == hoverTrigger || secondTrigger == hoverTrigger;
    hoverZoomDelayLabel.setVisible(hoverBound);
    hoverZoomDelayBox.setVisible(hoverBound);
    // A hover second stage sharing the first trigger advances by repeat contact, not a timer.
    const bool panelDelayUsed = secondTrigger == hoverTrigger && firstTrigger != hoverTrigger;
    hoverPanelDelayLabel.setVisible(panelDelayUsed);
    hoverPanelDelayBox.setVisible(panelDelayUsed);
    // The fly-out only exists as the first stage.
    const bool firstOn = firstTrigger != offTrigger;
    hoverFirstOpensFlyoutCheckBox.setEnabled(firstOn);
    // The wheel trigger consumes wheel events over cards, so the board cannot scroll there.
    const bool wheelBound = firstTrigger == wheelTrigger || secondTrigger == wheelTrigger;
    hoverWheelNoteLabel.setVisible(wheelBound);
    hoverWheelNoteInfoButton->setVisible(wheelBound);
}

void UserInterfaceSettingsPage::updateHoverPanelButtonBoostRange()
{
    // The boost only fills the remaining transparency: it can never push the
    // button opacity past fully opaque, so the maximum shrinks with the panel opacity.
    const int maxBoost = CardsDisplaySettings::HoverPanelOpacityMax - hoverPanelOpacitySlider.value();
    const int storedBoost = SettingsCache::instance().cardsDisplay().getHoverPanelButtonOpacityBoost();
    const QSignalBlocker sliderBlocker(hoverPanelButtonOpacityBoostSlider);
    const QSignalBlocker spinBoxBlocker(&hoverPanelButtonOpacityBoostSpinBox);
    hoverPanelButtonOpacityBoostSlider.setRange(CardsDisplaySettings::HoverPanelButtonOpacityBoostMin, maxBoost);
    hoverPanelButtonOpacityBoostSlider.setValue(qMin(storedBoost, maxBoost));
    hoverPanelButtonOpacityBoostSlider.setEnabled(maxBoost > 0);
    hoverPanelButtonOpacityBoostSpinBox.setRange(CardsDisplaySettings::HoverPanelButtonOpacityBoostMin, maxBoost);
    hoverPanelButtonOpacityBoostSpinBox.setValue(qMin(storedBoost, maxBoost));
    hoverPanelButtonOpacityBoostSpinBox.setEnabled(maxBoost > 0);
}

void UserInterfaceSettingsPage::syncDeckPreviewStyleSelector(int style)
{
    // The quick settings menu writes the same key; select the matching item without
    // echoing the write back through the setter.
    const QSignalBlocker blocker(visualDeckStorageDeckPreviewStyleSelector);
    for (int i = 0; i < visualDeckStorageDeckPreviewStyleSelector.count(); ++i) {
        if (visualDeckStorageDeckPreviewStyleSelector.itemData(i).toInt() == style) {
            visualDeckStorageDeckPreviewStyleSelector.setCurrentIndex(i);
            return;
        }
    }
}

void UserInterfaceSettingsPage::retranslateUi()
{
    generalGroupBox->setTitle(tr("General interface settings"));
    doubleClickToPlayCheckBox.setText(tr("&Double-click cards to play them (instead of single-click)"));
    clickPlaysAllSelectedCheckBox.setText(tr("&Clicking plays all selected cards (instead of just the clicked card)"));
    playToStackCheckBox.setText(tr("&Play all nonlands onto the stack (not the battlefield) by default"));
    doNotDeleteArrowsInSubPhasesCheckBox.setText(tr("Do not delete &arrows inside of subphases"));
    closeEmptyCardViewCheckBox.setText(tr("Close card view window when last card is removed"));
    focusCardViewSearchBarCheckBox.setText(tr("Auto focus search bar when card view window is opened"));
    annotateTokensCheckBox.setText(tr("Annotate card text on tokens"));
    showDragSelectionCountCheckBox.setText(tr("Show selection count during drag selection"));
    showTotalSelectionCountCheckBox.setText(tr("Show total selection count"));
    useTearOffMenusCheckBox.setText(tr("Use tear-off menus, allowing right click menus to persist on screen"));
    keepGameChatFocusCheckBox.setText(
        tr("Keep game chat focused when clicking in game (Note: disables card view search bar)"));

    notificationsGroupBox->setTitle(tr("Notifications settings"));
    notificationsEnabledCheckBox.setText(tr("Enable notifications in taskbar"));
    specNotificationsEnabledCheckBox.setText(tr("Notify in the taskbar for game events while you are spectating"));
    buddyConnectNotificationsEnabledCheckBox.setText(tr("Notify in the taskbar when users in your buddy list connect"));

    animationGroupBox->setTitle(tr("Animation settings"));
    enableAllAnimationsButton.setText(tr("&Enable all animations"));
    disableAllAnimationsButton.setText(tr("&Disable all animations"));
    tapAnimationCheckBox.setText(tr("&Tap/untap animation"));
    arrowDrawAnimationCheckBox.setText(tr("&Arrow draw animation"));
    lifeCounterAnimationsCheckBox.setText(tr("Life counter flash"));
    battlefieldFlashCheckBox.setText(tr("Battlefield flash on damage"));

    hoverPanelGroupBox->setTitle(tr("Hover panel settings"));
    hoverFirstTriggerLabel.setText(tr("First trigger:"));
    hoverSecondTriggerLabel.setText(tr("Second trigger:"));
    for (auto *selector : {&hoverFirstTriggerSelector, &hoverSecondTriggerSelector}) {
        selector->setItemText(CardsDisplaySettings::HoverPanelTriggerHover, tr("Hover"));
        selector->setItemText(CardsDisplaySettings::HoverPanelTriggerRightClick, tr("Right-click"));
        selector->setItemText(CardsDisplaySettings::HoverPanelTriggerWheel, tr("Mouse wheel"));
        selector->setItemText(CardsDisplaySettings::HoverPanelTriggerShortcut, tr("Keyboard shortcut"));
        selector->setItemText(CardsDisplaySettings::HoverPanelTriggerOff, tr("Off"));
    }
    hoverFirstTriggerLabel.setToolTip(tr("What zooms the card or opens the compact fly-out the first time."));
    associateSettingsLabel(&hoverFirstTriggerLabel, &hoverFirstTriggerSelector);
    hoverSecondTriggerLabel.setToolTip(
        tr("What opens the full panel. Repeating the first trigger also opens it when both share one."));
    associateSettingsLabel(&hoverSecondTriggerLabel, &hoverSecondTriggerSelector);
    hoverFirstOpensFlyoutCheckBox.setText(tr("First trigger opens a compact fly-out instead of zooming the card"));
    hoverFirstOpensFlyoutCheckBox.setToolTip(
        tr("Unchecked: the first trigger only zooms the card; the second trigger opens the full panel."));
    hoverPanelOpacityLabel.setText(tr("Panel opacity:"));
    hoverPanelOpacitySlider.setToolTip(
        tr("Background opacity of the hover panel. Labels stay opaque; buttons add the boost below."));
    associateSettingsLabel(&hoverPanelOpacityLabel, &hoverPanelOpacitySlider);
    hoverPanelOpacitySpinBox.setAccessibleName(tr("Panel opacity percentage"));
    hoverPanelOpacitySpinBox.setToolTip(hoverPanelOpacitySlider.toolTip());
    hoverPanelOpacitySpinBox.setSuffix(tr("%"));
    hoverPanelButtonOpacityBoostLabel.setText(tr("Button opacity boost:"));
    hoverPanelButtonOpacityBoostSlider.setToolTip(
        tr("Extra opacity added to the panel opacity for the buttons. The maximum is the remaining transparency up to "
           "fully opaque."));
    associateSettingsLabel(&hoverPanelButtonOpacityBoostLabel, &hoverPanelButtonOpacityBoostSlider);
    hoverPanelButtonOpacityBoostSpinBox.setAccessibleName(tr("Button opacity boost percentage"));
    hoverPanelButtonOpacityBoostSpinBox.setToolTip(hoverPanelButtonOpacityBoostSlider.toolTip());
    hoverPanelButtonOpacityBoostSpinBox.setPrefix(tr("+"));
    hoverPanelButtonOpacityBoostSpinBox.setSuffix(tr("%"));
    hoverZoomDelayLabel.setText(tr("Hover delay before first trigger:"));
    associateSettingsLabel(&hoverZoomDelayLabel, &hoverZoomDelayBox);
    hoverPanelDelayLabel.setText(tr("Hover delay before full panel:"));
    associateSettingsLabel(&hoverPanelDelayLabel, &hoverPanelDelayBox);
    hoverWheelNoteLabel.setText(tr("Mouse wheel over cards zooms the panel instead of scrolling."));
    updateSettingsInfoButton(
        hoverWheelNoteInfoButton, tr("Mouse wheel and the hover panel"),
        tr("When a mouse wheel trigger is active, the wheel over cards changes the hover panel instead of scrolling "
           "the board. Scroll up to zoom back out."));

    deckEditorGroupBox->setTitle(tr("Deck editor/storage settings"));
    openDeckInNewTabCheckBox.setText(tr("Open deck in new tab by default"));
    visualDeckEditorShowCardCountsCheckBox.setText(tr("Show card counts in Visual Deck Editor"));
    visualDeckStorageInGameCheckBox.setText(tr("Use visual deck storage in game lobby"));
    visualDeckStorageSelectionAnimationCheckBox.setText(tr("Use selection animation for Visual Deck Storage"));
    visualDeckStorageDeckPreviewStyleLabel.setText(tr("Deck preview style"));
    visualDeckStorageDeckPreviewStyleSelector.setItemText(0, tr("Deck box"));
    visualDeckStorageDeckPreviewStyleSelector.setItemText(1, tr("Banner (name over art)"));
    visualDeckStorageDeckPreviewStyleSelector.setToolTip(
        tr("Deck box: the deck name and card count sit on a lid above the artwork. "
           "Banner (name over art): the deck name is painted over the artwork."));
    visualDeckStoragePromptForConversionLabel.setText(
        tr("When adding a tag in the visual deck storage to a .txt deck:"));
    visualDeckStoragePromptForConversionSelector.setItemText(visualDeckStoragePromptForConversionIndexNone,
                                                             tr("Do nothing"));
    visualDeckStoragePromptForConversionSelector.setItemText(visualDeckStoragePromptForConversionIndexPrompt,
                                                             tr("Ask to convert to .cod"));
    visualDeckStoragePromptForConversionSelector.setItemText(visualDeckStoragePromptForConversionIndexAlways,
                                                             tr("Always convert to .cod"));
    defaultDeckEditorTypeLabel.setText(tr("Default deck editor type"));
    defaultDeckEditorTypeSelector.setItemText(TabSupervisor::ClassicDeckEditor, tr("Classic Deck Editor"));
    defaultDeckEditorTypeSelector.setItemText(TabSupervisor::VisualDeckEditor, tr("Visual Deck Editor"));
    vdeStartupTabLabel.setText(tr("Visual deck editor startup tab"));
    vdeStartupTabSelector.setItemText(VdeStartupTabContext, tr("Context"));
    vdeStartupTabSelector.setItemText(VdeStartupTabDeckDisplay, tr("Deck display"));
    vdeStartupTabSelector.setItemText(VdeStartupTabDatabaseDisplay, tr("Database display"));
    vdeStartupTabSelector.setToolTip(
        tr("Context mode: New decks open on the database display, existing decks open on the deck view."));

    commanderSpellbookIntegrationEnabledLabel.setText(
        tr("CommanderSpellbook integration to estimate commander bracket"));
    commanderSpellbookIntegrationEnabledSelector.setItemText(commanderSpellbookIntegrationEnabledIndexDisabled,
                                                             tr("Disabled"));
    commanderSpellbookIntegrationEnabledSelector.setItemText(commanderSpellbookIntegrationEnabledIndexEnabled,
                                                             tr("Enabled"));
    commanderSpellbookIntegrationEnabledSelector.setItemText(commanderSpellbookIntegrationEnabledIndexAutomatic,
                                                             tr("Automatic"));
    commanderSpellbookIntegrationUseOfficialBracketNamesLabel.setText(tr("Bracket naming"));
    commanderSpellbookIntegrationBracketNamingSelector.setItemText(
        0, CommanderBracketNames::CommanderSpellbookBracketNames);
    commanderSpellbookIntegrationBracketNamingSelector.setItemText(
        1, CommanderBracketNames::OfficialCommanderBracketNames);
    commanderSpellbookIntegrationUseOfficialBracketNamesExplainer.setToolTip(CommanderBracketNames::Explainer);

    replayGroupBox->setTitle(tr("Replay settings"));
    rewindBufferingMsLabel.setText(tr("Buffer time for backwards skip via shortcut:"));
    associateSettingsLabel(&rewindBufferingMsLabel, &rewindBufferingMsBox);
    rewindBufferingMsBox.setSuffix(tr(" ms"));
}
