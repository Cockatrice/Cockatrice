#include "discord_presence_coordinator.h"

#include "discord_activity.h"
#include "discord_presence_client.h"

#include <QDateTime>

DiscordPresenceCoordinator::DiscordPresenceCoordinator(DiscordPresenceClient *client,
                                                       const QString &endpoint,
                                                       QObject *parent)
    : QObject(parent), m_client(client), m_endpoint(endpoint)
{
    connect(m_client, &DiscordPresenceClient::ready, this, &DiscordPresenceCoordinator::publishActivity);
}

void DiscordPresenceCoordinator::publishActivity()
{
    // A ready that lands after the session ended must not resurrect an activity.
    if (!m_live) {
        return;
    }
    m_client->setActivity(makePresenceActivity(m_connectedAt));
}

void DiscordPresenceCoordinator::serverConnected()
{
    if (m_live) {
        return;
    }
    m_connectedAt = QDateTime::currentSecsSinceEpoch();
    m_live = true;
    m_client->start(m_endpoint);
}

void DiscordPresenceCoordinator::serverDisconnected()
{
    // Clear first, while the socket can still carry the request, then shut down.
    m_client->clearActivity();
    m_client->stop();
    m_live = false;
    m_connectedAt = 0;
}

void DiscordPresenceCoordinator::settingsChanged()
{
    // start() resolves the enabled flag and the application ID itself, so a changed
    // setting is applied by a restart; without a live connection nothing is published.
    m_client->stop();
    if (m_live) {
        m_client->start(m_endpoint);
    }
}
