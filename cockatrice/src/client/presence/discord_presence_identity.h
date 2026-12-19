#ifndef DISCORD_PRESENCE_IDENTITY_H
#define DISCORD_PRESENCE_IDENTITY_H

#include <QString>

/**
 * @brief The application ID compiled into this build, empty when none was configured.
 *
 * The value comes from the generated presence_config.h, so no ID ever lives in the
 * source tree.
 */
[[nodiscard]] QString compiledDiscordApplicationId();

/**
 * @brief Resolves the ID the presence client should use.
 *
 * A non-empty runtime setting wins over the compiled default; otherwise the
 * compiled value is used, and two empty values keep the client inert.
 */
[[nodiscard]] QString resolveDiscordApplicationId(const QString &runtimeId, const QString &compiledId);

#endif // DISCORD_PRESENCE_IDENTITY_H
