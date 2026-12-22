#include "card_hover_widget.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/card_counter_settings.h"
#include "../../../client/settings/shortcuts_settings.h"
#include "../../../game_graphics/board/card_item.h"
#include "../../../game_graphics/card_dimensions.h"
#include "../../../game_graphics/game_scene.h"
#include "../../../game_graphics/player/player_graphics_item.h"
#include "../../theme_icon.h"
#include "card_info_picture_widget.h"
#include "card_info_text_widget.h"

#include <QAbstractAnimation>
#include <QAbstractButton>
#include <QApplication>
#include <QButtonGroup>
#include <QEasingCurve>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QScreen>
#include <QScrollArea>
#include <QShowEvent>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <libcockatrice/card/database/card_database_manager.h>
#include <libcockatrice/card/database/card_database_querier.h>
#include <libcockatrice/card/relation/card_relation.h>
#include <libcockatrice/game/abstract_game.h>
#include <libcockatrice/game/board/card_state.h>
#include <libcockatrice/game/player/card_menu_action_type.h>
#include <libcockatrice/game/player/player_actions.h>
#include <libcockatrice/game/player/player_info.h>
#include <libcockatrice/game/player/player_logic.h>
#include <libcockatrice/game/player/player_manager.h>
#include <libcockatrice/game/zones/card_zone_logic.h>
#include <libcockatrice/game/zones/view_zone_logic.h>
#include <libcockatrice/settings/cards_display_settings.h>
#include <libcockatrice/utility/qt_utils.h>
#include <libcockatrice/utility/zone_names.h>

#ifdef Q_OS_MACOS
#include <objc/message.h>
#include <objc/runtime.h>
#endif

namespace
{
#ifdef Q_OS_MACOS
/**
 * @brief Removes AppKit's native resize affordance from the panel's NSWindow.
 *
 * Qt's macOS plugin marks every window whose type is not exactly Qt::Popup as
 * resizable (QCocoaWindow::windowStyleMask()), including Qt::ToolTip, which is
 * Qt::Popup | Qt::Sheet. AppKit then lets the user drag the native window edge,
 * bypassing the corner grip and the widget's own min/max and persistence logic.
 * Clearing NSWindowStyleMaskResizable once the native window exists keeps
 * Qt::ToolTip's grab and activation behavior without a native resize handle.
 */
void disableNativeResize(QWidget *widget)
{
    constexpr unsigned long resizableMask = 1UL << 3; // NSWindowStyleMaskResizable
    id view = reinterpret_cast<id>(widget->winId());
    if (!view) {
        return;
    }
    auto sendObject = reinterpret_cast<id (*)(id, SEL)>(objc_msgSend);
    id window = sendObject(view, sel_registerName("window"));
    if (!window) {
        return;
    }
    auto getStyleMask = reinterpret_cast<unsigned long (*)(id, SEL)>(objc_msgSend);
    auto setStyleMask = reinterpret_cast<void (*)(id, SEL, unsigned long)>(objc_msgSend);
    const unsigned long mask = getStyleMask(window, sel_registerName("styleMask"));
    if (mask & resizableMask) {
        setStyleMask(window, sel_registerName("setStyleMask:"), mask & ~resizableMask);
    }
}
#endif
} // namespace

static constexpr int TAB_MIN_WIDTH = 250;
static constexpr int TAB_MAX_WIDTH = 300;
// Wide enough for the longest nav label with its digit, "Counters (4)", so the
// strip never elides the page's own mnemonic.
static constexpr int NAV_BUTTON_WIDTH = 92;
static constexpr int NAV_ICON_SIZE = 24;
static constexpr int POPUP_GAP = 6;
static constexpr int FADE_DURATION_MS = 140;
static constexpr int REFRESH_DEBOUNCE_MS = 30;
static constexpr int OVERLAY_BTN_SIZE = 24;
static constexpr int OVERLAY_CORNER_RADIUS = 4;

// P/T pill: centred on the card's printed P/T box, in fractions of the picture rect.
static constexpr double PT_PILL_ANCHOR_X = 0.92;
static constexpr double PT_PILL_ANCHOR_Y = 0.94;
static constexpr int PT_PILL_EDGE_INSET = 2;
static constexpr int PT_PILL_MIN_WIDTH = 48;
static constexpr int PT_PILL_MIN_HEIGHT = 22;
static constexpr int PT_PILL_TEXT_PADDING = 4;

// Hover trigger: the bottom-right quadrant of the art, around the printed P/T box.
static constexpr double PT_HOVER_REGION_WIDTH = 0.35;
static constexpr double PT_HOVER_REGION_HEIGHT = 0.20;
// Halo around the resting pill that still counts as "on the P/T box" for opening the rows.
static constexpr int PT_OPEN_HALO = 4;

// The open panel repeats whatever control summoned it, so a click or scroll on the
// panel only toggles its size when that control is a configured panel trigger.
static bool hoverTriggerMatches(int trigger)
{
    const auto &display = SettingsCache::instance().cardsDisplay();
    return display.getHoverFirstTrigger() == trigger || display.getHoverSecondTrigger() == trigger;
}

enum HoverPanelPage
{
    PAGE_INFO,
    PAGE_MAIN,
    PAGE_MOVE,
    PAGE_COUNTER,
    PAGE_TOKEN
};

// The action grid is what the panel exists for, so it carries the primary ink;
// the category tabs only navigate between pages and stay quiet. Both use the
// line glyph: the filled treatments read as a second state, and every cell in
// the grid would carry one.
static QIcon categoryTabIcon(const QString &prefix)
{
    return loadThemedIcon(prefix, IconTint::quiet());
}

// Every action carries a hue naming a game fact the glyph cannot: a gain, a
// loss, information, hidden information, a mark on the card or a move. Keeping
// one line glyph per action means a row of different families still reads as a
// single grid instead of a set of buttons from different toolbars.
static QIcon semanticActionIcon(const QString &prefix, AppColor::Role role)
{
    return loadThemedIcon(prefix, IconTint(role, IconEmphasis::Primary));
}

namespace
{
/**
 * @brief Corner grip that reports drags in global coordinates to the panel.
 *
 * Drawing three nested diagonal strokes in the panel's free corner matches the
 * familiar window size grip; the cursor follows the corner's diagonal.
 */
class HoverResizeGrip : public QWidget
{
    Q_OBJECT

public:
    explicit HoverResizeGrip(QWidget *parent = nullptr) : QWidget(parent)
    {
        setObjectName(QStringLiteral("cardHoverResizeGrip"));
        setAttribute(Qt::WA_TranslucentBackground, true);
    }

    void setCorner(bool cornerRight, bool cornerBottom)
    {
        rightCorner = cornerRight;
        bottomCorner = cornerBottom;
        setCursor(rightCorner == bottomCorner ? Qt::SizeFDiagCursor : Qt::SizeBDiagCursor);
        update();
    }

signals:
    void resizePressed(const QPoint &globalPos);
    void resizeMoved(const QPoint &globalPos);
    void resizeReleased(const QPoint &globalPos);

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        QColor ink = palette().color(QPalette::WindowText);
        ink.setAlpha(120);
        painter.setPen(QPen(ink, 1.4, Qt::SolidLine, Qt::RoundCap));

        const auto cornerPoint = [this](int inwardX, int inwardY) {
            return QPoint(rightCorner ? width() - 1 - inwardX : inwardX,
                          bottomCorner ? height() - 1 - inwardY : inwardY);
        };
        for (int k = 0; k < 3; ++k) {
            const int reach = 3 + k * 3;
            painter.drawLine(cornerPoint(2 + reach, 2), cornerPoint(2, 2 + reach));
        }
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            event->accept();
            emit resizePressed(event->globalPosition().toPoint());
            return;
        }
        QWidget::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (event->buttons() & Qt::LeftButton) {
            event->accept();
            emit resizeMoved(event->globalPosition().toPoint());
            return;
        }
        QWidget::mouseMoveEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            event->accept();
            emit resizeReleased(event->globalPosition().toPoint());
            return;
        }
        QWidget::mouseReleaseEvent(event);
    }

private:
    bool rightCorner = true;
    bool bottomCorner = true;
};

/**
 * @brief Renders @p text with its keyboard shortcut as a trailing bracket, e.g. "Clone (Ctrl+J)".
 *
 * The shortcut rides in the label itself: same font, same line, no extra row. A
 * bracket is the smallest mark that still reads as an aside, so the action's name
 * stays the thing the eye lands on while the key stays one glance away.
 */
QString withShortcutHint(const QString &text, const QString &hint)
{
    return hint.isEmpty() ? text : QStringLiteral("%1 (%2)").arg(text, hint);
}

/** @brief Formats @p color as a Qt stylesheet rgba() colour at @p opacityPercent. */
QString styleColorWithOpacity(const QColor &color, int opacityPercent)
{
    const int alpha = qRound(255.0 * qBound(0, opacityPercent, 100) / 100.0);
    return QStringLiteral("rgba(%1, %2, %3, %4)").arg(color.red()).arg(color.green()).arg(color.blue()).arg(alpha);
}
} // namespace

CardHoverWidget::CardHoverWidget(QWidget *parent) : QFrame(parent), currentCard(nullptr), currentPlayer(nullptr)
{
    setObjectName("cardHoverWidget");
    setFrameShape(QFrame::StyledPanel);
    // Qt::ToolTip (Qt::Popup | Qt::Sheet) keeps the panel always on top and holds
    // the input grab. Qt's macOS plugin marks non-exact-Popup windows resizable,
    // so showEvent() clears that native flag to leave the corner grip in charge.
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::ToolTip);
    setAttribute(Qt::WA_DeleteOnClose, false);
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    // Lets the panel background alpha show the board through the popup window.
    setAttribute(Qt::WA_TranslucentBackground, true);
    setMouseTracking(true);
    setContentsMargins(0, 0, 0, 0);

    applyThemeStyle();
    connect(&SettingsCache::instance().cardsDisplay(), &CardsDisplaySettings::hoverPanelOpacityChanged, this, [this]() {
        applyThemeStyle();
        update();
    });
    connect(&SettingsCache::instance().cardsDisplay(), &CardsDisplaySettings::hoverPanelButtonOpacityBoostChanged, this,
            [this]() { applyThemeStyle(); });

    setWindowOpacity(0.0);

    fadeIn = new QPropertyAnimation(this, "windowOpacity", this);
    fadeIn->setDuration(FADE_DURATION_MS);
    fadeIn->setStartValue(0.0);
    fadeIn->setEndValue(1.0);
    fadeIn->setEasingCurve(QEasingCurve::OutCubic);

    fadeOut = new QPropertyAnimation(this, "windowOpacity", this);
    fadeOut->setDuration(FADE_DURATION_MS);
    fadeOut->setStartValue(1.0);
    fadeOut->setEndValue(0.0);
    fadeOut->setEasingCurve(QEasingCurve::OutCubic);
    connect(fadeOut, &QPropertyAnimation::finished, this, &QWidget::hide);

    refreshTimer = new QTimer(this);
    refreshTimer->setSingleShot(true);
    refreshTimer->setInterval(REFRESH_DEBOUNCE_MS);
    connect(refreshTimer, &QTimer::timeout, this, &CardHoverWidget::onCardChanged);

    createImageArea();
    createContentStack();
    createNavBar();

    mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(8);
    mainLayout->addWidget(imageContainer, 0);
    mainLayout->addWidget(sideBar, 0);
    mainLayout->addWidget(contentStack, 1);
    setLayout(mainLayout);
    createResizeGrip();

    showPage(PAGE_INFO);
}

void CardHoverWidget::paintEvent(QPaintEvent *)
{
    const QPalette &pal = QApplication::palette();
    const int opacity = qBound(CardsDisplaySettings::HoverPanelOpacityMin,
                               SettingsCache::instance().cardsDisplay().getHoverPanelOpacity(),
                               CardsDisplaySettings::HoverPanelOpacityMax);
    QColor background = pal.color(QPalette::Window);
    background.setAlpha(qRound(255.0 * opacity / 100.0));

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(pal.color(QPalette::Mid), 1));
    painter.setBrush(background);
    painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 10, 10);
}

