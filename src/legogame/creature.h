#ifndef CREATURE_H
#define CREATURE_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#ifdef __cplusplus
extern "C" {
#endif
    void DeactivateGameObject(GAMEOBJECT *);
    void ResetAICreature(GAMEOBJECT *, AISYS *);
#ifdef __cplusplus
}
#endif

#endif
