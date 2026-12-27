// from matohero src/nu2api/nu3d/pc/nulight.c
#include "nu2api/nu3d/nulight.h"

#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvec4.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvu0.h"

#include <string.h>

typedef struct nulightcomvtbl_s {
    void *QueryInterface;
    void *AddRef;
    unsigned long(__stdcall *Release)(void *self);
} NULIGHTCOMVTBL;

typedef struct nulightcomobj_s {
    NULIGHTCOMVTBL *lpVtbl;
} NULIGHTCOMOBJ;

static NULIGHTCOMOBJ *nuwater_rt;

static NULIGHTSLOT lights[8];

int nulight_nfree = 8;

int nulight_free = -1;

int nulight_used = -1;

int g_unk03387e44;

int g_unk03387e48;

NUMTL *NuLightAddMat;

NUMTL *NuLightAddMat2;

int NuLgtArcLaserCnt;

int NuLgtArcLaserOldCnt;

void NuLgtSetArcMatEx(int type, NUMTL *material, float u0, float v0, float u1, float v1) {
    if (type >= 4) {
        return;
    }
    NuLgtArcMtl[type].Mtl = material;
    NuLgtArcMtl[type].U0 = u0;
    NuLgtArcMtl[type].V0 = v0;
    NuLgtArcMtl[type].U1 = u1;
    NuLgtArcMtl[type].V1 = v1;
}

void NuLgtSetArcMat(NUMTL *material, float u0, float v0, float u1, float v1) {
    NuLgtSetArcMatEx(0, material, u0, v0, u1, v1);
}

void NuWaterReleaseForReset(void) {
    if (nuwater_rt != NULL) {
        nuwater_rt->lpVtbl->Release(nuwater_rt);
        nuwater_rt = NULL;
    }
}

void NuLightMatInit(void) {
    NuLightAddMat = NuMtlCreate(1);
    NuLightAddMat->diffuse.r = 1.0f;
    NuLightAddMat->diffuse.g = 1.0f;
    NuLightAddMat->diffuse.b = 1.0f;
    NuLightAddMat->attrib.cull = 2;
    NuLightAddMat->attrib.zmode = 1;
    NuLightAddMat->alpha = 0.999f;
    NuLightAddMat->attrib.alpha = 1;
    NuLightAddMat->attrib.afail = 1;
    NuLightAddMat->attrib.utc = 1;
    NuLightAddMat->attrib.vtc = 1;
    NuLightAddMat->attrib.lighting = 2;
    NuLightAddMat->tid = 0;
    NuLightAddMat->sort_pri = 0x100;
    NuMtlUpdate(NuLightAddMat);
    NuLightAddMat2 = NuMtlCreate(1);
    NuLightAddMat2->diffuse.r = 1.0f;
    NuLightAddMat2->diffuse.g = 1.0f;
    NuLightAddMat2->diffuse.b = 1.0f;
    NuLightAddMat2->attrib.cull = 2;
    NuLightAddMat2->attrib.zmode = 1;
    NuLightAddMat2->alpha = 0.999f;
    NuLightAddMat2->attrib.alpha = 2;
    NuLightAddMat2->attrib.afail = 1;
    NuLightAddMat2->attrib.utc = 1;
    NuLightAddMat2->attrib.vtc = 1;
    NuLightAddMat2->attrib.lighting = 2;
    NuLightAddMat2->tid = 0;
    NuLightAddMat2->sort_pri = 0x100;
    NuMtlUpdate(NuLightAddMat2);
}

/* Links the eight light slots into the free list. */
void NuLightInit(void) {
    int i;

    g_unk03387e48 = 0;
    nulight_nfree = 8;
    memset(lights, 0, sizeof(lights));
    for (i = 0; i < 8; i++) {
        lights[i].last = i - 1;
        lights[i].next = i + 1;
    }
    lights[7].next = -1;
    nulight_free = 0;
    nulight_used = -1;
    g_unk03387e44 = 1;
    NuLgtArcLaserCnt = 0;
    NuLgtArcLaserOldCnt = 0;
}
