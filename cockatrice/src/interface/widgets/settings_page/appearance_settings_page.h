#ifndef COCKATRICE_APPEARANCE_SETTINGS_PAGE_H
#define COCKATRICE_APPEARANCE_SETTINGS_PAGE_H

#include "../utility/segmented_choice_widget.h"
#include "abstract_settings_page.h"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QList>
#include <QPushButton>
#include <QSpinBox>
#include <libcockatrice/utility/macros.h>
#include <qtmetamacros.h>

class ColorButton;
class QGroupBox;
class QToolButton;

class AppearanceSettingsPage : public AbstractSettingsPage
{
    Q_OBJECT
private slots:
    void themeBoxChanged(int index);
    void openThemeLocation();
    void editPalette();
    void updateHomeTabSettingsVisibility();
    void updateStyleWarning();
    void styleComboChanged(int index);
    void overrideAllCardArtWithPersonalPreferenceToggled(QT_STATE_CHANGED_T enabled);

    void cardViewInitialRowsMaxChanged(int value);
    void cardViewExpandedRowsMaxChanged(int value);
    void openPlaymatCollectionDialog();

private:
    QLabel themeLabel;
    QComboBox themeBox;
    QPushButton openThemeButton;
    QLabel schemeComboLabel;
    SegmentedChoiceWidget schemeSelector;
    QLabel styleComboLabel;
    QComboBox styleCombo;
    QLabel styleWarningLabel;
    QToolButton *styleWarningInfoButton = nullptr;
    QPushButton editPaletteButton;
    QString previousStyle;

    QLabel homeTabBackgroundSourceLabel;
    QComboBox homeTabBackgroundSourceBox;
    QLabel homeTabBackgroundShuffleFrequencyLabel;
    QSpinBox homeTabBackgroundShuffleFrequencySpinBox;
    QCheckBox homeTabDisplayCardNameCheckBox;
    QCheckBox homeTabBackgroundDimCheckBox;
    QLabel homeTabButtonColorSourceLabel;
    QComboBox homeTabButtonColorSourceBox;

    QLabel playmatVisibilityLabel;
    QComboBox playmatVisibilityCombo;
    QLabel playmatModeLabel;
    QComboBox playmatModeCombo;
    QLabel playmatDefaultLabel;
    QPushButton playmatDefaultEditButton;

    QCheckBox styleUserListCheckBox;

    QCheckBox overrideAllCardArtWithPersonalPreferenceCheckBox;
    QCheckBox bumpSetsWithCardsInDeckToTopCheckBox;

    QCheckBox displayCardNamesCheckBox;
    QCheckBox autoRotateSidewaysLayoutCardsCheckBox;
    QCheckBox cardScalingCheckBox;
    QCheckBox roundCardCornersCheckBox;

    QLabel verticalCardOverlapPercentLabel;
    QSpinBox verticalCardOverlapPercentBox;
    QLabel cardViewInitialRowsMaxLabel;
    QSpinBox cardViewInitialRowsMaxBox;
    QLabel cardViewExpandedRowsMaxLabel;
    QSpinBox cardViewExpandedRowsMaxBox;

    QList<QLabel *> cardCounterNames;
    QList<ColorButton *> cardCounterColorButtons;

    QGroupBox *themeGroupBox;
    QGroupBox *homeTabGroupBox;
    QGroupBox *playmatGroupBox;
    QGroupBox *stylingGroupBox;
    QGroupBox *printingsGroupBox;
    QGroupBox *cardsGroupBox;
    QGroupBox *cardLayoutGroupBox;
    QGroupBox *cardCountersGroupBox;

public:
    AppearanceSettingsPage();
    void retranslateUi() override;
};

#endif // COCKATRICE_APPEARANCE_SETTINGS_PAGE_H
