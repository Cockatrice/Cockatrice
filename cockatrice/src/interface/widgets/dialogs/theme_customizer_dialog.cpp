#include "theme_customizer_dialog.h"

#include "../../../client/settings/cache_settings.h"
#include "../../theme_config.h"
#include "../../theme_icon.h"
#include "../../theme_manager.h"
#include "libcockatrice/settings/paths_settings.h"
#include "libcockatrice/settings/personal_settings.h"
#include "libcockatrice/utility/qt_utils.h"
#include "theme_customizer_slot_delegate.h"

#include <QAbstractItemView>
#include <QAbstractListModel>
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontMetrics>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QImage>
#include <QImageReader>
#include <QItemSelectionModel>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QModelIndex>
#include <QPainter>
#include <QPalette>
#include <QPointF>
#include <QPushButton>
#include <QRect>
#include <QScreen>
#include <QSet>
#include <QShortcut>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSize>
#include <QSizeF>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QSvgRenderer>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>
#include <QWidget>
#include <QtGlobal>
#include <utility>

namespace
{
constexpr int MIN_DIALOG_WIDTH = 820;
constexpr int MIN_DIALOG_HEIGHT = 520;
constexpr int INITIAL_DIALOG_WIDTH = 1040;
constexpr int INITIAL_DIALOG_HEIGHT = 680;
constexpr int RAIL_WIDTH = 208;
constexpr int SOURCE_PANE_WIDTH = 288;
constexpr int PREVIEW_STRIP_PREVIEW_SIZE = 56;

/**
 * @brief Theme groups in rail order.
 *
 * Palette and Fonts are reserved for the U4 palette/font editors; v1 has no
 * visible rows or centre content for them.
 */
enum class CustomizerGroup
{
    CardBack,
    Zones,
    Art,
    Logo,
    Icons,
    Mana,
    Counters,
    Phases,
    Countries,
    UserIcons,
    Palette,
    Fonts,
};

QString groupIdString(CustomizerGroup group)
{
    switch (group) {
        case CustomizerGroup::CardBack:
            return QStringLiteral("cardback");
        case CustomizerGroup::Zones:
            return QStringLiteral("zones");
        case CustomizerGroup::Art:
            return QStringLiteral("art");
        case CustomizerGroup::Logo:
            return QStringLiteral("logo");
        case CustomizerGroup::Icons:
            return QStringLiteral("icons");
        case CustomizerGroup::Mana:
            return QStringLiteral("mana");
        case CustomizerGroup::Counters:
            return QStringLiteral("counters");
        case CustomizerGroup::Phases:
            return QStringLiteral("phases");
        case CustomizerGroup::Countries:
            return QStringLiteral("countries");
        case CustomizerGroup::UserIcons:
            return QStringLiteral("usericons");
        case CustomizerGroup::Palette:
            return QStringLiteral("palette");
        case CustomizerGroup::Fonts:
            return QStringLiteral("fonts");
    }
    return {};
}

const QList<CustomizerGroup> &topLevelGroups()
{
    static const QList<CustomizerGroup> groups = {CustomizerGroup::CardBack, CustomizerGroup::Zones,
                                                  CustomizerGroup::Art, CustomizerGroup::Logo};
    return groups;
}

const QList<CustomizerGroup> &familyGroups()
{
    static const QList<CustomizerGroup> groups = {
        CustomizerGroup::Icons,  CustomizerGroup::Mana,      CustomizerGroup::Counters,
        CustomizerGroup::Phases, CustomizerGroup::Countries, CustomizerGroup::UserIcons,
    };
    return groups;
}

QString escapeLabelText(const QString &text)
{
    QString escaped = text;
    escaped.replace(QLatin1Char('&'), QStringLiteral("&&"));
    return escaped;
}

void showWarningMessage(QWidget *parent, const QString &title, const QString &body)
{
    QMessageBox box(parent);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(title);
    box.setTextFormat(Qt::PlainText);
    box.setText(body);
    box.setStandardButtons(QMessageBox::Ok);
    box.exec();
}

constexpr int MAX_THEME_NAME_LENGTH = 64;

QString emptyThemeNameError()
{
    return QCoreApplication::translate("ThemeCustomizerDialog", "Enter a name for the new theme.");
}

QString illegalThemeNameError()
{
    return QCoreApplication::translate(
        "ThemeCustomizerDialog",
        "Theme names cannot contain slashes, colons, or any of * ? \" < > |, and cannot start or end with a space "
        "or dot.");
}

QString tooLongThemeNameError()
{
    return QCoreApplication::translate("ThemeCustomizerDialog", "Theme names can be at most 64 characters.");
}

QString duplicateThemeNameError(const QString &name)
{
    return QCoreApplication::translate("ThemeCustomizerDialog", "A theme named “%1” already exists.").arg(name);
}

struct ThemeNameValidation
{
    QString trimmedName;
    QString error;
};

ThemeNameValidation validateThemeName(const QString &rawName, const QStringList &existingNames)
{
    const QString trimmed = rawName.trimmed();
    ThemeNameValidation result{.trimmedName = trimmed, .error = {}};
    if (trimmed.isEmpty()) {
        result.error = emptyThemeNameError();
        return result;
    }

    bool illegal = trimmed.startsWith(QLatin1Char('.')) || trimmed.endsWith(QLatin1Char('.')) ||
                   trimmed.endsWith(QLatin1Char(' '));
    if (!illegal) {
        static const QString forbidden = QStringLiteral("/\\:*?\"<>|");
        for (const QChar character : trimmed) {
            if (forbidden.contains(character) || character.unicode() < 0x20) {
                illegal = true;
                break;
            }
        }
    }
    if (illegal) {
        result.error = illegalThemeNameError();
        return result;
    }
    if (trimmed.size() > MAX_THEME_NAME_LENGTH) {
        result.error = tooLongThemeNameError();
        return result;
    }
    for (const QString &existing : existingNames) {
        if (existing.compare(trimmed, Qt::CaseInsensitive) == 0) {
            result.error = duplicateThemeNameError(trimmed);
            return result;
        }
    }
    return result;
}

/**
 * @brief Height needed to show every validation message wrapped at @p width.
 *
 * Reserves the wrapped error line height up front so the save dialog does not
 * jump when validation fails; the longest possible collision message uses a
 * maximum-length theme name.
 */
int reservedSaveErrorHeight(const QFontMetrics &metrics, int width)
{
    const QString widestName(MAX_THEME_NAME_LENGTH, QLatin1Char('W'));
    const QList<QString> messages = {
        emptyThemeNameError(),
        illegalThemeNameError(),
        tooLongThemeNameError(),
        duplicateThemeNameError(widestName),
    };
    int height = 0;
    for (const QString &message : messages) {
        const QRect bounds = metrics.boundingRect(QRect(0, 0, width, 0), Qt::TextWordWrap | Qt::AlignLeft, message);
        height = qMax(height, bounds.height());
    }
    return height;
}

bool isSupportedImageExtension(const QString &extension)
{
    static const QStringList extensions = {QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"),
                                           QStringLiteral("svg")};
    return extensions.contains(extension.toLower());
}

void configureButton(QPushButton *button)
{
    button->setAutoDefault(false);
    button->setDefault(false);
}

void repolish(QWidget *widget)
{
    if (!widget || !widget->style()) {
        return;
    }
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

/** @brief Shows the wait cursor for the synchronous filesystem work. */
class BusyCursorGuard
{
public:
    BusyCursorGuard()
    {
        QApplication::setOverrideCursor(Qt::WaitCursor);
    }
    ~BusyCursorGuard()
    {
        QApplication::restoreOverrideCursor();
    }
    BusyCursorGuard(const BusyCursorGuard &) = delete;
    BusyCursorGuard &operator=(const BusyCursorGuard &) = delete;
};

/// Grid that activates the current card on Return/Enter/Space and ignores type-ahead.
class ThemeSlotGrid : public QListView
{
public:
    using QListView::QListView;

    std::function<void(const QModelIndex &)> activationHandler;

    /** @brief Re-runs the icon-mode layout after a grid-size or pane change. */
    void scheduleLayout()
    {
        scheduleDelayedItemsLayout();
    }

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        const int key = event->key();
        if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space) {
            if (currentIndex().isValid() && activationHandler) {
                activationHandler(currentIndex());
            }
            event->accept();
            return;
        }
        if (key == Qt::Key_Left || key == Qt::Key_Right || key == Qt::Key_Up || key == Qt::Key_Down ||
            key == Qt::Key_Home || key == Qt::Key_End || key == Qt::Key_PageUp || key == Qt::Key_PageDown) {
            QListView::keyPressEvent(event);
            return;
        }
        const QString text = event->text();
        const bool printable = text.size() == 1 && text.at(0).isPrint() &&
                               !(event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier));
        if (printable) {
            // Search lives in its own field; type-ahead in the grid is ignored.
            event->accept();
            return;
        }
        QListView::keyPressEvent(event);
    }
};

/// Rail tree that selects the current group on Return/Enter/Space.
class ThemeGroupRail : public QTreeWidget
{
public:
    using QTreeWidget::QTreeWidget;

    std::function<void(QTreeWidgetItem *)> activationHandler;

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        const int key = event->key();
        if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space) {
            if (activationHandler) {
                activationHandler(currentItem());
            }
            event->accept();
            return;
        }
        QTreeWidget::keyPressEvent(event);
    }
};

/// Source list that activates a provider row on Return/Enter/Space.
class ThemeSourceList : public QListWidget
{
public:
    using QListWidget::QListWidget;

    std::function<void(int)> activationHandler;

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        const int key = event->key();
        if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space) {
            if (activationHandler) {
                activationHandler(currentRow());
            }
            event->accept();
            return;
        }
        QListWidget::keyPressEvent(event);
    }
};
} // namespace

class ThemeCustomizerDialog::SlotModel : public QAbstractListModel
{
public:
    explicit SlotModel(QObject *parent = nullptr) : QAbstractListModel(parent)
    {
    }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override
    {
        return parent.isValid() ? 0 : static_cast<int>(rows.size());
    }

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override
    {
        if (!index.isValid() || index.row() < 0 || index.row() >= rows.size()) {
            return {};
        }
        const SlotRow &row = rows.at(index.row());
        switch (role) {
            case Qt::DisplayRole:
                return row.slot.label;
            case ThemeSlotCardDelegate::SlotIdRole:
                return row.slot.id;
            case ThemeSlotCardDelegate::GroupLabelRole:
                return row.groupLabel;
            case ThemeSlotCardDelegate::OverriddenRole:
                return row.overridden;
            case ThemeSlotCardDelegate::SchemeOnlyRole:
                return static_cast<int>(row.schemeOnly);
            case ThemeSlotCardDelegate::PreviewPathRole:
                return row.previewPath;
            case ThemeSlotCardDelegate::MissingRole:
                return row.missing;
            default:
                return {};
        }
    }

    void setRows(QList<SlotRow> newRows)
    {
        beginResetModel();
        rows = std::move(newRows);
        endResetModel();
    }

private:
    QList<SlotRow> rows;
};

