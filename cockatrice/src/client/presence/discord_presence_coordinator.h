#ifndef DISCORD_PRESENCE_COORDINATOR_H
#define DISCORD_PRESENCE_COORDINATOR_H

#include <QObject>
#include <QString>
#include <QtGlobal>
#include <qtmetamacros.h>

class DiscordPresenceClient;

/**
 * @brief Drives the presence client from the server-connection lifecycle.
 *
 * Policy only: no socket, no settings lookup, no widget. The client is built by
 * the composition root with its injected DiscordPresenceSettings and is never
 * owned here — it must outlive this coordinator, which neither deletes nor
 * reparents it (MainWindow keeps ownership). The optional @p endpoint selects the
 * IPC path passed to start(); empty keeps the client's platform discovery order,
 * and tests pass their own fake pipe.
 */
class DiscordPresenceCoordinator : public QObject
{
    Q_OBJECT
public:
    explicit DiscordPresenceCoordinator(DiscordPresenceClient *client,
                                        const QString &endpoint = QString(),
                                        QObject *parent = nullptr);

    [[nodiscard]] bool isLive() const
    {
        return m_live;
    }

public slots:
    void serverConnected();
    void serverDisconnected();
    void settingsChanged();

private:
    void publishActivity();

    /// Injected and owned elsewhere; must outlive this coordinator.
    DiscordPresenceClient *m_client = nullptr;
    QString m_endpoint;
    bool m_live = false;
    qint64 m_connectedAt = 0;
};

#endif // DISCORD_PRESENCE_COORDINATOR_H
