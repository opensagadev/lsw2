// from saga-pc src/legoapi/items/objects/game_obj.h
#ifndef PARTS_H
#define PARTS_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "gameapi/effects/objects/part.h"
    void KillParts(GAMEOBJECT *object, int, int, int, int);
    int KillGameObject(GAMEOBJECT *object, int reason);
#ifdef __cplusplus
}
#endif

#define KILL_REASON_REMOVED 4 /* removed without debris or script; its rider goes too and the creature may respawn */
#define KILL_REASON_KILLED 2  /* an ordinary death: debris, the "BeenKilled" script */

#endif
