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
    void updateHoverPanelUiState();
    void updateHoverPanelButtonBoostRange();
    void showShortcutsChanged(QT_STATE_CHANGED_T enabled);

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
    QLabel hoverPanelOpacityLabel;
    QSlider hoverPanelOpacitySlider;
    QSpinBox hoverPanelOpacitySpinBox;
    QLabel hoverPanelButtonOpacityBoostLabel;
    QSlider hoverPanelButtonOpacityBoostSlider;
    QSpinBox hoverPanelButtonOpacityBoostSpinBox;
    QLabel hoverZoomDelayLabel;
    QSpinBox hoverZoomDelayBox;
    QLabel hoverPanelDelayLabel;
    QSpinBox hoverPanelDelayBox;
    QLabel hoverWheelNoteLabel;
    QToolButton *hoverWheelNoteInfoButton = nullptr;

    QCheckBox horizontalHandCheckBox;
    QCheckBox leftJustifiedHandCheckBox;

    QCheckBox invertVerticalCoordinateCheckBox;
    QLabel minPlayersForMultiColumnLayoutLabel;
    QSpinBox minPlayersForMultiColumnLayoutEdit;

    QCheckBox showShortcutsCheckBox;
    QCheckBox showGameSelectorFilterToolbarCheckBox;

    QLabel rewindBufferingMsLabel;
    QSpinBox rewindBufferingMsBox;

    QGroupBox *generalGroupBox;
    QGroupBox *handGroupBox;
    QGroupBox *tableGroupBox;
    QGroupBox *hoverPanelGroupBox;
    QGroupBox *animationGroupBox;
    QGroupBox *menuGroupBox;
    QGroupBox *notificationsGroupBox;
    QGroupBox *replayGroupBox;

public:
    UserInterfaceSettingsPage();
    void retranslateUi() override;
};

#endif // COCKATRICE_USER_INTERFACE_SETTINGS_PAGE_H