ThemeCustomizerDialog::ThemeCustomizerDialog(QWidget *parent) : QDialog(parent)
{
    QWidget *hostWindow = parentWidget() ? parentWidget()->window() : nullptr;
    QScreen *screen = nullptr;
    if (hostWindow) {
        screen = QGuiApplication::screenAt(hostWindow->geometry().center());
    }
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    const QRect available = screen ? screen->availableGeometry() : QRect(0, 0, 1280, 800);
    const QSize minimum(qMin(MIN_DIALOG_WIDTH, available.width()), qMin(MIN_DIALOG_HEIGHT, available.height()));
    setMinimumSize(minimum);
    const QSize initial =
        QSize(INITIAL_DIALOG_WIDTH, INITIAL_DIALOG_HEIGHT).expandedTo(minimum).boundedTo(available.size());
    resize(initial);

    setObjectName(QStringLiteral("themeCustomizerDialog"));
    setModal(false);
    setWindowModality(Qt::NonModal);
    setAttribute(Qt::WA_DeleteOnClose);
    setSizeGripEnabled(true);

    setupUi();
    connectSignals();
    initializeThemeSession();
    retranslateUi();
}

ThemeCustomizerDialog::~ThemeCustomizerDialog() = default;

ThemeCustomizerDialog *ThemeCustomizerDialog::openForCurrentTheme(QWidget *host)
{
    QWidget *hostWindow = host ? host->window() : nullptr;
    if (hostWindow) {
        if (auto *existing = hostWindow->findChild<ThemeCustomizerDialog *>(QString(), Qt::FindDirectChildrenOnly)) {
            existing->show();
            existing->raise();
            existing->activateWindow();
            return existing;
        }
    }

    auto *dialog = new ThemeCustomizerDialog(hostWindow);
    dialog->show();
    return dialog;
}

void ThemeCustomizerDialog::setupUi()
{
    auto *root = QtUtils::makeLayout<QVBoxLayout>(this, 0, 0);

    header = new QWidget(this);
    header->setObjectName(QStringLiteral("themeCustomizerHeader"));
    header->setAutoFillBackground(true);
    auto *headerLayout = QtUtils::makeLayout<QHBoxLayout>(header, 8, 12);
    auto *headerTextLayout = QtUtils::makeLayout<QVBoxLayout>(nullptr, 2, 0);
    titleLabel = new QLabel(header);
    titleLabel->setObjectName(QStringLiteral("themeCustomizerTitleLabel"));
    titleLabel->setTextFormat(Qt::PlainText);
    titleLabel->setFont(QtUtils::boldFont(titleLabel->font()));
    headerTextLayout->addWidget(titleLabel);
    saveDestinationLabel = new QLabel(header);
    saveDestinationLabel->setObjectName(QStringLiteral("themeCustomizerSaveDestinationLabel"));
    saveDestinationLabel->setTextFormat(Qt::PlainText);
    saveDestinationLabel->setWordWrap(false);
    headerTextLayout->addWidget(saveDestinationLabel);
    headerLayout->addLayout(headerTextLayout, 1);
    overlayBadge = new QLabel(header);
    overlayBadge->setObjectName(QStringLiteral("themeCustomizerOverlayBadge"));
    overlayBadge->setAlignment(Qt::AlignCenter);
    overlayBadge->setStyleSheet(QStringLiteral("QLabel#themeCustomizerOverlayBadge { border: 1px solid palette(mid); "
                                               "border-radius: 8px; padding: 2px 8px; }"));
    headerLayout->addWidget(overlayBadge, 0, Qt::AlignVCenter);
    root->addWidget(header);

    errorLabel = new QLabel(this);
    errorLabel->setObjectName(QStringLiteral("themeCustomizerErrorLabel"));
    errorLabel->setTextFormat(Qt::PlainText);
    errorLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    errorLabel->setWordWrap(false);
    errorLabel->setContentsMargins(12, 0, 12, 0);
    root->addWidget(errorLabel);

    auto *body = new QWidget(this);
    body->setObjectName(QStringLiteral("themeCustomizerBody"));
    auto *bodyLayout = QtUtils::makeLayout<QHBoxLayout>(body, 12, 12);

    auto *rail = new ThemeGroupRail(body);
    groupRail = rail;
    groupRail->setObjectName(QStringLiteral("themeCustomizerGroupRail"));
    groupRail->setHeaderHidden(true);
    groupRail->setRootIsDecorated(false);
    groupRail->setSelectionMode(QAbstractItemView::SingleSelection);
    groupRail->setFixedWidth(RAIL_WIDTH);
    groupRail->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    groupRail->setStyleSheet(QStringLiteral("QTreeWidget::item:selected { background: palette(highlight); "
                                            "color: palette(highlighted-text); }"));
    bodyLayout->addWidget(groupRail);

    auto *center = new QWidget(body);
    center->setObjectName(QStringLiteral("themeCustomizerCenter"));
    auto *centerLayout = QtUtils::makeLayout<QVBoxLayout>(center, 8, 0);

    auto *filterRow = QtUtils::makeLayout<QHBoxLayout>(nullptr, 8, 0);
    searchEdit = new QLineEdit(center);
    searchEdit->setObjectName(QStringLiteral("themeCustomizerSearchEdit"));
    searchEdit->setClearButtonEnabled(true);
    searchEdit->addAction(loadThemedIcon(QStringLiteral("icons/search"), IconTint::quiet()),
                          QLineEdit::LeadingPosition);
    filterRow->addWidget(searchEdit, 1);
    onlyOverriddenCheck = new QCheckBox(center);
    onlyOverriddenCheck->setObjectName(QStringLiteral("themeCustomizerOnlyOverriddenCheck"));
    filterRow->addWidget(onlyOverriddenCheck);
    centerLayout->addLayout(filterRow);

    gridTitleLabel = new QLabel(center);
    gridTitleLabel->setObjectName(QStringLiteral("themeCustomizerGridTitleLabel"));
    gridTitleLabel->setTextFormat(Qt::PlainText);
    centerLayout->addWidget(gridTitleLabel);

    auto *gridArea = new QWidget(center);
    gridArea->setObjectName(QStringLiteral("themeCustomizerGridArea"));
    auto *gridLayout = QtUtils::makeLayout<QGridLayout>(gridArea, 0, 0);

    auto *grid = new ThemeSlotGrid(gridArea);
    slotGrid = grid;
    slotGrid->setObjectName(QStringLiteral("themeCustomizerSlotGrid"));
    slotGrid->setViewMode(QListView::IconMode);
    slotGrid->setFlow(QListView::LeftToRight);
    slotGrid->setWrapping(true);
    slotGrid->setResizeMode(QListView::Adjust);
    slotGrid->setMovement(QListView::Static);
    slotGrid->setUniformItemSizes(true);
    slotGrid->setLayoutMode(QListView::SinglePass);
    slotGrid->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    slotGrid->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    slotGrid->setFrameShape(QFrame::NoFrame);
    slotGrid->setSelectionMode(QAbstractItemView::SingleSelection);
    slotGrid->setEditTriggers(QAbstractItemView::NoEditTriggers);
    slotGrid->setFocusPolicy(Qt::StrongFocus);
    slotGrid->setMouseTracking(true);
    slotGrid->viewport()->setMouseTracking(true);
    slotDelegate = new ThemeSlotCardDelegate(this);
    slotDelegate->setPreviewProvider([this](const QString &previewPath, const QSize &logicalSize, qreal dpr) {
        return loadPreviewPixmap(previewPath, logicalSize, dpr);
    });
    slotGrid->setItemDelegate(slotDelegate);
    slotModel = new SlotModel(this);
    slotGrid->setModel(slotModel);
    gridLayout->addWidget(slotGrid, 0, 0);

    emptyLabel = new QLabel(gridArea);
    emptyLabel->setObjectName(QStringLiteral("themeCustomizerEmptyLabel"));
    emptyLabel->setAlignment(Qt::AlignCenter);
    emptyLabel->setWordWrap(true);
    emptyLabel->setTextFormat(Qt::PlainText);
    emptyLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    gridLayout->addWidget(emptyLabel, 0, 0, Qt::AlignCenter);
    emptyLabel->raise();

    centerLayout->addWidget(gridArea, 1);
    bodyLayout->addWidget(center, 1);

    sourcePane = new QWidget(body);
    sourcePane->setObjectName(QStringLiteral("themeCustomizerSourcePane"));
    sourcePane->setFixedWidth(SOURCE_PANE_WIDTH);
    sourcePane->setVisible(false);
    auto *sourceLayout = QtUtils::makeLayout<QVBoxLayout>(sourcePane, 8, 0);
    sourceHeading = new QLabel(sourcePane);
    sourceHeading->setObjectName(QStringLiteral("themeCustomizerSourceHeading"));
    sourceHeading->setTextFormat(Qt::PlainText);
    sourceHeading->setFont(QtUtils::boldFont(sourceHeading->font()));
    sourceLayout->addWidget(sourceHeading);
    customImageButton = new QPushButton(sourcePane);
    customImageButton->setObjectName(QStringLiteral("themeCustomizerCustomImageButton"));
    configureButton(customImageButton);
    sourceLayout->addWidget(customImageButton);
    sourceEmptyLabel = new QLabel(sourcePane);
    sourceEmptyLabel->setObjectName(QStringLiteral("themeCustomizerSourceEmptyLabel"));
    sourceEmptyLabel->setTextFormat(Qt::PlainText);
    sourceEmptyLabel->setWordWrap(true);
    sourceEmptyLabel->setVisible(false);
    sourceLayout->addWidget(sourceEmptyLabel);
    auto *sourceListWidget = new ThemeSourceList(sourcePane);
    sourceList = sourceListWidget;
    sourceList->setObjectName(QStringLiteral("themeCustomizerSourceList"));
    sourceList->setSelectionMode(QAbstractItemView::SingleSelection);
    sourceList->setStyleSheet(QStringLiteral("QListWidget::item:selected { background: palette(highlight); "
                                             "color: palette(highlighted-text); }"));
    sourceLayout->addWidget(sourceList, 1);
    bodyLayout->addWidget(sourcePane);

    root->addWidget(body, 1);

    previewStrip = new QWidget(this);
    previewStrip->setObjectName(QStringLiteral("themeCustomizerPreviewStrip"));
    previewStrip->setAutoFillBackground(true);
    auto *previewLayout = QtUtils::makeLayout<QHBoxLayout>(previewStrip, 12, 12);
    selectionPreview = new QLabel(previewStrip);
    selectionPreview->setObjectName(QStringLiteral("themeCustomizerSelectionPreview"));
    selectionPreview->setFixedSize(PREVIEW_STRIP_PREVIEW_SIZE, PREVIEW_STRIP_PREVIEW_SIZE);
    selectionPreview->setAlignment(Qt::AlignCenter);
    selectionPreview->setStyleSheet(QStringLiteral("QLabel#themeCustomizerSelectionPreview { border: 1px solid "
                                                   "palette(mid); background: palette(base); }"));
    previewLayout->addWidget(selectionPreview);
    auto *selectionTextLayout = QtUtils::makeLayout<QVBoxLayout>(nullptr, 2, 0);
    selectionTitle = new QLabel(previewStrip);
    selectionTitle->setObjectName(QStringLiteral("themeCustomizerSelectionTitle"));
    selectionTitle->setTextFormat(Qt::PlainText);
    selectionDetail = new QLabel(previewStrip);
    selectionDetail->setObjectName(QStringLiteral("themeCustomizerSelectionDetail"));
    selectionDetail->setTextFormat(Qt::PlainText);
    selectionTextLayout->addWidget(selectionTitle);
    selectionTextLayout->addWidget(selectionDetail);
    dimensionLabel = new QLabel(previewStrip);
    dimensionLabel->setObjectName(QStringLiteral("themeCustomizerDimensionLabel"));
    dimensionLabel->setTextFormat(Qt::PlainText);
    dimensionLabel->setWordWrap(false);
    dimensionLabel->setFixedHeight(dimensionLabel->fontMetrics().height() + 2);
    selectionTextLayout->addWidget(dimensionLabel);
    dimensionWarningLabel = new QLabel(previewStrip);
    dimensionWarningLabel->setObjectName(QStringLiteral("themeCustomizerDimensionWarningLabel"));
    dimensionWarningLabel->setTextFormat(Qt::PlainText);
    dimensionWarningLabel->setWordWrap(false);
    dimensionWarningLabel->setFixedHeight(dimensionWarningLabel->fontMetrics().height() + 2);
    dimensionWarningLabel->setProperty("hasWarning", false);
    selectionTextLayout->addWidget(dimensionWarningLabel);
    previewLayout->addLayout(selectionTextLayout, 1);
    useFromButton = new QPushButton(previewStrip);
    useFromButton->setObjectName(QStringLiteral("themeCustomizerUseFromButton"));
    useFromButton->setCheckable(true);
    configureButton(useFromButton);
    previewLayout->addWidget(useFromButton);
    resetSlotButton = new QPushButton(previewStrip);
    resetSlotButton->setObjectName(QStringLiteral("themeCustomizerResetSlotButton"));
    configureButton(resetSlotButton);
    previewLayout->addWidget(resetSlotButton);
    root->addWidget(previewStrip);

    footer = new QWidget(this);
    footer->setObjectName(QStringLiteral("themeCustomizerFooter"));
    footer->setAutoFillBackground(true);
    auto *footerLayout = QtUtils::makeLayout<QHBoxLayout>(footer, 8, 12);
    resetAllButton = new QPushButton(footer);
    resetAllButton->setObjectName(QStringLiteral("themeCustomizerResetAllButton"));
    configureButton(resetAllButton);
    footerLayout->addWidget(resetAllButton);
    footerLayout->addStretch(1);
    busyLabel = new QLabel(footer);
    busyLabel->setObjectName(QStringLiteral("themeCustomizerBusyLabel"));
    busyLabel->setTextFormat(Qt::PlainText);
    busyLabel->setAlignment(Qt::AlignCenter);
    footerLayout->addWidget(busyLabel);
    footerLayout->addStretch(1);
    cancelButton = new QPushButton(footer);
    cancelButton->setObjectName(QStringLiteral("themeCustomizerCancelButton"));
    configureButton(cancelButton);
    footerLayout->addWidget(cancelButton);
    saveButton = new QPushButton(footer);
    saveButton->setObjectName(QStringLiteral("themeCustomizerSaveButton"));
    configureButton(saveButton);
    footerLayout->addWidget(saveButton);
    root->addWidget(footer);
}

