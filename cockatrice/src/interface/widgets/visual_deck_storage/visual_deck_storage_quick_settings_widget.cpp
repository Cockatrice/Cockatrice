#include "visual_deck_storage_quick_settings_widget.h"

#include "../../../client/settings/cache_settings.h"
#include "../cards/card_size_widget.h"
#include "../quick_settings/settings_button_widget.h"
#include "libcockatrice/utility/macros.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDebug>
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QVariant>
#include <QWidget>
#include <QtGlobal>
#include <libcockatrice/settings/cards_display_settings.h>
#include <libcockatrice/settings/personal_settings.h>
#include <libcockatrice/settings/visual_deck_storage_settings.h>
#include <qnamespace.h>

VisualDeckStorageQuickSettingsWidget::VisualDeckStorageQuickSettingsWidget(QWidget *parent)
    : SettingsButtonWidget(parent)
{
    // show folders checkbox
    showFoldersCheckBox = new QCheckBox(this);
    showFoldersCheckBox->setChecked(SettingsCache::instance().visualDeckStorage().getVisualDeckStorageShowFolders());
    connect(showFoldersCheckBox, &QCheckBox::QT_STATE_CHANGED, this,
            &VisualDeckStorageQuickSettingsWidget::showFoldersChanged);
    connect(showFoldersCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::setVisualDeckStorageShowFolders);

    // show tag filter widget checkbox
    showTagFilterCheckBox = new QCheckBox(this);
    showTagFilterCheckBox->setChecked(
        SettingsCache::instance().visualDeckStorage().getVisualDeckStorageShowTagFilter());
    connect(showTagFilterCheckBox, &QCheckBox::QT_STATE_CHANGED, this,
            &VisualDeckStorageQuickSettingsWidget::showTagFilterChanged);
    connect(showTagFilterCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::setVisualDeckStorageShowTagFilter);
    connect(&SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::visualDeckStorageShowTagFilterChanged, this, [this](const bool enabled) {
                if (showTagFilterCheckBox->isChecked() == enabled) {
                    return;
                }
                const QSignalBlocker blocker(showTagFilterCheckBox);
                showTagFilterCheckBox->setChecked(enabled);
            });

    // show color identity on DeckPreviewWidget checkbox
    showColorIdentityCheckBox = new QCheckBox(this);
    showColorIdentityCheckBox->setChecked(
        SettingsCache::instance().visualDeckStorage().getVisualDeckStorageShowColorIdentity());
    connect(showColorIdentityCheckBox, &QCheckBox::QT_STATE_CHANGED, this,
            &VisualDeckStorageQuickSettingsWidget::showColorIdentityChanged);
    connect(showColorIdentityCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::setVisualDeckStorageShowColorIdentity);

    // show tags on DeckPreviewWidget checkbox
    showTagsOnDeckPreviewsCheckBox = new QCheckBox(this);
    showTagsOnDeckPreviewsCheckBox->setChecked(
        SettingsCache::instance().visualDeckStorage().getVisualDeckStorageShowTagsOnDeckPreviews());
    connect(showTagsOnDeckPreviewsCheckBox, &QCheckBox::QT_STATE_CHANGED, this,
            &VisualDeckStorageQuickSettingsWidget::showTagsOnDeckPreviewsChanged);
    connect(showTagsOnDeckPreviewsCheckBox, &QCheckBox::QT_STATE_CHANGED,
            &SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::setVisualDeckStorageShowTagsOnDeckPreviews);

    // show upload time on DeckPreviewWidget checkbox
    showUploadTimeCheckBox = new QCheckBox(this);
    showUploadTimeCheckBox->setChecked(
        SettingsCache::instance().visualDeckStorage().getVisualDeckStorageShowUploadTime());
    connect(showUploadTimeCheckBox, &QCheckBox::QT_STATE_CHANGED, this,
            &VisualDeckStorageQuickSettingsWidget::showUploadTimeChanged);
    connect(showUploadTimeCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::setVisualDeckStorageShowUploadTime);

    // show banner card selector checkbox
    showBannerCardComboBoxCheckBox = new QCheckBox(this);
    showBannerCardComboBoxCheckBox->setChecked(
        SettingsCache::instance().visualDeckStorage().getVisualDeckStorageShowBannerCardComboBox());
    connect(showBannerCardComboBoxCheckBox, &QCheckBox::QT_STATE_CHANGED, this,
            &VisualDeckStorageQuickSettingsWidget::showBannerCardComboBoxChanged);
    connect(showBannerCardComboBoxCheckBox, &QCheckBox::QT_STATE_CHANGED,
            &SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::setVisualDeckStorageShowBannerCardComboBox);

    // draw unused color identities checkbox
    drawUnusedColorIdentitiesCheckBox = new QCheckBox(this);
    drawUnusedColorIdentitiesCheckBox->setChecked(
        SettingsCache::instance().visualDeckStorage().getVisualDeckStorageDrawUnusedColorIdentities());
    connect(drawUnusedColorIdentitiesCheckBox, &QCheckBox::QT_STATE_CHANGED, this,
            &VisualDeckStorageQuickSettingsWidget::drawUnusedColorIdentitiesChanged);
    connect(drawUnusedColorIdentitiesCheckBox, &QCheckBox::QT_STATE_CHANGED,
            &SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::setVisualDeckStorageDrawUnusedColorIdentities);

    // color identity opacity selector
    auto unusedColorIdentityOpacityWidget = new QWidget(this);

    unusedColorIdentitiesOpacityLabel = new QLabel(unusedColorIdentityOpacityWidget);
    unusedColorIdentitiesOpacitySpinBox = new QSpinBox(unusedColorIdentityOpacityWidget);

    unusedColorIdentitiesOpacitySpinBox->setMinimum(0);
    unusedColorIdentitiesOpacitySpinBox->setMaximum(100);
    unusedColorIdentitiesOpacitySpinBox->setValue(
        SettingsCache::instance().visualDeckStorage().getVisualDeckStorageUnusedColorIdentitiesOpacity());
    connect(unusedColorIdentitiesOpacitySpinBox, qOverload<int>(&QSpinBox::valueChanged), this,
            &VisualDeckStorageQuickSettingsWidget::unusedColorIdentitiesOpacityChanged);
    connect(unusedColorIdentitiesOpacitySpinBox, qOverload<int>(&QSpinBox::valueChanged),
            &SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::setVisualDeckStorageUnusedColorIdentitiesOpacity);

    unusedColorIdentitiesOpacityLabel->setBuddy(unusedColorIdentitiesOpacitySpinBox);

    auto unusedColorIdentityOpacityLayout = new QHBoxLayout(unusedColorIdentityOpacityWidget);
    unusedColorIdentityOpacityLayout->setContentsMargins(11, 0, 11, 0);
    unusedColorIdentityOpacityLayout->addWidget(unusedColorIdentitiesOpacityLabel);
    unusedColorIdentityOpacityLayout->addWidget(unusedColorIdentitiesOpacitySpinBox);

    // tooltip selector
    deckPreviewTooltipWidget = new QWidget(this);

    deckPreviewTooltipLabel = new QLabel(deckPreviewTooltipWidget);
    deckPreviewTooltipComboBox = new QComboBox(deckPreviewTooltipWidget);
    deckPreviewTooltipComboBox->setFocusPolicy(Qt::StrongFocus);
    deckPreviewTooltipComboBox->addItem("", TooltipType::None);
    deckPreviewTooltipComboBox->addItem("", TooltipType::Filepath);

    deckPreviewTooltipComboBox->setCurrentIndex(
        SettingsCache::instance().visualDeckStorage().getVisualDeckStorageTooltipType());
    connect(deckPreviewTooltipComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this] { emit deckPreviewTooltipChanged(getDeckPreviewTooltip()); });
    connect(deckPreviewTooltipComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            &SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::setVisualDeckStorageTooltipType);

    auto deckPreviewTooltipLayout = new QHBoxLayout(deckPreviewTooltipWidget);
    deckPreviewTooltipLayout->setContentsMargins(11, 0, 11, 0);
    deckPreviewTooltipLayout->addWidget(deckPreviewTooltipLabel);
    deckPreviewTooltipLayout->addWidget(deckPreviewTooltipComboBox);

    // deck preview style selector
    deckPreviewStyleWidget = new QWidget(this);

    deckPreviewStyleLabel = new QLabel(deckPreviewStyleWidget);
    deckPreviewStyleComboBox = new QComboBox(deckPreviewStyleWidget);
    deckPreviewStyleComboBox->setFocusPolicy(Qt::StrongFocus);
    deckPreviewStyleComboBox->addItem("", VisualDeckStorageSettings::DeckPreviewStyleBox);
    deckPreviewStyleComboBox->addItem("", VisualDeckStorageSettings::DeckPreviewStyleBanner);
    syncDeckPreviewStyleSelector(SettingsCache::instance().visualDeckStorage().getVisualDeckStorageDeckPreviewStyle());
    connect(deckPreviewStyleComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {
        SettingsCache::instance().visualDeckStorage().setVisualDeckStorageDeckPreviewStyle(
            deckPreviewStyleComboBox->currentData().toInt());
    });
    connect(&SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::visualDeckStorageDeckPreviewStyleChanged, this,
            &VisualDeckStorageQuickSettingsWidget::syncDeckPreviewStyleSelector);

    deckPreviewStyleLabel->setBuddy(deckPreviewStyleComboBox);

    auto deckPreviewStyleLayout = new QHBoxLayout(deckPreviewStyleWidget);
    deckPreviewStyleLayout->setContentsMargins(11, 0, 11, 0);
    deckPreviewStyleLayout->addWidget(deckPreviewStyleLabel);
    deckPreviewStyleLayout->addWidget(deckPreviewStyleComboBox);

    // card size slider
    cardSizeWidget =
        new CardSizeWidget(this, nullptr, SettingsCache::instance().cardsDisplay().getVisualDeckStorageCardSize());
    connect(cardSizeWidget->getSlider(), &QSlider::valueChanged, this,
            &VisualDeckStorageQuickSettingsWidget::cardSizeChanged);
    connect(cardSizeWidget, &CardSizeWidget::cardSizeSettingUpdated, &SettingsCache::instance().cardsDisplay(),
            &CardsDisplaySettings::setVisualDeckStorageCardSize);

    // putting everything together
    this->addSettingsWidget(showFoldersCheckBox);
    this->addSettingsWidget(showTagFilterCheckBox);
    this->addSettingsWidget(showColorIdentityCheckBox);
    this->addSettingsWidget(showTagsOnDeckPreviewsCheckBox);
    this->addSettingsWidget(showUploadTimeCheckBox);
    this->addSettingsWidget(showBannerCardComboBoxCheckBox);
    this->addSettingsWidget(drawUnusedColorIdentitiesCheckBox);
    this->addSettingsWidget(unusedColorIdentityOpacityWidget);
    this->addSettingsWidget(deckPreviewTooltipWidget);
    this->addSettingsWidget(deckPreviewStyleWidget);
    this->addSettingsWidget(cardSizeWidget);

    connect(&SettingsCache::instance().personal(), &PersonalSettings::langChanged, this,
            &VisualDeckStorageQuickSettingsWidget::retranslateUi);
    retranslateUi();
}

