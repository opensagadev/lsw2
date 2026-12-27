// from saga-pc src/legoapi/screen.cpp
extern "C" {
#include "legoapi/screen.h"
#include "legoapi/cutscenes.h"
#include "legoapi/levels.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apitext.h"
#include "gameapi/rtl/rtl.h"
#include "nu2api/gamelib/gcutscn.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
}

#include <string.h>

extern "C" {
    /* The display options of the game, and those that the options menu works on. */
    typedef struct OPTIONSSAVE {
        int unknown_00;
        unsigned char unknown_04[3];
        signed char screen_x;
        signed char screen_y;
        unsigned char unknown_09;
        unsigned char widescreen;
    } OPTIONSSAVE;

    /* One entry of the area list, from its flags on. */
    typedef struct AREAFLAGS {
        unsigned char flags;
        unsigned char unknown_01[0x6b];
    } AREAFLAGS;

    extern OPTIONSSAVE g_unk03710b24;
    extern OPTIONSSAVE g_unk03711530;
    extern int NewLData;
    extern int LastLData;
    extern int GAMEDEMO;
    extern int waiting_for_level;
    extern int gone_through_door_to_new_level;
    extern int cut_waiting_for_new_level;
    extern int waiting_for_new_level;
    extern NUGSCN *backdrop_scene;
    extern LEVELDATA LDataList[];
    extern int g_unk03707784;
    extern NUMTX g_unk03735d98;
    extern AREAFLAGS g_unk0064bba2[];
    extern int g_unk006439cc;
    extern int g_unk0064c7b4;
    extern float CutBorderScale;
    extern int g_unk0066a2b0;
    extern int g_unk0066a37c;
    extern int g_unk00641be8;
    extern NUGSCN *g_unk0066a3c0;
    extern VARIPTR g_unk0066a3dc;
    extern VARIPTR g_unk0066a3e0;
    extern int g_unk0370b0c0;
    extern float g_unk037063c4;
    extern float g_unk03713104;
    extern signed char g_unk03707940;
    extern float g_unk0066bc7c;
    extern unsigned char g_unk0066bce2;
    extern unsigned char g_unk0066bcfc[];
    extern float CutSceneCameraFocalLength;

    void dummyFunc2Arg(int x, int y);
    unsigned char nupc_getwidescreen(void);
    int GetMenuID(void);
    void SetGameFog(void);
    void PauseGameMusic(void);
    void RestoreGameMusic(void);
    void NudxTx_CopyBackBuffer0(int texture);
}

int g_unk03700474 = 0;
int g_unk03700478 = 0;
int g_unk037004b4 = 0;
int g_unk037004b8 = 0;
NUHSPECIAL RenderBackdropSpecials[4] = {0};
float dof_fstop = 0;
GAMEFOG_STATE GameFog = {0};
int back_rgba[2] = {0};
NUMTL *ScreenFadeMtl = 0;
float pause_fade = 0;

float g_unk0064e5f8 = 1.0f;
int g_unk0064e5fc = 1;
int g_unk0064e600 = 1;
float ScreenPauseFadeSpeed = 2.0f;
float g_unk0064e608 = 32.0f;
float g_unk0066b3b8 = 0;
int g_unk0066b3bc = 0;
int g_unk0066b3c0 = 0;
int g_unk0066b3c4 = 0;
int g_unk0066b3c8 = 0;
int pause_rndr_on = 0;
int old_pause_state = 0;
static int pause_rt = 0;
int g_unk0066b3d8 = 0;
int g_unk0066b3dc = 0;
int g_unk0066b3e0 = 0;
int g_unk0066b3e4 = 0;

static float GameFogTime = 0;
static void *GameFogSet = 0;
static float GameFogDuration = 0;
static GAMEFOG_STATE GameFogOld = {0};
static NUMTL *g_unk0066b374 = 0;
static NUMTL *pause_rndr_mtl = 0;
static int GameFogSnap = 0;
static GAMEFOG_STATE GameFogNew = {0};
float GameFogDefaultFStop = 4.5f;
static float RenderBackdropTargetTopR = 0.0f;
static float RenderBackdropTargetTopG = 0.0f;
static float RenderBackdropTargetTopB = 0.0f;
static float RenderBackdropTargetBottomR = 0.0f;
static float RenderBackdropTargetBottomG = 0.0f;
static float RenderBackdropTargetBottomB = 24.0f;
static float RenderBackdropTopR = 0.0f;
static float RenderBackdropTopG = 0.0f;
static float RenderBackdropTopB = 0.0f;
static float RenderBackdropBottomR = 0.0f;
static float RenderBackdropBottomG = 0.0f;
static float RenderBackdropBottomB = 24.0f;
static float RenderBackdropWait = 0.0f;