void ThemeCustomizerDialog::connectSignals()
{
    auto *rail = static_cast<ThemeGroupRail *>(groupRail);
    rail->activationHandler = [this](QTreeWidgetItem *item) {
        if (item == nullptr) {
            return;
        }
        if (item->data(0, Qt::UserRole).toString().isEmpty()) {
            item->setExpanded(!item->isExpanded());
            return;
        }
        onRailGroupActivated(item);
    };
    connect(groupRail, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem *current, QTreeWidgetItem *) { onRailGroupActivated(current); });
    connect(groupRail, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item, int) {
        if (item != nullptr && item->data(0, Qt::UserRole).toString().isEmpty()) {
            item->setExpanded(!item->isExpanded());
            return;
        }
        onRailGroupActivated(item);
    });
    connect(groupRail, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem *item) {
        if (item && item->data(0, Qt::UserRole).toString().isEmpty()) {
            moreArtworkExpanded = true;
        }
    });
    connect(groupRail, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem *item) {
        if (item && item->data(0, Qt::UserRole).toString().isEmpty()) {
            moreArtworkExpanded = false;
        }
    });

    connect(searchEdit, &QLineEdit::textChanged, this, [this] { onSearchTextChanged(); });
    connect(onlyOverriddenCheck, &QCheckBox::toggled, this, &ThemeCustomizerDialog::onOnlyOverriddenToggled);

    connect(slotGrid->selectionModel(), &QItemSelectionModel::currentRowChanged, this,
            &ThemeCustomizerDialog::onGridCurrentRowChanged);
    connect(slotGrid, &QListView::doubleClicked, this, &ThemeCustomizerDialog::onGridActivated);
    auto *grid = static_cast<ThemeSlotGrid *>(slotGrid);
    grid->activationHandler = [this](const QModelIndex &index) { onGridActivated(index); };

    connect(useFromButton, &QPushButton::toggled, this, &ThemeCustomizerDialog::onUseFromToggled);
    connect(customImageButton, &QPushButton::clicked, this, &ThemeCustomizerDialog::onCustomImageClicked);
    connect(resetSlotButton, &QPushButton::clicked, this, &ThemeCustomizerDialog::onResetSlotClicked);
    connect(resetAllButton, &QPushButton::clicked, this, &ThemeCustomizerDialog::onResetAllClicked);
    connect(cancelButton, &QPushButton::clicked, this, [this] { cancelAndClose(); });
    connect(saveButton, &QPushButton::clicked, this, &ThemeCustomizerDialog::onSave);

    updateTabOrder();

    auto *source = static_cast<ThemeSourceList *>(sourceList);
    source->activationHandler = [this](int row) { onSourceChosen(row); };
    connect(sourceList, &QListWidget::itemClicked, this,
            [this](QListWidgetItem *item) { onSourceChosen(sourceList->row(item)); });

    auto *searchShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_F), this);
    searchShortcut->setAutoRepeat(false);
    connect(searchShortcut, &QShortcut::activated, this, [this] {
        searchEdit->setFocus();
        searchEdit->selectAll();
    });

    connect(&SettingsCache::instance(), &SettingsCache::themeChanged, this,
            &ThemeCustomizerDialog::onExternalThemeChanged);
    if (themeManager) {
        connect(themeManager, &ThemeManager::themeChanged, this, &ThemeCustomizerDialog::onThemeReloaded);
        connect(themeManager, &ThemeManager::paletteChanged, this, &ThemeCustomizerDialog::onPaletteChanged);
        connect(themeManager, &ThemeManager::fontsChanged, this, &ThemeCustomizerDialog::onFontsChanged);
    }
    connect(&SettingsCache::instance().personal(), &PersonalSettings::langChanged, this,
            &ThemeCustomizerDialog::retranslateUi);

    refreshTimer = new QTimer(this);
    refreshTimer->setSingleShot(true);
    refreshTimer->setInterval(0);
    connect(refreshTimer, &QTimer::timeout, this, &ThemeCustomizerDialog::onRefreshTimeout);
}

void ThemeCustomizerDialog::initializeThemeSession()
{
    themeName = SettingsCache::instance().getThemeName();
    overlayDirPath = QDir(SettingsCache::instance().paths().getThemesPath()).absoluteFilePath(themeName);
    overlay = std::make_unique<ThemeOverlay>(overlayDirPath, ThemeManager::themeDirsFor(themeName));
    sessionStarted = overlay->beginSession();
    writableDirEnsured = false;
    persistentError = sessionStarted ? PersistentError::None : PersistentError::SessionStartFailed;
    selectedGroupId = QStringLiteral("cardback");
    selectedSlotId = QStringLiteral("cardback");
    rebuildCatalogue();
    recomputeSlotRows();
}

QStringList ThemeCustomizerDialog::activeSearchDirs() const
{
    QStringList dirs = ThemeManager::themeDirsFor(themeName);
    dirs.append(QStringLiteral(":/resources"));
    return dirs;
}

void ThemeCustomizerDialog::rebuildCatalogue()
{
    activeCatalogue = std::make_unique<ThemeAssetCatalogue>(activeSearchDirs());
}

void ThemeCustomizerDialog::recomputeSlotRows()
{
    slotRows.clear();
    if (!activeCatalogue) {
        return;
    }
    const bool dark = themeManager != nullptr && themeManager->isDarkModeActive();
    const QList<ThemeAssetSlot> slotList = activeCatalogue->allSlots();
    for (const ThemeAssetSlot &slot : slotList) {
        SlotRow row;
        row.slot = slot;
        const QStringList files = activeCatalogue->filesFor(slot.id);
        row.missing = files.isEmpty();
        row.overridden = overlay != nullptr && !overlay->overlayFiles(slot.id).isEmpty();
        row.schemeOnly = schemeOnlyFor(slot.id, files);
        QString preview = activeCatalogue->previewPath(slot.id, dark);
        if (preview.isEmpty() && row.schemeOnly == ThemeSlotCardDelegate::SchemeOnly::DarkOnly) {
            preview = activeCatalogue->previewPath(slot.id, true);
        } else if (preview.isEmpty() && row.schemeOnly == ThemeSlotCardDelegate::SchemeOnly::LightOnly) {
            preview = activeCatalogue->previewPath(slot.id, false);
        }
        if (preview.isEmpty() && !files.isEmpty()) {
            preview = files.first();
        }
        row.previewPath = preview;
        slotRows.append(row);
    }
}

ThemeSlotCardDelegate::SchemeOnly ThemeCustomizerDialog::schemeOnlyFor(const QString &slotId,
                                                                       const QStringList &files) const
{
    const QString baseStem = QFileInfo(slotId).fileName();
    bool hasPlain = false;
    bool hasDark = false;
    bool hasLight = false;
    for (const QString &file : files) {
        const QString stem = QFileInfo(file).completeBaseName();
        if (stem == baseStem) {
            hasPlain = true;
        } else if (stem == baseStem + QStringLiteral("-dark")) {
            hasDark = true;
        } else if (stem == baseStem + QStringLiteral("-light")) {
            hasLight = true;
        }
    }
    if (hasPlain || (hasDark && hasLight)) {
        return ThemeSlotCardDelegate::SchemeOnly::None;
    }
    if (hasDark) {
        return ThemeSlotCardDelegate::SchemeOnly::DarkOnly;
    }
    if (hasLight) {
        return ThemeSlotCardDelegate::SchemeOnly::LightOnly;
    }
    return ThemeSlotCardDelegate::SchemeOnly::None;
}

