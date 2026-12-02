/**
 * @file game_state.h
 * @ingroup GameLogic
 */
//! \todo Document this file.

#ifndef COCKATRICE_GAME_STATE_H
#define COCKATRICE_GAME_STATE_H

#include <QList>
#include <QObject>
#include <QString>
#include <qtmetamacros.h>

class AbstractGame;
class AbstractClient;
class QTimer;

class GameState : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Where the client stands in the life of one game.
     *
     * The client learns the game in two steps: it joins (the server sends the
     * join event, then a full game state), and later the game starts, stops or
     * is closed. `gameStateKnown`, `resuming` and `gameClosed` used to be three
     * independent bools, so combinations such as "closed but unknown" or
     * "resuming without ever running" were representable and only the readers
     * knew which ones were real. They are now states:
     *
     * - `Joining`: joined, no game state received yet.
     * - `Resuming`: the first game state already showed a running game, so this
     *   client is re-entering a match in progress rather than seeing it start.
     * - `Running`: the game started after its state was known.
     * - `Stopped`: the state is known and the game is not running (waiting for a
     *   start, or the game ended while the tab is still open).
     * - `Closed`: the server closed the game.
     *
     * `GameMetaInfo::started` stays the protobuf-facing flag; this machine is
     * its client-side lifecycle and is what the event handler branches on.
     */
    enum class State
    {
        Joining,
        Resuming,
        Running,
        Stopped,
        Closed,
    };

    explicit GameState(AbstractGame *parent,
                       int secondsElapsed,
                       int hostId,
                       bool isLocalGame,
                       QList<AbstractClient *> clients,
                       int currentPhase);

    void setHostId(int _hostId)
    {
        if (hostId == _hostId) {
            return;
        }
        hostId = _hostId;
        emit hostChanged(hostId);
    }

    QList<AbstractClient *> getClients() const
    {
        return clients;
    }

    bool getIsLocalGame() const
    {
        return isLocalGame;
    }

    bool isResuming() const
    {
        return state == State::Resuming;
    }

    bool isGameStateKnown() const
    {
        return state != State::Joining;
    }

    bool isStarted() const
    {
        return state == State::Running || state == State::Resuming;
    }

    int getCurrentPhase() const
    {
        return currentPhase;
    }

    void setCurrentPhase(int phase)
    {
        currentPhase = phase;
        emit activePhaseChanged(phase);
    }

    void setActivePlayer(int activePlayerId)
    {
        activePlayer = activePlayerId;
        emit activePlayerChanged(activePlayer);
    }

    int getActivePlayer() const
    {
        return activePlayer;
    }

    /**
     * @brief Record that a game state event arrived.
     *
     * The first one moves a joining client to `Stopped`; a running game has
     * already moved it to `Resuming` from the start event, and every later
     * event is a no-op here.
     */
    void markGameStateKnown()
    {
        if (state == State::Joining) {
            setState(State::Stopped);
        }
    }

    /**
     * @brief Record that the server closed the game. Terminal.
     */
    void markGameClosed()
    {
        setState(State::Closed);
    }

    bool isGameClosed() const
    {
        return state == State::Closed;
    }

    /**
     * @brief Follow the `GameMetaInfo::started` signal through the machine.
     *
     * A start moves `Joining` to `Resuming` (the first state we saw was already
     * running) or `Stopped` to `Running`; a stop returns either running state to
     * `Stopped`. The signals are emitted after the transition, so a receiver
     * that reads the state during the slot sees the new one.
     */
    void onStartedChanged(bool _started)
    {
        if (_started) {
            if (state == State::Joining) {
                setState(State::Resuming);
            } else if (state == State::Stopped) {
                setState(State::Running);
            }
            emit gameStarted(_started);
        } else {
            if (state == State::Running || state == State::Resuming) {
                setState(State::Stopped);
            }
            emit gameStopped();
        }
    }

    /**
     * @brief Whether the machine may move from one state to another.
     *
     * Exposed so the transition table can be tested without a game.
     */
    [[nodiscard]] static bool canTransition(State from, State to)
    {
        switch (from) {
            case State::Joining:
                return to == State::Resuming || to == State::Stopped || to == State::Closed;
            case State::Resuming:
                return to == State::Stopped || to == State::Closed;
            case State::Running:
                return to == State::Stopped || to == State::Closed;
            case State::Stopped:
                return to == State::Running || to == State::Closed;
            case State::Closed:
                return false;
        }
        return false;
    }

    int getHostId() const
    {
        return hostId;
    }

    void setSeatOrder(const QList<int> &order)
    {
        if (seatOrder != order) {
            seatOrder = order;
            emit seatOrderChanged(seatOrder);
        }
    }

    QList<int> getSeatOrder() const
    {
        return seatOrder;
    }

    int getSecondsElapsed() const
    {
        return secondsElapsed;
    }

signals:
    void updateTimeElapsedLabel(QString newTime);
    void gameStarted(bool resuming);
    void gameStopped();
    void activePhaseChanged(int activePhase);
    void activePlayerChanged(int playerId);
    void hostChanged(int hostId);
    void seatOrderChanged(const QList<int> &seatOrder);

public slots:
    void incrementGameTime();
    void setGameTime(int _secondsElapsed);

public:
    static QString formatElapsedTime(int _secondsElapsed);

private:
    void setState(State next);

    QTimer *gameTimer;
    int secondsElapsed;
    int hostId;
    const bool isLocalGame;
    QList<AbstractClient *> clients;
    State state;
    int currentPhase;
    int activePlayer;
    //! Player ids in seating (turn) order, first to play first. Empty until the
    //! server sends an order, in which case players are laid out in id order.
    QList<int> seatOrder;
};

#endif // COCKATRICE_GAME_STATE_H