void CardHoverWidget::applyThemeStyle()
{
    const QPalette &pal = QApplication::palette();
    const QString windowText = pal.color(QPalette::WindowText).name();
    const QColor baseColor = pal.color(QPalette::Base);
    const QString base = baseColor.name();
    const int panelOpacity = qBound(CardsDisplaySettings::HoverPanelOpacityMin,
                                    SettingsCache::instance().cardsDisplay().getHoverPanelOpacity(),
                                    CardsDisplaySettings::HoverPanelOpacityMax);
    const int maxBoost = CardsDisplaySettings::HoverPanelOpacityMax - panelOpacity;
    const int buttonBoost =
        qBound(CardsDisplaySettings::HoverPanelButtonOpacityBoostMin,
               SettingsCache::instance().cardsDisplay().getHoverPanelButtonOpacityBoost(), maxBoost);
    const QString buttonBase = styleColorWithOpacity(baseColor, panelOpacity + buttonBoost);
    const QString text = pal.color(QPalette::Text).name();
    const QString mid = pal.color(QPalette::Mid).name();
    const QString highlight = pal.color(QPalette::Highlight).name();
    const QString highlightedText = pal.color(QPalette::HighlightedText).name();
    const QString disabled = pal.color(QPalette::PlaceholderText).name();

    // Panel background and border are painted in paintEvent(): with
    // WA_TranslucentBackground Qt skips stylesheet backgrounds on a top-level
    // window. Child surfaces stay transparent so the painted alpha shows the
    // board through; labels, the name input and card art keep their own opaque
    // paints, while button fills add the configured boost to the panel opacity
    // (capped at 100%) so they stand out.
    // Guard: setStyleSheet() itself emits PaletteChange, which would otherwise
    // re-enter applyThemeStyle() via changeEvent() forever (freeze, then stack overflow).
    QString sheet = QStringLiteral("QFrame#cardHoverWidget QFrame,"
                                   "QFrame#cardHoverWidget QStackedWidget,"
                                   "QFrame#cardHoverWidget QWidget#qt_scrollarea_viewport {"
                                   "  background: transparent;"
                                   "}"
                                   "QScrollArea { border: none; }"
                                   "QToolButton#cardHoverNavBtn {"
                                   "  background: %8; color: %3;"
                                   "  border: 1px solid transparent; border-radius: 8px;"
                                   "  padding: 7px 4px; font-size: 11px;"
                                   "}"
                                   "QToolButton#cardHoverNavBtn:hover {"
                                   "  background: %2; border-color: %1;"
                                   "}"
                                   "QToolButton#cardHoverNavBtn:checked {"
                                   "  background: %4; color: %5; border-color: %4;"
                                   "}"
                                   "QLabel#cardHoverName {"
                                   "  color: %7; font-weight: bold; font-size: 12px;"
                                   "}"
                                   "QPushButton#cardHoverActionBtn {"
                                   "  background: %8; color: %3;"
                                   "  border: 1px solid %1; border-radius: 6px;"
                                   "  padding: 5px 10px; font-size: 12px; text-align: center;"
                                   "}"
                                   "QPushButton#cardHoverActionBtn:hover {"
                                   "  background: %4; color: %5; border-color: %4;"
                                   "}"
                                   "QPushButton#cardHoverActionBtn:pressed {"
                                   "  background: %4; color: %5;"
                                   "}"
                                   "QPushButton#cardHoverActionBtn:checked { background: %4; color: %5; }"
                                   "QPushButton#cardHoverActionBtn:disabled { color: %6; }"
                                   "QToolButton#cardHoverGridBtn {"
                                   "  background: %8; color: %3;"
                                   "  border: 1px solid %1; border-radius: 6px;"
                                   "  padding: 6px 4px; font-size: 11px;"
                                   "}"
                                   "QToolButton#cardHoverGridBtn:hover {"
                                   "  background: %4; color: %5; border-color: %4;"
                                   "}"
                                   "QToolButton#cardHoverGridBtn:pressed {"
                                   "  background: %4; color: %5;"
                                   "}"
                                   "QToolButton#cardHoverGridBtn:checked { background: %4; color: %5; }"
                                   "QToolButton#cardHoverGridBtn:disabled { color: %6; }"
                                   "QLabel#cardHoverSectionHeader {"
                                   "  background: %1; color: %7;"
                                   "  border-radius: 4px; padding: 3px 6px;"
                                   "  font-weight: bold; font-size: 11px;"
                                   "}"
                                   "QLabel#cardHoverNote { color: %6; font-style: italic; font-size: 11px; }"
                                   "QLineEdit#cardHoverNameEdit {"
                                   "  color: %3; background: %2; border: 1px solid %1;"
                                   "  border-radius: 3px; padding: 2px;"
                                   "  font-weight: bold; font-size: 13px;"
                                   "}"
                                   // Accent edge on the resting P/T pill: the cue that the
                                   // control rows live behind it, and the divider once they lift out.
                                   "QLabel#cardHoverPTPill {"
                                   "  border-top: 2px solid %4;"
                                   "}")
                        .arg(mid, base, text, highlight, highlightedText, disabled, windowText, buttonBase);
    if (sheet == styleSheet()) {
        return;
    }
    setStyleSheet(sheet);
}

// ---------- Overlay styling (dark scrims over the card artwork) ----------

static QString overlayBgStyle()
{
    return QStringLiteral("background-color: rgba(0, 0, 0, 180);"
                          "border-radius: %1px;")
        .arg(OVERLAY_CORNER_RADIUS);
}

/** @brief Clamps @p start so that a run of @p size stays within [@p origin, @p origin + @p extent]. */
static int clampToSpan(int origin, int extent, int size, int start)
{
    if (size >= extent) {
        return origin;
    }
    return qBound(origin, start, origin + extent - size);
}

// ---------- Image area with overlaid controls ----------

void CardHoverWidget::createImageArea()
{
    imageContainer = new QWidget(this);
    imageContainer->setObjectName("cardHoverImageContainer");
    imageContainer->setMouseTracking(true);

    pic = new CardInfoPictureWidget(imageContainer);
    pic->setObjectName("cardHoverPic");
    pic->setMouseTracking(true);
    pic->setHoverToZoomEnabled(false);
    resizePicture(SettingsCache::instance().cardsDisplay().getHoverZoomPanelSize().width());

    // Zero margins and spacing; pin the picture to the anchored edge of its container:
    // the panel can be taller than the card art (custom panel height), and a centred
    // picture would both detach the name bar from the art and sit away from the zoomed
    // board card's landing slot.
    pictureLayout = QtUtils::makeLayout<QVBoxLayout>(imageContainer, 0);
    pictureLayout->addWidget(pic, 0, Qt::AlignTop);

    createNameBarOverlay();
    createPTOverlay();

    pic->installEventFilter(this);
    // The artwork rect is only known after the pixmap is drawn (letterboxing, sideways-card
    // rotation), so re-anchor the overlays once it lands.
    connect(pic, &CardInfoPictureWidget::artRectChanged, this, &CardHoverWidget::positionOverlays,
            Qt::QueuedConnection);
}

// ---------- Name bar overlay (top of card) ----------

void CardHoverWidget::createNameBarOverlay()
{
    nameBarOverlay = new QWidget(imageContainer);
    nameBarOverlay->setObjectName("cardHoverNameBar");
    nameBarOverlay->setMouseTracking(true);
    nameBarOverlay->setStyleSheet(overlayBgStyle());

    nameLabel = new QLabel(nameBarOverlay);
    nameLabel->setObjectName("cardHoverNameLabel");
    nameLabel->setAlignment(Qt::AlignCenter);
    nameLabel->setStyleSheet(
        "color: white; font-weight: bold; font-size: 13px; background: transparent; padding: 2px;");
    nameLabel->setWordWrap(false);

    nameEdit = new QLineEdit(nameBarOverlay);
    nameEdit->setObjectName("cardHoverNameEdit");
    nameEdit->setAlignment(Qt::AlignCenter);
    nameEdit->setFixedHeight(22);
    nameEdit->setPlaceholderText(tr("Set annotation..."));
    nameEdit->setVisible(false);
    connect(nameEdit, &QLineEdit::editingFinished, this, [this]() {
        if (!nameEdit->isVisible()) {
            return;
        }
        if (canModifyCurrentCard()) {
            if (auto *actions = currentCard->getOwner()->getPlayerActions()) {
                QList<CardState *> cardList{currentCard->getState()};
                actions->actSetAnnotation(cardList, nameEdit->text());
            }
        }
        nameEdit->setVisible(false);
        nameLabel->setVisible(true);
        refreshDisplay();
    });

    annotationLabel = new QLabel(nameBarOverlay);
    annotationLabel->setObjectName("cardHoverAnnotationLabel");
    annotationLabel->setAlignment(Qt::AlignCenter);
    annotationLabel->setStyleSheet(
        "color: #dddddd; font-style: italic; font-size: 11px; background: transparent; padding: 1px;");
    annotationLabel->setWordWrap(false);
    annotationLabel->setVisible(false);

    auto *nameLayout = new QVBoxLayout(nameBarOverlay);
    nameLayout->setContentsMargins(6, 3, 6, 3);
    nameLayout->setSpacing(1);
    nameLayout->addWidget(nameLabel);
    nameLayout->addWidget(nameEdit);
    nameLayout->addWidget(annotationLabel);
    nameBarOverlay->setLayout(nameLayout);

    nameLabel->installEventFilter(this);
}

// ---------- P/T overlay (bottom-right of card): pill at rest, controls on hover ----------

void CardHoverWidget::createPTOverlay()
{
    ptOverlay = new QWidget(imageContainer);
    ptOverlay->setObjectName("cardHoverPTOverlay");
    ptOverlay->setMouseTracking(true);
    ptOverlay->setStyleSheet(overlayBgStyle());

    auto getActions = [this]() -> PlayerActions * {
        if (currentCard && currentCard->getOwner()) {
            return currentCard->getOwner()->getPlayerActions();
        }
        return nullptr;
    };
    auto cardList = [this]() -> QList<CardState *> {
        return currentCard && currentCard->getState() ? QList<CardState *>{currentCard->getState()}
                                                      : QList<CardState *>();
    };

    // Control rows: hidden at rest, shown while the P/T area is hovered.
    ptControls = new QWidget(ptOverlay);
    ptControls->setObjectName("cardHoverPTControls");
    ptControls->setMouseTracking(true);
    ptControls->setStyleSheet(QStringLiteral("background: transparent;"));

    // Value pill: the resting state, and the bottom (never-moving) row of the stack.
    // The accent top edge is the only cue that controls sit behind the pill; it doubles
    // as the divider between the pill and the rows once they are lifted out.
    ptPillLabel = new QLabel(ptOverlay);
    ptPillLabel->setObjectName("cardHoverPTPill");
    ptPillLabel->setAlignment(Qt::AlignCenter);
    // The accent top edge (the only cue that controls sit behind the pill) comes from the
    // palette-driven sheet in applyThemeStyle(), so it follows theme switches.
    ptPillLabel->setStyleSheet(QStringLiteral("color: white; font-weight: bold; font-size: 12px;"
                                              " background: transparent; padding: 0 %1px;")
                                   .arg(PT_PILL_TEXT_PADDING));
    ptPillLabel->setMinimumHeight(PT_PILL_MIN_HEIGHT);
    // Seed text: the resting size has to exist before the first card is shown.
    ptPillLabel->setText(QStringLiteral("00/00"));

    ptPowerLabel = new QLabel(ptControls);
    ptPowerLabel->setObjectName("cardHoverPTPowerValue");
    ptPowerLabel->setAlignment(Qt::AlignCenter);
    ptPowerLabel->setStyleSheet(
        "color: white; font-weight: bold; font-size: 12px; background: transparent; padding: 0 2px;");
    ptPowerLabel->setMinimumWidth(28);

    ptToughLabel = new QLabel(ptControls);
    ptToughLabel->setObjectName("cardHoverPTToughValue");
    ptToughLabel->setAlignment(Qt::AlignCenter);
    ptToughLabel->setStyleSheet(
        "color: white; font-weight: bold; font-size: 12px; background: transparent; padding: 0 2px;");
    ptToughLabel->setMinimumWidth(28);

    btnDecP = createOverlayButton("-P", tr("Decrease power"), [getActions, cardList]() {
        if (auto *a = getActions()) {
            a->actDecP(cardList());
        }
    });
    btnIncP = createOverlayButton("+P", tr("Increase power"), [getActions, cardList]() {
        if (auto *a = getActions()) {
            a->actIncP(cardList());
        }
    });
    btnDecT = createOverlayButton("-T", tr("Decrease toughness"), [getActions, cardList]() {
        if (auto *a = getActions()) {
            a->actDecT(cardList());
        }
    });
    btnIncT = createOverlayButton("+T", tr("Increase toughness"), [getActions, cardList]() {
        if (auto *a = getActions()) {
            a->actIncT(cardList());
        }
    });
    btnSetPT = createOverlayButton("SET", tr("Set power/toughness..."), [this, getActions, cardList]() {
        runModalAction([getActions, cardList]() {
            if (auto *a = getActions()) {
                a->actRequestSetPTDialog(cardList());
            }
        });
    });
    btnResetPT = createOverlayButton("RST", tr("Reset power/toughness"), [getActions, cardList]() {
        if (auto *a = getActions()) {
            a->actResetPT(cardList());
        }
    });

    auto *powerRow = new QHBoxLayout();
    powerRow->setSpacing(2);
    powerRow->addWidget(btnDecP);
    powerRow->addWidget(ptPowerLabel);
    powerRow->addWidget(btnIncP);

    auto *toughRow = new QHBoxLayout();
    toughRow->setSpacing(2);
    toughRow->addWidget(btnDecT);
    toughRow->addWidget(ptToughLabel);
    toughRow->addWidget(btnIncT);

    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(2);
    btnRow->addWidget(btnSetPT);
    btnRow->addWidget(btnResetPT);

    auto *controlsLayout = new QVBoxLayout(ptControls);
    controlsLayout->setContentsMargins(4, 3, 4, 3);
    controlsLayout->setSpacing(2);
    controlsLayout->addLayout(powerRow);
    controlsLayout->addLayout(toughRow);
    controlsLayout->addLayout(btnRow);
    ptControls->setLayout(controlsLayout);

    auto *ptLayout = new QVBoxLayout(ptOverlay);
    ptLayout->setContentsMargins(0, 0, 0, 0);
    ptLayout->setSpacing(2);
    ptLayout->addWidget(ptControls);
    ptLayout->addWidget(ptPillLabel);
    ptOverlay->setLayout(ptLayout);

    // Both states are driven from sizes cached here: hiding the controls would shrink
    // layout()->sizeHint(), so the two states must not be measured from the live layout.
    ptFullSize = ptLayout->sizeHint();
    ptControls->setVisible(false);
    ptCompactSize = measureCompactPTSize();
    ptPillLabel->clear();
    ptOverlay->resize(ptCompactSize);

    // The whole subtree feeds the hover zoom state: moving onto a button must not read as a leave.
    ptOverlay->installEventFilter(this);
    const QList<QWidget *> ptChildren = ptOverlay->findChildren<QWidget *>();
    for (QWidget *child : ptChildren) {
        child->installEventFilter(this);
    }

    ptOverlay->setVisible(false);
}