QString ThemeCustomizerDialog::groupDisplayName(const QString &groupId) const
{
    if (groupId == QLatin1String("cardback")) {
        return tr("Card back");
    }
    if (groupId == QLatin1String("zones")) {
        return tr("Zone backgrounds");
    }
    if (groupId == QLatin1String("art")) {
        return tr("Table & home art");
    }
    if (groupId == QLatin1String("logo")) {
        return tr("App logo");
    }
    if (groupId == QLatin1String("icons")) {
        return tr("Icons");
    }
    if (groupId == QLatin1String("mana")) {
        return tr("Mana");
    }
    if (groupId == QLatin1String("counters")) {
        return tr("Counters");
    }
    if (groupId == QLatin1String("phases")) {
        return tr("Phases");
    }
    if (groupId == QLatin1String("countries")) {
        return tr("Countries");
    }
    if (groupId == QLatin1String("usericons")) {
        return tr("User icons");
    }
    return groupId;
}

void ThemeCustomizerDialog::rebuildRail()
{
    if (!groupRail) {
        return;
    }
    QSet<QString> presentGroups;
    for (const SlotRow &row : slotRows) {
        presentGroups.insert(row.slot.groupId);
    }

    rebuildingRail = true;
    groupRail->clear();
    QTreeWidgetItem *selectedItem = nullptr;

    for (CustomizerGroup group : topLevelGroups()) {
        const QString id = groupIdString(group);
        auto *item = new QTreeWidgetItem(groupRail, QStringList{groupDisplayName(id)});
        item->setData(0, Qt::UserRole, id);
        if (id == selectedGroupId) {
            selectedItem = item;
        }
    }

    QTreeWidgetItem *moreArtworkItem = nullptr;
    for (CustomizerGroup group : familyGroups()) {
        const QString id = groupIdString(group);
        if (!presentGroups.contains(id)) {
            continue;
        }
        if (moreArtworkItem == nullptr) {
            moreArtworkItem = new QTreeWidgetItem(groupRail, QStringList{tr("More artwork")});
            moreArtworkItem->setFlags(Qt::ItemIsEnabled);
        }
        auto *item = new QTreeWidgetItem(moreArtworkItem, QStringList{groupDisplayName(id)});
        item->setData(0, Qt::UserRole, id);
        if (id == selectedGroupId) {
            selectedItem = item;
        }
    }
    if (moreArtworkItem != nullptr) {
        moreArtworkItem->setExpanded(moreArtworkExpanded);
    }

    if (selectedItem == nullptr) {
        selectedGroupId = groupIdString(CustomizerGroup::CardBack);
        if (groupRail->topLevelItemCount() > 0) {
            selectedItem = groupRail->topLevelItem(0);
        }
    }
    if (selectedItem != nullptr) {
        groupRail->setCurrentItem(selectedItem);
    }
    rebuildingRail = false;
}

void ThemeCustomizerDialog::onRailGroupActivated(QTreeWidgetItem *item)
{
    if (rebuildingRail || item == nullptr) {
        return;
    }
    const QString groupId = item->data(0, Qt::UserRole).toString();
    if (groupId.isEmpty()) {
        return;
    }
    const bool hadSearch = !searchEdit->text().trimmed().isEmpty();
    if (hadSearch) {
        QSignalBlocker blocker(searchEdit);
        searchEdit->clear();
    }
    if (groupId == selectedGroupId && !hadSearch) {
        return;
    }
    selectedGroupId = groupId;
    rebuildModel();
}

void ThemeCustomizerDialog::onSearchTextChanged()
{
    rebuildModel();
}

void ThemeCustomizerDialog::onOnlyOverriddenToggled(bool)
{
    rebuildModel();
}

void ThemeCustomizerDialog::updateGridSize()
{
    if (!slotGrid || !slotDelegate) {
        return;
    }
    QStyleOptionViewItem option;
    option.font = slotGrid->font();
    option.fontMetrics = QFontMetrics(slotGrid->font());
    option.widget = slotGrid;
    const QSize itemSize = slotDelegate->sizeHint(option, QModelIndex());
    slotGrid->setGridSize(itemSize + QSize(8, 8));
    static_cast<ThemeSlotGrid *>(slotGrid)->scheduleLayout();
    if (errorLabel) {
        errorLabel->setFixedHeight(errorLabel->fontMetrics().height() + 4);
    }
    if (dimensionLabel) {
        dimensionLabel->setFixedHeight(dimensionLabel->fontMetrics().height() + 2);
    }
    if (dimensionWarningLabel) {
        dimensionWarningLabel->setFixedHeight(dimensionWarningLabel->fontMetrics().height() + 2);
    }
}

void ThemeCustomizerDialog::updateGridTitle()
{
    if (!gridTitleLabel) {
        return;
    }
    if (searchMode) {
        gridTitleLabel->setText(tr("Search results"));
    } else {
        gridTitleLabel->setText(escapeLabelText(groupDisplayName(selectedGroupId)));
    }
}

QString ThemeCustomizerDialog::emptyStateText() const
{
    const bool onlyOverridden = onlyOverriddenCheck && onlyOverriddenCheck->isChecked();
    if (searchMode && onlyOverridden) {
        return tr("No overridden artwork matches your search.");
    }
    if (searchMode) {
        return tr("No artwork matches your search.");
    }
    if (onlyOverridden) {
        return tr("No overridden artwork here.");
    }
    return tr("No artwork here.");
}

void ThemeCustomizerDialog::updateEmptyLabel()
{
    if (!emptyLabel || !slotModel) {
        return;
    }
    const bool empty = slotModel->rowCount() == 0;
    emptyLabel->setVisible(empty);
    if (empty) {
        emptyLabel->setText(emptyStateText());
        emptyLabel->raise();
    }
}

void ThemeCustomizerDialog::rebuildModel()
{
    if (!slotModel || !slotGrid) {
        return;
    }
    const QString query = searchEdit->text().trimmed();
    searchMode = !query.isEmpty();

    QList<SlotRow> visible;
    for (SlotRow row : slotRows) {
        const bool matches = searchMode ? (row.slot.label.contains(query, Qt::CaseInsensitive) ||
                                           row.slot.id.contains(query, Qt::CaseInsensitive))
                                        : (row.slot.groupId == selectedGroupId);
        if (!matches) {
            continue;
        }
        if (onlyOverriddenCheck->isChecked() && !row.overridden) {
            continue;
        }
        row.groupLabel = searchMode ? groupDisplayName(row.slot.groupId) : QString();
        visible.append(row);
    }

    const QString previousSlotId = selectedSlotId;
    rebuildingModel = true;
    slotModel->setRows(visible);
    int targetRow = -1;
    if (!previousSlotId.isEmpty()) {
        for (int i = 0; i < visible.size(); ++i) {
            if (visible.at(i).slot.id == previousSlotId) {
                targetRow = i;
                break;
            }
        }
    }
    if (targetRow < 0 && !visible.isEmpty()) {
        targetRow = 0;
    }
    if (targetRow >= 0) {
        selectedSlotId = visible.at(targetRow).slot.id;
        const QModelIndex index = slotModel->index(targetRow, 0);
        slotGrid->setCurrentIndex(index);
        if (slotGrid->selectionModel()) {
            slotGrid->selectionModel()->select(index, QItemSelectionModel::ClearAndSelect);
        }
        slotGrid->scrollTo(index);
    } else {
        selectedSlotId.clear();
        if (slotGrid->selectionModel()) {
            slotGrid->selectionModel()->clearSelection();
        }
        slotGrid->setCurrentIndex(QModelIndex());
    }
    rebuildingModel = false;

    updateGridTitle();
    updateEmptyLabel();
    updateSelectionUi();
    updateControlStates();
    updateDynamicProperties();
}

void ThemeCustomizerDialog::onGridCurrentRowChanged(const QModelIndex &current, const QModelIndex &)
{
    if (rebuildingModel) {
        return;
    }
    const QString slotId = current.isValid() ? current.data(ThemeSlotCardDelegate::SlotIdRole).toString() : QString();
    if (slotId == selectedSlotId) {
        return;
    }
    selectedSlotId = slotId;
    updateSelectionUi();
    updateControlStates();
    updateDynamicProperties();
}

const ThemeCustomizerDialog::SlotRow *ThemeCustomizerDialog::selectedSlotRow() const
{
    if (selectedSlotId.isEmpty()) {
        return nullptr;
    }
    for (const SlotRow &row : slotRows) {
        if (row.slot.id == selectedSlotId) {
            return &row;
        }
    }
    return nullptr;
}

QString ThemeCustomizerDialog::slotLabel(const QString &slotId) const
{
    for (const SlotRow &row : slotRows) {
        if (row.slot.id == slotId) {
            return row.slot.label;
        }
    }
    return slotId;
}

bool ThemeCustomizerDialog::anyOverridden() const
{
    for (const SlotRow &row : slotRows) {
        if (row.overridden) {
            return true;
        }
    }
    return false;
}

bool ThemeCustomizerDialog::mutationsEnabled() const
{
    return sessionStarted && overlay != nullptr;
}

bool ThemeCustomizerDialog::sessionHasChanges() const
{
    return sessionStarted && overlay != nullptr && overlay->hasSessionChanges();
}

bool ThemeCustomizerDialog::themeNameCollision(const QString &name) const
{
    if (name.isEmpty()) {
        return false;
    }
    if (themeManager != nullptr) {
        const QStringList existing = themeManager->getAvailableThemes().keys();
        for (const QString &existingName : existing) {
            if (existingName.compare(name, Qt::CaseInsensitive) == 0) {
                return true;
            }
        }
    }
    const QString path = QDir(SettingsCache::instance().paths().getThemesPath()).absoluteFilePath(name);
    return QFileInfo::exists(path);
}

QString ThemeCustomizerDialog::suggestedNewThemeName() const
{
    const QString base = tr("%1 Custom").arg(themeName);
    if (!themeNameCollision(base)) {
        return base;
    }
    for (int suffix = 2;; ++suffix) {
        const QString candidate = tr("%1 Custom %2").arg(themeName).arg(suffix);
        if (!themeNameCollision(candidate)) {
            return candidate;
        }
    }
}

