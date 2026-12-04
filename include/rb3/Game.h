#ifndef _GAME_H
#define _GAME_H

#include "rb3/Data.h"

// result codes carried by GameEndedMsg
typedef enum _EndGameResult
{
    kRestart = 0,
    kLost = 1,
    kWon = 2,
    kWonFinale = 3,
    kSkip = 4,
    kQuit = 5
} EndGameResult;

extern void SetMusicSpeed(void *thisGame, float speed);
extern void *GameConstruct(void *thisGame);
extern void *GameDestruct(void *thisGame, int r4);
extern int *GameGetActivePlayer(void *thisGame, int playerIndex);
// Game::OnMsg(const GameEndedMsg &), called once when a song ends
extern DataNode *GameOnGameEnded(DataNode *ret, void *thisGame, void *msg);

#endif // _GAME_H