#include "interface/widgets/settings_page/presence_settings_group.h"

#include <QApplication>
#include <QCheckBox>
#include <QLabel>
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
    }

    /// Builds the group with an explicit compiled ID so both build flavours are covered.
    void buildGroup(const QString &compiledApplicationId)
    {
        group = std::make_unique<PresenceSettingsGroup>(*settings, compiledApplicationId);
        enabledCheckBox = group->findChild<QCheckBox *>(QStringLiteral("presenceEnabledCheckBox"));
        applicationIdEdit = group->findChild<QLineEdit *>(QStringLiteral("presenceApplicationIdEdit"));
        noteLabel = group->findChild<QLabel *>(QStringLiteral("presenceApplicationIdNoteLabel"));
        ASSERT_NE(enabledCheckBox, nullptr);
        ASSERT_NE(applicationIdEdit, nullptr);
        ASSERT_NE(noteLabel, nullptr);
    }

    void commitApplicationId(const QString &text)
    {
        applicationIdEdit->setText(text);
        QTest::keyClick(applicationIdEdit, Qt::Key_Return);
    }

    QTemporaryDir tempDir;
    std::unique_ptr<DiscordPresenceSettings> settings;
    std::unique_ptr<PresenceSettingsGroup> group;
    QCheckBox *enabledCheckBox = nullptr;
    QLineEdit *applicationIdEdit = nullptr;
    QLabel *noteLabel = nullptr;
};

const QString VALID_APPLICATION_ID = QString::fromLatin1(APPLICATION_ID);
} // namespace

TEST_F(PresenceSettingsGroupTest, StartsUncheckedAndPersistsToggling)
{
    buildGroup(VALID_APPLICATION_ID);
    EXPECT_TRUE(enabledCheckBox->isEnabled());
    EXPECT_FALSE(enabledCheckBox->isChecked());

    enabledCheckBox->setChecked(true);
    EXPECT_TRUE(settings->getEnabled());

    enabledCheckBox->setChecked(false);
    EXPECT_FALSE(settings->getEnabled());
}

TEST_F(PresenceSettingsGroupTest, CheckBoxFollowsTheSetting)
{
    buildGroup(VALID_APPLICATION_ID);

    settings->setEnabled(true);
    EXPECT_TRUE(enabledCheckBox->isChecked());

    settings->setEnabled(false);
    EXPECT_FALSE(enabledCheckBox->isChecked());
}

TEST_F(PresenceSettingsGroupTest, CommittingTheFieldStoresTheTrimmedId)
{
    buildGroup(QString());
    EXPECT_TRUE(applicationIdEdit->text().isEmpty());

    commitApplicationId(QStringLiteral("  ") + VALID_APPLICATION_ID + QStringLiteral("  "));

    EXPECT_EQ(settings->getApplicationId(), VALID_APPLICATION_ID);
    // The field shows what the manager stored, not the untrimmed input.
    EXPECT_EQ(applicationIdEdit->text(), VALID_APPLICATION_ID);
}

TEST_F(PresenceSettingsGroupTest, OptInIsDisabledWithoutAnyApplicationId)
{
    buildGroup(QString());

    // The opt-in cannot have an effect, so it is not offered; the field stays editable
    // because a runtime ID is the only way out.
    EXPECT_FALSE(enabledCheckBox->isEnabled());
    EXPECT_TRUE(applicationIdEdit->isEnabled());
    EXPECT_TRUE(noteLabel->text().contains(QStringLiteral("not configured")));
    // Nothing was rewritten just because the value cannot take effect.
    EXPECT_FALSE(settings->getEnabled());
}

TEST_F(PresenceSettingsGroupTest, RuntimeIdEnablesTheOptInAndClearingDisablesIt)
{
    buildGroup(QString());

    commitApplicationId(VALID_APPLICATION_ID);
    EXPECT_TRUE(enabledCheckBox->isEnabled());
    EXPECT_TRUE(noteLabel->text().contains(QStringLiteral("17 to 20 digits")));

    commitApplicationId(QString());
    EXPECT_FALSE(enabledCheckBox->isEnabled());
    EXPECT_TRUE(noteLabel->text().contains(QStringLiteral("not configured")));
}

TEST_F(PresenceSettingsGroupTest, CompiledIdEnablesTheOptIn)
{
    buildGroup(VALID_APPLICATION_ID);

    EXPECT_TRUE(enabledCheckBox->isEnabled());
    EXPECT_TRUE(noteLabel->text().contains(QStringLiteral("17 to 20 digits")));

    // A stored runtime ID is still accepted, and clearing it falls back to the build's.
    commitApplicationId(QStringLiteral("98765432109876543"));
    EXPECT_EQ(settings->getApplicationId(), QStringLiteral("98765432109876543"));
    commitApplicationId(QString());
    EXPECT_TRUE(enabledCheckBox->isEnabled());
}

TEST_F(PresenceSettingsGroupTest, MalformedIdsAreNotStoredAndTheFieldReverts)
{
    buildGroup(QString());
    settings->setApplicationId(VALID_APPLICATION_ID);

    commitApplicationId(QStringLiteral("123"));
    EXPECT_EQ(settings->getApplicationId(), VALID_APPLICATION_ID);
    EXPECT_EQ(applicationIdEdit->text(), VALID_APPLICATION_ID);

    commitApplicationId(QStringLiteral("1234567890123456"));
    EXPECT_EQ(settings->getApplicationId(), VALID_APPLICATION_ID);

    commitApplicationId(QStringLiteral("123456789012345678901"));
    EXPECT_EQ(settings->getApplicationId(), VALID_APPLICATION_ID);

    commitApplicationId(QStringLiteral("12345678901234567"));
    EXPECT_EQ(settings->getApplicationId(), QStringLiteral("12345678901234567"));
}

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
