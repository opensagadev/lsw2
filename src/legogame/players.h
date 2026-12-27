// from saga-pc src/legoapi/characters/core/players.h
#ifndef PLAYERS_H
#define PLAYERS_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#ifdef __cplusplus
extern "C" {
#endif
    extern int HIGHGAMEOBJECT;
    extern GAMEOBJECT *Obj;
    extern GAMEOBJECT *Player[8];
    extern GAMEOBJECT *player;
    extern GAMEOBJECT *player2;
    extern NUVEC plr_lastpos;
    extern int Door_NextSock; /* the sock that the door the players came through leads to */
#ifdef __cplusplus
}
#endif

#endif