extern "C" int MoveScreen(void) {
    int moved = 0;
    int distance = g_unk03700478 - g_unk037004b4;
    if (distance != 0) {
        distance /= 4;
        if (distance != 0) {
            g_unk037004b4 += distance;
        } else if (g_unk037004b4 < g_unk03700478) {
            ++g_unk037004b4;
        } else if (g_unk037004b4 > g_unk03700478) {
            --g_unk037004b4;
        }
        moved = 1;
    }
    distance = g_unk03700474 - g_unk037004b8;
    if (distance != 0) {
        distance /= 4;
        if (distance != 0) {
            g_unk037004b8 += distance;
        } else if (g_unk037004b8 < g_unk03700474) {
            ++g_unk037004b8;
        } else if (g_unk037004b8 > g_unk03700474) {
            --g_unk037004b8;
        }
        moved = 1;
    }
    return moved;
}

extern "C" void SetScreenPos(void) {
    dummyFunc2Arg(g_unk037004b4 * 4, g_unk037004b8 * 2);
}

extern "C" void InitScreenPos(void) {
    g_unk037004b4 = g_unk03700478 = g_unk03710b24.screen_x;
    g_unk037004b8 = g_unk03700474 = g_unk03710b24.screen_y;
}

extern "C" void RestoreScreenPos(void) {
    g_unk03700478 = g_unk03710b24.screen_x;
    g_unk03700474 = g_unk03710b24.screen_y;
}

extern "C" void FadeOut(void) {
    do {
        g_unk0064e5fc = 1 << (qrand() / 0x4000);
    } while (g_unk0064e5fc == g_unk0064e600);
    g_unk0064e600 = g_unk0064e5fc;
    g_unk0066b3b8 = 2.0f;
    if (g_unk006439cc == -1) {
        if (NewLData == -1) {
            return;
        }
        if ((g_unk0064c7b4 == -1 || LDataList[NewLData].area_index != g_unk0064c7b4) && !(WORLD->current_level->flags & LEVEL_STATUS) &&
            WORLD->level_idx != 0xb3) {
            return;
        }
    }
    if (GAMEDEMO != 0 && (NewLData == 0xb0 || NewLData == 0xb1)) {
        return;
    }
    g_unk0064e5f8 = 1.0f;
    if (((WORLD->current_level->flags & LEVEL_STATUS) || WORLD->level_idx == 0xb3) && NewLData == 0xb2) {
        g_unk0066b3c0 = 0;
        g_unk0066b3c4 = 1;
    } else if (((WORLD->current_level->flags & LEVEL_STATUS) || WORLD->level_idx == 0xb3) && NewLData == 0xb0) {
        g_unk0066b3c0 = 0;
        g_unk0066b3c4 = 0;
    } else {
        g_unk0066b3c0 = 1;
        g_unk0066b3c4 = 0;
    }
}

extern "C" void UpdateFade(void) {
    float old = g_unk0064e5f8;
    g_unk0064e5f8 += g_unk0066b3b8 * FRAMETIME;
    if (g_unk0064e5f8 > 1.0f) {
        g_unk0064e5f8 = 1.0f;
    } else if (g_unk0064e5f8 < -0.1f) {
        g_unk0064e5f8 = -0.1f;
    }
    if (old < 1.0f && g_unk0064e5f8 == 1.0f) {
        g_unk0066b3bc = 1;
    } else if (g_unk0066b3bc != 0) {
        --g_unk0066b3bc;
    }
    if (g_unk0064e5f8 == -0.1f || g_unk0064e5f8 == 1.0f) {
        g_unk0066b3b8 = 0.0f;
    }
    if (g_unk0064e5f8 == -0.1f && old > -0.1f) {
        g_unk0066b3c0 = 0;
    }
}

extern "C" void StartFadeUp(void) {
    if (g_unk0066b3c4 != 0) {
        g_unk0064e5f8 = -0.1f;
        g_unk0066b3b8 = 0.0f;
        g_unk0066b3c4 = 0;
        return;
    }
    g_unk0064e5f8 = 1.0f;
    if (g_unk0066a2b0 == 0 && g_unk0066b3c0 == 0) {
        g_unk0066b3b8 = -2.0f;
        return;
    }
    g_unk0066b3b8 = -1.0f;
    if (CUTSTOPGAME == 0) {
        PlaySfx("WipeScreen", NULL);
    }
}

