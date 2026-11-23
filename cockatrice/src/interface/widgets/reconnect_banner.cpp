#include "reconnect_banner.h"

#include "../theme_icon_ink.h"
#include "../theme_manager.h"

#include <QApplication>
#include <QColor>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPalette>
#include <QPushButton>
#include <libcockatrice/utility/qt_utils.h>

namespace
{
// AccentSoft is too bright to fill a strip that keeps the palette's WindowText, so it is
// blended into Window: distinct from plain chrome, still readable on light and dark.
constexpr double ACCENT_TINT_SHARE = 48.0 / 255.0;
} // namespace

ReconnectBanner::ReconnectBanner(QWidget *parent) : QWidget(parent)
{
    setObjectName("reconnectBanner");
    // Painted from the palette, not a style sheet: QStyleSheetStyle would take over the
    // fill and drop the tint this strip is made of.
    setAutoFillBackground(true);

    stateLabel = new QLabel(this);
    stateLabel->setObjectName("reconnectStateLabel");
    stateLabel->setFont(QtUtils::boldFont(stateLabel->font()));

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

    // Read the base each time so re-entering a mode cannot compound the tint.
    const QColor window = qApp->palette().color(QPalette::Window);
    QPalette bannerPalette = palette();
    bannerPalette.setColor(QPalette::Window, ThemeIconInk::blend(window, accent, ACCENT_TINT_SHARE));
    setPalette(bannerPalette);
}

void ReconnectBanner::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);

    // The strip's only edge is its bottom one, in the palette's Mid role.
    QPainter painter(this);
    painter.setPen(palette().color(QPalette::Mid));
    painter.drawLine(rect().bottomLeft(), rect().bottomRight());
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
