#include "discord_activity.h"

#include <QJsonValue>

QJsonObject DiscordActivity::toJson() const
{
    QJsonObject activity;

    if (!m_details.isEmpty()) {
        activity.insert("details", m_details);
    }
    if (!m_state.isEmpty()) {
        activity.insert("state", m_state);
    }

    QJsonObject assets;
    if (!m_largeImageKey.isEmpty()) {
        assets.insert("large_image", m_largeImageKey);
    }
    if (!m_largeImageText.isEmpty()) {
        assets.insert("large_text", m_largeImageText);
    }
    if (!m_smallImageKey.isEmpty()) {
        assets.insert("small_image", m_smallImageKey);
    }
    if (!m_smallImageText.isEmpty()) {
        assets.insert("small_text", m_smallImageText);
    }
    if (!assets.isEmpty()) {
        activity.insert("assets", assets);
    }

    if (m_startTimestamp > 0) {
        activity.insert("timestamps", QJsonObject{{"start", QJsonValue(m_startTimestamp)}});
    }

    return activity;
}
