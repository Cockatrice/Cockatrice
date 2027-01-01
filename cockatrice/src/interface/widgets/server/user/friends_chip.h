/**
 * @file friends_chip.h
 * @ingroup Lobby
 */

#ifndef COCKATRICE_FRIENDS_CHIP_H
#define COCKATRICE_FRIENDS_CHIP_H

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
 * @brief Checkable Chat-header chip toggling the Friends sidebar.
 *
 * Painted from palette roles only. Shows a pawn icon, a "Friends" label and
 * online/offline buddy counts; checked means the sidebar is expanded.
 * setCompact() hides only the "Friends" text. Space, Return and Enter activate.
 */
class FriendsChip : public QAbstractButton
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

    void setCompact(bool compact);
    [[nodiscard]] bool isCompact() const
    {
        return compact;
    }
    [[nodiscard]] int fullWidthHint() const;
    [[nodiscard]] int compactWidthHint() const;
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

signals:
    void widthHintChanged();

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
    bool compact = false;
    bool hovered = false;
    int onlineBuddyCount = 0;
    int offlineBuddyCount = 0;
};

#endif // COCKATRICE_FRIENDS_CHIP_H
