/**
 * @file user_list_sidebar.h
 * @ingroup Lobby
 */

#ifndef COCKATRICE_USER_LIST_SIDEBAR_H
#define COCKATRICE_USER_LIST_SIDEBAR_H

#include <QString>
#include <QWidget>
#include <qtmetamacros.h>

class AbstractClient;
class InterfaceSettings;
class QEvent;
class QResizeEvent;
class QToolButton;
class QVariantAnimation;
class TabSupervisor;
class UserListManager;
class UserListPanelWidget;
class UserListWidget;

/**
 * @brief Collapsible user list sidebar that pushes room content when expanded.
 *
 * Collapsed, it occupies no width. Expanded, the fixed 300 px
 * UserListPanelWidget slides in and pushes the chat aside. The GameSelector
 * header's Friends chip drives it via setCollapsed(); the panel's collapse
 * arrow requests collapsing, and collapsedChanged() keeps the header chip in
 * sync.
 */
class UserListSidebar : public QWidget
{
    Q_OBJECT

public:
    explicit UserListSidebar(TabSupervisor *tabSupervisor,
                             AbstractClient *client,
                             InterfaceSettings &_settings,
                             QWidget *parent = nullptr);

    void bind(UserListManager *manager);
    void retranslateUi();
    void setCollapsed(bool collapse, bool animate = true);
    [[nodiscard]] bool isCollapsed() const
    {
        return collapsed;
    }
    [[nodiscard]] UserListWidget *getUserList() const;
    [[nodiscard]] QToolButton *getCollapseButton() const;

signals:
    void openMessageDialog(const QString &userName, bool focus);
    void collapsedChanged(bool collapsed);

protected:
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void applyCollapsed(bool animate);
    void setSidebarWidth(int width);
    void positionPanel();

    InterfaceSettings &settings;
    UserListPanelWidget *panel = nullptr;
    QVariantAnimation *slideAnimation = nullptr;
    bool collapsed = false;
    int currentSidebarWidth = 0;
};

#endif // COCKATRICE_USER_LIST_SIDEBAR_H
