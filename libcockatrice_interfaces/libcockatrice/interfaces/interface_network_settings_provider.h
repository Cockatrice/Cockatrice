#ifndef COCKATRICE_INETWORKSETTINGSPROVIDER_H
#define COCKATRICE_INETWORKSETTINGSPROVIDER_H
#include <QString>
#include <QtGlobal>

class INetworkSettingsProvider
{
public:
    virtual ~INetworkSettingsProvider() = default;

    virtual QString getClientID() = 0;

    [[nodiscard]] virtual int getTimeOut() const = 0;
    [[nodiscard]] virtual int getKeepAlive() const = 0;
    [[nodiscard]] virtual int getLivenessTimeout() const = 0;
    [[nodiscard]] virtual int getCommandTimeout() const = 0;
    [[nodiscard]] virtual bool getNotifyAboutUpdates() const = 0;

    virtual void setKnownMissingFeatures(const QString &_knownMissingFeatures) = 0;
    virtual QString getKnownMissingFeatures() = 0;

    /** @brief Milliseconds to wait for a deck-storage or share reply before treating it as lost. */
    [[nodiscard]] int getLoadingTimeoutMs() const
    {
        return static_cast<int>((static_cast<qint64>(getTimeOut()) + 1) * getKeepAlive() * 1000);
    }
};

#endif // COCKATRICE_INETWORKSETTINGSPROVIDER_H
