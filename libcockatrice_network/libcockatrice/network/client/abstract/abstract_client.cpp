#include "abstract_client.h"

#include "libcockatrice/protocol/pb/admin_commands.pb.h"
#include "libcockatrice/protocol/pb/developer_commands.pb.h"
#include "libcockatrice/protocol/pb/game_event_container.pb.h"
#include "libcockatrice/protocol/pb/moderator_commands.pb.h"
#include "libcockatrice/protocol/pb/response.pb.h"
#include "libcockatrice/protocol/pb/room_commands.pb.h"
#include "libcockatrice/protocol/pb/room_event.pb.h"
#include "libcockatrice/protocol/pb/serverinfo_user.pb.h"
#include "libcockatrice/protocol/pb/session_commands.pb.h"
#include "libcockatrice/protocol/pb/session_event.pb.h"
#include "libcockatrice/utility/passwordhasher.h"

#include <QDebug>
#include <QList>
#include <QMessageLogger>
#include <QMetaType>
#include <QSharedPointer>
#include <QVariant>
#include <QtGlobal>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/message.h>
#include <libcockatrice/protocol/debug_pb_message.h>
#include <libcockatrice/protocol/featureset.h>
#include <libcockatrice/protocol/get_pb_extension.h>
#include <libcockatrice/protocol/pb/commands.pb.h>
#include <libcockatrice/protocol/pb/event_add_to_list.pb.h>
#include <libcockatrice/protocol/pb/event_connection_closed.pb.h>
#include <libcockatrice/protocol/pb/event_game_joined.pb.h>
#include <libcockatrice/protocol/pb/event_list_rooms.pb.h>
#include <libcockatrice/protocol/pb/event_notify_user.pb.h>
#include <libcockatrice/protocol/pb/event_remove_from_list.pb.h>
#include <libcockatrice/protocol/pb/event_replay_added.pb.h>
#include <libcockatrice/protocol/pb/event_server_identification.pb.h>
#include <libcockatrice/protocol/pb/event_server_message.pb.h>
#include <libcockatrice/protocol/pb/event_server_shutdown.pb.h>
#include <libcockatrice/protocol/pb/event_user_joined.pb.h>
#include <libcockatrice/protocol/pb/event_user_left.pb.h>
#include <libcockatrice/protocol/pb/event_user_message.pb.h>
#include <libcockatrice/protocol/pb/server_message.pb.h>
#include <libcockatrice/protocol/pending_command.h>

AbstractClient::AbstractClient(QObject *parent)
    : QObject(parent), nextCmdId(0), status(StatusDisconnected), serverSupportsPasswordHash(false),
      serverSupportsChallengeResponse(false)
{
    qRegisterMetaType<QVariant>("QVariant");
    qRegisterMetaType<CommandContainer>("CommandContainer");
    qRegisterMetaType<Response>("Response");
    qRegisterMetaType<Response::ResponseCode>("Response::ResponseCode");
    qRegisterMetaType<ClientStatus>("ClientStatus");
    qRegisterMetaType<LatencyTracker::Stats>("LatencyTracker::Stats");
    qRegisterMetaType<RoomEvent>("RoomEvent");
    qRegisterMetaType<GameEventContainer>("GameEventContainer");
    qRegisterMetaType<Event_ServerIdentification>("Event_ServerIdentification");
    qRegisterMetaType<Event_ConnectionClosed>("Event_ConnectionClosed");
    qRegisterMetaType<Event_ServerShutdown>("Event_ServerShutdown");
    qRegisterMetaType<Event_AddToList>("Event_AddToList");
    qRegisterMetaType<Event_RemoveFromList>("Event_RemoveFromList");
    qRegisterMetaType<Event_UserJoined>("Event_UserJoined");
    qRegisterMetaType<Event_UserLeft>("Event_UserLeft");
    qRegisterMetaType<Event_ServerMessage>("Event_ServerMessage");
    qRegisterMetaType<Event_ListRooms>("Event_ListRooms");
    qRegisterMetaType<Event_GameJoined>("Event_GameJoined");
    qRegisterMetaType<Event_UserMessage>("Event_UserMessage");
    qRegisterMetaType<Event_NotifyUser>("Event_NotifyUser");
    qRegisterMetaType<ServerInfo_User>("ServerInfo_User");
    qRegisterMetaType<QList<ServerInfo_User>>("QList<ServerInfo_User>");
    qRegisterMetaType<Event_ReplayAdded>("Event_ReplayAdded");
    qRegisterMetaType<QList<QString>>("missingFeatures");
    qRegisterMetaType<PendingCommand *>("pendingCommand");

    FeatureSet features;
    features.initalizeFeatureList(clientFeatures);

    connect(this, &AbstractClient::sigQueuePendingCommand, this, &AbstractClient::queuePendingCommand);
}

