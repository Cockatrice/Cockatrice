#ifndef COCKATRICE_INTENT_CONNECT_TO_SERVER_H
#define COCKATRICE_INTENT_CONNECT_TO_SERVER_H

#include "abstract_client.h"
#include "intent.h"

#include <QAbstractSocket>
#include <QString>
#include <qtmetamacros.h>

class RemoteClient;
struct ContextConnectToServer;

class IntentConnectToServer : public Intent
{
    Q_OBJECT

public:
    IntentConnectToServer(RemoteClient *_remoteClient, ContextConnectToServer *_context);

protected:
    bool checkPrecondition() const override;
    void onPreconditionSatisfied() override;
    void onPreconditionNotSatisfied() override;

private:
    RemoteClient *remoteClient;
    ContextConnectToServer *context;

private slots:
    void onStatusChanged(ClientStatus status);
    void onSocketError(const QString &errorString, QAbstractSocket::SocketError errorCode);
};

#endif // COCKATRICE_INTENT_CONNECT_TO_SERVER_H
