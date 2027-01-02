#include "friends_chip.h"

#include "../../../pixel_map_generator.h"
#include "../../../theme_manager.h"
#include "buddy_presence_counts.h"
#include "user_list_manager.h"

#include <QColor>
#include <QCursor>
#include <QEvent>
#include <QFocusEvent>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QPixmap>
#include <QRectF>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QStringList>
#include <QStringLiteral>
#include <string>

namespace
{
constexpr int ChipHeight = 28;
constexpr int ChipHorizontalPadding = 10;
constexpr int ChipSpacing = 6;
constexpr int ChipIconSize = 16;
constexpr int ChipCornerRadius = 6;
constexpr int DotSize = 6;
constexpr int UsersGlyphSize = 12;
constexpr int MarkerTextGap = 4;

/**
 * @brief Renders the user pawn asset in a single palette-derived color.
 */
QIcon makePawnIcon(int iconSize, const QColor &color)
{
    ServerInfo_User::PawnColorsOverride colors;
    colors.set_left_side(color.name(QColor::HexRgb).toStdString());
    return UserLevelPixmapGenerator::generateIcon(iconSize, UserLevelFlags(), colors, false, QString());
}

/**
 * @brief Resolves a semantic app color, falling back to a palette role without a theme.
 */
QColor resolveColor(const QPalette &palette, AppColor::Role role, QPalette::ColorRole fallback)
{
    return themeManager ? themeManager->appColor(role) : palette.color(fallback);
}

/**
 * @brief Paints a small person silhouette into @p rect for the room-users count.
 */
void paintUsersGlyph(QPainter &painter, const QRectF &rect, const QColor &color)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);

    const qreal w = rect.width();
    const qreal h = rect.height();
    const qreal headDiameter = w * 0.42;
    const QRectF head(rect.left() + (w - headDiameter) / 2.0, rect.top() + h * 0.04, headDiameter, headDiameter);
    painter.drawEllipse(head);

    QPainterPath shoulders;
    shoulders.moveTo(rect.left() + w * 0.08, rect.top() + h * 0.98);
    shoulders.cubicTo(rect.left() + w * 0.08, rect.top() + h * 0.58, rect.left() + w * 0.28, rect.top() + h * 0.50,
                      rect.center().x(), rect.top() + h * 0.50);
    shoulders.cubicTo(rect.left() + w * 0.72, rect.top() + h * 0.50, rect.right() - w * 0.08, rect.top() + h * 0.58,
                      rect.right() - w * 0.08, rect.top() + h * 0.98);
    shoulders.closeSubpath();
    painter.drawPath(shoulders);
    painter.restore();
}
} // namespace

/**
 * @brief Marker + count element for one folded count.
 *
 * The marker is either a small dot (buddy presence) or a person silhouette
 * (users in the room). Kept as a child widget so it can carry its own tooltip
 * and accessible name; mouse events propagate to the chip so the whole chip
 * stays one hit target.
 */
class FriendsChip::CountIndicator : public QWidget
{
public:
    enum class Marker
    {
        Dot,
        Users,
    };

    explicit CountIndicator(Marker style, QWidget *parent = nullptr) : QWidget(parent), markerStyle(style)
    {
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    }

    void setCount(int value)
    {
        if (count == value) {
            return;
        }
        count = value;
        updateGeometry();
        update();
    }

    void setMarkerColor(const QColor &color)
    {
        if (markerColor == color) {
            return;
        }
        markerColor = color;
        update();
    }

    [[nodiscard]] QSize sizeHint() const override
    {
        const QFontMetrics metrics(font());
        const int textWidth = metrics.horizontalAdvance(QString::number(count));
        const int extent = markerExtent();
        return QSize(extent + MarkerTextGap + textWidth, qMax(extent, metrics.height()));
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const bool rtl = layoutDirection() == Qt::RightToLeft;
        const int extent = markerExtent();
        const QRectF markerRect(rtl ? width() - extent : 0.0, (height() - extent) / 2.0, extent, extent);
        const QColor fallback = palette().color(QPalette::WindowText);
        const QColor ink = markerColor.isValid() ? markerColor : fallback;
        if (markerStyle == Marker::Users) {
            paintUsersGlyph(painter, markerRect, ink);
        } else {
            painter.setPen(Qt::NoPen);
            painter.setBrush(ink);
            painter.drawEllipse(markerRect);
        }

        const QColor textColor = palette().color(isEnabled() ? QPalette::WindowText : QPalette::Mid);
        painter.setPen(textColor);
        painter.setFont(font());
        const int textWidth = qMax(0, width() - extent - MarkerTextGap);
        const QRect textRect =
            rtl ? QRect(0, 0, textWidth, height()) : QRect(extent + MarkerTextGap, 0, textWidth, height());
        const Qt::Alignment alignment = (rtl ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter;
        painter.drawText(textRect, alignment, QString::number(count));
    }

    void changeEvent(QEvent *event) override
    {
        QWidget::changeEvent(event);
        if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange ||
            event->type() == QEvent::LayoutDirectionChange || event->type() == QEvent::EnabledChange) {
            updateGeometry();
            update();
        }
    }

private:
    [[nodiscard]] int markerExtent() const
    {
        return markerStyle == Marker::Users ? UsersGlyphSize : DotSize;
    }

