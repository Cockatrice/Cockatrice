#include "client_update_quick_settings_widget.h"

#include "../../../client/settings/cache_settings.h"
#include "../../theme_icon.h"
#include "../update/client_update_widget.h"
#include "settings_popup_widget.h"

#include <QEvent>
#include <QHideEvent>
#include <QSize>
#include <QStringLiteral>
#include <QToolButton>
#include <QWidget>
#include <libcockatrice/settings/personal_settings.h>

namespace
{
/// The dialog's preferred width, so both surfaces present the card at the same size.
constexpr int POPUP_MAX_WIDTH = 560;
} // namespace

ClientUpdateQuickSettingsWidget::ClientUpdateQuickSettingsWidget(QWidget *parent)
    : SettingsButtonWidget(parent), card(new ClientUpdateWidget)
{
    // Match the tab corner's flat, icon-only buttons rather than the toolbar-sized default.
    QToolButton *toolButton = getButton();
    toolButton->setAutoRaise(true);
    toolButton->setFixedSize(24, 24);
    toolButton->setIconSize(QSize(16, 16));

    setButtonIcon(loadThemedIcon(QStringLiteral("icons/arrow_to_bottom")));
    popup->setObjectName(QStringLiteral("clientUpdatePopup"));
    // The card is as wide as the dialog's, so the popup keeps its preferred width instead of
    // hugging the wrapped channel description.
    card->setMinimumWidth(POPUP_MAX_WIDTH - 10);
    popup->setMaximumWidth(POPUP_MAX_WIDTH);
    // The card scrolls its own notes, so wrapping it in the popup's scroll area would cut the
    // card into a viewport and add a second scrollbar.
    popup->setContentScrollable(false);

    // The popup is parentless, so the card cannot find the window that takes the installer
    // hand-off by walking its ancestors.
    card->setInstallerHost(window());
    addSettingsWidget(card);

    connect(card, &ClientUpdateWidget::checkStarted, this, &ClientUpdateQuickSettingsWidget::checkStarted);
    connect(card, &ClientUpdateWidget::checkFinished, this, &ClientUpdateQuickSettingsWidget::checkFinished);
    connect(card, &ClientUpdateWidget::checkEnded, this, &ClientUpdateQuickSettingsWidget::checkEnded);
    connect(card, &ClientUpdateWidget::notesShown, this, &ClientUpdateQuickSettingsWidget::notesShown);
    connect(card, &ClientUpdateWidget::downloadCompleted, this, &ClientUpdateQuickSettingsWidget::downloadCompleted);
    connect(card, &ClientUpdateWidget::checkStarted, this, &ClientUpdateQuickSettingsWidget::fitPopup);
    connect(card, &ClientUpdateWidget::releaseShown, this, &ClientUpdateQuickSettingsWidget::fitPopup);
    connect(card, &ClientUpdateWidget::contentShrunk, this, &ClientUpdateQuickSettingsWidget::fitPopup);

    // The popup is rebuilt from the stored release on every show, so a selection cannot go stale.
    popup->installEventFilter(this);

    connect(&SettingsCache::instance().personal(), &PersonalSettings::langChanged, this,
            &ClientUpdateQuickSettingsWidget::retranslateUi);
}

void ClientUpdateQuickSettingsWidget::retranslateUi()
{
    card->retranslateUi();
}

void ClientUpdateQuickSettingsWidget::setPendingRelease(Release *release, bool compatible)
{
    if (pendingRelease == release && pendingCompatible == compatible) {
        return;
    }

    pendingRelease = release;
    pendingCompatible = compatible;
    if (popup->isVisible()) {
        syncCard();
    }
}

void ClientUpdateQuickSettingsWidget::syncCard()
{
    if (pendingRelease == nullptr) {
        return;
    }

    // A download or a check started from the open popup keeps its progress when the popup is
    // reopened; only another channel's release resets the card.
    if (card->isShowingRelease(pendingRelease)) {
        return;
    }

    card->showRelease(pendingRelease, true, pendingCompatible);
}

void ClientUpdateQuickSettingsWidget::fitPopup()
{
    popup->adjustSizeToFitScreen();
}

void ClientUpdateQuickSettingsWidget::hideEvent(QHideEvent *event)
{
    popup->close();
    SettingsButtonWidget::hideEvent(event);
}

bool ClientUpdateQuickSettingsWidget::eventFilter(QObject *object, QEvent *event)
{
    if (object == popup && event->type() == QEvent::Show) {
        syncCard();
        popup->adjustSizeToFitScreen();
    }
    return SettingsButtonWidget::eventFilter(object, event);
}
