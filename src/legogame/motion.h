// from saga-pc src/legoapi/characters/motion.h
#ifndef MOTION_H
#define MOTION_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#ifdef __cplusplus
extern "C" {
#endif
    void StartLaunch(GAMEOBJECT *object);
    void StartBigJump(GAMEOBJECT *, NUVEC *, int, float, float, int);
#ifdef __cplusplus
}
#endif

#endif
