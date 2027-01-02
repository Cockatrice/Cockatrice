/**
 * @file friends_chip.h
 * @ingroup Lobby
 */

#ifndef COCKATRICE_FRIENDS_CHIP_H
#define COCKATRICE_FRIENDS_CHIP_H

#include "../group_box_header_row.h"

#include <QAbstractButton>
#include <QSize>
#include <qtmetamacros.h>

class QEvent;
class QFocusEvent;
class QEnterEvent;
class QKeyEvent;
class QLabel;
class QPaintEvent;
class UserListManager;

/**
 * @brief Checkable GameSelector-header chip toggling the Friends sidebar.
 *
 * Shown while the sidebar is collapsed. Painted from palette roles only. Shows
 * a pawn icon, a "Friends" label, online/offline buddy counts and the number of
 * users in the room; checked means the sidebar is expanded. setCompact() hides
 * only the "Friends" text. Space, Return and Enter activate.
 */
class FriendsChip : public QAbstractButton, public CompactableHeaderWidget
{
    Q_OBJECT

public:
    explicit FriendsChip(QWidget *parent = nullptr);

    void bind(UserListManager *manager);
    void retranslateUi();
    void setExpanded(bool expanded);
    [[nodiscard]] bool isExpanded() const
    {
        return isChecked();
    }

    void setCompact(bool compact) override;
    [[nodiscard]] bool isCompact() const override
    {
        return compact;
    }
    [[nodiscard]] int fullWidthHint() const override;
    [[nodiscard]] int compactWidthHint() const;
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void updateBuddyCounts();

private:
    class CountIndicator;

    void updateTexts();
    void applyThemeColors();
    void updateGeometryHints();
    [[nodiscard]] int widthHintFor(bool hideLabel) const;

    UserListManager *userListManager = nullptr;
    QLabel *iconLabel = nullptr;
    QLabel *friendsLabel = nullptr;
    CountIndicator *onlineIndicator = nullptr;
    CountIndicator *offlineIndicator = nullptr;
    CountIndicator *roomIndicator = nullptr;
    bool compact = false;
    bool hovered = false;
    int onlineBuddyCount = 0;
    int offlineBuddyCount = 0;
    int roomUserCount = 0;
};

#endif // COCKATRICE_FRIENDS_CHIP_H