static void DrawFadeScreenWipe(void) {
    int x = 0;
    int y = 0;
    int width = 0x2800;
    int height = 0xe00;
    int position;
    float edge = g_unk0064e5f8;
    int skip_solid = edge < 0.0f;
    NUCOLOUR32 colours[4];

    if ((g_unk0064e5fc & 3) != 0) {
        if ((g_unk0064e5fc & 1) != 0) {
            if (g_unk0066b3b8 > 0.0f) {
                colours[0] = 0x80000000;
                colours[1] = 0;
                colours[2] = 0x80000000;
                colours[3] = 0;
                x = 0;
                width = (int)(edge * 10240.0f);
                position = width;
            } else {
                colours[0] = 0;
                colours[1] = 0x80000000;
                colours[2] = 0;
                colours[3] = 0x80000000;
                x = (int)((1.0f - edge) * 10240.0f);
                width = 0x2800 - x;
                position = (int)((1.0f - edge) * 10240.0f - 1024.0f);
            }
        } else {
            if (!(g_unk0066b3b8 > 0.0f)) {
                colours[0] = 0x80000000;
                colours[1] = 0;
                colours[2] = 0x80000000;
                colours[3] = 0;
                x = 0;
                width = (int)(edge * 10240.0f);
                position = width;
            } else {
                colours[0] = 0;
                colours[1] = 0x80000000;
                colours[2] = 0;
                colours[3] = 0x80000000;
                x = (int)((1.0f - edge) * 10240.0f);
                width = 0x2800 - x;
                position = (int)((1.0f - edge) * 10240.0f - 1024.0f);
            }
        }
        NuRndrGradRect2di(position - 0x10, -0x10, 0x410, 0xe10, colours, FadeMtl2);
    } else if ((g_unk0064e5fc & 0xc) != 0) {
        if ((g_unk0064e5fc & 4) != 0) {
            if (g_unk0066b3b8 > 0.0f) {
                colours[0] = 0x80000000;
                colours[1] = 0x80000000;
                colours[2] = 0;
                colours[3] = 0;
                y = 0;
                height = (int)(edge * 3584.0f);
                position = height;
            } else {
                colours[0] = 0;
                colours[1] = 0;
                colours[2] = 0x80000000;
                colours[3] = 0x80000000;
                y = (int)((1.0f - edge) * 3584.0f);
                height = 0xe00 - y;
                position = (int)((1.0f - edge) * 3584.0f - 358.0f);
            }
        } else {
            if (g_unk0066b3b8 > 0.0f) {
                colours[0] = 0;
                colours[1] = 0;
                colours[2] = 0x80000000;
                colours[3] = 0x80000000;
                y = (int)((1.0f - edge) * 3584.0f);
                height = 0xe00 - y;
                position = (int)((1.0f - edge) * 3584.0f - 358.0f);
            } else {
                colours[0] = 0x80000000;
                colours[1] = 0x80000000;
                colours[2] = 0;
                colours[3] = 0;
                y = 0;
                height = (int)(edge * 3584.0f);
                position = height;
            }
        }
        NuRndrGradRect2di(-0x10, position - 0x10, 0x2810, 0x176, colours, FadeMtl2);
    }
    if (skip_solid == 0) {
        NuRndrRect2di(x - 0x10, y - 0x10, width + 0x10, height + 0x10, 0, SolidMtl);
    }
}

extern "C" void DrawFade(void) {
    if (g_unk0066b3c8 != 0) {
        if (WORLD->area_index == 0x1c && g_unk00641be8 != -1) {
            return;
        }
        g_unk0066b3c8 = 0;
        return;
    }
    if (g_unk0066b3c0 == 0 && g_unk0064e5f8 > -0.1f) {
        if (g_unk0064e5f8 < 1.0f) {
            DrawFadeScreenWipe();
        } else {
            NuRndrRect2di(-0x10, -0x10, 0x2810, 0xe10, 0, SolidMtl);
        }
    }
}

extern "C" void ReleasePauseRenderRT(void) {
    if (pause_rt != 0) {
        NuTexReleaseD3D(pause_rt);
    }
}

extern "C" void InitPauseRender(void) {
    NUTEX tex;
    tex.width = 0x200;
    tex.height = 0x200;
    tex.type = (NUTEXTYPE)0xb;
    pause_rt = NuTexCreate(&tex);
    pause_rndr_mtl = NuMtlCreate(1);
    pause_rndr_mtl->attrib.zmode = 3;
    pause_rndr_mtl->attrib.utc = 1;
    pause_rndr_mtl->attrib.vtc = 1;
    pause_rndr_mtl->attrib.filter = 1;
    pause_rndr_mtl->attrib.lighting = 2;
    pause_rndr_mtl->attrib.colour = 1;
    pause_rndr_mtl->alpha = 1.0f;
    pause_rndr_mtl->attrib.alpha = 1;
    pause_rndr_mtl->tid = pause_rt;
    pause_rndr_mtl->sort_pri = 0x7fff;
    NuMtlUpdate(pause_rndr_mtl);
    g_unk0066b374 = NuMtlCreate(1);
    g_unk0066b374->attrib.zmode = 3;
    g_unk0066b374->attrib.utc = 1;
    g_unk0066b374->attrib.vtc = 1;
    g_unk0066b374->attrib.filter = 1;
    g_unk0066b374->attrib.lighting = 2;
    g_unk0066b374->attrib.colour = 1;
    g_unk0066b374->alpha = 1.0f;
    g_unk0066b374->attrib.alpha = 0;
    g_unk0066b374->tid = 1;
    g_unk0066b374->sort_pri = 0x7ffe;
    NuMtlUpdate(g_unk0066b374);
    ScreenFadeMtl = NuMtlCreate(1);
    ScreenFadeMtl->attrib.zmode = 3;
    ScreenFadeMtl->attrib.utc = 1;
    ScreenFadeMtl->attrib.vtc = 1;
    ScreenFadeMtl->attrib.filter = 1;
    ScreenFadeMtl->attrib.lighting = 2;
    ScreenFadeMtl->attrib.colour = 1;
    ScreenFadeMtl->alpha = 1.0f;
    ScreenFadeMtl->attrib.alpha = 1;
    ScreenFadeMtl->tid = 0;
    ScreenFadeMtl->sort_pri = 0x7ffe;
    NuMtlUpdate(ScreenFadeMtl);
    MessageBoxInitMtl();
    pause_rndr_on = 0;
}

