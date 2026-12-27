// from saga-pc src/legoapi/render/light/surfaces.h
#ifndef SURFACES_H
#define SURFACES_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#define TERSURFACE_REFLECTIVE 2
#define TERSURFACE_BOLT_MIRROR 0x800
#define TERSURFACE_BOLT_DEFLECT 0x1000

typedef struct TERSURFACE_s {
    float movement_scale;
    unsigned char unknown_04[2];
    u16 flags;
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
