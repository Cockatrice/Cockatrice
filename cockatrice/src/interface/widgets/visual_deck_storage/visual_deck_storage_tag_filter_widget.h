/**
 * @file visual_deck_storage_tag_filter_widget.h
 * @ingroup VisualDeckStorageWidgets
 */

#ifndef VISUAL_DECK_STORAGE_TAG_FILTER_WIDGET_H
#define VISUAL_DECK_STORAGE_TAG_FILTER_WIDGET_H

#include <QList>
#include <QStringList>
#include <QWidget>
#include <functional>
#include <qtmetamacros.h>

class DeckPreviewTagDisplayWidget;
class FlowWidget;
class QEvent;
class QLabel;
class QResizeEvent;
class QShowEvent;
class QToolButton;
class QString;
class VisualDeckStorageSettings;
class VisualDeckStorageTagFilterResizeHandle;
template <class T> class QSet;

class VisualDeckStorageTagFilterWidget : public QWidget
{
    Q_OBJECT

public:
    VisualDeckStorageTagFilterWidget(QWidget *parent, VisualDeckStorageSettings &settings);
    [[nodiscard]] QStringList getAllKnownTags() const;

    /**
     * @brief Sets a provider for the full set of tags to draw chips from.
     */
    void setAllTagsProvider(const std::function<QSet<QString>()> &provider);

    /**
     * @brief The tags currently in "selected" state.
     */
    [[nodiscard]] QStringList selectedTags() const;

    /**
     * @brief The tags currently in "excluded" state.
     */
    [[nodiscard]] QStringList excludedTags() const;

    /**
     * @brief The number of tags currently selected or excluded.
     */
    [[nodiscard]] int activeFilterCount() const;

    /**
     * @brief Whether any tag is currently selected or excluded.
     */
    [[nodiscard]] bool hasActiveFilters() const;

    /**
     * @brief A translated summary of the active tag filters, empty when there are none.
     */
    [[nodiscard]] QString filterSummary() const;

    void clearFilters();
    void retranslateUi();

    [[nodiscard]] bool isCollapsed() const;
    void setCollapsed(bool collapsed);

    /**
     * @brief The persisted bar height in pixels; 0 means automatic height.
     */
    [[nodiscard]] int tagFilterBarHeight() const;
    void setTagFilterBarHeight(int height);

signals:
    /**
     * Emitted when a chip's selection or exclusion state changes.
     *
     * The chip only emits when its state actually changed, so this fires once per
     * effective toggle rather than on every click.
     */
    void filterChanged();

    /**
     * @brief Emitted when the number of active tag filters changes.
     */
    void filterSummaryChanged(int activeCount);

public slots:
    /**
     * @brief Rebuilds the tag chips from the currently available tags.
     */
    void refreshTags();
    void showEvent(QShowEvent *event) override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void updateIcons();
    void updateCollapseButton();
    void updateFilterSummary();
    void updateBarLayout();
    void updateObservedParent();
    [[nodiscard]] int rowHeight() const;
    [[nodiscard]] int maxBarHeight() const;
    [[nodiscard]] int autoChipHeight() const;
    [[nodiscard]] int effectiveChipHeight() const;
    void handleResizeStep(int delta);
    void resetBarHeight();

    VisualDeckStorageSettings &visualDeckStorageSettings;
    FlowWidget *flowWidget = nullptr;
    QWidget *bodyContainer = nullptr;
    QToolButton *collapseButton = nullptr;
    QLabel *filterIconLabel = nullptr;
    QLabel *tagsLabel = nullptr;
    QLabel *filterSummaryLabel = nullptr;
    VisualDeckStorageTagFilterResizeHandle *resizeHandle = nullptr;
    QWidget *observedParent = nullptr;
    std::function<QSet<QString>()> allTagsProvider;
    QList<DeckPreviewTagDisplayWidget *> currentChipOrder;
    int lastActiveFilterCount = 0;
    bool collapsed = false;
    int customBarHeight = 0;
    int liveDragHeight = -1;
    int dragStartHeight = 0;
    bool dragMoved = false;
    bool updatingBarLayout = false;
};

#endif // VISUAL_DECK_STORAGE_TAG_FILTER_WIDGET_H