static void DrawPauseScreenWipe(void) {
    int x;
    int y;
    int width;
    int height;
    float u0;
    float v0;
    float u1;
    float v1;

    if (NuRndrBeginScene(1)) {
        NUCOLOUR32 colours[4];
        x = -0x20;
        y = -0xc;
        width = 0x2814;
        height = 0xe08;
        u0 = 0.0f;
        v0 = 0.0f;
        u1 = 1.0f;
        v1 = 1.0f;
        if ((g_unk0064e5fc & 3) != 0) {
            if ((g_unk0064e5fc & 1) != 0) {
                colours[0] = 0x808080;
                colours[1] = 0x80808080;
                colours[2] = 0x808080;
                colours[3] = 0x80808080;
                x = (int)((1.0f - g_unk0064e5f8) * 10260.0f);
                u0 = 1.0f - g_unk0064e5f8;
                width -= x;
                NuRndrGradRectUV2di(x - 0x402, y, 0x402, height, u0 - 0.1f, 0.0f, u0, 1.0f, colours, pause_rndr_mtl);
            } else {
                colours[0] = 0x80808080;
                colours[1] = 0x808080;
                colours[2] = 0x80808080;
                colours[3] = 0x808080;
                width = (int)(g_unk0064e5f8 * 10260.0f);
                u1 = g_unk0064e5f8;
                NuRndrGradRectUV2di(width - 0x20, -0xc, 0x402, 0xe08, u1, 0.0f, u1 + 0.1f, 1.0f, colours, pause_rndr_mtl);
            }
        } else if ((g_unk0064e5fc & 0xc) != 0) {
            if ((g_unk0064e5fc & 4) != 0) {
                colours[0] = 0x808080;
                colours[1] = 0x808080;
                colours[2] = 0x80808080;
                colours[3] = 0x80808080;
                y = (int)((1.0f - g_unk0064e5f8) * 3592.0f);
                v0 = 1.0f - g_unk0064e5f8;
                height -= y;
                NuRndrGradRectUV2di(-0x20, y - 0x167, 0x2814, 0x167, 0.0f, v0 - 0.1f, 1.0f, v0, colours, pause_rndr_mtl);
            } else {
                colours[0] = 0x80808080;
                colours[1] = 0x80808080;
                colours[2] = 0x808080;
                colours[3] = 0x808080;
                height = (int)(g_unk0064e5f8 * 3592.0f);
                v1 = g_unk0064e5f8;
                NuRndrGradRectUV2di(-0x20, height - 0xc, 0x2814, 0x167, 0.0f, v1, 1.0f, v1 + 0.1f, colours, pause_rndr_mtl);
            }
        }
        NuRndrRectUV2di(x, y, width, height, u0, v0, u1, v1, 0x80808080, pause_rndr_mtl);
        NuRndrEndScene();
    }
}

static int ScreenStillX = -32;
static int ScreenStillY = -12;
static int ScreenStillWidth = 10260;
static int ScreenStillHeight = 3592;

extern "C" void GrabPauseScreen(void) {
    char name[256];
    NuPower2(nurndr_pixel_width);
    NuPower2(nurndr_pixel_height);
    pause_fade = 0.0f;
    if (pause_rt != 0) {
        NuRndrFlush(6);
        NudxTx_CopyBackBuffer0(pause_rt);
    }
}

extern "C" void DrawPauseScreen(void) {
    if (NuRndrBeginScene(1)) {
        if (MainRenderTime < 1.0f) {
            const int colour = ((int)(MainRenderTime * 128.0f) << 24) | 0x00808080;
            NUCOLOUR32 colours[4] = {colour, colour, colour, colour};
            NuRndrGradRectUV2di(ScreenStillX, ScreenStillY, ScreenStillWidth, ScreenStillHeight, 0.0f, 0.0f, 1.0f, 1.0f, colours,
                                pause_rndr_mtl);
        } else {
            NuRndrRectUV2di(ScreenStillX, ScreenStillY, ScreenStillWidth, ScreenStillHeight, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080,
                            pause_rndr_mtl);
        }
        NuRndrEndScene();
    }
}

