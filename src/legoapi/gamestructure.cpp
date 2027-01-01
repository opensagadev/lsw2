// from saga-pc src/legoapi/gamestructure.cpp
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "legoapi/gamestructure.h"
#include "legoapi/protect.h"

#include "legoapi/areas.h"
#include "legoapi/cutscenes.h"
#include "legoapi/gamepads.h"
#include "legoapi/gameobject.h"
#include "legoapi/levels.h"
#include "legoapi/screen.h"
#include "legoapi/timing.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/gizmopickup.h"
#include "legogame/hint.h"
#include "legogame/levels.h"

extern "C" {
#include "gameapi/gamelib/NewTerrain.h"
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nuanim.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nutexanim.h"
#include "nu2api/numath/numtx.h"

    extern NUGSCN *backdrop_scene;
    extern NUMTX g_unk03735d98; /* the matrix of the game's camera */
    extern VARIPTR characterbuffer_base;
    extern VARIPTR characterbuffer_ptr;
    extern int g_unk0064e2f0; /* the size of the character buffer */
    extern int g_unk03707784; /* the last area */
    extern int memcard_autosaveenabled;
    extern int memcard_autosavedisabled;
    extern int grab_screen_image;
    extern volatile int waiting_for_level; // shared with the thread that loads levels; saga-pc declares it so
    extern int waiting_for_new_level;
    extern float DoubleScoreTime;
    extern float JoinInTime;
    extern float TOGGLEHOLDTIME;

    void MapResetPanel(void);
    void NuGScnUpdate(NUGSCN *scene, float elapsed);
    void NuRndrGlobalFrameCountPause(int pause);
    void NuSoundStopRumble(void);
    void PauseGameAudio(int pause);
    void ResumeGameAudio(void);
    void UpdateGameMenu(GAMEPAD *pad, int update_buttons);
}

/* Gives the characters of the last area their memory back, when another area comes or `reset` asks for it. */
extern "C" void ResetCharacterBuffer(int reset) {
    PROTECT_BEGIN(0x6)
    if (reset != 0 || Area == -1 || Area != g_unk03707784) {
        characterbuffer_ptr = characterbuffer_base;
        memset(characterbuffer_base.voidptr, 0, g_unk0064e2f0);
        apicharsys->loaded_model_count = apicharsys->permanent_model_count;
        apicharsys->animation_load_attempts = apicharsys->area_animation_count;
        apicharsys->loaded_animation_count = apicharsys->animation_load_attempts;
    }
    PROTECT_END(0x6)
}

extern "C" void PauseGame(int index) {
    int i;
    PROTECT_BEGIN(0x7)
    Paused = 1;
    NuPause(1);
    if (memcard_autosaveenabled != 0 && memcard_autosavedisabled != 0) {
        NewMenu(0x3f3, 0, -1);
    } else {
        NewMenu(3, 0, -1);
    }
    ResetTimer(&PauseTimer, 0.0f);
    PauseGameAudio(0);
    PauseGameCut();
    PlaySfx("MenuSelect", NULL);
    NuSoundStopRumble();
    DoubleScoreTime = 0.0f;
    JoinInTime = 0.0f;
    HintAlpha = 0.0f;
    pause_i_pad = index;
    for (i = 0; i < 8; i++) {
        if (Player[i] != NULL) {
            Player[i]->player.hud_icon_timer = 0.0f;
            Player[i]->player.input_toggle_hold_time = TOGGLEHOLDTIME;
        }
    }
    MapResetPanel();
    PROTECT_END(0x7)
}

extern "C" void ResumeGame(int resume_sfx) {
    PROTECT_BEGIN(0x8)
    Paused = 0;
    NuPause(0);
    MenuSaveMemory(&GameMenu[GameMenuLevel]);
    MenuReset();
    ResumeGameAudio();
    RestoreGameCut();
    if (resume_sfx != 0) {
        PlaySfx("MenuBack", NULL);
    }
    PROTECT_END(0x8)
}

extern "C" int IsSRHacked1(void) {
    int hacked;
    PROTECT_BEGIN(0x12)
    hacked = !FUN_004c2730();
    PROTECT_END(0x12)
    return hacked;
}

