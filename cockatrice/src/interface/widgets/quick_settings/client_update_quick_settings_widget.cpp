#include "client_update_quick_settings_widget.h"

#include "../../../client/network/update/client/release_channel.h"
#include "../../../client/settings/cache_settings.h"
#include "../../theme_icon.h"
#include "settings_popup_widget.h"

#include <QComboBox>
#include <QEvent>
#include <QGridLayout>
#include <QHideEvent>
#include <QLabel>
#include <QObject>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStringLiteral>
#include <QWidget>
#include <libcockatrice/settings/personal_settings.h>
#include <libcockatrice/settings/updates_settings.h>
#include <libcockatrice/utility/qt_utils.h>

namespace
{
/// Width the per-channel explanation wraps at inside the popup.
constexpr int CHANNEL_INFO_WIDTH = 300;
} // namespace

ClientUpdateQuickSettingsWidget::ClientUpdateQuickSettingsWidget(QWidget *parent)
    : SettingsButtonWidget(parent), channelLabel(new QLabel), channelBox(new QComboBox), channelInfoLabel(new QLabel),
      openDialogButton(new QPushButton)
{
    // Match the tab corner's flat, icon-only buttons rather than the toolbar-sized default.
    QToolButton *toolButton = getButton();
    toolButton->setAutoRaise(true);
    toolButton->setFixedSize(24, 24);
    toolButton->setIconSize(QSize(16, 16));

    setButtonIcon(loadThemedIcon(QStringLiteral("icons/arrow_to_bottom")));
    popup->setObjectName(QStringLiteral("clientUpdatePopup"));

    // The popup is rebuilt from the settings on every show, so a selection cannot go stale.
    popup->installEventFilter(this);

    connect(channelBox, &QComboBox::currentIndexChanged, this, &ClientUpdateQuickSettingsWidget::onChannelSelected);
    connect(openDialogButton, &QPushButton::clicked, this, &ClientUpdateQuickSettingsWidget::openDialogRequested);

    channelInfoLabel->setWordWrap(true);

    auto *content = new QWidget;
    content->setObjectName(QStringLiteral("clientUpdatePopupContent"));
    auto *grid = QtUtils::makeLayout<QGridLayout>(content);
    grid->addWidget(channelLabel, 0, 0);
    grid->addWidget(channelBox, 0, 1);
    grid->addWidget(channelInfoLabel, 1, 0, 1, 2);
    grid->addWidget(openDialogButton, 2, 0, 1, 2);
    addSettingsWidget(content);

    connect(&SettingsCache::instance().personal(), &PersonalSettings::langChanged, this,
            &ClientUpdateQuickSettingsWidget::retranslateUi);

    retranslateUi();
}

void ClientUpdateQuickSettingsWidget::retranslateUi()
{
    channelLabel->setText(tr("Update channel:"));
    openDialogButton->setText(tr("Release Notes and Download…"));
    syncChannelBox();
}

void ClientUpdateQuickSettingsWidget::syncChannelBox()
{
    const QList<ReleaseChannel *> channels = SettingsCache::instance().getUpdateReleaseChannels();
    const QSignalBlocker blocker(channelBox);

    channelBox->clear();
    for (const ReleaseChannel *channel : channels) {
        channelBox->addItem(channel->getName());
    }
    channelBox->setObjectName(QStringLiteral("updateChannelCombo"));
    channelBox->setCurrentIndex(SettingsCache::instance().getUpdateReleaseChannelIndex());
    updateChannelInfo();
}

void ClientUpdateQuickSettingsWidget::updateChannelInfo()
{
    channelInfoLabel->setText(SettingsCache::instance().getUpdateReleaseChannel()->getDescription());
    // A wrapped label offers no usable height to the popup's size hint, so pin the width and
    // the height the wrap needs; otherwise the popup clips the last line.
    channelInfoLabel->setFixedWidth(CHANNEL_INFO_WIDTH);
    channelInfoLabel->setFixedHeight(channelInfoLabel->heightForWidth(CHANNEL_INFO_WIDTH));
}

void ClientUpdateQuickSettingsWidget::onChannelSelected(int index)
{
    if (index < 0 || index == SettingsCache::instance().getUpdateReleaseChannelIndex()) {
        return;
    }

    SettingsCache::instance().updates().setUpdateReleaseChannelIndex(index);
    updateChannelInfo();
    emit channelSelected(index);
}

void ClientUpdateQuickSettingsWidget::hideEvent(QHideEvent *event)
{
    popup->close();
    SettingsButtonWidget::hideEvent(event);
}

bool ClientUpdateQuickSettingsWidget::eventFilter(QObject *object, QEvent *event)
{
    if (object == popup && event->type() == QEvent::Show) {
        // Another surface may have changed the channel since the last show; the explanation
        // can wrap into a different height, so let the popup size itself again.
        syncChannelBox();
        popup->adjustSizeToFitScreen();
    }
    return SettingsButtonWidget::eventFilter(object, event);
}