    Marker markerStyle = Marker::Dot;
    int count = 0;
    QColor markerColor;
};

FriendsChip::FriendsChip(QWidget *parent) : QAbstractButton(parent)
{
    setObjectName(QStringLiteral("friendsChip"));
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setFixedHeight(ChipHeight);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(ChipHorizontalPadding, 0, ChipHorizontalPadding, 0);
    row->setSpacing(ChipSpacing);

    iconLabel = new QLabel(this);
    iconLabel->setFixedSize(ChipIconSize, ChipIconSize);
    iconLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    iconLabel->setAccessibleName(QString());
    row->addWidget(iconLabel, 0, Qt::AlignVCenter);

    friendsLabel = new QLabel(this);
    friendsLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    friendsLabel->setMinimumWidth(0);
    row->addWidget(friendsLabel, 0, Qt::AlignVCenter);

    onlineIndicator = new CountIndicator(CountIndicator::Marker::Dot, this);
    onlineIndicator->setObjectName(QStringLiteral("friendsOnlineCount"));
    offlineIndicator = new CountIndicator(CountIndicator::Marker::Dot, this);
    offlineIndicator->setObjectName(QStringLiteral("friendsOfflineCount"));
    roomIndicator = new CountIndicator(CountIndicator::Marker::Users, this);
    roomIndicator->setObjectName(QStringLiteral("friendsRoomCount"));
    row->addWidget(onlineIndicator, 0, Qt::AlignVCenter);
    row->addWidget(offlineIndicator, 0, Qt::AlignVCenter);
    row->addWidget(roomIndicator, 0, Qt::AlignVCenter);

    for (QWidget *child : {static_cast<QWidget *>(friendsLabel), static_cast<QWidget *>(onlineIndicator),
                           static_cast<QWidget *>(offlineIndicator), static_cast<QWidget *>(roomIndicator)}) {
        child->installEventFilter(this);
    }

    connect(this, &QAbstractButton::toggled, this, [this](bool) {
        updateTexts();
        update();
    });

    if (themeManager) {
        connect(themeManager, &ThemeManager::themeChanged, this, &FriendsChip::applyThemeColors);
        connect(themeManager, &ThemeManager::paletteChanged, this, &FriendsChip::applyThemeColors);
    }

    applyThemeColors();
    retranslateUi();
    updateBuddyCounts();
}

void FriendsChip::bind(UserListManager *manager)
{
    if (userListManager) {
        disconnect(userListManager, nullptr, this, nullptr);
    }
    userListManager = manager;
    if (userListManager) {
        connect(userListManager, &UserListManager::listReset, this, &FriendsChip::updateBuddyCounts);
        connect(userListManager, &UserListManager::userJoinedOnline, this, &FriendsChip::updateBuddyCounts);
        connect(userListManager, &UserListManager::userLeftOnline, this, &FriendsChip::updateBuddyCounts);
        connect(userListManager, &UserListManager::addedToBuddyList, this, &FriendsChip::updateBuddyCounts);
        connect(userListManager, &UserListManager::removedFromBuddyList, this, &FriendsChip::updateBuddyCounts);
    }
    updateBuddyCounts();
}

void FriendsChip::retranslateUi()
{
    friendsLabel->setText(tr("Friends"));
    updateTexts();
    updateGeometryHints();
    update();
}

void FriendsChip::setExpanded(bool expanded)
{
    if (isChecked() == expanded) {
        return;
    }
    const QSignalBlocker blocker(this);
    setChecked(expanded);
    updateTexts();
    update();
}

void FriendsChip::setCompact(bool value)
{
    if (compact == value) {
        return;
    }
    compact = value;
    friendsLabel->setVisible(!compact);
    updateGeometryHints();
    update();
}

int FriendsChip::fullWidthHint() const
{
    return widthHintFor(false);
}

int FriendsChip::compactWidthHint() const
{
    return widthHintFor(true);
}

QSize FriendsChip::sizeHint() const
{
    return QSize(widthHintFor(compact), ChipHeight);
}

QSize FriendsChip::minimumSizeHint() const
{
    return QSize(compactWidthHint(), ChipHeight);
}

void FriendsChip::updateBuddyCounts()
{
    if (userListManager) {
        const QStringList onlineNames = userListManager->getAllUsersList().keys();
        const BuddyPresenceCounts counts = countBuddyPresence(userListManager->getBuddyList().keys(), onlineNames);
        onlineBuddyCount = counts.online;
        offlineBuddyCount = counts.offline;
        roomUserCount = static_cast<int>(onlineNames.size());
    } else {
        onlineBuddyCount = 0;
        offlineBuddyCount = 0;
        roomUserCount = 0;
    }
    onlineIndicator->setCount(onlineBuddyCount);
    offlineIndicator->setCount(offlineBuddyCount);
    roomIndicator->setCount(roomUserCount);
    updateTexts();
    updateGeometryHints();
    update();
}

