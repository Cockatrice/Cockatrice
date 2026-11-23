#include "reconnect_banner.h"

#include "../theme_manager.h"

#include <QColor>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <libcockatrice/utility/qt_utils.h>

ReconnectBanner::ReconnectBanner(QWidget *parent) : QWidget(parent)
{
    setObjectName("reconnectBanner");
    setAutoFillBackground(true);

    stateLabel = new QLabel(this);
    stateLabel->setObjectName("reconnectStateLabel");
    QFont stateFont = stateLabel->font();
    stateFont.setBold(true);
    stateLabel->setFont(stateFont);

    detailLabel = new QLabel(this);
    detailLabel->setObjectName("reconnectDetailLabel");

    cancelButton = new QPushButton(this);
    cancelButton->setObjectName("reconnectCancelButton");
    cancelButton->setAutoDefault(false);
    connect(cancelButton, &QPushButton::clicked, this, &ReconnectBanner::cancelRequested);

    auto *layout = QtUtils::makeLayout<QHBoxLayout>(this, 8, 8);
    layout->addWidget(stateLabel);
    layout->addWidget(detailLabel, 1);
    layout->addWidget(cancelButton);

    // AccentSoft comes from the theme's [AppColors]; the border uses the palette's
    // Mid role, so both recolor with the theme and neither is a literal here.
    setStyleSheet(QStringLiteral("QWidget#reconnectBanner { border-bottom: 1px solid palette(mid); }"));

    hideBanner();
}

void ReconnectBanner::showWaiting(int attempt)
{
    setMode(Mode::Waiting, attempt, QString());
}

void ReconnectBanner::showInFlight(int attempt, const QString &target)
{
    setMode(Mode::InFlight, attempt, target);
}

void ReconnectBanner::showRecovered()
{
    setMode(Mode::Recovered, 0, QString());
}

void ReconnectBanner::hideBanner()
{
    hide();
}

void ReconnectBanner::applyAccentColor()
{
    if (!themeManager) {
        return;
    }

    const QColor accent = themeManager->appColor(AppColor::AccentSoft);
    if (!accent.isValid()) {
        return;
    }

    QPalette bannerPalette = palette();
    bannerPalette.setColor(QPalette::Window, accent);
    setPalette(bannerPalette);
}

void ReconnectBanner::setMode(Mode mode, int attempt, const QString &target)
{
    if (mode == Mode::Hidden) {
        hide();
        return;
    }

    applyAccentColor();

    switch (mode) {
        case Mode::Hidden:
            return;
        case Mode::Waiting:
            stateLabel->setText(tr("Connection lost. Reconnecting (attempt %1)...").arg(attempt));
            detailLabel->clear();
            cancelButton->setText(tr("Cancel"));
            cancelButton->setEnabled(true);
            break;
        case Mode::InFlight:
            stateLabel->setText(tr("Connection lost. Reconnecting (attempt %1)...").arg(attempt));
            detailLabel->setText(tr("Trying %1...").arg(target));
            cancelButton->setText(tr("Cancel"));
            cancelButton->setEnabled(true);
            break;
        case Mode::Recovered:
            stateLabel->setText(tr("Reconnected."));
            detailLabel->clear();
            cancelButton->setText(tr("Cancel"));
            cancelButton->setEnabled(false);
            break;
    }

    show();
}
