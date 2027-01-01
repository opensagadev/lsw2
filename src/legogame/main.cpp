// from saga-pc src/batman.cpp, legoapi/buffers.cpp and legoapi/timing.cpp
#include <windows.h>
#include <string.h>

extern "C" {
#include "nu2api/nucore/bgproc.h"
}
#include "legoapi/areas.h"
#include "legoapi/cutscenes.h"
#include "legoapi/audio.h"
#include "legoapi/bolts.h"
#include "legoapi/characters.h"
#include "legoapi/cheats.h"
#include "legoapi/doors.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizforce.h"
#include "legoapi/levels.h"
#include "legoapi/lighting.h"
#include "legoapi/obstacles.h"
#include "legoapi/pushblocks.h"
#include "legoapi/ripples.h"
#include "legoapi/screen.h"
#include "legoapi/specialsfx.h"
#include "legoapi/spinners.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/world.h"
#include "legogame/cable.h"
#include "legogame/creature.h"
#include "legogame/game.h"
#include "legogame/game_deb.h"
#include "legogame/game_obj.h"
#include "legogame/gameai.h"
#include "legogame/gamecam.h"
#include "legogame/gizbombgen.h"
#include "legogame/gizmopickup.h"
#include "legogame/levels.h"
#include "legogame/missions.h"
#include "legogame/panel.h"
#include "legogame/pcstarwars.h"
#include "legogame/players.h"
#include "legogame/status.h"

extern "C" {
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/edtools/edmain.h"
#include "gameapi/effects/objects/part.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "gameapi/gui/gamemenu/apitext.h"
#include "gameapi/rtl/rtl.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/nulight.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nutexanim.h"
#include "nu2api/nu3d/nudlist.h"
#include "nu2api/nu3d/nutimebar.h"
#include "nu2api/nucore/folded.h"
#include "nu2api/nucore/nuapi.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nusound3/nusound.h"
}

extern "C" {
    extern VARIPTR g_unk0066a3dc; /* the buffer of what stays loaded */
    extern VARIPTR g_unk0066a3e0; /* and its end */
    extern VARIPTR permbuffer_base;
    extern VARIPTR characterbuffer_base;
    extern VARIPTR characterbuffer_ptr;
    extern VARIPTR characterbuffer_end;
    extern VARIPTR superbuffer_ptr;
    extern VARIPTR superbuffer_base;
    extern VARIPTR g_unk0066a3fc; /* the end of all of it */
    extern VARIPTR g_unk0066a400;
    extern int permbuffer_size;
    extern int g_unk0064e2f0; /* the size of the character buffer */

    extern int do_multiframe_update;

    extern int g_unk0066a410; /* only the debris goes on */
    extern float AddCoinDelay[2];
    extern int g_unk0064bb68;
    extern OPTIONSSAVE g_unk03710b24; /* Game.options_save */
    extern float DoubleScore;
    extern ADAPTIVEDIFFICULTY adaptivedifficulty;
    extern float g_unk0066abd4;
    extern float ChatterWait;
    extern float g_unk0066b6e0[2];
    extern GAMECAMERA *g_unk0063c07c;
    extern int g_unk03706518; /* Paused as it was before the picture is taken */
    extern float MainRenderTime;
    extern struct numtl_s *g_unk03710f14;
    extern RIPPLE_SET *RippleSet;
    extern NUVEC plr_lastpos;

    extern float Fade;
    void NuRndrGlobalFrameCountPause(int pause);
    void UpdateCables(void);
    void DoInput(void);
    void UpdateGameMenu(GAMEPAD *pad, int update_buttons);
    float AdaptiveDifficultyUpdate(ADAPTIVEDIFFICULTY *difficulty);
    void UpdatePortalDoors(WORLDINFO *world);
    void SetTexAnimSignals(void);
    void GameAnimSys_Update(struct GAMEANIMSYS_s *system);
    void TerrainPlatformOldUpdate(void);
    void TerrainPlatformNewUpdate(void);
    void FUN_00436060(WORLDINFO *world);
    void ReSpawnBlowUps(WORLDINFO *world);
    void UpdateTurretSys(struct GIZTURRETSYS_s *system, float elapsed);
    void NuGScnUpdate(NUGSCN *scene, float elapsed);
    void edanimUpdateObjects(float elapsed);
    void Grabber_Update(WORLDINFO *world);
    void Grabber_Draw(WORLDINFO *world);
    void UpdateTeleportsBeforeGameObjects(WORLDINFO *world);
    void UpdateTeleportsAfterGameObjects(WORLDINFO *world);
    void BuildIts_UpdateBeforeCharacters(WORLDINFO *world);
    void BuildIts_UpdateAfterCharacters(WORLDINFO *world);
    void BuildIts_Draw(WORLDINFO *world);
    void InitForceOnScreenTab(void);
    void ManageGameObjects(void);
    void PlayerRumble(GAMEOBJECT *obj);
    void ShoveObjectSysReset(void);
    void Obstacles_Update(WORLDINFO *world);
    void UpdateTubes(WORLDINFO *world);
    void UpdateZipUps(WORLDINFO *world);
    void UpdateExplosions(void);
    void ObstacleChains_Update(WORLDINFO *world);
    void UpdateHints(void);
    void DrawForceImHere(void);
    void MoveGameCamera(GAMECAMERA *camera);
    void GameObjectToCameraDistances(void);
    void SetCameraMatrices(void);
    void VehicleMiniKitDetector(WORLDINFO *world);
    void UpdateStarField(float elapsed);
    void ProcessMusicChanges(void);
    void ProcessGameIfPaused(void);
    void GameTiming(void);
    void DemoCoinCode(void);
    void NuSound3SetDPL(int dolby, int unknown);
    void NuSound3SetRumblePads(NUPAD *first, NUPAD *second);
    void NuSound3UpdateRumble(float elapsed);

    void SetGameFog(void);
    void DrawExplosions(void);
    void ViewCamDraw(void);
    void DrawGameObjectsProcess(int unknown);
    void FUN_004a5200(void);
    void DrawForceReflections(WORLDINFO *world);
    void Spinners_DrawReflections(WORLDINFO *world);
    void UpdateLocatorShadows(void);
    void DrawLocatorShadows(void);
    void DrawParallax(void);
    void UpdateForceScreenCoordinates(void);
    void Faders_Draw(WORLDINFO *world);
    void DrawTwinForceObjects(void);
    void DrawBolts(void);
    void DrawZipUps(WORLDINFO *world);
    void DrawZipUpLines(void);
    void DrawCables(void);
    void FUN_004afd00(WORLDINFO *world);
    void DrawCameraRain(WORLDINFO *world, GAMECAMERA *camera);
    void DrawBlowUpStuff(WORLDINFO *world);
    void DrawCutScenes(void);
    void NuRndrShadPolys(struct numtl_s *material);
    void NuLgtLaserDraw(int paused);
    void Unk_00558040(void);
    void NuLgtRenderAll(int paused, NUVEC *pos);
    void UpdateDebrisRenderStackPriority(void);
    void SortDebrisRenderStack(void);
    void DebrisRenderToTarget(void);
    void DebrisSetForcedThinning(int on);
    void FUN_005a1630(void);
    void NuRndrShadowOnOff(int flag);
}