AbstractClient::~AbstractClient()
{
}

Command_AccountPassword AbstractClient::makeAccountPasswordCommand(const QString &oldPassword,
                                                                   const QString &newPassword) const
{
    Command_AccountPassword cmd;
    cmd.set_old_password(oldPassword.toStdString());
    if (getServerSupportsChallengeResponse()) {
        // A verifier lets the server upgrade the stored credential without ever seeing the
        // password, and it is what a challenge-response server expects for a new password.
        cmd.set_hashed_new_password(PasswordHasher::generatePasswordVerifier(newPassword).toStdString());
    } else if (getServerSupportsPasswordHash()) {
        // The server hashes the password itself with its own salt; a salted hash is the
        // strongest form it accepts, so the plaintext never goes on the wire.
        const QString passwordSalt = PasswordHasher::generateRandomSalt();
        cmd.set_hashed_new_password(PasswordHasher::computeHash(newPassword, passwordSalt).toStdString());
    } else {
        cmd.set_new_password(newPassword.toStdString());
    }
    return cmd;
}

void AbstractClient::processProtocolItem(const ServerMessage &item)
{
    switch (item.message_type()) {
        case ServerMessage::RESPONSE: {
            const Response &response = item.response();
            const int cmdId = response.cmd_id();

            PendingCommand *pend = pendingCommands.value(cmdId, 0);
            if (!pend) {
                return;
            }
            pendingCommands.remove(cmdId);

            recordLatency(*pend);

            pend->processResponse(response);
            pend->deleteLater();
            break;
        }
        case ServerMessage::SESSION_EVENT: {
            const SessionEvent &event = item.session_event();
            switch ((SessionEvent::SessionEventType)getPbExtension(event)) {
                case SessionEvent::SERVER_IDENTIFICATION:
                    emit serverIdentificationEventReceived(event.GetExtension(Event_ServerIdentification::ext));
                    break;
                case SessionEvent::SERVER_MESSAGE:
                    emit serverMessageEventReceived(event.GetExtension(Event_ServerMessage::ext));
                    break;
                case SessionEvent::SERVER_SHUTDOWN:
                    emit serverShutdownEventReceived(event.GetExtension(Event_ServerShutdown::ext));
                    break;
                case SessionEvent::CONNECTION_CLOSED:
                    emit connectionClosedEventReceived(event.GetExtension(Event_ConnectionClosed::ext));
                    break;
                case SessionEvent::USER_MESSAGE:
                    emit userMessageEventReceived(event.GetExtension(Event_UserMessage::ext));
                    break;
                case SessionEvent::NOTIFY_USER:
                    emit notifyUserEventReceived(event.GetExtension(Event_NotifyUser::ext));
                    break;
                case SessionEvent::LIST_ROOMS:
                    emit listRoomsEventReceived(event.GetExtension(Event_ListRooms::ext));
                    break;
                case SessionEvent::ADD_TO_LIST:
                    emit addToListEventReceived(event.GetExtension(Event_AddToList::ext));
                    break;
                case SessionEvent::REMOVE_FROM_LIST:
                    emit removeFromListEventReceived(event.GetExtension(Event_RemoveFromList::ext));
                    break;
                case SessionEvent::USER_JOINED:
                    emit userJoinedEventReceived(event.GetExtension(Event_UserJoined::ext));
                    break;
                case SessionEvent::USER_LEFT:
                    emit userLeftEventReceived(event.GetExtension(Event_UserLeft::ext));
                    break;
                case SessionEvent::GAME_JOINED:
                    emit gameJoinedEventReceived(event.GetExtension(Event_GameJoined::ext));
                    break;
                case SessionEvent::REPLAY_ADDED:
                    emit replayAddedEventReceived(event.GetExtension(Event_ReplayAdded::ext));
                    break;
                default:
                    break;
            }
            break;
        }
        case ServerMessage::GAME_EVENT_CONTAINER: {
            emit gameEventContainerReceived(item.game_event_container());
            break;
        }
        case ServerMessage::ROOM_EVENT: {
            emit roomEventReceived(item.room_event());
            break;
        }
    }
}

