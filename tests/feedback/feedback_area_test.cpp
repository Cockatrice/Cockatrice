#include "client/features/feature_intro.h"
#include "client/feedback/feedback_area.h"

#include <QSet>
#include <QString>
#include <gtest/gtest.h>

namespace
{
TEST(FeedbackAreaCatalog, IdsAreUniqueAndLastIsOther)
{
    QSet<QString> ids;
    for (const FeedbackArea &area : FeedbackArea::catalog()) {
        ASSERT_FALSE(area.id.isEmpty());
        ASSERT_FALSE(ids.contains(area.id)) << "duplicate id: " << area.id.toStdString();
        ids.insert(area.id);
    }
    ASSERT_FALSE(FeedbackArea::catalog().isEmpty());
    // "Other…" is the free-text escape hatch and must stay last in the dialog.
    EXPECT_EQ(FeedbackArea::catalog().constLast().id, QStringLiteral("other"));
}

TEST(FeedbackAreaCatalog, EveryAreaHasALabel)
{
    for (const FeedbackArea &area : FeedbackArea::catalog()) {
        EXPECT_FALSE(area.label.isEmpty()) << area.id.toStdString();
    }
}

// This is the sync mechanism named in the plan: a new feature-intro surface without
// a matching feedback area fails here instead of silently becoming unattributable.
TEST(FeedbackAreaCatalog, CoversEveryFeatureIntroSurface)
{
    QSet<QString> ids;
    for (const FeedbackArea &area : FeedbackArea::catalog()) {
        ids.insert(area.id);
    }
    for (const FeatureIntro &intro : FeatureIntro::catalog()) {
        if (intro.surface.isEmpty()) {
            continue;
        }
        EXPECT_TRUE(ids.contains(intro.surface))
            << "feature intro " << intro.id.toStdString() << " uses surface " << intro.surface.toStdString()
            << " but FeedbackArea::catalog() has no such area";
    }
}
} // namespace