void ThemeCustomizerDialog::updateSelectionUi()
{
    if (!selectionPreview || !selectionTitle || !selectionDetail) {
        return;
    }
    const SlotRow *row = selectedSlotRow();
    if (row == nullptr) {
        selectionPreview->clear();
        selectionTitle->setText(tr("Select artwork to preview it."));
        selectionDetail->clear();
        updateDimensionHints(nullptr);
        if (sourcePane && sourcePane->isVisible()) {
            closeSourcePane(false);
        } else if (useFromButton) {
            QSignalBlocker blocker(useFromButton);
            useFromButton->setChecked(false);
        }
        sourceListSlotId.clear();
    } else {
        const qreal dpr = selectionPreview->devicePixelRatioF() > 0.0 ? selectionPreview->devicePixelRatioF() : 1.0;
        const QPixmap preview =
            row->previewPath.isEmpty()
                ? QPixmap()
                : loadPreviewPixmap(row->previewPath, QSize(PREVIEW_STRIP_PREVIEW_SIZE, PREVIEW_STRIP_PREVIEW_SIZE),
                                    dpr);
        if (preview.isNull()) {
            selectionPreview->clear();
        } else {
            selectionPreview->setPixmap(preview);
        }
        selectionTitle->setText(escapeLabelText(row->slot.label));
        QString detail = groupDisplayName(row->slot.groupId);
        if (row->missing) {
            detail += QStringLiteral(" · ") + ThemeSlotCardDelegate::missingText();
        } else if (row->schemeOnly == ThemeSlotCardDelegate::SchemeOnly::DarkOnly) {
            detail += QStringLiteral(" · ") + ThemeSlotCardDelegate::darkOnlyNote();
        } else if (row->schemeOnly == ThemeSlotCardDelegate::SchemeOnly::LightOnly) {
            detail += QStringLiteral(" · ") + ThemeSlotCardDelegate::lightOnlyNote();
        }
        selectionDetail->setText(escapeLabelText(detail));
        updateDimensionHints(row);
        if (sourcePane && sourcePane->isVisible() && selectedSlotId != sourceListSlotId) {
            rebuildSourceList();
        }
    }
}

void ThemeCustomizerDialog::updateDimensionHints(const SlotRow *row)
{
    if (!dimensionLabel || !dimensionWarningLabel) {
        return;
    }

    QStringList parts;
    QString warning;
    if (row != nullptr) {
        const QSize recommended = row->slot.recommendedSize;
        const bool hasRecommended = recommended.isValid() && !recommended.isEmpty();
        bool scalable = false;
        bool hasRaster = false;
        QSize current;
        if (!row->previewPath.isEmpty()) {
            if (row->previewPath.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive)) {
                const QSvgRenderer renderer(row->previewPath);
                scalable = renderer.isValid();
            } else {
                QImageReader reader(row->previewPath);
                reader.setAutoTransform(true);
                const QSize size = reader.size();
                if (size.isValid() && !size.isEmpty()) {
                    current = size;
                    hasRaster = true;
                }
            }
        }
        if (hasRecommended) {
            parts.append(tr("Recommended %1 × %2").arg(recommended.width()).arg(recommended.height()));
        }
        if (scalable) {
            parts.append(tr("Scalable"));
        } else if (hasRaster) {
            parts.append(tr("Current %1 × %2").arg(current.width()).arg(current.height()));
        }
        if (row->slot.curated && hasRecommended && hasRaster) {
            const bool below = current.width() < recommended.width() || current.height() < recommended.height();
            const double currentAspect = static_cast<double>(current.width()) / current.height();
            const double recommendedAspect = static_cast<double>(recommended.width()) / recommended.height();
            const bool aspectMismatch = qAbs((currentAspect / recommendedAspect) - 1.0) > 0.05;
            if (below && aspectMismatch) {
                warning = tr("Below recommended size (%1 × %2); aspect ratio differs.")
                              .arg(recommended.width())
                              .arg(recommended.height());
            } else if (below) {
                warning = tr("Below recommended size (%1 × %2).").arg(recommended.width()).arg(recommended.height());
            } else if (aspectMismatch) {
                warning = tr("Aspect ratio differs from recommended (%1 × %2).")
                              .arg(recommended.width())
                              .arg(recommended.height());
            }
        }
    }

    dimensionLabel->setText(escapeLabelText(parts.join(QStringLiteral(" · "))));
    dimensionWarningLabel->setText(escapeLabelText(warning));
    dimensionWarningLabel->setToolTip(warning);
    dimensionWarningLabel->setAccessibleDescription(warning);
    const bool warningActive = !warning.isEmpty();
    if (dimensionWarningLabel->property("hasWarning").toBool() != warningActive) {
        dimensionWarningLabel->setProperty("hasWarning", warningActive);
        repolish(dimensionWarningLabel);
    }
    hasDimensionWarning = warningActive;
}

void ThemeCustomizerDialog::updateControlStates()
{
    if (!slotGrid || !groupRail || !searchEdit || !onlyOverriddenCheck || !cancelButton || !saveButton || !sourceList ||
        !useFromButton || !customImageButton || !resetSlotButton || !resetAllButton) {
        return;
    }
    const bool idle = !busy;
    const bool canMutate = mutationsEnabled();
    const SlotRow *row = selectedSlotRow();
    slotGrid->setEnabled(idle);
    groupRail->setEnabled(idle);
    searchEdit->setEnabled(idle);
    onlyOverriddenCheck->setEnabled(idle);
    cancelButton->setEnabled(idle);
    saveButton->setEnabled(idle && canMutate && sessionHasChanges());
    sourceList->setEnabled(idle && canMutate);
    useFromButton->setEnabled(idle && canMutate && row != nullptr);
    customImageButton->setEnabled(idle && canMutate && row != nullptr);
    resetSlotButton->setEnabled(idle && canMutate && row != nullptr && row->overridden);
    resetAllButton->setEnabled(idle && canMutate && anyOverridden());
}

void ThemeCustomizerDialog::updateDynamicProperties()
{
    setProperty("themeCustomizerOverlayState", overlayState);
    setProperty("themeCustomizerBusy", busy);
    setProperty("themeCustomizerHasError", persistentError != PersistentError::None);
    setProperty("themeCustomizerHasChanges", sessionHasChanges());
    setProperty("themeCustomizerHasDimensionWarning", hasDimensionWarning);
    setProperty("themeCustomizerSelectedGroup", searchMode ? QString() : selectedGroupId);
    setProperty("themeCustomizerSelectedSlot", selectedSlotId);
    setProperty("themeCustomizerSearchMode", searchMode);
}

void ThemeCustomizerDialog::updateOverlayState()
{
    if (!overlayBadge) {
        return;
    }
    const QString userDir = QDir(SettingsCache::instance().paths().getThemesPath()).absoluteFilePath(themeName);
    const QString bundledDir = QDir(ThemeManager::bundledThemesBasePath()).absoluteFilePath(themeName);
    QString text;
    if (QFileInfo(userDir).isDir()) {
        overlayState = QStringLiteral("user");
        text = tr("Your copy");
    } else if (QFileInfo(bundledDir).isDir()) {
        overlayState = QStringLiteral("bundled");
        text = tr("Bundled copy");
    } else {
        overlayState = QStringLiteral("none");
        text = tr("No bundled artwork");
    }
    overlayBadge->setText(text);
    overlayBadge->setAccessibleName(text);
    overlayBadge->setAccessibleDescription(text);
    overlayBadge->setProperty("overlayState", overlayState);
    repolish(overlayBadge);
}

void ThemeCustomizerDialog::updateTitleAndBadge()
{
    const QString title = tr("Customize Theme — %1").arg(themeName);
    setWindowTitle(title);
    if (titleLabel) {
        titleLabel->setText(escapeLabelText(title));
    }
    updateSaveDestinationLabel();
    updateOverlayState();
}

void ThemeCustomizerDialog::updateSaveDestinationLabel()
{
    if (!saveDestinationLabel) {
        return;
    }
    if (sessionStarted) {
        saveDestinationLabel->setText(escapeLabelText(tr("Saves to a new theme: %1").arg(suggestedNewThemeName())));
    } else {
        saveDestinationLabel->clear();
    }
}

void ThemeCustomizerDialog::setPersistentError(PersistentError error)
{
    persistentError = error;
    updateErrorLabel();
    updateDynamicProperties();
}

void ThemeCustomizerDialog::updateErrorLabel()
{
    if (!errorLabel) {
        return;
    }
    QString text;
    switch (persistentError) {
        case PersistentError::None:
            break;
        case PersistentError::SessionStartFailed:
            text = tr("Could not start a customization session. Changes are disabled.");
            break;
        case PersistentError::RestoreFailed:
            text = tr("Could not restore your previous files.");
            break;
    }
    const bool hasError = persistentError != PersistentError::None;
    errorLabel->setText(text);
    errorLabel->setToolTip(hasError ? text : QString());
    errorLabel->setAccessibleDescription(hasError ? text : QString());
    errorLabel->setProperty("hasError", hasError);
    QPalette labelPalette = errorLabel->palette();
    if (hasError && themeManager) {
        labelPalette.setColor(QPalette::WindowText, themeManager->appColor(AppColor::NegativeStrong));
    } else {
        labelPalette.setColor(QPalette::WindowText, qApp->palette().color(QPalette::WindowText));
    }
    errorLabel->setPalette(labelPalette);
}

void ThemeCustomizerDialog::refreshMutedLabel(QLabel *label)
{
    if (!label) {
        return;
    }
    QPalette labelPalette = label->palette();
    labelPalette.setColor(QPalette::WindowText, qApp->palette().color(QPalette::PlaceholderText));
    label->setPalette(labelPalette);
}

void ThemeCustomizerDialog::refreshChromePalettes()
{
    const QPalette base = qApp->palette();
    auto applyChrome = [&base](QWidget *widget, int darker) {
        if (!widget) {
            return;
        }
        QPalette palette = widget->palette();
        palette.setColor(QPalette::Window, base.color(QPalette::Window).darker(darker));
        widget->setPalette(palette);
        widget->update();
    };
    applyChrome(header, 108);
    applyChrome(previewStrip, 104);
    applyChrome(footer, 104);

    repolish(overlayBadge);
    repolish(selectionPreview);
    repolish(groupRail);
    repolish(sourceList);
    refreshMutedLabel(saveDestinationLabel);
    refreshMutedLabel(selectionDetail);
    refreshMutedLabel(dimensionLabel);
    refreshMutedLabel(sourceEmptyLabel);
    refreshMutedLabel(busyLabel);
    if (dimensionWarningLabel) {
        QPalette warningPalette = dimensionWarningLabel->palette();
        warningPalette.setColor(QPalette::WindowText, base.color(QPalette::WindowText));
        dimensionWarningLabel->setPalette(warningPalette);
    }
    updateErrorLabel();
}

void ThemeCustomizerDialog::updateBusyLabel()
{
    if (!busyLabel) {
        return;
    }
    const QString busyText = tr("Applying changes…");
    busyLabel->setMinimumWidth(busyLabel->fontMetrics().horizontalAdvance(busyText) + 8);
    busyLabel->setText(busy ? busyText : QString());
}

void ThemeCustomizerDialog::setBusy(bool busyValue)
{
    if (busy == busyValue) {
        updateBusyLabel();
        return;
    }
    busy = busyValue;
    updateBusyLabel();
    updateControlStates();
    updateDynamicProperties();
}

void ThemeCustomizerDialog::applyRefresh(int bits)
{
    if (!slotGrid || !slotModel) {
        return;
    }
    if (bits & RefreshCatalogue) {
        rebuildCatalogue();
        recomputeSlotRows();
        bits |= RefreshRail | RefreshModel;
    }
    if (bits & RefreshRail) {
        rebuildRail();
    }
    if (bits & RefreshLayout) {
        updateGridSize();
    }
    if (bits & RefreshChrome) {
        updateTitleAndBadge();
        updateErrorLabel();
        refreshChromePalettes();
    }
    if (bits & RefreshModel) {
        rebuildModel();
    }
    if ((bits & RefreshSource) && sourcePane && sourcePane->isVisible()) {
        rebuildSourceList();
    }
    updateControlStates();
    updateDynamicProperties();
    slotGrid->viewport()->update();
}

