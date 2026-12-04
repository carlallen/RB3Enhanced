/*
    RB3Enhanced - GameHooks.h
    Hooks for the Game state.
*/

#include "rb3/Data.h"

void *GameConstructHook(void *theGame);
void *GameDestructHook(void *theGame, int r4);
// sends RB3E_EVENT_SCORE when a song has been finished
DataNode *GameOnGameEndedHook(DataNode *ret, void *theGame, void *msg);
