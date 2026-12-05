#ifndef FEATURE_INTRO_BADGE_H
#define FEATURE_INTRO_BADGE_H

#include <QToolButton>

/**
 * @file feature_intro_badge.h
 * @brief The "New" marker for a feature's settings group.
 */

/**
 * @brief The "New" marker that makes a feature's settings group discoverable.
 *
 * It stays visible until the user answers the feature's introduction. Opt-out
 * features are on by default, so without this marker nothing would point at the
 * settings group that turns them off. It disappears once the question is
 * answered or dismissed, and for entries that never applied on this install.
 *
 * A flat QToolButton rather than a label: it is reachable from the keyboard in
 * the settings tab order, and activating it opens the feature's entry in the
 * What's New dialog. Only its position is per-feature — the label and tooltip
 * come from the catalog entry.
 */
class FeatureIntroBadge : public QToolButton
{
    Q_OBJECT

public:
    explicit FeatureIntroBadge(const QString &featureId, QWidget *parent = nullptr);

    /**
     * @brief Re-reads the stored decision. Call after the introduction is answered.
     */
    void refresh();

    [[nodiscard]] QString featureId() const
    {
        return id;
    }

private:
    QString id;
};

#endif // FEATURE_INTRO_BADGE_H