extern "C" {
    extern int PLAYERCOUNT;
    extern int LastLData;
    extern int makefreeplaymodellist;
    extern volatile int level_already_loaded; // shared with the thread that loads levels; saga-pc declares it so
    extern int next_level;
    extern WORLDINFO *LWORLD;
    extern int new_level_from_menu;
    extern int GameMode;
    extern unsigned int BonusCoinTotal;
    extern volatile int waiting_for_level; // shared with the thread that loads levels; saga-pc declares it so
    extern int waiting_for_new_level;
    extern int g_unk0064bb64; /* the level that is not the one that is played */
    extern int g_unk0064bb70; /* cleared when only the mode changes */
    extern int g_unk0066a2b0;
    extern int g_unk0066a2c4; /* how often the level changed in the area */
    extern int g_unk0066a340;
    extern unsigned char g_unk0066a348;
    extern int g_unk0066a350; /* the most triangles in a frame */
    extern int g_unk0066a354; /* the triangles of this frame */
    extern int g_unk0066a368;
    extern i64 g_unk0066a3a8; /* the vertical blanks at the last frame */
    extern int g_unk0066a3b0; /* how many frames were left out */
    extern int g_unk0066a3b8;
    extern NUGSCN *g_unk0066a3c0;
    extern NUGSCN *g_unk0066a3c4;
    extern NUGSCN *vehicle_scene;
    extern NUGSCN *backdrop_scene;
    extern NUGSCN *g_unk0066a3d0;
    extern unsigned char g_unk0066a414;
    extern int g_unk0066b3c4;
    extern int g_unk0066b3e0;
    extern int g_unk00660c5c;
    extern i16 g_unk00641c98[];
    extern int pc_app_active;
    extern int PcWindowQuit;                  /* the window was closed */
    extern volatile int nuvideo_global_vbcnt; // counted by the display thread; saga-pc declares it so
    extern int nurndr_tritot_this_frame;
    extern float g_unk036f60b4;
    extern float g_unk03706510;
    extern int g_unk03707748; /* set to stop a level that loads */
    extern int g_unk03707784; /* the last area */
    extern float g_unk037078e0;
    extern int g_unk0370e068; /* the players leave the level */
    extern unsigned char PlayerActive[8];

    /* The function itself takes two floats. */
    void NuPCVideoScreenDump(char *fname, int unused, double x, double y, int number, VARIPTR *buffer, VARIPTR *buffer_end);
    void InitOnce(int argc, char **argv);
    void APITransparentInit(void);
    void APICharacterSysInit(VARIPTR *cursor, VARIPTR end, int character_count, int model_capacity, int model_id_capacity,
                             int animation_capacity, CHARACTERDATA *characters, void (*lights)(APIOBJECT *));
    void NuSoundSetLoopHoldTime(float seconds);
    int GetMusicIndex(char *name, NUSOUND_FILENAME_INFO *music, int count);
    void StartUpSequence(void);
    void PlayFMV(int movie, VARIPTR *buffer, VARIPTR *buffer_end);
    void MakeMapModelList(void);
    void FUN_0058de10(int unknown);
    void ResetCharacterBuffer(int reset);
    void NuSoundSetReverb(int reverb);
    void CheckResetBits(void);
    int PCProcessMessages(void);
    void PCCheckDevice(void);
    void NuPCActivePads(int pad1, int pad2, int keyboard);
    void FUN_0058f630(void);
    void NoRender(void);
    void ViewCamSetActive(int mode, GAMEPAD *pad);
    void StopPadMotors(void);
    void StoreStatusTakeOverObjectSys(void);
    void FUN_00492580(void);
    int MakePlayerList(int nplayers);
    void RememberPlayerIDs(int unknown, int first, int second);
}