// ---------- Nav strip: vertical icon buttons with horizontal text ----------

void CardHoverWidget::createNavBar()
{
    sideBar = new QWidget(this);
    sideBar->setObjectName("cardHoverSideBar");

    navGroup = new QButtonGroup(sideBar);
    navGroup->setExclusive(true);

    navInfoBtn = createNavButton(tr("Info"), categoryTabIcon(QStringLiteral("icons/info")), PAGE_INFO);
    navMainBtn = createNavButton(tr("Main"), categoryTabIcon(QStringLiteral("icons/settings")), PAGE_MAIN);
    navMoveBtn = createNavButton(tr("Move"), categoryTabIcon(QStringLiteral("icons/swap")), PAGE_MOVE);
    navCounterBtn = createNavButton(tr("Counters"), categoryTabIcon(QStringLiteral("icons/increment")), PAGE_COUNTER);
    navTokenBtn = createNavButton(tr("Tokens"), categoryTabIcon(QStringLiteral("icons/dragon")), PAGE_TOKEN);

    connect(navGroup, &QButtonGroup::idClicked, this, [this](int id) { contentStack->setCurrentIndex(id); });

    auto *barLayout = new QVBoxLayout(sideBar);
    barLayout->setContentsMargins(0, 0, 0, 0);
    barLayout->setSpacing(4);
    barLayout->setAlignment(Qt::AlignTop);
    barLayout->addWidget(navInfoBtn);
    barLayout->addWidget(navMainBtn);
    barLayout->addWidget(navMoveBtn);
    barLayout->addWidget(navCounterBtn);
    barLayout->addWidget(navTokenBtn);
    barLayout->addStretch(1);
    sideBar->setLayout(barLayout);
}

QToolButton *CardHoverWidget::createNavButton(const QString &title, const QIcon &icon, int pageIndex)
{
    // Pages answer their strip position: 1 is Info, 2 Main, and so on. Fixed rather
    // than configurable: they are the panel's own mnemonic, not a game action.
    const QString digitText = QString::number(pageIndex + 1);

    auto *btn = new QToolButton(sideBar);
    btn->setObjectName("cardHoverNavBtn");
    btn->setText(withShortcutHint(title, digitText));
    btn->setIcon(icon);
    btn->setIconSize(QSize(NAV_ICON_SIZE, NAV_ICON_SIZE));
    btn->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    btn->setCheckable(true);
    btn->setAutoExclusive(true);
    btn->setMinimumWidth(NAV_BUTTON_WIDTH);
    btn->setToolTip(tr("%1 (%2)").arg(title, digitText));
    navGroup->addButton(btn, pageIndex);

    const QKeySequence digit(QKeyCombination(Qt::Key(Qt::Key_1 + pageIndex)));
    navShortcutBindings.append({QList<QKeySequence>{digit}, btn});
    return btn;
}

void CardHoverWidget::showPage(int index)
{
    contentStack->setCurrentIndex(index);
    if (auto *btn = navGroup->button(index)) {
        btn->setChecked(true);
    }
}

// ---------- Content pages (no nested tab bars) ----------

void CardHoverWidget::createContentStack()
{
    contentStack = new QStackedWidget(this);
    contentStack->setMinimumWidth(TAB_MIN_WIDTH);
    contentStack->setMaximumWidth(TAB_MAX_WIDTH);

    infoPage = new QWidget(contentStack);
    text = new CardInfoTextWidget(infoPage);
    text->setObjectName("cardHoverText");
    connect(text, &CardInfoTextWidget::linkActivated, this, [this](const QString &cardName) {
        ExactCard card = CardDatabaseManager::query()->guessCard({cardName});
        if (!card.isEmpty()) {
            text->setCard(card);
        }
    });

    auto *infoScroll = new QScrollArea(infoPage);
    infoScroll->setWidget(text);
    infoScroll->setWidgetResizable(true);
    infoScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    infoScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    infoScroll->setFrameShape(QFrame::NoFrame);

    infoPageLayout = new QVBoxLayout(infoPage);
    infoPageLayout->setContentsMargins(4, 4, 4, 4);
    infoPageLayout->addWidget(infoScroll, 1);
    infoPage->setLayout(infoPageLayout);

    mainPage = makeStackPage(mainPageLayout);
    movePage = makeStackPage(movePageLayout);
    counterPage = makeStackPage(counterPageLayout);
    tokenPage = makeStackPage(tokenPageLayout);

    contentStack->addWidget(infoPage);
    contentStack->addWidget(mainPage);
    contentStack->addWidget(movePage);
    contentStack->addWidget(counterPage);
    contentStack->addWidget(tokenPage);
}

QWidget *CardHoverWidget::makeStackPage(QVBoxLayout *&layout)
{
    auto *page = new QWidget(contentStack);
    auto *inner = new QWidget(page);
    layout = new QVBoxLayout(inner);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);
    layout->setAlignment(Qt::AlignTop);
    inner->setLayout(layout);

    auto *scroll = new QScrollArea(page);
    scroll->setWidget(inner);
    scroll->setWidgetResizable(true);
    // QScrollArea turns on autoFillBackground for its widget; keep the action
    // pages transparent so the panel's painted opacity shows through.
    inner->setAutoFillBackground(false);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(scroll, 1);
    page->setLayout(outer);

    return page;
}

QPushButton *CardHoverWidget::createSmallButton(const QString &text,
                                                const std::function<void()> &slot,
                                                QWidget *parent,
                                                const QString &shortcutName)
{
    return createSmallButton(text, QString(), slot, parent, shortcutName);
}

// Packs icon-over-text tool buttons into a uniform grid so action pages use the full width.
class ButtonGrid
{
public:
    explicit ButtonGrid(QVBoxLayout *layout, int columns = 2) : columns(columns)
    {
        grid = new QGridLayout();
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setSpacing(4);
        layout->addLayout(grid);
    }

    void addSection(QWidget *header)
    {
        if (col != 0) {
            ++row;
            col = 0;
        }
        grid->addWidget(header, row++, 0, 1, columns);
    }

    void addButton(QWidget *button)
    {
        grid->addWidget(button, row, col++);
        if (col >= columns) {
            col = 0;
            ++row;
        }
    }

private:
    QGridLayout *grid;
    int columns;
    int row = 0;
    int col = 0;
};

QToolButton *CardHoverWidget::createGridButton(const QString &text,
                                               const QIcon &icon,
                                               const std::function<void()> &slot,
                                               QWidget *parent,
                                               const QString &tooltip,
                                               const QString &shortcutName)
{
    auto *btn = new QToolButton(parent);
    btn->setObjectName("cardHoverGridBtn");
    btn->setText(text);
    // Short cell labels can clip; the full text is always one hover away.
    btn->setToolTip(tooltip.isEmpty() ? text : tooltip);
    btn->setIcon(icon);
    btn->setIconSize(QSize(22, 22));
    btn->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    btn->setMinimumHeight(58);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(btn, &QToolButton::clicked, this, [slot]() { slot(); });
    bindShortcut(btn, shortcutName);
    return btn;
}

QPushButton *CardHoverWidget::createSmallButton(const QString &text,
                                                const QString &tooltip,
                                                const std::function<void()> &slot,
                                                QWidget *parent,
                                                const QString &shortcutName)
{
    auto *btn = new QPushButton(parent ? parent : contentStack);
    btn->setText(text);
    btn->setObjectName("cardHoverActionBtn");
    btn->setMinimumHeight(30);
    if (!tooltip.isEmpty()) {
        btn->setToolTip(tooltip);
    }
    connect(btn, &QPushButton::clicked, this, [slot]() { slot(); });
    bindShortcut(btn, shortcutName);
    return btn;
}

void CardHoverWidget::bindShortcut(QAbstractButton *button, const QString &shortcutName)
{
    if (!button || shortcutName.isEmpty()) {
        return;
    }
    const QList<QKeySequence> configured = SettingsCache::instance().shortcuts().getShortcut(shortcutName);
    // Only one-combination shortcuts are routed through the panel: a multi-step
    // sequence would have to swallow its first combination on the off chance the
    // rest follows, stealing it from the game's own shortcut map.
    QList<QKeySequence> keys;
    for (const QKeySequence &sequence : configured) {
        if (sequence.count() == 1) {
            keys.append(sequence);
        }
    }
    if (keys.isEmpty()) {
        return;
    }
    actionShortcutBindings.append({keys, button});
    // Same font, same line: the key is a reminder riding along with the label.
    button->setText(withShortcutHint(button->text(), keys.first().toString(QKeySequence::NativeText)));
}

QAbstractButton *CardHoverWidget::shortcutButtonFor(const QKeySequence &pressed) const
{
    if (pressed.count() != 1) {
        return nullptr;
    }
    const auto findButton = [&pressed](const QList<ShortcutBinding> &bindings) -> QAbstractButton * {
        for (const ShortcutBinding &binding : bindings) {
            QAbstractButton *button = binding.button;
            // A button on a hidden page is still reachable: the shortcut belongs to the
            // card, not to the page the user happens to be looking at.
            if (!button || !button->isEnabled()) {
                continue;
            }
            for (const QKeySequence &candidate : binding.keys) {
                if (candidate == pressed) {
                    return button;
                }
            }
        }
        return nullptr;
    };
    if (QAbstractButton *nav = findButton(navShortcutBindings)) {
        return nav;
    }
    return findButton(actionShortcutBindings);
}

bool CardHoverWidget::handlesShortcutKey(const QKeySequence &pressed) const
{
    return shortcutButtonFor(pressed) != nullptr;
}

bool CardHoverWidget::activateShortcutKey(const QKeySequence &pressed)
{
    QAbstractButton *button = shortcutButtonFor(pressed);
    if (!button) {
        return false;
    }
    button->click();
    return true;
}

QPushButton *
CardHoverWidget::createOverlayButton(const QString &text, const QString &tooltip, const std::function<void()> &slot)
{
    const QPalette &pal = QApplication::palette();
    QColor bg = pal.color(QPalette::Dark);
    bg.setAlpha(180);
    QColor hoverBg = pal.color(QPalette::Mid);
    hoverBg.setAlpha(200);
    QColor pressBg = pal.color(QPalette::Shadow);
    pressBg.setAlpha(200);
    QColor fg = pal.color(QPalette::ButtonText);

    auto *btn = new QPushButton(text, imageContainer);
    btn->setObjectName("cardHoverOverlayBtn");
    btn->setToolTip(tooltip);
    btn->setFixedSize(OVERLAY_BTN_SIZE + 8, OVERLAY_BTN_SIZE);
    btn->setFlat(true);
    btn->setStyleSheet(QStringLiteral("QPushButton {"
                                      "  color: %1; font-size: 10px; font-weight: bold;"
                                      "  background: %2; border: none;"
                                      "  border-radius: 3px;"
                                      "}"
                                      "QPushButton:hover { background: %3; }"
                                      "QPushButton:pressed { background: %4; }")
                           .arg(fg.name(), bg.name(), hoverBg.name(), pressBg.name()));
    connect(btn, &QPushButton::clicked, this, [slot]() { slot(); });
    return btn;
}

QLabel *CardHoverWidget::createSectionHeader(const QString &text, QWidget *parent)
{
    auto *lbl = new QLabel(text, parent);
    lbl->setObjectName("cardHoverSectionHeader");
    lbl->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    lbl->setMinimumHeight(22);
    return lbl;
}

QLabel *CardHoverWidget::createNoteLabel(const QString &text, QWidget *parent)
{
    auto *lbl = new QLabel(text, parent);
    lbl->setObjectName("cardHoverNote");
    lbl->setAlignment(Qt::AlignCenter);
    lbl->setWordWrap(true);
    return lbl;
}

// ---------- Live updates: stay in sync while the popup is open ----------

void CardHoverWidget::connectCardSignals()
{
    if (!currentCard) {
        return;
    }
    if (CardState *state = currentCard->getState()) {
        connect(state, &CardState::stateChanged, this, &CardHoverWidget::scheduleRefresh);
    }
    connect(currentCard, &CardItem::tappedChanged, this, &CardHoverWidget::scheduleRefresh);
    connect(currentCard, &CardItem::faceDownChanged, this, &CardHoverWidget::scheduleRefresh);
    connect(currentCard, &QObject::destroyed, this, &CardHoverWidget::onCardDestroyed);
}

void CardHoverWidget::disconnectCardSignals()
{
    if (currentCard) {
        if (CardState *state = currentCard->getState()) {
            disconnect(state, nullptr, this, nullptr);
        }
        disconnect(currentCard, nullptr, this, nullptr);
    }
}

void CardHoverWidget::scheduleRefresh()
{
    if (!currentCard) {
        return;
    }
    if (!refreshTimer->isActive()) {
        refreshTimer->start();
    }
}

