#ifndef DISCORD_ACTIVITY_H
#define DISCORD_ACTIVITY_H

#include <QJsonObject>
#include <QString>
#include <QtGlobal>

/**
 * @brief The fields a Discord Rich Presence activity can publish.
 *
 * Only non-empty fields are serialized, and a start timestamp becomes Discord's
 * timestamps.start in seconds since the epoch.
 */
class DiscordActivity
{
public:
    [[nodiscard]] QString getDetails() const
    {
        return m_details;
    }
    [[nodiscard]] QString getState() const
    {
        return m_state;
    }
    [[nodiscard]] QString getLargeImageKey() const
    {
        return m_largeImageKey;
    }
    [[nodiscard]] QString getLargeImageText() const
    {
        return m_largeImageText;
    }
    [[nodiscard]] QString getSmallImageKey() const
    {
        return m_smallImageKey;
    }
    [[nodiscard]] QString getSmallImageText() const
    {
        return m_smallImageText;
    }
    [[nodiscard]] qint64 getStartTimestamp() const
    {
        return m_startTimestamp;
    }

    void setDetails(const QString &value)
    {
        m_details = value;
    }
    void setState(const QString &value)
    {
        m_state = value;
    }
    void setLargeImageKey(const QString &value)
    {
        m_largeImageKey = value;
    }
    void setLargeImageText(const QString &value)
    {
        m_largeImageText = value;
    }
    void setSmallImageKey(const QString &value)
    {
        m_smallImageKey = value;
    }
    void setSmallImageText(const QString &value)
    {
        m_smallImageText = value;
    }
    void setStartTimestamp(qint64 value)
    {
        m_startTimestamp = value;
    }

    [[nodiscard]] QJsonObject toJson() const;

private:
    QString m_details;
    QString m_state;
    QString m_largeImageKey;
    QString m_largeImageText;
    QString m_smallImageKey;
    QString m_smallImageText;
    qint64 m_startTimestamp = 0;
};

/**
 * @brief The activity published while a server connection is live.
 *
 * Deliberately minimal: the untranslated brand name and how long the session has
 * been running. Deck, server and game details are a later decision.
 *
 * @param connectedAtSeconds When the connection went live, in seconds since the epoch
 */
[[nodiscard]] DiscordActivity makePresenceActivity(qint64 connectedAtSeconds);

#endif // DISCORD_ACTIVITY_H
