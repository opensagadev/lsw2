#ifndef NEWTERRAIN_H
#define NEWTERRAIN_H

#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/numath.h"

/* What a shadow cast finds under a point: the floor, the roof, and the same for the
 * triangles with a terrain filter ("extra"). */
typedef struct shadinfo_s {
    float y;
    NUVEC norm;
    int info;
    float roof_y;
    NUVEC roof_norm;
    int roof_info;
    float extra_y;
    NUVEC extra_norm;
    int extra_info;
    float extra_roof_y;
    NUVEC extra_roof_norm;
    int extra_roof_info;
} SHADINFO;

#ifdef __cplusplus
extern "C" {
#endif

    /* The normals under the last NewShadowEx. */
    extern NUVEC ShadNorm;
    extern NUVEC ShadRoofNorm;
    extern NUVEC EShadNorm;
    extern NUVEC EShadRoofNorm;

    void TerrainSetCur(void *CurrentScene);
    void *TerrainGetCur(void);
    float NewRayCastGetTOFI(void);
    int NewRayCastGetImpactTerrainType(void);
    float NewRayCastGetEmbedDist(void);
    void FullReflect(NUVEC *N, NUVEC *L, NUVEC *R);
    float NewShadowEx(NUVEC *ppos, float size, float ytol, float eytol, int extra_mask);
    float NewShadow(NUVEC *ppos, float size, float ytol, int extramask);
    void PlatOnOff(int platform, int on);
    void NewTerrPlatformsOff(void);
    int ShadowInfo(void);
    int EShadowInfo(void);

#ifdef __cplusplus
}

struct RayResult;
struct KdTerrain;

RayResult *NewTerrainGetRayCastResult(void);
void NuShadow(KdTerrain *t, NUVEC *ppos, float ytol, float eytol, int extra_mask, SHADINFO &rv);
#endif

#ifdef __cplusplus
extern "C" {
#endif
    int FindPlatInst(int);
#ifdef __cplusplus
}
#endif

#endif
