#ifndef RECONNECT_BANNER_H
#define RECONNECT_BANNER_H

#include <QString>
#include <QWidget>

class QLabel;
class QPaintEvent;
class QPushButton;

/**
 * @brief Non-modal strip that reports an in-progress reconnect and offers Cancel.
 *
 * The widget renders state only: it owns no timer and no retry policy. The owner
 * (MainWindow) maps ConnectionController's reconnect state onto these modes and
 * hides the recovered toast after its delay.
 */
class ReconnectBanner : public QWidget
{
    Q_OBJECT

public:
    enum class Mode
    {
        Hidden,
        Waiting,
        InFlight,
        Recovered,
    };

    explicit ReconnectBanner(QWidget *parent = nullptr);

    void showWaiting(int attempt);
    void showInFlight(int attempt, const QString &target);
    void showRecovered();
    void hideBanner();

signals:
    void cancelRequested();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void setMode(Mode mode, int attempt, const QString &target);
    void applyAccentColor();

    QLabel *stateLabel;
    QLabel *detailLabel;
    QPushButton *cancelButton;
};

#endif // RECONNECT_BANNER_H
