#ifndef NUVPORT_H
#define NUVPORT_H

#include "nu2api/numath/numath.h"
#include "nu2api/nucore/nutypes.h"

typedef struct nuviewport_s {
    int x;
    int y;
    int width;
    int height;
    float zmin;
    float zmax;
    float centre_x;
    float centre_y;
    float clipmin_x;
    float clipmin_y;
    float clipmax_x;
    float clipmax_y;
    float clip_w;
    float clip_h;
    float scis_w;
    float scis_h;
} NUVIEWPORT;

typedef struct nuviewport2_s {
    float x;
    float y;
    float width;
    float height;
    float zmin;
    float zmax;
    float centre_x;
    float centre_y;
    float clipmin_x;
    float clipmin_y;
    float clipmax_x;
    float clipmax_y;
    float clip_w;
    float clip_h;
    float scis_w;
    float scis_h;
} NUVIEWPORT2;

typedef struct nupcviewport_s {
    unsigned int X;
    unsigned int Y;
    unsigned int Width;
    unsigned int Height;
    float MinZ;
    float MaxZ;
} NUPCVIEWPORT;

extern int vport_inval;
extern NUVIEWPORT vpDevice;
extern NUMTX vp_cmtx;
extern NUVIEWPORT vpCurrent;
extern NUMTX vp_smtx;
/* Offset and scale applied to the projection, for tiled hi-res screen dumps. */
extern float vport_hrdump_xoffset;
extern float vport_hrdump_yoffset;
extern float vport_hrdump_xscale;
extern float vport_hrdump_yscale;

void NuVpSetSize(float w, float h);
void NuVpSetPosition2(float x, float y);
void NuVpGetPosition2(float *x, float *y);
void NuVpSetCurrent2(NUVIEWPORT2 *vp);
void NuVpGetCurrent2(NUVIEWPORT2 *vp);
void NuVpRestore(void);
void NuVpSetScalingMtx(void);
void NuVpInit(void);
void NuVpGetClippingMtx(NUMTX *mtx);
void NuVpGetScalingMtx(NUMTX *mtx);
NUVIEWPORT *NuVpGetCurrentViewport(void);
void NuVpUpdate(void);

void d3dGetViewport(NUVIEWPORT *vp);
void d3dSetViewport(NUPCVIEWPORT *vp);

#endif
