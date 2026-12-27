// from saga-pc src/legoapi/render/light/surfaces.h
#ifndef SURFACES_H
#define SURFACES_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#define TERSURFACE_REFLECTIVE 2

typedef struct TERSURFACE_s {
    float movement_scale;
    unsigned char unknown_04[2];
    unsigned char flags;
    unsigned char unknown_07;
} TERSURFACE;

#ifdef __cplusplus
extern "C" {
#endif
    extern TERSURFACE g_unk00645630[];
    void InitSurfaceInfo(GAMEOBJECT *object);
    int SetObjOnSurface(GAMEOBJECT *object, int mode);
#ifdef __cplusplus
}
#endif

#endif