void CardHoverWidget::onCardChanged()
{
    if (!currentCard) {
        return;
    }

    // The underlying card may have changed identity (copy effects, flip to another face)
    ExactCard now = currentCard->getCard();
    if (now.getCardPtr() != shownCard.getCardPtr()) {
        shownCard = now;
        pic->setCard(now);
        text->setCard(now);
        nameLabel->setText(now.getInfo().getName());
    }

    refreshDisplay();
    rebuildActionsForZone();
    positionOverlays();
}

void CardHoverWidget::onCardDestroyed()
{
    // Never touch the sender here: it is mid-teardown. Qt already auto-disconnects
    // its signals, so just drop our reference; clearCard() then skips sender access.
    currentCard = nullptr;
    clearCard();
    hideAnimated();
}

// ---------- Grouped action builders (mirror CardMenu per zone) ----------

bool CardHoverWidget::canModifyCurrentCard() const
{
    if (!currentCard || !currentCard->getOwner() || !currentPlayer) {
        return false;
    }
    if (!currentPlayer->getLogic()->isControllable()) {
        return false;
    }
    // A revealed zone we cannot write to is read-only even for its owner.
    if (auto *view = qobject_cast<ZoneViewZoneLogic *>(currentCard->getZone())) {
        if (view->getRevealZone() && !view->getWriteableRevealZone()) {
            return false;
        }
    }
    return true;
}

void CardHoverWidget::rebuildActionsForZone()
{
    clearLayout(mainPageLayout);
    clearLayout(movePageLayout);
    clearLayout(counterPageLayout);
    clearLayout(tokenPageLayout);
    // The page buttons were just detached; their shortcuts go with them.
    actionShortcutBindings.clear();

    if (!currentCard || !currentPlayer) {
        return;
    }

    auto *card = currentCard.data();
    QList<CardState *> cardList{card->getState()};

    const bool canModify = canModifyCurrentCard();

    QString zoneName = card->getZone() ? card->getZone()->getName() : QString();

    buildMainTab(cardList, zoneName, canModify);
    buildMoveTab(cardList, zoneName, canModify);
    buildCounterTab(cardList, zoneName, canModify);
    buildTokenTab(card, canModify);
}

void CardHoverWidget::buildMainTab(const QList<CardState *> &cardList, const QString &zoneName, bool canModify)
{
    auto *layout = mainPageLayout;
    auto *card = currentCard.data();
    auto *player = currentPlayer.data();
    auto *actions = player->getLogic()->getPlayerActions();
    auto *gameScene = player->getGameScene();
    auto invoke = [actions, cardList](CardMenuActionType type) {
        return [actions, cardList, type]() { actions->cardMenuAction(cardList, type); };
    };
    auto attach = [card]() { card->drawAttachArrow(); };
    auto drawArrow = [card]() { card->drawArrow(Qt::red); };

    if (!canModify) {
        ButtonGrid grid(layout);
        grid.addSection(createSectionHeader(tr("Revealed"), mainPage));
        grid.addButton(createGridButton(
            tr("Hide"), semanticActionIcon(QStringLiteral("icons/arrow_left"), AppColor::Informational),
            [actions, cardList]() { actions->actHide(cardList); }, mainPage, {}, QStringLiteral("Player/aHide")));
        grid.addButton(createGridButton(tr("Clone"),
                                        semanticActionIcon(QStringLiteral("icons/increment"), AppColor::Positive),
                                        invoke(cmClone), mainPage, {}, QStringLiteral("Player/aClone")));
        grid.addSection(createSectionHeader(tr("Select"), mainPage));
        grid.addButton(createGridButton(
            tr("Select All"), semanticActionIcon(QStringLiteral("icons/search"), AppColor::Informational),
            [gameScene, card]() { gameScene->selectAllInZone(card); }, mainPage, {},
            QStringLiteral("Player/aSelectAll")));
        grid.addButton(createGridButton(
            tr("Select Column"), semanticActionIcon(QStringLiteral("icons/filter"), AppColor::Informational),
            [gameScene, card]() { gameScene->selectSameColumn(card); }, mainPage, {},
            QStringLiteral("Player/aSelectColumn")));
        layout->addStretch(1);
        return;
    }

    if (zoneName == ZoneNames::TABLE) {
        ButtonGrid grid(layout);
        grid.addSection(createSectionHeader(tr("Battlefield"), mainPage));
        grid.addButton(createGridButton(tr("Tap / Untap"),
                                        semanticActionIcon(QStringLiteral("icons/sync"), AppColor::Informational),
                                        invoke(cmTap), mainPage, {}, QStringLiteral("Player/aTap")));
        auto *doesntUntap = createGridButton(
            tr("Skip untapping"), semanticActionIcon(QStringLiteral("icons/lock"), AppColor::Informational),
            [actions, cardList]() { actions->cardMenuAction(cardList, cmDoesntUntap); }, mainPage, {},
            QStringLiteral("Player/aDoesntUntap"));
        doesntUntap->setCheckable(true);
        doesntUntap->setChecked(card->getDoesntUntap());
        grid.addButton(doesntUntap);
        grid.addButton(createGridButton(tr("Clone"),
                                        semanticActionIcon(QStringLiteral("icons/increment"), AppColor::Positive),
                                        invoke(cmClone), mainPage, {}, QStringLiteral("Player/aClone")));
        grid.addButton(createGridButton(tr("Attach to card..."),
                                        semanticActionIcon(QStringLiteral("icons/pin"), AppColor::Positive), attach,
                                        mainPage, {}, QStringLiteral("Player/aAttach")));
        grid.addButton(createGridButton(tr("Draw arrow..."),
                                        semanticActionIcon(QStringLiteral("icons/share"), AppColor::Marked), drawArrow,
                                        mainPage, {}, QStringLiteral("Player/aDrawArrow")));
        grid.addButton(createGridButton(
            tr("Set annotation..."), semanticActionIcon(QStringLiteral("icons/pencil"), AppColor::Marked),
            [this, actions, cardList]() {
                runModalAction([actions, cardList]() { actions->actRequestSetAnnotationDialog(cardList); });
            },
            mainPage, {}, QStringLiteral("Player/aSetAnnotation")));
        grid.addButton(createGridButton(tr("Turn Over"),
                                        semanticActionIcon(QStringLiteral("icons/swap"), AppColor::Hidden),
                                        invoke(cmFlip), mainPage, {}, QStringLiteral("Player/aFlip")));
        if (card->getFaceDown()) {
            grid.addButton(createGridButton(tr("Peek at card face"),
                                            semanticActionIcon(QStringLiteral("icons/view"), AppColor::Hidden),
                                            invoke(cmPeek), mainPage, {}, QStringLiteral("Player/aPeek")));
        }
        if (card->getAttachedTo()) {
            grid.addButton(createGridButton(
                tr("Unattach"), semanticActionIcon(QStringLiteral("icons/arrow_undo"), AppColor::Negative),
                [actions, cardList]() { actions->actUnattach(cardList); }, mainPage, {},
                QStringLiteral("Player/aUnattach")));
        }
        grid.addButton(createGridButton(
            tr("Reduce life"), semanticActionIcon(QStringLiteral("icons/arrow_down"), AppColor::Negative),
            [actions, cardList]() { actions->actReduceLifeByPower(cardList); }, mainPage, {},
            QStringLiteral("Player/aReduceLifeByPower")));
        grid.addSection(createSectionHeader(tr("Select"), mainPage));
        grid.addButton(createGridButton(
            tr("Select All"), semanticActionIcon(QStringLiteral("icons/search"), AppColor::Informational),
            [gameScene, card]() { gameScene->selectAllInZone(card); }, mainPage, {},
            QStringLiteral("Player/aSelectAll")));
        grid.addButton(createGridButton(
            tr("Select Row"), semanticActionIcon(QStringLiteral("icons/filter"), AppColor::Informational),
            [gameScene, card]() { gameScene->selectSameRow(card); }, mainPage, {},
            QStringLiteral("Player/aSelectRow")));
    } else if (!zoneName.isEmpty()) {
        ButtonGrid grid(layout);
        grid.addSection(createSectionHeader(tr("Zone"), mainPage));
        grid.addButton(createGridButton(
            tr("Play"), semanticActionIcon(QStringLiteral("icons/arrow_right"), AppColor::Positive),
            [actions, cardList]() { actions->actPlay(cardList); }, mainPage, {}, QStringLiteral("Player/aPlay")));
        grid.addButton(createGridButton(
            tr("Play Face Down"), semanticActionIcon(QStringLiteral("icons/arrow_right"), AppColor::Hidden),
            [actions, cardList]() { actions->actPlayFacedown(cardList); }, mainPage, {},
            QStringLiteral("Player/aPlayFacedown")));
        grid.addButton(createGridButton(tr("Clone"),
                                        semanticActionIcon(QStringLiteral("icons/increment"), AppColor::Positive),
                                        invoke(cmClone), mainPage, {}, QStringLiteral("Player/aClone")));
        if (zoneName == ZoneNames::STACK || zoneName == ZoneNames::HAND || zoneName == ZoneNames::GRAVE ||
            zoneName == ZoneNames::EXILE) {
            grid.addButton(createGridButton(tr("Attach to card..."),
                                            semanticActionIcon(QStringLiteral("icons/pin"), AppColor::Positive), attach,
                                            mainPage, {}, QStringLiteral("Player/aAttach")));
            grid.addButton(createGridButton(tr("Draw arrow..."),
                                            semanticActionIcon(QStringLiteral("icons/share"), AppColor::Marked),
                                            drawArrow, mainPage, {}, QStringLiteral("Player/aDrawArrow")));
        }
        grid.addSection(createSectionHeader(tr("Select"), mainPage));
        grid.addButton(createGridButton(
            tr("Select All"), semanticActionIcon(QStringLiteral("icons/search"), AppColor::Informational),
            [gameScene, card]() { gameScene->selectAllInZone(card); }, mainPage, {},
            QStringLiteral("Player/aSelectAll")));
        if (qobject_cast<ZoneViewZoneLogic *>(card->getZone())) {
            grid.addButton(createGridButton(
                tr("Select Column"), semanticActionIcon(QStringLiteral("icons/filter"), AppColor::Informational),
                [gameScene, card]() { gameScene->selectSameColumn(card); }, mainPage, {},
                QStringLiteral("Player/aSelectColumn")));
        }
    } else {
        layout->addWidget(createNoteLabel(tr("No card actions here — see the Move tab."), mainPage));
    }

    layout->addStretch(1);
}

void CardHoverWidget::buildMoveTab(const QList<CardState *> &cardList, const QString &zoneName, bool canModify)
{
    auto *layout = movePageLayout;
    if (!canModify) {
        layout->addWidget(createNoteLabel(tr("Read-only."), movePage));
        layout->addStretch(1);
        return;
    }

    auto *player = currentPlayer.data();
    auto *actions = player->getLogic()->getPlayerActions();
    auto invoke = [actions, cardList](CardMenuActionType type) {
        return [actions, cardList, type]() { actions->cardMenuAction(cardList, type); };
    };

    ButtonGrid grid(layout);
    grid.addSection(createSectionHeader(tr("Move to"), movePage));
    grid.addButton(createGridButton(
        tr("Top of library"), semanticActionIcon(QStringLiteral("icons/arrow_to_top"), AppColor::Movement),
        invoke(cmMoveToTopLibrary), movePage, {}, QStringLiteral("Player/aMoveToTopLibrary")));
    grid.addButton(createGridButton(
        tr("X from top..."), semanticActionIcon(QStringLiteral("icons/search"), AppColor::Movement),
        [actions]() { actions->actRequestMoveCardXCardsFromTopDialog(); }, movePage, tr("X from top of library...")));
    grid.addButton(createGridButton(
        tr("Bottom of library"), semanticActionIcon(QStringLiteral("icons/arrow_to_bottom"), AppColor::Movement),
        invoke(cmMoveToBottomLibrary), movePage, {}, QStringLiteral("Player/aMoveToBottomLibrary")));
    grid.addButton(createGridButton(tr("Table"), semanticActionIcon(QStringLiteral("icons/player"), AppColor::Positive),
                                    invoke(cmMoveToTable), movePage, {}, QStringLiteral("Player/aMoveToTable")));
    grid.addButton(createGridButton(tr("Hand"),
                                    semanticActionIcon(QStringLiteral("icons/arrow_left"), AppColor::Positive),
                                    invoke(cmMoveToHand), movePage, {}, QStringLiteral("Player/aMoveToHand")));
    grid.addButton(
        createGridButton(tr("Graveyard"), semanticActionIcon(QStringLiteral("icons/arrow_down"), AppColor::Negative),
                         invoke(cmMoveToGraveyard), movePage, {}, QStringLiteral("Player/aMoveToGraveyard")));
    grid.addButton(createGridButton(tr("Exile"),
                                    semanticActionIcon(QStringLiteral("icons/arrow_right"), AppColor::Informational),
                                    invoke(cmMoveToExile), movePage, {}, QStringLiteral("Player/aMoveToExile")));

    // Reveal actions live on hand / custom zones in CardMenu
    if (!zoneName.isEmpty() && zoneName != ZoneNames::TABLE && zoneName != ZoneNames::STACK &&
        zoneName != ZoneNames::GRAVE && zoneName != ZoneNames::EXILE) {
        auto *game = player->getLogic()->getGame();
        if (game && game->getPlayerManager()) {
            grid.addSection(createSectionHeader(tr("Reveal to..."), movePage));
            grid.addButton(createGridButton(
                tr("All players"), semanticActionIcon(QStringLiteral("icons/share"), AppColor::Informational),
                [actions, cardList]() {
                    auto *fake = new QAction(nullptr);
                    fake->setData(-1);
                    actions->actReveal(cardList, fake);
                    fake->deleteLater();
                },
                movePage, {}, QStringLiteral("Player/aRevealToAll")));
            const auto players = game->getPlayerManager()->getPlayers().values();
            for (auto *other : players) {
                if (other == player->getLogic()) {
                    continue;
                }
                QString name = other->getPlayerInfo().getName();
                int id = other->getPlayerInfo().id;
                grid.addButton(createGridButton(
                    name, semanticActionIcon(QStringLiteral("icons/player"), AppColor::Informational),
                    [actions, cardList, id]() {
                        auto *fake = new QAction(nullptr);
                        fake->setData(id);
                        actions->actReveal(cardList, fake);
                        fake->deleteLater();
                    },
                    movePage));
            }
        }
    }

    layout->addStretch(1);
}

