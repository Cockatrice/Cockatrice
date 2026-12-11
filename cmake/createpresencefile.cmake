set(DISCORD_APPLICATION_ID
    ""
    CACHE STRING "Discord application ID compiled into the presence client; empty keeps the client inert"
)
string(STRIP "${DISCORD_APPLICATION_ID}" DISCORD_APPLICATION_ID_STRIPPED)

set(PRESENCE_CONFIG_H "${PROJECT_BINARY_DIR}/presence_config.h")
set(PRESENCE_CONFIG_H_CONTENTS
    "#ifndef PRESENCE_CONFIG_H\n\
#define PRESENCE_CONFIG_H\n\
\n\
#define COCKATRICE_DISCORD_APPLICATION_ID \"${DISCORD_APPLICATION_ID_STRIPPED}\"\n\
\n\
#endif // PRESENCE_CONFIG_H\n"
)

file(WRITE "${PRESENCE_CONFIG_H}.txt" "${PRESENCE_CONFIG_H_CONTENTS}")

execute_process(
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${PRESENCE_CONFIG_H}.txt" "${PRESENCE_CONFIG_H}"
)
