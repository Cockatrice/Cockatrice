#include "interface/widgets/settings_page/abstract_settings_page.h"
#include "interface/widgets/settings_page/settings_page_keys.h"
#include "interface/widgets/settings_page/settings_search_model.h"

#include <QApplication>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QString>
#include <QVBoxLayout>
#include <gtest/gtest.h>

namespace
{
/**
 * @brief Minimal settings page with one labelled combo box for search indexing tests
 */
class TestSettingsPage : public AbstractSettingsPage
{
public:
    TestSettingsPage()
    {
        auto *combo = new QComboBox;
        combo->addItems({"English", "French"});

        auto *label = new QLabel("Language");

        auto *grid = new QGridLayout;
        grid->addWidget(label, 0, 0);
        grid->addWidget(combo, 0, 1);

        auto *groupBox = new QGroupBox("General");
        groupBox->setLayout(grid);

        auto *layout = new QVBoxLayout;
        layout->addWidget(groupBox);
        setLayout(layout);
    }

    QList<SettingsSearchEntry> indexedEntries()
    {
        return autoDetectSearchEntries(this, 0);
    }

    void retranslateUi() override
    {
    }
};
} // namespace

TEST(SettingsSearchModel, IndexesAllComboItemTexts)
{
    TestSettingsPage page;

    const QList<SettingsSearchEntry> entries = page.indexedEntries();

    ASSERT_EQ(entries.size(), 1);
    EXPECT_TRUE(entries.first().fullSearchText.contains("French"));
}

TEST(SettingsSearchModel, MatchesComboItemText)
{
    TestSettingsPage page;
    SettingsSearchModel model;
    model.setPageNames({"Appearance"});
    model.setSourceEntries(page.indexedEntries());

    model.setFilterString("French");

    EXPECT_EQ(model.rowCount(), 1);
}

TEST(SettingsSearchModel, MatchesPageName)
{
    TestSettingsPage page;
    SettingsSearchModel model;
    model.setPageNames({"Appearance"});
    model.setSourceEntries(page.indexedEntries());

    model.setFilterString("appearance");

    EXPECT_EQ(model.rowCount(), 1);
}

TEST(SettingsSearchModel, TooltipShowsPageNameInsteadOfIndex)
{
    TestSettingsPage page;
    SettingsSearchModel model;
    model.setPageNames({"Appearance"});
    model.setSourceEntries(page.indexedEntries());

    const QString tooltip = model.data(model.index(0), Qt::ToolTipRole).toString();

    EXPECT_EQ(tooltip, "Appearance > General > Language");
}

TEST(SettingsPageKeys, ResolvesCanonicalKeys)
{
    EXPECT_EQ(SettingsPageKeys::indexForKey("general"), SettingsPageKeys::General);
    EXPECT_EQ(SettingsPageKeys::indexForKey("appearance"), SettingsPageKeys::Appearance);
    EXPECT_EQ(SettingsPageKeys::indexForKey("user-interface"), SettingsPageKeys::UserInterface);
    EXPECT_EQ(SettingsPageKeys::indexForKey("deck-editor"), SettingsPageKeys::DeckEditor);
    EXPECT_EQ(SettingsPageKeys::indexForKey("visual-deck-storage"), SettingsPageKeys::VisualDeckStorage);
    EXPECT_EQ(SettingsPageKeys::indexForKey("card-sources"), SettingsPageKeys::CardSources);
    EXPECT_EQ(SettingsPageKeys::indexForKey("picture-cache"), SettingsPageKeys::PictureCache);
    EXPECT_EQ(SettingsPageKeys::indexForKey("chat"), SettingsPageKeys::Chat);
    EXPECT_EQ(SettingsPageKeys::indexForKey("sound"), SettingsPageKeys::Sound);
    EXPECT_EQ(SettingsPageKeys::indexForKey("shortcuts"), SettingsPageKeys::Shortcuts);
}

TEST(SettingsPageKeys, VisualDeckStorageFollowsDeckEditor)
{
    EXPECT_EQ(SettingsPageKeys::VisualDeckStorage, SettingsPageKeys::DeckEditor + 1);
    EXPECT_EQ(SettingsPageKeys::NumPages, 10);
}

TEST(SettingsPageKeys, ResolvesLegacyAliases)
{
    EXPECT_EQ(SettingsPageKeys::indexForKey("storage"), SettingsPageKeys::PictureCache);
    EXPECT_EQ(SettingsPageKeys::indexForKey("messages"), SettingsPageKeys::Chat);
}

TEST(SettingsPageKeys, UnknownKeyFallsBackToGeneral)
{
    EXPECT_EQ(SettingsPageKeys::indexForKey("does-not-exist"), SettingsPageKeys::General);
    EXPECT_EQ(SettingsPageKeys::indexForKey(""), SettingsPageKeys::General);
}

TEST(SettingsSearchModel, ZeroMatchesWhenNoEntryMatches)
{
    TestSettingsPage page;
    SettingsSearchModel model;
    model.setPageNames({"Appearance"});
    model.setSourceEntries(page.indexedEntries());

    model.setFilterString("zzzz");

    EXPECT_EQ(model.rowCount(), 0);
}

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
