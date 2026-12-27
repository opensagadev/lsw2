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
#ifdef __cplusplus
}
#endif

#endif
