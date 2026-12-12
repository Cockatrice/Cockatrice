/**
 * @file client_update_quick_settings_widget.h
 * @ingroup Widgets
 * @ingroup ClientUpdate
 * @brief The pending-update glyph: the update card in the shared quick settings popup.
 */

#ifndef CLIENT_UPDATE_QUICK_SETTINGS_WIDGET_H
#define CLIENT_UPDATE_QUICK_SETTINGS_WIDGET_H

#include "settings_button_widget.h"

#include <qtmetamacros.h>

class ClientUpdateWidget;
class Release;

class ClientUpdateQuickSettingsWidget : public SettingsButtonWidget
{
    Q_OBJECT

public:
    explicit ClientUpdateQuickSettingsWidget(QWidget *parent = nullptr);

    /**
     * @brief Sets the release the popup presents.
     *
     * The window's startup check already fetched it, so opening the popup does not
     * repeat the request.
     */
    void setPendingRelease(Release *release, bool compatible);

    void retranslateUi();

signals:
    /** A check started, so the glyph stays on screen while its popup shows the wait card. */
    void checkStarted();
    /** Outcome of a live check, for the window's update glyph. */
    void checkFinished(bool needToUpdate, bool isCompatible, Release *release);
    /** A live check ended, so the glyph can hide again when nothing is pending. */
    void checkEnded();
    /** @p release's notes are on screen, so the window can clear its unread mark. */
    void notesShown(Release *release);
    /** The installer was handed off after a finished download. */
    void downloadCompleted();

protected:
    /** Hides the popup with the glyph: it is a separate window and would outlive it. */
    void hideEvent(QHideEvent *event) override;

    bool eventFilter(QObject *object, QEvent *event) override;

private:
    /** Puts the stored release on the card unless that release is already on screen. */
    void syncCard();
    /** The card changed height, so the popup has to size itself again. */
    void fitPopup();

    ClientUpdateWidget *card;
    Release *pendingRelease = nullptr;
    bool pendingCompatible = false;
};

#endif // CLIENT_UPDATE_QUICK_SETTINGS_WIDGET_H
