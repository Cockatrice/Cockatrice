#include "mana_curve_config_dialog.h"

#include "../../deck_list_statistics_analyzer.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QHash>
#include <QLabel>
#include <QList>
#include <QListWidget>
#include <QListWidgetItem>
#include <QString>
#include <QStringList>
#include <QVBoxLayout>
#include <QtGlobal>

class QWidget;

ManaCurveConfigDialog::ManaCurveConfigDialog(DeckListStatisticsAnalyzer *analyzer, QWidget *parent)
    : QDialog(parent), analyzer(analyzer)
{
    auto *lay = new QVBoxLayout(this);

    labelGroupBy = new QLabel(this);
    lay->addWidget(labelGroupBy);

    groupBy = new QComboBox(this);
    lay->addWidget(groupBy);

    labelFilters = new QLabel(this);
    lay->addWidget(labelFilters);

    filterList = new QListWidget(this);
    filterList->setSelectionMode(QAbstractItemView::MultiSelection);
    lay->addWidget(filterList);

    showMain = new QCheckBox(this);
    showMain->setChecked(true);
    lay->addWidget(showMain);

    showCatRows = new QCheckBox(this);
    showCatRows->setChecked(true);
    lay->addWidget(showCatRows);

    buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    lay->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &ManaCurveConfigDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &ManaCurveConfigDialog::reject);

    // populate dynamic data
    QStringList cats = analyzer->getManaCurveByType().keys();
    cats.append(analyzer->getManaCurveByColor().keys());
    cats.removeDuplicates();
    cats.sort();
    filterList->addItems(cats);

    groupBy->addItems({"type", "color", "subtype", "attack", "hp", "armor"});
    for (int i = 0; i < groupBy->count(); ++i) {
        groupBy->setItemData(i, groupBy->itemText(i));
    }

    retranslateUi();
}

void ManaCurveConfigDialog::retranslateUi()
{
    labelGroupBy->setText(tr("Group By:"));
    groupBy->setItemText(0, tr("type"));
    groupBy->setItemText(1, tr("Essence"));
    groupBy->setItemText(2, tr("subtype"));
    groupBy->setItemText(3, tr("attack"));
    groupBy->setItemText(4, tr("hp"));
    groupBy->setItemText(5, tr("armor"));

    labelFilters->setText(tr("Filters (optional):"));

    showMain->setText(tr("Show main bar row"));
    showCatRows->setText(tr("Show per-category rows"));
}

void ManaCurveConfigDialog::setFromConfig(const ManaCurveConfig &cfg)
{
    const QString group = cfg.groupBy == QLatin1String("power") ? QStringLiteral("attack")
                          : cfg.groupBy == QLatin1String("toughness") ? QStringLiteral("hp")
                                                                       : cfg.groupBy;
    groupBy->setCurrentIndex(qMax(0, groupBy->findData(group)));
    // restore filters
    for (int i = 0; i < filterList->count(); ++i) {
        filterList->item(i)->setSelected(cfg.filters.contains(filterList->item(i)->text()));
    }

    showMain->setChecked(cfg.showMain);
    showCatRows->setChecked(cfg.showCategoryRows);
}

void ManaCurveConfigDialog::accept()
{
    cfg.groupBy = groupBy->currentData().toString();

    cfg.filters.clear();
    for (auto *item : filterList->selectedItems()) {
        cfg.filters << item->text();
    }

    cfg.showMain = showMain->isChecked();
    cfg.showCategoryRows = showCatRows->isChecked();

    QDialog::accept();
}