extern "C" void DrawPauseFade(void) {
    int alpha;
    if (editor_active != 0 || screendump != 0) {
        return;
    }
    alpha = (int)(g_unk0064e608 * pause_fade + (1.0f - pause_fade) * 0.0f);
    if (Paused != 0) {
        pause_fade = FRAMETIME * ScreenPauseFadeSpeed + pause_fade < 1.0f ? FRAMETIME * ScreenPauseFadeSpeed + pause_fade : 1.0f;
    } else {
        pause_fade = pause_fade - FRAMETIME * ScreenPauseFadeSpeed > 0.0f ? pause_fade - FRAMETIME * ScreenPauseFadeSpeed : 0.0f;
    }
    if (pause_fade != 0.0f) {
        NuRndrRect2di(0, 0, 0x2800, 0xe00, alpha << 24, ScreenFadeMtl);
    }
}

extern "C" void ClearPause(void) {
    Paused = 0;
    old_pause_state = 0;
}

extern "C" void FinishLoop(int frames) {
    if (g_unk0066b3e4 != 0) {
        return;
    }
    do {
        if (g_unk0066b3e0 != 0) {
            DrawPauseScreen();
        } else if (NuRndrBeginScene(1)) {
            NuRndrClear(0xb00, 0, 1.0f);
            if (g_unk0066b3dc != 0 && g_unk0066a3c0 != NULL) {
                NUHSPECIAL special;
                NuSpecialFind(g_unk0066a3c0, &special, "mem_card", 1);
                if (NuSpecialExistsFn(&special)) {
                    NUVEC scale;
                    NUMTX matrix;
                    pNuCam->mtx = numtx_identity;
                    NuCameraSet(pNuCam);
                    scale.x = scale.y = scale.z = 0.125f;
                    NuMtxSetScale(&matrix, &scale);
                    matrix._32 = 1.0f;
                    NuSpecialDrawAt(&special, &matrix);
                }
            }
            NuRndrEndScene();
        }
        NuRndrSwapScreen(1);
    } while (--frames > 0);
    g_unk0066b3e0 = 0;
    g_unk0066b3dc = 0;
}

extern "C" void ResetGameFog(void) {
    GameFogSnap = 1;
    GameFogSet = 0;
    GameFogDuration = 0.0f;
    GameFogTime = 0.0f;
}

extern "C" void UpdateGameFog(void) {
    FOGSET *previous = (FOGSET *)GameFogSet;
    FOGSET *fog;
    float blend;
    if (WORLD->rtl_set != NULL && !(CUTSTOPGAME != 0 && (CutStopInfo->flags & CUTINFO_NO_FOG) != 0)) {
        fog = rtlGetFogSet(WORLD->rtl_set, (NUVEC *)&g_unk03735d98._30);
    } else {
        fog = NULL;
    }
    GameFogSet = fog;
    if (GameFogSnap == 0 && fog != previous) {
        GameFogOld = GameFog;
        GameFogTime = 0.0f;
        GameFogDuration = 3.0f;
    }
    if (GameFogSnap != 0 || fog != previous) {
        if (fog != NULL) {
            GameFogNew.r = (float)(fog->colour >> 24 & 0xff);
            GameFogNew.g = (float)(fog->colour >> 16 & 0xff);
            GameFogNew.b = (float)(fog->colour >> 8 & 0xff);
            GameFogNew.a = (float)(fog->colour & 0xff);
            GameFogNew.start = fog->start;
            GameFogNew.end = fog->end;
            GameFogNew.blur = fog->fog_density;
            GameFogNew.unknown_20 = (float)fog->blur;
            GameFogNew.haze_r = (float)(fog->haze >> 24 & 0xff);
            GameFogNew.haze_g = (float)(fog->haze >> 16 & 0xff);
            GameFogNew.haze_b = (float)(fog->haze >> 8 & 0xff);
            GameFogNew.haze_a = (float)(fog->haze & 0xff);
        } else {
            GameFogNew.r = GameFogNew.g = GameFogNew.b = GameFogNew.a = 0.0f;
            if (g_unk0370b0c0 != 0) {
                GameFogNew.start = 25.0f;
                GameFogNew.end = 100.0f;
            } else {
                GameFogNew.start = 5.0f;
                GameFogNew.end = 20.0f;
            }
            GameFogNew.blur = 0.0f;
            GameFogNew.unknown_20 = 0.0f;
            GameFogNew.haze_r = GameFogNew.haze_g = GameFogNew.haze_b = GameFogNew.haze_a = 0.0f;
        }
    }
    if (fog != NULL) {
        dof_fstop = (float)fog->dof_fstop / 10.0f;
        if (dof_fstop == 0.0f) {
            dof_fstop = GameFogDefaultFStop;
        }
    } else {
        dof_fstop = GameFogDefaultFStop;
    }
    if (GameFogSnap != 0) {
        GameFog = GameFogNew;
        GameFogDuration = 0.0f;
        GameFogTime = 0.0f;
    } else {
        if (GameFogTime < GameFogDuration) {
            GameFogTime += FRAMETIME;
            if (GameFogTime > GameFogDuration) {
                GameFogTime = GameFogDuration;
            }
        }
        if (GameFogTime >= GameFogDuration) {
            GameFog = GameFogNew;
        } else {
            blend = 1.0f - (NU_SIN_LUT((int)(GameFogTime / GameFogDuration * 32768.0f + 16384.0f)) + 1.0f) * 0.5f;
            GameFog.r = GameFogOld.r + (GameFogNew.r - GameFogOld.r) * blend;
            GameFog.g = GameFogOld.g + (GameFogNew.g - GameFogOld.g) * blend;
            GameFog.b = GameFogOld.b + (GameFogNew.b - GameFogOld.b) * blend;
            GameFog.a = GameFogOld.a + (GameFogNew.a - GameFogOld.a) * blend;
            GameFog.start = GameFogOld.start + (GameFogNew.start - GameFogOld.start) * blend;
            GameFog.end = GameFogOld.end + (GameFogNew.end - GameFogOld.end) * blend;
            GameFog.blur = GameFogOld.blur + (GameFogNew.blur - GameFogOld.blur) * blend;
            GameFog.unknown_20 = GameFogOld.unknown_20 + (GameFogNew.unknown_20 - GameFogOld.unknown_20) * blend;
            GameFog.haze_r = GameFogOld.haze_r + (GameFogNew.haze_r - GameFogOld.haze_r) * blend;
            GameFog.haze_g = GameFogOld.haze_g + (GameFogNew.haze_g - GameFogOld.haze_g) * blend;
            GameFog.haze_b = GameFogOld.haze_b + (GameFogNew.haze_b - GameFogOld.haze_b) * blend;
            GameFog.haze_a = GameFogOld.haze_a + (GameFogNew.haze_a - GameFogOld.haze_a) * blend;
        }
    }
    GameFogSnap = 0;
    GameFog.colour =
        ((((unsigned int)GameFog.r << 8) + (unsigned int)GameFog.g << 8) + (unsigned int)GameFog.b << 8) + (unsigned int)GameFog.a;
    GameFog.haze_colour = ((((unsigned int)GameFog.haze_r << 8) + (unsigned int)GameFog.haze_g << 8) + (unsigned int)GameFog.haze_b << 8) +
                          (unsigned int)GameFog.haze_a;
}

