#include "client/feedback/feedback_identity.h"

#include <QString>
#include <QTemporaryDir>
#include <gtest/gtest.h>
#include <libcockatrice/settings/feedback_settings.h>

namespace
{
class FeedbackIdentityTest : public ::testing::Test
{
protected:
    QTemporaryDir tempDir;
    QString settingsPath;

    void SetUp() override
    {
        settingsPath = tempDir.path() + "/";
    }
};

TEST_F(FeedbackIdentityTest, GeneratesAndPersistsAnId)
{
    FeedbackSettings settings(settingsPath, nullptr);
    FeedbackIdentity identity(settings);

    const QString id = identity.id();
    ASSERT_FALSE(id.isEmpty());
    // QUuid::WithoutBraces: 36 chars including hyphens.
    EXPECT_EQ(id.size(), 36);
    EXPECT_FALSE(id.startsWith(QLatin1Char('{')));
    EXPECT_EQ(settings.getInstallId(), id);

    // A second identity over the same settings must reuse the persisted value.
    FeedbackIdentity again(settings);
    EXPECT_EQ(again.id(), id);
}

TEST_F(FeedbackIdentityTest, DisplayShowsFirstEightCharacters)
{
    FeedbackSettings settings(settingsPath, nullptr);
    FeedbackIdentity identity(settings);

    const QString id = identity.id();
    EXPECT_EQ(identity.display(), id.left(8));
}

TEST_F(FeedbackIdentityTest, ResetRegeneratesTheIdAndPersistsIt)
{
    FeedbackSettings settings(settingsPath, nullptr);
    FeedbackIdentity identity(settings);

    const QString first = identity.id();
    identity.reset();
    const QString second = settings.getInstallId();

    ASSERT_FALSE(second.isEmpty());
    EXPECT_NE(second, first);
    EXPECT_EQ(identity.id(), second);
}
} // namespace
