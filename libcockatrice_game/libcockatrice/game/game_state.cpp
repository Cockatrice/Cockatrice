#include "game_state.h"

#include "abstract_game.h"

#include <QChar>
#include <QTimer>

class AbstractClient;

GameState::GameState(AbstractGame *parent,
                     int _secondsElapsed,
                     int _hostId,
                     bool _isLocalGame,
                     const QList<AbstractClient *> _clients,
                     int _currentPhase)
    : QObject(parent), gameTimer(nullptr), secondsElapsed(_secondsElapsed), hostId(_hostId), isLocalGame(_isLocalGame),
      clients(_clients), state(State::Joining), currentPhase(_currentPhase), activePlayer(-1)
{
    gameTimer = new QTimer(this);
    gameTimer->setInterval(1000);
    connect(gameTimer, &QTimer::timeout, this, &GameState::incrementGameTime);
    gameTimer->start();
}

void GameState::setState(State next)
{
    if (state == next) {
        return;
    }
    // Every edge is listed in canTransition(). A call that is not legal is a bug
    // in the event handler, not a condition a caller can recover from.
    Q_ASSERT(canTransition(state, next));
    state = next;
}

void GameState::incrementGameTime()
{
    setGameTime(++secondsElapsed);
}

void GameState::setGameTime(int _secondsElapsed)
{
    secondsElapsed = _secondsElapsed;
    emit updateTimeElapsedLabel(formatElapsedTime(_secondsElapsed));
}

QString GameState::formatElapsedTime(int _secondsElapsed)
{
    int seconds = _secondsElapsed;
    int minutes = seconds / 60;
    seconds -= minutes * 60;
    int hours = minutes / 60;
    minutes -= hours * 60;

    return QString::number(hours).rightJustified(2, '0') + ":" + QString::number(minutes).rightJustified(2, '0') + ":" +
           QString::number(seconds).rightJustified(2, '0');
}
