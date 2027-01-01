// from saga-pc src/legogame/creature.cpp
#include "legoapi/areas.h"
#include "legogame/game_deb.h"
#include "legoapi/cutscenes.h"
#include "legoapi/gameobject.h"
#include "legoapi/edsplines.h"
#include "legoapi/gamepads.h"
#include "legoapi/audio.h"
#include "legoapi/gizforce.h"
#include "legoapi/lighting.h"
#include "legoapi/surfaces.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/collection.h"
#include "legogame/game.h"
#include "legogame/oldgame.h"
#include "legogame/game_obj.h"
#include "legogame/gizmopickup.h"
#include "legogame/grabber.h"
#include "legogame/levels.h"
#include "legogame/motion.h"
#include "legogame/torpedo.h"
#include "legogame/players.h"
#include "legogame/shop.h"
#include "legogame/move.h"
#include "legogame/creature.h"
#include "legogame/gamecam.h"

extern "C" {
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/NewTerrain.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/bgproc.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/nuportal.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
}
#include "nu2api/numath/vumtx.h"

#include <stdio.h>
#include <string.h>

/* A pseudo random number from 0 to n - 1. */
#define RANDOM(n) (qrand() / (0xffff / (n) + 1))

#define MAX_CHARACTERS 240
#define MAX_PLAYERS 8
#define MAX_SHADOW_LOCATORS 5
#define MAX_LOCATORS 16
#define MAX_CHARACTER_ANIMS 0x8e

#define NO_TERRAIN 2000000.0f

#define CHARACTER_NAME_NONE (-1)

/* PLAYERPACKET.character_context */
#define CONTEXT_DOOMED 44
#define CONTEXT_SLIDE 52
#define CONTEXT_EATEN 59

#define MENU_MINIKIT 12

typedef struct ANIMREDIRECT_s {
    char *name;
    i16 action_id;
} ANIMREDIRECT;

typedef struct ICONPOSITION_s {
    float x;
    float y;
} ICONPOSITION;

#define MAX_COLLECTED 128

typedef struct UNK661918_s {
    int blocked[12];
} UNK661918;

extern "C" {
    extern CHARACTERDATA CDataList[MAX_CHARACTERS];
    extern PLAYERCHARACTERCONFIG g_unk0063c9d0;
    extern ANIMREDIRECT g_unk00640e70[];
    extern int g_unk0063c9b8;
    extern int nopakfile;
    extern VARIPTR characterbuffer_ptr;
    extern VARIPTR characterbuffer_end;
    extern VARIPTR g_unk0066a3dc;
    extern VARIPTR g_unk0066a3e0;
    extern int MissionMode;
    extern int HIGHGAMEOBJECT;
    extern GAMEOBJECT *Obj;
    extern GAMEOBJECT *Player[MAX_PLAYERS];
    extern GAMEOBJECT *player;
    extern GAMEOBJECT *player2;
    extern int g_unk00661b84;
    extern APICHARACTERMODELLIST FreePlayCharacters[];
    extern NUVEC *g_unk037079a0[MAX_PLAYERS];
    extern u16 g_unk03707530[MAX_PLAYERS];
    extern struct nucamera_s *pNuCam;
    extern float FRAMETIME;
    extern float DEFAULTFPS;
    extern float EShadY;
    extern NUVEC ShadNorm;
    extern int g_unk036f60ec;
    extern float g_unk036f60c8;
    extern APICHARACTERMODELLIST *g_unk0066a334;
    extern CHARSCENE g_unk00661ba8[3];
    extern OLDGAMESAVE Old_Game;
    extern COLLECT g_unk00641b98;
    extern unsigned char g_unk006439d2;
    extern unsigned char g_unk006439e6;
    extern float g_unk00641bbc;
    extern float g_unk00641bc0;
    extern float g_unk00641bc4;
    extern float g_unk00641bc8;
    extern float g_unk00641bcc;
    extern float g_unk00641bd4;
    extern float g_unk00641bd8;
    extern float g_unk00641bdc;
    extern float ICONSIZE;
    extern float Fade;

    extern int g_unk0066a394;
    extern int g_unk0064c8e0;
    extern int g_unk0064e2f0;
    extern int append;
    extern unsigned char (*LevelCharacterTypeIDFn)(char *name);

    extern float ALLOWJUMPTIME;
    extern float FORCEGLOWTIME;
    extern int drawcharactermodel_locatorsupdated;
    extern int PLAYERCOUNT;
    extern i16 g_unk03706680[];
    extern int g_unk0066a380;
    extern int g_unk0370fed8[2];
    extern int Area;
    extern int g_unk03707784;
    extern int netclient;
    extern int newgamecam;
    extern unsigned char g_unk03735f0c;
    extern float g_unk037063e0[2];
    extern u16 g_unk037063f4[2];
    extern int g_unk0066a384; /* a button lifts the player */
    extern int g_unk00661b8c;
    extern i16 DemoCoinTriggerID[3];
    extern int DemoCoinTrigger;
    extern int Done_AnyToggle;

    void LoseHelmet(GAMEOBJECT *obj, int swapping, int silent);
    void DestroySnakeBody(GAMEOBJECT *obj);
    void GetTopBot(GAMEOBJECT *obj);
    void GameObjectDimensions(GAMEOBJECT *obj);
    void ResetForceLineOfSight(GAMEOBJECT *obj);
    int StartSlide(GAMEOBJECT *obj, int check_contact);
    void ResetCode(GAMEOBJECT *obj);
    float BuildItMul(GAMEOBJECT *obj);
    void AutoWeaponOnOff(GAMEOBJECT *obj);
    void APIObjectVelocities(GAMEOBJECT *obj);
    void ShoveSystemCheckGameObject(GAMEOBJECT *object);
    float VehicleTurnOrLoopOffset(GAMEOBJECT *obj);
    void Draw3DObjectMtx(int object, NUMTX *mtx);
    int MatrixReflection(NUMTX *mtx, int mode, float height, NUMTX *reflection);
    void ComplexSockPosition(struct socksys_s *sys, NUVEC *position, int, int, SOCKPOSITION *sock);
    int AllMiniKitsDone(void);
    int bgGetProcActive(void);
    void DrawPlayerIcon(int id, float x, float y, float z, float size, int frame, float, float, int);
    CHARACTER_MODEL_LAYERS *APICharacterLoaded(int id);
    void SetAnimTimeRandom(CHARACTER_MODEL_LAYERS *model, ANIMPACKET *packet);

    int ShadowInfo(void);
    int EShadowInfo(void);
    void NuRndrAddShadow(NUVEC *position, float radius, int alpha, int xrot, int yrot, int zrot);
    void ResetForceGlow(PLAYERPACKET *packet);
    void NewTerrPlatformsOff(void);
    GAMEOBJECT *GetNamedGameObject(AISYS *aisys, char *name);
    void DrawForceGlowSprite(NUVEC *position, float radius, int model, float alpha);
    void DrawSnakeBody(GAMEOBJECT *obj);
    void AddToAIGroup(AIGROUP *group, APIOBJECT *obj);
    void NuSound3AddRumble(void *pad, float duration, int strength, float, float buzz);
    void Move_DEFAULT(struct GameObject_s *obj);
    void Animate_DEFAULT(struct GameObject_s *obj);
    extern GAMEOBJECT *CarWashHack;
    extern unsigned char g_unk00643a86; /* every sabre is purple */
    extern unsigned char g_unk00643a0e;
    extern PLAYERCHARACTERCONFIG *g_unk00661b98;
    extern CHARACTER_MODEL_LAYERS *g_unk00661b9c;
    extern int g_unk00661ba0;
    extern int g_unk00661ba4;
    extern int casting_shadowmap;
    extern int drawcharactermodel_keepmergeaction;
    extern int movegamecamera_forcesock;
    extern unsigned char g_unk00643a4a;
    extern unsigned char *RoomVisible; /* a flag for each room of the level: it is visible */
    void CancelSpecialAttack(GAMEOBJECT *obj);
    int OnOrInsidePlane(NUVEC *point, NUVEC *plane_point, NUVEC *plane_normal, NUVEC *corrected_point, float normal_offset,
                        float *distance);
    void ApplyExtraRotation(GAMEOBJECT *object, NUMTX *m);
    void DrawBuildItPiece(GAMEOBJECT *object, int reflect);
    void Bonus_DrawMiniKit(GAMEOBJECT *object);
    void Customise_DrawAccessories(GAMEOBJECT *obj, NUMTX *matrices);
    float GetHoverPosY(GAMEOBJECT *object);
    int InNarrowSock(GAMEOBJECT *object);
    float GetVehicleSpeedMul(GAMEOBJECT *object, float speed);
    int NuRndrFxItemsDisabled(void);
    int APIDrawCharacterModel(CHARACTER_MODEL_LAYERS *model, CHARACTERDATA *character_data, ANIMPACKET *animation, NUMTX *matrix,
                              NUMTX *unused_matrix, NUMTX *reflection_matrix, NUVEC *locator_positions, NUMTX *locator_matrices,
                              GAMEOBJECT *object, unsigned int flags, NUJOINTANIM *joint_overrides, int joint_override_count, int paused,
                              float frame_time, NUMTX *output_matrices, void (*footprint_callback)(void *, GAMEOBJECT *, int, int),
                              struct APIDEBRISSYS *debris_sys);
    int GetRefObj(int object);
    int GetThrowLocator(GAMEOBJECT *object);
    float AnimListFrame(CHARACTER_MODEL_LAYERS *model, int animation, int index);
    extern int IgnoreWallSplines;
    extern int g_unk0066a388;
    void TerrainSetImpactData(void *records, int *count, int max_records);
    void TerrainSetPlatConnectTol(float tolerance);
    void TerrainPlatGetMtx(int platform, NUMTX **previous, NUMTX **current);
    void NewTerrainScaleYMask(NUVEC *position, NUVEC *movement, u8 *hit_flags, int object_index, float radius, float collision_radius,
                              float object_scale, int embedded_retry, int scan_flags, int terrain_mask);
    void FUN_004baef0(int count, int, int, NUVEC *position, NUVEC *direction, float speed, int player, float scale, float height,
                      GAMEOBJECT *object, int, int);
}
extern float g_unk006457c4;

int GetMenuID(void);

NUGSCN *g_unk03713120[MAX_CHARACTERS];
PLAYERCHARACTERCONFIG g_unk037135c0[MAX_CHARACTERS];
NUVEC plr_lastpos;
int g_unk03713500[MAX_PLAYERS];
unsigned char g_unk03713520[MAX_PLAYERS];
i16 FreePlayPlayers[MAX_PLAYERS];
unsigned char g_unk03713540[MAX_PLAYERS];
extern "C" unsigned char PlayerActive[MAX_PLAYERS];
unsigned char g_unk037134e8[MAX_PLAYERS];
unsigned char g_unk03713108[MAX_PLAYERS];
unsigned char g_unk037135b0[MAX_PLAYERS];
unsigned char g_unk036f6050[MAX_PLAYERS];
int g_unk037135b8;
int g_unk00661b88;
float g_unk037134e0;
ICONLIST g_unk03713550[3];
ICONPOSITION g_unk03724000[MAX_COLLECTED];

extern "C" void InitGameCData(void) {
    PLAYERCHARACTERCONFIG *config = g_unk037135c0;
    int i;

    g_unk037135c0[0] = g_unk0063c9d0;
    memcpy(&config[1], config, sizeof(g_unk037135c0) - sizeof(g_unk037135c0[0]));
    // Exact, but this spelling is a guess: the loop ends with a signed comparison of the address
    for (i = 0; (int)config < (int)&g_unk037135c0[MAX_CHARACTERS]; i++, config++) {
        CDataList[i].game_character = config;
        CDataList[i].extra_flags = 0;
        if (CDataList[i].name_id == CHARACTER_NAME_NONE) {
            CDataList[i].name_id = 1;
        }
        if (CDataList[i].game_character == NULL) {
            CDataList[i].game_character = &g_unk0063c9d0;
        }
        if (CDataList[i].move_fn == NULL) {
            CDataList[i].move_fn = Move_DEFAULT;
        }
        if (CDataList[i].animate_fn == NULL) {
            CDataList[i].animate_fn = Animate_DEFAULT;
        }
    }
}

extern "C" void LoadIconScenes(ICONLIST *list, int area) {
    char path[0x100];
    int icon;
    int id;

    if (list) {
        for (; (id = list->character) != -1; list++) {
            if (g_unk03713120[id] == NULL && list->load) {
                icon = CDataList[id].icon_model;
                if (icon != -1) {
                    NuStrCpy(path, "stuff\\icons\\");
                    NuStrCat(path, ObjectTable[icon].name);
                    NuStrCat(path, ".gsc");
                    g_unk03713120[id] = NuGScnRead(&characterbuffer_ptr, characterbuffer_end, path);
                }
            }
        }
    }
}

extern "C" void DumpIconScenes(void) {
    int i;

    for (i = 0; i < MAX_CHARACTERS; i++) {
        if (g_unk03713120[i]) {
            NuGScnRemove(g_unk03713120[i]);
            g_unk03713120[i] = NULL;
        }
    }
}

extern "C" {
    float g_unk0063c9c0 = 20.0f;
    float g_unk0063c9c4 = 50.0f;
    float g_unk0063c9c8 = 2.5f;
    float g_unk0063c9cc = 15.0f;
    PLAYERCHARACTERCONFIG g_unk0063c9d0 = {0.1f,
                                           0.0f,
                                           1.0f,
                                           2.0f,
                                           3.0f,
                                           0.75f,
                                           -5.0f,
                                           -5.0f,
                                           -5.0f,
                                           0.0f,
                                           2.0f,
                                           0.5f,
                                           1.0f,
                                           2.0f,
                                           0.5f,
                                           1.0f,
                                           1.0f,
                                           0.0f,
                                           0.0f,
                                           0.0f,
                                           0.0f,
                                           0.0f,
                                           0.3375f,
                                           1.0471976f,
                                           0.34906587f,
                                           10.0f,
                                           -1.8325958f,
                                           0.0f,
                                           6.0f,
                                           3.0f,
                                           0.5f,
                                           -0.5f,
                                           1.0f,
                                           1.0f,
                                           1.0f,
                                           1.0f,
                                           1.0f,
                                           0.0f,
                                           99.0f,
                                           0,
                                           0,
                                           0x1,
                                           0x1,
                                           0x1,
                                           0x1,
                                           0x1,
                                           2.75f,
                                           5.5f,
                                           {10.0f, 5.0f},
                                           {4, 2},
                                           {-1, -1, -1, -1, -1, -1},
                                           -1,
                                           -1,
                                           -1,
                                           -1,
                                           -1,
                                           -1,
                                           -1,
                                           1250,
                                           0,
                                           0,
                                           1,
                                           0,
                                           255,
                                           0,
                                           {-1, -1, -1, -1},
                                           {-1, -1, -1, -1},
                                           {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
                                           {-1, -1},
                                           -1,
                                           -1,
                                           -1,
                                           -1,
                                           -1,
                                           -1,
                                           -1,
                                           -1,
                                           -1,
                                           -1,
                                           -1,
                                           255,
                                           -1,
                                           -1,
                                           -1};
    unsigned char g_unk00640fb8[5] = {0, 0, 0, 7, 14};
    unsigned char g_unk00640fc0[5] = {20, 20, 8, 8, 4};
    unsigned char g_unk00640fc8[3] = {3, 9, 19};
    unsigned char g_unk00640fcc[3] = {1, 12, 15};
    unsigned char g_unk00640fd0[3] = {2, 13, 16};
    unsigned char g_unk00640fd4[3] = {6, 10, 17};
    unsigned char g_unk00640fd8[3] = {5, 11, 18};
    unsigned char g_unk00640fdc[3] = {0, 3, 6};
    unsigned char g_unk00640fe0[3] = {1, 4, 7};
    unsigned char g_unk00640fe4[3] = {2, 5, 8};
    unsigned char g_unk00640fe8[3] = {1, 5, 7};
    unsigned char g_unk00640fec[3] = {2, 3, 6};
    unsigned char g_unk00640ff0[3] = {0, 4, 8};
    i16 g_unk00640ff4[2] = {38, 38};
    float g_unk00640ff8 = 0.05f;
    float TOGGLEHOLDTIME = 1.0f;
    /* the time between two changes while the button is held */
    float g_unk00641000 = 0.25f;
    int g_unk00641004 = 1638;
    int g_unk00641008 = 1638;
    float g_unk0064100c = 0.01f;
    float g_unk00641010 = 10.0f;
    float g_unk00641014 = 10.0f;
    float g_unk00641018 = 4.0f;
    float g_unk0064101c = 16384.0f;
    int g_unk00641020 = 1;
    int g_unk00641024 = -65;
    int g_unk00641028 = -1;
    float g_unk0064102c = 2000000.0f;
    float g_unk00641030 = 25.0f;
    static COLLECT_ITEM g_unk00641038[129] = {
        {18, 1, -1, 0, 0, "------"},
        {202, 1, -1, 0, 0, "------"},
        {185, 1, -1, 0, 0, "------"},
        {3, 1, -1, 0, 0, "------"},
        {7, 1, -1, 0, 0, "------"},
        {23, 1, -1, 0, 0, "------"},
        {51, 1, -1, 0, 0, "------"},
        {28, 1, -1, 0, 0, "------"},
        {11, 1, -1, 0, 0, "------"},
        {29, 1, -1, 0, 0, "------"},
        {24, 1, -1, 0, 0, "------"},
        {138, 1, -1, 0, 0, "------"},
        {19, 1, -1, 0, 0, "------"},
        {152, 1, -1, 0, 0, "------"},
        {153, 1, -1, 0, 0, "------"},
        {22, 1, -1, 0, 0, "------"},
        {5, 1, -1, 0, 0, "------"},
        {30, 1, -1, 0, 0, "------"},
        {52, 1, -1, 0, 0, "------"},
        {20, 1, -1, 0, 0, "------"},
        {124, 1, -1, 0, 0, "------"},
        {196, 1, -1, 0, 0, "------"},
        {136, 1, -1, 0, 0, "------"},
        {157, 1, -1, 0, 0, "------"},
        {158, 1, -1, 0, 0, "------"},
        {21, 1, -1, 0, 0, "------"},
        {201, 1, -1, 0, 0, "------"},
        {218, 1, -1, 0, 0, "------"},
        {35, 1, -1, 10, 0, "------"},
        {31, 1, -1, 0, 0, "TCG472"},
        {34, 1, -1, 0, 0, "------"},
        {27, 1, -1, 0, 0, "------"},
        {33, 1, -1, 0, 0, "ABS621"},
        {8, 2, 0, 10, 0, "------"},
        {15, 2, 0, 10, 3420644613, "------"},
        {48, 2, 0, 10, 1705678317, "------"},
        {4, 2, 1, 10, 4122829286, "------"},
        {17, 2, 1, 10, 4117896548, "------"},
        {46, 2, 2, 10, 851128609, "------"},
        {165, 2, 2, 10, 60629816, "------"},
        {166, 2, 2, 10, 3830019540, "------"},
        {43, 2, 3, 10, 2338021110, "------"},
        {44, 2, 3, 10, 421751481, "------"},
        {45, 2, 3, 10, 3450270548, "------"},
        {9, 2, 3, 10, 4042675068, "------"},
        {126, 2, 4, 10, 2580131981, "------"},
        {137, 2, 10, 10, 3683162674, "------"},
        {102, 2, 10, 10, 382845194, "------"},
        {53, 2, 10, 10, 365656064, "------"},
        {40, 2, 10, 10, 1033220648, "------"},
        {199, 2, 10, 10, 2981614599, "------"},
        {187, 2, 14, 10, 2688740514, "------"},
        {154, 2, 14, 10, 2309628577, "------"},
        {188, 2, 14, 10, 3479491894, "------"},
        {200, 2, 14, 10, 4229551212, "------"},
        {97, 2, 18, 10, 1415687409, "------"},
        {180, 2, 18, 10, 3793196655, "------"},
        {191, 2, 18, 10, 1679226792, "------"},
        {181, 2, 19, 10, 3821585469, "------"},
        {2, 2, 19, 10, 768082140, "------"},
        {194, 2, 21, 10, 2618679585, "------"},
        {189, 2, 22, 10, 3450443400, "------"},
        {1, 2, 22, 10, 245028577, "------"},
        {206, 2, 23, 10, 3734491248, "------"},
        {12, 0, -1, 10, 2144584651, "------"},
        {190, 3, -1, 10, 1626096578, "------"},
        {221, 3, -1, 10, 3088950988, "------"},
        {222, 3, -1, 10, 1576949184, "------"},
        {192, 3, -1, 10, 872812869, "------"},
        {207, 2, 18, 10, 615336647, "------"},
        {208, 2, 18, 10, 3737480709, "------"},
        {220, 2, 19, 10, 4021621556, "------"},
        {32, 2, 5, 10, 3138205592, "------"},
        {123, 2, 5, 10, 3071163516, "------"},
        {177, 2, 5, 10, 1045143651, "------"},
        {204, 2, 11, 10, 2230192932, "------"},
        {193, 2, 11, 10, 2558635108, "------"},
        {6, 5, -1, 0, 0, "------"},
        {162, 0, -1, 0, 0, "------"},
        {163, 0, -1, 0, 0, "------"},
        {0, 4, -1, 0, 0, "------"},
        {69, 4, -1, 0, 0, "------"},
        {70, 4, -1, 0, 0, "------"},
        {54, 4, -1, 0, 0, "------"},
        {55, 4, -1, 0, 0, "------"},
        {56, 4, -1, 0, 0, "------"},
        {57, 4, -1, 0, 0, "------"},
        {58, 4, -1, 0, 0, "------"},
        {59, 4, -1, 0, 0, "------"},
        {60, 4, -1, 0, 0, "------"},
        {61, 4, -1, 0, 0, "------"},
        {62, 4, -1, 0, 0, "------"},
        {63, 4, -1, 0, 0, "------"},
        {64, 4, -1, 0, 0, "------"},
        {65, 4, -1, 0, 0, "------"},
        {66, 4, -1, 0, 0, "------"},
        {67, 4, -1, 0, 0, "------"},
        {68, 4, -1, 0, 0, "------"},
        {71, 4, -1, 0, 0, "------"},
        {72, 4, -1, 0, 0, "------"},
        {73, 4, -1, 0, 0, "------"},
        {74, 4, -1, 0, 0, "------"},
        {75, 4, -1, 0, 0, "------"},
        {76, 4, -1, 0, 0, "------"},
        {77, 4, -1, 0, 0, "------"},
        {78, 4, -1, 0, 0, "------"},
        {79, 4, -1, 0, 0, "------"},
        {80, 4, -1, 0, 0, "------"},
        {81, 4, -1, 0, 0, "------"},
        {82, 4, -1, 0, 0, "------"},
        {83, 4, -1, 0, 0, "------"},
        {84, 4, -1, 0, 0, "------"},
        {85, 4, -1, 0, 0, "------"},
        {86, 4, -1, 0, 0, "------"},
        {87, 4, -1, 0, 0, "------"},
        {88, 4, -1, 0, 0, "------"},
        {89, 4, -1, 0, 0, "------"},
        {90, 4, -1, 0, 0, "------"},
        {91, 4, -1, 0, 0, "------"},
        {92, 4, -1, 0, 0, "------"},
        {93, 4, -1, 0, 0, "------"},
        {94, 4, -1, 0, 0, "------"},
        {95, 4, -1, 0, 0, "------"},
        {96, 4, -1, 0, 0, "------"},
        {98, 4, -1, 0, 0, "------"},
        {99, 4, -1, 0, 0, "------"},
        {-1},
        {0},
        {0},
    };
    static COLLECT_ITEM g_unk00641848[36] = {
        {144, 6, -1, 0, 0, "------"}, {141, 6, -1, 0, 0, "------"}, {147, 6, -1, 0, 0, "------"}, {36, 6, -1, 0, 0, "------"},
        {145, 6, -1, 0, 0, "------"}, {139, 6, -1, 0, 0, "------"}, {143, 6, -1, 0, 0, "------"}, {146, 6, -1, 0, 0, "------"},
        {140, 6, -1, 0, 0, "------"}, {37, 6, -1, 0, 0, "------"},  {135, 6, -1, 0, 0, "------"}, {150, 6, -1, 0, 0, "------"},
        {149, 6, -1, 0, 0, "------"}, {148, 6, -1, 0, 0, "------"}, {151, 6, -1, 0, 0, "------"}, {142, 6, -1, 0, 0, "------"},
        {38, 6, -1, 0, 0, "------"},  {134, 6, -1, 0, 0, "------"}, {105, 6, -1, 0, 0, "------"}, {106, 6, -1, 0, 0, "------"},
        {107, 6, -1, 0, 0, "------"}, {108, 6, -1, 0, 0, "------"}, {109, 6, -1, 0, 0, "------"}, {110, 6, -1, 0, 0, "------"},
        {111, 6, -1, 0, 0, "------"}, {112, 6, -1, 0, 0, "------"}, {113, 6, -1, 0, 0, "------"}, {114, 6, -1, 0, 0, "------"},
        {115, 6, -1, 0, 0, "------"}, {116, 6, -1, 0, 0, "------"}, {117, 6, -1, 0, 0, "------"}, {118, 6, -1, 0, 0, "------"},
        {119, 6, -1, 0, 0, "------"}, {120, 6, -1, 0, 0, "------"}, {121, 6, -1, 0, 0, "------"}, {-1},
    };
}

static int RedirectAnim(CHARACTERANIM_CONFIG *anim, char *path) {
    int i;

    for (i = 0; g_unk00640e70[i].name; i++) {
        if (g_unk00640e70[i].action_id == anim->action_id && NuStrICmp(g_unk00640e70[i].name, anim->name) == 0) {
            NuStrCpy(path, "chars\\commonanims\\");
            NuStrCat(path, anim->name);
            anim->flags &= ~8;
            return 1;
        }
    }
    return 0;
}

extern "C" void GameLoadCharacterModels(APICHARACTERMODELLIST *list, int area_animation, int area) {
    int all;

    if (CutScenePlayer == NULL || area == 0x1c) {
        all = 1;
    } else {
        all = 0;
    }
    APIObjectRegisterAnimRedirect(RedirectAnim);
    nopakfile = g_unk0063c9b8 == 0;
    if (area_animation) {
        APILoadCharacterModels(list, area_animation, &g_unk0066a3dc, g_unk0066a3e0, all);
    } else {
        APILoadCharacterModels(list, 0, &characterbuffer_ptr, characterbuffer_end, all);
    }
}

static float DropInOutScale(GAMEOBJECT *obj) {
    float angle;

    if (obj->player.character_context == 0x24) {
        angle = obj->player.context_timer / obj->player.context_duration * 16384.0f;
    } else if (obj->player.character_context == 0x25) {
        angle = (obj->player.context_timer / obj->player.context_duration * 16384.0f) + 16384.0f;
    } else {
        return 1.0f;
    }
    return NU_SIN_LUT((int)angle);
}

static int LocatorSkip(GAMEOBJECT *obj, int locator) {
    switch (obj->id) {
        case 0x5:
        case 0xde:
            if (locator == 6 && !AnimPlaying(&obj->anim_packet, 1, 1, 0) && !AnimPlaying(&obj->anim_packet, 4, 1, 0) &&
                !AnimPlaying(&obj->anim_packet, 0xb, 1, 0) && !AnimPlaying(&obj->anim_packet, 0x41, 1, 0)) {
                return 1;
            }
            break;
        case 0x7:
        case 0x42:
            if (locator == 5 && obj->player.saved_hitpoints < 3) {
                return 1;
            }
            break;
    }
    return 0;
}

extern "C" void UpdateLocatorShadows(void) {
    GAMEOBJECT *obj = Obj;
    NUVEC position;
    float height;
    float ground;
    int animation;
    int surface;
    int count;
    int i;
    int j;

    for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
        if ((obj->flags_1fc_word & 1) && (obj->flags_1fc_word & 0x1000) && !obj->dead &&
            !(obj->character_data->model_flags & CHARACTER_MODEL_COMPLEX_SHADOW) && obj->use_model_origin &&
            obj->character_data->game_character->shadow_locators && obj->model_draw_result && obj->player.character_context != 0x3d &&
            obj->player.character_context != 0x3b && !(obj->shadow_opacity <= 0.0f)) {
            obj->shadow_joint_mask = obj->character_data->game_character->shadow_locators;
            if (obj->character_data->game_character->shadow_radius < 99.0f) {
                obj->shadow_radius = obj->character_data->game_character->shadow_radius;
            } else {
                obj->shadow_radius = obj->character_data->collision_radius;
            }
            if (obj->id == 0x3c && ((animation = CurrentAnim(&obj->anim_packet)) == 3 || animation == 5)) {
                obj->shadow_joint_mask = 0x20;
                obj->shadow_radius = obj->character_data->collision_radius;
            }
            count = 0;
            for (j = 0; j < MAX_LOCATORS && count < MAX_SHADOW_LOCATORS; j++) {
                if ((obj->shadow_joint_mask & (1 << j)) && obj->character_model->points_of_interest[j] && !LocatorSkip(obj, j)) {
                    obj->player.shadows.shadows[count].position.x = obj->player.locator_matrices[j]._30;
                    obj->player.shadows.shadows[count].position.z = obj->player.locator_matrices[j]._32;
                    if (obj->flags_1fc & 0x10) {
                        obj->player.shadows.shadows[count].position.y = obj->floor_height;
                        obj->player.shadows.shadows[count].opacity = 1.0f;
                        obj->player.shadows.shadows[count].x_rotation = 0;
                        obj->player.shadows.shadows[count].z_rotation = 0;
                    } else {
                        position = *(NUVEC *)&obj->player.locator_matrices[j]._30;
                        ground = GameShadow(obj, &position, 5.0f, -1);
                        obj->player.shadows.shadows[count].position.y = ground;
                        if (ground != NO_TERRAIN) {
                            surface = EShadowInfo();
                            height = EShadY;
                            if (height != NO_TERRAIN && surface >= 0 && surface < 11 && (TerSurface[surface + 32].flags & 1) &&
                                (ground < height || obj->player.locator_matrices[j]._31 + 0.075f < ground)) {
                                obj->player.shadows.shadows[count].position.y = NO_TERRAIN;
                            } else {
                                obj->player.shadows.shadows[count].opacity = ShadNorm.y;
                                FindAnglesZX(&ShadNorm, 0, 0);
                                obj->player.shadows.shadows[count].x_rotation = temp_zrot;
                                obj->player.shadows.shadows[count].z_rotation = temp_xrot;
                            }
                        }
                    }
                    count++;
                }
            }
            for (; count < MAX_SHADOW_LOCATORS; count++) {
                obj->player.shadows.shadows[count].position.y = NO_TERRAIN;
            }
        }
    }
}