int GetMenuID(void);
void FUN_00475b00(void);
extern NUSOUND_FILENAME_INFO *g_unk03700444;
extern i16 FreePlayPlayers[8];
extern int g_unk03713500[8];
extern unsigned char g_unk03713520[8];
extern int g_unk00641be8;
extern float g_unk037134e0;
extern int g_unk0066b3bc;
extern int g_unk0066b3e4;
extern int g_unk00643688;

void DrawGameObjects(void);
extern float brickimpactwait;
extern float coinimpactwait;

extern "C" {
    /* the title that the memory card shows for the saves, in Shift-JIS */
    char g_unk0064c860[68] = "\202k\202d\202f\202n\202r\202\224\202\201\202\222\201@\202v\202\201\202\222\202\223\201@\202h\202h";
    char *g_unk0064c8a4 = "lego.ico";
    char g_unk0064c8a8[3][16] = {" ", " ", ""};
    float g_unk0064c8d8 = 0.9f;
    int NuMainRendererControl = 1;
    /* levels load in the background */
    int g_unk0064c8e0 = 1;
    int pause_i_pad = -1;
    float g_unk0064c8e8 = 2.5f;
    int drawgameobjects = 1;
    unsigned char g_unk0064c8f0[32] = {0x38, 0x2a, 0x87, 0x01, 0x33, 0x09, 0x8f, 0xc1, 0x73, 0x21, 0x09, 0x3f, 0xbc, 0xaf, 0xe3, 0x77,
                                       0x02, 0x1a, 0x19, 0x76, 0x5f, 0xe4, 0xd9, 0xc9, 0xbb, 0xb2, 0x95, 0x6a, 0xc6, 0x03, 0xf0, 0x47};
    float g_unk0064c910 = 1.0f;
    int hub_from_superstory = -1;
    int hub_from_mission = -1;
}

void EndPerm(void) {
    VARIPTR aligned;
    VARIPTR start;
    VARIPTR middle;
    aligned.intaddr = (g_unk0066a3dc.intaddr + 3) & ~3;
    g_unk0066a3e0 = aligned;
    permbuffer_size = aligned.intaddr - permbuffer_base.intaddr;
    characterbuffer_ptr = aligned;
    characterbuffer_base = aligned;
    start.intaddr = aligned.intaddr + g_unk0064e2f0;
    characterbuffer_end = start;
    superbuffer_base = start;
    superbuffer_ptr = start;
    middle.intaddr = start.intaddr + ((g_unk0066a3fc.intaddr - start.intaddr) >> 1);
    WorldInfo[0].giz_buffer = start;
    WorldInfo[0].buffer_start = start.voidptr;
    WorldInfo[0].buffer_end = middle;
    WorldInfo[1].giz_buffer = middle;
    WorldInfo[1].buffer_start = middle.voidptr;
    WorldInfo[1].buffer_end = g_unk0066a3fc;
    g_unk0066a400 = g_unk0066a3fc;
}

void UpdateFrameCounters(void) {
    if (do_multiframe_update != 0) {
        if (MainFrameCounters.warmup_frame > 0) {
            MainFrameCounters.every_frame = 1;
            MainFrameCounters.alternate_frame = (MainFrameCounters.alternate_frame + 1) & 1;
            if (++MainFrameCounters.third_frame == 3) {
                MainFrameCounters.third_frame = 0;
            }
            MainFrameCounters.fourth_frame = (MainFrameCounters.fourth_frame + 1) & 3;
        } else {
            ++MainFrameCounters.warmup_frame;
        }
        return;
    }
    MainFrameCounters.warmup_frame = 0;
    MainFrameCounters.every_frame = -1;
    MainFrameCounters.alternate_frame = -1;
    MainFrameCounters.third_frame = -1;
    MainFrameCounters.fourth_frame = -1;
}

/* Counts a time down to nothing. */
#define COUNT_DOWN(timer)                                                                                                                  \
    if ((timer) > 0.0f) {                                                                                                                  \
        (timer) -= FRAMETIME;                                                                                                              \
    }

