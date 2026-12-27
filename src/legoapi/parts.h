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
    void SetKillPartMom(NUVEC *momentum);
    void PartStop_Flickerer(PART *part);
    int PartDraw_Flickerer(PART *part);
    void PartImpact_Brick(PART *part);
#ifdef __cplusplus
}
#endif

#define KILL_REASON_REMOVED 4 /* removed without debris or script; its rider goes too and the creature may respawn */
#define KILL_REASON_KILLED 2  /* an ordinary death: debris, the "BeenKilled" script */

#endif