void AbstractClient::setStatus(const ClientStatus _status)
{
    QMutexLocker locker(&clientMutex);
    if (_status != status) {
        // Every edge is listed in canTransition(). A call that is not legal is a
        // bug in the flow, not a condition a caller can recover from.
        Q_ASSERT(canTransition(status, _status));
        status = _status;
        emit statusChanged(_status);
    }
}

bool AbstractClient::canTransition(const ClientStatus from, const ClientStatus to)
{
    if (to == StatusDisconnected) {
        // Any stage falls back to idle when the socket closes, a response aborts
        // the flow, or the user disconnects.
        return from != StatusDisconnected;
    }

    switch (from) {
        case StatusDisconnected:
            return to == StatusConnecting || to == StatusRegistering || to == StatusActivating ||
                   to == StatusRequestingForgotPassword || to == StatusSubmitForgotPasswordReset ||
                   to == StatusSubmitForgotPasswordChallenge;
        case StatusConnecting:
        case StatusRegistering:
        case StatusActivating:
            // Server identification chooses between logging in, registering and
            // the reset flows, while a protocol-version mismatch goes to Disconnecting.
            return to == StatusGettingPasswordSalt || to == StatusLoggingIn || to == StatusDisconnecting;
        case StatusRequestingForgotPassword:
        case StatusSubmitForgotPasswordReset:
        case StatusSubmitForgotPasswordChallenge:
            // One-shot flows: the response (or a protocol mismatch) ends them.
            return to == StatusDisconnecting;
        case StatusGettingPasswordSalt:
            return to == StatusLoggingIn;
        case StatusLoggingIn:
            return to == StatusLoggedIn || to == StatusPasswordChangeRequired || to == StatusDisconnecting;
        case StatusLoggedIn:
        case StatusPasswordChangeRequired:
        case StatusDisconnecting:
            return false;
    }
    return false;
}

void AbstractClient::sendCommand(const CommandContainer &cont)
{
    sendCommand(new PendingCommand(cont));
}

void AbstractClient::sendCommand(PendingCommand *pend)
{
    pend->moveToThread(thread());
    emit sigQueuePendingCommand(pend);
}

void AbstractClient::queuePendingCommand(PendingCommand *pend)
{
    // This function is always called from the client thread via signal/slot.
    const int cmdId = getNewCmdId();
    pend->getCommandContainer().set_cmd_id(cmdId);

    pendingCommands.insert(cmdId, pend);

    pend->startTiming();
    sendCommandContainer(pend->getCommandContainer());
}

namespace
{
constexpr int STATS_EMIT_INTERVAL_MS = 1000;
// Game actions are what players perceive as lag. Surface unusually slow ones
// without requiring debug logging to be enabled.
constexpr qint64 SLOW_GAME_COMMAND_WARN_MS = 1500;
} // namespace

