#pragma once

#include "libcockatrice/server/dev/servatrice_in_memory_database_interface.h"
#include "server.h"
#include "server_room.h"

class FakeServer : public Server
{
public:
    FakeServer()
    {
        setDatabaseInterface(new Servatrice_InMemoryDatabaseInterface());
    }

    Servatrice_InMemoryDatabaseInterface &database()
    {
        return static_cast<Servatrice_InMemoryDatabaseInterface &>(*getDatabaseInterface());
    }

    void insertRoom(Server_Room *room)
    {
        addRoom(room);
    }
};