void NuMainUpdateFrame(int *moved) {
    int index;
    UpdateFrameCounters();
    UpdatePortalDoors(WORLD);
    NuRndrShadowOnOff(NuMainRendererControl);
    if (Paused == 0) {
        GameAISysStartFrame(WORLD->ai_sys);
    }
    AddCoinDelay[1] = 0.0f;
    AddCoinDelay[0] = 0.0f;
    g_unk0064bb68 = -1;
    if (g_unk0066a410 != 0) {
        Debris(1);
        return;
    }
    DoInput();
    if (NOSOUND == 0) {
        if (Paused != 0 && GameMenu[GameMenuLevel].menu == 5) {
            NuSound3SetDPL(TempOptions.dolby_surround, 0);
        } else {
            NuSound3SetDPL(g_unk03710b24.dolby_surround, 0);
        }
        NuSoundUpdate();
        UpdateLevelSfx();
        NuSound3SetRumblePads(
            g_unk03710b24.rumble_1 != 0 && Player[0] != NULL && Player[0]->player_controlled ? Player[0]->player.pad->bound_pad : NULL,
            g_unk03710b24.rumble_2 != 0 && Player[1] != NULL && Player[1]->player_controlled ? Player[1]->player.pad->bound_pad : NULL);
        NuSound3UpdateRumble(FRAMETIME);
        SoundUpdate(FRAMETIME);
        ProcessMusicChanges();
    }
    if (Paused != 0 && screendump == 0) {
        ProcessGameIfPaused();
    } else {
        NuRndrGlobalFrameCountPause(0);
        rtlFrameUpdate(FRAMETIME);
        DoubleScore = 0.0f;
        SetTexAnimSignals();
        NuTexAnimSetMask(0xffff);
        StartNewCutScenes();
        UpdateCutScenes(Paused);
        AdaptiveDifficultyUpdate(&adaptivedifficulty);
        GameAnimSys_Update(WORLD->game_anim_sys);
        if (WORLD->current_level->flags & LEVEL_TERRAIN) {
            TerrainPlatformOldUpdate();
        }
        if (CUTSTOPGAME == 0) {
            FUN_00436060(WORLD);
            ReSpawnBlowUps(WORLD);
        }
        if (WORLD->turret_sys != NULL) {
            UpdateTurretSys(WORLD->turret_sys, FRAMETIME);
        }
        if (WORLD->bomb_generators != NULL) {
            UpdateBombGeneratorSys(WORLD->bomb_generators, FRAMETIME);
        }
        if (WORLD->ai_path_cnx_control_sys != NULL) {
            AIPathCnxControlSysUpdate(WORLD->ai_path_cnx_control_sys);
        }
        Spinners_Update(WORLD);
        if (WORLD->current_gscn != NULL) {
            NuGScnUpdate(WORLD->current_gscn, FRAMETIME * 60.0f);
        }
        edanimUpdateObjects(1.0f);
        rtlProcessLights(WORLD->rtl_set, FRAMETIME);
        UpdateLevVehicleHSpecials();
        UpdatePushBlocks(WORLD);
        Grabber_Update(WORLD);
        if (WORLD->current_level->flags & LEVEL_TERRAIN) {
            TerrainPlatformNewUpdate();
        }
        UpdateSpecialSfx(WORLD);
        UpdateTeleportsBeforeGameObjects(WORLD);
        BuildIts_UpdateBeforeCharacters(WORLD);
        InitForceOnScreenTab();
        if (CUTSTOPGAME == 0) {
            ManageGameObjects();
            UpdateGameObjects();
        } else {
            for (index = 0; index < 8; index++) {
                if (Player[index] != NULL && Player[index]->player_controlled && Player[index]->player.pad->bound_pad != NULL) {
                    PlayerRumble(Player[index]);
                }
            }
        }
        ShoveObjectSysReset();
        if (CUTSTOPGAME == 0) {
            if (ExtrasCheats[25].on == 0) {
                adaptivedifficulty.accumulator = 0.0f;
            }
            Obstacles_Update(WORLD);
            UpdateTubes(WORLD);
            UpdateZipUps(WORLD);
            UpdateTeleportsAfterGameObjects(WORLD);
            UpdateCables();
            UpdateLevel(WORLD);
            UpdateBolts();
            UpdateParts(FRAMETIME);
            COUNT_DOWN(brickimpactwait)
            COUNT_DOWN(coinimpactwait)
            COUNT_DOWN(g_unk0066abd4)
            COUNT_DOWN(ChatterWait)
            COUNT_DOWN(g_unk0066b6e0[0])
            COUNT_DOWN(g_unk0066b6e0[1])
            UpdateExplosions();
            UpdateTransfers();
            BuildIts_UpdateAfterCharacters(WORLD);
            ObstacleChains_Update(WORLD);
            UpdateHints();
            UpdateRepeatSfx();
            DrawForceImHere();
        }
        UpdateGameMenu(GamePad, 1);
        Debris(0);
        if (CUTSTOPGAME == 0) {
            DebrisKillPlayers();
        }
        UpdateRippleSet(RippleSet);
        NuMtlAnimateSetSpeedScale(1.0f);
        NuMtlAnimateSetMask(0xffff);
        MoveGameCamera(GameCam);
        GameObjectToCameraDistances();
        SetCameraMatrices();
        if (CUTSTOPGAME == 0) {
            UpdateStreaks(FRAMETIME);
            for (index = 0; index < 10; index++) {
                UpdatePickups(WORLD, WORLD->pickups_of_type[index], WORLD->pickup_type_count[index]);
            }
            UpdatePickups(WORLD, WORLD->temp_pickups, 0x40);
            VehicleMiniKitDetector(WORLD);
        }
        if (WORLD->level_idx == 0xb1 || WORLD->level_idx == 0xb0 || WORLD->level_idx == 0xb3 ||
            (WORLD->current_level->flags & LEVEL_STATUS) || WORLD->level_idx == 0xb2) {
            UpdateStarField(FRAMETIME);
        }
    }
    if (WORLD->current_level->always_update != NULL) {
        WORLD->current_level->always_update(WORLD);
    }
    UpdateLevelLoad();
    UpdateCutBorders();
    if (Paused != 0 && editor_active == 0) {
        NuWaterSpeed(0.0f);
    } else {
        NuWaterSpeed(FRAMETIME / (1.0f / 60.0f));
    }
    NuWaterReset();
    GameTiming();
    *moved = MoveScreen();
    UpdateFade();
    GameDisplaySettings(back_rgba);
    if (GAMEDEMO != 0) {
        DemoCoinCode();
    }
    if ((new_mode != -1 || new_level != -1) && Fade == -0.1f) {
        FadeOut();
    }
}

