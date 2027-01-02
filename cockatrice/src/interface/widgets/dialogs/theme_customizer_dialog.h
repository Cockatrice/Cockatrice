/**
 * @file theme_customizer_dialog.h
 * @ingroup Dialogs
 */

#ifndef THEME_CUSTOMIZER_DIALOG_H
#define THEME_CUSTOMIZER_DIALOG_H

#include "../../theme_asset_catalogue.h"
#include "../../theme_overlay.h"
#include "theme_customizer_slot_delegate.h"

#include <QDialog>
#include <QHash>
#include <QList>
#include <QPixmap>
#include <QPointer>
#include <QSize>
#include <QString>
#include <QStringList>
#include <libcockatrice/utility/macros.h>
#include <memory>
#include <qtmetamacros.h>

class QCheckBox;
class QCloseEvent;
class QEvent;
class QLabel;
class QLineEdit;
class QListView;
class QListWidget;
class QListWidgetItem;
class QModelIndex;
class QPushButton;
class QShowEvent;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;

/**
 * @brief Modeless Customize Theme dialog: browse, preview and port theme artwork.
 *
 * Owns the active theme's overlay session, catalogue, cached preview pixmaps and
 * all filesystem work. Views and the slot delegate only render state and report
 * intent; every mutation reloads the live theme through ThemeManager.
 */
class ThemeCustomizerDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ThemeCustomizerDialog(QWidget *parent = nullptr);
    ~ThemeCustomizerDialog() override;

    /**
     * @brief Opens the single Customize Theme dialog for the active theme.
     *
     * Finds an existing direct child dialog of @p host's window and raises it;
     * otherwise creates a new dialog parented to the top-level host window.
     */
    static ThemeCustomizerDialog *openForCurrentTheme(QWidget *host);

    void retranslateUi();

protected:
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void reject() override;
    void showEvent(QShowEvent *event) override;

