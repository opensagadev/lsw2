// from saga-pc src/legoapi/characters/motion/action_info.h
#ifndef MOVE_H
#define MOVE_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#ifdef __cplusplus
extern "C" {
#endif
    int ZapTarget(GAMEOBJECT *object);
    void EatVictim(GAMEOBJECT *object);
    void ReleaseEat(GAMEOBJECT *);
    int NewBlockAction(GAMEOBJECT *object);
    void ReleaseTakeOver(GAMEOBJECT *object);
    void StartDropOut(GAMEOBJECT *object);
    void StartFlatten(GAMEOBJECT *object, GAMEOBJECT *victim);
    float GetVehicleHoverHeight(GAMEOBJECT *object, float *offset);
    void SetProtocolDroidDeactivatedAction(GAMEOBJECT *object);
#ifdef __cplusplus
}
#endif

#endif
