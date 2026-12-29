/**
 * @file feedback_area.h
 * @ingroup Core
 */

#ifndef FEEDBACK_AREA_H
#define FEEDBACK_AREA_H

#include <QList>
#include <QString>

/**
 * @brief One part of the client a feedback report can point at.
 *
 * The ids are stable keys (they end up as the `feedback.area` Sentry tag); the
 * labels are translated at the point of use.
 */
struct FeedbackArea
{
    QString id;
    QString label;

    /**
     * @brief Every area the dialog offers, in the order it shows them.
     *
     * Seeded from the feature-intro surfaces (`game`, `deck-storage` in
     * `FeatureIntro::catalog()`) and extended with the app's other visible
     * areas; `other` is last and carries free text. A unit test iterates the
     * feature-intro catalog, so a new intro surface without an area fails there
     * instead of silently becoming unattributable feedback.
     */
    static const QList<FeedbackArea> &catalog();
};

#endif // FEEDBACK_AREA_H
