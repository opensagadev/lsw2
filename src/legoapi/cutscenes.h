// from saga-pc src/legoapi/cutscenes/cutscenes.h
#pragma once

#include "common.h"
#include "nu2api/nucore/nutypes.h"

struct NUGCUTSCENE_s;
struct WORLDINFO_s;
struct instNUGCUTSCENE_s;

/* CUTINFO.flags: the keywords of a cut scene's text file */
#define CUTINFO_STOP_GAME 0x1         /* cleared by in_game */
#define CUTINFO_DRAW_WORLD 0x2        /* cleared by world_draw_off and in_game */
#define CUTINFO_TRANSLATE 0x4         /* translate */
#define CUTINFO_LOCK_FOG 0x8          /* lock_fog=on */
#define CUTINFO_NO_FOG 0x10           /* no_fog */
#define CUTINFO_DEB_PAGE_LEVEL 0x20   /* deb_page=level */
#define CUTINFO_SNAP_OUT 0x40         /* snap_out */
#define CUTINFO_CAM_ONLY 0x80         /* cam_only */
#define CUTINFO_REPLACE_PLAYERS 0x100 /* replace_players */
#define CUTINFO_BURNOUT 0x200         /* burnout_threshold=, burnout_intensity=, burnout_flare= */
#define CUTINFO_WIPE_OUT 0x400        /* wipe_out */
#define CUTINFO_LOOPING 0x800         /* looping */
#define CUTINFO_NEW_MODE 0x1000       /* new_mode */
#define CUTINFO_IN_GAME 0x2000        /* in_game */
#define CUTINFO_LEVEL_INTRO 0x4000    /* level_intro */
#define CUTINFO_START_CAM 0x8000      /* start_cam */

#define CUT_TEXANIMS 4
#define CUT_FADEFOGS 2

/* A texture animation the cut scene starts at a frame (tex_anim=). */
typedef struct CUTTEXANIM {
    f32 frame;
    i32 index;
} CUTTEXANIM;

/* The fog the cut scene fades to from a frame on (fadefog=). */
typedef struct CUTFADEFOG {
    f32 frame;
    f32 near_distance;
    f32 far_distance;
    f32 value;
} CUTFADEFOG;

typedef struct CUTINFO {                         // size 0x100
    struct NUGCUTSCENE_s *scene;                 // 0x00
    struct instNUGCUTSCENE_s *instance;          // 0x04
    char name[0x40];                             // 0x08
    u32 flags;                                   // 0x48
    f32 current_frame;                           // 0x4c
    f32 frames_per_second;                       // 0x50
    f32 burnout_threshold;                       // 0x54
    f32 burnout_intensity;                       // 0x58
    f32 burnout_flare;                           // 0x5c
    f32 camera_near_clip;                        // 0x60
    i16 camera_far_clip;                         // 0x64
    i16 music_index;                             // 0x66
    i16 skip_level;                              // 0x68
    u8 linked_audio;                             // 0x6a
    u8 blob_shadow_alpha;                        // 0x6b
    u8 blob_shadow_fade_near;                    // 0x6c
    u8 blob_shadow_fade_far;                     // 0x6d
    u8 reflection_range;                         // 0x6e
    char debris_render_group;                    // 0x6f
    char door_name[0x10];                        // 0x70
    char next_cutscene[0x40];                    // 0x80
    CUTTEXANIM texture_animations[CUT_TEXANIMS]; // 0xc0
    CUTFADEFOG fade_fog[CUT_FADEFOGS];           // 0xe0
} CUTINFO;

/* A clip of the menu's cut scene player: its level, and which cut scene of the level it is. */
typedef struct CUTSCENEPLAYERCLIP {
    i16 level;
    i8 unknown_02;
    i8 cutscene;
} CUTSCENEPLAYERCLIP;

#define MAX_LEVEL_CUTSCENES 8

#ifdef __cplusplus
extern "C" {
#endif
    extern i32 CUTSTOPGAME;
    extern CUTINFO *CutStopInfo;
    extern i32 CUTNOFOG;
    extern i32 CUTTRANSLATE;
    extern i32 CUTCAMONLY;
    extern i32 g_unk03713078;
    extern i32 CutSceneWaiting;
    extern i32 g_unk03713080;
    extern i32 CUTLOCKFOG;
    extern i32 CUTDRAWWORLD;

    extern f32 CutBorderScale;
    extern i32 cut_waiting_for_new_level;
    extern CUTSCENEPLAYERCLIP *CutScenePlayer;
    extern i32 RenderHubFromCutscenePlayer;

    struct instNUGCUTSCENE_s *FindCutSceneInst(struct WORLDINFO_s *world, char *name);
    void InitCutSceneSystem(void);
    void DestroyCutScenes(struct WORLDINFO_s *world);
    void StartNewCutScenes(void);
    CUTINFO *FindCutScene(struct WORLDINFO_s *world, char *name);
    void StopCutScenes(struct WORLDINFO_s *world);
    void ResetCutScenes(void);
    i32 CutSkippable(CUTINFO *cut);
    void EndCutScenes(void);
    void UpdateCutBorders(void);
    void DrawCutScenes(void);
    void DrawCutBorders(struct WORLDINFO_s *world);
    void Cut_BGLoadManager(void);
    i32 ConfigureCutScenes(struct WORLDINFO_s *world, char *text);
    void StartCutScenePlayer(CUTSCENEPLAYERCLIP *clip);
    i32 CanStartCutScenePlayer(CUTSCENEPLAYERCLIP *clip);
    CUTINFO *NewCutScene(CUTINFO *cut, struct WORLDINFO_s *world, char *name, i32 unused_4);
#ifdef __cplusplus
}

void UpdateCutScenes(i32 paused);
#endif