void AbstractClient::recordLatency(PendingCommand &pend)
{
    const qint64 elapsed = pend.elapsedMs();
    if (elapsed < 0) {
        return;
    }

    latencyTracker.addSample(elapsed);

    if (AbstractClientLog().isDebugEnabled()) {
        qCDebug(AbstractClientLog).noquote()
            << "command RTT:" << elapsed << "ms (cmd_id" << pend.getCommandContainer().cmd_id() << ")";
    }

    if (elapsed >= SLOW_GAME_COMMAND_WARN_MS && pend.getCommandContainer().game_command_size() > 0) {
        qCWarning(AbstractClientLog).noquote()
            << "slow game command round trip:" << elapsed << "ms | " << getSafeDebugString(pend.getCommandContainer());
    }

    // Emit aggregated stats at most once per StatsEmitIntervalMs so that the
    // per-command hot path stays free of signal traffic. The keepalive ping
    // guarantees a fresh sample roughly every second while connected.
    if (!statsEmitClockStarted || statsEmitClock.elapsed() >= STATS_EMIT_INTERVAL_MS) {
        statsEmitClock.start();
        statsEmitClockStarted = true;
        const LatencyTracker::Stats stats = latencyTracker.stats();

        QList<int> samples;
        samples.reserve(stats.sampleCount);
        for (qint64 sample : latencyTracker.recentSamples()) {
            samples.append(static_cast<int>(sample));
        }

        emit pingStatsUpdated(stats, samples);
    }
}

void AbstractClient::clearLatencyStats()
{
    latencyTracker.clear();
    statsEmitClockStarted = false;
    emit pingStatsUpdated(LatencyTracker::Stats{}, {});
}

PendingCommand *AbstractClient::prepareSessionCommand(const ::google::protobuf::Message &cmd)
{
    CommandContainer cont;
    SessionCommand *c = cont.add_session_command();
    c->GetReflection()->MutableMessage(c, cmd.GetDescriptor()->FindExtensionByName("ext"))->CopyFrom(cmd);
    return new PendingCommand(cont);
}

PendingCommand *AbstractClient::prepareRoomCommand(const ::google::protobuf::Message &cmd, int roomId)
{
    CommandContainer cont;
    RoomCommand *c = cont.add_room_command();
    cont.set_room_id(roomId);
    c->GetReflection()->MutableMessage(c, cmd.GetDescriptor()->FindExtensionByName("ext"))->CopyFrom(cmd);
    return new PendingCommand(cont);
}

PendingCommand *AbstractClient::prepareModeratorCommand(const ::google::protobuf::Message &cmd)
{
    CommandContainer cont;
    ModeratorCommand *c = cont.add_moderator_command();
    c->GetReflection()->MutableMessage(c, cmd.GetDescriptor()->FindExtensionByName("ext"))->CopyFrom(cmd);
    return new PendingCommand(cont);
}

PendingCommand *AbstractClient::prepareAdminCommand(const ::google::protobuf::Message &cmd)
{
    CommandContainer cont;
    AdminCommand *c = cont.add_admin_command();
    c->GetReflection()->MutableMessage(c, cmd.GetDescriptor()->FindExtensionByName("ext"))->CopyFrom(cmd);
    return new PendingCommand(cont);
}

PendingCommand *AbstractClient::prepareDeveloperCommand(const ::google::protobuf::Message &cmd)
{
    CommandContainer cont;
    DeveloperCommand *c = cont.add_developer_command();
    // A developer command message may also be usable through other command
    // families, so select the extension scoped to DeveloperCommand rather than
    // guessing by name.
    const ::google::protobuf::Descriptor *cmdDescriptor = cmd.GetDescriptor();
    const ::google::protobuf::Descriptor *developerDescriptor = DeveloperCommand::descriptor();
    const ::google::protobuf::FieldDescriptor *developerExtension = nullptr;
    for (int i = 0; i < cmdDescriptor->extension_count(); ++i) {
        if (cmdDescriptor->extension(i)->containing_type() == developerDescriptor) {
            developerExtension = cmdDescriptor->extension(i);
            break;
        }
    }
    Q_ASSERT(developerExtension != nullptr);
    c->GetReflection()->MutableMessage(c, developerExtension)->CopyFrom(cmd);
    return new PendingCommand(cont);
}
