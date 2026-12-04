/*
    RB3Enhanced - GameHooks.h
    Hooks for the Game state.
*/

#include "rb3/Data.h"

void *GameConstructHook(void *theGame);
void *GameDestructHook(void *theGame, int r4);

struct _RB3E_EventScore;
// sends a score event over the events API
void RB3E_SendScoreEvent(struct _RB3E_EventScore *score);
// sends the final score when a song has been finished
DataNode *GameOnGameEndedHook(DataNode *ret, void *theGame, void *msg);