/**
 * @brief Legacy colour word of card counter @p counterId, as its shortcut key spells it.
 *
 * Counters are labelled A, B, ... now, but the shortcut settings still call them by
 * colour ("Player/aCCRed" etc., order shared with CardMenu::setShortcutsActive).
 */
static QString counterShortcutColorWord(int counterId)
{
    static const QStringList colorWords = {QStringLiteral("Red"),  QStringLiteral("Yellow"), QStringLiteral("Green"),
                                           QStringLiteral("Cyan"), QStringLiteral("Purple"), QStringLiteral("Magenta")};
    return counterId >= 0 && counterId < colorWords.size() ? colorWords.at(counterId) : QString();
}

void CardHoverWidget::buildCounterTab(const QList<CardState *> &cardList, const QString &zoneName, bool canModify)
{
    auto *layout = counterPageLayout;
    auto *actions = currentPlayer->getLogic()->getPlayerActions();

    if (!canModify) {
        layout->addWidget(createNoteLabel(tr("Read-only."), counterPage));
        layout->addStretch(1);
        return;
    }
    if (zoneName != ZoneNames::TABLE) {
        layout->addWidget(createNoteLabel(
            tr("Counters live on battlefield cards. PT and counters can be changed there."), counterPage));
        layout->addStretch(1);
        return;
    }

    layout->addWidget(createSectionHeader(tr("Power / Toughness"), counterPage));
    layout->addWidget(createSmallButton(
        tr("Set power and toughness..."),
        [this, actions, cardList]() {
            runModalAction([actions, cardList]() { actions->actRequestSetPTDialog(cardList); });
        },
        counterPage, QStringLiteral("Player/aSetPT")));
    layout->addWidget(createSmallButton(
        tr("Reset power and toughness"), [actions, cardList]() { actions->actResetPT(cardList); }, counterPage,
        QStringLiteral("Player/aResetPT")));

    // One group per counter: color dot plus live value in the header, its actions in
    // a compact row beneath it. Rebuilt on every card change, so values never go stale.
    const QMap<int, int> counters = currentCard ? currentCard->getCounters() : QMap<int, int>{};
    for (int i = 0; i < 6; ++i) {
        const QString counterName = SettingsCache::instance().cardCounters().displayName(i);
        const QString dot = QStringLiteral("<font color=\"%1\">\u25cf</font> ")
                                .arg(SettingsCache::instance().cardCounters().color(i).name());
        const int value = counters.value(i, 0);
        layout->addWidget(createSectionHeader(dot + tr("%1 \u00d7 %2").arg(counterName).arg(value), counterPage));

        // The shortcuts still name counters by their legacy colour word (see
        // CardMenu::setShortcutsActive), so build the settings key from it.
        const QString colorWord = counterShortcutColorWord(i);
        auto *row = new QHBoxLayout();
        row->setSpacing(4);
        row->addWidget(createSmallButton(
            tr("Add"), [actions, cardList, i]() { actions->actAddCardCounter(cardList, i); }, counterPage,
            QStringLiteral("Player/aCC") + colorWord));
        if (value > 0) {
            row->addWidget(createSmallButton(
                tr("Remove"), [actions, cardList, i]() { actions->actRemoveCardCounter(cardList, i); }, counterPage,
                QStringLiteral("Player/aRC") + colorWord));
        }
        row->addWidget(createSmallButton(
            tr("Set..."),
            [this, actions, cardList, i]() {
                runModalAction([actions, cardList, i]() { actions->actRequestSetCardCounterDialog(cardList, i); });
            },
            counterPage, QStringLiteral("Player/aSC") + colorWord));
        layout->addLayout(row);
    }

    layout->addStretch(1);
}

void CardHoverWidget::buildTokenTab(CardItem *card, bool canModify)
{
    auto *layout = tokenPageLayout;
    if (!card || !currentPlayer) {
        layout->addStretch(1);
        return;
    }
    auto *actions = currentPlayer->getLogic()->getPlayerActions();
    ExactCard exactCard = card->getCard();

    bool anyToken = false;
    if (canModify && !exactCard.isEmpty()) {
        QList<CardRelation> relatedCards = exactCard.getInfo().getAllRelatedCards();
        bool hasMulti = relatedCards.size() > 1;
        int known = 0;
        for (const CardRelation &relation : relatedCards) {
            ExactCard related =
                CardDatabaseManager::query()->getCardFromSameSet(relation.name, exactCard.getPrinting());
            if (!related) {
                related = CardDatabaseManager::query()->getCard({relation.name});
            }
            if (!related) {
                continue;
            }
            if (known == 0) {
                layout->addWidget(createSectionHeader(tr("Tokens"), tokenPage));
            }
            ++known;
            QString relatedName = related.getInfo().getPowTough().isEmpty()
                                      ? related.getName()
                                      : related.getInfo().getPowTough() + " " + related.getName();
            CardRelation captured = relation;
            CardItem *source = card;
            layout->addWidget(createSmallButton(
                tr("Token: ") + relatedName,
                [this, actions, source, captured]() {
                    runModalAction([actions, source, captured]() {
                        actions->actRequestCreateRelatedFromRelationDialog(source->getState(), captured);
                    });
                },
                tokenPage));
        }
        if (hasMulti && known > 0) {
            layout->addWidget(createSmallButton(
                tr("All tokens"),
                [this, actions, card]() {
                    runModalAction([actions, card]() { actions->actCreateAllRelatedCards(card->getState()); });
                },
                tokenPage));
        }
        anyToken = known > 0;
    }

    // Save the tab index before adding related-view buttons so the header only shows when useful
    int beforeRelated = layout->count();
    addRelatedViewButtons(layout);
    bool anyRelated = layout->count() != beforeRelated;

    if (!anyToken && !anyRelated) {
        layout->addWidget(createNoteLabel(tr("No tokens or related cards."), tokenPage));
    }

    layout->addStretch(1);
}

void CardHoverWidget::addRelatedViewButtons(QVBoxLayout *layout)
{
    if (!currentCard) {
        return;
    }
    ExactCard exactCard = currentCard->getCard();
    if (exactCard.isEmpty()) {
        return;
    }
    QList<CardRelation> relatedCards = exactCard.getInfo().getAllRelatedCards();
    bool anyKnown = false;
    for (const CardRelation &relation : relatedCards) {
        if (CardDatabaseManager::query()->getCardInfo(relation.name)) {
            anyKnown = true;
            break;
        }
    }
    if (!anyKnown) {
        return;
    }
    QWidget *page = layout == tokenPageLayout ? tokenPage : contentStack;

    layout->addWidget(createSectionHeader(tr("Related cards"), page));
    for (const CardRelation &relation : relatedCards) {
        QString name = relation.name;
        if (!CardDatabaseManager::query()->getCardInfo(name)) {
            continue;
        }
        layout->addWidget(createSmallButton(
            name,
            [this, name, exactCard]() {
                ExactCard related = CardDatabaseManager::query()->getCard({name, exactCard.getPrinting().getUuid()});
                if (!related.isEmpty()) {
                    text->setCard(related);
                    showPage(PAGE_INFO);
                }
            },
            page));
    }
}

// ---------- Layout helper ----------

void CardHoverWidget::clearLayout(QLayout *layout)
{
    if (!layout) {
        return;
    }
    QLayoutItem *item;
    while ((item = layout->takeAt(0)) != nullptr) {
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        if (item->layout()) {
            clearLayout(item->layout());
        }
        delete item;
    }
}

// ---------- Overlay positioning ----------

void CardHoverWidget::positionOverlays()
{
    if (!currentCard || !pic) {
        return;
    }

    nameBarOverlay->show();

    // Name bar overlaid on the top of the drawn card, wherever the picture sits inside
    // its container (the panel background can be taller than the art).
    int nameWidth = qMax(1, pic->width() - 8);
    nameBarOverlay->setFixedWidth(nameWidth);
    nameBarOverlay->adjustSize();
    nameBarOverlay->move(pic->pos().x() + 4, pic->pos().y() + 4);

    // Show/hide based on card data; an empty P/T always falls back to the compact pill
    const bool hasPT = !currentCard->getPT().isEmpty();
    if (!hasPT && ptExpanded) {
        setPTExpanded(false);
    }
    applyPTOverlayGeometry();
    ptOverlay->setVisible(hasPT);
}

void CardHoverWidget::setPTExpanded(bool expanded)
{
    if (!ptOverlay || !ptControls) {
        return;
    }
    // Nothing to expand into when the card has no P/T.
    if (expanded && (!currentCard || currentCard->getPT().isEmpty())) {
        expanded = false;
    }
    // The buttons act on our own copy of the card by id, so on another player's card they
    // would edit our zone. Offer them only where the action tabs allow edits.
    if (expanded && !canModifyCurrentCard()) {
        expanded = false;
    }
    // Mouse movement drives this on every event; only apply a real state change.
    if (ptExpanded == expanded) {
        return;
    }

    ptExpanded = expanded;
    ptControls->setVisible(expanded);
    if (expanded) {
        // The stack covers more of the art than the pill did; keep it above sibling overlays.
        ptOverlay->raise();
    }
    applyPTOverlayGeometry();
}

void CardHoverWidget::applyPTOverlayGeometry()
{
    if (!ptOverlay || !pic || ptCompactSize.isEmpty() || ptFullSize.isEmpty()) {
        return;
    }
    // Anchor on the drawn artwork, not on imageContainer: the container can be taller than the
    // picture, and sideways-layout cards are letterboxed inside pic, so either would place the
    // overlay below the printed P/T box.
    const QRect picture =
        pic->artRect()
            .translated(pic->pos())
            .adjusted(PT_PILL_EDGE_INSET, PT_PILL_EDGE_INSET, -PT_PILL_EDGE_INSET, -PT_PILL_EDGE_INSET);
    const QRect compact = compactPillRect();
    if (picture.isEmpty() || compact.isEmpty()) {
        return;
    }

    // Expanded: same bottom edge and right edge as the pill, so the controls grow upward
    // and never appear under the cursor that is resting on the pill. Never narrower than
    // the current pill, or a three-digit value would clip against the stack's edge.
    const QSize size =
        ptExpanded ? QSize(qMax(ptFullSize.width(), ptCompactSize.width()), ptFullSize.height()) : ptCompactSize;
    const int x = clampToSpan(picture.x(), picture.width(), size.width(), compact.x() + compact.width() - size.width());
    const int y =
        clampToSpan(picture.y(), picture.height(), size.height(), compact.y() + compact.height() - size.height());

    ptOverlay->setGeometry(x, y, size.width(), size.height());
}

QRect CardHoverWidget::compactPillRect() const
{
    if (!pic || ptCompactSize.isEmpty()) {
        return {};
    }
    const QRect picture =
        pic->artRect()
            .translated(pic->pos())
            .adjusted(PT_PILL_EDGE_INSET, PT_PILL_EDGE_INSET, -PT_PILL_EDGE_INSET, -PT_PILL_EDGE_INSET);
    if (picture.isEmpty()) {
        return {};
    }
    // Centred on the printed P/T box (bottom-right of the art).
    const int anchorX = picture.x() + qRound(picture.width() * PT_PILL_ANCHOR_X);
    const int anchorY = picture.y() + qRound(picture.height() * PT_PILL_ANCHOR_Y);
    return QRect(
        clampToSpan(picture.x(), picture.width(), ptCompactSize.width(), anchorX - ptCompactSize.width() / 2),
        clampToSpan(picture.y(), picture.height(), ptCompactSize.height(), anchorY - ptCompactSize.height() / 2),
        ptCompactSize.width(), ptCompactSize.height());
}

QRect CardHoverWidget::ptOpenRegion() const
{
    const QRect pill = compactPillRect();
    if (pill.isEmpty() || !pic) {
        return {};
    }
    // The opening target is the P/T box itself (plus a small halo), not the whole bottom-right
    // quadrant: a wider trigger lifts the rows out from under a cursor that merely passed by,
    // and the click that selects the card would land on a P/T button instead.
    return pill.translated(-pic->pos()).adjusted(-PT_OPEN_HALO, -PT_OPEN_HALO, PT_OPEN_HALO, PT_OPEN_HALO);
}

QRect CardHoverWidget::ptHoverRegion() const
{
    if (!pic) {
        return {};
    }
    // The band is relative to the drawn artwork, so a letterboxed (sideways-layout) card keeps
    // its P/T corner where the printed box actually is.
    const QRect art = pic->artRect();
    if (art.isEmpty()) {
        return {};
    }
    return QRect(art.x() + qRound(art.width() * (1.0 - PT_HOVER_REGION_WIDTH)),
                 art.y() + qRound(art.height() * (1.0 - PT_HOVER_REGION_HEIGHT)),
                 qRound(art.width() * PT_HOVER_REGION_WIDTH), qRound(art.height() * PT_HOVER_REGION_HEIGHT));
}

