#include "network_settings.h"

#include "libcockatrice/settings/settings_manager.h"

#include <QVariant>

class QObject;

NetworkSettings::NetworkSettings(const QString &settingPath, QObject *parent)
    : SettingsManager(settingPath + "network.ini", "network", QString(), parent)
{
}

QString NetworkSettings::getClientID() const
{
    return getValue("clientId", QString(), QString(), "notset").toString();
}

void NetworkSettings::setClientID(const QString &_clientID)
{
    setValue(_clientID, "clientId");
}

QString NetworkSettings::getClientVersion() const
{
    return getValue("clientVersion", QString(), QString(), "notset").toString();
}

void NetworkSettings::setClientVersion(const QString &_clientVersion)
{
    setValue(_clientVersion, "clientVersion");
}

int NetworkSettings::getKeepAlive() const
{
    return getValue("keepAlive", QString(), QString(), 3).toInt();
}

void NetworkSettings::setKeepAlive(int _keepAlive)
{
    setValue(_keepAlive, "keepAlive");
}

int NetworkSettings::getTimeOut() const
{
    return getValue("timeout", QString(), QString(), 5).toInt();
}

void NetworkSettings::setTimeOut(int _timeOut)
{
    setValue(_timeOut, "timeout");
}

int NetworkSettings::getLivenessTimeout() const
{
    return getValue("livenessTimeout", QString(), QString(), 60).toInt();
}

void NetworkSettings::setLivenessTimeout(int _livenessTimeout)
{
    setValue(_livenessTimeout, "livenessTimeout");
}

int NetworkSettings::getCommandTimeout() const
{
    return getValue("commandTimeout", QString(), QString(), 30).toInt();
}

void NetworkSettings::setCommandTimeout(int _commandTimeout)
{
    setValue(_commandTimeout, "commandTimeout");
}

QString NetworkSettings::getKnownMissingFeatures() const
{
    return getValue("knownMissingFeatures", QString(), QString(), "").toString();
}

void NetworkSettings::setKnownMissingFeatures(const QString &_knownMissingFeatures)
{
    setValue(_knownMissingFeatures, "knownMissingFeatures");
}
