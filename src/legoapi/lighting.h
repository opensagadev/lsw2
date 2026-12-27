// from saga-pc src/legoapi/render/light/lighting.h
#ifndef LIGHTING_H
#define LIGHTING_H

#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/rtl/rtl.h"
#include "nu2api/numath/numath.h"

struct WORLDINFO_s;

#ifdef __cplusplus
extern "C" {
#endif

    extern RTLDATA LevelLightingData;
    extern float GhostLightMul;
    extern float GhostLightTargetMul;

    void SetLights(NUVEC *colour0, NUVEC *direction0, NUVEC *colour1, NUVEC *direction1, NUVEC *colour2, NUVEC *direction2, NUVEC *ambient);
    void SetLights_RTLDATA(RTLDATA *data, float scale);
    void SetLevelLights(float scale);
    void SetPanelLights(float intensity);
    void SetCreatureLights(APIOBJECT *object);
    void ResetLights(NUVEC *position, RTLDATA *packet);
    void FindAndSetLights(NUVEC *position, float scale);
    void LoadLights(struct WORLDINFO_s *world);
    void LightEverythingInEditor(struct WORLDINFO_s *world);
    void InitGameObjSabreLights(void);
    void FreeGameObjSabreLights(void);

#ifdef __cplusplus
}
#endif

#endif