void ThemeCustomizerDialog::requestRefresh(int bits)
{
    if (closingAfterSave) {
        return;
    }
    pendingRefresh |= bits;
    if (refreshTimer && !refreshTimer->isActive()) {
        refreshTimer->start();
    }
}

void ThemeCustomizerDialog::onRefreshTimeout()
{
    if (closingAfterSave) {
        return;
    }
    int bits = pendingRefresh;
    pendingRefresh = 0;
    if (busy) {
        pendingRefresh |= bits;
        return;
    }
    if (pendingRetarget) {
        pendingRetarget = false;
        applyRetargetState();
        bits |= RefreshAll;
    }
    applyRefresh(bits);
}

void ThemeCustomizerDialog::applyRetargetState()
{
    if (sessionStarted && overlay) {
        if (!overlay->restoreSession()) {
            setPersistentError(PersistentError::RestoreFailed);
            clearPreviewCache();
            showWarning(tr("Cancel failed"), tr("Could not restore your previous files."));
            return;
        }
        sessionStarted = false;
        clearPreviewCache();
    }
    if (overlay) {
        overlay->endSession();
    }
    sessionStarted = false;
    themeName = SettingsCache::instance().getThemeName();
    overlayDirPath = QDir(SettingsCache::instance().paths().getThemesPath()).absoluteFilePath(themeName);
    overlay = std::make_unique<ThemeOverlay>(overlayDirPath, ThemeManager::themeDirsFor(themeName));
    writableDirEnsured = false;
    sessionStarted = overlay->beginSession();
    persistentError = sessionStarted ? PersistentError::None : PersistentError::SessionStartFailed;
    closeSourcePane(false);
    {
        QSignalBlocker blocker(searchEdit);
        searchEdit->clear();
    }
    searchMode = false;
    selectedGroupId = QStringLiteral("cardback");
    selectedSlotId = QStringLiteral("cardback");
    moreArtworkExpanded = false;
    clearPreviewCache();
}

void ThemeCustomizerDialog::updateTabOrder()
{
    if (!groupRail || !searchEdit || !onlyOverriddenCheck || !slotGrid || !useFromButton || !customImageButton ||
        !sourceList || !resetSlotButton || !resetAllButton || !cancelButton || !saveButton) {
        return;
    }
    QWidget *previous = groupRail;
    const QList<QWidget *> chain = {searchEdit, onlyOverriddenCheck, slotGrid,       useFromButton, customImageButton,
                                    sourceList, resetSlotButton,     resetAllButton, cancelButton,  saveButton};
    for (QWidget *widget : chain) {
        QWidget::setTabOrder(previous, widget);
        previous = widget;
    }
}

void ThemeCustomizerDialog::onGridActivated(const QModelIndex &index)
{
    if (busy || !mutationsEnabled() || !index.isValid()) {
        return;
    }
    const QString slotId = index.data(ThemeSlotCardDelegate::SlotIdRole).toString();
    if (slotId.isEmpty()) {
        return;
    }
    if (slotId != selectedSlotId) {
        selectedSlotId = slotId;
        updateSelectionUi();
        updateControlStates();
        updateDynamicProperties();
    }
    openSourcePane(slotGrid, true);
}

void ThemeCustomizerDialog::onUseFromToggled(bool checked)
{
    if (checked) {
        openSourcePane(useFromButton, false);
    } else {
        closeSourcePane(true);
    }
}

void ThemeCustomizerDialog::openSourcePane(QWidget *anchor, bool focusSourceList)
{
    if (busy || !mutationsEnabled() || selectedSlotId.isEmpty()) {
        if (useFromButton) {
            QSignalBlocker blocker(useFromButton);
            useFromButton->setChecked(false);
        }
        return;
    }
    sourcePaneAnchor = anchor;
    if (useFromButton) {
        QSignalBlocker blocker(useFromButton);
        useFromButton->setChecked(true);
    }
    sourcePane->setVisible(true);
    if (slotGrid) {
        static_cast<ThemeSlotGrid *>(slotGrid)->scheduleLayout();
    }
    rebuildSourceList();
    updateTabOrder();
    if (focusSourceList) {
        sourceList->setFocus();
    }
}

void ThemeCustomizerDialog::closeSourcePane(bool restoreFocusToAnchor)
{
    if (!sourcePane) {
        return;
    }
    const bool wasVisible = sourcePane->isVisible();
    if (useFromButton) {
        QSignalBlocker blocker(useFromButton);
        useFromButton->setChecked(false);
    }
    sourcePane->setVisible(false);
    if (slotGrid) {
        static_cast<ThemeSlotGrid *>(slotGrid)->scheduleLayout();
    }
    if (sourceList) {
        sourceList->clear();
    }
    sourceListSlotId.clear();
    if (sourceEmptyLabel) {
        sourceEmptyLabel->setVisible(false);
    }
    if (wasVisible && restoreFocusToAnchor) {
        QWidget *target = sourcePaneAnchor ? sourcePaneAnchor.data() : static_cast<QWidget *>(slotGrid);
        if (target) {
            target->setFocus();
        }
    }
    updateTabOrder();
}

void ThemeCustomizerDialog::rebuildSourceList()
{
    if (!sourceList || !sourceEmptyLabel) {
        return;
    }
    sourceList->clear();
    sourceListSlotId = selectedSlotId;
    if (selectedSlotId.isEmpty() || themeManager == nullptr) {
        sourceEmptyLabel->setVisible(true);
        return;
    }
    const QStringList sourceThemes = themeManager->getAvailableThemes().keys();
    for (const QString &sourceTheme : sourceThemes) {
        if (sourceTheme == themeName) {
            continue;
        }
        const QStringList dirs = ThemeManager::themeDirsFor(sourceTheme);
        if (dirs.isEmpty()) {
            continue;
        }
        ThemeAssetCatalogue sourceCatalogue(dirs);
        const QStringList files = sourceCatalogue.filesFor(selectedSlotId);
        if (files.isEmpty()) {
            continue;
        }
        auto *item = new QListWidgetItem(sourceTheme, sourceList);
        item->setData(Qt::UserRole, files);
    }
    sourceEmptyLabel->setVisible(sourceList->count() == 0);
    sourceList->clearSelection();
}

void ThemeCustomizerDialog::onSourceChosen(int row)
{
    if (busy || !mutationsEnabled() || !overlay || selectedSlotId.isEmpty()) {
        return;
    }
    if (row < 0 || row >= sourceList->count()) {
        return;
    }
    QListWidgetItem *item = sourceList->item(row);
    if (item == nullptr) {
        return;
    }
    const QStringList files = item->data(Qt::UserRole).toStringList();
    if (files.isEmpty()) {
        return;
    }
    const QString sourceTheme = item->text();
    bool confirmed = false;
    const QStringList conflicts = overlay->conflictsForPort(selectedSlotId);
    if (!conflicts.isEmpty()) {
        if (!confirmReplaceConflicts(selectedSlotId, conflicts)) {
            sourceList->setFocus();
            return;
        }
        confirmed = true;
    }
    startPort(selectedSlotId, files, confirmed, sourceTheme);
}

void ThemeCustomizerDialog::onCustomImageClicked()
{
    if (busy || !mutationsEnabled() || !overlay || selectedSlotId.isEmpty()) {
        if (customImageButton) {
            customImageButton->setFocus();
        }
        return;
    }
    if (selectedSlotRow() == nullptr) {
        if (customImageButton) {
            customImageButton->setFocus();
        }
        return;
    }

    QFileDialog dlg(this, tr("Use custom image"));
    dlg.setObjectName(QStringLiteral("themeCustomizerImageFileDialog"));
    dlg.setOption(QFileDialog::DontUseNativeDialog, true);
    dlg.setFileMode(QFileDialog::ExistingFile);
    dlg.setAcceptMode(QFileDialog::AcceptOpen);
    dlg.setNameFilter(tr("Images (*.png *.jpg *.jpeg *.svg)"));
    dlg.setDirectory(lastImageDirectory.isEmpty() ? QDir::homePath() : lastImageDirectory);
    if (dlg.exec() != QDialog::Accepted) {
        if (customImageButton) {
            customImageButton->setFocus();
        }
        return;
    }

    const QString selected = dlg.selectedFiles().value(0);
    if (selected.isEmpty()) {
        if (customImageButton) {
            customImageButton->setFocus();
        }
        return;
    }

    const QFileInfo info(selected);
    if (!isSupportedImageExtension(info.suffix())) {
        showWarning(tr("Import failed"), tr("Unsupported image format. Use PNG, JPEG or SVG."));
        if (customImageButton) {
            customImageButton->setFocus();
        }
        return;
    }

    bool readable = false;
    if (info.suffix().compare(QStringLiteral("svg"), Qt::CaseInsensitive) == 0) {
        QSvgRenderer renderer(selected);
        readable = renderer.isValid();
    } else {
        QImageReader reader(selected);
        reader.setDecideFormatFromContent(true);
        reader.setAutoTransform(true);
        readable = reader.canRead() && reader.size().isValid() && !reader.size().isEmpty();
    }
    if (!readable) {
        showWarning(tr("Import failed"), tr("Could not read the selected image."));
        if (customImageButton) {
            customImageButton->setFocus();
        }
        return;
    }

    bool confirmed = false;
    const QStringList conflicts = overlay->conflictsForPort(selectedSlotId);
    if (!conflicts.isEmpty()) {
        if (!confirmReplaceConflicts(selectedSlotId, conflicts)) {
            if (customImageButton) {
                customImageButton->setFocus();
            }
            return;
        }
        confirmed = true;
    }
    startImportImage(selectedSlotId, selected, confirmed);
}

void ThemeCustomizerDialog::startImportImage(const QString &slotId, const QString &sourceFile, bool confirmed)
{
    if (busy || !mutationsEnabled() || slotId.isEmpty() || sourceFile.isEmpty()) {
        return;
    }
    setBusy(true);
    QTimer::singleShot(0, this,
                       [this, slotId, sourceFile, confirmed] { runImportImage(slotId, sourceFile, confirmed); });
}

void ThemeCustomizerDialog::runImportImage(const QString &slotId, const QString &sourceFile, bool confirmed)
{
    BusyCursorGuard cursor;
    bool ok = true;
    if (!writableDirEnsured) {
        const QString dir = ThemeManager::writableThemeDir(themeName);
        writableDirEnsured = true;
        if (dir.isEmpty()) {
            ok = false;
        }
    }
    if (ok) {
        ok = overlay && overlay->importSlotImage(slotId, sourceFile, confirmed);
    }
    if (themeManager) {
        themeManager->reloadCurrentTheme();
    }
    clearPreviewCache();
    setBusy(false);
    if (ok) {
        lastImageDirectory = QFileInfo(sourceFile).absolutePath();
        setPersistentError(PersistentError::None);
        closeSourcePane(false);
        if (slotGrid) {
            slotGrid->setFocus();
        }
    } else {
        showWarning(tr("Import failed"), tr("Could not import this image."));
        if (customImageButton) {
            customImageButton->setFocus();
        }
    }
    requestRefresh(RefreshAll);
}