extern "C" void ProcessGameIfPaused(void) {
    int i;
    PROTECT_BEGIN(0x9)
    NuMtlAnimateSetSpeedScale(0.0f);
    NuTexAnimSetMask(2);
    NuRndrGlobalFrameCountPause(1);
    pNuCam->mtx = g_unk03735d98;
    NuCameraSet(pNuCam);
    UpdateGameMenu(&GamePad[0], 1);
    for (i = 0; i < 2; i++) {
        if (Player[i] != NULL) {
            UpdateCoinPacket(Player[i]->player.coin_packet, Player[i]->player_controlled);
        }
    }
    Debris(1);
    PROTECT_END(0x9)
}

/* Draws only the background. */
extern "C" void NoRender(void) {
    PROTECT_BEGIN(0xa)
    pNuCam->mtx = numtx_identity;
    NuCameraSet(pNuCam);
    if (NuRndrBeginScene(1) != 0) {
        if (back_rgba[0] == back_rgba[1]) {
            NuRndrClear(0xf00, back_rgba[0], 1.0f);
        } else {
            NuRndrGradClear(0xf00, back_rgba[0], back_rgba[1], 1.0f);
        }
        if (MainRenderTime != 1.0f) {
            DrawStarField(1.0f - MainRenderTime);
        }
        NuRndrEndScene();
    }
    PROTECT_END(0xa)
}

extern "C" void UpdateStarField(float elapsed) {
    PROTECT_BEGIN(0xc)
    if (backdrop_scene != NULL) {
        NuGScnUpdate(backdrop_scene, elapsed * 60.0f);
    }
    PROTECT_END(0xc)
}

/* Keeps the platform `name` of the level's scene for the vehicle that will stand there. */
extern "C" int InitLevVehicle(int character, char *name) {
    int found = 0;
    PROTECT_BEGIN(0xd)
    if (LevVehicleCount < 2 && NuSpecialFind(WORLD->current_gscn, &LevVehicle[LevVehicleCount].special, name, 1) != 0) {
        NuSpecialSetVisibility(&LevVehicle[LevVehicleCount].special, 0);
        LevVehicle[LevVehicleCount].character = character;
        LevVehicle[LevVehicleCount].platform = FindPlatInst(NuSpecialGetInstanceix(&LevVehicle[LevVehicleCount].special));
        LevVehicleCount++;
        found = 1;
    }
    PROTECT_END(0xd)
    return found;
}

/* Whether the event exists that the loader of the disc protection makes for this process. */
extern "C" int FUN_004c2730(void) {
    char name[50];
    HANDLE event;
    sprintf(name, "v7_%04d", (int)(GetCurrentProcessId() ^ 0x19ea3fd3));
    event = OpenEventA(EVENT_MODIFY_STATE, FALSE, name);
    if (event != NULL) {
        CloseHandle(event);
        return 1;
    }
    return 0;
}

extern "C" void CompleteLevel(WORLDINFO *world) {
    PROTECT_BEGIN(0xe)
    grab_screen_image = 1;
    new_level = 0xb0;
    if (GAMEDEMO != 0) {
        new_level = 0xb3;
    } else {
        new_level = FindStatusLevel(world->area);
    }
    if (waiting_for_level != -1) {
        waiting_for_new_level = 1;
    }
    PROTECT_END(0xe)
}

extern "C" int IsSRHacked3(void) {
    int hacked;
    PROTECT_BEGIN(0x14)
    hacked = !FUN_004c2730();
    PROTECT_END(0x14)
    return hacked;
}

extern "C" void KillBossCompleteLevel(int character, int lock, float time) {
    PROTECT_BEGIN(0xf)
    if (KillBoss(character, lock, time) != 0) {
        CompleteLevel(WORLD);
    }
    PROTECT_END(0xf)
}

extern "C" void KillBossNewLevel(int character, int lock, float time, int level) {
    PROTECT_BEGIN(0x10)
    if (KillBoss(character, lock, time) != 0) {
        GoToNewLevel(level);
    }
    PROTECT_END(0x10)
}

extern "C" int KillBossPlayCutScene(int character, int lock, float time, char *cutscene) {
    int played = 0;
    PROTECT_BEGIN(0x11)
    if (KillBoss(character, lock, time) != 0) {
        NewCutScene(NULL, WORLD, cutscene);
        played = 1;
    }
    PROTECT_END(0x11)
    return played;
}

extern "C" int IsSRHacked4(void) {
    int hacked;
    PROTECT_BEGIN(0x15)
    hacked = !FUN_004c2730();
    PROTECT_END(0x15)
    return hacked;
}