bool CardHoverWidget::isCursorOverPTArea() const
{
    if (!ptOverlay || !pic || !imageContainer) {
        return false;
    }
    if (ptOverlay->rect().contains(ptOverlay->mapFromGlobal(QCursor::pos()))) {
        return true;
    }
    return ptHoverRegion().translated(pic->pos()).contains(imageContainer->mapFromGlobal(QCursor::pos()));
}

QSize CardHoverWidget::measureCompactPTSize() const
{
    if (!ptPillLabel) {
        return QSize(PT_PILL_MIN_WIDTH, PT_PILL_MIN_HEIGHT);
    }
    // QLabel::sizeHint() leaves out the stylesheet padding, so add it back explicitly.
    const QSize hint = ptPillLabel->sizeHint();
    return QSize(qMax(PT_PILL_MIN_WIDTH, hint.width() + 2 * PT_PILL_TEXT_PADDING),
                 qMax(PT_PILL_MIN_HEIGHT, hint.height()));
}

void CardHoverWidget::resizeEvent(QResizeEvent *event)
{
    QFrame::resizeEvent(event);
    positionResizeGrip();
    positionOverlays();
}

void CardHoverWidget::showEvent(QShowEvent *event)
{
    QFrame::showEvent(event);
#ifdef Q_OS_MACOS
    disableNativeResize(this);
#endif
}

void CardHoverWidget::hideEvent(QHideEvent *event)
{
    // A reopened panel for the same card must not come back with the rows still lifted.
    setPTExpanded(false);
    // The window is already hidden here; repaint whatever it was covering.
    invalidateCoveredArea();
    QFrame::hideEvent(event);
}

// ---------- Display updates ----------

void CardHoverWidget::updatePTDisplay()
{
    if (!currentCard) {
        ptPowerLabel->clear();
        ptToughLabel->clear();
        ptPillLabel->clear();
        setPTExpanded(false);
        return;
    }

    QString pt = currentCard->getPT();
    if (pt.isEmpty()) {
        ptPowerLabel->setText("--");
        ptToughLabel->setText("--");
        ptPillLabel->setText("--");
        setPTExpanded(false);
    } else {
        int slashIdx = pt.indexOf('/');
        if (slashIdx >= 0) {
            ptPowerLabel->setText(pt.left(slashIdx));
            ptToughLabel->setText(pt.mid(slashIdx + 1));
        } else {
            ptPowerLabel->setText(pt);
            ptToughLabel->setText("--");
        }
        ptPillLabel->setText(pt);
    }

    // Three-digit values (100/100, -1/-1) are legal, so the resting pill cannot keep a
    // size measured from the seed text: re-measure on every value change and carry the
    // width into the expanded stack.
    ptCompactSize = measureCompactPTSize();
    applyPTOverlayGeometry();
}

// ---------- Card data ----------

void CardHoverWidget::setCard(CardItem *card, PlayerGraphicsItem *player)
{
    cancelResize();
    disconnectCardSignals();

    if (!card || !player) {
        clearCard();
        return;
    }

    currentCard = card;
    currentPlayer = player;
    flyoutGeometry.reset();
    expandedTarget.reset();

    ExactCard exactCard = card->getCard();
    shownCard = exactCard;
    pic->setCard(exactCard);
    text->setCard(exactCard);

    nameLabel->setText(exactCard.getInfo().getName());

    connectCardSignals();
    refreshDisplay();
    rebuildActionsForZone();
    // A new card always starts compact; the rows only lift out while P/T is hovered.
    setPTExpanded(false);
    positionOverlays();
    // The widget may have been disabled by a previous teardown; it is interactive again.
    setEnabled(true);
}

void CardHoverWidget::refreshDisplay()
{
    updatePTDisplay();

    if (!currentCard) {
        annotationLabel->setVisible(false);
        return;
    }

    QString annotation = currentCard->getAnnotation();
    if (annotation.isEmpty()) {
        annotationLabel->setVisible(false);
    } else {
        annotationLabel->setText(annotation);
        annotationLabel->setVisible(true);
    }
}

void CardHoverWidget::clearCard()
{
    // Go non-interactive synchronously: the action buttons below are only deleteLater'd,
    // so without this a click landing before deferred deletion runs would invoke a lambda
    // holding the destroyed card/player. Disabled widgets deliver no button clicks, which
    // also covers the fade-out window (hideAnimated only fades; hide() lands on finish).
    setEnabled(false);
    disconnectCardSignals();
    refreshTimer->stop();
    currentCard = nullptr;
    currentPlayer = nullptr;
    shownCard = ExactCard();
    pic->setCard(ExactCard());
    text->setCard(ExactCard());
    nameLabel->clear();
    nameEdit->clear();
    annotationLabel->clear();
    annotationLabel->setVisible(false);
    ptPowerLabel->clear();
    ptToughLabel->clear();
    ptPillLabel->clear();
    setPTExpanded(false);
    ptOverlay->setVisible(false);
    clearLayout(mainPageLayout);
    clearLayout(movePageLayout);
    clearLayout(counterPageLayout);
    clearLayout(tokenPageLayout);
    actionShortcutBindings.clear();
    showPage(PAGE_INFO);
}

bool CardHoverWidget::hasCard() const
{
    return currentCard != nullptr;
}

// ---------- Positioning: the picture lands exactly over the card, tabs spill to the side ----------

void CardHoverWidget::resizePicture(int width)
{
    width = qMax(width, 1);
    if (width == imageWidth) {
        return;
    }
    imageWidth = width;
    const int height = qRound(width * CardDimensions::HEIGHT_F / CardDimensions::WIDTH_F);
    if (imageContainer) {
        imageContainer->setFixedWidth(imageWidth);
    }
    if (pic) {
        // CardInfoPictureWidget sizes itself as BASE_WIDTH * scaleFactor / 100; derive the
        // integer factor from the requested pixel width so the picture matches exactly.
        const int baseWidth = CardInfoPictureWidget::sizeForScaleFactor(100).width();
        pic->setScaleFactor(qRound(imageWidth * 100.0 / baseWidth));
        // Use the board card's 72:102 aspect and fill the widget like the board card does:
        // the zoomed board card and the panel picture then coincide to the pixel, so the
        // swap between them does not shift the artwork vertically.
        pic->setStretchToFill(true);
        pic->setFixedSize(imageWidth, height);
    }
}

void CardHoverWidget::applyState()
{
    // The picture and its container are on screen only in the expanded panel; the
    // fly-out and the expand transition show the board card instead, so the panel drops
    // the picture in the fly-out and keeps it hidden while the card zoom is in flight.
    if (resizeGrip) {
        const bool resizable = state == State::Flyout || state == State::Expanded;
        resizeGrip->setVisible(resizable);
        if (resizable) {
            positionResizeGrip();
        }
    }
    if (pic) {
        pic->setVisible(state != State::Expanding);
    }
    if (imageContainer) {
        imageContainer->setVisible(state == State::Expanded);
    }
}

void CardHoverWidget::createResizeGrip()
{
    auto *grip = new HoverResizeGrip(this);
    connect(grip, &HoverResizeGrip::resizePressed, this, &CardHoverWidget::beginResize);
    connect(grip, &HoverResizeGrip::resizeMoved, this, &CardHoverWidget::updateResize);
    connect(grip, &HoverResizeGrip::resizeReleased, this, &CardHoverWidget::endResize);
    grip->setToolTip(tr("Drag to resize the panel"));
    grip->setVisible(false);
    resizeGrip = grip;
}

void CardHoverWidget::positionResizeGrip()
{
    if (!resizeGrip) {
        return;
    }
    constexpr int GRIP_SIZE = 16;
    constexpr int GRIP_MARGIN = 2;
    // Free corner: the outer side of the card and, vertically, the edge opposite the
    // anchored one, so the panel grows away from the card and its pinned edge.
    const bool freeBottom = !flyoutAnchorBottom;
    const int x = panelOnRight ? width() - GRIP_SIZE - GRIP_MARGIN : GRIP_MARGIN;
    const int y = freeBottom ? height() - GRIP_SIZE - GRIP_MARGIN : GRIP_MARGIN;
    resizeGrip->setGeometry(x, y, GRIP_SIZE, GRIP_SIZE);
    static_cast<HoverResizeGrip *>(resizeGrip)->setCorner(panelOnRight, freeBottom);
    resizeGrip->raise();
}

int CardHoverWidget::effectiveFlyoutWidth() const
{
    return resizedSize ? resizedSize->width()
                       : SettingsCache::instance().cardsDisplay().getHoverPanelFlyoutSize().width();
}

int CardHoverWidget::effectivePanelHeight() const
{
    if (resizedSize) {
        return resizedSize->height();
    }
    const auto &display = SettingsCache::instance().cardsDisplay();
    return state == State::Flyout ? display.getHoverPanelFlyoutSize().height()
                                  : display.getHoverZoomPanelSize().height();
}

int CardHoverWidget::effectiveMinPanelHeight() const
{
    const int configuredMin = state == State::Flyout ? CardsDisplaySettings::HoverPanelFlyoutHeightMin
                                                     : CardsDisplaySettings::HoverZoomPanelHeightMin;
    return qMax(configuredMin, mainLayout->minimumSize().height());
}

void CardHoverWidget::beginResize(const QPoint &globalPos)
{
    if (state != State::Flyout && state != State::Expanded) {
        return;
    }
    resizing = true;
    resizedStartGlobal = globalPos;
    resizedFlyoutGeometryStart = flyoutGeometry;

    // Start from the size actually on screen, so the edge under the cursor follows it
    // even when a layout minimum (long labels, the card picture) exceeds the setting.
    // In the expanded state the pane is the whole panel minus the picture slot and the
    // gap before it, whether or not a compact fly-out rect is remembered.
    const int visiblePaneWidth =
        state == State::Expanded ? qMax(1, width() - imageWidth - mainLayout->spacing()) : width();
    const bool flyoutState = state == State::Flyout;
    const int heightMin = effectiveMinPanelHeight();
    const int heightMax = qMax(flyoutState ? CardsDisplaySettings::HoverPanelFlyoutHeightMax
                                           : CardsDisplaySettings::HoverZoomPanelHeightMax,
                               heightMin);
    resizedBaseSize = QSize(visiblePaneWidth, height())
                          .expandedTo(QSize(CardsDisplaySettings::HoverPanelFlyoutWidthMin, heightMin))
                          .boundedTo(QSize(CardsDisplaySettings::HoverPanelFlyoutWidthMax, heightMax));

    // Keep the dragged edge inside the screen: beyond it placement would clamp (or flip
    // the panel to the other side of the card) while the cursor kept going. Look up the
    // screen the same way placement does (at the card center in global coordinates).
    QScreen *screen = nullptr;
    if (lastViewport) {
        const QRect cardViewRect = lastViewportTransform.mapRect(lastCardSceneRect).toRect();
        const QRect cardGlobal(lastViewport->mapToGlobal(cardViewRect.topLeft()),
                               lastViewport->mapToGlobal(cardViewRect.bottomRight()));
        screen = QGuiApplication::screenAt(cardGlobal.center());
    }
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    const QRect screenRect = screen->availableGeometry();
    const QRect safeScreen = screenRect.adjusted(POPUP_GAP, POPUP_GAP, -POPUP_GAP, -POPUP_GAP);
    const QRect current = geometry();
    const bool freeBottom = !flyoutAnchorBottom;
    const int maxGrowthX = panelOnRight ? safeScreen.left() + safeScreen.width() - (current.left() + current.width())
                                        : current.left() - safeScreen.left();
    const int maxGrowthY = freeBottom ? safeScreen.top() + safeScreen.height() - (current.top() + current.height())
                                      : current.top() - safeScreen.top();
    resizedMaxGrowth = QSize(qMax(0, maxGrowthX), qMax(0, maxGrowthY));
    resizedSize.reset();
}

void CardHoverWidget::updateResize(const QPoint &globalPos)
{
    if (!resizing) {
        return;
    }
    const QPoint delta = globalPos - resizedStartGlobal;
    // Growing means moving the free corner away from the card/anchor: rightwards when
    // the panel hangs on the right, leftwards when it hangs on the left, and away from
    // the pinned vertical edge.
    int widthGrowth = panelOnRight ? delta.x() : -delta.x();
    int heightGrowth = flyoutAnchorBottom ? -delta.y() : delta.y();

    const bool flyoutState = state == State::Flyout;
    const int widthMin = CardsDisplaySettings::HoverPanelFlyoutWidthMin;
    const int widthMax = CardsDisplaySettings::HoverPanelFlyoutWidthMax;
    const int heightMin = effectiveMinPanelHeight();
    const int heightMax = qMax(flyoutState ? CardsDisplaySettings::HoverPanelFlyoutHeightMax
                                           : CardsDisplaySettings::HoverZoomPanelHeightMax,
                               heightMin);
    widthGrowth = qBound(widthMin - resizedBaseSize.width(), widthGrowth, widthMax - resizedBaseSize.width());
    heightGrowth = qBound(heightMin - resizedBaseSize.height(), heightGrowth, heightMax - resizedBaseSize.height());
    widthGrowth = qMin(widthGrowth, resizedMaxGrowth.width());
    heightGrowth = qMin(heightGrowth, resizedMaxGrowth.height());

    const int newWidth = resizedBaseSize.width() + widthGrowth;
    const int newHeight = resizedBaseSize.height() + heightGrowth;
    resizedSize = QSize(newWidth, newHeight);

    if (state == State::Expanded && resizedFlyoutGeometryStart) {
        // The expanded panel lays the picture slot on the card-adjacent side of the
        // fly-out rect; keep that rect's pane width in step so the panel grows on the
        // outer side while the picture stays over the zoomed card.
        QRect grown = *resizedFlyoutGeometryStart;
        const int oldWidth = grown.width();
        grown.setWidth(newWidth);
        if (!panelOnRight) {
            grown.moveLeft(grown.left() - (newWidth - oldWidth));
        }
        flyoutGeometry = grown;
    }
    applyPlacement();
}

