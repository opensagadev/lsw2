// from saga-pc src/batman.cpp, legoapi/buffers.cpp and legoapi/timing.cpp
#include "legoapi/cutscenes.h"
#include "legoapi/audio.h"
#include "legoapi/bolts.h"
#include "legoapi/cheats.h"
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
#include "legogame/pcstarwars.h"
#include "legogame/players.h"
#include "legogame/status.h"

extern "C" {
#include "gameapi/edtools/edmain.h"
#include "gameapi/effects/objects/part.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "gameapi/rtl/rtl.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/nulight.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nutexanim.h"
#include "nu2api/nusound3/nusound.h"
}

/* Things that happen only every second, third or fourth frame. */
typedef struct FRAMECOUNTERS {
    signed char warmup_frame;
    signed char every_frame;
    signed char alternate_frame;
    signed char third_frame;
    signed char fourth_frame;
} FRAMECOUNTERS;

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
    extern FRAMECOUNTERS MainFrameCounters;

    extern int NuMainRendererControl;
    extern int g_unk0066a410; /* only the debris goes on */
    extern float AddCoinDelay[2];
    extern int g_unk0064bb68;
    extern OPTIONSSAVE g_unk03710b24; /* Game.options_save */
    extern float DoubleScore;
    extern ADAPTIVEDIFFICULTY adaptivedifficulty;
    extern float g_unk0066abd4;
    extern float ChatterWait;
    extern float g_unk0066b6e0[2];
    extern int g_unk006439cc;
    extern GAMECAMERA *g_unk0063c07c;
    extern int drawgameobjects;
    extern int g_unk03706518; /* Paused as it was before the picture is taken */
    extern float MainRenderTime;
    extern float g_unk0064c8d8;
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
    void FUN_00443f80(void);
    void PlayerRumble(GAMEOBJECT *obj);
    void ShoveObjectSysReset(void);
    void FUN_004ae950(WORLDINFO *world);
    void UpdateTubes(WORLDINFO *world);
    void UpdateZipUps(WORLDINFO *world);
    void UpdateExplosions(void);
    void ObstacleChains_Update(WORLDINFO *world);
    void FUN_004b54a0(void);
    void DrawForceImHere(void);
    void MoveGameCamera(GAMECAMERA *camera);
    void GameObjectToCameraDistances(void);
    void SetCameraMatrices(void);
    void VehicleMiniKitDetector(WORLDINFO *world);
    void UpdateStarField(float elapsed);
    void ProcessMusicChanges(void);
    void FUN_004c24b0(void);
    void GameTiming(void);
    void FUN_004372d0(void);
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
    void FUN_0042e980(WORLDINFO *world);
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

void DrawGameObjects(void);
extern float brickimpactwait;
extern float coinimpactwait;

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
        FUN_004c24b0();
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
            FUN_00443f80();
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
            FUN_004ae950(WORLD);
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
            FUN_004b54a0();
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
        FUN_004372d0();
    }
    if ((g_unk006439cc != -1 || new_level != -1) && Fade == -0.1f) {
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
        FUN_0042e980(WORLD);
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