void NewStatusBackColours(void) {
    RenderBackdropTargetTopR = 16.0f * (qrand() * (1.0f / 65535.0f));
    RenderBackdropTargetTopG = 16.0f * (qrand() * (1.0f / 65535.0f));
    RenderBackdropTargetTopB = 16.0f * (qrand() * (1.0f / 65535.0f));
    RenderBackdropTargetBottomR = 16.0f * (qrand() * (1.0f / 65535.0f));
    RenderBackdropTargetBottomG = 16.0f * (qrand() * (1.0f / 65535.0f));
    RenderBackdropTargetBottomB = 16.0f * (qrand() * (1.0f / 65535.0f));
}

extern "C" void ResetStarFieldColours(void) {
    RenderBackdropTopR = 0.0f;
    RenderBackdropTopG = 0.0f;
    RenderBackdropTopB = 0.0f;
    RenderBackdropBottomR = 0.0f;
    RenderBackdropBottomG = 0.0f;
    RenderBackdropBottomB = 0.0f;
    RenderBackdropWait = 0.0001f;
    NewStatusBackColours();
}

extern "C" void UpdateStarFieldColours(int instant) {
    float step;
    if (RenderBackdropWait > 0.0f) {
        RenderBackdropWait -= FRAMETIME;
        if (RenderBackdropWait <= 0.0f) {
            if (instant) {
                RenderBackdropTargetTopR = RenderBackdropTargetTopG = RenderBackdropTargetTopB = 0.0f;
                RenderBackdropTargetBottomR = RenderBackdropTargetBottomG = RenderBackdropTargetBottomB = 0.0f;
            } else {
                NewStatusBackColours();
            }
        }
        return;
    }
    if (RenderBackdropTopR == RenderBackdropTargetTopR && RenderBackdropTopG == RenderBackdropTargetTopG &&
        RenderBackdropTopB == RenderBackdropTargetTopB && RenderBackdropBottomR == RenderBackdropTargetBottomR &&
        RenderBackdropBottomG == RenderBackdropTargetBottomG && RenderBackdropBottomB == RenderBackdropTargetBottomB) {
        RenderBackdropWait = (qrand() * (1.0f / 65535.0f)) * 2.5f;
        RenderBackdropWait += 2.5f;
        return;
    }
    step = FRAMETIME * 10.0f;
    RenderBackdropTopR = SeekLinearF(RenderBackdropTopR, RenderBackdropTargetTopR, step);
    RenderBackdropTopG = SeekLinearF(RenderBackdropTopG, RenderBackdropTargetTopG, step);
    RenderBackdropTopB = SeekLinearF(RenderBackdropTopB, RenderBackdropTargetTopB, step);
    RenderBackdropBottomR = SeekLinearF(RenderBackdropBottomR, RenderBackdropTargetBottomR, step);
    RenderBackdropBottomG = SeekLinearF(RenderBackdropBottomG, RenderBackdropTargetBottomG, step);
    RenderBackdropBottomB = SeekLinearF(RenderBackdropBottomB, RenderBackdropTargetBottomB, step);
}