bool ThemeCustomizerDialog::confirmReplaceConflicts(const QString &slotId, const QStringList &conflicts)
{
    QStringList relativePaths;
    for (const QString &path : conflicts) {
        relativePaths.append(overlayDirPath.isEmpty() ? path : QDir(overlayDirPath).relativeFilePath(path));
    }
    const QString body =
        tr("This theme already has files for “%1”:\n%2\n\nReplacing them saves a .bak copy of files that existed "
           "before you opened this dialog.")
            .arg(slotLabel(slotId), relativePaths.join(QLatin1Char('\n')));
    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(tr("Replace existing files?"));
    box.setTextFormat(Qt::PlainText);
    box.setText(body);
    QPushButton *replaceButton = box.addButton(tr("Replace"), QMessageBox::DestructiveRole);
    QPushButton *cancelButton = box.addButton(tr("Cancel"), QMessageBox::RejectRole);
    box.setDefaultButton(cancelButton);
    box.setEscapeButton(cancelButton);
    box.exec();
    return box.clickedButton() == replaceButton;
}

bool ThemeCustomizerDialog::confirmResetAll()
{
    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(tr("Reset all artwork?"));
    box.setTextFormat(Qt::PlainText);
    box.setText(tr("Remove all custom files for this theme and restore its default artwork?"));
    QPushButton *resetButton = box.addButton(tr("Reset all"), QMessageBox::DestructiveRole);
    QPushButton *cancelButton = box.addButton(tr("Cancel"), QMessageBox::RejectRole);
    box.setDefaultButton(cancelButton);
    box.setEscapeButton(cancelButton);
    box.exec();
    return box.clickedButton() == resetButton;
}

void ThemeCustomizerDialog::showWarning(const QString &title, const QString &body)
{
    showWarningMessage(this, title, body);
}

void ThemeCustomizerDialog::onResetSlotClicked()
{
    if (busy || !mutationsEnabled() || !overlay || selectedSlotId.isEmpty()) {
        return;
    }
    const SlotRow *row = selectedSlotRow();
    if (row == nullptr || !row->overridden) {
        return;
    }
    startResetSlot(selectedSlotId);
}

void ThemeCustomizerDialog::startResetSlot(const QString &slotId)
{
    if (busy) {
        return;
    }
    setBusy(true);
    QTimer::singleShot(0, this, [this, slotId] { runResetSlot(slotId); });
}

void ThemeCustomizerDialog::runResetSlot(const QString &slotId)
{
    BusyCursorGuard cursor;
    const bool ok = overlay && overlay->resetSlot(slotId);
    if (themeManager) {
        themeManager->reloadCurrentTheme();
    }
    clearPreviewCache();
    setBusy(false);
    if (ok) {
        setPersistentError(PersistentError::None);
    } else {
        showWarning(tr("Reset failed"), tr("Could not reset this artwork to the theme default."));
    }
    requestRefresh(RefreshAll);
}

void ThemeCustomizerDialog::onResetAllClicked()
{
    if (busy || !mutationsEnabled() || !overlay || !anyOverridden()) {
        return;
    }
    if (!confirmResetAll()) {
        return;
    }
    startResetAll();
}

void ThemeCustomizerDialog::startResetAll()
{
    if (busy) {
        return;
    }
    setBusy(true);
    QTimer::singleShot(0, this, [this] { runResetAll(); });
}

void ThemeCustomizerDialog::runResetAll()
{
    BusyCursorGuard cursor;
    const bool ok = overlay && overlay->resetAll();
    if (themeManager) {
        themeManager->reloadCurrentTheme();
    }
    clearPreviewCache();
    setBusy(false);
    if (ok) {
        setPersistentError(PersistentError::None);
    } else {
        showWarning(tr("Reset failed"), tr("Could not reset all artwork to the theme default."));
    }
    requestRefresh(RefreshAll);
}

void ThemeCustomizerDialog::startPort(const QString &slotId,
                                      const QStringList &files,
                                      bool confirmed,
                                      const QString &sourceTheme)
{
    if (busy || !mutationsEnabled()) {
        return;
    }
    setBusy(true);
    QTimer::singleShot(
        0, this, [this, slotId, files, confirmed, sourceTheme] { runPort(slotId, files, confirmed, sourceTheme); });
}

void ThemeCustomizerDialog::runPort(const QString &slotId,
                                    const QStringList &files,
                                    bool confirmed,
                                    const QString &sourceTheme)
{
    BusyCursorGuard cursor;
    bool ok = true;
    if (!writableDirEnsured) {
        const QString dir = ThemeManager::writableThemeDir(themeName);
        writableDirEnsured = true;
        if (dir.isEmpty()) {
            ok = false;
        }
    }
    if (ok) {
        ok = overlay && overlay->portSlot(slotId, files, confirmed);
    }
    if (themeManager) {
        themeManager->reloadCurrentTheme();
    }
    clearPreviewCache();
    setBusy(false);
    if (ok) {
        setPersistentError(PersistentError::None);
        closeSourcePane(false);
        slotGrid->setFocus();
    } else {
        showWarning(tr("Copy failed"), tr("Could not copy this artwork from %1.").arg(sourceTheme));
        if (sourcePane->isVisible()) {
            sourceList->setFocus();
        } else {
            slotGrid->setFocus();
        }
    }
    requestRefresh(RefreshAll);
}

void ThemeCustomizerDialog::onSave()
{
    if (busy || !mutationsEnabled() || !sessionHasChanges()) {
        return;
    }
    const QString newName = runSaveNamePrompt();
    if (newName.isEmpty()) {
        if (saveButton) {
            saveButton->setFocus();
        }
        return;
    }
    startSave(newName);
}

QString ThemeCustomizerDialog::runSaveNamePrompt()
{
    const QString themesPath = SettingsCache::instance().paths().getThemesPath();
    const QString sourceTheme = themeName;
    const QString suggested = suggestedNewThemeName();

    constexpr int SAVE_DIALOG_MIN_WIDTH = 420;
    constexpr int SAVE_DIALOG_MARGIN = 12;

    QDialog dialog(this);
    dialog.setObjectName(QStringLiteral("themeCustomizerNewThemeDialog"));
    dialog.setWindowTitle(tr("Save as new theme"));
    dialog.setModal(true);
    dialog.setMinimumWidth(SAVE_DIALOG_MIN_WIDTH);

    auto *layout = QtUtils::makeLayout<QVBoxLayout>(&dialog, 8, SAVE_DIALOG_MARGIN);

    auto *nameLabel = new QLabel(tr("Theme name"), &dialog);
    nameLabel->setTextFormat(Qt::PlainText);
    auto *nameEdit = new QLineEdit(suggested, &dialog);
    nameEdit->setObjectName(QStringLiteral("themeCustomizerNewThemeNameEdit"));
    nameLabel->setBuddy(nameEdit);
    layout->addWidget(nameLabel);
    layout->addWidget(nameEdit);

    auto *destinationLabel = new QLabel(&dialog);
    destinationLabel->setObjectName(QStringLiteral("themeCustomizerNewThemeDestinationLabel"));
    destinationLabel->setTextFormat(Qt::PlainText);
    destinationLabel->setWordWrap(true);
    layout->addWidget(destinationLabel);

    auto *sourceNote = new QLabel(tr("Your current theme stays unchanged."), &dialog);
    sourceNote->setObjectName(QStringLiteral("themeCustomizerNewThemeSourceNoteLabel"));
    sourceNote->setTextFormat(Qt::PlainText);
    sourceNote->setWordWrap(true);
    QPalette sourceNotePalette = sourceNote->palette();
    sourceNotePalette.setColor(QPalette::WindowText, qApp->palette().color(QPalette::PlaceholderText));
    sourceNote->setPalette(sourceNotePalette);
    layout->addWidget(sourceNote);

    auto *errorLabel = new QLabel(&dialog);
    errorLabel->setObjectName(QStringLiteral("themeCustomizerNewThemeErrorLabel"));
    errorLabel->setTextFormat(Qt::PlainText);
    errorLabel->setWordWrap(true);
    errorLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    const int errorTextWidth = SAVE_DIALOG_MIN_WIDTH - 2 * SAVE_DIALOG_MARGIN - 2;
    errorLabel->setFixedHeight(reservedSaveErrorHeight(errorLabel->fontMetrics(), errorTextWidth) + 2);
    errorLabel->setProperty("hasError", false);
    layout->addWidget(errorLabel);

    auto *buttonRow = QtUtils::makeLayout<QHBoxLayout>(nullptr, 8, 0);
    buttonRow->addStretch(1);
    auto *createButton = new QPushButton(tr("&Create"), &dialog);
    createButton->setObjectName(QStringLiteral("themeCustomizerNewThemeCreateButton"));
    createButton->setDefault(true);
    createButton->setAutoDefault(true);
    auto *cancelButton = new QPushButton(tr("Cancel"), &dialog);
    cancelButton->setObjectName(QStringLiteral("themeCustomizerNewThemeCancelButton"));
    cancelButton->setDefault(false);
    cancelButton->setAutoDefault(false);
    buttonRow->addWidget(createButton);
    buttonRow->addWidget(cancelButton);
    layout->addLayout(buttonRow);

    auto existingThemeNames = [this, &themesPath] {
        QStringList names;
        if (themeManager) {
            names = themeManager->getAvailableThemes().keys();
        }
        const QStringList entries = QDir(themesPath).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
        for (const QString &entry : entries) {
            if (!names.contains(entry)) {
                names.append(entry);
            }
        }
        return names;
    };

    auto updateState = [&] {
        const QString trimmed = nameEdit->text().trimmed();
        const QString destinationPath =
            trimmed.isEmpty() ? QDir(themesPath).absolutePath() : QDir(themesPath).absoluteFilePath(trimmed);
        const QString destinationText = tr("Creates: %1").arg(QDir::toNativeSeparators(destinationPath));
        destinationLabel->setText(destinationText);
        destinationLabel->setToolTip(destinationText);

        const ThemeNameValidation validation = validateThemeName(nameEdit->text(), existingThemeNames());
        errorLabel->setText(validation.error);
        errorLabel->setToolTip(validation.error);
        errorLabel->setAccessibleDescription(validation.error);
        const bool hasError = !validation.error.isEmpty();
        const bool hadError = errorLabel->property("hasError").toBool();
        errorLabel->setProperty("hasError", hasError);
        if (hadError != hasError) {
            repolish(errorLabel);
        }
        QPalette errorPalette = errorLabel->palette();
        if (hasError && themeManager) {
            errorPalette.setColor(QPalette::WindowText, themeManager->appColor(AppColor::NegativeStrong));
        } else {
            errorPalette.setColor(QPalette::WindowText, qApp->palette().color(QPalette::WindowText));
        }
        errorLabel->setPalette(errorPalette);
        createButton->setEnabled(!hasError);
    };

    QObject::connect(nameEdit, &QLineEdit::textChanged, &dialog, [&updateState] { updateState(); });
    QObject::connect(createButton, &QPushButton::clicked, &dialog, [&] {
        updateState();
        const ThemeNameValidation validation = validateThemeName(nameEdit->text(), existingThemeNames());
        if (!validation.error.isEmpty()) {
            nameEdit->setFocus();
            return;
        }
        if (SettingsCache::instance().getThemeName() != sourceTheme) {
            showWarningMessage(&dialog, tr("Save failed"),
                               tr("The active theme changed before the new theme was created."));
            dialog.reject();
            return;
        }
        dialog.accept();
    });
    QObject::connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);

    QWidget::setTabOrder(nameEdit, createButton);
    QWidget::setTabOrder(createButton, cancelButton);

    updateState();
    nameEdit->setFocus();
    nameEdit->selectAll();
    QTimer::singleShot(0, &dialog, [nameEdit] {
        nameEdit->setFocus();
        nameEdit->selectAll();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return {};
    }
    return nameEdit->text().trimmed();
}

