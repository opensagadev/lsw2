// from saga-pc src/legoapi/items/objects/game_obj.h
#ifndef PARTS_H
#define PARTS_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "gameapi/effects/objects/part.h"
    void KillParts(GAMEOBJECT *object, int animation, int excluded_layer, int mode, float vertical_scale);
    int KillGameObject(GAMEOBJECT *object, int reason);
    extern float GameDeflectPartGravity;
    extern float GameDeflectPartSpeed;
    void PartCollide_3D(PART *part);
    void Game_KillPart(PART *part, int reason);
    void MakeThrowVector(NUVEC *velocity, NUVEC *from, NUVEC *to, NUVEC *to_velocity, float speed, float gravity);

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