void CardHoverWidget::endResize(const QPoint &globalPos)
{
    Q_UNUSED(globalPos);
    if (!resizing) {
        return;
    }
    resizing = false;
    if (resizedSize) {
        auto &display = SettingsCache::instance().cardsDisplay();
        const int renderedPaneWidth =
            state == State::Expanded ? qMax(1, width() - imageWidth - mainLayout->spacing()) : width();
        const int renderedHeight = height();
        if (state == State::Flyout) {
            const QSize current = display.getHoverPanelFlyoutSize();
            const QSize rendered(renderedPaneWidth, renderedHeight);
            if (rendered != current) {
                display.setHoverPanelFlyoutSize(rendered);
            }
        } else if (state == State::Expanded) {
            if (renderedPaneWidth != display.getHoverPanelFlyoutSize().width()) {
                display.setHoverPanelFlyoutSize(QSize(renderedPaneWidth, display.getHoverPanelFlyoutSize().height()));
            }
            if (renderedHeight != display.getHoverZoomPanelSize().height()) {
                display.setHoverZoomPanelSize(QSize(display.getHoverZoomPanelSize().width(), renderedHeight));
            }
        }
    }
    resizedSize.reset();
    resizedFlyoutGeometryStart.reset();
    applyPlacement();
    // A drag that ends outside the panel counts as leaving: let hover-hide resume.
    if (isVisible() && !rect().contains(mapFromGlobal(QCursor::pos()))) {
        emit hoverLeft();
    }
}

void CardHoverWidget::cancelResize()
{
    if (!resizing) {
        return;
    }
    resizing = false;
    resizedSize.reset();
    if (resizedFlyoutGeometryStart) {
        flyoutGeometry = resizedFlyoutGeometryStart;
    }
    resizedFlyoutGeometryStart.reset();
}

void CardHoverWidget::abandonExpandTarget()
{
    expandedTarget.reset();
}

void CardHoverWidget::setFlyout(bool flyout)
{
    const State next = flyout ? State::Flyout : State::Expanded;
    if (state == next) {
        return;
    }
    cancelResize();
    // Any interrupted transition is abandoned here: the fresh popup owns its geometry again.
    abandonExpandTarget();
    state = next;
    applyState();
    if (!flyout) {
        resizePicture(SettingsCache::instance().cardsDisplay().getHoverZoomPanelSize().width());
    }
    if (lastViewport) {
        applyPlacement();
    }
    if (currentCard) {
        positionOverlays();
    }
}

void CardHoverWidget::mousePressEvent(QMouseEvent *event)
{
    // Right-click on the fly-out (or the expanded panel) asks the scene to toggle between
    // the card-sized fly-out and the full panel when right-click is a configured trigger.
    // Buttons keep their own clicks.
    if (event->button() == Qt::RightButton && hoverTriggerMatches(CardsDisplaySettings::HoverPanelTriggerRightClick)) {
        emit sizeToggleRequested();
        event->accept();
        return;
    }
    QFrame::mousePressEvent(event);
}

void CardHoverWidget::wheelEvent(QWheelEvent *event)
{
    const int delta = event->angleDelta().y();
    if (delta != 0 && hoverTriggerMatches(CardsDisplaySettings::HoverPanelTriggerWheel)) {
        emit sizeToggleRequested();
        event->accept();
        return;
    }
    QFrame::wheelEvent(event);
}

void CardHoverWidget::positionNextTo(const QRectF &cardSceneRect,
                                     const QTransform &viewportTransform,
                                     const QWidget *viewport)
{
    lastCardSceneRect = cardSceneRect;
    lastViewportTransform = viewportTransform;
    lastViewport = viewport;
    // While hidden or a transition is in flight the geometry is owned by something else;
    // keep the fresh card inputs for the next placement pass instead of snapping the window.
    if (state == State::Hidden || state == State::Expanding) {
        return;
    }
    applyPlacement();
}

QRect CardHoverWidget::computeFlyoutGeometry()
{
    const QWidget *viewport = lastViewport;
    if (!viewport) {
        return geometry();
    }
    QRect cardViewRect = lastViewportTransform.mapRect(lastCardSceneRect).toRect();

    const int mLeft = mainLayout->contentsMargins().left();
    const int mRight = mainLayout->contentsMargins().right();

    // Every placement input is global from here on: the panel is positioned in global
    // coordinates, and QGuiApplication::screenAt() takes a point in the virtual desktop,
    // not in the viewport. Mixing the two puts the panel on the primary screen's geometry
    // whenever the game window sits on another monitor.
    const QRect cardGlobal(viewport->mapToGlobal(cardViewRect.topLeft()),
                           viewport->mapToGlobal(cardViewRect.bottomRight()));

    // Compact fly-out: the action pane takes the configured panel width minus the
    // button strip and margins, so the whole panel is getHoverPanelFlyoutWidth() wide,
    // growing only when a hinted label needs more room than that.
    const int chromeWidth = NAV_BUTTON_WIDTH + mainLayout->spacing() + mLeft + mRight;
    const int contentWidth = compactContentWidth();
    contentStack->setMinimumWidth(contentWidth);
    contentStack->setMaximumWidth(contentWidth);
    mainLayout->activate();
    // The panel background height follows the requested height, floored by the smallest
    // height the layout can render; the action pages scroll inside it instead of
    // stretching the panel past the requested height.
    QSize popupSize(chromeWidth + contentWidth, qMax(effectivePanelHeight(), effectiveMinPanelHeight()));

    auto *screen = QGuiApplication::screenAt(cardGlobal.center());
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    const QRect screenRect = screen->availableGeometry();
    const QRect safeScreen = screenRect.adjusted(POPUP_GAP, POPUP_GAP, -POPUP_GAP, -POPUP_GAP);

    // Fit the popup to the screen before choosing a side
    popupSize.setWidth(qMin(popupSize.width(), screenRect.width() - 2 * POPUP_GAP));
    popupSize.setHeight(qMin(popupSize.height(), screenRect.height() - 2 * POPUP_GAP));

    // Hang off the card's top-right corner, like the deck editor's card zoom: the
    // top edges line up and the panel sits beside the card, never on it. The shared
    // placement flips it to the left or above when the screen edge is in the way.
    // While a drag is in flight keep the side and vertical edge chosen when it began:
    // rerunning the flip heuristic as the panel shrinks would move the anchored edge,
    // invert the drag direction and invalidate the growth caps taken at drag start.
    int x = 0;
    int y = 0;
    if (resizing) {
        x = panelOnRight ? cardGlobal.x() + cardGlobal.width() + POPUP_GAP
                         : cardGlobal.x() - POPUP_GAP - popupSize.width();
        y = flyoutAnchorBottom ? cardGlobal.y() - POPUP_GAP - popupSize.height() : cardGlobal.y();
        const int safeLeft = safeScreen.x();
        const int safeTop = safeScreen.y();
        const int safeRight = safeScreen.x() + safeScreen.width();
        const int safeBottom = safeScreen.y() + safeScreen.height();
        x = qBound(safeLeft, x, qMax(safeLeft, safeRight - popupSize.width()));
        y = qBound(safeTop, y, qMax(safeTop, safeBottom - popupSize.height()));
    } else {
        const QtUtils::PopupPlacement placement =
            QtUtils::placePopupBeside(cardGlobal, popupSize, safeScreen, POPUP_GAP);
        panelOnRight = placement.onRight;
        x = placement.pos.x();
        y = placement.pos.y();
        // Remember which vertical edge is anchored: top when aligned with the card top
        // (or pinned to the screen top), bottom when flipped above the card / pinned to
        // the screen bottom. The expanded panel keeps that edge fixed while growing.
        const bool topAnchored = y == cardGlobal.top() || y == safeScreen.top();
        flyoutAnchorBottom = !topAnchored;
    }
    mainLayout->setDirection(panelOnRight ? QBoxLayout::LeftToRight : QBoxLayout::RightToLeft);

    return QRect(QPoint(x, y), popupSize);
}

QRect CardHoverWidget::computeExpandedGeometry(bool fromFlyoutTransition, QRect *outPictureGlobal)
{
    const QWidget *viewport = lastViewport;
    if (!viewport) {
        return geometry();
    }
    const auto &display = SettingsCache::instance().cardsDisplay();
    QRect cardViewRect = lastViewportTransform.mapRect(lastCardSceneRect).toRect();

    const int mLeft = mainLayout->contentsMargins().left();
    const int mRight = mainLayout->contentsMargins().right();
    const int mTop = mainLayout->contentsMargins().top();
    const int mBottom = mainLayout->contentsMargins().bottom();

    // Global card rect, as in computeFlyoutGeometry: both the screen lookup and the
    // vertical placement work in global coordinates.
    const QRect cardGlobal(viewport->mapToGlobal(cardViewRect.topLeft()),
                           viewport->mapToGlobal(cardViewRect.bottomRight()));
    const QPoint cardCenter = cardGlobal.center();

    // Expanded: the panel's picture sits at the configured full width.
    const int fullWidth = display.getHoverZoomPanelSize().width();
    resizePicture(fullWidth);

    // The action pane keeps the compact fly-out's width so adding the picture slot does
    // not move the nav strip or the action page: the expanded panel is the fly-out plus
    // the picture and one gap, growing away from the anchored outer edge. Whether or
    // not a compact fly-out rect is remembered, the pane width is the effective pane
    // width (configured, or overridden by a live drag), grown to fit hinted labels.
    const int chromeWidth = NAV_BUTTON_WIDTH + mainLayout->spacing() + mLeft + mRight;
    const int flyoutContentWidth = compactContentWidth();
    const int paneWidth = chromeWidth + flyoutContentWidth;
    contentStack->setMinimumWidth(flyoutContentWidth);
    contentStack->setMaximumWidth(flyoutContentWidth);
    // Keep the picture on the anchored vertical edge of the panel background so a
    // taller panel grows away from the card instead of dragging the art with it.
    const bool pictureBottomAligned = flyoutAnchorBottom;
    pictureLayout->setAlignment(pic, pictureBottomAligned ? Qt::AlignBottom : Qt::AlignTop);
    mainLayout->activate();
    // The requested height sizes the panel background only; the picture keeps the
    // width-derived height and the layout minimum floors the panel if the art needs more room.
    QSize popupSize(paneWidth + mainLayout->spacing() + imageWidth,
                    qMax(effectivePanelHeight(), effectiveMinPanelHeight()));

    auto *screen = QGuiApplication::screenAt(cardCenter);
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    const QRect screenRect = screen->availableGeometry();
    const int safeLeft = screenRect.left() + POPUP_GAP;
    const int safeTop = screenRect.top() + POPUP_GAP;
    const int safeRight = screenRect.left() + screenRect.width() - POPUP_GAP;
    const int safeBottom = screenRect.top() + screenRect.height() - POPUP_GAP;

    // Clamp oversized popups to the screen before choosing a side
    popupSize.setWidth(qMin(popupSize.width(), screenRect.width() - 2 * POPUP_GAP));
    popupSize.setHeight(qMin(popupSize.height(), screenRect.height() - 2 * POPUP_GAP));

    const int halfImgW = imageWidth / 2;
    // Picture height at full size: matched to the board card's own aspect (see resizePicture).
    const int imageH = pic->height();

    // Horizontal placement. With a fly-out origin the panel's outer horizontal edge
    // stays exactly where it was and the panel grows along x towards the card, so the
    // fly-out's outer corner is the same before and after expanding. Without one,
    // centre the picture over the card (the overhang is even on all sides), spilling
    // the nav panel to the right, else the left.
    int x = 0;
    if (flyoutGeometry) {
        // The fly-out already picked the side; the expanded panel stays on it.
        mainLayout->setDirection(panelOnRight ? QBoxLayout::LeftToRight : QBoxLayout::RightToLeft);
        x = panelOnRight ? flyoutGeometry->x() + flyoutGeometry->width() - popupSize.width() : flyoutGeometry->x();
    } else {
        const int xRight = cardCenter.x() - mLeft - halfImgW;
        const int xLeft = cardCenter.x() + mRight + halfImgW - popupSize.width();
        if (!resizing) {
            const bool rightFits = xRight + popupSize.width() <= safeRight;
            const bool leftFits = xLeft >= safeLeft;
            panelOnRight = rightFits || !leftFits;
        }
        mainLayout->setDirection(panelOnRight ? QBoxLayout::LeftToRight : QBoxLayout::RightToLeft);
        x = panelOnRight ? xRight : xLeft;
    }

    // Vertical placement: when expanding from the fly-out keep its anchored edge
    // constant (top stays put or bottom stays put) and let the card fill the picture
    // slot. After the zoom, track the card's live rect with the same edge rule. With
    // no fly-out origin (direct full show), centre the picture over the card and anchor
    // the panel background on the chosen vertical edge so height grows away from it.
    int y = 0;
    const int cardTop = cardGlobal.top();
    const int cardBottom = cardGlobal.bottom() + 1;
    if (fromFlyoutTransition && flyoutGeometry) {
        y = flyoutAnchorBottom ? flyoutGeometry->y() + flyoutGeometry->height() - popupSize.height()
                               : flyoutGeometry->y();
    } else if (flyoutGeometry) {
        y = flyoutAnchorBottom ? cardBottom + mBottom - popupSize.height() : cardTop - mTop;
    } else {
        y = flyoutAnchorBottom ? cardCenter.y() + imageH / 2 + mBottom - popupSize.height()
                               : cardCenter.y() - mTop - imageH / 2;
    }

    x = qBound(safeLeft, x, qMax(safeLeft, safeRight - popupSize.width()));
    y = qBound(safeTop, y, qMax(safeTop, safeBottom - popupSize.height()));

    const QRect target(x, y, popupSize.width(), popupSize.height());
    if (outPictureGlobal) {
        const int picX = panelOnRight ? x + mLeft : x + popupSize.width() - mRight - imageWidth;
        const int picY = pictureBottomAligned ? y + popupSize.height() - mBottom - imageH : y + mTop;
        *outPictureGlobal = QRect(QPoint(picX, picY), QSize(imageWidth, imageH));
    }
    return target;
}