void NuMainRenderWorld(void) {
    int paused;
    int index;
    UpdateGameFog();
    SetGameFog();
    SetLevelLights(1.0f);
    SetSpotLightMode();
    g_unk0063c07c = GameCam;
    if (CUTSTOPGAME == 0) {
        DrawGameObjectsProcess(1);
    }
    NuRndrBeginScene(1);
    process_shadowmap_casting();
    NuRndrClear(0x1f00, back_rgba[0], 1.0f);
    DrawForceReflections(WORLD);
    Spinners_DrawReflections(WORLD);
    if (CUTSTOPGAME == 0) {
        DrawParts(Paused);
        if (CUTSTOPGAME == 0 && drawgameobjects != 0) {
            DrawGameObjects();
        }
    }
    Grabber_Draw(WORLD);
    SetLevelLights(1.0f);
    if (editor_active == 0 && Paused == 0 && CUTSTOPGAME == 0) {
        UpdateLocatorShadows();
        FUN_004a5200();
    }
    if (CUTSTOPGAME == 0) {
        DrawLocatorShadows();
    }
    paused = screendump != 0 ? g_unk03706518 : Paused;
    if (WORLD->level_objects->active != 0 && (CUTSTOPGAME == 0 || CUTDRAWWORLD != 0)) {
        DrawParallax();
    }
    if (CUTSTOPGAME == 0) {
        DrawWorldScenes();
        UpdateForceScreenCoordinates();
        DrawLevel(WORLD);
        Faders_Draw(WORLD);
        DrawTwinForceObjects();
        DrawStreaks();
        DrawBolts();
        DrawExplosions();
        DrawZipUps(WORLD);
        DrawZipUpLines();
        DrawCables();
        BuildIts_Draw(WORLD);
        FUN_004afd00(WORLD);
        DrawCameraRain(WORLD, GameCam);
        for (index = 0; index < 10; index++) {
            if (index != 4 && index != 5) {
                DrawPickups(WORLD, WORLD->pickups_of_type[index], WORLD->pickup_type_count[index]);
            }
        }
        SetPanelLights(1.0f);
        DrawPickups(WORLD, WORLD->pickups_of_type[4], WORLD->pickup_type_count[4]);
        DrawPickups(WORLD, WORLD->pickups_of_type[9], WORLD->pickup_type_count[9]);
        DrawPickups(WORLD, WORLD->pickups_of_type[5], WORLD->pickup_type_count[5]);
        SetLevelLights(1.0f);
        DrawPickups(WORLD, WORLD->temp_pickups, 0x40);
        DrawBlowUpStuff(WORLD);
    }
    DrawCutScenes();
    NuRndrShadPolys(g_unk03710f14);
    NuLgtLaserDraw(paused);
    if (WORLD->level_idx == 0xb1 || (WORLD->current_level->flags & LEVEL_STATUS) || WORLD->level_idx == 0xb2 ||
        (WORLD->level_idx == 0xb3 && StatusPacket.super_story != 0)) {
        DrawStarField(1.0f);
    }
    if (MainRenderTime != 1.0f) {
        DrawStarField(1.0f - MainRenderTime);
    }
    if (editor_active != 0) {
        NuQFntPushCoordinateSystem((NUQFNT_CSMODE)1);
        NuQFntSet(NULL);
        NuQFntSetScale(NULL, g_unk0064c8d8, g_unk0064c8d8);
        edmainRender();
        NuQFntPopCoordinateSystem();
    }
    Unk_00558040();
    DebrisSetForcedThinning(g_unk03713078);
    DebrisDraw(editor_active ^ paused, 1);
    DrawRippleSet(RippleSet);
    BurnoutApply(paused);
    NuRndrEndScene();
    NuLgtRenderAll(paused, &plr_lastpos);
    NuRndrBeginScene(1);
    UpdateDebrisRenderStackPriority();
    SortDebrisRenderStack();
    DebrisDraw(editor_active ^ paused, 0);
    NuRndrEndSceneEx(0);
    DebrisRenderToTarget();
    if (screendump == 0) {
        ViewCamDraw();
    }
    FUN_005a1630();
}

#define LEVEL_TITLES 0xb1
#define LEVEL_CREDITS 0xb2
#define LEVEL_STATUSSCREEN 0xb3
#define AREA_HUB 0x1c

