/**
 * @file group_box_header_row.h
 * @ingroup Lobby
 */

#ifndef COCKATRICE_GROUP_BOX_HEADER_ROW_H
#define COCKATRICE_GROUP_BOX_HEADER_ROW_H

#include <QString>
#include <QWidget>
#include <qtmetamacros.h>

class QEvent;
class QHBoxLayout;
class QLabel;
class QResizeEvent;

/**
 * @brief Mixin for a trailing header widget that can shrink to an icon-only form.
 */
class CompactableHeaderWidget
{
public:
    virtual ~CompactableHeaderWidget() = default;

    /** @brief Width needed to show the trailing widget in full. */
    [[nodiscard]] virtual int fullWidthHint() const = 0;
    /** @brief Whether the trailing widget is currently in its compact form. */
    [[nodiscard]] virtual bool isCompact() const = 0;
    /** @brief Switches the trailing widget between its full and compact forms. */
    virtual void setCompact(bool compact) = 0;
};

/**
 * @brief Header row for a title-only QGroupBox: the title at the leading edge
 * and an optional trailing widget at the trailing edge.
 *
 * As the row narrows the title is hidden first, then a compactable trailing
 * widget drops its label so its icon and counts remain visible.
 */
class GroupBoxHeaderRow : public QWidget
{
    Q_OBJECT

public:
    explicit GroupBoxHeaderRow(QWidget *parent = nullptr);

    void setTitleText(const QString &text);
    void setTrailingWidget(QWidget *widget);
    [[nodiscard]] QWidget *getTrailingWidget() const
    {
        return trailingWidget;
    }

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void updateElision();

    QLabel *titleLabel = nullptr;
    QHBoxLayout *headerLayout = nullptr;
    QWidget *trailingWidget = nullptr;
    CompactableHeaderWidget *compactableTrailing = nullptr;
    bool titleShown = true;
    bool updatingElision = false;
};

#endif // COCKATRICE_GROUP_BOX_HEADER_ROW_H