void CardHoverWidget::applyPlacement()
{
    if (!lastViewport || state == State::Hidden) {
        return;
    }
    // Apply the target atomically: drop the layout's automatic minimum-size constraint
    // and any stale min/max before setGeometry(), otherwise a layout minimum can
    // override the requested size and the remembered fly-out rect diverges from the
    // geometry actually on screen.
    const auto applyTarget = [this](const QRect &target) {
        mainLayout->setSizeConstraint(QLayout::SetNoConstraint);
        setMinimumSize(0, 0);
        setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
        setGeometry(target);
    };
    if (state == State::Flyout) {
        const QRect target = computeFlyoutGeometry();
        applyTarget(target);
        flyoutGeometry = geometry();
    } else {
        const QRect target = computeExpandedGeometry(false, nullptr);
        applyTarget(target);
    }
    mainLayout->activate();
    positionResizeGrip();
    positionOverlays();
    invalidateCoveredArea();
}

int CardHoverWidget::compactContentWidth() const
{
    const int mLeft = mainLayout->contentsMargins().left();
    const int mRight = mainLayout->contentsMargins().right();
    const int chromeWidth = NAV_BUTTON_WIDTH + mainLayout->spacing() + mLeft + mRight;
    const int configured = qMax(1, effectiveFlyoutWidth() - chromeWidth);
    // A label carrying its shortcut hint in brackets is wider than the bare label, and
    // clipping its tail would hide the very reminder the hint exists to be. The action
    // pages' natural width is the floor; the oracle-text page is left out because it
    // wraps, so its own preferred width says nothing about what the actions need.
    int natural = 0;
    for (int i = 1; i < contentStack->count(); ++i) {
        natural = qMax(natural, contentStack->widget(i)->sizeHint().width());
    }
    return qMax(configured, natural);
}

void CardHoverWidget::applyCompactContentWidth()
{
    const int contentWidth = compactContentWidth();
    contentStack->setMinimumWidth(contentWidth);
    contentStack->setMaximumWidth(contentWidth);
    mainLayout->setDirection(panelOnRight ? QBoxLayout::LeftToRight : QBoxLayout::RightToLeft);
}

QRect CardHoverWidget::beginExpandTransition()
{
    cancelResize();
    fadeIn->stop();
    fadeOut->stop();
    if (isVisible() && state == State::Flyout) {
        flyoutGeometry = geometry();
    }
    setWindowOpacity(1.0);

    // Lay the expanded target out with the picture present so the picture slot (the rect
    // the board card zooms into) is exact. The panel stays on screen in its compact
    // fly-out layout while the card zooms; it only grows around the picture when the
    // zoom lands.
    state = State::Expanded;
    applyState();
    QRect pictureGlobal;
    expandedTarget = computeExpandedGeometry(true, &pictureGlobal);

    // Restore the compact fly-out as it was: same rect, same layout, no picture/overlays.
    state = State::Expanding;
    applyState();
    applyCompactContentWidth();
    if (flyoutGeometry) {
        // The expanded layout just forced a wider window; drop the constraint and the
        // bounds it set so the window stays at the compact rect while the layout catches up.
        mainLayout->setSizeConstraint(QLayout::SetNoConstraint);
        setMinimumSize(0, 0);
        setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
        setGeometry(*flyoutGeometry);
    }
    positionOverlays();
    positionResizeGrip();
    // State::Expanding blocks toggles and re-placement while the board card zoom is in flight.
    invalidateCoveredArea();
    return pictureGlobal;
}

void CardHoverWidget::revealExpanded()
{
    if (!expandedTarget) {
        return;
    }
    fadeIn->stop();
    fadeOut->stop();
    // The card zoom has landed on the picture slot. Swap the fly-out for the expanded
    // layout in place: the panel's outer edge and its strip/actions do not move (the
    // action pane keeps the compact width), the picture slot appears over the zoomed
    // card with its overlays, and the board card fades out underneath.
    state = State::Expanded;
    applyState();
    applyCompactContentWidth();
    mainLayout->setSizeConstraint(QLayout::SetNoConstraint);
    setMinimumSize(0, 0);
    setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    setGeometry(*expandedTarget);
    expandedTarget.reset();
    setWindowOpacity(1.0);
    if (isHidden()) {
        show();
    }
    mainLayout->activate();
    positionResizeGrip();
    positionOverlays();
    invalidateCoveredArea();
    emit expandedRevealed();
}

void CardHoverWidget::foldToFlyout()
{
    cancelResize();
    fadeIn->stop();
    fadeOut->stop();
    // Folding back abandons an in-flight expand: the board card keeps shrinking in and the
    // fly-out, not the expanded rect, is the geometry that applies from here.
    abandonExpandTarget();
    if (!isVisible()) {
        setFlyout(true);
        return;
    }
    if (!flyoutGeometry) {
        // No remembered compact rect: compute one from the card.
        state = State::Flyout;
        applyState();
        flyoutGeometry = computeFlyoutGeometry();
    }

    // Swap back in place: the picture drops at the same instant the board card fades in
    // over that exact rect and shrinks away, and the panel snaps back to the compact
    // rect with its outer edge fixed so the strip and action page do not move.
    state = State::Flyout;
    applyState();
    applyCompactContentWidth();
    mainLayout->setSizeConstraint(QLayout::SetNoConstraint);
    setMinimumSize(0, 0);
    setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    setGeometry(*flyoutGeometry);
    setWindowOpacity(1.0);
    mainLayout->activate();
    positionResizeGrip();
    positionOverlays();
    invalidateCoveredArea();
}

void CardHoverWidget::invalidateCoveredArea()
{
    // The panel is an overlay window: moving or hiding it does not reliably invalidate
    // the pixels it uncovered in the game view, which then stay stale (a black square)
    // until something else repaints that area. Do it explicitly, unioned with the
    // previous placement so a move repaints both sides.
    QWidget *viewport = parentWidget();
    if (!viewport) {
        lastViewportRect = QRect();
        return;
    }

    QRect covered;
    if (isVisible()) {
        covered = QRect(viewport->mapFromGlobal(geometry().topLeft()), size());
    }
    const QRect dirty = lastViewportRect.united(covered);
    if (!dirty.isEmpty()) {
        viewport->update(dirty.adjusted(-1, -1, 1, 1));
    }
    lastViewportRect = covered;
}

// ---------- Show / hide: no window travel, the board zoom is the morph ----------
// The panel opens instantly at its final geometry (GameScene positioned it with the
// picture centered over the zoomed card) and only fades in. Any geometry animation
// here read as the panel "flying in", so there is none — not even for card switches.

void CardHoverWidget::showAnimated()
{
    if (!hasCard()) {
        return;
    }
    fadeOut->stop();

    // Fresh open. The compact fly-out just appears (no fade). The expanded panel fades
    // in over the zoomed card. Card switches while visible keep full opacity and just show.
    const bool wasHidden = !isVisible();
    const bool compact = state == State::Flyout;
    if (wasHidden) {
        if (compact) {
            fadeIn->stop();
            setWindowOpacity(1.0);
        } else {
            setWindowOpacity(0.0);
        }
    }
    show();
    positionOverlays();

    if (wasHidden && !compact) {
        fadeIn->stop();
        fadeIn->setStartValue(windowOpacity());
        fadeIn->setEndValue(1.0);
        fadeIn->start();
    }
    invalidateCoveredArea();
}

void CardHoverWidget::hideAnimated()
{
    if (isClosing()) {
        // Repeated hide requests must not restart the fade, or the panel never finishes
        // closing while the cursor keeps moving.
        return;
    }
    cancelResize();
    // Hidden is terminal: an in-flight transition is abandoned and the fade finishes it.
    // The children keep their current visibility so nothing pops while the opacity drops.
    abandonExpandTarget();
    state = State::Hidden;
    fadeIn->stop();
    fadeOut->setStartValue(windowOpacity());
    fadeOut->setEndValue(0.0);
    fadeOut->start();
}

bool CardHoverWidget::isClosing() const
{
    return fadeOut->state() == QAbstractAnimation::Running;
}

void CardHoverWidget::runModalAction(const std::function<void()> &action)
{
    // The panel is a Qt::ToolTip (Qt::Popup | Qt::Sheet): it is always on top and
    // holds an input grab. A modal dialog opened while it is still up lands behind
    // it and cannot be activated. Ask the scene to dismiss the panel so its hover
    // timers stop and the covered card fades back in, then drop the window
    // synchronously to release the grab.
    emit dismissRequested();
    fadeIn->stop();
    fadeOut->stop();
    hide();

    // Defer the dialog to the next event-loop turn: the popup grab is not fully
    // released until after the current mouse event returns.
    QTimer::singleShot(0, this, action);
}

// ---------- Event filter ----------

bool CardHoverWidget::eventFilter(QObject *obj, QEvent *event)
{
    // Handle double-click on name label to start editing annotation. Annotations are set
    // by card id on our own zone, so another player's card must not open the editor.
    if (obj == nameLabel && event->type() == QEvent::MouseButtonDblClick && canModifyCurrentCard()) {
        nameLabel->setVisible(false);
        annotationLabel->setVisible(false);
        nameEdit->setVisible(true);
        nameEdit->setText(currentCard ? currentCard->getAnnotation() : QString());
        nameEdit->setFocus();
        nameEdit->selectAll();
        return true;
    }

    // Handle click on card image to select the card in game
    if (obj == pic && event->type() == QEvent::MouseButtonPress) {
        QMouseEvent *me = static_cast<QMouseEvent *>(event);
        if (me->button() == Qt::RightButton && hoverTriggerMatches(CardsDisplaySettings::HoverPanelTriggerRightClick)) {
            emit sizeToggleRequested();
            return true;
        }
        if (me->button() == Qt::LeftButton && currentCard) {
            if (auto *scene = qobject_cast<GameScene *>(currentCard->scene())) {
                scene->setActiveCard(currentCard);
            }
            currentCard->setSelected(true);
        }
    }

    // The P/T trigger is the printed P/T area, not just the pill: hovering that quadrant of
    // the art lifts the control rows out. Driving it from pic's mouse moves (instead of an
    // invisible child widget over the picture) keeps click-to-select working underneath.
    if (obj == pic) {
        if (event->type() == QEvent::MouseMove) {
            const auto *me = static_cast<QMouseEvent *>(event);
            const QPoint pos = me->position().toPoint();
            if (ptOpenRegion().contains(pos)) {
                setPTExpanded(true);
            } else if (!isCursorOverPTArea()) {
                setPTExpanded(false);
            }
        } else if (event->type() == QEvent::Leave && !isCursorOverPTArea()) {
            setPTExpanded(false);
        }
    }

    // P/T overlay: hovering the P/T area lifts the control rows out of the pill. The
    // filter sits on the whole subtree so moving onto a button keeps it expanded.
    const auto *ptWidget = qobject_cast<const QWidget *>(obj);
    if (ptWidget && ptOverlay && (ptWidget == ptOverlay || ptOverlay->isAncestorOf(ptWidget))) {
        if (event->type() == QEvent::Enter) {
            setPTExpanded(true);
        } else if (event->type() == QEvent::Leave) {
            // Moving onto a child widget fires Leave on the parent too; only collapse once
            // the cursor has left both the overlay and the printed P/T area.
            if (!isCursorOverPTArea()) {
                setPTExpanded(false);
            }
        }
    }

    return QFrame::eventFilter(obj, event);
}

// ---------- Mouse tracking on the popup itself ----------

void CardHoverWidget::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::PaletteChange) {
        applyThemeStyle();
    }
    QFrame::changeEvent(event);
}

void CardHoverWidget::enterEvent(QEnterEvent *event)
{
    QFrame::enterEvent(event);
    emit hoverEntered();
}

void CardHoverWidget::leaveEvent(QEvent *event)
{
    QFrame::leaveEvent(event);
    // A resize drag keeps the panel open even when the cursor crosses its border.
    if (resizing) {
        return;
    }
    // Moving the cursor onto a child widget also triggers leaveEvent on this widget;
    // only report a real departure from the popup.
    if (rect().contains(mapFromGlobal(QCursor::pos()))) {
        return;
    }
    emit hoverLeft();
}

#include "card_hover_widget.moc"
