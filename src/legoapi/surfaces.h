// from saga-pc src/legoapi/render/light/surfaces.h
#ifndef SURFACES_H
#define SURFACES_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#ifdef __cplusplus
extern "C" {
#endif
    void InitSurfaceInfo(GAMEOBJECT *object);
    int SetObjOnSurface(GAMEOBJECT *object, int mode);
#ifdef __cplusplus
}
#endif

#endif
