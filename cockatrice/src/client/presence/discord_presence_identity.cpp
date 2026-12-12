#include "discord_presence_identity.h"

#include "presence_config.h"

QString compiledDiscordApplicationId()
{
    return QString::fromUtf8(COCKATRICE_DISCORD_APPLICATION_ID).trimmed();
}

QString resolveDiscordApplicationId(const QString &runtimeId, const QString &compiledId)
{
    const QString runtime = runtimeId.trimmed();
    if (!runtime.isEmpty()) {
        return runtime;
    }
    return compiledId.trimmed();
}
