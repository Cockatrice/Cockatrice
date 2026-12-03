#include "pending_command.h"

class CommandContainer;
class Response;

PendingCommand::PendingCommand(const CommandContainer &_commandContainer, QVariant _extraData)
    : commandContainer(_commandContainer), extraData(_extraData)
{
}

CommandContainer &PendingCommand::getCommandContainer()
{
    return commandContainer;
}

void PendingCommand::setExtraData(const QVariant &_extraData)
{
    extraData = _extraData;
}

QVariant PendingCommand::getExtraData() const
{
    return extraData;
}

void PendingCommand::processResponse(const Response &response)
{
    emit finished(response, commandContainer, extraData);
}

void PendingCommand::startTiming()
{
    startTime.start();
}

qint64 PendingCommand::elapsedMs() const
{
    return startTime.isValid() ? startTime.nsecsElapsed() / 1000000 : -1;
}