extern "C" void GameDisplaySettings(int *colours) {
    LEVEL_DISPLAY *display = (LEVEL_DISPLAY *)&WORLD->current_level->near_clip;
    int red[2];
    int green[2];
    int blue[2];
    float alpha;

    if (CutStopInfo != NULL && CutStopInfo->camera_near_clip != 0.0f && (u16)CutStopInfo->camera_far_clip != 0) {
        pNuCam->farclip = (float)(u16)CutStopInfo->camera_far_clip;
        pNuCam->nearclip = CutStopInfo->camera_near_clip;
    } else {
        pNuCam->farclip = (float)(u16)display->far_clip;
        pNuCam->nearclip = display->near_clip;
    }
    if (WORLD->level_idx != 0xb1 && (WORLD->current_level->flags & LEVEL_STATUS) == 0 && WORLD->level_idx != 0xb3 &&
        !(MainRenderTime < 1.0f) && WORLD->level_idx != 0xb2) {
        colours[0] = (((0xffff8000 | display->bg_blue_top) << 8 | display->bg_green_top) << 8) | display->bg_red_top;
        colours[1] = (((0xffff8000 | display->bg_blue_bottom) << 8 | display->bg_green_bottom) << 8) | display->bg_red_bottom;
        return;
    }
    UpdateStarFieldColours(0);
    red[0] = (int)RenderBackdropTopR;
    green[0] = (int)RenderBackdropTopG;
    blue[0] = (int)RenderBackdropTopB;
    red[1] = (int)RenderBackdropBottomR;
    green[1] = (int)RenderBackdropBottomG;
    blue[1] = (int)RenderBackdropBottomB;
    alpha = 1.0f;
    if (WORLD->level_idx == 0xb1) {
        alpha = g_unk037063c4;
    } else if (WORLD->level_idx == 0xb2 && g_unk03707940 == 3) {
        alpha = g_unk03713104;
    } else if (GetMenuID() == 0x11 && g_unk0066bcfc[g_unk0066bce2] == 0xc) {
        alpha = g_unk0066bc7c < 0.5f ? 1.0f - g_unk0066bc7c * 2.0f : 0.0f;
    }
    if (alpha != 1.0f) {
        red[0] = (int)(red[0] * alpha);
        green[0] = (int)(green[0] * alpha);
        blue[0] = (int)(blue[0] * alpha);
        red[1] = (int)(red[1] * alpha);
        green[1] = (int)(green[1] * alpha);
        blue[1] = (int)(blue[1] * alpha);
    }
    colours[0] = (((0xffff8000 | (blue[0] & 0xff)) << 8 | (green[0] & 0xff)) << 8) | (red[0] & 0xff);
    colours[1] = (((0xffff8000 | (blue[1] & 0xff)) << 8 | (green[1] & 0xff)) << 8) | (red[1] & 0xff);
}

extern "C" void SetSpotLightMode(void) {
    NuLightSpotFadeSet(0x80808080);
}

extern "C" void WidescreenCode(void) {
    OPTIONSSAVE *options;
    g_unk03711530.widescreen = nupc_getwidescreen();
    g_unk03710b24.widescreen = nupc_getwidescreen();
    options = GetMenuID() == 5 ? &g_unk03711530 : &g_unk03710b24;
    switch (options->widescreen) {
        case 1:
            pNuCam->aspect = 0.5625f;
            if (!CutSceneCameraCTRL) {
                pNuCam->fov = 0.65625f;
            } else if (CutSceneCameraFocalLength == 0.0f) {
                pNuCam->fov = 0.5625f;
            } else {
                pNuCam->fov = NuCameraFocalLenToFOV(CutSceneCameraFocalLength);
                pNuCam->fov *= 0.75f;
            }
            SmartTextSetWidescreen(options->widescreen);
            break;
        case 2:
            pNuCam->aspect = 0.625f;
            if (!CutSceneCameraCTRL) {
                pNuCam->fov = 0.6875f;
            } else if (CutSceneCameraFocalLength == 0.0f) {
                pNuCam->fov = 0.625f;
            } else {
                pNuCam->fov = NuCameraFocalLenToFOV(CutSceneCameraFocalLength);
                pNuCam->fov *= 0.8333333f;
            }
            SmartTextSetWidescreen(options->widescreen);
            break;
        default:
            pNuCam->aspect = 0.75f;
            if (!CutSceneCameraCTRL) {
                pNuCam->fov = 0.75f;
            } else if (CutSceneCameraFocalLength == 0.0f) {
                pNuCam->fov = 0.75f;
            } else {
                pNuCam->fov = NuCameraFocalLenToFOV(CutSceneCameraFocalLength);
            }
            SmartTextSetWidescreen(0);
            break;
    }
}

