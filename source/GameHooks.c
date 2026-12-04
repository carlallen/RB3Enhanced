/*
    RB3Enhanced - GameHooks.c
    Hooks for the Game state.
*/

#include <string.h>
#include <stdio.h>
#include "ports.h"
#include "net_events.h"
#include "rb3/Game.h"
#include "rb3/Symbol.h"
#include "rb3/SongMetadata.h"
#include "rb3/BandUser.h"
#include "rb3/BandUserMgr.h"
#include "rb3/BandSongMgr.h"
#include "rb3/MetaPerformer.h"
#include "rb3/RockCentralGateway.h"
#include "config.h"
#include "rb3enhanced.h"
#include "GameHooks.h"

// the score of the player in overshell slot n, or 0 if nobody is in that slot
#define SLOT_SCORE(n) "{if_else $rb3e_u" #n " {if_else {$rb3e_u" #n " player} {{$rb3e_u" #n " player} score} 0} 0}"
// collects the final band score, star count and per-slot scores and sends them with rb3e_send_score
static char ScoreSendScript[] =
    "{if {exists band_0}"
    " {do"
    " ($rb3e_bp {band_0 band_performer})"
    " ($rb3e_u0 {user_mgr get_user_from_slot 0})"
    " ($rb3e_u1 {user_mgr get_user_from_slot 1})"
    " ($rb3e_u2 {user_mgr get_user_from_slot 2})"
    " ($rb3e_u3 {user_mgr get_user_from_slot 3})"
    " {rb3e_send_score {$rb3e_bp score} {$rb3e_bp num_stars} " SLOT_SCORE(0) " " SLOT_SCORE(1) " " SLOT_SCORE(2) " " SLOT_SCORE(3) "}}}";

void RB3E_SendScoreEvent(RB3E_EventScore *score)
{
    RB3E_SendEvent(RB3E_EVENT_SCORE, score, sizeof(RB3E_EventScore));
}

DataNode *GameOnGameEndedHook(DataNode *ret, void *theGame, void *msg)
{
    // Message holds a DataArray of (type result ms). MSVC puts the vtable pointer
    // before mData, CodeWarrior puts it after.
#ifdef RB3E_XBOX
    DataArray *msgData = *(DataArray **)((char *)msg + 4);
#else
    DataArray *msgData = *(DataArray **)msg;
#endif
    int result = msgData->mNodes->n[2].value.intVal;
    GameOnGameEnded(ret, theGame, msg);
    RB3E_DEBUG("Game ended with result %i", result);
    // only send the score when the song was actually finished (not failed, skipped, restarted or quit)
    if (config.EnableEvents && (result == kWon || result == kWonFinale))
        ExecuteDTA(PORT_ROCKCENTRALGATEWAY, ScoreSendScript);
    return ret;
}

void *GameConstructHook(void *theGame) // You just lost
{
    char in_game = 0x01;
    int song_id;
    int i;
    SongMetadata *metadata;
    BandUser *bandUser;
    RB3E_EventBandInfo bandevent = {0};
#ifdef RB3E_XBOX
    Symbol song;
    GetSongShortname(&song, *(int *)PORT_THEMETAPERFORMER);
#else
    Symbol song = GetSongShortname(*(int *)PORT_THEMETAPERFORMER);
#endif
    if (song.sym != NULL)
    {
        RB3E_SendEvent(RB3E_EVENT_SONG_SHORTNAME, song.sym, strlen(song.sym));
        song_id = GetSongIDFromShortname((BandSongMgr *)PORT_THESONGMGR, song, 1);
        RB3E_DEBUG("GetSongIDFromShortname(%s) = %i", song.sym, song_id);
        metadata = GetMetadata((BandSongMgr *)PORT_THESONGMGR, song_id);
        if (metadata != NULL)
        {
            RB3E_DEBUG("Metadata: %p", metadata);
            RB3E_DEBUG("Started song: '%s' - %s (ID: %i, %s)", metadata->title.buf, metadata->artist.buf, metadata->song_id, metadata->shortname.sym);
            RB3E_SendEvent(RB3E_EVENT_SONG_NAME, metadata->title.buf, metadata->title.length);
            RB3E_SendEvent(RB3E_EVENT_SONG_ARTIST, metadata->artist.buf, metadata->artist.length);
        }
    }
    for (i = 0; i < 4; i++)
    {
        bandUser = GetBandUserFromSlot(*(int *)PORT_THEBANDUSERMGR, i);
        if (bandUser != NULL)
        {
            RB3E_DEBUG("BandUser %i: %p - Track: %i, Controller: %i, Difficulty: %i", i, bandUser, bandUser->trackType, bandUser->controllerType, bandUser->difficulty);
            bandevent.MemberExists[i] = 1;
            bandevent.Difficulty[i] = bandUser->difficulty;
            bandevent.TrackType[i] = bandUser->trackType;
        }
        else
        {
            bandevent.MemberExists[i] = 0;
        }
    }
    RB3E_SendEvent(RB3E_EVENT_BAND_INFO, &bandevent, sizeof(bandevent));
    RB3E_SendEvent(RB3E_EVENT_STATE, &in_game, sizeof(in_game));
    return GameConstruct(theGame);
}

void *GameDestructHook(void *theGame, int r4)
{
    char in_game = 0x00;
    RB3E_SendEvent(RB3E_EVENT_STATE, &in_game, sizeof(in_game));
    
#ifdef RB3E_XBOX
    // When not in-game, turn off the stage-kit lights.
    // Fixes the RB3 bug(?) that leaves 2 red leds on when exiting the score view screen.
    StagekitSetStateHook(0x00, 0xFF);    
#endif

    return GameDestruct(theGame, r4);
}