private:
    /// Persistent error currently shown in the reserved error line.
    enum class PersistentError
    {
        None,
        SessionStartFailed,
        RestoreFailed,
    };

    /// Coalesced deferred-refresh scopes.
    enum RefreshBit
    {
        RefreshCatalogue = 1 << 0,
        RefreshRail = 1 << 1,
        RefreshModel = 1 << 2,
        RefreshChrome = 1 << 3,
        RefreshSource = 1 << 4,
        RefreshLayout = 1 << 5,
    };
    static constexpr int RefreshAll =
        RefreshCatalogue | RefreshRail | RefreshModel | RefreshChrome | RefreshSource | RefreshLayout;

    /// One catalogue slot row with resolved preview, override and scheme state.
    struct SlotRow
    {
        ThemeAssetSlot slot;
        bool overridden = false;
        bool missing = false;
        ThemeSlotCardDelegate::SchemeOnly schemeOnly = ThemeSlotCardDelegate::SchemeOnly::None;
        QString previewPath;
        QString groupLabel;
    };

    class SlotModel;

    // Construction and refresh
    void setupUi();
    void connectSignals();
    void initializeThemeSession();
    void rebuildCatalogue();
    void recomputeSlotRows();
    void rebuildRail();
    void rebuildModel();
    void updateGridSize();
    void refreshChromePalettes();
    void refreshMutedLabel(QLabel *label);
    void updateErrorLabel();
    void updateTitleAndBadge();
    void updateSaveDestinationLabel();
    void updateOverlayState();
    void updateSelectionUi();
    void updateDimensionHints(const SlotRow *row);
    void updateControlStates();
    void updateDynamicProperties();
    void applyRefresh(int bits);
    void requestRefresh(int bits);
    void onRefreshTimeout();
    void applyRetargetState();
    void updateTabOrder();
    void updateGridTitle();
    void updateEmptyLabel();
    void updateBusyLabel();

    // Theme helpers
    QStringList activeSearchDirs() const;
    QString groupDisplayName(const QString &groupId) const;
    QString emptyStateText() const;
    QString slotLabel(const QString &slotId) const;
    ThemeSlotCardDelegate::SchemeOnly schemeOnlyFor(const QString &slotId, const QStringList &files) const;
    const SlotRow *selectedSlotRow() const;
    bool anyOverridden() const;
    bool mutationsEnabled() const;
    bool sessionHasChanges() const;
    QString suggestedNewThemeName() const;
    bool themeNameCollision(const QString &name) const;
    void setBusy(bool busyValue);
    void setPersistentError(PersistentError error);
    void showWarning(const QString &title, const QString &body);

    // Preview cache
    QPixmap loadPreviewPixmap(const QString &previewPath, const QSize &logicalSize, qreal dpr);
    QPixmap renderPreview(const QString &previewPath, const QSize &targetPixelSize, qreal dpr) const;
    void clearPreviewCache();

    // Slots, search and rail
    void onGridCurrentRowChanged(const QModelIndex &current, const QModelIndex &previous);
    void onGridActivated(const QModelIndex &index);
    void onSearchTextChanged();
    void onOnlyOverriddenToggled(bool checked);
    void onRailGroupActivated(QTreeWidgetItem *item);

    // Source pane
    void openSourcePane(QWidget *anchor, bool focusSourceList);
    void closeSourcePane(bool restoreFocusToAnchor);
    void rebuildSourceList();
    void onUseFromToggled(bool checked);
    void onSourceChosen(int row);
    void onCustomImageClicked();
    void startImportImage(const QString &slotId, const QString &sourceFile, bool confirmed);
    void runImportImage(const QString &slotId, const QString &sourceFile, bool confirmed);

    // Mutations
    void onResetSlotClicked();
    void onResetAllClicked();
    void onSave();
    QString runSaveNamePrompt();
    void startSave(const QString &newName);
    void runSave(const QString &newName);
    void cancelAndClose();
    bool performCancel();
    void startPort(const QString &slotId, const QStringList &files, bool confirmed, const QString &sourceTheme);
    void runPort(const QString &slotId, const QStringList &files, bool confirmed, const QString &sourceTheme);
    void startResetSlot(const QString &slotId);
    void runResetSlot(const QString &slotId);
    void startResetAll();
    void runResetAll();
    bool confirmReplaceConflicts(const QString &slotId, const QStringList &conflicts);
    bool confirmResetAll();

    // Theme change handlers
    void onExternalThemeChanged();
    void onThemeReloaded();
    void onPaletteChanged();
    void onFontsChanged();

    // Session state (owned by this dialog)
    QString themeName;
    QString overlayDirPath;
    std::unique_ptr<ThemeOverlay> overlay;
    std::unique_ptr<ThemeAssetCatalogue> activeCatalogue;
    QList<SlotRow> slotRows;
    QHash<QString, QPixmap> previewCache;
    QString selectedGroupId;
    QString selectedSlotId;
    QString sourceListSlotId;
    QString overlayState;
    QString lastImageDirectory;
    PersistentError persistentError = PersistentError::None;
    bool searchMode = false;
    bool busy = false;
    bool sessionStarted = false;
    bool writableDirEnsured = false;
    bool hasDimensionWarning = false;
    bool closingAfterSave = false;
    bool moreArtworkExpanded = false;
    bool rebuildingRail = false;
    bool rebuildingModel = false;
    bool cancelInProgress = false;
    bool initialFocusDone = false;
    bool pendingRetarget = false;
    int pendingRefresh = 0;
    QPointer<QWidget> sourcePaneAnchor;

    // Widgets owned by this dialog via Qt parenting
    QWidget *header = nullptr;
    QLabel *titleLabel = nullptr;
    QLabel *saveDestinationLabel = nullptr;
    QLabel *overlayBadge = nullptr;
    QLabel *errorLabel = nullptr;
    QTreeWidget *groupRail = nullptr;
    QLineEdit *searchEdit = nullptr;
    QCheckBox *onlyOverriddenCheck = nullptr;
    QLabel *gridTitleLabel = nullptr;
    QListView *slotGrid = nullptr;
    QLabel *emptyLabel = nullptr;
    ThemeSlotCardDelegate *slotDelegate = nullptr;
    SlotModel *slotModel = nullptr;
    QWidget *previewStrip = nullptr;
    QLabel *selectionPreview = nullptr;
    QLabel *selectionTitle = nullptr;
    QLabel *selectionDetail = nullptr;
    QLabel *dimensionLabel = nullptr;
    QLabel *dimensionWarningLabel = nullptr;
    QPushButton *useFromButton = nullptr;
    QPushButton *resetSlotButton = nullptr;
    QWidget *sourcePane = nullptr;
    QLabel *sourceHeading = nullptr;
    QPushButton *customImageButton = nullptr;
    QLabel *sourceEmptyLabel = nullptr;
    QListWidget *sourceList = nullptr;
    QWidget *footer = nullptr;
    QPushButton *resetAllButton = nullptr;
    QLabel *busyLabel = nullptr;
    QPushButton *cancelButton = nullptr;
    QPushButton *saveButton = nullptr;
    QTimer *refreshTimer = nullptr;
};

#endif // THEME_CUSTOMIZER_DIALOG_H