extern "C" void InitStarField(void) {
    if (backdrop_scene == NULL) {
        backdrop_scene = NuGScnRead(&g_unk0066a3dc, g_unk0066a3e0, "stuff\\starfield.gsc");
    }
    memset(RenderBackdropSpecials, 0, sizeof(RenderBackdropSpecials));
    if (backdrop_scene != NULL) {
        NuSpecialFind(backdrop_scene, &RenderBackdropSpecials[0], "ball1", 1);
        NuSpecialFind(backdrop_scene, &RenderBackdropSpecials[1], "ball2", 1);
        NuSpecialFind(backdrop_scene, &RenderBackdropSpecials[2], "ball3", 1);
        NuSpecialFind(backdrop_scene, &RenderBackdropSpecials[3], "ball4", 1);
    }
}

extern "C" void DrawStarField(float alpha) {
    int i;
    if (backdrop_scene == NULL) {
        return;
    }
    if (WORLD != NULL && WORLD->level_idx == 0xb1) {
        alpha *= g_unk037063c4;
    } else if (WORLD != NULL && WORLD->level_idx == 0xb2 && g_unk03707940 == 3) {
        alpha *= g_unk03713104;
    } else if (GetMenuID() == 0x11 && g_unk0066bcfc[g_unk0066bce2] == 0xc) {
        alpha = g_unk0066bc7c < 0.5f ? 1.0f - g_unk0066bc7c * 2.0f : 0.0f;
    }
    if (alpha > 0.0f) {
        GameFog.blur = 0.0f;
        SetGameFog();
        for (i = 0; i < 4; ++i) {
            if (NuSpecialExistsFn(&RenderBackdropSpecials[i])) {
                NuSpecialDrawAtAlpha(&RenderBackdropSpecials[i], NuSpecialGetDrawMtx(&RenderBackdropSpecials[i]), alpha);
            }
        }
    }
}

/* Shows the copy of the last frame while the game is paused, fades or waits for a level. */
extern "C" void HandlePauseRender(void) {
    int menu = GetMenuID();
    if (pause_rndr_on != 0) {
        NuRndrBeginScene(1);
        if (MainRenderTime < 1.0f) {
            if (back_rgba[0] == back_rgba[1]) {
                NuRndrClear(0xf00, back_rgba[0], 1.0f);
            } else {
                NuRndrGradClear(0xf00, back_rgba[0], back_rgba[1], 1.0f);
            }
            DrawStarField(1.0f - MainRenderTime);
        } else {
            NuRndrClear(0x300, 0, 1.0f);
        }
        NuRndrEndScene();
    }
    if (g_unk0066b3d8 != 2) {
        if (g_unk0066b3c0 != 0 && g_unk0064e5f8 > -0.1f && g_unk0066b3b8 < 0.0f && pause_rt != 0) {
            DrawPauseScreenWipe();
        } else if (pause_rndr_on != 0 && pause_rt != 0) {
            DrawPauseScreen();
        }
    }
    if ((Paused != 0 && old_pause_state == 0) || g_unk0066b3d8 != 0) {
        GrabPauseScreen();
        if (Paused != 0) {
            PauseGameMusic();
        }
        if (g_unk0066b3d8 != 1) {
            pause_rndr_on = 1;
        }
        if (g_unk0066a37c != 0) {
            CutBorderScale = 0.0f;
        }
    }
    if (Paused == 0 && old_pause_state != 0) {
        pause_rndr_on = 0;
        RestoreGameMusic();
    }
    old_pause_state = Paused;
    if (waiting_for_level != -1 && (gone_through_door_to_new_level != 0 || cut_waiting_for_new_level != 0 || waiting_for_new_level != 0)) {
        pause_rndr_on = 1;
    } else if (NewLData == 0xb2 && LastLData == 0xb3) {
        pause_rndr_on = 1;
    } else if (NewLData == 0xb2 && g_unk03707784 != 0x1b) {
        pause_rndr_on = 1;
    } else if ((NewLData == 0xb3 && WORLD->area_index != -1 && (g_unk0064bba2[WORLD->area_index].flags & 2) != 0) ||
               (NewLData == 0xb3 && GAMEDEMO != 0) ||
               (NewLData == 0xb0 && WORLD->area_index != -1 && (g_unk0064bba2[WORLD->area_index].flags & 2) != 0)) {
        pause_rndr_on = 1;
    } else if (MainRenderTime > 0.0f && MainRenderTime < 1.0f) {
        pause_rndr_on = 1;
    } else if (menu != 3 && menu != 4 && menu != 5 && menu != 6 && menu != 7 && menu != 8) {
        pause_rndr_on = 0;
    } else if (Paused != 0) {
        pause_rndr_on = 1;
    }
    if (screendump != 0) {
        pause_rndr_on = 0;
    }
    g_unk0066b3d8 = 0;
    if (menu == 0x3ff || menu == 3) {
        g_unk0066b3d8 = 2;
        pause_rndr_on = 0;
    }
}
