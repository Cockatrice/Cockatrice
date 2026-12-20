#ifndef COCKATRICE_USER_INTERFACE_SETTINGS_PAGE_H
#define COCKATRICE_USER_INTERFACE_SETTINGS_PAGE_H

#include "abstract_settings_page.h"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QToolButton>
#include <libcockatrice/utility/macros.h>
#include <qtmetamacros.h>

class QGroupBox;

class UserInterfaceSettingsPage : public AbstractSettingsPage
{
    Q_OBJECT
private slots:
    void setNotificationEnabled(QT_STATE_CHANGED_T);
    void enableAllAnimations();
    void disableAllAnimations();
    void updateCommanderSpellbookUiState();
    void updateHoverPanelUiState();
    void updateHoverSizeValueLabels();
    void syncDeckPreviewStyleSelector(int style);

private:
    QCheckBox doubleClickToPlayCheckBox;
    QCheckBox clickPlaysAllSelectedCheckBox;
    QCheckBox playToStackCheckBox;
    QCheckBox doNotDeleteArrowsInSubPhasesCheckBox;
    QCheckBox closeEmptyCardViewCheckBox;
    QCheckBox focusCardViewSearchBarCheckBox;
    QCheckBox annotateTokensCheckBox;
    QCheckBox showDragSelectionCountCheckBox;
    QCheckBox showTotalSelectionCountCheckBox;
    QCheckBox useTearOffMenusCheckBox;
    QCheckBox keepGameChatFocusCheckBox;

    QCheckBox notificationsEnabledCheckBox;
    QCheckBox specNotificationsEnabledCheckBox;
    QCheckBox buddyConnectNotificationsEnabledCheckBox;

    QPushButton enableAllAnimationsButton;
    QPushButton disableAllAnimationsButton;
    QCheckBox tapAnimationCheckBox;
    QCheckBox arrowDrawAnimationCheckBox;
    QCheckBox lifeCounterAnimationsCheckBox;
    QCheckBox battlefieldFlashCheckBox;

    QLabel hoverFirstTriggerLabel;
    QComboBox hoverFirstTriggerSelector;
    QCheckBox hoverFirstOpensFlyoutCheckBox;
    QLabel hoverSecondTriggerLabel;
    QComboBox hoverSecondTriggerSelector;
    QLabel hoverFlyoutWidthLabel;
    QSlider hoverFlyoutWidthSlider;
    QLabel hoverFlyoutWidthValueLabel;
    QLabel hoverFlyoutHeightLabel;
    QSlider hoverFlyoutHeightSlider;
    QLabel hoverFlyoutHeightValueLabel;
    QLabel hoverZoomWidthLabel;
    QSlider hoverZoomWidthSlider;
    QLabel hoverZoomWidthValueLabel;
    QLabel hoverZoomHeightLabel;
    QSlider hoverZoomHeightSlider;
    QLabel hoverZoomHeightValueLabel;
    QLabel hoverZoomDelayLabel;
    QSpinBox hoverZoomDelayBox;
    QLabel hoverPanelDelayLabel;
    QSpinBox hoverPanelDelayBox;
    QLabel hoverWheelNoteLabel;

    QCheckBox openDeckInNewTabCheckBox;
    QLabel visualDeckStoragePromptForConversionLabel;
    QComboBox visualDeckStoragePromptForConversionSelector;
    QCheckBox visualDeckStorageInGameCheckBox;
    QCheckBox visualDeckStorageSelectionAnimationCheckBox;
    QLabel visualDeckStorageDeckPreviewStyleLabel;
    QComboBox visualDeckStorageDeckPreviewStyleSelector;
    QCheckBox visualDeckEditorShowCardCountsCheckBox;
    QLabel defaultDeckEditorTypeLabel;
    QComboBox defaultDeckEditorTypeSelector;
    QLabel vdeStartupTabLabel;
    QComboBox vdeStartupTabSelector;
    QLabel commanderSpellbookIntegrationEnabledLabel;
    QComboBox commanderSpellbookIntegrationEnabledSelector;
    QLabel commanderSpellbookIntegrationUseOfficialBracketNamesLabel;
    QToolButton commanderSpellbookIntegrationUseOfficialBracketNamesExplainer;
    QComboBox commanderSpellbookIntegrationBracketNamingSelector;

    QLabel rewindBufferingMsLabel;
    QSpinBox rewindBufferingMsBox;

    QGroupBox *generalGroupBox;
    QGroupBox *notificationsGroupBox;
    QGroupBox *animationGroupBox;
    QGroupBox *hoverPanelGroupBox;
    QGroupBox *deckEditorGroupBox;
    QGroupBox *replayGroupBox;

public:
    UserInterfaceSettingsPage();
    void retranslateUi() override;
};

#endif // COCKATRICE_USER_INTERFACE_SETTINGS_PAGE_H
