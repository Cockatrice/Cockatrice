#include "visual_deck_storage_settings_page.h"

#include "../../../client/settings/cache_settings.h"
#include "settings_ui_helpers.h"

#include <QCoreApplication>
#include <QGridLayout>
#include <QGroupBox>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QtGlobal>
#include <libcockatrice/settings/personal_settings.h>
#include <libcockatrice/settings/visual_deck_storage_settings.h>
#include <libcockatrice/utility/macros.h>
#include <libcockatrice/utility/qt_utils.h>
#include <qnamespace.h>

enum visualDeckStoragePromptForConversionIndex
{
    visualDeckStoragePromptForConversionIndexNone,
    visualDeckStoragePromptForConversionIndexPrompt,
    visualDeckStoragePromptForConversionIndexAlways
};

VisualDeckStorageSettingsPage::VisualDeckStorageSettingsPage()
{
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
            &VisualDeckStorageSettingsPage::syncDeckPreviewStyleSelector);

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

    auto *visualDeckStorageGrid = new QGridLayout;
    visualDeckStorageGrid->addWidget(&visualDeckStorageInGameCheckBox, 0, 0);
    visualDeckStorageGrid->addWidget(&visualDeckStorageSelectionAnimationCheckBox, 1, 0);
    visualDeckStorageGrid->addWidget(&visualDeckStorageDeckPreviewStyleLabel, 2, 0);
    visualDeckStorageGrid->addWidget(&visualDeckStorageDeckPreviewStyleSelector, 2, 1);
    visualDeckStorageGrid->addWidget(&visualDeckStoragePromptForConversionLabel, 3, 0);
    visualDeckStorageGrid->addWidget(&visualDeckStoragePromptForConversionSelector, 3, 1);

    visualDeckStorageGroupBox = new QGroupBox;
    visualDeckStorageGroupBox->setObjectName(QStringLiteral("visual-deck-storage"));
    visualDeckStorageGroupBox->setLayout(visualDeckStorageGrid);

    // putting it all together
    auto *mainLayout = QtUtils::makeLayout<QVBoxLayout>();
    mainLayout->addWidget(visualDeckStorageGroupBox);
    mainLayout->addStretch();

    setLayout(mainLayout);

    connect(&SettingsCache::instance().personal(), &PersonalSettings::langChanged, this,
            &VisualDeckStorageSettingsPage::retranslateUi);
    retranslateUi();
}

void VisualDeckStorageSettingsPage::syncDeckPreviewStyleSelector(int style)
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

void VisualDeckStorageSettingsPage::retranslateUi()
{
    visualDeckStorageGroupBox->setTitle(
        QCoreApplication::translate("UserInterfaceSettingsPage", "Visual Deck Storage settings"));
    visualDeckStorageInGameCheckBox.setText(
        QCoreApplication::translate("UserInterfaceSettingsPage", "Use visual deck storage in game lobby"));
    visualDeckStorageSelectionAnimationCheckBox.setText(
        QCoreApplication::translate("UserInterfaceSettingsPage", "Use selection animation for Visual Deck Storage"));
    visualDeckStorageDeckPreviewStyleLabel.setText(
        QCoreApplication::translate("UserInterfaceSettingsPage", "Deck preview style"));
    associateSettingsLabel(&visualDeckStorageDeckPreviewStyleLabel, &visualDeckStorageDeckPreviewStyleSelector);
    visualDeckStorageDeckPreviewStyleSelector.setItemText(
        0, QCoreApplication::translate("UserInterfaceSettingsPage", "Deck box"));
    visualDeckStorageDeckPreviewStyleSelector.setItemText(
        1, QCoreApplication::translate("UserInterfaceSettingsPage", "Banner (name over art)"));
    visualDeckStorageDeckPreviewStyleSelector.setToolTip(QCoreApplication::translate(
        "UserInterfaceSettingsPage", "Deck box: the deck name and card count sit on a lid above the artwork. "
                                     "Banner (name over art): the deck name is painted over the artwork."));
    visualDeckStoragePromptForConversionLabel.setText(QCoreApplication::translate(
        "UserInterfaceSettingsPage", "When adding a tag in the visual deck storage to a .txt deck:"));
    associateSettingsLabel(&visualDeckStoragePromptForConversionLabel, &visualDeckStoragePromptForConversionSelector);
    visualDeckStoragePromptForConversionSelector.setItemText(
        visualDeckStoragePromptForConversionIndexNone,
        QCoreApplication::translate("UserInterfaceSettingsPage", "Do nothing"));
    visualDeckStoragePromptForConversionSelector.setItemText(
        visualDeckStoragePromptForConversionIndexPrompt,
        QCoreApplication::translate("UserInterfaceSettingsPage", "Ask to convert to .cod"));
    visualDeckStoragePromptForConversionSelector.setItemText(
        visualDeckStoragePromptForConversionIndexAlways,
        QCoreApplication::translate("UserInterfaceSettingsPage", "Always convert to .cod"));
}
