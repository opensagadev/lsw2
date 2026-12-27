// from saga-pc src/legoapi/render/core/screen.h
#ifndef SCREEN_H
#define SCREEN_H

#include "common.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/numtl.h"

/* The fog and the depth of field haze as they are drawn: the colours as floats, then packed. */
typedef struct GAMEFOG_STATE {
    float r;
    float g;
    float b;
    float a;
    float start;
    float end;
    float blur;
    unsigned int colour;
    float unknown_20;
    float haze_r;
    float haze_g;
    float haze_b;
    float haze_a;
    unsigned int haze_colour;
} GAMEFOG_STATE;

#ifdef __cplusplus
extern "C" {
#endif

    extern GAMEFOG_STATE GameFog;
    extern int Paused;
    extern int back_rgba[2];
    extern float MainRenderTime;
    extern float pause_fade;
    extern int pause_rndr_on;
    extern int editor_active;
    extern int screendump;
    extern NUMTL *FadeMtl;
    extern NUMTL *FadeMtl2;
    extern NUMTL *SolidMtl;

    int MoveScreen(void);
    void SetScreenPos(void);
    void InitScreenPos(void);
    void RestoreScreenPos(void);
    void FadeOut(void);
    void UpdateFade(void);
    void StartFadeUp(void);
    void DrawFade(void);
    void ReleasePauseRenderRT(void);
    void InitPauseRender(void);
    void GrabPauseScreen(void);
    void DrawPauseScreen(void);
    void DrawPauseFade(void);
    void ClearPause(void);
    void FinishLoop(int frames);
    void FadeLoop(char *text, int direction, float duration);
    void ResetGameFog(void);
    void UpdateGameFog(void);
    void ResetStarFieldColours(void);
    void UpdateStarFieldColours(int instant);
    void GameDisplaySettings(int *colours);
    void SetSpotLightMode(void);
    void WidescreenCode(void);
    void InitStarField(void);
    void DrawStarField(float alpha);
    void HandlePauseRender(void);

#ifdef __cplusplus
}
#endif

#endif
