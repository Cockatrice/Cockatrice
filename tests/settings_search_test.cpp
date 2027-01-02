#include "interface/widgets/settings_page/abstract_settings_page.h"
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