void ThemeCustomizerDialog::startSave(const QString &newName)
{
    if (busy || !mutationsEnabled() || newName.isEmpty()) {
        return;
    }
    setBusy(true);
    QTimer::singleShot(0, this, [this, newName] { runSave(newName); });
}

void ThemeCustomizerDialog::runSave(const QString &newName)
{
    BusyCursorGuard cursor;
    const QString destination = QDir(SettingsCache::instance().paths().getThemesPath()).absoluteFilePath(newName);
    if (QFileInfo::exists(destination) || SettingsCache::instance().getThemeName() != themeName) {
        setBusy(false);
        showWarning(tr("Save failed"), tr("The active theme changed before the new theme was created."));
        if (saveButton) {
            saveButton->setFocus();
        }
        requestRefresh(RefreshAll);
        return;
    }

    const bool copied = ThemeOverlay::materializeTheme(ThemeManager::themeDirsFor(themeName), destination);
    if (!copied) {
        QDir(destination).removeRecursively();
        setBusy(false);
        showWarning(tr("Save failed"), tr("Could not create the new theme “%1”.").arg(newName));
        if (saveButton) {
            saveButton->setFocus();
        }
        requestRefresh(RefreshAll);
        return;
    }

    const bool restored = overlay && overlay->restoreSession();
    if (!restored) {
        QDir(destination).removeRecursively();
        if (themeManager) {
            themeManager->reloadCurrentTheme();
        }
        clearPreviewCache();
        setPersistentError(PersistentError::RestoreFailed);
        setBusy(false);
        showWarning(tr("Save failed"), tr("Could not restore your previous files."));
        if (saveButton) {
            saveButton->setFocus();
        }
        requestRefresh(RefreshAll);
        return;
    }

    sessionStarted = false;
    closingAfterSave = true;
    if (overlay) {
        overlay->endSession();
    }
    clearPreviewCache();
    setBusy(false);
    SettingsCache::instance().setThemeName(newName);
    accept();
}

bool ThemeCustomizerDialog::performCancel()
{
    if (cancelInProgress || busy) {
        return false;
    }
    cancelInProgress = true;
    bool ok = true;
    if (sessionStarted && overlay) {
        if (!overlay->restoreSession()) {
            ok = false;
            setPersistentError(PersistentError::RestoreFailed);
            if (themeManager) {
                themeManager->reloadCurrentTheme();
            }
            clearPreviewCache();
            requestRefresh(RefreshAll);
            showWarning(tr("Cancel failed"), tr("Could not restore your previous files."));
        } else {
            sessionStarted = false;
            setPersistentError(PersistentError::None);
            if (themeManager) {
                themeManager->reloadCurrentTheme();
            }
            clearPreviewCache();
        }
    }
    cancelInProgress = false;
    return ok;
}

void ThemeCustomizerDialog::cancelAndClose()
{
    if (busy || cancelInProgress) {
        return;
    }
    if (!performCancel()) {
        return;
    }
    QDialog::reject();
}

void ThemeCustomizerDialog::reject()
{
    if (busy) {
        return;
    }
    if (sourcePane && sourcePane->isVisible()) {
        closeSourcePane(true);
        return;
    }
    cancelAndClose();
}

void ThemeCustomizerDialog::closeEvent(QCloseEvent *event)
{
    if (busy || cancelInProgress) {
        event->ignore();
        return;
    }
    if (!performCancel()) {
        event->ignore();
        return;
    }
    event->accept();
}

void ThemeCustomizerDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    if (!initialFocusDone) {
        initialFocusDone = true;
        QTimer::singleShot(0, this, [this] {
            if (slotModel && slotModel->rowCount() > 0) {
                const QModelIndex first = slotModel->index(0, 0);
                if (slotGrid->currentIndex() != first) {
                    rebuildingModel = true;
                    slotGrid->setCurrentIndex(first);
                    if (slotGrid->selectionModel()) {
                        slotGrid->selectionModel()->select(first, QItemSelectionModel::ClearAndSelect);
                    }
                    rebuildingModel = false;
                    selectedSlotId = first.data(ThemeSlotCardDelegate::SlotIdRole).toString();
                    updateSelectionUi();
                    updateControlStates();
                    updateDynamicProperties();
                }
            }
            if (slotGrid) {
                slotGrid->setFocus();
            }
        });
    }
}

void ThemeCustomizerDialog::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::PaletteChange) {
        QTimer::singleShot(0, this, &ThemeCustomizerDialog::refreshChromePalettes);
    }
    QDialog::changeEvent(event);
}

void ThemeCustomizerDialog::onExternalThemeChanged()
{
    if (closingAfterSave || SettingsCache::instance().getThemeName() == themeName) {
        return;
    }
    pendingRetarget = true;
    if (!busy) {
        requestRefresh(RefreshAll);
    }
}

void ThemeCustomizerDialog::onThemeReloaded()
{
    if (closingAfterSave) {
        return;
    }
    clearPreviewCache();
    requestRefresh(RefreshCatalogue | RefreshRail | RefreshModel | RefreshChrome | RefreshSource | RefreshLayout);
}

void ThemeCustomizerDialog::onPaletteChanged()
{
    if (closingAfterSave) {
        return;
    }
    clearPreviewCache();
    requestRefresh(RefreshChrome | RefreshModel);
}

void ThemeCustomizerDialog::onFontsChanged()
{
    if (closingAfterSave) {
        return;
    }
    requestRefresh(RefreshLayout | RefreshChrome);
}

QPixmap ThemeCustomizerDialog::loadPreviewPixmap(const QString &previewPath, const QSize &logicalSize, qreal dpr)
{
    if (previewPath.isEmpty()) {
        return {};
    }
    const qreal ratio = dpr > 0.0 ? dpr : 1.0;
    const QSize targetPixelSize(qMax(1, qRound(logicalSize.width() * ratio)),
                                qMax(1, qRound(logicalSize.height() * ratio)));
    const QString key = previewPath + QLatin1Char('|') + QString::number(targetPixelSize.width()) + QLatin1Char('x') +
                        QString::number(targetPixelSize.height());
    const auto cached = previewCache.constFind(key);
    if (cached != previewCache.constEnd()) {
        return cached.value();
    }
    QPixmap pixmap = renderPreview(previewPath, targetPixelSize, ratio);
    if (!pixmap.isNull()) {
        pixmap.setDevicePixelRatio(ratio);
    }
    previewCache.insert(key, pixmap);
    return pixmap;
}

QPixmap ThemeCustomizerDialog::renderPreview(const QString &previewPath, const QSize &targetPixelSize, qreal dpr) const
{
    const bool isSvg = previewPath.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive);
    if (isSvg) {
        const QPixmap sentinel =
            loadSentinelSvgPixmap(previewPath, IconTint(QPalette::WindowText), targetPixelSize, IconStyle::Line);
        if (!sentinel.isNull()) {
            return sentinel;
        }
        QSvgRenderer renderer(previewPath);
        if (!renderer.isValid()) {
            return {};
        }
        QImage image(targetPixelSize, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        const QSize defaultSize = renderer.defaultSize();
        if (defaultSize.isValid() && !defaultSize.isEmpty()) {
            const qreal scale = qMin(static_cast<qreal>(targetPixelSize.width()) / defaultSize.width(),
                                     static_cast<qreal>(targetPixelSize.height()) / defaultSize.height());
            const QSize scaled(qRound(defaultSize.width() * scale), qRound(defaultSize.height() * scale));
            const QRect target((targetPixelSize.width() - scaled.width()) / 2,
                               (targetPixelSize.height() - scaled.height()) / 2, scaled.width(), scaled.height());
            renderer.render(&painter, QRectF(target));
        } else {
            renderer.render(&painter, QRectF(QPointF(0, 0), QSizeF(targetPixelSize)));
        }
        painter.end();
        QPixmap pixmap = QPixmap::fromImage(image);
        if (!pixmap.isNull()) {
            pixmap.setDevicePixelRatio(dpr);
        }
        return pixmap;
    }

    QImageReader reader(previewPath);
    reader.setAutoTransform(true);
    QImage image = reader.read();
    if (image.isNull()) {
        return {};
    }
    image = image.scaled(targetPixelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QPixmap pixmap = QPixmap::fromImage(image);
    if (!pixmap.isNull()) {
        pixmap.setDevicePixelRatio(dpr);
    }
    return pixmap;
}

void ThemeCustomizerDialog::clearPreviewCache()
{
    previewCache.clear();
}

void ThemeCustomizerDialog::retranslateUi()
{
    updateTitleAndBadge();
    updateErrorLabel();
    if (searchEdit) {
        const QString searchText = tr("Search artwork");
        searchEdit->setPlaceholderText(searchText);
        searchEdit->setAccessibleName(searchText);
        searchEdit->setAccessibleDescription(searchText);
    }
    if (onlyOverriddenCheck) {
        onlyOverriddenCheck->setText(tr("&Only overridden"));
    }
    if (useFromButton) {
        useFromButton->setText(tr("&Use from…"));
    }
    if (resetSlotButton) {
        resetSlotButton->setText(tr("Reset to theme &default"));
    }
    if (resetAllButton) {
        resetAllButton->setText(tr("Reset &all…"));
    }
    if (cancelButton) {
        cancelButton->setText(tr("&Cancel"));
    }
    if (saveButton) {
        saveButton->setText(tr("&Save as new theme…"));
        saveButton->setAccessibleName(tr("Save as new theme…"));
    }
    if (sourceHeading) {
        sourceHeading->setText(tr("Use from…"));
    }
    if (customImageButton) {
        customImageButton->setText(tr("Use custom &image…"));
        customImageButton->setAccessibleName(tr("Use custom image…"));
        customImageButton->setAccessibleDescription(tr("Use custom image…"));
    }
    if (sourceEmptyLabel) {
        sourceEmptyLabel->setText(tr("No other theme provides this artwork. Use a custom image instead."));
    }
    if (sourceList) {
        sourceList->setAccessibleName(tr("Use from…"));
    }
    updateBusyLabel();
    applyRefresh(RefreshAll);
}