void VisualDeckStorageQuickSettingsWidget::syncDeckPreviewStyleSelector(int style)
{
    const QSignalBlocker blocker(deckPreviewStyleComboBox);
    for (int i = 0; i < deckPreviewStyleComboBox->count(); ++i) {
        if (deckPreviewStyleComboBox->itemData(i).toInt() == style) {
            deckPreviewStyleComboBox->setCurrentIndex(i);
            return;
        }
    }
}

void VisualDeckStorageQuickSettingsWidget::retranslateUi()
{
    showFoldersCheckBox->setText(tr("Show Folders"));
    showTagFilterCheckBox->setText(tr("Show Tag Filter"));
    showColorIdentityCheckBox->setText(tr("Show Color Identity"));
    showTagsOnDeckPreviewsCheckBox->setText(tr("Show Tags On Deck Previews"));
    showUploadTimeCheckBox->setText(tr("Show Upload Time"));
    showBannerCardComboBoxCheckBox->setText(tr("Show Banner Card Selection Option"));
    drawUnusedColorIdentitiesCheckBox->setText(tr("Draw unused Color Identities"));
    unusedColorIdentitiesOpacityLabel->setText(tr("Unused Color Identities Opacity"));
    unusedColorIdentitiesOpacitySpinBox->setSuffix("%");

    deckPreviewTooltipLabel->setText(tr("Deck tooltip:"));
    deckPreviewTooltipComboBox->setItemText(0, tr("None"));
    deckPreviewTooltipComboBox->setItemText(1, tr("Filepath"));

    deckPreviewStyleLabel->setText(tr("Deck preview style:"));
    deckPreviewStyleComboBox->setItemText(0, tr("Deck box"));
    deckPreviewStyleComboBox->setItemText(1, tr("Banner (name over art)"));
    deckPreviewStyleComboBox->setToolTip(tr("Deck box: the deck name and card count sit on a lid above the artwork. "
                                            "Banner (name over art): the deck name is painted over the artwork."));
}

