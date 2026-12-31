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
    extern TERSURFACE TerSurface[32];
    extern TERSURFACE g_unk00645730[11]; /* the water layers */
    void InitSurfaceInfo(void);
    void GetSurfaceInfo(GAMEOBJECT *object, int update_fields, float floor_height);
    int SetPlayerOnSurface(GAMEOBJECT *object, int mode);
#ifdef __cplusplus
}
#endif

#endif