extern "C" float BlobShadowFade(NUVEC *position, float fade_near, float fade_far, float alpha) {
    NUVEC delta;
    float dist;

    if (!(alpha <= 0.0f)) {
        NuVecSub(&delta, position, (NUVEC *)&pNuCam->mtx._30);
        dist = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
        if (fade_far * fade_far > dist) {
            if (fade_near * fade_near < dist) {
                return (1.0f - (NuFsqrt(dist) - fade_near) / (fade_far - fade_near)) * alpha;
            }
            return alpha;
        }
    }
    return 0.0f;
}

extern "C" void DrawLocatorShadows(void) {
    GAMEOBJECT *obj = Obj;
    CHARACTER_SHADOW_RESET_SLOT *shadow;

    NUVEC position;
    float opacity;
    float radius;
    int alpha;
    int count;
    int i;
    int j;

    for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
        if ((obj->flags_1fc_word & 1) && (obj->flags_1fc_word & 0x1000) && !obj->dead &&
            (!(obj->player.flags_e20 & 0x40) || obj->player.character_context == 0x24 || obj->player.character_context == 0x25) &&
            !(obj->character_data->model_flags & CHARACTER_MODEL_COMPLEX_SHADOW) && obj->shadow_opacity > 0.0f && obj->model_draw_result &&
            obj->shadow_joint_mask && !(obj->flags_ef0 & 0x800000) && obj->player.character_context != 0x3d &&
            obj->player.character_context != 0x3b) {
            if (obj->character_data->game_character->blob_shadow_alpha < 0xff) {
                alpha = obj->character_data->game_character->blob_shadow_alpha;
            } else {
                alpha = WORLD->current_level->blob_shadow_alpha;
            }
            if (alpha > 0) {
                radius = obj->shadow_radius;
                if (radius > 0.0f) {
                    opacity = alpha * obj->shadow_opacity;
                    radius = DropInOutScale(obj) * (radius * obj->origin_scale);
                    shadow = obj->player.shadows.shadows;
                    count = 0;
                    for (j = 0; j < MAX_LOCATORS && count < MAX_SHADOW_LOCATORS; j++) {
                        if ((obj->shadow_joint_mask & (1 << j)) && obj->character_model->points_of_interest[j] && !LocatorSkip(obj, j)) {
                            if (shadow->position.y != NO_TERRAIN && shadow->opacity > 0.0f &&
                                obj->player.locator_matrices[j]._31 + 0.025f >= shadow->position.y) {
                                position.x = shadow->position.x;
                                position.y = shadow->position.y + 0.005f;
                                position.z = shadow->position.z;
                                NuRndrAddShadow(&position, radius, (int)(shadow->opacity * opacity), shadow->x_rotation, 0,
                                                shadow->z_rotation);
                            }
                            count++;
                            shadow++;
                        }
                    }
                }
            }
        }
    }
}