void VisualDeckStorageQuickSettingsWidget::setPublicDecksMode(bool enabled)
{
    const bool hidden = enabled;
    showFoldersCheckBox->setVisible(!hidden);
    showBannerCardComboBoxCheckBox->setVisible(!hidden);
    deckPreviewTooltipWidget->setVisible(!hidden);
    // Public deck previews have their own banner renderer, so the style choice would
    // be a no-op there.
    deckPreviewStyleWidget->setVisible(!hidden);
}

bool VisualDeckStorageQuickSettingsWidget::getShowFolders() const
{
    return showFoldersCheckBox->isChecked();
}

bool VisualDeckStorageQuickSettingsWidget::getDrawUnusedColorIdentities() const
{
    return drawUnusedColorIdentitiesCheckBox->isChecked();
}

bool VisualDeckStorageQuickSettingsWidget::getShowColorIdentity() const
{
    return showColorIdentityCheckBox->isChecked();
}

bool VisualDeckStorageQuickSettingsWidget::getShowBannerCardComboBox() const
{
    return showBannerCardComboBoxCheckBox->isChecked();
}

bool VisualDeckStorageQuickSettingsWidget::getShowTagFilter() const
{
    return showTagFilterCheckBox->isChecked();
}

bool VisualDeckStorageQuickSettingsWidget::getShowTagsOnDeckPreviews() const
{
    return showTagsOnDeckPreviewsCheckBox->isChecked();
}

bool VisualDeckStorageQuickSettingsWidget::getShowUploadTime() const
{
    return showUploadTimeCheckBox->isChecked();
}

int VisualDeckStorageQuickSettingsWidget::getUnusedColorIdentitiesOpacity() const
{
    return unusedColorIdentitiesOpacitySpinBox->value();
}

VisualDeckStorageQuickSettingsWidget::TooltipType VisualDeckStorageQuickSettingsWidget::getDeckPreviewTooltip() const
{
    return deckPreviewTooltipComboBox->currentData().value<TooltipType>();
}

int VisualDeckStorageQuickSettingsWidget::getCardSize() const
{
    return cardSizeWidget->getSlider()->value();
}