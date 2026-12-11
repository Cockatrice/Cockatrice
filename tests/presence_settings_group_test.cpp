#include "interface/widgets/settings_page/presence_settings_group.h"

#include <QApplication>
#include <QCheckBox>
#include <QLineEdit>
#include <QString>
#include <QTemporaryDir>
#include <QTest>
#include <gtest/gtest.h>
#include <libcockatrice/settings/discord_presence_settings.h>
#include <memory>

namespace
{
constexpr char APPLICATION_ID[] = "123456789012345678";

class PresenceSettingsGroupTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        settings = std::make_unique<DiscordPresenceSettings>(tempDir.path() + "/", nullptr);
        group = std::make_unique<PresenceSettingsGroup>(*settings);
        enabledCheckBox = group->findChild<QCheckBox *>(QStringLiteral("presenceEnabledCheckBox"));
        applicationIdEdit = group->findChild<QLineEdit *>(QStringLiteral("presenceApplicationIdEdit"));
        ASSERT_NE(enabledCheckBox, nullptr);
        ASSERT_NE(applicationIdEdit, nullptr);
    }

    QTemporaryDir tempDir;
    std::unique_ptr<DiscordPresenceSettings> settings;
    std::unique_ptr<PresenceSettingsGroup> group;
    QCheckBox *enabledCheckBox = nullptr;
    QLineEdit *applicationIdEdit = nullptr;
};
} // namespace

TEST_F(PresenceSettingsGroupTest, StartsUncheckedAndPersistsToggling)
{
    EXPECT_FALSE(enabledCheckBox->isChecked());

    enabledCheckBox->setChecked(true);
    EXPECT_TRUE(settings->getEnabled());

    enabledCheckBox->setChecked(false);
    EXPECT_FALSE(settings->getEnabled());
}

TEST_F(PresenceSettingsGroupTest, CheckBoxFollowsTheSetting)
{
    settings->setEnabled(true);
    EXPECT_TRUE(enabledCheckBox->isChecked());

    settings->setEnabled(false);
    EXPECT_FALSE(enabledCheckBox->isChecked());
}

TEST_F(PresenceSettingsGroupTest, CommittingTheFieldStoresTheTrimmedId)
{
    const QString applicationId = QString::fromLatin1(APPLICATION_ID);
    EXPECT_TRUE(applicationIdEdit->text().isEmpty());

    applicationIdEdit->setText(QStringLiteral("  ") + applicationId + QStringLiteral("  "));
    QTest::keyClick(applicationIdEdit, Qt::Key_Return);

    EXPECT_EQ(settings->getApplicationId(), applicationId);
    // The field shows what the manager stored, not the untrimmed input.
    EXPECT_EQ(applicationIdEdit->text(), applicationId);
}

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