void FriendsChip::updateTexts()
{
    const QString onlineText = tr("Online buddies: %1").arg(onlineBuddyCount);
    const QString offlineText = tr("Offline buddies: %1").arg(offlineBuddyCount);
    const QString roomText = tr("Users in this room: %1").arg(roomUserCount);
    onlineIndicator->setToolTip(onlineText);
    onlineIndicator->setAccessibleName(onlineText);
    offlineIndicator->setToolTip(offlineText);
    offlineIndicator->setAccessibleName(offlineText);
    roomIndicator->setToolTip(roomText);
    roomIndicator->setAccessibleName(roomText);

    const QString toggleText = isChecked() ? tr("Hide friends list") : tr("Show friends list");
    setToolTip(toggleText);
    setAccessibleName(toggleText);
    setAccessibleDescription(tr("%1, %2, %3").arg(onlineText, offlineText, roomText));
}

void FriendsChip::applyThemeColors()
{
    const QColor iconColor = resolveColor(palette(), AppColor::Icon, QPalette::WindowText);
    const QColor onlineColor = resolveColor(palette(), AppColor::Positive, QPalette::WindowText);
    const QColor offlineColor = resolveColor(palette(), AppColor::IconSoft, QPalette::WindowText);
    iconLabel->setPixmap(
        makePawnIcon(ChipIconSize, iconColor).pixmap(QSize(ChipIconSize, ChipIconSize), devicePixelRatioF()));
    onlineIndicator->setMarkerColor(onlineColor);
    offlineIndicator->setMarkerColor(offlineColor);
    roomIndicator->setMarkerColor(iconColor);
    update();
}

void FriendsChip::updateGeometryHints()
{
    setMinimumWidth(compactWidthHint());
    updateGeometry();
}

int FriendsChip::widthHintFor(bool hideLabel) const
{
    int width = 2 * ChipHorizontalPadding;
    int visibleChildren = 0;
    const auto addChild = [&](int childWidth) {
        if (visibleChildren > 0) {
            width += ChipSpacing;
        }
        width += childWidth;
        ++visibleChildren;
    };
    addChild(ChipIconSize);
    if (!hideLabel) {
        addChild(friendsLabel->sizeHint().width());
    }
    addChild(onlineIndicator->sizeHint().width());
    addChild(offlineIndicator->sizeHint().width());
    addChild(roomIndicator->sizeHint().width());
    return width;
}

void FriendsChip::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QPalette pal = palette();
    QColor fill = pal.color(QPalette::Button);
    if (isDown()) {
        fill = pal.color(QPalette::Mid);
    } else if (hovered || isChecked()) {
        fill = pal.color(QPalette::Midlight);
    }
    const QColor border = pal.color(QPalette::Mid);

    const QRectF surface = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setPen(QPen(border, 1.0));
    painter.setBrush(fill);
    painter.drawRoundedRect(surface, ChipCornerRadius, ChipCornerRadius);

    if (hasFocus()) {
        QPen focusPen(pal.color(QPalette::Highlight));
        focusPen.setWidthF(2.0);
        painter.setPen(focusPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(surface.adjusted(2, 2, -2, -2), ChipCornerRadius - 1, ChipCornerRadius - 1);
    }
}

void FriendsChip::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && !event->isAutoRepeat()) {
        click();
        event->accept();
        return;
    }
    QAbstractButton::keyPressEvent(event);
}

void FriendsChip::focusInEvent(QFocusEvent *event)
{
    QAbstractButton::focusInEvent(event);
    update();
}

void FriendsChip::focusOutEvent(QFocusEvent *event)
{
    QAbstractButton::focusOutEvent(event);
    update();
}

void FriendsChip::enterEvent(QEnterEvent *event)
{
    hovered = true;
    QAbstractButton::enterEvent(event);
    update();
}

void FriendsChip::leaveEvent(QEvent *event)
{
    if (!rect().contains(mapFromGlobal(QCursor::pos()))) {
        hovered = false;
    }
    QAbstractButton::leaveEvent(event);
    update();
}

void FriendsChip::changeEvent(QEvent *event)
{
    QAbstractButton::changeEvent(event);
    if (event->type() == QEvent::PaletteChange) {
        applyThemeColors();
    } else if (event->type() == QEvent::FontChange || event->type() == QEvent::LayoutDirectionChange ||
               event->type() == QEvent::EnabledChange) {
        updateGeometryHints();
        update();
    }
}

bool FriendsChip::eventFilter(QObject *watched, QEvent *event)
{
    Q_UNUSED(watched);
    if (event->type() == QEvent::Enter) {
        hovered = true;
        update();
    } else if (event->type() == QEvent::Leave) {
        hovered = rect().contains(mapFromGlobal(QCursor::pos()));
        update();
    }
    return QAbstractButton::eventFilter(watched, event);
}
