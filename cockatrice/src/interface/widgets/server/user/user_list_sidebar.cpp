#include "user_list_sidebar.h"

#include "user_list_panel_widget.h"
#include "user_list_widget.h"

#include <QEasingCurve>
#include <QEvent>
#include <QLayout>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QVariantAnimation>
#include <libcockatrice/settings/interface_settings.h>

namespace
{
constexpr int ExpandedContentWidth = 300;
constexpr int SlideDurationMs = 280;
} // namespace

UserListSidebar::UserListSidebar(TabSupervisor *tabSupervisor,
                                 AbstractClient *client,
                                 InterfaceSettings &_settings,
                                 QWidget *parent)
    : QWidget(parent), settings(_settings), collapsed(_settings.getUserListCollapsed())
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);

    panel = new UserListPanelWidget(tabSupervisor, client, this);
    panel->setFixedWidth(ExpandedContentWidth);
    connect(panel, &UserListPanelWidget::openMessageDialog, this, &UserListSidebar::openMessageDialog);
    connect(panel, &UserListPanelWidget::collapseRequested, this, [this]() { setCollapsed(true); });

    slideAnimation = new QVariantAnimation(this);
    slideAnimation->setEasingCurve(QEasingCurve::InOutCubic);
    connect(slideAnimation, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &value) { setSidebarWidth(value.toInt()); });
    connect(slideAnimation, &QVariantAnimation::finished, this, [this]() {
        if (collapsed) {
            setSidebarWidth(0);
            panel->hide();
            // Hide the host while collapsed so the parent layout drops the
            // spacing it would otherwise reserve for a 0-px visible widget.
            hide();
        } else {
            setSidebarWidth(ExpandedContentWidth);
            panel->show();
        }
    });

    applyCollapsed(false);
    retranslateUi();
}

void UserListSidebar::bind(UserListManager *manager)
{
    panel->bind(manager);
}

void UserListSidebar::retranslateUi()
{
    panel->retranslateUi();
}

void UserListSidebar::setCollapsed(bool collapse, bool animate)
{
    if (collapsed == collapse) {
        return;
    }
    collapsed = collapse;
    settings.setUserListCollapsed(collapse);
    if (collapse) {
        // Emit while the panel is still visible so a focused collapse button can
        // hand focus to the chip before the panel is hidden.
        emit collapsedChanged(collapsed);
        applyCollapsed(animate);
    } else {
        // Show the panel first so the collapse button is focusable when the
        // chip hands focus back to it.
        applyCollapsed(animate);
        emit collapsedChanged(collapsed);
    }
}

UserListWidget *UserListSidebar::getUserList() const
{
    return panel->getUserList();
}

QToolButton *UserListSidebar::getCollapseButton() const
{
    return panel->getCollapseButton();
}

void UserListSidebar::applyCollapsed(bool animate)
{
    const bool animationEnabled = animate && settings.getUserListAnimationEnabled();
    const int targetWidth = collapsed ? 0 : ExpandedContentWidth;

    slideAnimation->stop();

    if (!animationEnabled || currentSidebarWidth == targetWidth) {
        if (!collapsed) {
            show();
        }
        setSidebarWidth(targetWidth);
        panel->setVisible(!collapsed);
        if (collapsed) {
            hide();
        }
        return;
    }

    show();
    panel->show();
    slideAnimation->setStartValue(currentSidebarWidth);
    slideAnimation->setEndValue(targetWidth);
    slideAnimation->setDuration(SlideDurationMs);
    slideAnimation->start();
}

void UserListSidebar::setSidebarWidth(int width)
{
    currentSidebarWidth = width;
    setFixedWidth(width);
    if (isVisible()) {
        if (QWidget *host = parentWidget()) {
            if (QLayout *hostLayout = host->layout()) {
                hostLayout->activate();
            }
        }
    }
    positionPanel();
}

void UserListSidebar::positionPanel()
{
    // The panel stays at its full width; the sidebar clips it at the room edge
    // until the sidebar is wider than the panel, so it slides in without
    // reflowing its search field, tree or scrollbar.
    const bool rtl = layoutDirection() == Qt::RightToLeft;
    const int x = rtl ? width() - ExpandedContentWidth : 0;
    const QRect target(x, 0, ExpandedContentWidth, height());
    if (panel->geometry() != target) {
        panel->setGeometry(target);
    }
}

void UserListSidebar::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LayoutDirectionChange) {
        positionPanel();
    }
}

void UserListSidebar::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    positionPanel();
}