extern "C" int NuMain(int argc, char **argv) {
    int moved;
    char id[61];
    float saved_frametime;
    WORLDINFO *saved_world;
    int previous_vbcnt;

    strncpy(id, "852F41D039DB4507A84B40487E76932C 0123456789ABCDECAT0123456IPA", 0x3d);
    NuEmptyFolded(&argc, &argv);
    InitOnce(argc, argv);
    APITransparentInit();
    NuSoundSetLoopHoldTime(0.5f);
    if (GamePad[0].bound_pad != NULL) {
        GamePad[0].bound_pad->deadzone = 0x2a;
        GamePad[0].bound_pad->deadrange = 0x60;
        GamePad[0].bound_pad->deadseek = 0x38;
        GamePad[1].bound_pad->deadzone = 0x2a;
        GamePad[1].bound_pad->deadrange = 0x60;
        GamePad[1].bound_pad->deadseek = 0x38;
    }
    bgProcInit();
    NewGame();
    g_unk0066a3dc = permbuffer_base;
    g_unk0066a3e0 = g_unk0066a3fc;
    g_unk03700444 = ConfigureMusic("audio\\music.txt", &g_unk0066a3dc, &g_unk0066a3e0);
    RegisterMusic(g_unk03700444);
    InitSfx(&g_unk0066a3dc, g_unk0066a3e0, "Audio\\Audio.cfg");
    LDataList[LEVEL_TITLES].music_index = GetMusicIndex("titles", g_unk03700444, -1);
    g_unk00641c98[0] = GetMusicIndex("Ep4_EndCredits", g_unk03700444, -1);
    g_unk00641c98[1] = GetMusicIndex("Ep5_EndCredits", g_unk03700444, -1);
    g_unk00641c98[2] = GetMusicIndex("Ep6_EndCredits", g_unk03700444, -1);
    APICharacterSysInit(&g_unk0066a3dc, g_unk0066a3e0, 0xf0, 0x30, 0x8e, 0x380, CDataList, SetCreatureLights);
    gizaimessagesys = CreateAIMessageSys(&g_unk0066a3dc, &g_unk0066a3e0, 0x40);
    FinishLoop(2);
    StartUpSequence();
    LoadPerm2();
    EndPerm();
    FadeLoop(TTab[0x34], 1, 0.3f);
    FinishLoop(2);

    if (GAMEDEMO != 0) {
        saved_world = WORLD;
        WORLD = NULL;
        PLAYERCOUNT = 0;
        PlayFMV(0, &characterbuffer_ptr, &characterbuffer_end);
        NuEmptyFolded();
        WORLD = saved_world;
    }
    if (Level == -1) {
        Level = LEVEL_TITLES;
    }

    Area = LDataList[Level].area_index;
    g_unk03707784 = -1;
    if (Area != -1 && (AData[Area].flags & 4) != 0) {
        NextArea_FreePlay = 1;
        FreePlay = 1;
    } else if (FreePlay != 0 && Area == AREA_HUB) {
        NextArea_FreePlay = 0;
        FreePlay = 0;
    } else if (GAMEDEMO > 1 || (GAMEDEMO != 0 && FreePlay != 0)) {
        FreePlay = 1;
        GAMEDEMO = 2;
    }
    makefreeplaymodellist = 0;
    if (Area == AREA_HUB) {
        MakeMapModelList();
    } else if (FreePlay != 0) {
        NextArea_FreePlay = 0;
        FreePlay = 0;
    }

    do {
        highallocaddr = 0;
        int current_episode = Area != -1 ? AData[Area].episode_index : -1;
        int previous_episode = g_unk03707784 != -1 ? AData[g_unk03707784].episode_index : -1;
        if (Area == -1 || current_episode == -1 || (previous_episode != -1 && current_episode != previous_episode)) {
            SuperStory = 0;
        }
        if (g_unk0066a348 != 0) {
            FUN_0058de10(0);
        }
        if ((Area != -1 && Area != g_unk03707784) || reset_area != 0) {
            if (gizaimessagesys != NULL) {
                ResetAIMessageSys(gizaimessagesys);
            }
        }
        g_unk0066a368 = 0;
        if (Area == -1 || AData[Area].episode_index == -1 || (AData[Area].flags & 0x10) == 0) {
            MissionMode = 0;
        }
        ResetCharacterBuffer(0);
        LoadAreaCharacters();
        if (g_unk0066a3b8 != 0) {
            MakeStatusPacket(Area, 1);
            g_unk0066a3b8 = 0;
        }
        if (g_unk0066a340 == 0) {
            ReArrangeLevelBuffers();
        }
        if (level_already_loaded == -1 || level_already_loaded != Level) {
            next_level = Level;
            g_unk03707748 = 0;
            WorldInfo_StreamLevel(NULL);
        }
        level_already_loaded = -1;
        WORLD = LWORLD;
        InitWorldInfo(WORLD);
        g_unk0066a414 = 1;
        DebrisGlassInit();
        new_level_from_menu = 0;
        NuSoundSetReverb(0);
        GameMode = 0;
        if ((Area != -1 && Area != g_unk03707784) || reset_area != 0) {
            if (BonusArea != 0 && Area == g_unk03707784 && (WORLD->current_level->flags & LEVEL_STATUS) == 0 &&
                (LDataList[LastLData].flags & LEVEL_STATUS) != 0) {
                g_unk0066b3c4 = 0;
                g_unk00660c5c = 0;
                last_door = NULL;
            } else {
                NewArea();
            }
            pause_rndr_on = 0;
        }
        GamePlayMusic(0);
        if (WORLD->level_idx == LEVEL_TITLES && g_unk03710b24.music_enabled == 0) {
            SetMusicVolume(0.0f);
        }
        if (Area == -1) {
            pause_rndr_on = 0;
        }
        reset_area = 0;
        reset_restart = 1;
        g_unk0370e068 = 0;
        if ((WORLD->current_level->flags & LEVEL_STATUS) == 0) {
            ResetTimer(&BonusTimer, 0.0f);
            BonusWinner = -1;
            BonusCoinTotal = 0;
        }
        MainFrameCounters.warmup_frame = 0;
        MainFrameCounters.every_frame = -1;
        MainFrameCounters.alternate_frame = -1;
        MainFrameCounters.third_frame = -1;
        MainFrameCounters.fourth_frame = -1;

        for (;;) {
            if (new_mode == -1) {
                g_unk0064bb70 = 1;
            }
            StartDebris();
            if (NOSOUND == 0) {
                NuSoundUpdate();
            }
            ClearPause();
            NuPause(0);
            if (NOSOUND == 0) {
                NuSoundUpdate();
            }
            StartFadeUp();
            g_unk03706510 = 1.0f;
            MainRenderTime = 1.0f;
            CheckResetBits();
            GamePlayMusic(1);
            if (WORLD->level_idx == LEVEL_TITLES && g_unk03710b24.music_enabled == 0) {
                SetMusicVolume(0.0f);
            }
            if (g_unk00643688 != 0) {
                RestoreGameCut();
                NuSoundUpdate();
                g_unk00643688 = 0;
            }
            pause_fade = 0.0f;
            moved = 0;
            RenderBufferSwap();
            // The counter is volatile: the original loads it three times here and uses none of the values. Which
            // variables took them is a guess.
            g_unk0066a3a8 = nuvideo_global_vbcnt;
            g_unk0066a3b0 = nuvideo_global_vbcnt;
            previous_vbcnt = nuvideo_global_vbcnt;
            g_unk0066a3a8 = 0;
            g_unk0066a3b0 = 0;
            FRAMETIME = g_unk036f60b4;
            if (g_unk0064bb70 != 0) {
                g_unk0064bb64 = -1;
                waiting_for_level = -1;
                gone_through_door_to_new_level = 0;
                waiting_for_new_level = 0;
            }
            g_unk0064bb70 = 1;
            NuEmptyFolded();
            for (int index = 0; index < 2; index++) {
                NuRndrBeginScene(1);
                NuRndrEndScene();
                NuRndrSwapScreen(1);
            }
            for (int index = 0; index < 2; index++) {
                NuTimeBarSlotReset(0, 0);
                NuTimeBarSlotReset(0, 1);
            }

            while ((new_mode == -1 && new_level == -1) || Fade < 1.0f || g_unk0066b3bc != 0 ||
                   (waiting_for_level != -1 && (g_unk0064bb70 != 0 || g_unk03707748 != 0)) || (g_unk00641be8 != -1 && new_mode == -1)) {
                Cut_BGLoadManager();
                NuGCutSceneSysPostBackgroundLoad();
                while (pc_app_active == 0) {
                    Sleep(1);
                    if (PCProcessMessages() == 0) {
                        break;
                    }
                }
                if (PCProcessMessages() == 0) {
                    break;
                }
                PCCheckDevice();
                if (Player[0] != NULL && Player[1] != NULL) {
                    NuPCActivePads(Player[0]->player_controlled, Player[1]->player_controlled, pause_i_pad);
                } else {
                    NuPCActivePads(Player[0] != NULL, Player[1] != NULL, pause_i_pad);
                }
                FUN_0058f630();
                NuTimeBarSlotReset(0, 0xf);
                _NuTimeBarSlotBegin(0, 0xf, "frmtmr");
                DebrisSetTimeIncrement(FRAMETIME);
                InitPanel(GetMenuID() == 5 ? (int)TempOptions.option_000a : (int)g_unk03710b24.option_000a);
                saved_frametime = FRAMETIME;
                FRAMETIME *= g_unk0064c910;
                if ((waiting_for_level == -1 || gone_through_door_to_new_level == 0) && screendump == 0) {
                    NuMainUpdateFrame(&moved);
                }
                if (waiting_for_level != -1 && screendump == 0) {
                    g_unk037078e0 += FRAMETIME;
                }
                if (g_unk00641be8 != -1 && screendump == 0) {
                    g_unk037134e0 += FRAMETIME;
                }
                FRAMETIME = saved_frametime;
                WidescreenCode();
                if (pc_app_active != 0) {
                    NuFrameBegin();
                    if (pc_app_active != 0 && pause_rndr_on == 0) {
                        if (MainRenderTime > 0.0f) {
                            NuMainRenderWorld();
                        } else {
                            NoRender();
                        }
                    }
                }
                DrawCutBorders(WORLD);
                HandlePauseRender();
                if (pc_app_active != 0 && NuRndrBeginScene(1) != 0) {
                    SetQFont2D();
                    SetPanelLights(1.0f);
                    NuRndrClear(0xe00, 0, 1.0f);
                    DrawPauseFade();
                    DrawPanel();
                    DrawFade();
                    NuRndrEndScene();
                }
                EndCutScenes();
                g_unk036f60d0++;
                previous_vbcnt = (int)g_unk0066a3a8;
                g_unk0066a3a8 = nuvideo_global_vbcnt;
                g_unk0066a3b0 = g_unk0066a3a8 - previous_vbcnt - 1 < 0 ? 0 : (int)(g_unk0066a3a8 - previous_vbcnt - 1);
                if (nurndr_tritot_this_frame > g_unk0066a350) {
                    g_unk0066a350 = nurndr_tritot_this_frame;
                }
                g_unk0066a354 = nurndr_tritot_this_frame;
                if (pc_app_active != 0) {
                    FRAMETIME = NuFrameEnd();
                }
                if (g_unk0066a3b0 > 2) {
                    g_unk0066a3b0 = 2;
                }
                if (moved != 0) {
                    SetScreenPos();
                    moved = 0;
                }
                if (screendump != 0) {
                    if (screendump == 1) {
                        NuPCVideoScreenDump("dump\\dump", 1, 1.0, 1.0, -1, &WorldInfo[1].giz_buffer, &WorldInfo[1].buffer_end);
                        Paused = g_unk03706518;
                    }
                    screendump--;
                }
            }

            NuEmptyFolded();
            NuEmptyFolded();
            ClearPause();
            NuPause(0);
            ViewCamSetActive(0, NULL);
            FUN_00475b00();
            if (new_mode == -1) {
                if (g_unk0066a2b0 != 0) {
                    g_unk0066b3e0 = 1;
                }
                if (PcWindowQuit == 0 && g_unk0066b3e4 == 0) {
                    FinishLoop(2);
                }
            }
            g_unk0066b3e4 = 0;
            SetScreenPos();
            StopPadMotors();
            dummyFunc();
            StopDebris();
            StopCutScenes(WORLD);
            if (NOSOUND == 0) {
                NuEmptyFolded();
                NuSoundUpdate();
            }
            StoreLevelProgress(WORLD);
            StoreStatusTakeOverObjectSys();
            FUN_00492580();
            if (new_mode == -1) {
                break;
            }
            GameMode = new_mode;
            if (PcWindowQuit != 0) {
                break;
            }
            g_unk0064bb70 = 0;
        }

        g_unk0064bb70 = 1;
        if (new_level_from_menu != 0) {
            ClearLevelProgress(WORLD->area_index, 1);
        }
        LastLData = Level;
        Level = new_level;
        g_unk03707784 = Area;
        Area = LDataList[new_level].area_index;
        if (Area == g_unk03707784 && Area != -1) {
            ++g_unk0066a2c4;
        } else {
            g_unk0066a2c4 = 0;
        }
        if (Area != g_unk03707784 || new_level == LEVEL_STATUSSCREEN || (LDataList[new_level].flags & LEVEL_STATUS) != 0 ||
            (BonusArea != 0 && (LDataList[LastLData].flags & LEVEL_STATUS) != 0) || new_level_from_menu != 0) {
            if (NOSOUND == 0) {
                MusicClearAll();
                SoundKillAll();
            }
        }
        if (new_level == LEVEL_STATUSSCREEN || (LDataList[new_level].flags & LEVEL_STATUS) != 0) {
            MakeStatusPacket(g_unk03707784, 0);
            if (new_level != LEVEL_STATUSSCREEN && StatusPacket.player_count != 0) {
                UpdateAchievements((int)&StatusPacket);
            }
        }
        if (Area != -1 && Area == g_unk03707784) {
            if (new_level_from_menu != 0) {
                MakePlayerList(8);
                UsePlayerList = 2;
            } else {
                MakePlayerList(8);
                UsePlayerList = 1;
            }
        } else if (Area == AREA_HUB && LastLData != LEVEL_TITLES && PLAYERCOUNT == 2) {
            MakePlayerList(PLAYERCOUNT);
            UsePlayerList = 1;
        } else {
            if (PLAYERCOUNT > 0) {
                UsePlayerList = 2;
            }
            MakePlayerList(8);
            g_unk00660c5c = 0;
        }
        if (Area != -1 && (AData[Area].flags & 4) != 0) {
            NextArea_FreePlay = 1;
            FreePlay = 1;
        } else if (Area == -1) {
            NextArea_FreePlay = 0;
            FreePlay = 0;
        }
        if (Area != -1) {
            if (new_level_from_menu != 0 && Area != g_unk03707784) {
                if (Area == AREA_HUB) {
                    NextArea_FreePlay = 0;
                }
                FreePlay = NextArea_FreePlay;
                if (FreePlay != 0) {
                    if (Player[0] != NULL) {
                        Player[0]->id = -1;
                    }
                    if (Player[1] != NULL) {
                        Player[1]->id = -1;
                    }
                    makefreeplaymodellist = 1;
                }
            }
        }
        if (StatusPacket.player_count != 0 &&
            (LastLData == LEVEL_STATUSSCREEN || (LDataList[LastLData].flags & LEVEL_STATUS) != 0 || LastLData == LEVEL_CREDITS)) {
            for (int index = 0; index < 8; index++) {
                if (index < 2) {
                    FreePlayPlayers[index] = StatusPacket.player_models[index];
                    PlayerActive[index] = StatusPacket.player_active[index];
                } else {
                    FreePlayPlayers[index] = -1;
                    PlayerActive[index] = 0;
                }
                g_unk03713520[index] = 0;
                g_unk03713500[index] = 0;
            }
            UsePlayerList = Area == AREA_HUB && LastLData != LEVEL_TITLES ? 1 : 2;
        }
        if (Area == AREA_HUB && g_unk03707784 != AREA_HUB) {
            if (LastLData == LEVEL_CREDITS && StatusPacket.player_count != 0) {
                RememberPlayerIDs(1, StatusPacket.player_models[0], StatusPacket.player_models[1]);
            }
            MakeMapModelList();
        }
        StopPadMotors();
        FreeGameObjSabreLights();
        ClearUpAreaData();
        if (g_unk0066a348 != 0) {
            FUN_0058de10(0);
        }
        MenuReset();
        if (LastLData == LEVEL_TITLES || new_level_from_menu != 0 || ((LDataList[LastLData].flags & LEVEL_STATUS) != 0 && BonusArea == 0) ||
            Area != g_unk03707784 || g_unk0064c8e0 == 0) {
            ResetWorldInfo(&WorldInfo[0], -1);
            if (g_unk03707784 == -1 || (AData[g_unk03707784].flags & 8) == 0) {
                ResetWorldInfo(&WorldInfo[1], -1);
            }
            level_already_loaded = -1;
        }
    } while (PcWindowQuit == 0);

    if (WorldInfo[0].loaded != 0) {
        DumpWorldInfo(&WorldInfo[0]);
    }
    if (WorldInfo[1].loaded != 0) {
        DumpWorldInfo(&WorldInfo[1]);
    }
    DumpAreaData(1);
    if (g_unk0066a3c0 != NULL) {
        NuGScnRemove(g_unk0066a3c0);
    }
    if (g_unk0066a3d0 != NULL) {
        NuGScnRemove(g_unk0066a3d0);
    }
    if (vehicle_scene != NULL) {
        NuGScnRemove(vehicle_scene);
    }
    if (g_unk0066a3c4 != NULL) {
        NuGScnRemove(g_unk0066a3c4);
    }
    if (backdrop_scene != NULL) {
        NuGScnRemove(backdrop_scene);
    }
    return 0;
}