static void MOSEISLEYCITIZEN_Set(GAMEOBJECT *obj) {
    obj->layer_mask = 0;
    obj->layer_mask |= 1 << g_unk00640fb8[RANDOM(5)];
    obj->layer_mask |= 1 << g_unk00640fc0[RANDOM(5)];
    obj->layer_mask |= 1 << g_unk00640fc8[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fcc[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fd0[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fd4[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fd8[RANDOM(3)];
}

static void CANTINAALIEN_Set(GAMEOBJECT *obj) {
    obj->layer_mask = 0;
    obj->layer_mask |= 1 << g_unk00640fdc[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fe0[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fe4[RANDOM(3)];
}

static void CLOUDCITYCITIZEN_Set(GAMEOBJECT *obj) {
    obj->layer_mask = 0;
    obj->layer_mask |= 1 << g_unk00640fe8[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fec[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640ff0[RANDOM(3)];
    obj->flags_ef4_bit_8 = obj->layer_mask >> 7;
}

extern "C" NUVEC *PlayerStartPos(GAMEOBJECT *obj) {
    NUVEC *position;
    int i;

    if (obj->player_index >= 0 && obj->player_index < MAX_PLAYERS) {
        i = obj->player_index;
    } else {
        i = obj->object_id;
    }
    if (obj->player_index != -1) {
        obj->flags_ef4 |= 8;
    }
    i %= MAX_PLAYERS;
    position = g_unk037079a0[i];
    if (!position) {
        position = g_unk037079a0[0];
    }
    return position;
}

extern "C" int PlayerStartYRot(GAMEOBJECT *obj) {
    int i;

    if (WORLD->player_starts) {
        if (obj->player_index >= 0 && obj->player_index < MAX_PLAYERS) {
            i = obj->player_index;
        } else {
            i = obj->object_id;
        }
        obj->pitch_angle = 0;
        obj->movement_angle = obj->facing_angle = obj->movement_facing_angle = g_unk03707530[i];
        obj->roll_angle = 0;
        return 1;
    }
    return 0;
}

extern "C" void ClearPlayerContext(GAMEOBJECT *obj, int release_takeover) {
    ReleaseSpecialAttack(obj);
    ReleaseForce(obj, 0);
    ReleaseEat(obj);
    ReleaseBuildIt(obj, 0);
    ReleasePush(obj);
    if (release_takeover) {
        ReleaseTakeOver(obj);
    }
    obj->player.tag_flags &= ~6;
}

extern "C" void ResetPlayerContexts(PLAYERPACKET *packet) {
    packet->unknown_5b8[2] = 0.0f;
    packet->tag_player_index = -1;
    packet->unknown_5fc = 0.0f;
    if (packet->flags_e20 & 0x80000) {
        packet->weapon_scale = 1.0f;
    } else {
        packet->weapon_scale = 0.0f;
    }
    packet->weapon_draw_state = 0;
    packet->weapon_scale_rate = 5.0f;
    packet->shield_scale = 0.0f;
    packet->communicate_blend = 0.0f;
    packet->character_context = CHARACTER_CONTEXT_NONE;
    packet->jump_sequence = 0;
    packet->jump_reentry_timer = 0.0f;
    packet->action_movement_state = 0;
    packet->gizforce_target = NULL;
    packet->pad->runtime_flags &= ~4;
    packet->pad->runtime_flags &= ~0x10;
    packet->flags_e20 &= ~0x800;
    packet->force_action_target = 0;
    packet->spawn_state = 0;
    packet->combo_style = qrand() / 0x8000;
    packet->queued_context_animation = 0;
    packet->quick_shoot_timer = 0.0f;
    packet->torpedo_fire_cooldown = 0.0f;
    packet->combo_stage = 0;
    packet->jump_variant_state = 0;
    packet->shield_timer = 0.0f;
    packet->engine_level = 0.0f;
    packet->fall_animation_timer = 0.0f;
    packet->rider = NULL;
    packet->platform_push_timer = 0.0f;
    packet->block_cooldown = 0.0f;
    packet->previous_block_animation = -1;
    packet->held_movement_animation = -1;
    packet->released_movement_animation = -1;
}

extern "C" void ResetPlayerPacket(PLAYERPACKET *packet, CHARACTERDATA *character) {
    int i;

    packet->movement_lean_angle = 0;
    packet->secondary_lean_angle = 0;
    packet->tertiary_lean_angle = 0;
    packet->ground_contact_grace_timer = 0.0f;
    packet->delayed_turn_timer = 0.0f;
    ResetPlayerContexts(packet);
    packet->pad->buttons_held = 0;
    packet->pad->buttons_pressed = 0;
    packet->pad->left_held = 0;
    packet->pad->left_pressed = 0;
    packet->pad->left_previous = 0;
    packet->pad->right_held = 0;
    packet->pad->right_pressed = 0;
    packet->pad->right_previous = 0;
    packet->pad->rumble.intensity = 0.0f;
    packet->pad->rumble.amount = 0.0f;
    packet->pad->rumble.decay_duration = 0.0f;
    packet->pad->rumble.duration = 0.0f;
    packet->pad->runtime_flags &= ~2;
    packet->pad->runtime_flags &= ~4;
    packet->pad->runtime_flags &= ~0x10;
    packet->force_action_target = 0;
    packet->flags_e20 &= ~0x800;
    packet->pad->operator_data = NULL;
    for (i = 0; i < MAX_SHADOW_LOCATORS; i++) {
        packet->shadows.shadows[i].position.y = NO_TERRAIN;
    }
    for (i = 0; i < 4; i++) {
        packet->sabre_streaks[i][0] = NULL;
        packet->sabre_streaks[i][1] = NULL;
    }
    packet->unknown_68f = 0xff;
    packet->force_in_reach = NULL;
    packet->throw_highlight = NULL;
    packet->terrain_origin_floor_offset = 0.0f;
    packet->fall_recovery_timer = 0.0f;
    ResetForceGlow(packet);
    packet->nearby_floor_distance = NO_TERRAIN;
    packet->flags_e20 &= ~1;
    packet->pre_terrain_speed = 0.0f;
    packet->use_cooldown = 0.0f;
    packet->previous_block_animation = -1;
    packet->alternate_animation = qrand() < 0x8000 ? 0x26 : 0x51;
    packet->thrust_effect_scale = 0.0f;
    for (i = 0; i < 4; i++) {
        packet->effect_noise[i] = qrand() >> 8;
    }
    packet->flags_e24 &= ~0x280;
    packet->collision_target = NULL;
    packet->takeover_timer = 0.0f;
    packet->arrow_blend = 0.0f;
    packet->boundary_turn_timer = 0.0f;
    if (packet->torpedo) {
        packet->torpedo->pickup_timer = 0.8f;
    }
    packet->tag_flags &= ~6;
    packet->blade_index = -1;
}

extern "C" float FindReflectionNoPlatforms(NUVEC *position) {
    float height;
    int surface;

    NewTerrPlatformsOff();
    height = GameShadow(NULL, position, 5.0f, -1);
    if (height != NO_TERRAIN) {
        surface = ShadowInfo();
        if (surface >= 0 && surface < 32 && (TerSurface[surface].flags & TERSURFACE_REFLECTIVE)) {
            return height;
        }
    }
    return NO_TERRAIN;
}

extern "C" void InitPlayerShadow(GAMEOBJECT *obj) {
    float height;

    height = GameShadow(obj, &obj->position, 5.0f, -1);
    obj->floor_height = height;
    if (height != NO_TERRAIN) {
        GetSurfaceInfo(obj, 1, height);
        if (TerSurface[obj->floor_surface].flags & 8) {
            obj->player.surface_flag8_scale = 1.0f;
        } else {
            obj->player.surface_flag8_scale = 0.0f;
        }
        FindAnglesZX(&obj->surface_normal, 0, 0);
        obj->shadow_pitch = obj->surface_pitch = temp_zrot;
        obj->shadow_roll = obj->surface_roll = temp_xrot;
    } else {
        GetSurfaceInfo(obj, 0, height);
        obj->player.surface_flag8_scale = 0.0f;
        obj->floor_surface = 0;
        obj->player.raw_surface = 0;
        obj->surface_normal = v010;
    }
    obj->in_water = UnderWater(obj);
    obj->water_intersects = IntersectWater(obj);
    obj->water_height = NO_TERRAIN;
    obj->ground_layer = -1;
    obj->roof_height = NO_TERRAIN;
    obj->roof_surface_id = -1;
    GetSurfaceInfo(obj, 1, obj->floor_height);
    if (!(obj->character_data->game_character->flags & CHARACTER_GAME_GHOST) && obj->reflection_height == NO_TERRAIN &&
        obj->terrain_platform_id != -1) {
        height = FindReflectionNoPlatforms(&obj->position);
        if (height != NO_TERRAIN) {
            obj->reflection_height = height;
            obj->reflection_enabled = 2;
        }
    }
}

extern "C" int SetPlayerOnSurface(GAMEOBJECT *obj, int mode) {
    int moved = 0;

    if (obj->floor_height != NO_TERRAIN) {
        if (obj->id == 0x5 || obj->id == 0xde) {
            obj->position.y -= obj->character_bottom * obj->origin_scale;
            obj->collision_position.y -= obj->character_bottom * obj->origin_scale;
        }
        if (mode == 2) {
            obj->collision_position.y = obj->initial_position.y = obj->position.y =
                obj->collision_min.y - obj->character_bottom * obj->origin_scale + 0.1f;
        }
        if (mode == 0 || !(obj->character_bottom * obj->origin_scale + obj->position.y > obj->floor_height + 0.1f)) {
            obj->collision_position.y = obj->initial_position.y = obj->position.y =
                obj->floor_height - obj->character_bottom * obj->origin_scale + 0.1f;
            moved = 1;
        }
        obj->velocity.y = -1.0f;
    }
    return moved;
}

extern "C" int CanPullLevers(int id) {
    if (id == 0x37 || id == 0x3b) {
        return 0;
    }
    if (CDataList[id].model_flags & (CHARACTER_MODEL_JEDI | CHARACTER_MODEL_BLASTER | CHARACTER_MODEL_TELEPORT)) {
        if (id == 0xc0 || id == 0xdc) {
            return 0;
        }
    } else if (id != 0x61 && id != 0xb4 && id != 0xbd && id != 0xbb && id != 0x44 && id != 0x58 && id != 0x59) {
        return 0;
    }
    return 1;
}

extern "C" void AutoSetAICapabilities(GAMEOBJECT *obj) {
    obj->ai_packet.capabilities = obj->character_data->ai_path_capabilities | 0x20000040;
    if (obj->flags_1f8 & 1) {
        obj->ai_packet.capabilities |= 0x100;
    } else if (!(obj->flags_1f8 & 4)) {
        obj->ai_packet.capabilities |= 0x80;
    }
    if (!(obj->character_data->model_flags & CHARACTER_MODEL_CANNOT_BIG_JUMP) &&
        (obj->character_data->model_flags & CHARACTER_MODEL_JEDI)) {
        obj->ai_packet.capabilities |= 0x1000;
    }
    if (obj->character_data->model_flags & CHARACTER_MODEL_JEDI) {
        obj->ai_packet.capabilities |= 3;
    }
    if (obj->character_data->model_flags & CHARACTER_MODEL_TELEPORT) {
        obj->ai_packet.capabilities |= 0x10;
    }
    if (obj->character_data->model_flags & CHARACTER_MODEL_ASTROMECH) {
        obj->ai_packet.capabilities |= 4;
    }
    if (obj->character_data->model_flags & CHARACTER_MODEL_ZIPUP) {
        obj->ai_packet.capabilities |= 8;
    }
    if (obj->character_data->model_flags & CHARACTER_MODEL_BLASTER) {
        obj->ai_packet.capabilities |= 1;
    }
    if (obj->character_data->model_flags & CHARACTER_MODEL_VEHICLE) {
        obj->ai_packet.capabilities |= 0x10000;
    }
    if ((obj->character_data->model_flags & (CHARACTER_MODEL_JEDI | CHARACTER_MODEL_BLASTER)) ||
        (obj->character_data->game_character->flags & CHARACTER_GAME_CAN_TAKE_OVER)) {
        obj->ai_packet.capabilities |= 0x8000;
    }
    if (obj->player_index != -1) {
        obj->ai_packet.capabilities |= 0x20000;
    }
}

extern "C" void ResetPlayerAI(GAMEOBJECT *obj) {
    obj->ai_packet.icnx_from = NULL;
    obj->ai_packet.icnx_to = NULL;
    obj->ai_packet.anim_override[0] = -1;
    obj->ai_packet.anim_override[1] = -1;
    obj->ai_packet.jumptonode = NULL;
    obj->helper_type = 0;
    obj->helper_wait = 0;
    obj->special_move_timer = 0.0f;
    obj->flags_ef0 &= ~0x40000;
    obj->ai_packet.flags &= ~0x260;
    obj->ai_packet.stuck_cnx_flags = 0;
    obj->route_frame_state = 0;
    if (obj->id == 0x9c) {
        obj->flags_1fc_word |= 0x20000;
    }
    memset(&obj->ai_packet.pathinfo, 0, sizeof(obj->ai_packet.pathinfo));
    obj->ai_packet.insidenodeix = -1;
    obj->ai_packet.current_route = 0xff;
    obj->ai_packet.next_route = 0;
    AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)obj, &obj->ai_packet, 0xff, 1);
}

extern "C" void DeactivateGameObject(GAMEOBJECT *obj) {
    if (obj) {
        if (obj->player.rider) {
            if (obj->flags_1f8 & 0x4000) {
                ReleaseTakeOver(obj);
            } else {
                KillGameObject(obj->player.rider, 4);
            }
        }
        obj->flags_1fc_word &= ~0x1000;
        if (obj->ai_packet.creatdataix != 0xff && AIScriptSetBaseScriptStateByName(&obj->ai_packet.processor, "InActive")) {
            obj->ai_packet.state = 0;
            WORLD->ai_sys->creatures[obj->ai_packet.creatdataix].activate_type = 2;
        } else {
            obj->ai_packet.state = 4;
        }
    }
}

extern "C" void DeactivateCharacter(char *name) {
    GAMEOBJECT *obj;

    if (name) {
        obj = GetNamedGameObject(WORLD->ai_sys, name);
        if (obj && !MissionMode && (!FreePlay || (obj->flags_1f8 & 0x400))) {
            DeactivateGameObject(obj);
        }
    }
}

extern "C" void SetGameObjectCharacterData(GAMEOBJECT *obj) {
    obj->origin_scale = obj->character_data->model_scale;
    obj->collision_radius_unscaled = obj->character_data->collision_radius;
    obj->character_bottom = obj->character_data->bottom;
    obj->character_top = obj->character_data->top;
    ScaleGameObject(obj);
}

extern "C" void SetTransparentFlag(GAMEOBJECT *obj) {
    if (obj->character_data->game_character->flags & CHARACTER_GAME_GHOST) {
        obj->flags_1f8 |= 0x20000;
    } else {
        obj->flags_1f8 &= ~0x20000;
    }
}

extern "C" void SetHitPoints(GAMEOBJECT *obj, int hitpoints) {
    obj->current_hp = hitpoints;
    if (obj->current_hp > obj->max_hitpoints) {
        obj->current_hp = obj->max_hitpoints;
    }
}

extern "C" int MakePlayerList(int nplayers) {
    GAMEOBJECT *obj;
    int count = 0;
    int i;

    for (i = 0; i < nplayers; i++) {
        obj = Player[i];
        if (obj) {
            if (g_unk00661b84 == 1) {
                FreePlayPlayers[count] = FreePlayCharacters[i].model_id;
            } else if (g_unk00661b84 != 2) {
                FreePlayPlayers[count] = obj->id;
            }
            PlayerActive[count] = obj->player_controlled;
            if (obj->player.character_context != 6 && obj->player.weapon_draw_state != 2 &&
                ((obj->player.flags_e20 & 0x80000) || obj->player.weapon_draw_state != 0)) {
                g_unk03713520[count] = 1;
            } else {
                g_unk03713520[count] = 0;
            }
            if (obj->player.coin_packet) {
                g_unk03713500[count] = obj->player.coin_packet->coins;
            } else {
                g_unk03713500[count] = 0;
            }
            g_unk037134e8[count] = obj->player.jump_variant_state == 1;
            if (obj->dead) {
                g_unk03713108[count] = obj->max_hitpoints;
                g_unk03713540[count] = 4;
            } else {
                g_unk03713108[count] = obj->current_hp;
                g_unk03713540[count] = obj->player.saved_hitpoints;
            }
            g_unk037135b0[count] = obj->helmet;
            if (obj->player.torpedo) {
                g_unk036f6050[count] = obj->player.torpedo->count;
            } else {
                g_unk036f6050[count] = 0;
            }
            count++;
        }
    }
    g_unk00661b84 = 0;
    for (i = count; i < MAX_PLAYERS; i++) {
        FreePlayPlayers[i] = -1;
    }
    return count;
}

extern "C" void PortalCreature(GAMEOBJECT *obj, int on, int flag, i16 room) {
    if (on) {
        obj->in_portal_flag = flag;
        obj->in_portal = 1;
        if (room == -1) {
            obj->portal_room = WORLD->current_gscn ? NuPortalWhichRoom(WORLD->current_gscn, &obj->collision_position) : -1;
        } else {
            obj->portal_room = room;
        }
    } else {
        obj->in_portal = 0;
    }
}

extern "C" void ClearAICreatures(void) {
    GAMEOBJECT *obj = Obj;
    int i;

    for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
        if ((obj->flags_1fc & 1) && (obj->flags_1f8 & 0x400)) {
            RemoveGameObject(obj);
        }
    }
}

extern "C" void SnapCreaturePos(GAMEOBJECT *obj, NUVEC *position, int yrot, AIPATHINFO *pathinfo, int on_surface) {
    obj->position = *position;
    obj->movement_facing_angle = obj->facing_angle = obj->movement_angle = yrot;
    obj->initial_position = obj->position;
    obj->collision_position = obj->position;
    plr_lastpos = obj->collision_position;
    obj->start_position = obj->collision_position;
    obj->respawn_position = obj->position;
    obj->last_safe_position = obj->position;
    obj->ai_update_position = obj->position;
    obj->velocity = v000;
    InitPlayerShadow(obj);
    // Exact, but this spelling is a guess: SetPlayerOnSurface(obj, 0), which the original has inline here.
    if (on_surface && obj->floor_height != NO_TERRAIN) {
        if (obj->id == 0x5 || obj->id == 0xde) {
            obj->position.y -= obj->character_bottom * obj->origin_scale;
            obj->collision_position.y -= obj->character_bottom * obj->origin_scale;
        }
        obj->collision_position.y = obj->initial_position.y = obj->position.y =
            obj->floor_height - obj->character_bottom * obj->origin_scale + 0.1f;
        obj->velocity.y = -1.0f;
    }
    if (pathinfo) {
        obj->ai_packet.pathinfo = *pathinfo;
    } else {
        AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)obj, &obj->ai_packet, 0xff, 1);
    }
}

extern "C" void StoreProgressAICharacter(void) {
    GAMEOBJECT *obj;
    int i;

    if (WORLD->level_progress) {
        obj = Obj;
        WORLD->level_progress->disabled_ai_objects = 0;
        for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
            if ((obj->flags_1fc & 1) && (obj->flags_1f8 & 0x400) && obj->ai_packet.state == 4) {
                WORLD->level_progress->disabled_ai_objects |= (u64)1 << i;
            }
        }
    }
}

extern "C" void AICreatureResumeScript(GAMEOBJECT *obj) {
    if (obj->ai_packet.processor.base_aiscript) {
        AIScriptProcessorInit(WORLD->ai_sys, &obj->ai_packet, &obj->ai_packet.processor, NULL, NULL, NULL, 0,
                              obj->ai_packet.processor.base_aiscript, obj->ai_packet.processor.base_aiscript->base);
        obj->ai_packet.processor.nactive_refscripts = 0;
    }
}

#define IDLE_ANIMATION(obj)                                                                                                                \
    ((obj)->character_data->game_character->variant == CHARVARIANT_WEIRDO &&                                                               \
             ((obj)->character_data->model_flags & CHARACTER_MODEL_BLASTER)                                                                \
         ? 0x7d                                                                                                                            \
         : 0x19)

extern "C" int GetDefaultIdle(GAMEOBJECT *obj) {
    int gun_idle = IDLE_ANIMATION(obj);
    void **animations = obj->character_model->action_animations;

    if (animations[1] && !animations[gun_idle]) {
        return 1;
    }
    if (animations[gun_idle] && !animations[1]) {
        return gun_idle;
    }
    if (((obj->player.flags_e20 & 0x80000) || obj->player.weapon_draw_state == 1) && animations[gun_idle]) {
        return gun_idle;
    }
    return 1;
}

/* A pseudo random number from 0 to 1. */
static __inline float RandomFloat(void) {
    return qrand() * (1.0f / 65535.0f);
}

extern "C" void ResetCharacterIdle(GAMEOBJECT *obj, int reset, int animation) {
    CHARACTERANIM_CONFIG *config;
    int repetitions;
    int maximum;

    obj->anim_packet.idle_animation = animation;
    obj->anim_packet.idle_animation_time = 0.0f;
    if (obj->character_model->action_animations[obj->anim_packet.idle_animation] &&
        (repetitions = (config = obj->character_model->animations[obj->anim_packet.idle_animation])->minimum_repetitions) > 0) {
        maximum = config->maximum_repetitions;
        if (maximum > repetitions) {
            repetitions += RANDOM(maximum - repetitions);
        }
        obj->anim_packet.idle_animation_limit =
            AnimDuration(obj->id, obj->anim_packet.idle_animation, 0.0f, 0.0f, 0) * repetitions - animduration_blendouttime;
    } else {
        obj->anim_packet.idle_animation_limit = 7.0f * (qrand() * (1.0f / 65535.0f)) + 8.0f;
    }
    if (reset > 0) {
        obj->anim_packet.idle_total_time = 0.0f;
        if (reset > 1) {
            obj->anim_packet.previous_idle_animation = -1;
        }
    }
}

static void NewCharacterIdle(GAMEOBJECT *obj, int idle) {
    CHARACTERANIM_CONFIG *config;
    int animations[MAX_CHARACTER_ANIMS];
    int minimum;
    int maximum;
    int gun_idle = IDLE_ANIMATION(obj);
    int count = 0;
    int repetitions;
    int i;

    for (i = 0; i < MAX_CHARACTER_ANIMS; i++) {
        if (obj->character_model->action_animations[i] && (obj->character_model->animations[i]->flags & CHARANIM_IDLE)) {
            if (idle == gun_idle) {
                if (obj->character_model->animations[i]->flags & CHARANIM_GUN_ON) {
                    animations[count++] = i;
                }
            } else if (!(obj->character_model->animations[i]->flags & CHARANIM_GUN_ON)) {
                animations[count++] = i;
            }
        }
    }
    if (count > 0) {
        do {
            obj->anim_packet.idle_animation = animations[count > 1 ? RANDOM(count) : 0];
        } while (count > 1 && obj->anim_packet.idle_animation == obj->anim_packet.previous_idle_animation);
        repetitions = 1;
        config = obj->character_model->animations[obj->anim_packet.idle_animation];
        minimum = config->minimum_repetitions;
        if (minimum > 0) {
            repetitions = minimum;
            maximum = config->maximum_repetitions;
            if (maximum > 0 && maximum > minimum) {
                repetitions += RANDOM(maximum - minimum);
            }
        }
        obj->anim_packet.previous_idle_animation = obj->anim_packet.idle_animation;
        if (repetitions > 1 && !(obj->character_model->animations[obj->anim_packet.idle_animation]->flags & CHARANIM_CYCLE)) {
            repetitions = 1;
        }
        obj->anim_packet.idle_animation_time = 0.0f;
        obj->anim_packet.idle_animation_limit =
            AnimDuration(obj->id, obj->anim_packet.idle_animation, 0.0f, 0.0f, 0) * repetitions - animduration_blendouttime;
    } else {
        ResetCharacterIdle(obj, 0, idle);
    }
}

extern "C" void UpdateCharacterIdle(GAMEOBJECT *obj) {
    int gun_idle;
    int idle;

    if (obj->character_model) {
        gun_idle = IDLE_ANIMATION(obj);
        idle = -1;
        if (obj->anim_packet.requested_animation != 1 && obj->anim_packet.requested_animation != gun_idle) {
            idle = GetDefaultIdle(obj);
        } else if (obj->anim_packet.requested_animation == 1 && obj->anim_packet.previous_animation == gun_idle) {
            idle = 1;
        } else if (obj->anim_packet.requested_animation == gun_idle && obj->anim_packet.previous_animation == 1) {
            idle = gun_idle;
        }
        if (idle != -1) {
            ResetCharacterIdle(obj, 1, idle);
        } else if (obj->anim_packet.requested_animation == 1) {
            obj->anim_packet.idle_total_time += FRAMETIME;
            obj->anim_packet.idle_animation_time += FRAMETIME;
            if (obj->anim_packet.idle_animation_time >= obj->anim_packet.idle_animation_limit) {
                if (obj->anim_packet.idle_animation == 1) {
                    NewCharacterIdle(obj, 1);
                } else {
                    ResetCharacterIdle(obj, 1, 1);
                }
            }
            obj->anim_packet.requested_animation = obj->anim_packet.idle_animation;
        } else if (obj->anim_packet.requested_animation == gun_idle) {
            obj->anim_packet.idle_total_time += FRAMETIME;
            obj->anim_packet.idle_animation_time += FRAMETIME;
            if (obj->anim_packet.idle_animation_time >= obj->anim_packet.idle_animation_limit) {
                if (obj->anim_packet.idle_animation == gun_idle) {
                    NewCharacterIdle(obj, gun_idle);
                } else {
                    ResetCharacterIdle(obj, 1, gun_idle);
                }
            }
            obj->anim_packet.requested_animation = obj->anim_packet.idle_animation;
        } else {
            ResetCharacterIdle(obj, 1, GetDefaultIdle(obj));
        }
    }
}

extern "C" void ResetRumble(RUMBLE_PACKET_RESOURCE *rumble) {
    rumble->duration = 0.0f;
    rumble->amount = 0.0f;
    rumble->active = 0;
}

extern "C" void UpdateRumble(RUMBLE_PACKET_RESOURCE *rumble) {
    if (rumble->duration > 0.0f) {
        rumble->duration -= FRAMETIME;
    }
    if (rumble->amount > 0.0f) {
        rumble->amount -= FRAMETIME;
    }
    if (rumble->active > 0) {
        rumble->active--;
    }
}

extern "C" void NewRumble(void *pad, float strength) {
    if (pad) {
        NuSound3AddRumble(pad, 0.0f, (int)(strength * 255.0f), 0.0f, strength);
    }
}

extern "C" void NewBuzz(void *pad, float duration) {
    if (pad != NULL) {
        NuSound3AddRumble(pad, duration, 0, 0.0f, 0.0f);
    }
}

extern "C" void NewBuzzFrames(void *pad, int frames) {
    if (pad != NULL) {
        NuSound3AddRumble(pad, (float)frames / DEFAULTFPS, 0, 0.0f, 0.0f);
    }
}

extern "C" void PlayerRumble(GAMEOBJECT *obj) {
    UpdateRumble(&obj->player.pad->rumble);
}

extern "C" void NewRumbleAllPlayers(float strength, float duration, int frames) {
    int i;

    if (frames > 0) {
        if (frames / DEFAULTFPS > duration) {
            duration = frames / DEFAULTFPS;
        }
    }
    for (i = 0; i < MAX_PLAYERS; i++) {
        if (Player[i] && (Player[i]->flags_1fc & 0x80) && Player[i]->player.pad->bound_pad) {
            NuSound3AddRumble(Player[i]->player.pad->bound_pad, duration, (int)(strength * 255.0f), 0.0f, strength);
        }
    }
}

extern "C" void SetPlayer(void) {
    if (Player[0] && (Player[0]->flags_1fc & 0x80)) {
        player = Player[0];
        if (Player[1] && (Player[1]->flags_1fc & 0x80)) {
            player2 = Player[1];
        } else {
            player2 = NULL;
        }
    } else if (Player[1] && (Player[1]->flags_1fc & 0x80)) {
        player = Player[1];
        player2 = NULL;
    } else {
        player = NULL;
    }
}

extern "C" void DeflectPlayer(NUVEC *normal, NUVEC *velocity, NUVEC *result, int mode) {
    float dot;

    dot = (-velocity->x * normal->x) + (-velocity->y * normal->y) + (-velocity->z * normal->z);
    if (mode == 2) {
        dot += FRAMETIME * 0.015f;
    } else if (mode == 1) {
        dot -= FRAMETIME * 0.006f;
    }
    result->x = normal->x * dot + velocity->x;
    result->y = normal->y * dot + velocity->y;
    result->z = normal->z * dot + velocity->z;
}

/* Takes out of a velocity what goes against a surface. */

/* Pushes a player back who leaves the part of the level that the camera shows. */
extern "C" void KeepOnScreen(GAMEOBJECT *obj) {
    float keep_time = obj->player.keep_time;
    float speed;
    NUVEC movement;
    int constrained;
    int i;

    obj->player.keep_time = 0.0f;
    if (newgamecam || !(obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) || obj->dead || obj->player.character_context == 0x2c ||
        !(obj->flags_ef0 & 0x8000) || obj->player.character_context == 0xf || obj->player.character_context == 0x11 ||
        obj->player.character_context == CHARACTER_CONTEXT_BIG_JUMP || MiniCutCam || GetMenuID() != -1) {
        return;
    }
    if (!VehicleArea) {
        if (obj == Player[0] && Player[1] != NULL &&
            (!(Player[1]->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) || Player[1]->player.character_context == 0x2c)) {
            return;
        }
        if (obj == Player[1] && Player[0] != NULL &&
            (!(Player[0]->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) || Player[0]->player.character_context == 0x2c)) {
            return;
        }
    }
    speed = VehicleArea ? obj->character_data->game_character->walk_speed : obj->character_data->game_character->run_speed;
    constrained = 0;
    movement = obj->velocity;
    if (OnOrInsidePlane(&obj->collision_position, &g_unk03735c40[0].point, &g_unk03735c40[0].normal, NULL, 0.0f, NULL)) {
        NUVEC *direction = &movement;

        DeflectPlayer(&g_unk03735c40[0].normal, direction, direction, 0);
        direction->x += g_unk03735c40[0].normal.x * speed;
        direction->z += g_unk03735c40[0].normal.z * speed;
        constrained = 1;
    }
    if (OnOrInsidePlane(&obj->collision_position, &g_unk03735c40[2].point, &g_unk03735c40[2].normal, NULL, -obj->bounds_radius, NULL)) {
        float z;

        DeflectPlayer(&g_unk03735c40[2].normal, &obj->velocity, &movement, 0);
        z = movement.z + g_unk03735c40[2].normal.z * speed;
        movement.x += (g_unk03735c40[2].normal.x * speed);
        movement.z = z;
        constrained = 1;
    } else if (OnOrInsidePlane(&obj->collision_position, &g_unk03735c40[1].point, &g_unk03735c40[1].normal, NULL, -obj->bounds_radius,
                               NULL)) {
        DeflectPlayer(&g_unk03735c40[1].normal, &obj->velocity, &movement, 0);
        movement.x += (g_unk03735c40[1].normal.x * speed);
        movement.z += g_unk03735c40[1].normal.z * speed;
        constrained = 1;
    }
    if (OnOrInsidePlane(&obj->collision_position, &g_unk03735c40[4].point, &g_unk03735c40[4].normal, NULL, -obj->bounds_half_height,
                        NULL)) {
        i = GameCam->dir.y <= 0.0f || WORLD->level_idx == 0x93 ? 0 : 5;
    } else if (OnOrInsidePlane(&obj->collision_position, &g_unk03735c40[3].point, &g_unk03735c40[3].normal, NULL, -obj->bounds_half_height,
                               NULL)) {
        i = GameCam->dir.y <= 0.0f ? 5 : 0;
    } else {
        i = -1;
    }
    if (i != -1) {
        DeflectPlayer(&g_unk03735c40[i].normal, &obj->velocity, &movement, 0);
        movement.x += g_unk03735c40[i].normal.x * speed;
        movement.z += g_unk03735c40[i].normal.z * speed;
        constrained = 1;
    }
    if (constrained) {
        obj->movement_direction_x = movement.x;
        obj->movement_direction_z = movement.z;
        obj->player.keep_time = keep_time + FRAMETIME;
        CancelSpecialAttack(obj);
    } else {
        obj->player.keep_time = 0.0f;
    }
}

extern "C" void MovePlayerSpline(GAMEOBJECT *obj) {
    GAMEPAD *pad = obj->player.pad;
    NUVEC offset;
    NUVEC position;
    u16 yaw;
    u16 pitch;
    float distance;
    float hover;
    float speed;
    int lean;

    obj->start_position = obj->position;
    obj->initial_position = obj->collision_position;
    obj->previous_ground_flags = obj->ground_flags;
    obj->previous_floor_height = obj->floor_height;
    pad->previous_input_magnitude = pad->input_magnitude;
    pad->previous_input_angle = pad->input_angle;
    obj->previous_movement_angle = obj->movement_angle;
    obj->flags_ef0 &= ~0x800;
    if (obj->model_draw_result) {
        obj->offscreen_time = 0.0f;
    } else {
        obj->offscreen_time += FRAMETIME;
    }
    if (obj->player.character_context == 0x2c) {
        obj->player.turn_braking += FRAMETIME;
    }
    speed = obj->run_speed_override != 1000000000.0f ? obj->run_speed_override : obj->character_data->game_character->run_speed;
    distance = speed * FRAMETIME;
    MoveSplinePosition(&obj->movement_spline_position, distance);
    PointAlongSpline(obj->movement_spline_position.spline, obj->movement_spline_position.along, &position, &yaw, &pitch,
                     obj->movement_spline_position.looping);
    if (distance < 0.0f) {
        yaw += 0x8000;
        pitch = -pitch;
    }
    obj->movement_facing_angle = yaw;
    obj->movement_angle = obj->facing_angle = SeekRot(obj->facing_angle, yaw, g_unk00641014);
    obj->pitch_angle = SeekRot(obj->pitch_angle, -pitch, g_unk00641014);
    obj->movement_spline_lateral_speed = SeekValF(obj->movement_spline_lateral_speed, -obj->movement_spline_offset.x, g_unk00641018);
    obj->movement_spline_offset.x += obj->movement_spline_lateral_speed * FRAMETIME;
    if (obj->movement_spline_offset.x != 0.0f || obj->movement_spline_offset.y != 0.0f || obj->movement_spline_offset.z != 0.0f) {
        NuVecRotateX(&offset, &obj->movement_spline_offset, obj->pitch_angle);
        NuVecRotateY(&offset, &offset, obj->movement_angle);
        NuVecAdd(&position, &position, &offset);
    }
    if (obj->spline_follow_terrain) {
        hover = GetVehicleHoverHeight(obj, 0);
        obj->floor_height = GameShadow(obj, &position, 5.0f, 0x1f);
        hover += obj->floor_height;
        position.y = SeekValF(obj->position.y, hover, 5.0f);
    }
    if (obj->player.delayed_turn_timer > 0.0f && obj->player.character_context != 0x2b && obj->player.character_context != 0x37 &&
        obj->player.character_context != 0x3c) {
        obj->player.delayed_turn_timer -= FRAMETIME;
    }
    if (WORLD->level_idx == 0x8c) {
        position.y += VehicleTurnOrLoopOffset(obj);
    }
    SeekVec(&obj->position, &obj->position, &position, g_unk00641010);
    NuVecSub(&obj->velocity, &obj->position, &obj->start_position);
    NuVecScale(&obj->velocity, &obj->velocity, 1.0f / FRAMETIME);
    obj->movement_mode = 0;
    if (obj->character_data->game_character->flags & 1) {
        if (obj->player.character_context != 0x2b && obj->player.character_context != 0x37 && obj->player.character_context != 0x3c) {
            lean = (int)(RotDiff(obj->previous_movement_angle, obj->movement_angle) / FRAMETIME) +
                   (int)(g_unk0064101c * obj->movement_spline_lateral_speed);
        } else {
            lean = 0;
        }
        if (lean < -0x10000) {
            lean = -0x10000;
        } else if (lean > 0x10000) {
            lean = 0x10000;
        }
        lean /= 4;
        if (lean < -0x2000) {
            lean = -0x2000;
        } else if (lean > 0x2000) {
            lean = 0x2000;
        }
        obj->player.movement_lean_angle = SeekRot(obj->player.movement_lean_angle, lean, 8.0f);
    }
    APIObjectVelocities(obj);
    GameObjectOrigin(obj);
}

extern "C" void MovePlayer(GAMEOBJECT *obj) {
    GAMEPAD *pad = obj->player.pad;
    NUPAD *bound_pad = pad->bound_pad;
    int analogue_x;
    int analogue_y;
    int menu;
    int index;
    float x;
    float z;
    float magnitude;
    float run_speed;
    float walk_speed;
    NUVEC input;
    NUVEC axis;
    NUVEC delta;
    int angle;

    obj->player.flags_e20 &= ~0x40000000;
    if (bound_pad != NULL) {
        analogue_x = bound_pad->l_alg_x;
        analogue_y = bound_pad->l_alg_y;
    } else {
        analogue_x = analogue_y = 0;
    }
    obj->start_position = obj->position;
    obj->initial_position = obj->collision_position;
    obj->previous_ground_flags = obj->ground_flags;
    obj->previous_floor_height = obj->floor_height;
    pad->previous_input_magnitude = pad->input_magnitude;
    pad->previous_input_angle = pad->input_angle;
    obj->previous_movement_angle = obj->movement_angle;
    obj->flags_ef0 &= ~0x800;
    if (obj->model_draw_result != 0) {
        obj->offscreen_time = 0.0f;
    } else {
        obj->offscreen_time += FRAMETIME;
    }
    if (obj->player.character_context == CONTEXT_DOOMED) {
        obj->player.turn_braking += FRAMETIME;
    }
    if (obj->dead) {
        return;
    }
    pad->runtime_flags &= ~8;
    pad->waggle_magnitude = 0.0f;
    obj->flags_ef0 &= ~0x80;
    obj->excluded_platform_id = -1;
    menu = GetMenuID();
    if ((obj->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE) && !(obj->flags_1fc_word & 0x100)) {
        if (Fade > -0.1f || newgamecam != 0 || (WORLD->area_index == 0x1c && g_unk03735f0c == 4) || MiniCutCam == 2 ||
            (menu != -1 && menu != MENU_MINIKIT)) {
            input.x = input.z = 0.0f;
            pad->input_direction_x = pad->input_direction_z = pad->input_magnitude = 0.0f;
            pad->input_mode = 1;
        } else if (obj->player.pad == ViewCamGetGamePad()) {
            pad->input_magnitude = 0.0f;
        } else {
            if (pad->buttons_held & 0xf000) {
                x = (pad->buttons_held & 0x8000) ? -127.5f : (pad->buttons_held & 0x2000) ? 127.5f : 0.0f;
                z = (pad->buttons_held & 0x4000) ? -127.5f : (pad->buttons_held & 0x1000) ? 127.5f : 0.0f;
                if (x != 0.0f || z != 0.0f) {
                    pad->input_mode = 1;
                }
            } else {
                x = analogue_x - 127.5f;
                z = -(analogue_y - 127.5f);
                if (x * x + z * z < 1806.25f) {
                    z = x = 0.0f;
                } else if (x != 0.0f || z != 0.0f) {
                    pad->input_mode = 2;
                }
            }
            input.x = x * (1.0f / 127.5f);
            input.z = z * (1.0f / 127.5f);
            angle = NuAtan2D(input.x, input.z);
            axis.x = axis.y = 0.0f;
            axis.z = NuFabs(input.x) > NuFabs(input.z) ? NuFabs(input.x) : NuFabs(input.z);
            NuVecRotateY(&input, &axis, angle);
            magnitude = NuFsqrt(input.x * input.x + input.z * input.z);
            index = -1;
            if (obj == Player[0]) {
                index = 0;
            } else if (obj == Player[1]) {
                index = 1;
            }
            if (index != -1) {
                g_unk0370fd00[index] = g_unk0370fd10[index];
                g_unk0370fd08[index] = g_unk0370e4e8[index];
                g_unk0370fd10[index] = pad->input_magnitude;
                g_unk0370e4e8[index] = pad->input_angle;
            }
            if (magnitude < 0.2f) {
                pad->input_magnitude = 0.0f;
            } else if ((obj->character_data->model_flags & CHARACTER_MODEL_PROTOCOL) &&
                       ((obj->player_slot != 0xff && obj->player.saved_hitpoints < 3) ||
                        (obj->player_slot == 0xff && obj->current_hp < 3))) {
                pad->input_magnitude = obj->character_data->game_character->walk_speed;
            } else if (magnitude < 0.5f && !(obj->character_data->game_character->flags & CHARACTER_GAME_NO_TIPTOE)) {
                pad->input_magnitude = obj->character_data->game_character->tiptoe_speed;
            } else if (magnitude < 0.8f) {
                pad->input_magnitude = obj->character_data->game_character->walk_speed;
            } else {
                pad->input_magnitude = obj->character_data->game_character->run_speed;
            }
            pad->input_direction_z = input.x;
            pad->input_direction_x = input.z;
            if (pad->input_magnitude > 0.0f) {
                pad->input_angle = NuAtan2D(pad->input_direction_z, pad->input_direction_x);
            }
            pad->waggle_magnitude = obj == Player[0] || obj == Player[1] ? PadRotate(obj) : 0.0f;
        }
    } else {
        if (obj->dont_move) {
            pad->input_magnitude = 0.0f;
            obj->player.pad->buttons_held = 0;
            obj->player.pad->buttons_pressed = 0;
        } else {
            if (obj->ai_packet.control_system == 1) {
                pad->input_direction_x = pad->input_direction_z = pad->input_magnitude = 0.0f;
            } else {
                delta.x = obj->ai_packet.movep.x - obj->position.x;
                delta.z = obj->ai_packet.movep.z - obj->position.z;
                if (delta.x == 0.0f && delta.z == 0.0f) {
                    pad->input_direction_x = pad->input_direction_z = pad->input_magnitude = 0.0f;
                } else {
                    magnitude = NuFsqrt(delta.x * delta.x + delta.z * delta.z);
                    pad->input_magnitude = magnitude / ai_moveradius;
                    if (pad->input_magnitude > 1.0f) {
                        pad->input_magnitude = 1.0f;
                    }
                    magnitude = 1.0f / magnitude;
                    pad->input_direction_x = delta.x * magnitude;
                    pad->input_direction_z = delta.z * magnitude;
                    pad->input_angle = NuAtan2D(pad->input_direction_x, pad->input_direction_z);
                    pad->input_angle = NuAngSub(pad->input_angle, GameCam->heading);
                }
            }
            pad->input_mode = 1;
        }
        if (obj->context_target_position != NULL) {
            pad->input_magnitude = 0.0f;
        } else {
            run_speed = obj->run_speed_override != 1000000000.0f ? obj->run_speed_override : obj->character_data->game_character->run_speed;
            walk_speed =
                obj->walk_speed_override != 1000000000.0f ? obj->walk_speed_override : obj->character_data->game_character->walk_speed;
            if (obj->ai_packet.flags & AIPACKET_ZERO_ACCELERATION) {
                pad->input_magnitude = 0.0f;
            } else {
                pad->input_magnitude *= run_speed;
            }
            if (!(obj->ai_packet.flags & 0x80000) && pad->input_magnitude < obj->character_data->game_character->tiptoe_speed * 0.5f) {
                pad->input_magnitude = 0.0f;
            }
            if (!obj->ai_packet.ignore_speed && obj->ai_packet.speed != 0) {
                if (obj->ai_packet.speed == 1) {
                    if (pad->input_magnitude > walk_speed) {
                        pad->input_magnitude = walk_speed;
                    }
                } else if (obj->ai_packet.speed == 2 && pad->input_magnitude > obj->character_data->game_character->tiptoe_speed) {
                    pad->input_magnitude = obj->character_data->game_character->tiptoe_speed;
                }
            }
            if (!obj->creature && !(obj->portal_flags & 0x400000) &&
                (obj->offscreen_time >= g_unk006457c4 ||
                 (obj->model_draw_result == 0 && !(obj->portal_flags & 0x200000) && drop_back_in_timer > 0.0f)) &&
                (pad->input_magnitude + 0.001f >= walk_speed || obj->id == 0x19)) {
                obj->flags_ef0 |= 0x80;
            }
        }
        obj->player.pad->operator_data = obj->ai_packet.facepos;
    }
    if ((obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && menu == MENU_MINIKIT && (obj == Player[0] || obj == Player[1])) {
        index = obj != Player[0];
        g_unk037063e0[index] = pad->input_magnitude;
        g_unk037063f4[index] = pad->input_angle;
        pad->input_direction_x = pad->input_direction_z = pad->input_magnitude = 0.0f;
        pad->input_mode = 1;
    }
    if (pad->input_magnitude > 0.0f) {
        pad->animation_input_magnitude = pad->input_magnitude;
    }
    if (obj->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER || obj->player.character_context == CONTEXT_EATEN) {
        return;
    }
    obj->movement_mode = 2;
    ShoveSystemCheckGameObject(obj);
    if (obj->id == 0x31) {
        MovePlayer_ROLLING(obj);
    } else if (obj->character_data->model_flags & CHARACTER_MODEL_VEHICLE) {
        MovePlayer_VEHICLEDIRECTIONAL(obj);
    } else {
        MovePlayer_DIRECTIONAL(obj);
    }
    if (g_unk0066a384 != 0 && menu == -1 && !obj->dead && obj->player.character_context != CONTEXT_DOOMED &&
        !(obj->character_data->game_character->flags & CHARACTER_GAME_DONT_MOVE) && (obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) &&
        (pad->buttons_held & 8) && pad != ViewCamGetGamePad()) {
        obj->position.y += FRAMETIME * 1.5f;
        obj->velocity.y = 0.0f;
        obj->ground_flags = 0;
        obj->terrain_contact_mask = 0;
        if (obj->player.character_context == CONTEXT_SLIDE) {
            obj->player.character_context = CHARACTER_CONTEXT_NONE;
        }
    }
    obj->flags_1fc_word |= 0x10000;
    obj->previous_velocity.x = obj->velocity.x;
    obj->previous_velocity.y = obj->velocity.y;
    obj->previous_velocity.z = obj->velocity.z;
    APIObjectVelocities(obj);
    GameObjectOrigin(obj);
}

static void FUN_0041e6c0(GAMEOBJECT *obj) {
    obj->floor_surface = 0;
    obj->player.raw_surface = 0;
    obj->surface_normal = v010;
    obj->water_height = NO_TERRAIN;
    obj->ground_layer = -1;
    obj->roof_height = NO_TERRAIN;
    obj->roof_surface_id = -1;
    obj->terrain_platform_id = -1;
}

/* What the terrain gives for each thing a character ran into. */
typedef struct TERRAINIMPACT_s {
    NUVEC position;
    NUVEC normal;
    signed char surface;
    unsigned char unknown_19[3];
} TERRAINIMPACT;

#define MAX_IMPACTS 8
#define MAX_EXCLUDED_PLATFORMS 16

/* Moves a character over the terrain, kills it where that is deadly, and lets it act. */
extern "C" void TerrainPlayer(GAMEOBJECT *obj) {
    GAMEPAD *pad = obj->player.pad;
    int was_in_water = obj->in_water;
    int did_intersect_water = obj->water_intersects;
    float movement_scale = 1.0f;
    int menu = GetMenuID();
    int last_platform = obj->supporting_platform_id;
    int terrain_moved = 0;
    int impact_count = -1;
    TERRAINIMPACT impacts[MAX_IMPACTS];
    int excluded[MAX_EXCLUDED_PLATFORMS];
    TERRAINIMPACT *impact;
    AIPATHINFO *path_info;
    GAMEOBJECT *vehicle;
    GAMEOBJECT *platform_object;
    GIZFORCEBLOWUP *blowup;
    NUVEC position;
    int terrain_mask;
    int ai_controlled;
    int special_path;
    int retain_floor;
    int shadow_grounding;
    int edge_probe;
    int object_index;
    int deflect_mode;
    int excluded_count;
    int stopped;
    int is_player;
    int doomed;
    int previous_heading;
    int current_heading;
    int rotation;
    int surface;
    int coins;
    int count;
    int animation;
    int layer;
    int i;
    unsigned int held;
    unsigned int pressed;
    u16 surface_flags;
    u16 layer_flags;
    float vertical_velocity;
    float threshold;
    float speed_squared;
    float floor_height;
    float reflection_height;
    float top;
    float bottom;
    float height;

    if (!obj->dead) {
        if (obj->player.takeover_source != NULL && obj->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER) {
            TakeOverCode(obj, obj->player.pad->buttons_pressed & GAMEPAD_TAG);
        } else if (obj->id == 0xcb || obj->id == 0xe7) {
        } else {
            terrain_mask = 0;
            if (!(obj->character_data->model_flags & CHARACTER_MODEL_DROID)) {
                terrain_mask = 0x20;
            }
            ai_controlled = obj->flags_1f8 & 0x400;
            if (ai_controlled && obj->id != 0x31 && (WORLD->area_index != 9 || obj->character_data->game_character->hover_height != 0.0f)) {
                terrain_mask |= 0x40;
            }
            vertical_velocity = obj->velocity.y;
            obj->player.flags_e20 &= ~8;
            special_path = 0;
            path_info = &obj->ai_packet.pathinfo;
            if (path_info->path != NULL && path_info->cnx != NULL) {
                if ((path_info->path->nodes[path_info->cnx->ix[path_info->dir == 0]].flags |
                     path_info->path->nodes[path_info->cnx->ix[path_info->dir]].flags) &
                    0x82) {
                    special_path = 1;
                }
            }
            if (obj == CarWashHack) {
                retain_floor = 0;
                shadow_grounding = 1;
            } else if (obj->character_data->game_character->flags & CHARACTER_GAME_DONT_MOVE) {
                obj->velocity.x = 0.0f;
                obj->velocity.z = 0.0f;
                retain_floor = 0;
                shadow_grounding = 1;
            } else if (obj->flags_1fc_word & 0x40) {
                retain_floor = 0;
                shadow_grounding = 0;
            } else if (ai_controlled) {
                if (obj->movement_spline_position.spline == NULL && path_info->onpath && !path_info->narrow_path &&
                    obj->player.character_context != 0x1d && obj->context_target_position == NULL && !special_path &&
                    !(obj->flags_1fc_word & 0x40000)) {
                    retain_floor = (obj->flags_1fc_word & 0x10) != 0;
                    shadow_grounding = 1;
                } else {
                    retain_floor = 0;
                    if (obj->flags_ef4 & 8) {
                        shadow_grounding = 1;
                        obj->flags_ef4 &= ~8;
                    } else {
                        shadow_grounding = (obj->flags_1fc_word & 8) != 0;
                    }
                }
            } else {
                retain_floor = (obj->flags_1fc_word & 0x10) != 0;
                if (obj->flags_ef4 & 8) {
                    shadow_grounding = 1;
                    obj->flags_ef4 &= ~8;
                } else {
                    shadow_grounding = (obj->flags_1fc_word & 8) != 0;
                }
            }
            edge_probe = (obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && obj->spawn_protection_timer > 1.25f;
            if (VehicleArea == 0 &&
                (obj->ground_flags ||
                 (edge_probe && obj->player.character_context == CHARACTER_CONTEXT_NONE && obj->player.jump_variant_state != 1)) &&
                obj->floor_height != NO_TERRAIN && obj->surface_normal.y > NuTrigTable[0x238e] &&
                (edge_probe || obj->player.character_context == 0x26 || obj->player.character_context == 5 ||
                 obj->player.character_context == 0x27) &&
                obj->movement_direction_x == 0.0f && obj->movement_direction_z == 0.0f &&
                (obj->velocity.x != 0.0f || obj->velocity.z != 0.0f)) {
                position.x = obj->position.x + (obj->velocity.x * FRAMETIME);
                position.y = obj->position.y;
                position.z = obj->position.z + obj->velocity.z * FRAMETIME;
                floor_height = GameShadow(obj, &position, 5.0f, terrain_mask | 0x1f);
                if (floor_height != NO_TERRAIN && ShadNorm.y > NuTrigTable[0x238e]) {
                    if (edge_probe) {
                        if (obj->collision_min.y - floor_height > 0.2f) {
                            obj->velocity.x = obj->velocity.z = 0.0f;
                        }
                    } else if (obj->floor_height - floor_height > 0.2f) {
                        obj->velocity.x = obj->velocity.z = 0.0f;
                    }
                }
            }
            if (!(obj->player.pad->input_magnitude > 0.0f) && obj->player.character_context != CONTEXT_SLIDE &&
                !(obj->ground_flags && obj->floor_surface >= 0 && obj->floor_surface < 32 &&
                  TerSurface[obj->floor_surface].movement_scale < 1.0f) &&
                AnimSpeed(obj->character_model, CurrentAnim(&obj->anim_packet)) == 0.0f &&
                !(obj->character_data->model_flags & CHARACTER_MODEL_NON_STICK)) {
                threshold = obj->character_data->game_character->stop_speed * obj->origin_scale;
            } else {
                threshold = 0.0f;
            }
            NUVEC *velocity = &obj->velocity;
            speed_squared = velocity->x * velocity->x + (velocity->z * velocity->z) + velocity->y * velocity->y;
            if (!(obj->flags_ef0 & 4) && !special_path && obj->ai_packet.jumptonode == NULL &&
                !(obj->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE) && !(obj->player.flags_e24 & 4) &&
                obj->player.jump_variant_state == 0 && obj->player.character_context != 0 && obj->player.character_context != 0x1d &&
                obj->floor_surface != 8 && (g_unk036f60d0 >= 2 || (obj->flags_1f8 & 5)) && (obj->ground_flags & 3) &&
                obj->supporting_platform_id == -1 && speed_squared <= threshold * threshold && obj->player.character_context != 0xf &&
                obj->player.character_context != CHARACTER_CONTEXT_INTERFACE && obj->player.character_context != 0x1f) {
                obj->flags_1fc_word |= 4;
            } else {
                obj->flags_1fc_word &= ~4;
            }
            obj->contact_count = 0;
            if (!(obj->flags_1fc_word & 0x20) && !(obj->player.flags_e20 & 0x40) && obj->movement_spline_position.spline == NULL &&
                obj->move_override == NULL &&
                !(obj->player.character_context == 0xf && (obj->player.context_phase == 1 || obj->player.context_phase == 0)) &&
                !(obj->player.character_context == 0x2d && obj->player.context_phase == 0)) {
                if (!retain_floor && !shadow_grounding && !(WORLD->current_level->flags & 0x10)) {
                    if (obj->flags_1fc_word & 4) {
                        obj->velocity.x = obj->velocity.y = obj->velocity.z = 0.0f;
                    } else {
                        NUVEC movement;

                        object_index = ((unsigned int)obj - (unsigned int)Obj) / sizeof(GAMEOBJECT);
                        position.x = obj->position.x;
                        position.y = (obj->character_bottom * obj->origin_scale) + obj->position.y;
                        position.z = obj->position.z;
                        NuVecScale(&movement, &obj->velocity, FRAMETIME);
                        obj->contact_material_word = 0;
                        if (obj->use_model_origin > 0 && obj->ground_flags && (movement.x != 0.0f || movement.z != 0.0f) &&
                            !(WORLD->level_idx == 0x92 && obj->id == 0xa0)) {
                            deflect_mode = 0;
                            if (VehicleArea != 0 && (obj->character_data->model_flags & CHARACTER_MODEL_VEHICLE) &&
                                obj->character_data->game_character->hover_height != 0.0f) {
                                deflect_mode = 2;
                            } else if (obj->player.character_context == CHARACTER_CONTEXT_NONE && obj->player.pad->input_magnitude > 0.0f) {
                                deflect_mode = 1;
                            }
                            if (deflect_mode != 0) {
                                NUVEC deflected;

                                DeflectPlayer(&obj->surface_normal, &movement, &deflected, deflect_mode);
                                if (deflected.y > movement.y) {
                                    movement = deflected;
                                    if (deflect_mode == 1) {
                                        obj->player.flags_e20 |= 8;
                                    }
                                }
                            }
                        }
                        TerrainSetPlatConnectTol((obj->character_data->model_flags & CHARACTER_MODEL_NON_STICK) ? 0.0f : g_unk0064100c);
                        if (obj->ai_packet.ignore_wallsplines ||
                            (WORLD->area_index == 0x11 && obj->player_index != -1 &&
                             (obj->character_data->move_fn == Move_SPEEDERBIKE || obj->character_data->move_fn == Move_FIGHTER) &&
                             !(obj->character_data->game_character->flags & CHARACTER_GAME_HAS_NO_TURN) &&
                             obj->character_data->game_character->hover_height > 0.0f)) {
                            IgnoreWallSplines = 1;
                        }
                        TerrainSetImpactData(impacts, &impact_count, MAX_IMPACTS);
                        if (obj->flags_ef0 & 0x80) {
                            if (obj->id == ID_SPEEDERBIKE) {
                                if (obj->ai_packet.speed == 1) {
                                    movement_scale = g_unk0063c9cc / obj->character_data->game_character->walk_speed;
                                } else if (obj->ai_packet.speed == 2) {
                                    movement_scale = g_unk0063c9cc / obj->character_data->game_character->tiptoe_speed;
                                } else {
                                    movement_scale = g_unk0063c9cc / obj->character_data->game_character->run_speed;
                                }
                            } else {
                                movement_scale = g_unk0063c9c8 / obj->character_data->game_character->run_speed;
                            }
                            movement.x *= movement_scale;
                            movement.z *= movement_scale;
                        }
                        excluded_count = 0;
                        if (obj->excluded_platform_id != -1) {
                            excluded[excluded_count++] = obj->excluded_platform_id;
                        }
                        if (obj->level_object_index != -1) {
                            excluded[excluded_count++] = obj->level_object_index;
                        }
                        if (obj->player.character_context == 0 && obj->player.airborne_collision_target != NULL &&
                            obj->player.airborne_collision_target->level_object_index != -1) {
                            excluded[excluded_count++] = obj->player.airborne_collision_target->level_object_index;
                        }
                        if (LevVehicleCount > 0 && VehicleArea == 0 &&
                            (!(obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) ||
                             obj->player.character_context == CHARACTER_CONTEXT_FLATTEN || obj->player.takeover_source != NULL ||
                             obj->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER ||
                             (obj->character_data->game_character->flags & (CHARACTER_GAME_GHOST | CHARACTER_GAME_CAN_TAKE_OVER)))) {
                            for (i = 0; i < LevVehicleCount; i++) {
                                platform_object = LevVehicle[i].object;
                                if (platform_object != NULL && !(WORLD->level_idx == 0x4e && obj->id == 7 && platform_object->id == 0xc6)) {
                                    excluded[excluded_count++] = platform_object->level_object_index;
                                }
                            }
                        }
                        for (i = 0; i < excluded_count; i++) {
                            PlatOnOff(excluded[i], 0);
                        }
                        float stop_distance = pad->input_magnitude > 0.0f ? 0.0f : threshold * FRAMETIME;
                        NewTerrainScaleYMask(&position, &movement, (u8 *)&obj->terrain_contact_mask, object_index, stop_distance,
                                             obj->collision_radius, obj->collision_y_scale, 0, 0, terrain_mask);
                        terrain_moved = 1;
                        IgnoreWallSplines = 0;
                        for (i = 0; i < excluded_count; i++) {
                            PlatOnOff(excluded[i], 1);
                        }
                        if (obj->flags_ef0 & 0x80) {
                            movement.x /= movement_scale;
                            movement.z /= movement_scale;
                        }
                        obj->supporting_platform_id = NewShadowOnPlatform();
                        obj->contact_count = (unsigned char)TerrImpact;
                        if (obj->contact_count && impact_count > 0) {
                            memcpy(&obj->contact_position, &impacts[impact_count - 1], sizeof(TERRAINIMPACT));
                        } else {
                            obj->contact_count = 0;
                        }
                        if (FRAMETIME > 0.0001) {
                            NuVecScale(&obj->velocity, &movement, 1.0f / FRAMETIME);
                        } else {
                            NuVecScale(&obj->velocity, &movement, 0.0f);
                        }
                        obj->position.x = position.x;
                        obj->position.y = -(obj->character_bottom * obj->origin_scale) + position.y;
                        obj->position.z = position.z;
                        if (!obj->dead && obj->supporting_platform_id != -1) {
                            NUMTX *previous = NULL;
                            NUMTX *current = NULL;

                            TerrainPlatGetMtx(obj->supporting_platform_id, &previous, &current);
                            if (previous != NULL && current != NULL) {
                                NUVEC forward;
                                NUVEC previous_forward;
                                NUVEC current_forward;

                                forward.x = 0.0f;
                                forward.y = 0.0f;
                                forward.z = 1.0f;
                                NuVecMtxRotate(&previous_forward, &forward, previous);
                                previous_heading = NuAtan2D(previous_forward.x, previous_forward.z);
                                NuVecMtxRotate(&current_forward, &forward, current);
                                current_heading = NuAtan2D(current_forward.x, current_forward.z);
                                rotation = NuAngSub(current_heading, previous_heading);
                                if (rotation != 0) {
                                    obj->movement_angle = NuAngAdd(rotation, obj->movement_angle);
                                    obj->facing_angle = NuAngAdd(rotation, obj->facing_angle);
                                    obj->movement_facing_angle = NuAngAdd(rotation, obj->movement_facing_angle);
                                }
                            }
                        }
                        if (!obj->dead) {
                            if (obj->contact_count && !(obj->flags_1fc_word & 4) && obj->contact_normal.y < 0.707f &&
                                obj->player.character_context != 0 && !(obj->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                                obj->respawn_timer += FRAMETIME;
                            } else {
                                obj->respawn_timer -= FRAMETIME;
                                if (obj->respawn_timer < 0.0f) {
                                    obj->respawn_timer = 0.0f;
                                }
                            }
                        }
                    }
                    floor_height =
                        !(obj->flags_1fc_word & 4) ? GameShadow(obj, &obj->position, 5.0f, terrain_mask | 0x1f) : obj->floor_height;
                    stopped = 0;
                    if (WORLD->level_idx == 0x80 && obj->position.z < 3.5f) {
                        obj->player.flags_e20 &= ~2;
                        obj->position.x = obj->start_position.x;
                        obj->position.z = obj->start_position.z;
                        obj->velocity.x = 0.0f;
                        obj->velocity.z = 0.0f;
                        stopped = 1;
                    } else if (floor_height == NO_TERRAIN) {
                        obj->player.flags_e20 &= ~2;
                        if (g_unk0066a388) {
                            obj->position.x = obj->start_position.x;
                            obj->position.z = obj->start_position.z;
                            obj->velocity.x = 0.0f;
                            obj->velocity.z = 0.0f;
                            stopped = 1;
                        }
                    } else {
                        obj->player.flags_e20 |= 2;
                        if (terrain_moved) {
                            top = obj->character_top * obj->origin_scale + obj->position.y;
                            bottom = obj->character_bottom * obj->origin_scale + obj->position.y;

                            if (bottom + (top - bottom) * 0.1f < floor_height) {
                                height = top - bottom;
                                if (floor_height + height - top <= height + 0.01f) {
                                    obj->position.y = floor_height - obj->character_bottom * obj->origin_scale;
                                }
                            }
                        }
                    }
                    if (!stopped && !(obj->flags_1fc_word & 4)) {
                        obj->floor_height = NO_TERRAIN;
                        if (floor_height != NO_TERRAIN) {
                            obj->floor_height = floor_height;
                            GetSurfaceInfo(obj, 1, floor_height);
                        } else {
                            GetSurfaceInfo(obj, 0, floor_height);
                        }
                        if (obj->supporting_platform_id == -1 && obj->ground_flags && obj->terrain_platform_id != -1) {
                            obj->supporting_platform_id = obj->terrain_platform_id;
                        }
                        if (!(obj->character_data->game_character->flags & CHARACTER_GAME_GHOST) && obj->reflection_height == NO_TERRAIN &&
                            obj->terrain_platform_id != -1) {
                            reflection_height = FindReflectionNoPlatforms(&obj->position);
                            if (reflection_height != NO_TERRAIN) {
                                obj->reflection_height = reflection_height;
                                obj->reflection_enabled = 2;
                            }
                        }
                    }
                    obj->ground_flags = 0;
                    if (obj->terrain_contact_mask != 0) {
                        obj->ground_flags = 1;
                    }
                    if (GameObjectNearFloor(obj, NULL)) {
                        obj->ground_flags |= 2;
                    }
                    if (obj->ground_flags) {
                        obj->flags_ef0 |= 0x400000;
                    }
                } else {
                    obj->respawn_timer = 0.0f;
                    if (!(obj->flags_1fc_word & 4)) {
                        obj->player.flags_e20 |= 2;
                        obj->position.x += obj->velocity.x * FRAMETIME;
                        obj->position.y += obj->velocity.y * FRAMETIME;
                        obj->position.z += obj->velocity.z * FRAMETIME;
                        obj->supporting_platform_id = -1;
                        if (shadow_grounding) {
                            if (obj == CarWashHack) {
                                NewTerrPlatformsOff();
                            }
                            if (g_unk00641020) {
                                position.x = obj->collision_position.x;
                                position.z = obj->collision_position.z;
                                position.y = obj->initial_position.y > obj->collision_position.y ? obj->initial_position.y
                                                                                                 : obj->collision_position.y;
                                obj->floor_height = GameShadow(obj, &position, 5.0f, terrain_mask | 0x1f);
                            } else {
                                obj->floor_height = GameShadow(obj, &obj->collision_position, 5.0f, terrain_mask | 0x1f);
                            }
                            obj->supporting_platform_id = NewShadowOnPlatform();
                            if (obj->floor_height != NO_TERRAIN) {
                                GetSurfaceInfo(obj, 1, obj->floor_height);
                            } else {
                                GetSurfaceInfo(obj, 0, obj->floor_height);
                                FUN_0041e6c0(obj);
                            }
                            obj->in_water = UnderWater(obj);
                            obj->water_intersects = IntersectWater(obj);
                            if (obj->supporting_platform_id == -1 && obj->ground_flags && obj->terrain_platform_id != -1) {
                                obj->supporting_platform_id = obj->terrain_platform_id;
                            }
                        }
                        bottom = obj->character_bottom * obj->origin_scale;
                        if (obj->floor_height != NO_TERRAIN && obj->position.y + bottom < obj->floor_height) {
                            obj->position.y = obj->floor_height - bottom;
                            obj->velocity.y = 0.0f;
                        }
                        obj->ground_flags = 0;
                        if (GameObjectNearFloor(obj, NULL)) {
                            obj->ground_flags |= 2;
                        }
                        if (obj->collision_min.y <= obj->floor_height) {
                            obj->ground_flags |= 1;
                        }
                        if (obj->ground_flags & 1) {
                            obj->contact_count = 1;
                            obj->contact_material[0] = obj->floor_surface;
                            obj->contact_position.x = obj->position.x;
                            obj->contact_position.y = obj->floor_height;
                            obj->contact_position.z = obj->position.z;
                            if (shadow_grounding) {
                                obj->contact_normal = obj->surface_normal;
                            } else {
                                obj->contact_normal = v010;
                            }
                        } else {
                            obj->contact_material[0] = 0;
                        }
                    }
                }
            } else {
                obj->respawn_timer = 0.0f;
                obj->player.flags_e20 |= 2;
                obj->position.x += obj->velocity.x * FRAMETIME;
                obj->position.y += obj->velocity.y * FRAMETIME;
                obj->position.z += obj->velocity.z * FRAMETIME;
                obj->ground_flags = 0;
                obj->supporting_platform_id = -1;
                obj->contact_material[0] = 0;
            }
            if (obj->ground_flags && last_platform == -1 && obj->supporting_platform_id != -1 &&
                obj->terrain_platform_id == obj->supporting_platform_id && vertical_velocity < 0.0f) {
                if (WORLD->grabber != NULL && WORLD->grabber->platform_id == obj->supporting_platform_id) {
                    if (WORLD->grabber->platform_contact_timer <= 0.0f) {
                        WORLD->grabber->platform_contact_timer = 0.25f;
                    }
                } else {
                    vehicle = PlatIDBelongsToLevVehicle(obj->supporting_platform_id);
                    if (vehicle != NULL && vehicle->character_data->game_character->hover_height > 0.0f) {
                        vehicle->velocity.y += vertical_velocity * 0.5f;
                    }
                }
            }
            if (!obj->ground_flags && last_platform != -1 && obj->supporting_platform_id == -1 &&
                obj->terrain_platform_id == last_platform) {
                if (WORLD->grabber != NULL && WORLD->grabber->platform_id == last_platform) {
                    if (WORLD->grabber->platform_contact_timer <= 0.0f) {
                        WORLD->grabber->platform_contact_timer = 0.25f;
                    }
                } else {
                    vehicle = PlatIDBelongsToLevVehicle(last_platform);
                    if (vehicle != NULL && vehicle->character_data->game_character->hover_height > 0.0f) {
                        vehicle->velocity.y += vertical_velocity * 0.5f;
                    }
                }
            }
            if (VehicleArea == 0 && (obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) &&
                (obj->character_data->model_flags & CHARACTER_MODEL_VEHICLE) &&
                obj->character_data->game_character->run_speed * 0.75f < obj->horizontal_velocity_magnitude &&
                obj->horizontal_velocity_magnitude > 2.0f && obj->contact_count) {
                blowup = FindNearestBlowUp(WORLD, &obj->collision_position, obj->bounds_radius * 1.5f, 0, NULL, -1);
                if (blowup != NULL) {
                    SmashForce(obj, blowup->force, NULL, 6, 1, NULL);
                }
            }
            if (VehicleArea == 0 && (obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && obj->supporting_platform_id != -1) {
                vehicle = PlatIDBelongsToLevVehicle(obj->supporting_platform_id);
                if (vehicle != NULL && (vehicle->character_data->game_character->flags & CHARACTER_GAME_CAN_FLATTEN) &&
                    vehicle->position.y > obj->position.y &&
                    vehicle->character_data->game_character->run_speed * 0.5f < vehicle->horizontal_velocity_magnitude) {
                    StartFlatten(vehicle, obj);
                }
            }
            if (obj->dead) {
                if (obj->ground_flags) {
                    obj->velocity.y = 0.0f;
                    obj->flags_1fc_word |= 4;
                }
                if (!(obj->flags_1fc_word & 4)) {
                    ApplyGravity(obj, NULL, 0.0f, 0.0f, NULL);
                }
            } else {
                if (obj->player.character_context == CONTEXT_DOOMED) {
                    if (obj->ground_flags || !obj->model_draw_result || obj->player.turn_braking >= 5.0f ||
                        (obj->player.wall_run_state == 3 && obj->contact_count)) {
                        if (obj->model_draw_result) {
                            InstantKillParts(obj, 0, 0.0f);
                        }
                        KillPlayer(obj, 3, 1, 0);
                    }
                } else if (!(obj->flags_1fc_word & 4)) {
                    if (impact_count == -1) {
                        impact = (TERRAINIMPACT *)&obj->contact_position;
                        count = 1;
                    } else {
                        impact = impacts;
                        count = impact_count;
                    }
                    if (!CannotKill(obj) && !obj->dead && obj->contact_count &&
                        (VehicleArea == 0 || (obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) && (obj->flags_ef0 & 0x8000) &&
                        !(obj->portal_flags & APIOBJECT_IMMUNE_TO_KILL_TERRAIN)) {
                        for (i = 0; i < count; i++) {
                            surface = impact[i].surface;
                            if (surface >= 0 && surface < 32) {
                                surface_flags = TerSurface[surface].flags;
                                if ((surface_flags & 1) ||
                                    ((surface_flags & 0x4000) && !(obj->character_data->model_flags & CHARACTER_MODEL_DROID)) ||
                                    ((surface_flags & 0x8000) && (obj->player_index == -1 || impact[i].normal.y > 0.0f))) {
                                    InstantKillParts(obj, 1, 0.0f);
                                    if ((obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && BonusWinner == -1) {
                                        coins = LoseCoins(obj, 1);
                                        FUN_004baef0(coins, 0, 0, &obj->collision_position, NULL, 2.0f, -1, 1.0f, NO_TERRAIN, obj, 1, 0);
                                    }
                                    KillPlayer(obj, 2, 1, 0);
                                    break;
                                }
                                if (surface_flags & 0x80) {
                                    NewRumble(obj->player.pad->bound_pad, 0.6f);
                                    NewBuzz(obj->player.pad->bound_pad, 0.1f);
                                    if (obj->player.shield_scale != 1.0f && !CannotKill(obj)) {
                                        ObjHitObj(NULL, obj, 1, 0);
                                    }
                                    break;
                                }
                            }
                        }
                    }
                    if (!CannotKill(obj) && !(obj->portal_flags & APIOBJECT_IMMUNE_TO_KILL_TERRAIN) && !obj->dead &&
                        obj->water_height != NO_TERRAIN && !NoLayerKill(obj)) {
                        layer_flags = g_unk00645730[obj->ground_layer].flags;
                        doomed = 0;
                        if (((layer_flags & 1) && obj->position.y < obj->water_height &&
                             (obj->player_controlled || obj->player.character_context != 0x11)) ||
                            ((layer_flags & 0x20) && obj->collision_max.y > obj->water_height &&
                             (obj->player_controlled || obj->player.character_context != 0x11))) {
                            doomed = 1;
                        }
                        if (!doomed) {
                            if (obj->id != 0x80 && !(obj->character_data->model_flags & CHARACTER_MODEL_ASTROMECH) &&
                                obj->ground_layer == 9 && obj->collision_max.y < obj->water_height) {
                                if (BonusWinner == -1) {
                                    coins = LoseCoins(obj, 2);
                                    if (coins > 0) {
                                        FUN_004baef0(coins, 0, 0, &obj->upper_position, NULL, 2.0f, obj->player_index, 1.0f, NO_TERRAIN,
                                                     NULL, 1, 0);
                                    }
                                }
                                InstantKillParts(obj, 1, 2.0f);
                                KillPlayer(obj, 3, 1, 0);
                            }
                        } else {
                            if (obj->doomed_escape_locator != NULL && !obj->player_controlled) {
                                if (obj->flags_ef0 & 0x100) {
                                    ObjHitObj(NULL, obj, 1, 0);
                                }
                                if (!obj->dead) {
                                    StartBigJump(obj, &obj->doomed_escape_locator->pos, 0, 1.0f, 1.0f, 0);
                                }
                            } else {
                                ClearLastSafeTakeOver(obj);
                                ClearPlayerContext(obj, 1);
                                obj->player.context_animation = 5;
                                if (obj->player.character_context != CHARACTER_CONTEXT_NONE &&
                                    obj->character_model->model_data_b[obj->anim_packet.requested_animation] != NULL) {
                                    obj->player.context_animation = obj->anim_packet.requested_animation;
                                }
                                obj->player.character_context = CONTEXT_DOOMED;
                                obj->player.jump_variant_state = 0;
                                if (g_unk00645730[obj->ground_layer].flags & 0x20) {
                                    obj->player.wall_run_state = 3;
                                } else if (obj->ground_layer == 6) {
                                    obj->player.wall_run_state = 2;
                                    obj->velocity.y = -0.25f;
                                    NewBuzz(obj->player.pad->bound_pad, 0.1f);
                                } else {
                                    obj->player.wall_run_state = 1;
                                }
                                obj->player.turn_braking = 0.0f;
                                PlayDieSfx(obj);
                                obj->current_hp = 0;
                                if ((obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && obj->player.coin_packet != NULL &&
                                    obj->player.coin_packet->coins > 0 && BonusWinner == -1) {
                                    coins = LoseCoins(obj, 2);
                                    if (coins > 0) {
                                        FUN_004baef0(coins, 0, 0, &obj->collision_position, NULL, 2.0f, obj->player_index, 1.0f,
                                                     obj->water_height != NO_TERRAIN && (g_unk00645730[obj->ground_layer].flags & 1)
                                                         ? obj->water_height
                                                         : NO_TERRAIN,
                                                     NULL, 1, 0);
                                    }
                                    obj->player.coin_packet->scale = 1.5f;
                                }
                            }
                        }
                    }
                    obj->in_water = UnderWater(obj);
                    obj->water_intersects = IntersectWater(obj);
                }
                if (obj->water_intersects && !did_intersect_water && !was_in_water) {
                    if (obj->player.character_context == 0 || obj->player.character_context == CHARACTER_CONTEXT_BIG_JUMP ||
                        (CInfo[obj->player.character_context].flags & 4) || obj->player.character_context == 0xe ||
                        obj->player.character_context == 0xd || ((obj->id == 5 || obj->id == 0xde) && obj->player.character_context == 5) ||
                        (animation = CurrentAnim(&obj->anim_packet)) == 5 || animation == 0x28 || animation == 0x4d || animation == 0x4e) {
                        AddWaterSplash(obj, &obj->collision_position);
                    }
                }
                if (obj->model_draw_result && obj->player.character_context != 0x2d && obj->player.character_context != 0x42) {
                    GameObjectRotation(obj, 2);
                }
                held = obj->player.pad->buttons_held;
                pressed = obj->player.pad->buttons_pressed;
                if ((obj->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE) && !(obj->flags_1fc_word & 0x100) &&
                    (menu != -1 || MiniCutCam == 2)) {
                    obj->player.pad->buttons_held = 0;
                    obj->player.pad->buttons_pressed = 0;
                }
                TagCheck(obj);
                obj->character_data->move_fn(obj);
                FUN_0049c400(obj);
                if (!(obj->character_data->model_flags & CHARACTER_MODEL_CANNOT_BIG_JUMP)) {
                    BigJumpCode(obj);
                }
                obj->player.pad->buttons_held = held;
                obj->player.pad->buttons_pressed = pressed;
            }
            if (!(obj->portal_flags & APIOBJECT_IMMUNE_TO_KILL_TERRAIN) && CurrentTerrain != NULL && !obj->dead &&
                !(WORLD->current_level->flags & 0x20) && obj->position.y < CurrentTerrain->minimum_height - 5.0f) {
                if (obj->model_draw_result) {
                    InstantKillParts(obj, 0, 0.0f);
                }
                KillPlayer(obj, 3, 1, 0);
            }
        }
    }
    obj->context_target_position = NULL;
    pad->runtime_flags &= ~0x16;
    obj->player.force_action_target = 0;
    pad->operator_data = NULL;
    NuVecRotateYValZ(&obj->facing_direction, 1.0f, obj->movement_angle);
}

extern "C" void AnimatePlayer(GAMEOBJECT *obj) {
    CHARACTER_MODEL_LAYERS *model = obj->character_model;
    GAMEPAD *pad = obj->player.pad;
    float *time;
    float direction;
    float speed;
    float rate;
    float frame;
    float duration;
    int count;
    int step;

    obj->anim_packet.previous_animation = obj->anim_packet.animation_index;
    obj->character_data->animate_fn(obj);
    if (obj->ai_packet.anim_override[0] != -1 && (obj->ai_packet.anim_override[0] == MAX_CHARACTER_ANIMS ||
                                                  obj->anim_packet.requested_animation == obj->ai_packet.anim_override[0])) {
        obj->anim_packet.requested_animation = obj->ai_packet.anim_override[1];
    }
    if (model && (!obj->dead || obj->death_delay != 0.0f) && obj->dead != 1) {
        direction = 1.0f;
        if (obj->flags_ef0 & 0x800) {
            direction = -1.0f;
        }
        if (obj->character_model->action_animations[1] == NULL) {
            if (obj->id == 0xb6 || obj->id == 0xb7 || obj->id == 0xb8 || obj->id == 0xba || obj->id == 0xc6) {
                speed = obj->facing_direction.x * obj->velocity.x + obj->facing_direction.z * obj->velocity.z;
                if (speed < 0.0f) {
                    speed = 0.0f;
                }
            } else {
                speed = pad->input_magnitude;
            }
        } else {
            speed = pad->animation_input_magnitude;
        }
        rate = obj->player.character_context == 0x2e ? BuildItMul(obj) : 1.0f;
        UpdateAnimPacket(model, &obj->anim_packet, rate * (FRAMETIME * 30.0f), speed * direction, rate * FRAMETIME,
                         obj->character_data->game_character->backwards_factor);
        if (obj->anim_packet.flags & 4) {
            time = NULL;
            if (obj->anim_packet.blending) {
                if (obj->anim_packet.blend_target_animation == 0x61) {
                    time = &obj->anim_packet.blend_target_time;
                }
            } else if (obj->anim_packet.animation_index == 0x61) {
                time = &obj->anim_packet.current_time;
            }
            if (time) {
                duration = AnimDuration(obj->id, 0x61, 0.0f, 0.0f, 0);
                count = (int)(duration * 3.3333333f);
                if (NuFmod(duration, 3.0f) > 0.15f) {
                    count++;
                }
                step = RANDOM(count);
                frame = step * (obj->character_model->animations[0x61]->playback_rate * 0.3f) + 1.0f;
                if (NuAnimEndFrame((NUANIMDATA2 *)obj->character_model->action_animations[0x61]) > frame) {
                    *time = frame;
                }
                obj->player.flags_e20_bit_16 = step;
            }
        }
        AutoWeaponOnOff(obj);
        AddFootSteps(obj);
    }
}

static __inline void SetPurpleSabre(GAMEOBJECT *obj, int *models, int *hilt) {
    models[0] = *hilt = 0xb;
    if (!obj->dead) {
        models[1] = 0x27;
        models[2] = 0x28;
        if (obj->player.unknown_e20_28) {
            models[3] = 0x28;
        }
    }
}

static __inline void SetBlueSabre(GAMEOBJECT *obj, int *models, int *hilt) {
    models[0] = *hilt = 0xb;
    if (g_unk00643a86) {
        SetPurpleSabre(obj, models, hilt);
    } else if (!obj->dead) {
        models[1] = 0x25;
        models[2] = 0x26;
        if (obj->player.unknown_e20_28) {
            models[3] = 0x26;
        }
    }
}

static __inline void SetGreenSabre(GAMEOBJECT *obj, int hand, int *models, int *hilt) {
    models[0] = *hilt = 0xb;
    if (g_unk00643a86) {
        SetPurpleSabre(obj, models, hilt);
    } else if (obj->id == 0x37 && (hand == 0 || hand == 3)) {
        SetBlueSabre(obj, models, hilt);
    } else if (!obj->dead) {
        models[1] = 0x23;
        models[2] = 0x24;
        if (obj->player.unknown_e20_28) {
            models[3] = 0x24;
        }
    }
}

static __inline void SetRedSabre(GAMEOBJECT *obj, int *models, int *hilt) {
    models[0] = *hilt = 0xb;
    if (g_unk00643a86) {
        SetPurpleSabre(obj, models, hilt);
    } else if (!obj->dead) {
        models[1] = 0x21;
        models[2] = 0x22;
        if (obj->player.unknown_e20_28) {
            models[3] = 0x22;
        }
    }
}

static __inline void SetDoubleSabre(GAMEOBJECT *obj, int *models, int *hilt) {
    models[0] = *hilt = 0xc;
    if (g_unk00643a86) {
        SetPurpleSabre(obj, models, hilt);
    } else if (!obj->dead) {
        models[1] = 0x29;
        models[2] = 0x2a;
        if (obj->player.unknown_e20_28) {
            models[3] = 0x2a;
        }
    }
}

/* Draws the weapon in each hand: the handle, the blade and its glow, and a second blade. */
void DrawWeapons(GAMEOBJECT *obj, int reflect, float weapon_scale) {
    u16 rotation = 0;
    int models[4] = {-1, -1, -1, -1};
    int hilt = -1;
    int reflected_models[4] = {-1, -1, -1, -1};
    int sabre = 0;
    PLAYERCHARACTERCONFIG *config;
    NUVEC scale;
    NUVEC hilt_scale;
    NUMTX blade_mtx;
    NUMTX hilt_mtx;
    NUMTX reflection;
    NUMTX saved_mtx;
    NUMTX *mtx;
    int hand;
    int locator;
    int weapon;
    int count;
    int mirrored;
    int model;
    int reflected_model;
    int i;

    if (weapon_scale <= 0.0f) {
        return;
    }
    for (hand = 0; hand < 4; hand++) {
        config = obj->character_data->game_character;
        locator = config->weapon_joints[hand];
        if (locator != -1 && obj->character_model->points_of_interest[locator] != NULL) {
            weapon = config->weapon_model;
            if (weapon == 0x25) {
                SetBlueSabre(obj, models, &hilt);
                sabre = 1;
            } else if (weapon == 0x23) {
                SetGreenSabre(obj, hand, models, &hilt);
                sabre = 1;
            } else if (weapon == 0x21) {
                SetRedSabre(obj, models, &hilt);
                sabre = 1;
            } else if (weapon == 0x27) {
                SetPurpleSabre(obj, models, &hilt);
                sabre = 1;
            } else {
                models[0] = weapon;
                if (weapon == -1) {
                    switch (obj->id) {
                        case 0xbd:
                            models[0] = 0x13;
                            break;
                        case 0x38:
                            SetDoubleSabre(obj, models, &hilt);
                            sabre = 1;
                            break;
                        case 0x1:
                        case 0x23:
                        case 0x62:
                            SetRedSabre(obj, models, &hilt);
                            sabre = 1;
                            break;
                        case 0x5:
                        case 0x15:
                        case 0x16:
                        case 0x37:
                        case 0x4e:
                        case 0x4f:
                        case 0x63:
                        case 0xde:
                            SetGreenSabre(obj, hand, models, &hilt);
                            sabre = 1;
                            break;
                        case 0x0:
                        case 0x14:
                        case 0x33:
                        case 0x45:
                        case 0x46:
                        case 0x4d:
                        case 0x50:
                        case 0x5b:
                        case 0x5c:
                        case 0x99:
                        case 0xbe:
                        case 0xdd:
                            SetBlueSabre(obj, models, &hilt);
                            sabre = 1;
                            break;
                        case 0x39:
                        case 0x3a:
                            SetPurpleSabre(obj, models, &hilt);
                            sabre = 1;
                            break;
                        case 0x8:
                        case 0xf:
                        case 0x12:
                        case 0x13:
                        case 0x17:
                        case 0x18:
                        case 0x1d:
                        case 0x1e:
                        case 0x28:
                        case 0x2b:
                        case 0x2c:
                        case 0x2d:
                        case 0x2e:
                        case 0x2f:
                        case 0x30:
                        case 0x34:
                        case 0x35:
                        case 0x47:
                        case 0x48:
                        case 0x49:
                        case 0x4a:
                        case 0x4b:
                        case 0x5d:
                        case 0x60:
                        case 0x7c:
                        case 0x98:
                        case 0x9d:
                        case 0x9e:
                        case 0xa4:
                        case 0xa5:
                        case 0xb5:
                        case 0xb9:
                        case 0xbc:
                        case 0xbf:
                        case 0xc0:
                        case 0xc4:
                        case 0xc5:
                        case 0xc7:
                        case 0xc8:
                        case 0xca:
                        case 0xcf:
                        case 0xd0:
                        case 0xdb:
                        case 0xdf:
                        case 0xe4:
                        case 0xe8:
                            models[0] = 7;
                            break;
                        case 0x2:
                        case 0x66:
                        case 0xdc:
                            models[0] = 0x10;
                            break;
                        case 0x11:
                        case 0x51:
                        case 0x52:
                        case 0x53:
                        case 0x54:
                        case 0x55:
                        case 0x56:
                        case 0x57:
                        case 0x9a:
                            models[0] = 0xf;
                            break;
                        case 0x9:
                        case 0x1c:
                        case 0x36:
                        case 0x7e:
                        case 0x88:
                        case 0x89:
                        case 0x8a:
                        case 0xc9:
                        case 0xce:
                            models[0] = 9;
                            if (config->variant == CHARVARIANT_FETT) {
                                rotation = (g_unk00641024 << 16) / 360;
                            }
                            break;
                        case 0xb:
                        case 0x43:
                            models[0] = 0xe;
                            break;
                        case 0x4:
                            models[0] = 0xd;
                            break;
                    }
                }
            }
            count = 0;
            for (i = 0; i < 4; i++) {
                if (models[i] != -1) {
                    if (i != 3) {
                        count++;
                    }
                    reflected_models[i] = GetRefObj(models[i]);
                }
            }
            if (count > 0) {
                blade_mtx = obj->player.locator_matrices[locator];
                scale.x = scale.y = scale.z = weapon_scale;
                if (hilt != -1) {
                    hilt_mtx = blade_mtx;
                    hilt_scale.x = weapon_scale + weapon_scale;
                    if (hilt_scale.x > 1.0f) {
                        hilt_scale.x = 1.0f;
                    }
                    hilt_scale.y = hilt_scale.z = hilt_scale.x;
                    NuMtxPreScale(&hilt_mtx, &hilt_scale);
                }
                mirrored = 0;
                if (rotation != 0) {
                    NuMtxPreRotateX(&blade_mtx, rotation);
                }
                NuMtxPreScale(&blade_mtx, &scale);
                saved_mtx = blade_mtx;
                for (;;) {
                    for (i = 0; i < 4; i++) {
                        if (mirrored && models[i] == hilt) {
                            continue;
                        }
                        model = models[i];
                        if (model != -1) {
                            if (i == 3) {
                                blade_mtx._30 += obj->player.context_position_offset.x;
                                blade_mtx._31 += obj->player.context_position_offset.y;
                                blade_mtx._32 += obj->player.context_position_offset.z;
                            }
                            mtx = model == hilt ? &hilt_mtx : &blade_mtx;
                            Draw3DObjectMtx(model, mtx);
                            if (reflect) {
                                reflected_model = reflected_models[i];
                                if (reflected_model == -1 || !WORLD->level_objects[reflected_model].active) {
                                    reflected_model = model;
                                }
                                if (MatrixReflection(mtx, obj->reflection_enabled, obj->reflection_height, &reflection)) {
                                    NuRndrStartReflectionRender(0);
                                    Draw3DObjectMtx(reflected_model, &reflection);
                                    NuRndrEndReflectionRender();
                                }
                            }
                        }
                    }
                    if (mirrored || obj->id != 0x38 || !g_unk00643a86) {
                        break;
                    }
                    blade_mtx = saved_mtx;
                    mirrored = 1;
                    scale.x = scale.z = 1.0f;
                    scale.y = -1.0f;
                    NuMtxPreScale(&blade_mtx, &scale);
                }
            }
        }
        if (sabre && obj->id != 0x37) {
            break;
        }
    }
}

static float FUN_00420ba0(GAMEOBJECT *obj) {
    float *time;

    if (obj->character_data->game_character->variant == CHARVARIANT_REBEL && (time = AnimPlaying(&obj->anim_packet, 0x60, 1, 0)) != NULL &&
        *time >= 18.0f && *time <= 65.0f) {
        if (*time <= 27.0f) {
            return (*time - 18.0f) * (1.0f / 9.0f);
        }
        if (*time < 55.0f) {
            return 1.0f;
        }
        return 1.0f - (*time - 55.0f) * 0.1f;
    }
    return 0.0f;
}

static void FUN_00420c40(GAMEOBJECT *obj, int reflect) {
    NUVEC scale;
    NUMTX mtx;
    NUMTX reflection;
    int locator;
    float size;

    locator = obj->character_data->game_character->shield_locator;
    if (locator == -1 || obj->character_model->points_of_interest[locator] == NULL) {
        return;
    }
    if (!obj->player.shield_hitpoints && obj->character_data->game_character->shield_hitpoints > 0 && obj->player.shield_timer > 0.0f) {
        if ((g_unk036f60ec & 3) >= 2u) {
            return;
        }
        size = 1.0f;
    } else {
        if (obj->player.shield_scale <= 0.0f) {
            return;
        }
        size = obj->player.shield_scale;
    }
    scale.y = scale.z = scale.x = size;
    NuMtxSetScale(&mtx, &scale);
    NuMtxTranslate(&mtx, (NUVEC *)&obj->player.locator_matrices[locator]._30);
    Draw3DObjectMtx(obj->player.shield_timer > 0.0f ? 0x2c : 0x2b, &mtx);
    if (reflect && MatrixReflection(&mtx, obj->reflection_enabled, obj->reflection_height, &reflection)) {
        NuRndrStartReflectionRender(0);
        Draw3DObjectMtx(obj->player.shield_timer > 0.0f ? 0x4d : 0x4c, &reflection);
        NuRndrEndReflectionRender();
    }
}

static void FUN_00420da0(GAMEOBJECT *obj, int reflect) {
    NUVEC scale;
    NUMTX mtx;
    NUMTX reflection;
    int object1;
    int object2;
    int count;
    int i;

    if (WORLD->level_objects[0x33].active && WORLD->level_objects[0x34].active) {
        count = 0;
        for (i = 0; i < MAX_LOCATORS; i++) {
            if ((obj->character_data->game_character->thrust_locators & (1 << i)) && obj->character_model->points_of_interest[i]) {
                scale.x = 0.5f * ((obj->player.effect_noise[count++] * (1.0f / 255.0f) - 0.5f) * obj->player.thrust_effect_scale);
                scale.x += obj->player.thrust_effect_scale;
                if (!(scale.x <= 0.0f)) {
                    mtx = obj->player.locator_matrices[i];
                    scale.y = scale.z = scale.x;
                    NuMtxPreScale(&mtx, &scale);
                    Draw3DObjectMtx(0x33, &mtx);
                    Draw3DObjectMtx(0x34, &mtx);
                    if (reflect && MatrixReflection(&mtx, obj->reflection_enabled, obj->reflection_height, &reflection)) {
                        object1 = 0x54;
                        if (!WORLD->level_objects[0x54].active) {
                            object1 = 0x33;
                        }
                        object2 = 0x55;
                        if (!WORLD->level_objects[0x55].active) {
                            object2 = 0x33;
                        }
                        NuRndrStartReflectionRender(0);
                        Draw3DObjectMtx(object1, &mtx);
                        Draw3DObjectMtx(object2, &mtx);
                        NuRndrEndReflectionRender();
                    }
                }
            }
        }
    }
}

/* Draws what a character talks into, or the light over an astromech droid. */
static void FUN_00420f70(GAMEOBJECT *obj, int reflect) {
    NUVEC scale;
    NUVEC blend_scale;
    NUMTX mtx;
    NUMTX reflection;
    int locator;
    int model;
    int reflected_model;

    locator = obj->character_data->game_character->thingy_locator;
    if (locator == -1 || obj->character_model->points_of_interest[locator] == NULL) {
        return;
    }
    model = -1;
    if (obj->character_data->model_flags & CHARACTER_MODEL_ASTROMECH) {
        model = 0x12;
        scale.x = scale.y = scale.z = obj->player.communicate_blend * obj->origin_scale;
        NuMtxSetScale(&mtx, &scale);
        VuMtxRotateY(&mtx, obj->movement_angle + 0x8000);
        mtx._30 = obj->player.locator_matrices[locator]._30;
        mtx._31 = obj->player.locator_matrices[locator]._31;
        mtx._32 = obj->player.locator_matrices[locator]._32;
        if (obj->ground_layer == 9 && mtx._31 < obj->water_height) {
            mtx._31 = obj->water_height;
        }
    } else {
        switch (obj->id) {
            case 0x3e:
            case 0x3f:
            case 0x40:
            case 0x41:
            case 0xa6:
            case 0xbb:
                model = 8;
                break;
        }
        mtx = obj->player.locator_matrices[locator];
        if (obj->player.communicate_blend != 1.0f) {
            blend_scale.x = blend_scale.y = blend_scale.z = obj->player.communicate_blend;
            NuMtxPreScale(&mtx, &blend_scale);
        }
        if (model == -1) {
            return;
        }
    }
    if (WORLD->level_objects[model].active) {
        NuSpecialDrawAt(&WORLD->level_objects[model].special, &mtx);
        reflected_model = GetRefObj(model);
        if (reflected_model != -1 && WORLD->level_objects[reflected_model].active && reflect &&
            MatrixReflection(&mtx, obj->reflection_enabled, obj->reflection_height, &reflection)) {
            NuRndrStartReflectionRender(0);
            NuSpecialDrawAt(&WORLD->level_objects[reflected_model].special, &reflection);
            NuRndrEndReflectionRender();
        }
    }
}

/* The object of the extra that puts a disguise on every head. */
extern "C" int GetDisguiseObj(void) {
    if (g_unk00643a0e == 2) {
        return 0x208;
    }
    return g_unk00643a0e == 3 ? 0x209 : 0x207;
}

/* Draws a hat on a locator. Without an object it is the character that the globals describe. */
extern "C" void FUN_00421210(GAMEOBJECT *obj, int model, int locator, NUMTX *locators, int reflect, unsigned int layers) {
    NUVEC scale;
    NUVEC offset;
    NUMTX rotated;
    NUMTX reflection;
    NUMTX *mtx;
    PLAYERCHARACTERCONFIG *config;
    CHARACTER_MODEL_LAYERS *character_model;
    int id;
    int helmet;
    int reflection_enabled;
    float reflection_height;

    if (obj != NULL) {
        id = obj->id;
        config = obj->character_data->game_character;
        character_model = obj->character_model;
        helmet = obj->helmet;
        reflection_enabled = obj->reflection_enabled;
        reflection_height = obj->reflection_height;
    } else {
        id = g_unk00641028;
        if (id == -1) {
            return;
        }
        config = g_unk00661b98;
        if (config == NULL) {
            return;
        }
        character_model = g_unk00661b9c;
        if (character_model == NULL) {
            return;
        }
        helmet = g_unk00661ba0;
        reflection_enabled = g_unk00661ba4;
        reflection_height = g_unk0064102c;
    }
    g_unk00641028 = -1;
    g_unk00661b98 = NULL;
    g_unk00661b9c = NULL;
    g_unk00661ba0 = 0;
    g_unk00661ba4 = 0;
    g_unk0064102c = NO_TERRAIN;
    if (id == 0xc5) {
        if (layers & 1) {
            locator = 9;
        } else {
            locator = layers & 8 ? 8 : 2;
        }
    } else if (locator == -1) {
        return;
    }
    if (character_model->points_of_interest[locator] == NULL) {
        return;
    }
    if (id == 0x9b && model == 0x20e) {
        rotated = locators[locator];
        NuMtxPreRotateZ(&rotated, -0x4000);
        mtx = &rotated;
    } else {
        mtx = &locators[locator];
        if (model == 0x207) {
            scale.x = 1.0f;
            offset.z = 0.0f;
            if (id == 0x28) {
                offset.z = -0.00999f;
            } else if (config->variant == CHARVARIANT_STORMTROOPER || helmet == HELMET_STORMTROOPER || helmet == HELMET_BOUNTY_HUNTER) {
                offset.z = -0.03f;
            }
            switch (id) {
                case 0x67:
                    scale.x = 2.2f;
                    break;
                case 0x84:
                    scale.x = 4.6f;
                    break;
                case 0x65:
                    scale.x = 3.8f;
                    break;
                case 0xa0:
                    scale.x = 5.1f;
                    break;
                case 0xc6:
                    scale.x = 2.25f;
                    break;
                case 0xb6:
                    scale.x = 2.3f;
                    break;
                case 0x2a:
                    scale.x = 7.0f;
                    break;
                case 0x29:
                    scale.x = 3.0f;
                    break;
                case 0x22:
                    scale.x = 6.5f;
                    break;
                case 0x1b:
                    scale.x = 4.0f;
                    break;
                case 0xc1:
                    scale.x = 8.0f;
                    break;
                case 6:
                case 0x1f:
                case 0x21:
                    scale.x = 10.0f;
                    break;
                case 0x20:
                case 0x7b:
                case 0xb1:
                case 0xcc:
                case 0xd9:
                    scale.x = 6.0f;
                    break;
                case 0xc:
                    offset.z = -0.0075f;
                    break;
                case 0x23:
                case 0xa5:
                case 0xa6:
                case 0xa7:
                    offset.z = -0.03f;
                    break;
                case 0xbd:
                    offset.z = 0.015f;
                    break;
            }
            if (scale.x != 1.0f) {
                scale.y = scale.z = scale.x;
                NuMtxPreScale(mtx, &scale);
            }
            if (offset.z != 0.0f) {
                offset.x = offset.y = 0.0f;
                NuMtxPreTranslate(mtx, &offset);
            }
            model = GetDisguiseObj();
        }
    }
    Draw3DObjectMtx(model, mtx);
    if (reflect && MatrixReflection(mtx, reflection_enabled, reflection_height, &reflection)) {
        NuRndrStartReflectionRender(0);
        Draw3DObjectMtx(model, &reflection);
        NuRndrEndReflectionRender();
    }
}

/* Draws the object that a character throws: it grows in its hand between the two frames of the animation's list. */
static void FUN_00421630(GAMEOBJECT *obj, int model, int reflect) {
    NUVEC scale;
    NUMTX mtx;
    NUMTX reflection;
    float *frame;
    float end;
    float start;
    float full;
    int locator;
    int extra;

    if (!WORLD->level_objects[model].active) {
        return;
    }
    locator = GetThrowLocator(obj);
    if (locator == -1 || obj->character_model->points_of_interest[locator] == NULL) {
        return;
    }
    frame = AnimPlaying(&obj->anim_packet, obj->player.context_animation, 1, 0);
    if (frame == NULL) {
        return;
    }
    end = NuAnimEndFrame((NUANIMDATA2 *)obj->character_model->model_data_b[obj->player.context_animation]);
    start = AnimListFrame(obj->character_model, obj->player.context_animation, 0);
    if (start >= end) {
        return;
    }
    if (start < 1.0f) {
        start = 1.0f;
    }
    if (*frame < start) {
        return;
    }
    full = AnimListFrame(obj->character_model, obj->player.context_animation, 1);
    if (full <= start) {
        return;
    }
    if (full > end) {
        full = end;
    }
    if (*frame < full) {
        scale.x = (*frame - start) / (full - start);
    } else {
        scale.x = 1.0f;
    }
    scale.y = scale.z = scale.x;
    extra = model == 0x20b ? 0x20c : -1;
    mtx = obj->player.locator_matrices[locator];
    NuMtxPreScale(&mtx, &scale);
    NuSpecialDrawAt(&WORLD->level_objects[model].special, &mtx);
    if (extra != -1 && WORLD->level_objects[extra].active) {
        NuSpecialDrawAt(&WORLD->level_objects[extra].special, &mtx);
    }
    if (reflect && MatrixReflection(&mtx, obj->reflection_enabled, obj->reflection_height, &reflection)) {
        NuSpecialDrawAt(&WORLD->level_objects[model].special, &reflection);
        if (extra != -1 && WORLD->level_objects[extra].active) {
            NuSpecialDrawAt(&WORLD->level_objects[extra].special, &mtx);
        }
    }
}

extern "C" void ConfigureComplexShadow(GAMEOBJECT *obj) {
    NUVEC direction;
    float distance;
    int alpha;

    if (obj) {
        direction.x = 65536.0f;
        direction.y = obj->collision_position.y;
        direction.z = obj->floor_height - 0.1f;
    } else {
        direction.x = 0.0f;
        direction.y = g_unk00641030;
        if (WORLD->level_idx == 0x98 || WORLD->area_index == 0xb) {
            direction.y = g_unk00641030 * 3.0f;
        }
        direction.z = 0.0f;
        direction.y *= -0.25f;
    }
    alpha = WORLD->area_index == 5 ? 0x3f : 0x17;
    distance = 150.0f;
    if (!VehicleArea) {
        distance = 30.0f;
    }
    NuRndrShadowDirCol(&direction, alpha << 24, distance, distance);
}

static void LoadCharacterScene(int id, CHARSCENE *scene, VARIPTR *buffer, VARIPTR end) {
    char path[0x80];

    sprintf(path, "chars\\%s\\%s.gsc", CDataList[id].name, CDataList[id].name);
    scene->scene = NuGScnRead(buffer, end, path);
    if (scene->scene) {
        NuSpecialFind(scene->scene, &scene->special, CDataList[id].name, 1);
    }
}

extern "C" void LoadCharacterScene_Level(int id, CHARSCENE *scene, WORLDINFO *world) {
    if (world->cutscene_characters[id / 32] & (1 << (id & 31))) {
        LoadCharacterScene(id, scene, &world->giz_buffer, world->buffer_end);
    }
}

extern "C" void LoadCharacterScene_Area(int id, CHARSCENE *scene) {
    int index;

    memset(scene, 0, sizeof(CHARSCENE));
    if (apicharsys->playermodelids[id] != -1 && InModelList(g_unk0066a334, id, &index) && g_unk0066a334[index].count) {
        LoadCharacterScene(id, scene, &characterbuffer_ptr, characterbuffer_end);
    }
}

extern "C" void DrawCharacterScene(WORLDINFO *world, int id, NUMTX *mtx, NUMTX *reflection) {
    NUHSPECIAL *special;

    switch (id) {
        case 0x21:
            special = g_unk00661ba8[0].scene ? &g_unk00661ba8[0].special : &world->character_scenes[0].special;
            break;
        case 0x6:
            special = g_unk00661ba8[1].scene ? &g_unk00661ba8[1].special : &world->character_scenes[1].special;
            break;
        case 0xc1:
            special = g_unk00661ba8[2].scene ? &g_unk00661ba8[2].special : &world->character_scenes[2].special;
            break;
        default:
            return;
    }
    if (special && NuSpecialExistsFn(special)) {
        if (mtx) {
            NuSpecialDrawAt(special, mtx);
        }
        if (reflection) {
            NuSpecialDrawAt(special, reflection);
        }
    }
}

extern "C" void DumpCharacterScenes_Level(WORLDINFO *world) {
    if (world->character_scenes[0].scene) {
        NuGScnRemove(world->character_scenes[0].scene);
    }
    world->character_scenes[0].scene = NULL;
    if (world->character_scenes[1].scene) {
        NuGScnRemove(world->character_scenes[1].scene);
    }
    world->character_scenes[1].scene = NULL;
    if (world->character_scenes[2].scene) {
        NuGScnRemove(world->character_scenes[2].scene);
    }
    world->character_scenes[2].scene = NULL;
}

extern "C" void DumpCharacterScenes_Area(void) {
    if (g_unk00661ba8[0].scene) {
        NuGScnRemove(g_unk00661ba8[0].scene);
    }
    g_unk00661ba8[0].scene = NULL;
    if (g_unk00661ba8[1].scene) {
        NuGScnRemove(g_unk00661ba8[1].scene);
    }
    g_unk00661ba8[1].scene = NULL;
    if (g_unk00661ba8[2].scene) {
        NuGScnRemove(g_unk00661ba8[2].scene);
    }
    g_unk00661ba8[2].scene = NULL;
}

extern "C" int AveragePlayerPos(NUVEC *position, SOCKPOSITION *sock) {
    NUVEC total;
    float count;
    int i;

    total.x = 0.0f;
    total.y = 0.0f;
    total.z = 0.0f;
    count = 0.0f;
    for (i = 0; i < 2; i++) {
        if (Player[i] && (Player[i]->flags_1fc & 0x80)) {
            NuVecAdd(&total, &total, &Player[i]->position);
            count += 1.0f;
        }
    }
    if (count > 0.0f) {
        NuVecScale(position, &total, 1.0f / count);
        if (sock) {
            ComplexSockPosition(WORLD->sock_sys, position, -1, -1, sock);
        }
        return 1;
    }
    if (sock) {
        sock->sock_index = -1;
    }
    return 0;
}

extern "C" COLLECT_ITEM *CollectIDUnlocked(int id) {
    int index = g_unk037135c0[id].collect_index;
    int area;
    if (index == -1) {
        return NULL;
    }
    int unlocked = 0;
    if (Game.character_unlocked_bits[id / 32] & (1 << (id & 31))) {
        unlocked = 1;
    } else {
        switch (MasterCollection.items[index].kind) {
            case COLLECT_ALWAYS:
                unlocked = 1;
                break;
            case COLLECT_AREA:
                area = MasterCollection.items[index].area;
                if (area == -1) {
                    return NULL;
                }
                if (Game.area_save[area].complete) {
                    unlocked = 1;
                }
                break;
            case COLLECT_EPISODES:
                unlocked = EpisodeComplete(0, NULL) && EpisodeComplete(1, NULL) && EpisodeComplete(2, NULL);
                break;
            default:
                return NULL;
            case COLLECT_MINIKITS:
                unlocked = AllMiniKitsDone();
                break;
        }
    }
    return unlocked ? &MasterCollection.items[index] : NULL;
}

extern i16 g_unk00641a88[MAX_COLLECTED + 2];
int g_unk00641be0[2] = {0x12, 0xca};
int g_unk00641be8 = -1;
int g_unk00641bec = -1;
/* The character of each character number of the first game, 255 for none. */
unsigned char g_unk00641bf0[] = {
    81,  60,  62,  99,  0,   70,  255, 54,  56,  94,  255, 255, 255, 92,  98,  255, 255, 255, 96,  255, 88,  71,  73,  72,  74,  75,  255,
    255, 93,  255, 66,  255, 255, 255, 255, 57,  255, 255, 255, 255, 255, 255, 255, 95,  61,  255, 255, 255, 255, 255, 255, 255, 255, 89,
    255, 255, 255, 255, 255, 255, 255, 255, 76,  63,  65,  64,  255, 90,  255, 255, 255, 255, 255, 255, 55,  255, 255, 255, 255, 255, 255,
    255, 255, 58,  255, 255, 255, 255, 255, 255, 255, 91,  255, 255, 255, 255, 255, 69,  87,  67,  68,  82,  83,  84,  85,  86,  255, 255,
    255, 79,  80,  77,  78,  59,  255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
};
i16 g_unk00641c78[] = {51, 23, 166, 165, 161, 17, 11, 28, 7, 3, 12, 1, 46, -1};

extern "C" int Collected(int id) {
    int area;
    int i;
    i16 *list;

    area = AreaFromMiniKitID(id);
    if (area != -1) {
        if (Game.area_save[area].minikit_complete) {
            return 1;
        }
    } else {
        area = Old_AreaFromMiniKitID(id);
        if (area != -1) {
            if (!Old_Game.missing && Old_Game.characters[area].unknown_0) {
                return 2;
            }
        } else {
            for (list = g_unk00641a88; *list != -1; list++) {
                if (*list == id) {
                    return 3;
                }
            }
            for (i = 0; i < 0x85; i++) {
                if (g_unk00641bf0[i] == id) {
                    if (!Old_Game.missing && (Old_Game.purchased[i / 32] & (1 << (i & 31)))) {
                        return 4;
                    }
                    return 0;
                }
            }
        }
    }
    return 0;
}

extern "C" int CollectIndex(COLLECT *collect, int id) {
    COLLECT_ITEM *item = collect->items;
    int i;

    for (i = 0; item->id != -1; i++, item++) {
        if (item->id == id) {
            return i;
        }
    }
    return -1;
}

extern "C" int AddToCollection(int id) {
    if (g_unk037135c0[id].collect_index == -1) {
        return 0;
    }
    if (Collected(id)) {
        return 0;
    }
    if (g_unk037135b8 == MAX_COLLECTED) {
        return 0;
    }
    g_unk00641a88[g_unk037135b8] = id;
    g_unk037135b8++;
    g_unk00641a88[g_unk037135b8] = -1;
    Game.character_unlocked_bits[id / 32] |= 1 << (id & 31);
    Game.character_purchased_bits[id / 32] |= 1 << (id & 31);
    return 1;
}

extern "C" void SetCollectionFromGameState(void) {
    unsigned int i;
    int count;

    g_unk037135b8 = 0;
    g_unk00641a88[0] = -1;
    for (i = 0; (int)i < MAX_CHARACTERS; i++) {
        if (Game.character_purchased_bits[i / 32] & (1 << (i & 31))) {
            AddToCollection(i);
        }
    }
    for (g_unk037135b8 = 0; g_unk037135b8 < MAX_COLLECTED; g_unk037135b8++) {
        if (g_unk00641a88[g_unk037135b8] == -1) {
            break;
        }
    }
}

extern "C" void SetCollectionGrid(COLLECT *collect) {
    g_unk00641bd4 = g_unk00641bd8;
    g_unk00641bbc = g_unk00641bc0;
    if (collect == &g_unk00641b98 && !Old_Game.missing && g_unk006439d2) {
        g_unk00641bd4 = g_unk00641bdc;
        g_unk00641bbc = g_unk00641bc4;
    }
}

extern "C" void DrawCollection(COLLECT *collect, float x, float y, float size, APICHARACTERMODELLIST *list, float alpha, int not_loaded) {
    float step_x = g_unk00641bc8 * size;
    float step_y = g_unk00641bcc * size;
    float icon_size = ICONSIZE * size;
    float left;
    float icon_x;
    float icon_y;
    float icon_alpha;
    int count;
    int columns;
    int rows;
    int row;
    int column;
    int index;
    int icon;
    int id;
    int listed;

    if (collect->items && !(Fade > -0.1f)) {
        if (!Old_Game.missing && g_unk006439d2) {
            count = collect->extra_count;
            columns = collect->extra_columns;
        } else {
            count = collect->grid_count;
            columns = collect->columns;
        }
        if (columns > 0 && count > 0) {
            if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            rows = count / columns + 1;
            icon_y = y - (rows - 1) * step_y * 0.5f;
            left = x - (columns - 1) * step_x * 0.5f;
            for (row = 0; row < rows; row++, icon_y += step_y) {
                icon_x = left;
                for (column = 0; column < columns; column++, icon_x += step_x) {
                    index = row * columns + column;
                    if (index < count) {
                        id = collect->items[index].id;
                        g_unk03724000[index].x = icon_x;
                        g_unk03724000[index].y = icon_y;
                        if (!(alpha <= 0.0f)) {
                            icon = 0x1c9;
                            icon_alpha = 1.0f;
                            if (list && InModelList(list, id, &listed)) {
                                if (not_loaded) {
                                    continue;
                                }
                                if (listed == 0) {
                                    icon = 0x1c7;
                                } else if (listed == 1) {
                                    icon = 0x1c5;
                                }
                                if (listed == 0 || listed == 1) {
                                    icon_alpha = NU_SIN_LUT((int)(g_unk036f60c8 * 65536.0f)) * 0.125f + 0.375f;
                                } else {
                                    icon_alpha = 0.25f;
                                }
                            }
                            if (!Collected(id)) {
                                icon_alpha = 0.25f;
                                id = -1;
                            }
                            icon_alpha *= alpha;
                            if (icon_alpha > 0.0f) {
                                DrawPlayerIcon(id, icon_x, icon_y, 0.002f, icon_size, icon, icon_alpha, icon_alpha, 1);
                            }
                        }
                    }
                }
            }
        }
    }
}

extern "C" void CollectAllCharacters(int first, int count) {
    COLLECT_ITEM *item = &MasterCollection.items[first];
    unsigned int bits = 32;
    int j;
    int i;

    for (i = 0; i < count; item++, i++) {
        if (item->id == -1) {
            break;
        }
        if (item->kind != 4 && !Collected(item->id)) {
            AddToCollection(item->id);
            Game.character_purchased_bits[item->id / 32] |= 1 << (item->id & 31);
        }
    }
    if (first + count > MasterCollection.count) {
        for (j = 0; j < 64; j++) {
            Game.character_shop_bits[(unsigned int)j / bits] |= (u64)1 << ((unsigned int)j % bits);
            if (WORLD->level_idx == 0xb0) {
                CharItems[j].unlocked = 1;
            }
        }
    }
    ReCalculateCompletionPoints();
}

extern "C" void RememberPlayerIDs(int force, int id1, int id2) {
    int ids[2];
    int collected;
    int i;

    if (VehicleArea || GAMEDEMO) {
        return;
    }
    if (!force && (!(WORLD->current_level->flags & 2) || (WORLD->current_level->flags & 0x60))) {
        return;
    }
    ids[0] = id1;
    ids[1] = id2;
    for (i = 0; i < 2; i++) {
        if (ids[i] != -1 && !(CDataList[ids[i]].model_flags & CHARACTER_MODEL_VEHICLE) && ids[i] != g_unk00641be0[i] &&
            (collected = Collected(ids[i])) != 0 && collected == 3 && ids[i] != 0xa2 && ids[i] != 0xa3 &&
            ids[i] != g_unk00641be0[(i - 1) & 1]) {
            g_unk00641be0[i] = ids[i];
        }
    }
    if (id1 != id2 && id1 == g_unk00641be0[1] && id2 == g_unk00641be0[0]) {
        i = g_unk00641be0[0];
        g_unk00641be0[0] = g_unk00641be0[1];
        g_unk00641be0[1] = i;
    }
}

extern "C" void MakeMapModelList(void) {
    g_unk03713550[0].character = g_unk00641be0[0];
    g_unk03713550[0].load = 1;
    g_unk03713550[1].character = g_unk00641be0[1];
    g_unk03713550[1].load = 1;
    g_unk03713550[2].character = -1;
    FreePlayPlayers[0] = g_unk00641be0[0];
    FreePlayPlayers[1] = g_unk00641be0[1];
    FreePlayPlayers[2] = -1;
}

static void LoadSingleCharacter(BGPROCINFO *proc) {
    APICHARACTERMODELLIST list[2];
    NUGSCN *scene;
    int i;

    list[0].model_id = g_unk00641be8;
    list[0].count = 1;
    list[1].model_id = -1;
    list[1].count = 0;
    append = 1;
    nopakfile = g_unk0063c9b8 == 0;
    APILoadCharacterModels(list, 0, &characterbuffer_ptr, characterbuffer_end, 1);
    LoadIconScenes((ICONLIST *)list, 0);
    scene = g_unk03713120[list[0].model_id];
    if (scene) {
        for (i = 0; i < 0x220; i++) {
            if (ObjectTable[i].scene == 2 && !NuSpecialExistsFn(&WORLD->level_objects[i].special)) {
                NuSpecialFind(g_unk03713120[list[0].model_id], &WORLD->level_objects[i].special, ObjectTable[i].name, 1);
            }
        }
    }
    g_unk00641bec = g_unk00641be8;
    g_unk00641be8 = -1;
}

extern "C" void UpdateCharacterLoad(void) {
    int ids[MAX_CHARACTERS];
    int menu = GetMenuID();
    int size;
    int index;
    int count;
    int i;

    if (WORLD->level_idx == 0xb0 && !GAMEDEMO && menu != 0xb && menu != 0x9 && menu != 0xd && menu != 0xe && menu != 0xf &&
        !g_unk0066a394 && g_unk0064c8e0 && g_unk00641be8 == -1 && g_unk00641bec == -1 && !bgGetProcActive()) {
        size = (0x3ff - (int)(-1048576.0f * (g_unk0064e2f0 * (1.0f / 7077888.0f)))) & ~0x3ff;
        if ((unsigned int)(characterbuffer_end.intaddr - characterbuffer_ptr.intaddr) >= (unsigned int)size) {
            count = 0;
            if (!APICharacterLoaded(0x10)) {
                ids[0] = 0x10;
                count = 1;
            } else if (!APICharacterLoaded(0xb2)) {
                ids[0] = 0xb2;
                count = 1;
            } else if (!APICharacterLoaded(0xa4)) {
                ids[0] = 0xa4;
                count = 1;
            } else if (!APICharacterLoaded(0xc5)) {
                ids[0] = 0xc5;
                count = 1;
            } else if (!APICharacterLoaded(0xa1)) {
                ids[0] = 0xa1;
                count = 1;
            } else {
                for (i = 0; i < MAX_CHARACTERS; i++) {
                    if (!(CDataList[i].model_flags & CHARACTER_MODEL_VEHICLE) && !APICharacterLoaded(i) && i != 0xa2 && i != 0xa3 &&
                        (index = g_unk037135c0[i].collect_index) != -1 && MasterCollection.items[index].kind != 4 && Collected(i)) {
                        ids[count++] = i;
                    }
                }
            }
            if (count > 0) {
                g_unk00641be8 = ids[count > 1 ? RANDOM(count) : 0];
                g_unk037134e0 = 0.0f;
                bgPostRequest(LoadSingleCharacter, NULL, NULL, NULL);
            }
        }
    }
}

extern "C" int CompletionCharacter(COLLECT_ITEM *item) {
    if (item->id == 0x12 || item->id == 0xca || item->id == 0xa2 || item->id == 0xa3) {
        return 0;
    }
    return item->kind != 4;
}

extern "C" int FindPlayerID(GAMEOBJECT *obj) {
    return obj->player_index;
}

extern "C" void CollectDemoCharacters(void) {
    i16 *id;

    for (id = g_unk00641c78; *id != -1; id++) {
        AddToCollection(*id);
    }
}

extern "C" int ActivePlayerInRange(NUVEC *position, float range, float *distance) {
    float dist;
    int i;

    for (i = 0; i < MAX_PLAYERS; i++) {
        if (Player[i] && (Player[i]->flags_1fc & 0x80)) {
            dist = NuVecDistSqr(&Player[i]->collision_position, position, NULL);
            if (dist < range) {
                if (distance) {
                    *distance = dist;
                }
                return 1;
            }
        }
    }
    return 0;
}

extern "C" int AvailableToPlayer(unsigned int flags, int variant, int unknown, int all) {
    int i;

    for (i = 0; i < MAX_PLAYERS; i++) {
        if (Player[i]) {
            if (flags) {
                if ((Player[i]->character_data->model_flags & flags) != flags) {
                    continue;
                }
                if (!all) {
                    return 1;
                }
            }
            if (variant != -1) {
                if (Player[i]->character_data->game_character->variant != variant) {
                    continue;
                }
                if (!all) {
                    return 1;
                }
            }
            if (unknown != 0) {
                if (Player[i]->helmet != unknown) {
                    continue;
                }
                if (!all) {
                    return 1;
                }
            }
            return 1;
        }
    }
    if (FreePlay || WORLD->level_idx == 0xb0) {
        for (i = 0; i < apicharsys->character_count; i++) {
            if (apicharsys->playermodelids[i] != -1 && ((g_unk037135c0[i].collect_index != -1 && Collected(i)) ||
                                                        (FreePlay && (g_unk037135c0[i].flags & 0x800) && g_unk006439e6))) {
                if (flags) {
                    if ((CDataList[i].model_flags & flags) != flags) {
                        continue;
                    }
                    if (!all) {
                        return 1;
                    }
                }
                if (variant != -1) {
                    if (g_unk037135c0[i].variant != variant) {
                        continue;
                    }
                    if (!all) {
                        return 1;
                    }
                }
                return 1;
            }
        }
    }
    return 0;
}

extern "C" GAMEOBJECT *GetOtherActivePlayer(GAMEOBJECT *obj) {
    GAMEOBJECT *other;

    if (obj == Player[0]) {
        other = Player[1];
    } else if (obj == Player[1]) {
        other = Player[0];
    } else {
        return NULL;
    }
    if (other && (other->flags_1fc & 0x80)) {
        return other;
    }
    return NULL;
}

extern "C" char *GetCharacterName(int id, GAMEOBJECT *obj) {
    if (obj) {
        if (obj->player.rider && obj->player.rider->character_data->name_id != -1) {
            id = obj->player.rider->id;
        } else {
            id = obj->id;
        }
    } else if (id == -1) {
        return TTab[1];
    }
    if (id == 0xa2 && Game.weirdo_named[0]) {
        return Game.weirdo_names[0];
    }
    if (id == 0xa3 && Game.weirdo_named[1]) {
        return Game.weirdo_names[1];
    }
    return TTab[CDataList[id].name_id];
}

extern "C" void ResetPlayerMoves(GAMEOBJECT *obj) {
    ResetPlayerPacket(&obj->player, obj->character_data);
    obj->movement_direction = v000;
    obj->player.hud_icon_timer = 0.0f;
    obj->player.input_toggle_hold_time = TOGGLEHOLDTIME;
    obj->flags_ef0 |= 0x10;
    ResetCharacterIdle(obj, 2, GetDefaultIdle(obj));
    if (obj->character_model->action_animations[1]) {
        ResetAnimPacket(&obj->anim_packet, 1);
        SetAnimTimeRandom(obj->character_model, &obj->anim_packet);
    } else {
        ResetAnimPacket(&obj->anim_packet, -1);
    }
    obj->previous_ground_flags = 0;
    obj->ground_flags = 0;
    SetGameObjectCharacterData(obj);
    obj->spawn_protection_timer = 0.0f;
    obj->vehicle_hit_timer = 0.0f;
    ResetCoinPacket(obj->player.coin_packet);
    obj->respawn_timer = 0.0f;
    obj->flags_1fc_word &= ~0x2000;
}

extern "C" void InitPlayerAI(GAMEOBJECT *obj) {
    unsigned char type;

    AutoSetAICapabilities(obj);
    obj->can_pull_levers = CanPullLevers(obj->id);
    obj->ai_packet.typemask = 0;
    obj->ai_packet.started_processing = 0;
    if (FreePlay && !(obj->flags_1f8 & 0x400)) {
        obj->ai_packet.typemask = ~(u64)0;
    } else if (LevelCharacterTypeIDFn) {
        type = LevelCharacterTypeIDFn(obj->character_data->name);
        if (type != 0xff) {
            if (type < 0x40) {
                obj->ai_packet.typemask = (u64)1 << type;
            } else {
                obj->ai_packet.typemask = ~(u64)0;
            }
        }
    }

    obj->run_speed_override = 1000000000.0f;
    obj->walk_speed_override = 1000000000.0f;
    obj->creature_set = 0;
    obj->doomed_escape_locator = NULL;
    obj->flags_ef0 &= ~0x63000327;
    obj->portal_flags &= ~0xff400076;
    obj->portal_flags |= 2;
    obj->flags_ef4 &= ~0x2d4;
    obj->gravity_height = 1000000000.0f;
    obj->scale_override = 1000000000.0f;
    obj->extra_layer_mask = 0;
    obj->ai_packet.move_range = DEFAULT_MOVE_RANGE;
    obj->ai_packet.move_range_returning = 0;
    if (obj->ai_packet.move_range > 0.0f) {
        obj->ai_packet.move_range_type = 1;
    } else {
        obj->ai_packet.move_range_type = 0;
    }
    obj->portal_flags &= ~0x8000;
    if (obj->character_data->model_flags & CHARACTER_MODEL_RESPAWN) {
        obj->portal_flags |= 0x10000;
    } else {
        obj->portal_flags &= ~0x10000;
    }
    obj->not_with_party = 0;
    obj->ai_packet.working_opponent_is_threat = 0;
    obj->ai_packet.been_spotted = 0;

    obj->ai_packet.working_nearest_opponent_range = 1000000000.0f;
    obj->ai_packet.working_opponent_rng = 1000000000.0f;
    obj->alert_target = NULL;
    obj->alert_timer = 0.0f;
    obj->ai_packet.nearest_opponent = NULL;
    obj->ai_packet.working_nearest_opponent = NULL;
    obj->ai_packet.opponent = NULL;
    obj->ai_packet.working_opponent = NULL;
    obj->ai_packet.knows_about = 0;
    obj->seen_opponents = 0;
    obj->opponent = 0;
    obj->last_attacker = NULL;
    obj->ai_packet.antinode_timer = 0.0f;
    obj->excluded_opponents = 0;
    obj->unknown_db0 = 0.0f;
    obj->portal_flags &= ~0xb20101;
    memset(obj->joint_overrides, 0, 2 * sizeof(obj->joint_overrides[0]));
    obj->joint_override_count = 0;
    obj->head_target = NULL;
    obj->ai_packet.dont_avoid_mask = 0;
    obj->collision_link = NULL;
    obj->collision_exclusion_mask = 0;
    if ((obj->character_data->model_flags & CHARACTER_MODEL_DONT_PUSH) && (obj->player_index == -1 || obj->player.rider)) {
        obj->flags_1fc_word |= 2;
    } else {
        obj->flags_1fc_word &= ~2;
    }
    if (obj->character_data->game_character->flags & 0x2000) {
        obj->flags_ef0 |= 0x10000000;
    } else {
        obj->flags_ef0 &= ~0x10000000;
    }
    obj->flags_1fc_word &= ~0x80800;
    obj->flags_ef0 &= ~0x80800000;
    if (WORLD->level_idx == 0x70 && obj->id == 0x82) {
        obj->flags_ef0 |= 0x80000;
    } else {
        obj->flags_ef0 &= ~0x80000;
    }
    ResetPlayerAI(obj);
}

extern "C" void ResetPlayer(GAMEOBJECT *obj, int move, NUVEC *position, int on_surface) {
    float height;

    if (obj == NULL) {
        return;
    }
    if (move) {
        if (position == NULL) {
            obj->position = *PlayerStartPos(obj);
        } else {
            obj->position = *position;
        }
        ResetPlayerMoves(obj);
        obj->initial_position = obj->position;
        obj->collision_position = obj->position;
        plr_lastpos = obj->collision_position;
        obj->start_position = obj->collision_position;
        obj->velocity = v000;
        GetTopBot(obj);
        GameObjectDimensions(obj);
        obj->player.origin_joint_was_ready = 0;
        obj->use_model_origin = 0;
        obj->origin_joint_ready = 0;
        GameObjectOrigin(obj);
        ResetRumble(&obj->player.pad->rumble);
        ResetLights(&obj->position, &obj->lighting_packet);
        obj->sock_position.sock_index = -1;
        obj->sock_position.segment = -1;
        if (WORLD->sock_sys != NULL) {
            if (Door_NextSock != -1 && WORLD->sock_sys->socks[Door_NextSock].valid) {
                complexsockposition_forcesock = Door_NextSock;
                movegamecamera_forcesock = Door_NextSock;
            }
            ComplexSockPosition(WORLD->sock_sys, &obj->position, obj->sock_position.sock_index, obj->sock_position.segment,
                                &obj->sock_position);
            ComplexSockAngles(&obj->player.sock_angles);
        }
        PlayerStartYRot(obj);
        NuVecRotateYValZ(&obj->facing_direction, 1.0f, obj->movement_angle);
        obj->model_draw_result = 1;
        obj->player.origin_joint_was_ready = 0;
        obj->use_model_origin = 0;
        obj->origin_joint_ready = 0;
        obj->flags_ef0 &= ~0x408000;
        obj->contact_count = 0;
        InitPlayerShadow(obj);
        height = GetHoverPosY(obj);
        if (on_surface && !(obj->character_data->model_flags & CHARACTER_MODEL_VEHICLE)) {
            SetPlayerOnSurface(obj, 0);
        } else if (height != NO_TERRAIN) {
            obj->position.y = height;
            obj->initial_position = obj->position;
            obj->collision_position = obj->position;
            plr_lastpos = obj->collision_position;
            obj->start_position = obj->collision_position;
        }
        ResetForceLineOfSight(obj);
        PortalCreature(obj, 1, 1, -1);
        if ((ResetBits & 2) || obj->dead) {
            obj->current_hp = 4;
            if (obj->max_hitpoints < 4) {
                obj->current_hp = obj->max_hitpoints;
            }
            obj->player.saved_hitpoints = 4;
        }
        if (ResetBits & 8) {
            if (g_unk037134e8[obj->player_index]) {
                obj->player.jump_variant_state = 1;
            }
            obj->player.saved_hitpoints = g_unk03713540[obj->player_index];
        }
        ResetPlayerAI(obj);
        obj->last_safe_position = obj->position;
        obj->ai_update_position = obj->position;
        if (obj->character_data->model_flags & CHARACTER_MODEL_VEHICLE) {
            obj->player.in_narrow_socket = InNarrowSock(obj);
            obj->player.speed_boost = GetVehicleSpeedMul(obj, 0.0f);
        } else {
            obj->player.speed_boost = 0.0f;
        }
        if (obj->player.speed_boost > 0.0f) {
            obj->velocity.x = NU_SIN_LUT(obj->facing_angle) * obj->player.speed_boost;
            obj->velocity.z = NU_COS_LUT(obj->facing_angle) * obj->player.speed_boost;
        }
    } else {
        obj->player.speed_boost = 0.0f;
    }
    obj->collision_scale = 1.0f;
    obj->flags_1f8 |= 0x100;
    obj->flags_1fc_word &= 0xfffdfa83;
    obj->dead = 0;
    obj->invulnerable_timer = 0.0f;
    obj->player.wall_run_state = 0;
    obj->player.keep_time = 0.0f;
    obj->effect_flags = 0;
    obj->flags_1f8 ^= 0x100;
    obj->player.unknown_5c8[3] = 1.0f;
    obj->flags_ef0 |= 0x10;
    obj->previous_floor_height = NO_TERRAIN;
    obj->player.hover_blend = 0.0f;
    obj->offscreen_time = 0.0f;
}

extern "C" int NewPlayerCharacter(GAMEOBJECT *obj, int id, int old_id) {
    AIPATHINFO pathinfo;
    NUVEC velocity;
    AILOCATOR *escape_locator;
    int stuck_cnx_flags;
    int route_frame_state;
    int context;
    int vehicle;
    int lean;
    int hitpoints;
    int max_hitpoints;
    unsigned int flag;
    unsigned int keep;
    unsigned char current_route;
    unsigned char next_route;
    int moved;

    if (id == old_id || id < 0 || id >= MAX_CHARACTERS || apicharsys->playermodelids[id] == -1) {
        return 0;
    }
    if (!VehicleArea) {
        AddGameDebris(WORLD->game_debris_sys, 0x59, &obj->collision_position);
    }
    context = obj->player.character_context;
    lean = obj->player.movement_lean_angle;
    vehicle = obj->character_data->model_flags & CHARACTER_MODEL_VEHICLE;
    LoseHelmet(obj, 0, 1);
    DestroySnakeBody(obj);
    obj->id = id;
    obj->character_model = &apicharsys->models[apicharsys->playermodelids[id]];
    obj->character_data = &apicharsys->char_data[id];
    velocity = obj->velocity;
    hitpoints = obj->current_hp;
    max_hitpoints = obj->max_hitpoints;
    escape_locator = obj->doomed_escape_locator;
    flag = obj->flags_1fc_bit_13;
    keep = obj->flags_ef0_bit_18;
    current_route = obj->ai_packet.current_route;
    next_route = obj->ai_packet.next_route;
    pathinfo = obj->ai_packet.pathinfo;
    route_frame_state = obj->route_frame_state;
    stuck_cnx_flags = obj->ai_packet.stuck_cnx_flags;
    InitPlayerAI(obj);
    obj->flags_ef0_bit_18 = keep;
    obj->doomed_escape_locator = escape_locator;
    obj->ai_packet.current_route = current_route;
    obj->ai_packet.next_route = next_route;
    obj->ai_packet.pathinfo = pathinfo;
    obj->route_frame_state = route_frame_state;
    obj->ai_packet.stuck_cnx_flags = stuck_cnx_flags;
    obj->collision_scale = 1.0f;
    obj->layer_mask = obj->character_data->game_character->layer_mask;
    obj->player.shield_hitpoints = obj->character_data->game_character->shield_hitpoints;
    obj->player.saved_hitpoints = 4;
    ClearPlayerContext(obj, 1);
    ResetPlayerMoves(obj);
    SetGameObjectCharacterData(obj);
    ResetAnimPacket(&obj->anim_packet, -1);
    ResetPlayerContexts(&obj->player);
    GetTopBot(obj);
    GameObjectDimensions(obj);
    obj->player.hud_icon_timer = 2.0f;
    obj->player.input_toggle_hold_time = TOGGLEHOLDTIME;
    obj->flags_ef0 |= 0x10;
    InitPlayerShadow(obj);
    moved = SetPlayerOnSurface(obj, old_id == 0x5 || old_id == 0xde ? 2 : 1);
    ResetForceLineOfSight(obj);
    obj->flags_ef0 &= ~0x10000;
    obj->camera_blocked_time = 0.0f;
    obj->current_hp = hitpoints;
    obj->max_hitpoints = max_hitpoints;
    obj->flags_1fc_bit_13 = flag;
    if (obj->player.flags_e20 & 0x80000) {
        obj->player.weapon_scale = 1.0f;
    } else {
        obj->player.weapon_scale = 0.0f;
    }
    obj->player.weapon_draw_state = 0;
    if (!moved) {
        obj->velocity.y = velocity.y;
    } else {
        obj->player.ground_contact_grace_timer = ALLOWJUMPTIME;
    }
    if (context == 0x34 && StartSlide(obj, 0)) {
        obj->velocity.x = velocity.x;
        obj->velocity.z = velocity.z;
    }
    if (obj->velocity.y == 0.0f) {
        obj->velocity.y = -0.1f;
    }
    if (vehicle && (obj->character_data->model_flags & CHARACTER_MODEL_VEHICLE)) {
        obj->player.movement_lean_angle = lean;
    }
    obj->view_distance = apicharsys->char_data[obj->id].game_character->viewdistance;
    obj->hear_distance = apicharsys->char_data[obj->id].game_character->heardistance;
    obj->max_view_height = apicharsys->char_data[obj->id].game_character->maxviewheight;
    obj->min_view_height = apicharsys->char_data[obj->id].game_character->minviewheight;
    obj->flags_ef4_bit_8 = obj->character_data->game_character->flags >> 17;
    if (obj->id == 0xa4) {
        MOSEISLEYCITIZEN_Set(obj);
    } else if (obj->id == 0xc5) {
        CANTINAALIEN_Set(obj);
    } else if (obj->id == 0xe8) {
        CLOUDCITYCITIZEN_Set(obj);
    }
    SetTransparentFlag(obj);
    return 1;
}

extern "C" void ResetAICreature(GAMEOBJECT *obj, AISYS *aisys) {
    AICREATURE *creature;
    AIPATHINFO *pathinfo;
    AIROW *row;
    NUVEC offset;
    int yrot;

    if (!obj) {
        return;
    }
    ResetCode(obj);
    if (!aisys) {
        return;
    }
    InitPlayerAI(obj);
    ResetPlayerMoves(obj);
    ClearPlayerContext(obj, 1);
    ResetPlayerContexts(&obj->player);
    obj->current_hp = obj->max_hitpoints = obj->character_data->game_character->hitpoints;
    obj->player.shield_hitpoints = obj->character_data->game_character->shield_hitpoints;
    obj->player.saved_hitpoints = 4;
    creature = &aisys->creatures[obj->ai_packet.creatdataix];
    obj->creature_set = creature->set;
    if (creature->flags & 1) {
        obj->ai_packet.flags |= 0x80;
    } else {
        obj->ai_packet.flags &= ~0x80;
    }
    obj->ai_packet.flags &= ~0x40000;
    obj->view_distance = creature->viewdistance;
    obj->hear_distance = creature->heardistance;
    obj->max_view_height = creature->maxviewheight;
    obj->min_view_height = creature->minviewheight;
    offset.x = (obj->ai_packet.column + 1) / 2 * creature->xspacing;
    if (obj->ai_packet.column & 1) {
        offset.x = -offset.x;
    }
    offset.y = 0.0f;
    offset.z = -(obj->ai_packet.row * creature->zspacing);
    if (obj->ai_packet.n_times_spawned && obj->ai_packet.respawn_locator) {
        yrot = obj->ai_packet.respawn_locator->roty;
        NuVecRotateY(&offset, &offset, yrot);
        NuVecAdd(&obj->position, &offset, &obj->ai_packet.respawn_locator->pos);
        pathinfo = &obj->ai_packet.respawn_locator->pathinfo;
        obj->ai_packet.respawn_locator = NULL;
    } else {
        yrot = creature->roty;
        NuVecRotateY(&offset, &offset, yrot);
        NuVecAdd(&obj->position, &offset, &creature->pos);
        pathinfo = &creature->pathinfo;
    }
    obj->initial_position = obj->position;
    obj->collision_position = obj->position;
    plr_lastpos = obj->collision_position;
    obj->start_position = obj->collision_position;
    obj->velocity = v000;
    InitPlayerShadow(obj);
    SetPlayerOnSurface(obj, 0);
    obj->movement_facing_angle = obj->facing_angle = obj->movement_angle = yrot;
    NuVecRotateYValZ(&obj->facing_direction, 1.0f, (u16)yrot);
    AISysCharacterSetPath(&obj->ai_packet, pathinfo->path);
    AISysCharacterSetPathCnx(&obj->ai_packet, &obj->position, pathinfo->cnx, pathinfo->dir);
    obj->dead = 0;
    AIScriptProcessorInit(WORLD->ai_sys, &obj->ai_packet, &obj->ai_packet.processor, creature, creature->scriptname, NULL, 1, NULL, NULL);
    obj->ai_packet.insidenodeix = -1;
    obj->ai_packet.current_route = 0xff;
    obj->ai_packet.next_route = 0;
    AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)obj, &obj->ai_packet, 0xff, (signed char)obj->ground_flags);
    ResetAnimPacket(&obj->anim_packet, 1);
    SetAnimTimeRandom(obj->character_model, &obj->anim_packet);
    obj->ai_packet.goalp = obj->position;
    obj->ai_packet.goalr = 0.0f;
    obj->ai_packet.jumptonode = NULL;
    obj->helper_type = 0;
    obj->helper_wait = 0;
    obj->special_move_timer = 0.0f;
    obj->ai_packet.commander = 0;
    PortalCreature(obj, 1, 1, -1);
    obj->flags_1fc_word |= 0x1000;
    obj->ai_packet.n_times_spawned++;
    obj->ai_packet.state = 2;
    if (obj->ai_packet.group) {
        obj->ai_packet.group->alive |= (u64)1 << obj->ai_packet.groupix;
        row = &obj->ai_packet.group->rows[obj->ai_packet.row];
        row->alive |= (u64)1 << (obj->ai_packet.groupix - creature->nacross * obj->ai_packet.row);
        if (obj->ai_packet.column == 0) {
            row->p = obj->position;
            row->pathinfo = obj->ai_packet.pathinfo;
            row->roty = obj->movement_angle;
            row->turning = 0;
            row->nextcnx = NULL;
        }
    }
    obj->last_safe_position = obj->position;
    obj->ai_update_position = obj->position;
    if ((obj->character_data->model_flags & CHARACTER_MODEL_ONLY_ACTIVE_WHEN_TAKEN_OVER) && obj->character_model->action_animations[0x43]) {
        obj->player.character_context = 0x18;
        obj->player.context_animation = 0x43;
        obj->player.context_timer = 1000000000.0f;
        ResetAnimPacket(&obj->anim_packet, 0x43);
    }
}

extern "C" void ResetAICreatures(AISYS *aisys) {
    AICREATURE *creature;
    GAMEOBJECT *obj;
    int i;

    if (aisys && !aisys->done_reset) {
        aisys->done_reset = 1;
        obj = Obj;
        for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
            if ((obj->flags_1fc_word & 1) && (obj->flags_1f8 & 0x400)) {
                obj->flags_1fc_word &= ~0x1000;
                if (WORLD->level_progress && (WORLD->level_progress->disabled_ai_objects & ((u64)1 << i))) {
                    obj->dead = 1;
                } else {
                    creature = &aisys->creatures[obj->ai_packet.creatdataix];
                    obj->ai_packet.n_times_spawned = 0;
                    obj->ai_packet.state = 0;
                    AIScriptProcessorInit(WORLD->ai_sys, &obj->ai_packet, &obj->ai_packet.processor, creature, creature->scriptname,
                                          "InActive", 1, NULL, NULL);
                    if (obj->ai_packet.processor.aistate && obj->ai_packet.processor.aistate->name &&
                        NuStrICmp(obj->ai_packet.processor.aistate->name, "InActive") == 0) {
                        creature->activate_type = 2;
                    }
                    if (creature->activate_type != 0) {
                        continue;
                    }
                    if (Game.difficulty >= creature->activate_difficulty) {
                        if (creature->ngroup > 1 && creature->stagger_start > 0.0f && obj->ai_packet.groupix) {
                            obj->ai_packet.spawn_timer = obj->ai_packet.groupix * creature->stagger_start;
                            obj->ai_packet.state = 1;
                        } else {
                            ResetAICreature(obj, aisys);
                        }
                        continue;
                    }
                }
                obj->ai_packet.state = 4;
            }
        }
    }
}

extern "C" GAMEOBJECT *AddCreature(int id, int takeover) {
    GAMEOBJECT *obj;
    NUVEC position;
    float mover;
    int i;

    g_unk00661b88 = 0;
    if (id < 0) {
        return NULL;
    }
    if (id >= MAX_CHARACTERS) {
        return NULL;
    }
    if (apicharsys->playermodelids[id] == -1) {
        return NULL;
    }
    obj = AddGameObject();
    if (!obj) {
        return NULL;
    }
    obj->character_data = &apicharsys->char_data[id];
    obj->layer_mask = obj->character_data->game_character->layer_mask;
    obj->flags_1f8 = 0;
    obj->level_object_index = -1;
    memset(&obj->player, 0, sizeof(obj->player));
    obj->player_index = -1;
    position = *PlayerStartPos(obj);
    obj->flags_1f8 |= 2;
    if (takeover) {
        obj->flags_1f8 |= 0x4000;
    }
    obj->flags_1f8 |= 0x40;
    obj->player.pad = NULL;
    for (i = 0; i < 64; i++) {
        if (!(GamePad[i].runtime_flags & 1)) {
            obj->player.pad = &GamePad[i];
            GamePad[i].runtime_flags |= 1;
            break;
        }
    }
    obj->player.pad->input_mode = 1;
    if (WORLD->level_idx == 0xb0 && !obj->character_data->game_character->hitpoints) {
        obj->max_hitpoints = 1;
    } else {
        obj->max_hitpoints = obj->character_data->game_character->hitpoints;
    }
    obj->current_hp = obj->max_hitpoints;
    ResetPlayerPacket(&obj->player, obj->character_data);
    obj->movement_direction = v000;
    obj->player.shield_hitpoints = obj->character_data->game_character->shield_hitpoints;
    obj->player.saved_hitpoints = 4;
    obj->id = id;
    obj->character_model = &apicharsys->models[apicharsys->playermodelids[id]];
    obj->ai_packet.creatdataix = 0xff;
    SetGameObjectCharacterData(obj);
    obj->position = position;
    obj->collision_position = obj->initial_position = obj->start_position = position;
    obj->death_delay = 0.5f;
    GetTopBot(obj);
    GameObjectDimensions(obj);
    obj->anim_packet.animation_index = 1;
    if (obj->character_model && !obj->character_model->action_animations[1]) {
        for (i = 0; i < MAX_CHARACTER_ANIMS; i++) {
            if (obj->character_model->action_animations[i]) {
                break;
            }
        }
        if (i < MAX_CHARACTER_ANIMS) {
            obj->anim_packet.animation_index = i;
        }
    }
    ResetAnimPacket(&obj->anim_packet, obj->anim_packet.animation_index);
    ResetCharacterIdle(obj, 2, GetDefaultIdle(obj));
    ResetLights(&obj->position, &obj->lighting_packet);
    mover = g_unk00640ff8;
    if (id == 0x3c) {
        mover += obj->character_data->game_character->unknown_058;
    } else {
        mover += obj->bounds_radius;
    }
    obj->ai_packet.mover = mover;
    GameObjectOrigin(obj);
    obj->last_safe_position = obj->position;
    obj->ai_update_position = obj->position;
    obj->flags_ef4_bit_8 = obj->character_data->game_character->flags >> 17;
    if (obj->id == 0xa4) {
        MOSEISLEYCITIZEN_Set(obj);
    } else if (obj->id == 0xc5) {
        CANTINAALIEN_Set(obj);
    } else if (obj->id == 0xe8) {
        CLOUDCITYCITIZEN_Set(obj);
    }
    SetTransparentFlag(obj);
    return obj;
}

/* Changes the character of a player in free play: the next or the last one of the list that it may be. */
extern "C" void TogglePlayerCharacter(GAMEOBJECT *obj, int direction, int sound) {
    float hold_time = obj->player.input_toggle_hold_time;
    GAMEPAD *pad;
    int old_id;
    int left;
    int right;
    int right_mask;
    int index;
    int attempts;
    int allowed;
    int id;
    int area;
    int i;

    g_unk00661b8c = 0;
    if (Fade != -0.1f || (CInfo[obj->player.character_context].flags & 0x100) || obj->player.takeover_source != NULL ||
        WORLD->area_index == 0x1c || !FreePlay) {
        return;
    }
    if ((MiniCutCam && (obj->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE) && !(obj->flags_1fc_word & 0x100)) || obj->dead ||
        obj->player.pad == ViewCamGetGamePad() || obj->player.character_context == 15 || obj->player.character_context == 32 ||
        obj->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER || obj->player.character_context == CONTEXT_EATEN ||
        obj->player.takeover_source != NULL || obj->player.character_context == 62) {
        obj->player.input_toggle_hold_time = TOGGLEHOLDTIME;
        return;
    }
    old_id = obj->id;
    pad = obj->player.pad;
    if (direction != 0) {
        left = 0;
        if (direction <= 1) {
            left = 1;
        }
    } else {
        right_mask = 10;
        if (g_unk0066a384) {
            right_mask = 2;
        }
        left = pad->buttons_pressed & 5;
        right = pad->buttons_pressed & right_mask;
        if (left && right) {
            left = right = 0;
        }
        if (!left && !right && (obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
            left = pad->buttons_held & 5;
            right = pad->buttons_held & right_mask;
            if (left && right) {
                left = right = 0;
            }
            if (!left && !right) {
                obj->player.input_toggle_hold_time = TOGGLEHOLDTIME;
            } else {
                obj->player.input_toggle_hold_time -= FRAMETIME;
                if (obj->player.input_toggle_hold_time <= 0.0f) {
                    obj->player.input_toggle_hold_time = g_unk00641000;
                } else {
                    left = right = 0;
                }
            }
        }
        hold_time = obj->player.input_toggle_hold_time;
        if (!left && !right) {
            return;
        }
    }
    for (index = 0; index < apicharsys->loaded_model_count; index++) {
        if (obj->id == apicharsys->models[index].model_id) {
            break;
        }
    }
    if (index >= apicharsys->loaded_model_count) {
        return;
    }
    allowed = 0;
    attempts = 0;
    do {
        if (left) {
            index--;
            if (index == -1) {
                index = apicharsys->loaded_model_count - 1;
            }
        } else {
            index++;
            if (index == apicharsys->loaded_model_count) {
                index = 0;
            }
        }
        id = apicharsys->models[index].model_id;
        attempts++;
        if (CDataList[id].move_fn == Move_DEFAULT) {
            continue;
        }
        if (VehicleArea) {
            if (!(CDataList[id].model_flags & CHARACTER_MODEL_VEHICLE) &&
                (!BonusArea || !(CDataList[id].model_flags & CHARACTER_MODEL_MINIKIT))) {
                continue;
            }
            if (BonusArea) {
                area = AreaFromMiniKitID(id);
                if (area != -1) {
                    if (!Game.area_save[area].minikit_complete) {
                        continue;
                    }
                } else {
                    if (id >= 0x69 && id <= 0x79 && (area = Old_AreaFromMiniKitID(id)) != -1) {
                        if (!Old_Game.characters[area].unknown_0) {
                            continue;
                        }
                    } else {
                        continue;
                    }
                }
            }
        } else if ((CDataList[id].model_flags & CHARACTER_MODEL_VEHICLE) || (g_unk037135c0[id].flags & CHARACTER_GAME_CAN_TAKE_OVER)) {
            continue;
        }
        if (!BonusArea || !VehicleArea) {
            if (g_unk037135c0[id].flags & CHARACTER_GAME_EXTRA_TOGGLE) {
                if (!(obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                    continue;
                }
                if (!g_unk006439e6 && (!GAMEDEMO || id != 0xa1)) {
                    continue;
                }
            } else {
                int collected = g_unk037135c0[id].collect_index != -1;
                if (!(obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && !collected) {
                    continue;
                }
                if (!collected || !Collected(id)) {
                    continue;
                }
            }
        }
        if (GAMEDEMO) {
            int found = 0;

            i = 0;
            while (!found && i < 3) {
                if (id == DemoCoinTriggerID[i]) {
                    found = 1;
                } else {
                    i++;
                }
            }
            if (found && DemoCoinTrigger <= i) {
                continue;
            }
        }
        if (obj->floor_height != NO_TERRAIN && obj->roof_height != NO_TERRAIN && obj->character_data->move_fn != Move_DEFAULT &&
            CDataList[id].top - CDataList[id].bottom >= obj->roof_height - obj->floor_height) {
            PlaySfx("MenuNoEntry", &obj->collision_position);
            continue;
        }
        if (!(obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && id == 0x3c) {
            continue;
        }
        allowed = 1;
    } while (attempts <= apicharsys->loaded_model_count && !allowed && id != obj->id);
    if (attempts >= apicharsys->loaded_model_count) {
        return;
    }
    if (obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) {
        Done_AnyToggle = 1;
        if (!VehicleArea) {
            GameCam_Blend(GameCam, 1.0f, 0.0f, 1);
        }
    }
    NewPlayerCharacter(obj, id, old_id);
    RememberPlayerIDs(0, Player[0] ? Player[0]->id : -1, Player[1] ? Player[1]->id : -1);
    obj->player.input_toggle_hold_time = hold_time;
    if (sound) {
        PlaySfx("ToggleChar", &obj->collision_position);
    }
}

/* Draws a character, over an ice block or with a shadow where it needs one. Gives 0 when it is off the screen. */
extern "C" int GameDrawCharacterModel(CHARACTER_MODEL_LAYERS *model, ANIMPACKET *packet, NUMTX *mtx, NUMTX *secondary, NUMTX *tertiary,
                                      NUMTX *locators, GAMEOBJECT *obj, unsigned int layers) {
    NUMTX joints[256];
    NUMTX scaled_mtx;
    NUMTX scaled_tertiary;
    NUMTX object_mtx;
    NUVEC scale;
    int complex_shadow;
    int drawn;
    int alpha;
    float radius;
    float opacity;
    int i;

    if (obj != NULL && obj->id == 0x31 && g_unk00643a4a && WORLD->level_objects[0x5a].active) {
        object_mtx = *mtx;
        NuSpecialDrawAt(&WORLD->level_objects[0x5a].special, &object_mtx);
        if (!NuRndrFxItemsDisabled() && tertiary != NULL) {
            object_mtx = *tertiary;
            NuRndrStartReflectionRender(0);
            NuSpecialDrawAt(&WORLD->level_objects[0x5a].special, &object_mtx);
            NuRndrEndReflectionRender();
        }
        scaled_mtx = *mtx;
        scale.x = scale.y = scale.z = 0.5f;
        mtx = &scaled_mtx;
        NuMtxPreScale(mtx, &scale);
        if (tertiary != NULL) {
            scaled_tertiary = *tertiary;
            tertiary = &scaled_tertiary;
            NuMtxPreScale(tertiary, &scale);
        }
    }
    complex_shadow = 0;
    if (obj != NULL && (obj->character_data->model_flags & CHARACTER_MODEL_COMPLEX_SHADOW)) {
        if (!(obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && obj->id != 0x31 &&
            (WORLD->level_idx == 0x98 || WORLD->level_idx == 0x56 || WORLD->level_idx == 0x57 || WORLD->level_idx == 0x59)) {
            model->hierarchy->shadowoff = 1;
        } else {
            model->hierarchy->shadowoff = 0;
            if (tertiary != NULL) {
                ConfigureComplexShadow(obj);
                complex_shadow = 1;
            }
        }
    } else {
        model->hierarchy->shadowoff = 1;
    }
    drawcharactermodel_keepmergeaction = casting_shadowmap;
    drawn = APIDrawCharacterModel(model, obj != NULL ? obj->character_data : NULL, packet, mtx, secondary, tertiary, NULL, locators, obj,
                                  layers, obj != NULL ? obj->joint_overrides : NULL, obj != NULL ? obj->joint_override_count : 0, Paused,
                                  FRAMETIME, joints, NULL, WORLD->game_debris_sys);
    if (!drawn) {
        if (obj != NULL && locators != NULL) {
            for (i = 0; i < MAX_LOCATORS; i++) {
                if (model->points_of_interest[i] != NULL) {
                    locators[i] = obj->transform;
                    *(NUVEC *)&locators[i]._30 = obj->collision_position;
                }
            }
        }
    } else if ((obj == NULL || (!(obj->flags_ef0 & 0x800000) && !(obj->character_data->model_flags & CHARACTER_MODEL_COMPLEX_SHADOW))) &&
               secondary != NULL && obj != NULL) {
        if (WORLD->current_level->blob_shadow_alpha > 0 && obj->shadow_opacity > 0.0f && obj->surface_normal.y > 0.0f &&
            (obj->water_height == -1.0f || !(g_unk00645730[obj->ground_layer].flags & 1))) {
            if (obj->id == 0x27 && WORLD->level_objects[0x5c].active) {
                object_mtx = *secondary;
                opacity = obj->shadow_opacity * obj->surface_normal.y;
                opacity = (NU_SIN_LUT_F(65536.0f * (NuFmod(GameTimer.time_elapsed_mod_seconds, 0.5f) / 0.5f)) * 0.2f + 0.8f) * opacity;
                NuSpecialDrawAtAlpha(&WORLD->level_objects[0x5c].special, &object_mtx, opacity);
            } else {
                if (obj->character_data->game_character->blob_shadow_alpha < 255) {
                    alpha = obj->character_data->game_character->blob_shadow_alpha;
                } else {
                    alpha = WORLD->current_level->blob_shadow_alpha;
                }
                if (alpha > 0) {
                    radius = obj->character_data->game_character->shadow_radius < 99.0f ? obj->character_data->game_character->shadow_radius
                                                                                        : obj->character_data->collision_radius;
                    if (radius > 0.0f) {
                        radius = DropInOutScale(obj) * radius;
                        NuRndrAddShadow((NUVEC *)&secondary->_30, obj->origin_scale * radius,
                                        (int)(alpha * obj->shadow_opacity * obj->surface_normal.y), obj->shadow_pitch, 0, obj->shadow_roll);
                    }
                }
            }
        }
    }
    if (complex_shadow) {
        ConfigureComplexShadow(NULL);
    }
    return drawn;
}

/* Works out where to draw each character, its reflection and its shadow. */
extern "C" int DrawGameObjectsProcess(int unknown) {
    GAMEOBJECT *obj = Obj;
    NUVEC position;
    NUVEC scale;
    NUMTX mtx;
    NUMTX rotation;
    NUMTX reflection;
    NUMTX shadow;
    float drop_scale;
    int angle;
    int i;

    for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
        obj->flags_1f8 |= 0x800;
        if (!(obj->flags_1fc_word & APIOBJECT_FLAG_IN_USE) || !(obj->flags_1fc_word & APIOBJECT_FLAG_CHARACTER)) {
            continue;
        }
        obj->player.origin_joint_was_ready = obj->origin_joint_ready;
        obj->origin_joint_ready = 0;
        obj->player.locators_updated = 0;
        if (obj->dead && (obj->invulnerable_timer > 0.0f || obj->death_delay == 0.0f)) {
            continue;
        }
        if ((obj->player.flags_e20 & 0x40) && obj->player.character_context != 0x24 && obj->player.character_context != 0x25) {
            continue;
        }
        if (obj->player.character_context == 0xf && obj->player.context_phase == 1) {
            continue;
        }
        if (obj->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER || obj->player.character_context == CONTEXT_EATEN) {
            continue;
        }
        position.x = obj->position.x;
        position.y = obj->position.y;
        if (obj->flags_1f8 & 0x100) {
            position.y += obj->character_bottom * obj->origin_scale;
        }
        position.z = obj->position.z;
        obj->previous_model_draw_result = obj->model_draw_result;
        obj->model_draw_result = 1;
        scale.x = obj->origin_scale;
        drop_scale = DropInOutScale(obj);
        scale.x *= drop_scale;
        scale.y = scale.z = scale.x;
        NuMtxSetScale(&mtx, &scale);
        switch ((unsigned char)obj->movement_mode) {
            case 0:
                VuMtxSetRotationY(&rotation, 0x8000);
                if (obj->pitch_angle) {
                    VuMtxRotateX(&rotation, obj->pitch_angle);
                }
                angle = obj->movement_angle;
                if (angle != 0) {
                    VuMtxRotateY(&rotation, angle);
                }
                if (obj->roll_angle) {
                    VuMtxRotateZ(&rotation, obj->roll_angle);
                }
                NuMtxMulVU0(&mtx, &mtx, &rotation);
                NuMtxTranslate(&mtx, &position);
                break;
            case 1:
                VuMtxSetRotationY(&rotation, obj->movement_angle + 0x8000);
                if (obj->pitch_angle) {
                    VuMtxRotateX(&rotation, obj->pitch_angle);
                }
                if (obj->roll_angle) {
                    VuMtxRotateZ(&rotation, obj->roll_angle);
                }
                NuMtxMulVU0(&mtx, &mtx, &rotation);
                NuMtxTranslate(&mtx, &position);
                break;
            case 3:
                VuMtxSetRotationY(&rotation, 0x8000);
                if (obj->roll_angle) {
                    VuMtxRotateZ(&rotation, obj->roll_angle);
                }
                if (obj->pitch_angle) {
                    VuMtxRotateX(&rotation, obj->pitch_angle);
                }
                angle = obj->movement_angle;
                if (angle != 0) {
                    VuMtxRotateY(&rotation, angle);
                }
                NuMtxMulVU0(&mtx, &mtx, &rotation);
                NuMtxTranslate(&mtx, &position);
                break;
            case 4:
                mtx = obj->transform;
                NuMtxPreScale(&mtx, &scale);
                break;
            default:
            case 2:
                VuMtxSetRotationY(&rotation, obj->movement_angle + 0x8000);
                if (obj->roll_angle) {
                    VuMtxRotateZ(&rotation, obj->roll_angle);
                }
                if (obj->pitch_angle) {
                    VuMtxRotateX(&rotation, obj->pitch_angle);
                }
                NuMtxMulVU0(&mtx, &mtx, &rotation);
                NuMtxTranslate(&mtx, &position);
                break;
        }
        if (obj->player.movement_lean_angle) {
            NuMtxPreRotateZ(&mtx, obj->player.movement_lean_angle);
        }
        if (obj->player.secondary_lean_angle) {
            NuMtxPreRotateX(&mtx, obj->player.secondary_lean_angle);
        }
        if (obj->player.tertiary_lean_angle) {
            NuMtxPreRotateY(&mtx, obj->player.tertiary_lean_angle);
        }
        ApplyExtraRotation(obj, &mtx);
        if (obj->movement_mode != 4 && (obj->player.character_context == 0x24 || obj->player.character_context == 0x25)) {
            NUVEC displacement;
            float offset;

            offset = obj->character_data->model_scale * obj->character_data->collision_radius * 7.5f;
            if (obj->player.character_context == 0x24) {
                offset = (1.0f - drop_scale) * offset;
            } else {
                offset = -((1.0f - drop_scale) * offset);
            }
            NuVecMtxTransform(&displacement, &v001, &rotation);
            NuVecScale(&displacement, &displacement, offset);
            NuVecAdd((NUVEC *)&mtx._30, (NUVEC *)&mtx._30, &displacement);
        }
        if (obj->use_model_origin < 2 && (obj->id == 0xa0 || obj->id == 0xe1 || obj->id == 0x2a)) {
            mtx._31 += obj->character_bottom * obj->origin_scale;
        }
        obj->transform = mtx;
        if (obj->in_portal && !RoomVisible[obj->portal_room]) {
            obj->model_draw_result = 0;
            continue;
        }
        if (scale.x == 0.0f && scale.y == 0.0f && scale.z == 0.0f) {
            obj->model_draw_result = 0;
            continue;
        }
        obj->flags_1f8 ^= 0x800;
        obj->flags_ef0 &= ~0x4000;
        obj->reflection_active = 0;
        if (obj->reflection_enabled && obj->reflection_height != NO_TERRAIN &&
            WORLD->current_level->reflection_range > obj->ai_update_distance) {
            obj->reflection_active = MatrixReflection(&mtx, obj->reflection_enabled, obj->reflection_height, &reflection);
            obj->draw_tertiary_mtx = reflection;
        }
        if (!obj->dead && obj->floor_height != NO_TERRAIN && (obj->flags_1f8 & 0x40) &&
            obj->character_data->game_character->shadow_locators == 0) {
            VuMtxSetIdentity(&shadow);
            VuMtxRotateY(&shadow, obj->movement_angle + 0x8000);
            if (obj->shadow_roll) {
                VuMtxRotateZ(&shadow, obj->shadow_roll);
            }
            if (obj->shadow_pitch) {
                VuMtxRotateX(&shadow, obj->shadow_pitch);
            }
            shadow._30 = obj->position.x;
            shadow._31 = obj->floor_height + 0.005f;
            shadow._32 = obj->position.z;
            obj->draw_secondary_mtx = shadow;
            obj->flags_ef0 |= 0x4000;
        }
    }
    return 0;
}

/* Draws what belongs to a character: its rider, hats, weapons, shield and whatever it holds. */
static void DrawParaphernalia(GAMEOBJECT *obj) {
    NUMTX locators[MAX_LOCATORS];
    NUMTX mtx;
    NUMTX reflection;
    NUMTX rider_reflection;
    GAMEOBJECT *rider;
    CHARACTER_MODEL_LAYERS *model;
    NUMTX *tertiary;
    NUMTX *scene_mtx;
    float *frame;
    float distance;
    float nearest_distance;
    unsigned int layers;
    int locator;
    int nearest;
    int i;

    rider = obj->player.rider;
    if (rider != NULL && obj->player.character_context != CHARACTER_CONTEXT_BEEN_TAKEN_OVER && obj->id != 0xa0 && obj->id != 0x2a) {
        rider->reflection_active = obj->reflection_active;
        rider->reflection_enabled = obj->reflection_enabled;
        rider->reflection_height = obj->reflection_height;
        locator = obj->character_data->game_character->ride_locator;
        if (locator != -1 && obj->character_model->points_of_interest[locator] != NULL) {
            mtx = obj->player.locator_matrices[locator];
        } else {
            NUVEC offset;

            offset.x = 0.0f;
            offset.y = obj->bounds_half_height;
            offset.z = 0.0f;
            NuVecMtxRotate(&offset, &offset, &obj->transform);
            NuVecAdd(&offset, &offset, &obj->collision_position);
            mtx = obj->transform;
            *(NUVEC *)&mtx._30 = offset;
        }
        if (rider->reflection_enabled && rider->reflection_height != NO_TERRAIN &&
            WORLD->current_level->reflection_range > obj->ai_update_distance &&
            MatrixReflection(&mtx, rider->reflection_enabled, rider->reflection_height, &rider_reflection)) {
            tertiary = &rider_reflection;
        } else {
            tertiary = NULL;
        }
        layers = rider->character_data->game_character->layer_mask_medium;
        layers = AdjustLayerBits(layers, rider);
        if (GameDrawCharacterModel(rider->character_model, &rider->anim_packet, &mtx, NULL, tertiary, locators, NULL, layers)) {
            if (rider->helmet) {
                if ((rider->id == 0xb || rider->id == 0x43) && rider->helmet != HELMET_STORMTROOPER &&
                    rider->helmet != HELMET_BOUNTY_HUNTER) {
                    locator = 9;
                } else {
                    locator = rider->character_data->game_character->helmet_locator;
                }
                FUN_00421210(rider, rider->helmet + 0x214, locator, locators, rider->reflection_active, layers);
            }
            if (g_unk00643a0e) {
                FUN_00421210(rider, 0x207, rider->character_data->game_character->head_locator, locators, rider->reflection_active, layers);
            }
            if (rider->id == 0xa2 || rider->id == 0xa3) {
                Customise_DrawAccessories(rider, locators);
            }
        }
    } else if ((obj->player.flags_e24 & 0x200) && obj->player.force_target != NULL) {
        rider = obj->player.force_target;
        locator = obj->character_data->game_character->weapon_joints[0];
        if (locator != -1 && obj->character_model->points_of_interest[locator] != NULL) {
            mtx = obj->player.locator_matrices[locator];
        } else {
            NUANGVEC angles;

            angles.x = -0x4000;
            angles.y = obj->movement_angle;
            NuMtxSetRotationXYVU0(&mtx, &angles);
            mtx._30 = NU_SIN_LUT(obj->movement_angle) * obj->bounds_radius * 1.75f + obj->position.x;
            mtx._31 = (obj->collision_max.y - obj->collision_min.y) * 0.6f + obj->collision_min.y;
            mtx._32 = NU_COS_LUT(obj->movement_angle) * obj->bounds_radius * 1.75f + obj->position.z;
        }
        layers = rider->character_data->game_character->layer_mask_medium;
        GameDrawCharacterModel(rider->character_model, &rider->anim_packet, &mtx, NULL, NULL, NULL, NULL, layers);
    }
    locator = obj->character_data->game_character->thingy_locator;
    if (locator != -1 && obj->character_model->points_of_interest[locator] != NULL && obj->model_draw_result) {
        scene_mtx = &obj->player.locator_matrices[locator];
    } else {
        scene_mtx = &obj->transform;
    }
    DrawCharacterScene(WORLD, obj->id, scene_mtx, obj->reflection_active ? &obj->draw_tertiary_mtx : NULL);
    if (obj->character_data->game_character->variant == CHARVARIANT_STORMTROOPER && AnimPlaying(&obj->anim_packet, 0x62, 1, 1) != NULL) {
        FUN_00421210(obj, 1, obj->character_data->game_character->weapon_joints[0], obj->player.locator_matrices, obj->reflection_active,
                     obj->layer_mask);
    } else if (obj->player.weapon_scale > 0.0f) {
        DrawWeapons(obj, obj->reflection_active, obj->player.weapon_scale);
    } else {
        DrawWeapons(obj, obj->reflection_active, FUN_00420ba0(obj));
    }
    if (obj->player.shield_scale > 0.0f || obj->player.shield_timer > 0.0f) {
        FUN_00420c40(obj, obj->reflection_active);
    }
    if (obj->player.communicate_blend > 0.0f) {
        FUN_00420f70(obj, obj->reflection_active);
    }
    if (obj->player.glow_alpha > 0.0f && obj->player.glow_radius > 0.0f && WORLD->level_objects[obj->player.glow_model].active &&
        !(obj->character_data->game_character->flags & 0x400)) {
        DrawForceGlowSprite(&obj->player.glow_position, obj->player.glow_radius, obj->player.glow_model,
                            obj->player.glow_alpha / FORCEGLOWTIME);
    }
    if (g_unk00643a0e) {
        FUN_00421210(obj, 0x207, obj->character_data->game_character->head_locator, obj->player.locator_matrices, obj->reflection_active,
                     obj->layer_mask);
    }
    if (obj->helmet) {
        if ((obj->id == 0xb || obj->id == 0x43) && obj->helmet != HELMET_STORMTROOPER && obj->helmet != HELMET_BOUNTY_HUNTER) {
            locator = 9;
        } else {
            locator = obj->character_data->game_character->helmet_locator;
        }
        FUN_00421210(obj, obj->helmet + 0x214, locator, obj->player.locator_matrices, obj->reflection_active, obj->layer_mask);
    }
    if (obj->model_draw_result && obj->character_data->game_character->thrust_locators != 0 && obj->player.thrust_effect_scale > 0.0f) {
        FUN_00420da0(obj, obj->reflection_active);
    }
    if (obj->player.character_context == 0x2e) {
        DrawBuildItPiece(obj, obj->reflection_active);
    }
    if (obj->player.character_context == 0x2f && obj->character_model->action_animations[obj->player.context_animation] != NULL &&
        (!(obj->player.flags_e20 & 0x2000000) || (obj->player.flags_e20 & 0x20000))) {
        FUN_00421630(obj, 0x20b, obj->reflection_active);
    }
    if (BonusArea != 0 && VehicleArea != 0) {
        Bonus_DrawMiniKit(obj);
    } else if (obj->id == 0x9b) {
        if (!(obj->player.character_context == 0xa && (obj->player.flags_e20 & 0x2000000) && obj->player.shot_bolt == -1) ||
            (obj->player.context_timer < 0.5f && GameTimer.update_count % 6 < 3)) {
            FUN_00421210(obj, 0x20e, obj->character_data->game_character->weapon_shoot_joints[0], obj->player.locator_matrices, 0,
                         obj->layer_mask);
        }
    }
    if (obj->player.torpedo != NULL && obj->player.torpedo->count > 0) {
        DrawTorpedos(obj);
    }
    if (obj->character_data->game_character->variant == CHARVARIANT_WEIRDO) {
        Customise_DrawAccessories(obj, NULL);
    }
    if (obj->character_data->game_character->variant == CHARVARIANT_STORMTROOPER) {
        locator = obj->character_data->game_character->thingy_locator;
        if (locator != -1 && obj->character_model->points_of_interest[locator] != NULL) {
            frame = AnimPlaying(&obj->anim_packet, 0x6d, 1, 1);
            if (frame != NULL) {
                if ((*frame >= 70.0f && *frame <= 210.0f) || (*frame >= 310.0f && *frame <= 433.0f)) {
                    mtx = obj->player.locator_matrices[locator];
                    NuMtxPreRotateZ(&mtx, -0x4000);
                    NuSpecialDrawAt(&WORLD->level_objects[2].special, &mtx);
                    if (obj->reflection_active && MatrixReflection(&mtx, obj->reflection_enabled, obj->reflection_height, &reflection)) {
                        NuSpecialDrawAt(&WORLD->level_objects[2].special, &reflection);
                    }
                } else {
                    nearest_distance = 1.0f;
                    nearest = -1;
                    for (i = 10; i < 18; i++) {
                        if (NuSpecialExistsFn(&LevHSpecial[i])) {
                            distance = NuVecDistSqr(&obj->collision_position, NuSpecialGetDrawPos(&LevHSpecial[i]), NULL);
                            if (distance < nearest_distance) {
                                nearest_distance = distance;
                                nearest = i;
                            }
                        }
                    }
                    if (nearest != -1) {
                        NuSpecialDrawAt(&WORLD->level_objects[2].special, NuSpecialGetDrawMtx(&LevHSpecial[nearest]));
                    }
                }
            }
        }
    }
}

void DrawGameObjectsDraw() {
    GAMEOBJECT *obj;
    CHARACTER_MODEL_LAYERS *model;
    NUMTX *tertiary;
    NUMTX *secondary;
    int i;

    obj = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
        if (obj->flags_1f8 & 0x800) {
            if (obj->player.rider && obj->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER) {
                obj->model_draw_result = obj->player.rider->model_draw_result;
            }
            continue;
        }
        model = obj->character_model;
        tertiary = obj->reflection_active ? &obj->draw_tertiary_mtx : NULL;
        secondary = obj->flags_ef0 & 0x4000 ? &obj->draw_secondary_mtx : NULL;
        obj->model_draw_result = GameDrawCharacterModel(model, &obj->anim_packet, &obj->transform, secondary, tertiary,
                                                        obj->player.locator_matrices, obj, obj->layer_mask);
        obj->player.locators_updated = drawcharactermodel_locatorsupdated;
        if (obj->model_draw_result) {
            DrawParaphernalia(obj);
        } else if (obj->player.force_highlight_only && obj->player.glow_alpha > 0.0f && obj->player.glow_radius > 0.0f &&
                   WORLD->level_objects[obj->player.glow_model].active && !(obj->character_data->game_character->flags & 0x400)) {
            DrawForceGlowSprite(&obj->player.glow_position, obj->player.glow_radius, obj->player.glow_model,
                                obj->player.glow_alpha / FORCEGLOWTIME);
        }
        if (obj->snake_body) {
            DrawSnakeBody(obj);
        }
        obj->origin_joint_ready = 1;
        if (obj->model_draw_result) {
            obj->flags_ef0 |= 0x8000;
        }
        if (!Paused && obj->character_data->post_animate_fn) {
            obj->character_data->post_animate_fn(obj);
        }
    }
}

void DrawGameObjects() {
    float farclip;

    farclip = global_camera.cfarclip;
    global_camera.cfarclip = VehicleArea ? g_unk0063c9c4 : g_unk0063c9c0;
    if (global_camera.cfarclip > farclip) {
        global_camera.cfarclip = farclip;
    }
    NuCameraSet(&global_camera);
    DrawGameObjectsDraw();
    global_camera.cfarclip = farclip;
    NuCameraSet(&global_camera);
}

extern "C" GAMEOBJECT *ActivateCharacter(char *name, NUVEC *position, int angle) {
    GAMEOBJECT *obj;

    if (name && (obj = GetNamedGameObject(WORLD->ai_sys, name)) && !(obj->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) && !MissionMode &&
        (!FreePlay || obj->creature)) {
        if (obj->ai_packet.creatdataix == AIPACKET_NO_CREATURE) {
            obj->flags_1fc_word |= APIOBJECT_FLAG_CHARACTER;
            AIScriptSetBaseScriptStateByName(&obj->ai_packet.processor, "Base");
            if (position) {
                obj->position = *position;
                obj->movement_facing_angle = obj->facing_angle = obj->movement_angle = angle;
                AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)obj, &obj->ai_packet, 0xff, 1);
                obj->initial_position = obj->position;
                obj->collision_position = obj->position;
                plr_lastpos = obj->collision_position;
                obj->start_position = obj->collision_position;
                obj->respawn_position = obj->position;
                obj->last_safe_position = obj->position;
                obj->ai_update_position = obj->position;
                obj->velocity = v000;
                InitPlayerShadow(obj);
                SetPlayerOnSurface(obj, 0);
            }
        } else {
            ResetAICreature(obj, WORLD->ai_sys);
        }
        LightGameObject(obj);
        return obj;
    }
    return NULL;
}

static UNK661918 g_unk00661918[2];
static player_coin_packet_s g_unk00661978[2];
static SOCKPOSITION g_unk00661990[MAX_PLAYERS];
static FORCELOSSLOT g_unk00660d18[2];

extern "C" void InitPlayers(void) {
    GAMEOBJECT *obj;
    i16 *list;
    int i;

    memset(Player, 0, sizeof(Player));
    PLAYERCOUNT = 0;
    if (WORLD->current_level->flags & 2) {
        if (!(WORLD->area_index != 0x1c && !FreePlay)) {
            list = FreePlayPlayers;
        } else {
            if (UsePlayerList == 1) {
                list = FreePlayPlayers;
                if (FreePlayPlayers[0] != -1) {
                    if (apicharsys->playermodelids[FreePlayPlayers[0]] == -1) {
                        list = g_unk03706680;
                    } else if (FreePlayPlayers[1] != -1 && apicharsys->playermodelids[FreePlayPlayers[1]] == -1) {
                        list = g_unk03706680;
                    }
                }
            } else {
                list = g_unk03706680;
            }
        }
        for (i = 0; list[i] != -1 && i < MAX_PLAYERS; i++) {
            obj = AddCreature(list[i], 1);
            if (!obj) {
                continue;
            }
            ResetCode(obj);
            Player[PLAYERCOUNT] = obj;
            obj->player.previous_sock_position = &g_unk00661990[PLAYERCOUNT];
            Player[PLAYERCOUNT]->player.torpedo = GetTorpedoPacket();
            Player[PLAYERCOUNT]->player_slot = PLAYERCOUNT;
            PLAYERCOUNT++;
            obj->flags_1044 |= 1;
            obj->max_hitpoints = 4;
            obj->helmet = 0;
            if (UsePlayerList) {
                obj->player_controlled = PlayerActive[obj->player_index];
                if (Area != g_unk03707784) {
                    obj->player.weapon_out = 0;
                } else if (UsePlayerList == 1) {
                    obj->player.weapon_out = g_unk03713520[obj->player_index];
                    obj->current_hp = g_unk03713108[obj->player_index];
                    if (obj->current_hp > 4) {
                        obj->current_hp = 4;
                    }
                    obj->helmet = g_unk037135b0[obj->player_index];
                    if (obj->player.torpedo) {
                        obj->player.torpedo->count = g_unk036f6050[obj->player_index];
                    }
                }
            } else {
                if (obj->object_id == 0) {
                    obj->flags_1fc_word |= APIOBJECT_FLAG_PLAYER_ACTIVE;
                } else {
                    obj->flags_1fc_word &= ~APIOBJECT_FLAG_PLAYER_ACTIVE;
                }
                g_unk03713108[obj->object_id] = obj->current_hp;
            }
            obj->view_distance = apicharsys->char_data[obj->id].game_character->viewdistance;
            obj->hear_distance = apicharsys->char_data[obj->id].game_character->heardistance;
            obj->max_view_height = apicharsys->char_data[obj->id].game_character->maxviewheight;
            obj->min_view_height = apicharsys->char_data[obj->id].game_character->minviewheight;
            obj->ai_packet.working_nearest_opponent_range = 1.0e9f;
            obj->ai_packet.working_opponent_rng = 1.0e9f;
            obj->ai_packet.nearest_opponent = NULL;
            obj->ai_packet.working_nearest_opponent = NULL;
            obj->ai_packet.opponent = NULL;
            obj->ai_packet.working_opponent = NULL;
            obj->ai_packet.knows_about = 0;
            obj->seen_opponents = 0;
            obj->opponent = NULL;
            obj->last_attacker = NULL;
            obj->alert_target = NULL;
            obj->alert_timer = 0.0f;
            obj->ai_packet.antinode_timer = 0.0f;
            obj->ai_packet.flags &= ~0x5000;
            obj->excluded_opponents = 0;
            obj->unknown_db0 = 0.0f;
            obj->portal_flags &= ~0x101;
        }
    }
    UsePlayerList = 0;
    for (i = 0; i < 2; i++) {
        if (Player[i]) {
            Player[i]->player.coin_packet = &g_unk00661978[i];
            Player[i]->player.coin_packet->i_obj = -1;
            if (Area == g_unk03707784) {
                Player[i]->player.coin_packet->coins = g_unk03713500[i];
            } else {
                Player[i]->player.coin_packet->coins = 0;
            }
            if (GAMEDEMO) {
                g_unk03713500[i] = g_unk0370fed8[i];
                Player[i]->player.coin_packet->coins = g_unk03713500[i];
            }
            Player[i]->player.gizforce_los_info = &g_unk00660d18[i];
            Player[i]->player.gizforce_blocked = g_unk00661918[i].blocked;
        }
    }
    RememberPlayerIDs(0, Player[0] ? Player[0]->id : -1, Player[1] ? Player[1]->id : -1);
}

extern "C" void InitAICreatures(AISYS *aisys) {
    AICREATURE *creature;
    AIGROUP *group;
    GAMEOBJECT *obj;
    int i;
    int j;

    if (g_unk0066a380 || MissionMode || !aisys) {
        return;
    }
    for (i = 0; i < aisys->ncreatures; i++) {
        creature = &aisys->creatures[i];
        group = NULL;
        for (j = 0; j < creature->ngroup; j++) {
            if (!(creature->validpos & ((u64)1 << j))) {
                continue;
            }
            obj = AddCreature(creature->aitype, 1);
            if (!obj) {
                continue;
            }
            obj->flags_1fc_word &= ~APIOBJECT_FLAG_CHARACTER;
            obj->flags_1f8 |= 0x400;
            if (apicharsys->char_data[creature->aitype].model_flags & 0x200) {
                obj->flags_1f8 |= APIOBJECT_SIDE_NEUTRAL;
            } else if (apicharsys->char_data[creature->aitype].model_flags & 4) {
                obj->flags_1f8 |= APIOBJECT_SIDE_BADDIE;
            }
            obj->flags_1044 |= 1;
            if (apicharsys->char_data[creature->aitype].model_flags & 0x1000) {
                obj->flags_1044 |= 4;
            }
            obj->ai_packet.creatdataix = i;
            if (j == 0 && creature->ngroup > 1 && creature->stagger_start == 0.0f) {
                group = CreateAIGroup(aisys, creature->nacross, creature->xspacing, creature->zspacing,
                                      obj->character_data->game_character->run_speed);
            }
            if (group) {
                AddToAIGroup(group, (APIOBJECT *)obj);
            }
            obj->ai_packet.area = creature->area;
            obj->ai_packet.locator = creature->locator;
            obj->ai_packet.respawn_locator = creature->respawn_locator;
            obj->creature_set = creature->set;
        }
    }
    aisys->done_reset = 0;
}

/* The characters the player owns, ended by -1. */
i16 g_unk00641a88[MAX_COLLECTED + 2] = {0x12, 0xca, 0xa2, 0xa3, -1};
extern "C" {
    COLLECT MasterCollection = {g_unk00641038, 14, 14};
    COLLECT g_unk00641b98 = {NULL, 20, 14};
    COLLECT g_unk00641ba4 = {NULL, 5, 5};
    COLLECT g_unk00641bb0 = {g_unk00641848, 7, 6};
    float g_unk00641bbc = -0.58f;
    float g_unk00641bc0 = -0.58f;
    float g_unk00641bc4 = -0.51f;
    float g_unk00641bc8 = 0.15f;
    float g_unk00641bcc = -0.2f;
    float g_unk00641bd0 = 0.675f;
    float g_unk00641bd4 = 0.675f;
    float g_unk00641bd8 = 0.675f;
    float g_unk00641bdc = 0.5675f;
}

extern "C" {}
void Move_JEDI(GAMEOBJECT *object);
void Animate_JEDI(GAMEOBJECT *object);
void Move_BLASTER(GAMEOBJECT *object);
void Animate_BLASTER(GAMEOBJECT *object);
void PostAnimate_FETT(GAMEOBJECT *object);
void Move_ASTROMECH(GAMEOBJECT *object);
void Animate_ASTROMECH(GAMEOBJECT *object);
void PostAnimate_ASTROMECH(GAMEOBJECT *object);
void Animate_FIGHTER(GAMEOBJECT *object);
void Move_PROTOCOL(GAMEOBJECT *object);
void Animate_PROTOCOL(GAMEOBJECT *object);
void Move_DROID(GAMEOBJECT *object);
void Animate_DROID(GAMEOBJECT *object);
void Move_WALKER(GAMEOBJECT *object);
void Animate_WALKER(GAMEOBJECT *object);
void Move_TRAININGREMOTE(GAMEOBJECT *object);
void Animate_TRAININGREMOTE(GAMEOBJECT *object);
void Move_BARMAN(GAMEOBJECT *object);
void Animate_BARMAN(GAMEOBJECT *object);
void Move_GENERAL(GAMEOBJECT *object);
void Animate_GENERAL(GAMEOBJECT *object);
void Move_ATAT(GAMEOBJECT *object);
void Animate_ATAT(GAMEOBJECT *object);
void Move_DRAGBOMB(GAMEOBJECT *object);
extern "C" {}
void Move_DROIDEKA(GAMEOBJECT *object);
void Animate_DROIDEKA(GAMEOBJECT *object);
void Move_BATTLEDROID(GAMEOBJECT *object);
void Animate_BATTLEDROID(GAMEOBJECT *object);
void Move_SUPERBATTLEDROID(GAMEOBJECT *object);
void Animate_SUPERBATTLEDROID(GAMEOBJECT *object);
void Move_GEONOSIAN(GAMEOBJECT *object);
void Animate_GEONOSIAN(GAMEOBJECT *object);
void Animate_BEAST(GAMEOBJECT *object);
void Move_CRITTER(GAMEOBJECT *object);
void Animate_CRITTER(GAMEOBJECT *object);
void Animate_CANNON(GAMEOBJECT *object);
void Move_WEIRDO(GAMEOBJECT *object);
void Animate_WEIRDO(GAMEOBJECT *object);
/* What the character's text file sets later: radius, extents, scale and flags. */
#define CHARACTER_SIZE                                                                                                                     \
    1.0f, 0.5f, -0.5f, 0.5f, 1.0f, 0, {                                                                                                    \
        0                                                                                                                                  \
    }

extern "C" {
    void Move_BEAST(GAMEOBJECT *object);

    CHARACTERDATA CDataList[240] = {
        {105, 0, "obiwankenobi", "obiwankenobi", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 203, 0x3},
        {106, 0, "theemperor", "theemperor", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 175, 0x3},
        {136, 0, "bobafett", "bobafett", NULL, Move_BLASTER, Animate_BLASTER, PostAnimate_FETT, NULL, NULL, CHARACTER_SIZE, 95, 0x8},
        {103, 0, "r2d2", "r2d2", NULL, Move_ASTROMECH, Animate_ASTROMECH, PostAnimate_ASTROMECH, NULL, NULL, CHARACTER_SIZE, 101, 0x4004},
        {108, 0, "TuskenRaider", "TuskenRaider", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 153},
        {109, 0, "Yoda", "Yoda", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 147, 0x3},
        {189, 0, "slave1", "slave1", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 363},
        {104, 0, "ProtocolDroids", "C3PO", NULL, Move_PROTOCOL, Animate_PROTOCOL, NULL, NULL, NULL, CHARACTER_SIZE, 105},
        {102, 0, "RebelScum", "RebelScum", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 137, 0x9},
        {134, 0, "ImperialOfficer", "ImperialOfficer", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 159, 0x9},
        {-1, 0, "Speeder_Land", "Speeder_Land", NULL, Move_SPEEDERBIKE, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {124, 0, "Chewbacca", "Chewbacca", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 143, 0x9},
        {110, 0, "GonkDroid", "GonkDroid", NULL, Move_DROID, Animate_DROID, NULL, NULL, NULL, CHARACTER_SIZE, 149},
        {-1, 0, "clonewalker", "clonewalker", NULL, Move_WALKER, Animate_WALKER, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "trainingremote", "trainingremote", NULL, Move_TRAININGREMOTE, Animate_TRAININGREMOTE, NULL, NULL, NULL, CHARACTER_SIZE,
         -1},
        {111, 0, "stormtrooper", "stormtrooper", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 145, 0x9},
        {-1, 0, "barman", "barman", NULL, Move_BARMAN, Animate_BARMAN, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {125, 0, "jawa", "jawa", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 161},
        {100, 0, "PrincessLeia", "PrincessLeia", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 135, 0x1},
        {101, 0, "PrincessLeia", "PrincessLeia_Hoth", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 133, 0x1},
        {112, 0, "LukeSkywalker_Jedi", "LukeSkywalker_Bespin", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 115, 0x3},
        {113, 0, "LukeSkywalker_Jedi", "LukeSkywalker_Endor", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 117, 0x3},
        {114, 0, "LukeSkywalker_Jedi", "LukeSkywalker_Jedi", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 113, 0x3},
        {115, 0, "LukeSkywalker", "LukeSkywalker_Tatooine", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 111,
         0x1},
        {128, 0, "LukeSkywalker", "LukeSkywalker_StormTrooper", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 109,
         0x1},
        {-1, 0, "SpeederBike", "SpeederBike", NULL, Move_SPEEDERBIKE, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 371},
        {-1, 0, "SpeederBike", "SpeederBike_Snow", NULL, Move_SPEEDERBIKE, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {120, 0, "SnowSpeeder", "SnowSpeeder", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 355},
        {116, 0, "HanSolo", "HanSolo", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 123, 0x1},
        {129, 0, "HanSolo", "HanSolo_StormTrooper", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 125, 0x1},
        {117, 0, "LandoCalrissian", "LandoCalrissian", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 93, 0x1},
        {118, 0, "XWing", "XWing", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 351},
        {123, 0, "TieFighter", "TieFighter", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 359},
        {121, 0, "MillenniumFalcon", "MillenniumFalcon", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 357},
        {119, 0, "YWing", "YWing", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 353},
        {107, 0, "darthvader", "darthvader", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 97, 0x3},
        {380, 0, "minikits\\mini_millennium_falcon", "mini_millennium_falcon", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 413},
        {381, 0, "minikits\\mini_x_wing", "mini_x_wing", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 415},
        {382, 0, "minikits\\mini_tie_interceptor", "mini_tie_interceptor", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 417},
        {147, 0, "MouseDroid", "MouseDroid", NULL, Move_DROID, Animate_DROID, NULL, NULL, NULL, CHARACTER_SIZE, 189},
        {126, 0, "stormtrooper", "snowtrooper", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 165, 0x9},
        {236, 0, "ProbeDroid", "ProbeDroid", NULL, Move_DROID, Animate_DROID, NULL, NULL, NULL, CHARACTER_SIZE, 411},
        {-1, 0, "ATAT", "ATAT", NULL, Move_ATAT, Animate_ATAT, NULL, NULL, NULL, CHARACTER_SIZE, 407},
        {127, 0, "stormtrooper", "beachtrooper", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 167, 0x9},
        {130, 0, "stormtrooper", "deathstartrooper", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 155, 0x9},
        {131, 0, "stormtrooper", "tiefighterpilot", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 163, 0x9},
        {132, 0, "stormtrooper", "sandtrooper", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 169, 0x9},
        {133, 0, "stormtrooper", "scouttrooper", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 171, 0x9},
        {135, 0, "imperialofficer", "imperialshuttlepilot", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 157,
         0x9},
        {-1, 0, "dragbomb", "dragbomb", NULL, Move_DRAGBOMB, Animate_DEFAULT, NULL, NULL, NULL, CHARACTER_SIZE, -1, 0x9},
        {-1, 0, "grabber", "grabber", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {137, 0, "benkenobi", "benkenobi", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 99, 0x3},
        {138, 0, "PrincessLeia", "PrincessLeia_Bespin", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 151, 0x1},
        {190, 0, "rebelscum", "rebelpilot", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 139, 0x9},
        {140, 0, "jangofett", "jangofett", NULL, Move_BLASTER, Animate_BLASTER, PostAnimate_FETT, NULL, NULL, CHARACTER_SIZE, 173, 0x8},
        {141, 0, "grievous", "grievous", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 177, 0x3},
        {142, 0, "darthmaul", "darthmaul", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 179, 0x3},
        {143, 0, "MaceWindu", "MaceWindu", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 181, 0x3},
        {144, 0, "MaceWindu", "MaceWindu_Ep3", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 183, 0x3},
        {145, 0, "bodyguard", "bodyguard", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 185, 0x3},
        {146, 0, "destroyer", "destroyer", NULL, Move_DROIDEKA, Animate_DROIDEKA, NULL, NULL, NULL, CHARACTER_SIZE, 187},
        {148, 0, "r2d2", "r4_p17", NULL, Move_ASTROMECH, Animate_ASTROMECH, PostAnimate_ASTROMECH, NULL, NULL, CHARACTER_SIZE, 103, 0x4004},
        {149, 0, "battledroid", "battledroid", NULL, Move_BATTLEDROID, Animate_BATTLEDROID, NULL, NULL, NULL, CHARACTER_SIZE, 191},
        {150, 0, "battledroid", "battledroid_commander", NULL, Move_BATTLEDROID, Animate_BATTLEDROID, NULL, NULL, NULL, CHARACTER_SIZE,
         193},
        {151, 0, "battledroid", "battledroid_geonosian", NULL, Move_BATTLEDROID, Animate_BATTLEDROID, NULL, NULL, NULL, CHARACTER_SIZE,
         195},
        {152, 0, "battledroid", "battledroid_security", NULL, Move_BATTLEDROID, Animate_BATTLEDROID, NULL, NULL, NULL, CHARACTER_SIZE, 197},
        {153, 0, "ProtocolDroids", "tc14", NULL, Move_PROTOCOL, Animate_PROTOCOL, NULL, NULL, NULL, CHARACTER_SIZE, 107},
        {154, 0, "Chewbacca", "Wookie", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 199, 0x9},
        {155, 0, "Palpatine", "Palpatine", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 201, 0x1},
        {156, 0, "obiwankenobi", "obiwankenobi_ep3", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 205, 0x3},
        {157, 0, "obiwankenobi", "obiwankenobi_jedimaster", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 207, 0x3},
        {158, 0, "Padme", "Padme", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 209, 0x1},
        {159, 0, "Padme", "PadmeBattle", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 211, 0x1},
        {160, 0, "Padme", "PadmeClawed", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 213, 0x1},
        {161, 0, "PadmeGeo", "PadmeGeo", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 215, 0x1},
        {162, 0, "Amidala", "Amidala", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 217, 0x1},
        {163, 0, "superbattledroid", "superbattledroid", NULL, Move_SUPERBATTLEDROID, Animate_SUPERBATTLEDROID, NULL, NULL, NULL,
         CHARACTER_SIZE, 219},
        {164, 0, "GenericJedi", "KiAdiMundi", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 221, 0x3},
        {165, 0, "GenericJedi", "KitFisto", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 223, 0x3},
        {166, 0, "GenericJedi", "Luminara", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 225, 0x3},
        {167, 0, "GenericJedi", "ShaakTi", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 227, 0x3},
        {168, 0, "clone", "clone", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 229, 0x9},
        {169, 0, "clone", "clone_ep3", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 231, 0x9},
        {170, 0, "clone", "clone_ep3_pilot", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 233, 0x9},
        {171, 0, "clone", "clone_ep3_sand", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 235, 0x9},
        {172, 0, "clone", "clone_ep3_swamp", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 237, 0x9},
        {173, 0, "clone", "clone_ep3_walker", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 239, 0x9},
        {174, 0, "disguisedclone", "disguisedclone", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 241, 0x9},
        {175, 0, "Anakin_Boy", "Anakin_Boy", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 243, 0x11},
        {176, 0, "BobaFett_Boy", "BobaFett_Boy", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 245, 0x11},
        {177, 0, "Geonosian", "Geonosian", NULL, Move_GEONOSIAN, Animate_GEONOSIAN, NULL, NULL, NULL, CHARACTER_SIZE, 247},
        {178, 0, "anakin", "anakin_jedi", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 249, 0x3},
        {179, 0, "anakin", "anakin_padawan", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 251, 0x3},
        {181, 0, "captainpanaka", "captainpanaka", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 253, 0x9},
        {182, 0, "jarjarbinks", "jarjarbinks", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 255, 0x1},
        {183, 0, "pkdroid", "pkdroid", NULL, Move_DROID, Animate_DROID, NULL, NULL, NULL, CHARACTER_SIZE, 257},
        {184, 0, "royalguard", "royalguard", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 259, 0x9},
        {185, 0, "gamorreanguard", "gamorreanguard", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 261, 0x1},
        {186, 0, "CountDooku", "CountDooku", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 263, 0x3},
        {187, 0, "QuiGonJinn", "QuiGonJinn", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 265, 0x3},
        {191, 0, "hanincarbonite", "hanincarbonite", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 267, 0x1},
        {-1, 0, "bantha", "bantha", NULL, Move_BEAST, Animate_BEAST, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {192, 0, "rebelscum", "rebelhoth", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 269, 0x9},
        {-1, 0, "tauntaun", "tauntaun", NULL, Move_BEAST, Animate_BEAST, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "wampa", "wampa", NULL, Move_BEAST, Animate_BEAST, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {580, 0, "minikits\\mini_republic_cruiser", "mini_republic_cruiser", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 373},
        {581, 0, "minikits\\mini_gungan_bongo", "mini_gungan_bongo", NULL, Move_SPEEDERBIKE, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 375},
        {582, 0, "minikits\\mini_royal_starship", "mini_royal_starship", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 377},
        {583, 0, "minikits\\mini_sebulba_pod", "mini_sebulba_pod", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE,
         379},
        {584, 0, "minikits\\mini_naboo_starfighter", "mini_naboo_starfighter", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 381},
        {585, 0, "minikits\\mini_sith_infiltrator", "mini_sith_infiltrator", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 383},
        {586, 0, "minikits\\mini_jedi_starfighter", "mini_jedi_starfighter", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 385},
        {587, 0, "minikits\\mini_droideka", "mini_droideka", NULL, Move_DROIDEKA, Animate_DROIDEKA, NULL, NULL, NULL, CHARACTER_SIZE, 387},
        {588, 0, "minikits\\mini_gunship", "mini_gunship", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 389},
        {589, 0, "minikits\\mini_atte", "mini_atte", NULL, Move_ATAT, Animate_ATAT, NULL, NULL, NULL, CHARACTER_SIZE, 391},
        {590, 0, "minikits\\mini_solar_sailor", "mini_solar_sailor", NULL, Move_SPEEDERBIKE, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 393},
        {591, 0, "minikits\\mini_dropship", "mini_dropship", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 395},
        {592, 0, "minikits\\mini_emergency_ship", "mini_emergency_ship", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 397},
        {593, 0, "minikits\\mini_e3_jedi_starfighter", "mini_e3_jedi_starfighter", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 399},
        {594, 0, "minikits\\mini_wookie_cat", "mini_wookie_cat", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE,
         401},
        {595, 0, "minikits\\mini_e3_x_wing", "mini_e3_x_wing", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 403},
        {596, 0, "minikits\\mini_v_wing", "mini_v_wing", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 405},
        {-1, 0, "rancor", "rancor", NULL, Move_BEAST, Animate_BEAST, NULL, NULL, NULL, CHARACTER_SIZE, 349},
        {193, 0, "TieInterceptor", "TieInterceptor", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 361},
        {194, 0, "PrincessLeia", "PrincessLeia_Boushh", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 271, 0x1},
        {-1, 0, "robot_base", "robot_base", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {195, 0, "ImperialOfficer", "GrandMoffTarkin", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 275, 0x3},
        {-1, 0, "bat", "bat", NULL, Move_CRITTER, Animate_CRITTER, NULL, NULL, NULL, CHARACTER_SIZE, -1, 0xffffffff},
        {-1, 0, "snake", "snake", NULL, Move_CRITTER, Animate_CRITTER, NULL, NULL, NULL, CHARACTER_SIZE, -1, 0x4000},
        {-1, 0, "cannon", "cannon", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "grabbercontrol", "grabbercontrol", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "magnet", "magnet", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "dewback", "dewback", NULL, Move_BEAST, Animate_BEAST, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "heavyrepeatingcannon", "heavyrepeatingcannon", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {383, 0, "minikits\\mini_imperial_shuttle", "mini_imperial_shuttle", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 419},
        {384, 0, "minikits\\mini_slave1", "mini_slave1", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 421},
        {196, 0, "HanSolo", "HanSolo_Skiff", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 127, 0x1},
        {197, 0, "HanSolo", "HanSolo_Hood", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 129, 0x1},
        {198, 0, "HanSolo", "HanSolo_Hoth", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 131, 0x1},
        {385, 0, "minikits\\mini_tie_advanced", "mini_tie_advanced", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE,
         423},
        {386, 0, "minikits\\mini_tie_fighter", "mini_tie_fighter", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE,
         425},
        {387, 0, "minikits\\mini_sand_crawler", "mini_sand_crawler", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE,
         427},
        {388, 0, "minikits\\mini_atst", "mini_atst", NULL, Move_WALKER, Animate_WALKER, NULL, NULL, NULL, CHARACTER_SIZE, 429},
        {389, 0, "minikits\\mini_atat", "mini_atat", NULL, Move_ATAT, Animate_ATAT, NULL, NULL, NULL, CHARACTER_SIZE, 431},
        {390, 0, "minikits\\mini_star_destroyer", "mini_star_destroyer", NULL, Move_SPEEDERBIKE, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 433},
        {391, 0, "minikits\\mini_y_wing", "mini_y_wing", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 435},
        {392, 0, "minikits\\mini_snow_speeder", "mini_snow_speeder", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE,
         437},
        {393, 0, "minikits\\mini_land_speeder", "mini_land_speeder", NULL, Move_SPEEDERBIKE, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 439},
        {394, 0, "minikits\\mini_sail_barge", "mini_sail_barge", NULL, Move_SPEEDERBIKE, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE,
         441},
        {395, 0, "minikits\\mini_desert_skiff", "mini_desert_skiff", NULL, Move_SPEEDERBIKE, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, 443},
        {396, 0, "minikits\\mini_cloud_car", "mini_cloud_car", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 445},
        {397, 0, "minikits\\mini_tie_bomber", "mini_tie_bomber", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE,
         447},
        {199, 0, "LukeSkywalker", "LukeSkywalker_Pilot", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 119, 0x1},
        {200, 0, "LukeSkywalker_Jedi", "LukeSkywalker_Dagobah", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 121, 0x3},
        {201, 0, "ugnaught", "ugnaught", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 277},
        {-1, 0, "catapult", "catapult", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, 449},
        {-1, 0, "service_car", "service_car", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {202, 0, "PrincessLeia", "PrincessLeia_Slave", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 279, 0x1},
        {203, 0, "PrincessLeia", "PrincessLeia_Endor", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 281, 0x1},
        {-1, 0, "GrabberR2Control", "GrabberR2Control", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "atst", "atst", NULL, Move_WALKER, Animate_WALKER, NULL, NULL, NULL, CHARACTER_SIZE, 409},
        {211, 0, "womprat", "womprat", NULL, Move_CRITTER, Animate_CRITTER, NULL, NULL, NULL, CHARACTER_SIZE, 291},
        {204, 0, "weirdo", "weirdo1", NULL, Move_WEIRDO, Animate_WEIRDO, NULL, NULL, NULL, CHARACTER_SIZE, 293},
        {205, 0, "Weirdo", "Weirdo2", NULL, Move_WEIRDO, Animate_WEIRDO, NULL, NULL, NULL, CHARACTER_SIZE, 293},
        {-1, 0, "moseisleycitizen", "moseisleycitizen", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, -1, 0x1},
        {206, 0, "greedo", "greedo", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 283, 0x1},
        {207, 0, "imperialspy", "imperialspy", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 285, 0x1},
        {-1, 0, "cantinaband", "cantinaband", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, -1, 0x1},
        {398, 0, "minikits\\mini_super_star_destroyer", "mini_super_star_destroyer", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL,
         CHARACTER_SIZE, -1},
        {180, 0, "naffdroid1", "naffdroid1", NULL, Move_DROID, Animate_DROID, NULL, NULL, NULL, CHARACTER_SIZE, 337},
        {188, 0, "naffdroid2", "naffdroid2", NULL, Move_DROID, Animate_DROID, NULL, NULL, NULL, CHARACTER_SIZE, 339},
        {213, 0, "naffdroid3", "naffdroid3", NULL, Move_DROID, Animate_DROID, NULL, NULL, NULL, CHARACTER_SIZE, 341},
        {214, 0, "naffdroid4", "naffdroid4", NULL, Move_DROID, Animate_DROID, NULL, NULL, NULL, CHARACTER_SIZE, 343},
        {-1, 0, "drevazan", "drevazan", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "sentrydroid", "sentrydroid", NULL, Move_TRAININGREMOTE, Animate_TRAININGREMOTE, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "moscannon", "moscannon", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "pondababa", "pondababa", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {208, 0, "TieFighterDarth", "TieFighterDarth", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 365},
        {-1, 0, "jabba", "jabba", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "BomarrMonk", "BomarrMonk", NULL, Move_DROID, Animate_DROID, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {209, 0, "bibfortuna", "bibfortuna", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 287, 0x1},
        {210, 0, "skiffguard", "skiffguard", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 289, 0x1},
        {-1, 0, "mooncar", "mooncar", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "tractor", "tractor", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "towncar", "towncar", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {212, 0, "RebelScum", "RebelFriend", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 141, 0x9},
        {-1, 0, "cloudcar", "cloudcar", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {215, 0, "lobot", "lobot", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 295, 0x1},
        {216, 0, "bespinguard", "bespinguard", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 297, 0x1},
        {217, 0, "imperialguard", "imperialguard", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 299, 0x3},
        {218, 0, "benkenobi", "ghostbenkenobi", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 301, 0x3},
        {219, 0, "skiffguard", "palaceguard", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 303, 0x1},
        {220, 0, "ig88", "ig88", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 305, 0x1},
        {221, 0, "imperialshuttle", "imperialshuttle", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 369},
        {222, 0, "ewok", "ewok", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 307, 0x1},
        {-1, 0, "troopercannon", "troopercannon", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {223, 0, "LandoCalrissian", "Lando_PalaceGuard", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 311, 0x1},
        {-1, 0, "moseisleycitizen", "cantinaaliens", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, -1, 0x1},
        {-1, 0, "snowmob", "snowmob", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {224, 0, "LukeSkywalker", "LukeSkywalker_Hoth", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 313, 0x1},
        {225, 0, "PrincessLeia", "PrincessLeia_Prisoner", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 315, 0x1},
        {226, 0, "HanSolo", "HanSolo_Endor", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 317, 0x1},
        {227, 0, "RebelScum", "CaptainAntilles", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 319, 0x9},
        {-1, 0, "curtains", "curtains", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {228, 0, "TieBomber", "TieBomber", NULL, Move_FIGHTER, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, 367},
        {-1, 0, "biggun", "biggun", NULL, Move_CANNON, Animate_CANNON, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {229, 0, "admiralackbar", "admiralackbar", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 321, 0x9},
        {230, 0, "greedo", "bossk", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 323, 0x1},
        {231, 0, "greedo", "dengar", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 325, 0x1},
        {-1, 0, "republicgunship", "republicgunship", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "geonosianfighter", "geonosianfighter", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "dookusspeeder", "dookusspeeder", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "anakin", "anakin_vader", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "anakin", "anakin_jedi_scarred", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "padme", "padmeuptheduff_mustafar", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "royalnaboostarship", "royalnaboostarship", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "jedistarfighter_ep3", "jedistarfighter_yellow_ep3", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "wookieflyer", "wookieflyer", NULL, Move_SPEEDERBIKE, Animate_FIGHTER, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {232, 0, "ewok", "wicket", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 309, 0x1},
        {237, 0, "rebelscum", "engineer", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 345, 0x9},
        {233, 0, "4lom", "4lom", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 327, 0x1},
        {234, 0, "anakin", "anakin_ghost", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 329, 0x3},
        {235, 0, "yoda", "yoda_ghost", NULL, Move_JEDI, Animate_JEDI, NULL, NULL, NULL, CHARACTER_SIZE, 331, 0x3},
        {239, 0, "stormtrooper", "atat_driver", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 333, 0x9},
        {-1, 0, "tennumb", "tennumb", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "atst", "atst_lowres", NULL, Move_WALKER, Animate_WALKER, NULL, NULL, NULL, CHARACTER_SIZE, 409},
        {238, 0, "skeleton", "skeleton", NULL, Move_GENERAL, Animate_GENERAL, NULL, NULL, NULL, CHARACTER_SIZE, 335, 0x1},
        {-1, 0, "2_1B", "2_1B", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {240, 0, "stormtrooper", "imperialengineer", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, 347, 0x9},
        {-1, 0, "admiralackbar", "moncalamari", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "imperialofficer", "generalveers", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "sarlacc", "sarlacc", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "cloudcitycitizen", "cloudcitycitizen", NULL, Move_BLASTER, Animate_BLASTER, NULL, NULL, NULL, CHARACTER_SIZE, -1, 0x1},
        {-1, 0, "rebelscum", "rebelgeneral", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "landocalrissian", "lando_general", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "landocalrissian", "lando_waistcoat", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "niennumb", "niennumb", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "lukeskywalker_jedi", "lukeskywalker_pyjamas", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "lukeskywalker_jedi", "lukeskywalker_ceremony", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
        {-1, 0, "skiffshadow", "skiffshadow", NULL, NULL, NULL, NULL, NULL, NULL, CHARACTER_SIZE, -1},
    };
    ANIMREDIRECT g_unk00640e70[41] = {
        {"ride_bantha_new_blasterchar", 114},
        {"ride_bantha_new_jedichar", 114},
        {"ride_bantha_old_blasterchar", 114},
        {"ride_bantha_old_jedichar", 114},
        {"ride_dewback_new_blasterchar", 115},
        {"ride_dewback_new_jedichar", 115},
        {"ride_dewback_old_blasterchar", 115},
        {"ride_dewback_old_jedichar", 115},
        {"ride_landspeeder_new_blasterchar", 116},
        {"ride_landspeeder_new_jedichar", 116},
        {"ride_landspeeder_old_blasterchar", 116},
        {"ride_landspeeder_old_jedichar", 116},
        {"ride_tauntaun_new_blasterchar", 117},
        {"ride_tauntaun_new_jedichar", 117},
        {"ride_tauntaun_old_blasterchar", 117},
        {"ride_tauntaun_old_jedichar", 117},
        {"ride_speederbike_new_blasterchar", 118},
        {"ride_speederbike_new_jedichar", 118},
        {"ride_speederbike_old_blasterchar", 118},
        {"ride_speederbike_old_jedichar", 118},
        {"ride_hrc_new_blasterchar", 119},
        {"ride_hrc_new_jedichar", 119},
        {"ride_hrc_old_blasterchar", 119},
        {"ride_hrc_old_jedichar", 119},
        {"throw_new_blasterchar", 103},
        {"throw_new_jedichar", 103},
        {"throw_old_blasterchar", 103},
        {"throw_old_jedichar", 103},
        {"ride_generic_new_blasterchar", 110},
        {"ride_generic_new_jedichar", 110},
        {"ride_generic_old_blasterchar", 110},
        {"ride_generic_old_jedichar", 110},
        {"splat_new_blasterchar", 140},
        {"splat_new_jedichar", 140},
        {"splat_old_blasterchar", 140},
        {"splat_old_jedichar", 140},
        {"ride_tcannon_new_blasterchar", 141},
        {"ride_tcannon_new_jedichar", 141},
        {"ride_tcannon_old_blasterchar", 141},
        {"ride_tcannon_old_jedichar", 141},
        {0},
    };
}
