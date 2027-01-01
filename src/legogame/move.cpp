// from saga-pc src/legogame/move.cpp
#include <math.h>
#include <string.h>

extern struct numtl_s *ropemtl;

extern "C" {
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/effects/objects/part.h"
#include "gameapi/gamelib/NewTerrain.h"
#include "nu2api/gamelib/debris.h"
#include "gameapi/rtl/rtl.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvec4.h"
}

#include "legoapi/areas.h"
#include "legogame/game_deb.h"
#include "legoapi/levels.h"
#include "legoapi/explosions.h"
#include "legoapi/audio.h"
#include "legoapi/gizmo.h"
#include "legoapi/cheats.h"
#include "legoapi/gameobject.h"
#include "legoapi/doors.h"
#include "legoapi/fx.h"
#include "legoapi/gameanim.h"
#include "legoapi/gamemessages.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizforce.h"
#include "legoapi/obstacles.h"
#include "legoapi/parts.h"
#include "legoapi/pushblocks.h"
#include "legoapi/spinners.h"
#include "legoapi/snake.h"
#include "legoapi/surfaces.h"
#include "legoapi/teleport.h"
#include "legoapi/timing.h"
#include "legoapi/text.h"
#include "legoapi/tubes.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legoapi/zipups.h"
#include "legogame/game.h"
#include "legogame/oldgame.h"
#include "nu2api/numath/vumtx.h"
#include "legogame/gameai.h"
#include "legogame/cable.h"
#include "legogame/creature.h"
#include "legogame/game_obj.h"
#include "legogame/levels.h"
#include "legogame/gameai.h"
#include "legogame/gamecam.h"
#include "legogame/speederchase.h"
#include "legogame/missions.h"
#include "legogame/motion.h"
#include "legogame/move.h"
#include "legogame/movetables.h"
#include "legogame/players.h"
#include "legogame/torpedo.h"
#include "legogame/zipup.h"

/* PLAYERPACKET.character_context */
#define CONTEXT_JUMP 0
#define CONTEXT_FALL_LAND 1
#define CONTEXT_LAND 2
#define CONTEXT_LAND_COMBO_JUMP 4
#define CONTEXT_ATTACK 5
#define CONTEXT_WEAPON_IN 6
#define CONTEXT_WEAPON_OUT 7
#define CONTEXT_COMBO_ROTATE 9
#define CONTEXT_SHOOT 10
#define CONTEXT_BLOCK 12
#define CONTEXT_LAND_LUNGE 13
#define CONTEXT_LAND_SLAM 14
#define CONTEXT_TELEPORT 15
#define CONTEXT_SWIPE 16
#define CONTEXT_ZIP_UP 17
#define CONTEXT_TUBE 18
#define CONTEXT_FORCE_THROW 19
#define CONTEXT_JETPACK_UP 20
#define CONTEXT_HOLD 25
#define CONTEXT_JETPACK_LAND 26
#define CONTEXT_FORCE_PUSH 28
#define CONTEXT_FORCE_PUSHED 29
#define CONTEXT_FORCE_DEFLECT 30
#define CONTEXT_BIG_JUMP 32
#define CONTEXT_BACKFLIP 33
#define CONTEXT_DROP_IN 36
#define CONTEXT_DROP_OUT 37
#define CONTEXT_DODGE 38
#define CONTEXT_FORCE 39
#define CONTEXT_TURN 43
#define CONTEXT_LAUNCH 45
#define CONTEXT_THROW_DETONATOR 47
#define CONTEXT_FORCED 49
#define CONTEXT_SLIDE 52
#define CONTEXT_ZIP_DOWN 54
#define CONTEXT_LOOP 55
#define CONTEXT_POO 57
#define CONTEXT_EATEN 59
#define CONTEXT_ROLL 60
#define CONTEXT_TAKEN_OVER 61
#define CONTEXT_GET_IN 62
#define CONTEXT_FLATTEN 63
#define CONTEXT_BUCK 64

#define NO_FLOOR 2000000.0f

/* An animation that turns the character: when it ends the object takes over the turn. */
typedef struct TURNANIM {
    i16 id;
    i16 animation;
    float start_time;
    float end_time;
    signed char locator;
    unsigned char unknown_d[3];
} TURNANIM;

/* A vehicle that someone may ride, remembered while the level is left. */
typedef struct TAKEOVEROBJECT {
    GAMEOBJECT *object;
    NUVEC position;             /* 0x04 */
    int angle;                  /* 0x10 */
    char script[16];            /* 0x14 */
    i16 id;                     /* 0x24 */
    unsigned char creature;     /* 0x26 */
    unsigned char start_area;   /* 0x27 */
    unsigned char area;         /* 0x28 */
    signed char hitpoints;      /* 0x29 */
    unsigned char player_index; /* 0x2a */
} TAKEOVEROBJECT;

/* An object of the level that pushes the characters out. */
typedef struct SHOVEOBJECT {
    NUHSPECIAL *special;
    NUVEC position; /* 0x04 */
    float radius;   /* 0x10 */
    i16 platform;   /* 0x14 */
} SHOVEOBJECT;

typedef struct SHOVESYS {
    SHOVEOBJECT objects[16];
    int count; /* 0x180 */
} SHOVESYS;

extern PLAYERCHARACTERCONFIG g_unk037135c0[];

extern GIZFORCE *g_unk03711540[];
extern int g_unk037122a0;

extern "C" {
    extern SHOVESYS shovesys;
    static int testlaser_type = 0;
    static float testlaser_sizew = 1.0f;
    static float testlaser_sizel = 1.0f;
    static float testlaser_sizewab = 0.01f;
    static float testlaser_endw = 1.5f;
    float shovemom = 2.0f;
    float shovemax = 0.1f;
    float shove_extra = 0.1f;
    float g_unk0064d5b0 = 0.1f;
    float VehicleLoopTime = 1.5f;
    static float applygravity_extrahoveroffset = 0.0f;
    static int LukeAppGravHack = 1;
    float FORCEFROZENHEIGHT = 0.2f;
    float PUSHEDBACKHEIGHT = 0.2f;
    float MUDGRAVITY = -0.25f;
    float ZAPPEDBYFLOORHEIGHT = 0.2f;
    static float g_unk0064d568 = 2.0f;
    static float g_unk0064d56c = -1.8325958f;
    static float g_unk0064d570 = 2.0f;
    static float g_unk0064d574 = 2.0f;
    static float g_unk0066ac0c = 0.0f;
    GIZBUILDIT *BuildIt_FindNearest(WORLDINFO *world, GAMEOBJECT *object, int to_build);
    void BuildIt_SetHeadTarget(GIZBUILDIT *buildit, GAMEOBJECT *object);
    void BuildItPushAwayFromStart(GAMEOBJECT *object, GIZBUILDIT *buildit);
    void BuildItPushAwayFromEnd(GAMEOBJECT *object);
    int LevBuildIt_CanStart(WORLDINFO *world, GIZBUILDIT *buildit);
    void BuildIt_SetStepTime(GIZBUILDIT *buildit, GAMEOBJECT *object);
    extern unsigned char g_unk00643b62;
    static float g_unk0064d578 = -0.15f;
    static float g_unk0064d57c = 0.2f;
    extern int dagobah_training;
    extern float Fade;
    extern float ICONSIZE;
    extern int g_unk037007e4;
    void NuMtxGetEulerXYZ(NUMTX *matrix, NUANG *x, NUANG *y, NUANG *z);
    int SpeedersDroppedBack(void);
    GIZFORCEBLOWUP *FUN_004741d0(GAMEOBJECT *object);
    void NuLgtLaser(int type, float sizew, float sizel, float sizewab, NUVEC *origin, NUVEC *direction, unsigned int colour, float endw,
                    float length);
    int BoundingBoxToLine(NUVEC *minimum, NUVEC *maximum, NUMTX *matrix, NUVEC *from, NUVEC *to, float radius, NUVEC *point);
    GAMEOBJECT *GetOtherActivePlayer(GAMEOBJECT *object);
    int GoingForwardsAlongNarrowSock(GAMEOBJECT *object);
    void RememberPlayerIDs(int unknown, int first, int second);
    static float FORCEBLENDTIME = 0.5f;
    unsigned int g_unk0064d514 = 20480;
    static float ATATJUMPOUTHEIGHTMUL = 4.0f;
    static float ATATJUMPOUTTIMEMUL = 2.5f;
    static NUVEC SpeederChaseATATExitLandPos = {-159.0f, 6.87f, -17.6f};
    static GAMEOBJECT *ForceBackObj = NULL;
    static NUVEC *ForceBackPos = NULL;
    static int ForceBackType = 0;
    static float ForceBackRadius = 0.0f;
    static float ForceBackRadius2 = 0.0f;
    extern float EShadY;
    float FORCEGLOWTIME = 0.1f;
    extern int dagobah_training;
    float rocket_speed = 1.2f;
    static float JUMPENDTIME = 0.1f;
    static float MINFALLTIME = 0.2f;
    extern float map_jabbaawake;
    int OutSideSplineArea(NUVEC *position, NUGSPLINE *spline, NUVEC *edge_end, NUVEC *edge_start, int inside);
    extern NUVEC v000;
    extern unsigned char LevFlag[16];
    extern int objhitobj_noimpactsfx;
    void NuVecNeg(NUVEC *out, NUVEC *vector);
    static float speeder_offset_speed = 2.0f;
    /* Nothing in the game reads these two. */
    float g_unk0064d584 = 10.0f;
    char g_unk0064d588[3] = "03";
    static float speeder_smoke_rate = 5.0f;
    unsigned char disorientAxis = 7;
    int GetDefaultIdle(GAMEOBJECT *object);
    void UpdateCharacterIdle(GAMEOBJECT *object);
    void PlaySfxAndSetVolume(char *name, NUVEC *position, float volume);
    float SpeederChaseATATInOutMul(NUVEC *from, NUVEC *to);
    void AICreatureResumeScript(GAMEOBJECT *object);
    int MosEisleyC_PastBarrier(GAMEOBJECT *object);
    extern OBSTACLE *LevGizObst[];
    extern TAKEOVEROBJECT takeoverobjects[8];
    extern int num_takeoverobjects;
    void TakeOverGameObject2(GAMEOBJECT *object, GAMEOBJECT *vehicle, int blend_camera);
    static float buck_xzrange = 0.2f;
    static float buck_maxy = 0.1f;
    static float buck_miny = -0.01f;
    static NUVEC buck_offset = {0.0f, 0.0f, 1.0f};
    static float buck_jump_factor = 1.0f;
    static float buck_jump_time_mul = 1.0f;
    float ALLOWJUMPTIME = 0.2f;
    static i16 g_unk0064d2dc = 110;
    static i16 g_unk0064d2e0 = 80;
    static int g_unk0064d2e4 = 4;
    TURNANIM g_unk0064d2e8[27] = {
        {160, 0, 7.0f, 11.0f, -1},  {160, 0, 21.0f, 25.0f, -1},  {160, 0, 8.0f, 25.0f, 2},
        {160, 0, 0.0f, 11.0f, 3},   {160, 0, 22.0f, 999.0f, 3},  {225, 0, 7.0f, 11.0f, -1},
        {225, 0, 21.0f, 25.0f, -1}, {225, 0, 8.0f, 25.0f, 2},    {225, 0, 0.0f, 11.0f, 3},
        {225, 0, 22.0f, 999.0f, 3}, {142, 0, 15.0f, 999.0f, 2},  {142, 0, 0.0f, 15.0f, 3},
        {122, 0, 0.0f, 3.0f, -1},   {122, 0, 19.0f, 24.0f, -1},  {122, 0, 40.0f, 999.0f, -1},
        {122, 66, 0.0f, 3.0f, -1},  {122, 66, 19.0f, 24.0f, -1}, {122, 66, 40.0f, 999.0f, -1},
        {122, 0, 0.0f, 3.0f},       {122, 0, 20.0f, 999.0f},     {122, 0, 0.0f, 24.0f, 1},
        {122, 0, 0.0f, 999.0f, 1},  {122, 66, 0.0f, 3.0f},       {122, 66, 20.0f, 999.0f},
        {122, 66, 0.0f, 24.0f, 1},  {122, 66, 41.0f, 999.0f, 1}, {-1},
    };
    static float g_unk0064d554 = 45.0f;
    static float g_unk0064d558 = 88.0f;
    extern int g_unk037060b8;
    extern unsigned char g_unk00643a86;
    static float g_unk0066ac04 = 0.0f;
    int TerrainPlatId(void);
    float g_unk0066abd4 = 0.0f;
    extern int BonusWinner;
    extern GAMEOBJECT *CarWashHack;
    extern NUHSPECIAL LevHSpecial[];
    extern int disable_narrow_socks;
    extern float g_unk03706228;
    static float g_unk0064cebc = 0.7f;
    static float g_unk0064ced8 = 2.5f;
    static float g_unk0064cee0 = 1.2f;
    static float g_unk0064cee4 = 1.0f;
    static float g_unk0064cefc = 1.2f;
    static float g_unk0064d498 = 8.0f;
    static float g_unk0064d49c = 0.5f;
    int InNarrowSock(GAMEOBJECT *object);
    void GetBuildItPlayerPos(GAMEOBJECT *object, NUVEC *position, NUVEC *target);
    float AnimStopFrame(CHARACTER_MODEL_LAYERS *model, int animation);
    NUVEC *Grabber_GetGrabPos(struct GRABBER *grabber, int *index);
    float getCollision_SlowDownMul(GAMEOBJECT *object);
    int g_unk0066abd8 = 0;
    float g_unk0064ceec = 0.02f;
    float g_unk0064cef0 = 0.1f;
    float g_unk0064cef4 = 0.01f;
    float g_unk0064cef8 = 0.1f;
    BLADE BladeTab[4] = {
        {33, 511, 0, 56, 62, {255, 31}},
        {35, 509, 1, 57, 63, {30, 191, 15}},
        {37, 513, 2, 58, 64, {0, 191, 255}},
        {39, 515, 3, 59, 65, {200, 0, 255}},
    };
    static CHARACTER_CONTEXT_INFO PCContextInfoTable[70] = {
        {0},     {0},    {0x15},  {0x15},  {0x15}, {0x15},  {0x10}, {0x13}, {0x13}, {0x222}, {0x11},  {0x11},  {0x31}, {0x10},
        {0x11},  {0x11}, {0xb3},  {0x10},  {0x30}, {0x8},   {0x12}, {0x30}, {0x11}, {0x31},  {0x10},  {0x31},  {0x10}, {0x15},
        {0x33},  {0x2},  {0x31},  {0x2},   {0xb},  {0x10},  {0x11}, {0x9},  {0x8},  {0x113}, {0x113}, {0x92},  {0x32}, {0x30},
        {0x10},  {0xb4}, {0x190}, {0x110}, {0},    {0x10},  {0x33}, {0x13}, {0x33}, {0x10},  {0x13},  {0x30},  {0},    {0x30},
        {0x190}, {0x10}, {0x33},  {0x33},  {0x33}, {0x190}, {0xb0}, {0x30}, {0x33}, {0x33},  {0x33},  {0x100}, {0x33}, {0x31},
    };
    CHARACTER_CONTEXT_INFO *CInfo = &PCContextInfoTable[1];
}

/* the names of the actions */
char *g_unk0064cfd0[142] = {"walk",
                            "idle",
                            "fire",
                            "run",
                            "tiptoe",
                            "fall",
                            "jump",
                            "land",
                            "idle4",
                            "jump2",
                            "land2",
                            "force",
                            "flip",
                            "flipland",
                            "jump3",
                            "idle2",
                            "weaponin",
                            "weaponout",
                            "combojump",
                            "comboland",
                            "idle3",
                            "land3",
                            "shoot",
                            "run2",
                            "interface",
                            "weaponidle",
                            "block1",
                            "block2",
                            "block3",
                            "run3",
                            "crawl",
                            "lunge",
                            "lungeland",
                            "slam",
                            "slamland",
                            "open",
                            "hover",
                            "fly",
                            "left",
                            "force2",
                            "fall2",
                            "weaponback",
                            "up",
                            "pushed",
                            "in",
                            "out",
                            "combo1_1a",
                            "combo1_1b",
                            "combo1_2a",
                            "combo1_2b",
                            "combo1_3a",
                            "combo1_3b",
                            "combo1_3c",
                            "combo1_3d",
                            "combo2_1a",
                            "combo2_1b",
                            "combo2_2a",
                            "combo2_2b",
                            "combo2_3a",
                            "combo2_3b",
                            "combo2_3c",
                            "combo2_3d",
                            "shoot2",
                            "takehit",
                            "takehit2",
                            "tiptoe2",
                            "walk2",
                            "deactivated",
                            "deactivated2",
                            "deactivated3",
                            "deactivated4",
                            "interface2",
                            "interface3",
                            "interface4",
                            "hoverup",
                            "hoverdown",
                            "land4",
                            "fall3",
                            "fall4",
                            "fire2",
                            "eat",
                            "right",
                            "walkbackwards",
                            "punch",
                            "push",
                            "choked",
                            "zapped",
                            "punch2",
                            "punch3",
                            "lungefire",
                            "forwards",
                            "fallland",
                            "shootleft",
                            "shootright",
                            "shootback",
                            "pulllever",
                            "helmeton",
                            "build",
                            "idle5",
                            "idle6",
                            "idle7",
                            "idle8",
                            "attack",
                            "throw",
                            "pickup",
                            "drop",
                            "grabbed",
                            "attacked",
                            "slide",
                            "communicate",
                            "ride",
                            "helmeton2",
                            "throw2",
                            "throw3",
                            "ride_bantha",
                            "ride_dewback",
                            "ride_landspeeder",
                            "ride_tauntaun",
                            "ride_speederbike",
                            "ride_heavyrepeatingcannon",
                            "extra_tiptoe",
                            "extra_walk",
                            "extra_run",
                            "extra_fall",
                            "extra_idle",
                            "extra_weaponidle",
                            "extra_backflip",
                            "extra_jump",
                            "extra_jump2",
                            "extra_land",
                            "extra_land2",
                            "extra_lunge",
                            "extra_lungeland",
                            "extra_weaponin",
                            "extra_weaponout",
                            "activate",
                            "deactivate",
                            "walk3",
                            "rideluke",
                            "rideluke_running",
                            "splat",
                            "ride_troopercannon"};
ACTIONALIAS g_unk0064d208[19] = {
    {"run1", 3},
    {"idle1", 1},
    {"interface1", 24},
    {"deactivated1", 67},
    {"fall1", 5},
    {"fire1", 2},
    {"force1", 11},
    {"walk1"},
    {"tiptoe1", 4},
    {"jump1", 6},
    {"land1", 7},
    {"shoot1", 22},
    {"block", 26},
    {"takehit1", 63},
    {"punch1", 83},
    {"trooperaccess", 71},
    {"throw1", 103},
    {"hunteraccess", 72},
    {0},
};

extern "C" {
    static float g_unk0064d540 = 50.0f;
    extern int Done_AnyBHHatThrow;
    extern int Done_AnyTorpedo;
    static float g_unk0064d518 = 4.0f;
    static float g_unk0064d51c = 3.0f;
    float g_unk0064d520 = 0.8f;
    float g_unk0064d524 = 1.2f;
    float g_unk0064d528 = 0.4f;
    float FORCEGLOWSPRITESCALE = 1.125f;
    float FORCEGLOWHOLD = 0.333f;
    int lightning_type = 0;
    float lightning_sizew[2] = {0.02f, 0.02f};
    float lightning_sizel[2] = {0.1f, 0.1f};
    float lightning_sizewab[2] = {0.01f, 0.01f};
    float lightning_endw[2] = {0.1f, 0.1f};
    unsigned int lightning_col[2] = {0xff808040, 0xff808040};
    float GameDeflectPartGravity = -2.5f;
    float GameDeflectPartSpeed = 5.0f;
    float g_unk0064cec8 = -0.5f;
    float g_unk0064cecc = 1.0f;
    float g_unk0064ced0 = -1.25f;
    float g_unk0064ced4 = 2.5f;
    float g_unk0064cedc = 0.1f;
    extern ADDPART Default_ADDPART;
    extern int Done_AnyLever;
    extern int Done_AnyDroidPanel;
    extern int Done_AnyBHDroidPanel;
    extern int Done_AnyStormTrooperPanel;
    extern int Done_AnyBountyHunterPanel;

    static int IDLESPEEDINNARROWSOCKSONLY = 0;
    float TURNTIME = 1.0f;
    static float g_unk0064d4b4 = 0.95f;
    float g_unk0064d4c8 = 1.5f;
    float g_unk0064d4cc = 0.9f;
    float g_unk0064d4d0 = 0.5f;

    static int FindTeleport_Direction = 0;
    extern int Done_AnyTeleport;
    extern int CanDrawZipUpSwirls;
    extern int Done_AnyZipUp;
    extern int Done_YodaTakeOver;
    static float DRAGBOMBTARGETMSGSCALE = 2.0f;
    extern float AreaPickupScale;
    extern int Level;
    static float testlimit = 0.0017453294f;
    float g_unk0064d564 = 2.0f;
    void Move_BEAST(GAMEOBJECT *object);
    extern int Done_ATATTakeOver;
    extern int Done_AnyGrabberTakeOver;
    extern int Done_AnyBeastTakeOver;
    extern int Done_AnyVehicleTakeOver;
    extern int Done_AnyGetOut;
    extern int MiniCutCam;
    static float g_unk0064d504 = 0.75f;
    extern float g_unk0389f460;
    void PlayDieSfx(GAMEOBJECT *object);
    extern int CUTSKIPLOCK;
    extern float TOGGLEHOLDTIME;
    GAMEOBJECT *player_tag_to = NULL;
    GAMEOBJECT *player_tag_from = NULL;
    float player_tag_timer = 0.0f;
    int do_player_tag = 0;
    static float PlayerOpponent_Range2 = 0.0f;
    static float ForceOpponent_Range2 = 0.0f;
    static float ComboOpponent_Range2 = 0.0f;

    void ClearPlayerContext(GAMEOBJECT *object, int release_takeover);
    void ResetPlayerContexts(PLAYERPACKET *packet);
    void PlayJumpSfx(GAMEOBJECT *object, int type);
    void PlayLandSfx(GAMEOBJECT *object, int type);
    void AICreatureResumeScript(GAMEOBJECT *object);
    void ResetForceLineOfSight(GAMEOBJECT *object);
    float AnimListFrame(CHARACTER_MODEL_LAYERS *model, int animation, int index);
    float *AnimListFrameArray(CHARACTER_MODEL_LAYERS *model, int animation);
    float BlendTimeBetweenAnims(CHARACTER_MODEL_LAYERS *model, int source, int target);
    int GetDefaultIdle(GAMEOBJECT *object);
    void ResetCharacterIdle(GAMEOBJECT *object, int unknown, int animation);
    void NuSpecialUpdate(NUHSPECIAL *special);
    int AvailableToPlayer(unsigned int model_flags, int variant, unsigned int helper_type, int all);
    int ActivePlayerInRange(NUVEC *position, float range, float *distance);
    void DrawRopeSingle(NUVEC *start, NUVEC *end, float amount, struct numtl_s *material, float time, float grow_time, float spacing,
                        float scale);
}

/* Further on in the file in the original, not ported yet. */
int ShootCode(GAMEOBJECT *object, int pressed, int interact, int weapon, int unknown, int remote);
static void FUN_0048cf30(GAMEOBJECT *object, int pressed);
static void FUN_00499fb0(GAMEOBJECT *object, int pressed);

static __inline float MoveFabs(float value) {
    float result;
    *(int *)&result = *(int *)&value & 0x7fffffff;
    return result;
}

extern "C" u16 GetInputAngle(GAMEOBJECT *object, GAMEPAD *pad) {
    if (object->player_controlled && object->sock_index != -1 &&
        (WORLD->sock_sys->socks[object->sock_index].flags & SOCK_FLAG_MOVE_ANGLE) &&
        ((WORLD->level_idx != 54 && WORLD->level_idx != 154) || object->player.in_narrow_socket)) {
        return pad->input_angle + object->sock_heading + WORLD->sock_sys->socks[object->sock_index].input_yaw;
    }
    return pad->input_angle + GameCam->heading;
}

static int FUN_00489040(GAMEOBJECT *object) {
    NUVEC direction;
    if (!VehicleArea && object->player_controlled &&
        (object->player.character_context != 0 ||
         !(object->character_data->game_character->jump_duration * 0.5f > object->player.context_timer)) &&
        (object->player.pad->input_magnitude > 0.0f || object->velocity.x != 0.0f || object->velocity.z != 0.0f) &&
        !(object->ground_flags & 2) && object->contact_count && object->contact_normal.y > NU_COS_LUT(0x4000) &&
        object->contact_normal.y < NU_COS_LUT(0x2000) &&
        object->collision_min.y - object->floor_height > 0.035f * (object->bounds_half_height / 0.21f)) {
        if (object->player.pad->input_magnitude > 0.0f) {
            NuVecRotateY(&direction, &v001, object->movement_facing_angle);
        } else {
            direction.x = object->velocity.x;
            direction.y = 0.0f;
            direction.z = object->velocity.z;
            NuVecNorm(&direction, &direction);
        }
        if ((object->contact_position.x - object->position.x) * direction.x +
                (object->contact_position.z - object->position.z) * direction.z >
            0.0f) {
            return 1;
        }
    }
    return 0;
}

static int FUN_004891d0(int id) {
    if (id == 5) {
        return 1;
    } else if (id == 40) {
        return 1;
    } else if (id == 77) {
        return 1;
    } else if (id == 78) {
        return 1;
    } else {
        return id == 123;
    }
}

extern "C" float VehicleTurnOrLoopOffset(GAMEOBJECT *object) {
    if (object->player.character_context == CONTEXT_TURN) {
        int angle = (int)((1.0f - object->player.context_timer / object->player.context_duration) * 65536.0f + 16384.0f);
        return object->character_data->game_character->loop_height * ((1.0f - NU_SIN_LUT(angle)) * 0.5f) * 0.5f;
    }
    if (object->player.character_context == CONTEXT_LOOP) {
        int angle = (int)((1.0f - object->player.context_timer / object->player.context_duration) * 65536.0f + 16384.0f);
        return object->character_data->game_character->loop_height * ((1.0f - NU_SIN_LUT(angle)) * 0.5f);
    }
    return 0.0f;
}

extern "C" float GetHoverPosY(GAMEOBJECT *object) {
    if (object->character_data->model_flags & 0x2000) {
        float offset = VehicleTurnOrLoopOffset(object);
        float height;
        if (object->ground_layer == 7) {
            return object->water_height + offset;
        }
        height = object->floor_height;
        if (height != NO_FLOOR) {
            if (object->water_height != NO_FLOOR && height < object->water_height) {
                height = object->water_height;
            }
            if (WORLD->current_level->hover_height != 0.0f) {
                return height + WORLD->current_level->hover_height + offset;
            }
            return height + object->character_data->game_character->hover_height + offset;
        }
    }
    return NO_FLOOR;
}

extern "C" float GetVehicleHoverHeight(GAMEOBJECT *object, float *offset) {
    float height;
    int close;
    if (object->gravity_height != 1.0e9f) {
        height = object->gravity_height;
    } else {
        if (WORLD->current_level->hover_height != 0.0f) {
            height = WORLD->current_level->hover_height;
        } else {
            height = object->character_data->game_character->hover_height;
            if (object->id == 25 && WORLD->level_idx == 140 && disable_narrow_socks != 0) {
                height *= 0.5f;
            }
        }
    }
    close = 0;
    if (WORLD->level_idx == 140) {
        if ((disable_narrow_socks == 0 && object->player_index != -1 && object->movement_spline_position.spline == NULL &&
             Player[0] != NULL && Player[0]->player.takeover_source != NULL && Player[0]->id == 25 && Player[1] != NULL &&
             Player[1]->player.takeover_source != NULL && Player[1]->id == 25)) {
            close = 1;
        }
    } else if ((object->player_controlled && Player[0] != NULL && (Player[0]->character_data->model_flags & 0x2000) &&
                (Player[0]->player_controlled || Player[0]->player.character_context == 37) && Player[1] != NULL &&
                (Player[1]->character_data->model_flags & 0x2000) &&
                (Player[1]->player_controlled || Player[1]->player.character_context == 37))) {
        close = 1;
    }
    if (close) {
        float half_heights = (Player[0]->bounds_half_height + Player[1]->bounds_half_height) * 0.6f;
        float radii = Player[0]->bounds_radius + Player[1]->bounds_radius;
        float far_distance = radii * 3.0f;
        float near_distance = radii * radii;
        far_distance *= far_distance;
        float distance = NuVecXZDistSqr(&Player[0]->position, &Player[1]->position, NULL);
        float amount;
        float low;
        if (distance < near_distance) {
            amount = 1.0f;
        } else if (distance < far_distance) {
            amount = 1.0f - (distance - near_distance) / (far_distance - near_distance);
        } else {
            amount = 0.0f;
        }
        half_heights *= amount;
        low = height - half_heights;
        if (low < half_heights) {
            low = half_heights - low;
        } else {
            low = 0.0f;
        }
        if (object == Player[0]) {
            height = height + half_heights;
            if (offset != NULL) {
                *offset = half_heights;
            }
        } else {
            height = height - half_heights;
            if (offset != NULL) {
                *offset = -half_heights;
            }
        }
        height += low;
    } else if (offset != NULL) {
        *offset = 0.0f;
    }
    if (WORLD->level_idx == 68 && (TerSurface[object->ground_layer + 32].flags & 1)) {
        return 0.0f;
    }
    return height;
}

extern "C" int UnderWater(GAMEOBJECT *object) {
    if ((object->ground_layer == 1 || object->ground_layer == 9) && object->collision_position.y <= object->water_height) {
        return 1;
    }
    return 0;
}

extern "C" int IntersectWater(GAMEOBJECT *object) {
    if (object->ground_layer != 1 && object->ground_layer != 9) {
        return 0;
    }
    if (object->collision_max.y < object->water_height) {
        return 0;
    }
    if (object->collision_min.y > object->water_height) {
        return 0;
    }
    return 1;
}

extern "C" void ResetCode(GAMEOBJECT *object) {
    object->player.unknown_e20_4 = 0;
    object->player.unknown_e20_5 = 0;
    object->player.unknown_e20_17 = 0;
    object->player.flags_e24 &= 0x3ff7;
    object->player.shot_bolt = -1;
    object->player.slam_effect = -1;
    if (object->id == 124 && (FreePlay || WORLD->level_idx == 176)) {
        object->helmet = 6;
    }
    if ((object->character_data->model_flags & 0x4000000) && object->player.torpedo != NULL &&
        (object->id == 141 || object->id == 147 || object->id == 143 || object->id == 142 || object->id == 119 || object->id == 114 ||
         object->id == 112 || object->id == 108)) {
        object->player.torpedo->count = 0;
    }
    if (object->flags_ef4 & 1) {
        float amount;
        object->player.flags_e20 &= ~0x10000000;
        amount = qrand();
        object->player.context_position_offset.x = (amount * (1.0f / 65535.0f)) * 0.03f - 0.015f;
        amount = qrand();
        object->player.context_position_offset.y = (amount * (1.0f / 65535.0f)) * 0.03f - 0.015f;
        amount = qrand();
        object->player.context_position_offset.z = (amount * (1.0f / 65535.0f)) * 0.03f - 0.015f;
        object->player.incoming_bolt = NULL;
        object->player.incoming_melee = NULL;
        object->player.incoming_special = NULL;
        object->player.incoming_part = NULL;
        object->player.flags_e20 &= ~4;
        if (object->player.character_context != 10) {
            object->player.flags_e20 &= ~0x2000;
        }
        object->player.flags_e20 &= ~0x408000;
        object->player.sabre_flags = 1;
        object->player.glow_pending = NULL;
        object->player.terrain_origin_floor_offset = 0.0f;
        object->player.blade_colours[0] = object->player.blade_colours[1] = object->player.blade_colours[2] =
            object->player.blade_colours[3] = 0xff;
        object->anim_packet.overlay_animation = -1;
        if (object->character_data->game_character->variant != 1 && object->id != 90 && !(object->character_data->model_flags & 0x40)) {
            object->player.jump_variant_state = 0;
        }
        object->player.flags_e24 &= ~0x40;
        if (object->player.dynamic_light_id != -1) {
            rtlDynamicEnable(object->player.dynamic_light_id, 0);
        }
        object->joint_override_count = 0;
        object->player.tag_flags &= ~1;
        if (object->ground_flags) {
            object->player.ground_contact_grace_timer = ALLOWJUMPTIME;
        } else if (object->player.ground_contact_grace_timer > 0.0f) {
            object->player.ground_contact_grace_timer -= FRAMETIME;
        }
        GameObjectNearFloor(object, &object->player.nearby_floor_distance);
        object->player.pre_reset_hover_height = GetHoverPosY(object);
        if (object->character_data->game_character->streak_color != 0xff) {
            if (ExtrasCheats[9].on) {
                object->player.blade_index = 3;
            } else {
                object->player.blade_index = object->character_data->game_character->streak_color;
            }
        } else {
            object->player.blade_index = -1;
        }
    }
}

extern "C" void MoveInactiveVehicle(GAMEOBJECT *object, int a, GAMEOBJECT **followed) {
    NUVEC target;
    GAMEOBJECT *other;
    object->target_velocity.x = object->target_velocity.y = object->target_velocity.z = 0.0f;
    if (object == Player[0]) {
        target = Player[1]->position;
        other = Player[1];
    } else if (object == Player[1]) {
        target = Player[0]->position;
        other = Player[0];
    } else {
        float count = 0.0f;
        target = v000;
        if (Player[0] != NULL) {
            NuVecAdd(&target, &target, &Player[0]->position);
            count += 1.0f;
        }
        if (Player[1] != NULL) {
            NuVecAdd(&target, &target, &Player[1]->position);
            count += 1.0f;
        }
        if (count > 0.0f) {
            NuVecScale(&target, &target, 1.0f / count);
        }
        other = NULL;
    }
    SeekVec(&object->position, &object->position, &target, 10.0f);
    object->velocity = object->target_velocity;
    if (other != NULL) {
        object->facing_angle = object->movement_facing_angle = object->movement_angle = other->movement_angle;
    }
    if (followed != NULL) {
        *followed = other;
    }
    object->player.delayed_turn_timer = 0.0f;
    object->player.boundary_turn_timer = 0.0f;
}

int FaceOpponent(GAMEOBJECT *object, NUVEC *position) {
    if (position == NULL) {
        if (object->player.force_target != NULL) {
            if (object->player.force_target->flags_1fc_bit_0 && object->player.force_target->character &&
                !object->player.force_target->dead) {
                position = &object->player.force_target->position;
            }
        } else if (object->player.force_opponent != NULL) {
            position = &object->player.force_opponent->position;
        }
    }
    if (position != NULL) {
        object->movement_facing_angle = NuAtan2D(position->x - object->position.x, position->z - object->position.z);
        return 1;
    }
    return 0;
}

/* A speed for the pad: as it is, twice or three times by how far the stick is. */
static float FUN_00489b40(GAMEOBJECT *object, float scale) {
    float speed = object->character_data->game_character->run_speed * scale * (1.0f / 3.0f);
    if ((object->character_data->game_character->walk_speed + object->character_data->game_character->tiptoe_speed) * 0.5f >=
        object->player.pad->input_magnitude) {
        return speed;
    }
    if ((object->character_data->game_character->run_speed + object->character_data->game_character->walk_speed) * 0.5f >=
        object->player.pad->input_magnitude) {
        return speed * 2.0f;
    }
    return speed * 3.0f;
}

static int StepBackFromTarget(GAMEOBJECT *object) {
    if (object->player.force_opponent != NULL) {
        float distance = NuVecXZDistSqr(&object->collision_position, &object->player.force_opponent->position, NULL);
        float range = object->collision_radius * 3.0f;
        if (distance < range * range) {
            float speed = NuFsqrt(distance) / range * -1.0f;
            object->target_velocity.x = speed * NU_SIN_LUT(object->movement_facing_angle);
            object->target_velocity.z = speed * NU_COS_LUT(object->movement_facing_angle);
            return 1;
        }
    }
    return 0;
}

static int Pushing(GAMEOBJECT *object, u16 *angle, int *material) {
    if (object->player_controlled && object->player.pad->input_magnitude > 0.0f && object->contact_count &&
        MoveFabs(object->contact_normal.y) < NU_COS_LUT(g_unk0064d2e0 * 65536 / 360)) {
        u16 input_angle = GetInputAngle(object, object->player.pad);
        int contact_angle = NuAtan2D(object->contact_normal.x, object->contact_normal.z);
        int difference = RotDiff(input_angle, contact_angle);
        if (abs(difference) > g_unk0064d2dc * 65536 / 360) {
            if (angle != NULL) {
                *angle = contact_angle;
            }
            if (material != NULL) {
                *material = (signed char)object->contact_material[0];
            }
            return 1;
        }
    }
    if (material != NULL) {
        *material = -1;
    }
    return 0;
}

static void SetPushAngle(GAMEOBJECT *object) {
    u16 angle;
    int turn;
    if (Pushing(object, &angle, NULL)) {
        turn = 0;
        if (object->player.pushed_spinner != NULL && object->player.character_context == CHARACTER_CONTEXT_PUSH_SPINNER &&
            (object->player.pushed_spinner->flags & 0x40)) {
            turn = object->player.pushed_spinner->flags & 1 ? -g_unk0064d2e4 : g_unk0064d2e4;
        }
        object->movement_facing_angle = angle + (turn + 180) * 65536 / 360;
    }
}

static int FUN_00489dd0(GAMEOBJECT *object, GAMEOBJECT *other) {
    if (object->player_controlled && object->player.keep_time > 0.0f) {
        return 0;
    }
    if (object->character_model->action_animations[102] != NULL && other->character_model->action_animations[107] != NULL) {
        if (object->character_data->game_character->variant == 4) {
            if (other->character_data->game_character->variant == 0) {
                return 1;
            }
        } else if (object->character_data->game_character->variant == 10) {
            if (other->character_data->game_character->variant == 6) {
                return 2;
            }
        }
    }
    return 0;
}

extern "C" int ReleaseSpecialAttack(GAMEOBJECT *object) {
    if (object->player.character_context == CONTEXT_FORCE && object->player.context_animation == 102 &&
        object->player.force_target != NULL && object->player.force_target->player.character_context == CONTEXT_FORCED) {
        object->player.force_target->player.character_context = CHARACTER_CONTEXT_NONE;
        return 1;
    }
    return 0;
}

extern "C" void CancelSpecialAttack(GAMEOBJECT *object) {
    GAMEOBJECT *target;
    if (object->player.character_context == CONTEXT_FORCED ||
        (object->player.character_context == CONTEXT_FORCE && object->player.context_animation == 102)) {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
        target = object->player.force_target;
        if (target != NULL && (target->player.character_context == CONTEXT_FORCED ||
                               (target->player.character_context == CONTEXT_FORCE && target->player.context_animation == 102))) {
            target->player.character_context = CHARACTER_CONTEXT_NONE;
        }
    }
}

static void FUN_00489f00(GAMEOBJECT *object, NUVEC *velocity) {
    TURNANIM *turn;
    float *time;
    if (object->movement_angle != object->previous_movement_angle) {
        for (turn = g_unk0064d2e8; turn->id != -1; turn++) {
            if (object->id == turn->id) {
                time = AnimPlaying(&object->anim_packet, turn->animation, 1, 1);
                if (time != NULL && *time >= turn->start_time && *time <= turn->end_time) {
                    if (turn->locator == -1) {
                        object->facing_angle = object->movement_facing_angle = object->movement_angle = object->previous_movement_angle;
                    } else if (object->character_model->points_of_interest[turn->locator] != NULL) {
                        NUVEC foot;
                        NUVEC offset;
                        NUVEC turned;
                        int difference = RotDiff(object->previous_movement_angle, object->movement_angle);
                        foot = *(NUVEC *)&object->player.locator_matrices[turn->locator]._30;
                        NuVecSub(&offset, &foot, &object->position);
                        NuVecRotateY(&turned, &offset, -difference);
                        NuVecAdd(&turned, &turned, &object->start_position);
                        NuVecSub(&offset, &foot, &turned);
                        NuVecScale(&offset, &offset, 1.0f / FRAMETIME);
                        velocity->x -= offset.x;
                        velocity->z -= offset.z;
                    }
                    return;
                }
            }
        }
    }
}

extern "C" void VehicleCollisionCode(GAMEOBJECT *object) {
    static float hitmag = 0.6f;
    static int WALLHITTOL = 45;
    static int DEADONTOL = 10;
    static float magdif;
    NUVEC normal;
    NUVEC velocity;
    NUVEC position;
    NUVEC contact;
    NUVEC *contact_position;
    NUVEC *contact_normal;
    float height;
    int speeder_level;
    int sound;
    int debris;
    int damage;
    int angle;
    if ((object->player.character_context == CHARACTER_CONTEXT_NONE || object->player.character_context == CONTEXT_ROLL) &&
        !(GamePlayTimer.time_elapsed < 1.0f)) {
        speeder_level = Level == 140;
        if (object->player_index != -1 && (object->flags_1fc & 0x80) && object->contact_count) {
            contact_position = &object->contact_position;
            contact_normal = &object->contact_normal;
            contact = *contact_position;
            height = qrand() * (object->bounds_half_height * (1.0f / 65535.0f));
            contact.y = object->contact_position.y - object->bounds_half_height * 0.5f + height;
            switch (object->id) {
                case 25:
                    debris = 105;
                    sound = 98;
                    break;
                case 31:
                case 32:
                    debris = 97;
                    sound = 98;
                    break;
                default:
                    debris = -1;
                    sound = -1;
                    break;
            }
            if (debris != -1) {
                position = contact;
                if (object->id == 25) {
                    position.x += 0.3f * (qrand() * (1.0f / 65535.0f)) - 0.15f;
                    position.z += 0.3f * (qrand() * (1.0f / 65535.0f)) - 0.15f;
                }
                AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[debris].effect, &position, 52, FRAMETIME, 0, 0, 0);
            }
            if (contact_normal->y <= 0.574f && contact_normal->y >= -0.574f &&
                object->horizontal_velocity_magnitude > object->character_data->game_character->idle_speed) {
                NuVecNorm(&normal, contact_normal);
                velocity = object->player.reset_velocity;
                NuVecNorm(&velocity, &velocity);
                velocity.x = -velocity.x;
                velocity.z = -velocity.z;
                height = normal.x * velocity.x + normal.z * velocity.z;
                angle = NuACos(height);
                if (speeder_level && angle < DEADONTOL * 65536 / 360 &&
                    object->horizontal_velocity_magnitude >
                        (object->character_data->game_character->walk_speed + object->character_data->game_character->tiptoe_speed) *
                            0.5f) {
                    damage = object->max_hitpoints;
                } else {
                    if (angle >= WALLHITTOL * 65536 / 360) {
                        return;
                    }
                    magdif = (object->player.pre_terrain_speed - object->player.post_terrain_speed) *
                             (1.0f / object->character_data->game_character->run_speed);
                    if (!(magdif > hitmag)) {
                        return;
                    }
                    damage = 1;
                }
                ObjHitObj(NULL, object, damage, 0);
                if (sound != -1) {
                    AddGameDebris(WORLD->game_debris_sys, sound, contact_position);
                }
            }
        }
    }
}

extern "C" float GetVehicleAreaRememberSpeed(void) {
    float speed = 0.0f;
    float count;
    if (VehicleArea) {
        count = 0.0f;
        if (Player[0] != NULL && Player[0]->player_controlled) {
            speed += Player[0]->player.speed_boost;
            count += 1.0f;
        }
        if (Player[1] != NULL && Player[1]->player_controlled) {
            speed += Player[1]->player.speed_boost;
            count += 1.0f;
        }
        if (count > 1.0f) {
            speed /= count;
        }
        if (speed < 0.25f) {
            speed = 0.25f;
        }
    }
    return speed;
}

extern "C" float GetVehicleSpeedMul(GAMEOBJECT *object, float speed) {
    if (object->player.character_context == CONTEXT_TURN || object->player.character_context == CONTEXT_LOOP ||
        object->player.character_context == CONTEXT_ROLL) {
        speed = object->character_data->game_character->run_speed;
    } else if (object->player_controlled && object->player.in_narrow_socket && WORLD->level_idx == 54 &&
               object->sock_index == g_unk0063c138[0].sock && object->sock_position.distance < g_unk0063c138[0].start) {
        speed = (speed - object->character_data->game_character->idle_speed) /
                (object->character_data->game_character->run_speed - object->character_data->game_character->idle_speed);
        if (speed < 0.0f) {
            speed = 0.0f;
        }
        speed = ((speed * 0.5f) + 0.5f) * object->character_data->game_character->run_speed;
    } else if (object->player_controlled) {
        if (!IDLESPEEDINNARROWSOCKSONLY || object->player.in_narrow_socket) {
            if (speed < object->character_data->game_character->idle_speed) {
                speed = object->character_data->game_character->idle_speed;
            }
        } else {
            speed = (speed - object->character_data->game_character->idle_speed) /
                    (object->character_data->game_character->run_speed - object->character_data->game_character->idle_speed) *
                    object->character_data->game_character->run_speed;
        }
    } else {
        CHARACTERDATA *data = object->character_data;
        speed = (speed - data->game_character->idle_speed) / (data->game_character->run_speed - data->game_character->idle_speed) *
                data->game_character->run_speed;
    }
    if (speed < 0.0f) {
        speed = 0.0f;
    }
    return speed / object->character_data->game_character->run_speed;
}

extern "C" void MovePlayer_VEHICLEDIRECTIONAL(GAMEOBJECT *object) {
    GAMEPAD *pad = object->player.pad;
    GAMEOBJECT *other;
    NUVEC wash_delta;
    NUVEC end;
    NUVEC start;
    NUVEC separation;
    int outside;
    u16 narrow_angle;
    u16 input_angle;
    int difference;
    int degrees;
    int normal_angle;
    int tangent;
    u16 wanted;
    int forwards;
    int ahead;
    int lean;
    float turn_scale;
    float heading_rate = 10.0f;
    int inside = 0;
    float seek_rate;
    float scale;
    float speed;
    float half;
    float time;
    float along;
    float distance;
    float inner;
    float outer;
    float amount;
    float factor;
    float rate;
    PLAYERCHARACTERCONFIG *config;

    if (CarWashHack == NULL && object->id == 10 && WORLD->level_idx == 21 && NuSpecialExistsFn(&LevHSpecial[0])) {
        NUVEC *position = NuSpecialGetDrawPos(&LevHSpecial[0]);
        if (NuVecXZDistSqr(position, &object->collision_position, &wash_delta) < 0.36f) {
            CarWashHack = object;
            if ((object->character_data->game_character->run_speed + object->character_data->game_character->walk_speed) * 0.5f <
                    pad->input_magnitude &&
                (LevGizObst[0] == NULL || Obstacle_AtStart(LevGizObst[0]))) {
                CarWashHack = NULL;
            }
        }
    }
    object->player.flags_e24 &= ~4;
    narrow_angle = (object->player.in_narrow_socket = InNarrowSock(object)) ? object->sock_heading : 0;
    if (object->player.character_context != CONTEXT_TURN) {
        object->player.flags_e24 &= ~0x400;
    }
    if (object->player.delayed_turn_timer > 0.0f && object->player.character_context != CONTEXT_TURN &&
        object->player.character_context != CONTEXT_LOOP && object->player.character_context != CONTEXT_ROLL) {
        object->player.delayed_turn_timer -= FRAMETIME;
    }
    if ((object->player.flags_e20 & 0x40) && object->player.character_context != CONTEXT_DROP_IN &&
        object->player.character_context != CONTEXT_DROP_OUT) {
        MoveInactiveVehicle(object, 0, &other);
        if (other != NULL) {
            object->facing_angle = object->movement_facing_angle = object->movement_angle = other->movement_angle;
            object->velocity = other->velocity;
            object->player.speed_boost = other->player.speed_boost;
            object->player.secondary_lean_angle = object->player.tertiary_lean_angle = object->player.movement_lean_angle = 0;
        }
    } else {
        input_angle = GetInputAngle(object, pad);
        object->player.flags_e20 |= 0x40000000;
        object->target_velocity.y = 0.0f;
        object->player.unknown_660 = input_angle;
        if (object->player.boundary_turn_timer > 0.0f) {
            object->player.boundary_turn_timer -= FRAMETIME;
        }
        turn_scale = 0.0f;
        if (object->flags_ef0 & 0x80) {
            object->movement_angle = object->facing_angle = object->movement_facing_angle = input_angle;
        } else {
            if (object == CarWashHack) {
                object->movement_facing_angle = 0x4000;
                heading_rate = 3.0f;
            } else if (pad->input_magnitude > 0.0f && object->player.character_context != CONTEXT_TURN &&
                       object->player.character_context != CONTEXT_LOOP && object->player.character_context != CONTEXT_ROLL &&
                       object->player.character_context != CONTEXT_DROP_IN && object->player.character_context != CONTEXT_DROP_OUT &&
                       object->player.character_context != 24 && !AnimPlaying(&object->anim_packet, 12, 1, 1) &&
                       !AnimPlaying(&object->anim_packet, 6, 1, 1)) {
                if (object->player.in_narrow_socket && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && WORLD->level_idx == 54 &&
                    object->sock_index == g_unk0063c138[0].sock && object->sock_position.distance < g_unk0063c138[0].start) {
                    turn_scale = 0.5f;
                } else if (object->player.in_narrow_socket &&
                           (WORLD->level_idx == 156 || WORLD->level_idx == 157 || WORLD->level_idx == 158)) {
                    turn_scale = 0.5f;
                } else if (WORLD->level_idx == 140 && !disable_narrow_socks) {
                    turn_scale = 0.75f;
                }
                speed = (NuFsqrt(object->velocity.x * object->velocity.x + object->velocity.z * object->velocity.z) -
                         object->character_data->game_character->tiptoe_speed) /
                        (object->character_data->game_character->run_speed - object->character_data->game_character->tiptoe_speed);
                if (speed < 0.0f) {
                    speed = 0.0f;
                } else if (speed > 1.0f) {
                    speed = 1.0f;
                }
                rate = (object->character_data->game_character->turn_rate_2 - object->character_data->game_character->turn_rate) * speed +
                       object->character_data->game_character->turn_rate;
                if (object->player.in_narrow_socket) {
                    rate *= (object->player.speed_boost * -0.25f) + 1.0f;
                    if (turn_scale != 0.0f) {
                        rate *= turn_scale;
                    }
                }
                object->movement_facing_angle = TurnRot(object->movement_facing_angle, input_angle, (int)(rate * 65536.0f));
                if (object->player.in_narrow_socket) {
                    difference = RotDiff(narrow_angle, object->movement_facing_angle);
                    degrees = (int)((object->player.speed_boost * -30.0f) + 60.0f);
                    if ((float)degrees < 0.0f) {
                        degrees = 0;
                    }
                    if (turn_scale != 0.0f) {
                        degrees = (int)(degrees * turn_scale);
                    }
                    if (abs(difference) <= 0x4000) {
                        if (difference < -degrees * 65536 / 360) {
                            object->movement_facing_angle = narrow_angle - degrees * 65536 / 360;
                        } else if (difference > degrees * 65536 / 360) {
                            object->movement_facing_angle = narrow_angle + degrees * 65536 / 360;
                        }
                    } else if (difference > 0 && difference < (180 - degrees) * 65536 / 360) {
                        object->movement_facing_angle = narrow_angle + (180 - degrees) * 65536 / 360;
                    } else if (difference < 0 && difference > (degrees - 180) * 65536 / 360) {
                        object->movement_facing_angle = narrow_angle + (degrees - 180) * 65536 / 360;
                    }
                }
            } else if (object->player.in_narrow_socket &&
                       (pad->input_magnitude == 0.0f || object->player.character_context == CONTEXT_TURN ||
                        object->player.character_context == CONTEXT_LOOP || object->player.character_context == CONTEXT_ROLL)) {
                difference = abs(RotDiff(narrow_angle, object->movement_facing_angle));
                wanted = difference <= 0x4000 ? narrow_angle : narrow_angle + 0x8000;
                rate = object->player.character_context != CONTEXT_TURN && object->player.character_context != CONTEXT_LOOP &&
                               object->player.character_context != CONTEXT_ROLL
                           ? object->character_data->game_character->turn_rate * 0.25f
                           : object->character_data->game_character->turn_rate;
                object->movement_facing_angle = TurnRot(object->movement_facing_angle, wanted, (int)(rate * 65536.0f));
            }
            if (object->player.character_context == CHARACTER_CONTEXT_NONE && object->contact_count &&
                MoveFabs(object->contact_normal.y) < NU_COS_LUT(0x3555)) {
                if ((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && !(object->character_data->game_character->flags & 0x10000) &&
                    WORLD->level_idx != 140) {
                    normal_angle = NuAtan2D(object->contact_normal.x, object->contact_normal.z);
                    if (object->player.pad->input_magnitude == 0.0f || abs(RotDiff(normal_angle, object->player.unknown_660)) > 0x4000) {
                        difference = RotDiff(normal_angle, object->movement_angle);
                        if (abs(difference) > 0x4000) {
                            tangent = difference < 0 ? normal_angle - 0x4000 : normal_angle + 0x4000;
                            if (object->player.boundary_turn_timer > 0.0f && RotDiff(object->player.unknown_664, normal_angle) > 0x2aaa &&
                                abs(RotDiff(object->movement_angle, normal_angle)) >= 0x4000) {
                                object->movement_facing_angle =
                                    (int)(object->player.unknown_664 + RotDiff(object->player.unknown_664, normal_angle) * 0.5f + 32768.0f);
                                object->player.flags_e24 |= 0x400;
                            } else {
                                object->movement_facing_angle = tangent;
                                object->player.unknown_664 = normal_angle;
                            }
                            object->player.boundary_turn_timer = 0.1f;
                        }
                    }
                }
            } else if ((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && !(object->character_data->game_character->flags & 0x10000)) {
                outside = OutSideSplineArea(&object->collision_position, WORLD->camera_splines[0], &end, &start, 0);
                if (!outside) {
                    inside = OutSideSplineArea(&object->collision_position, WORLD->camera_splines[1], &end, &start, 1);
                }
                if (!(object->flags_1f8 & 0x400) && !(object->player.flags_e24 & 0x400) && (outside || inside)) {
                    NUVEC edge;
                    edge.x = -(start.z - end.z);
                    edge.z = start.x - end.x;
                    object->movement_facing_angle = NuAtan2D(edge.x, edge.z);
                    object->player.flags_e24 |= 0x400;
                    object->player.boundary_turn_timer = 0.1f;
                }
            }
            object->movement_angle = object->facing_angle = SeekRot(object->facing_angle, object->movement_facing_angle, heading_rate);
        }
        seek_rate = object->character_data->game_character->acceleration;
        if ((object->character_data->game_character->flags & CHARACTER_GAME_CAN_TAKE_OVER) && object->player.takeover_source == NULL) {
            seek_rate = 5.0f;
        }
        if (object->movement_direction.x != 0.0f || object->movement_direction.z != 0.0f) {
            object->target_velocity.x = object->movement_direction.x;
            object->target_velocity.z = object->movement_direction.z;
            object->movement_direction.x = object->movement_direction.z = 0.0f;
            object->player.flags_e24 |= 4;
        } else if (object == CarWashHack) {
            seek_rate = 5.0f;
            object->target_velocity.x = wash_delta.x * 3.0f;
            object->target_velocity.z = wash_delta.z * 3.0f;
        } else {
            if (object->player.character_context == CONTEXT_ROLL) {
                object->player.speed_boost = scale = 1.0f;
            } else if (object->player.character_context == CONTEXT_LOOP) {
                object->player.speed_boost =
                    NU_SIN_LUT((int)((1.0f - object->player.context_timer / object->player.context_duration) * 65536.0f + 16384.0f));
                scale = 1.0f;
            } else if (object->player.character_context == CONTEXT_TURN) {
                half = object->player.context_duration * 0.5f;
                object->player.speed_boost = half <= object->player.context_timer
                                                 ? 1.0f - (object->player.context_duration - object->player.context_timer) / half
                                                 : -(1.0f - object->player.context_timer / half);
                scale = 1.0f;
            } else {
                scale = 1.0f;
                if (object->player_index != -1 && Fade > -0.1f) {
                    object->player.speed_boost = g_unk03706228;
                } else {
                    config = object->character_data->game_character;
                    time = config->slow_down_time;
                    if (pad->input_magnitude > 0.0f && object->player.character_context != CONTEXT_DROP_IN &&
                        object->player.character_context != CONTEXT_DROP_OUT) {
                        if (object->water_intersects) {
                            scale = (object->water_height - object->collision_min.y) / object->bounds_half_height;
                            if (scale < 0.0f) {
                                scale = 0.0f;
                            } else if (scale > 0.5f) {
                                scale = g_unk0064cebc;
                            } else {
                                scale = 1.0f - (1.0f - g_unk0064cebc) * scale * 2.0f;
                            }
                        }
                        if (object->run_speed_override != 1.0e9f) {
                            speed = GetVehicleSpeedMul(object, object->run_speed_override);
                        } else {
                            if (WORLD->level_idx == 140 && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && !disable_narrow_socks) {
                                speed =
                                    GetVehicleSpeedMul(object, (pad->input_magnitude / object->character_data->game_character->run_speed *
                                                                object->character_data->game_character->run_speed * 0.25f) +
                                                                   (object->character_data->game_character->run_speed * 0.75f));
                            } else {
                                speed = GetVehicleSpeedMul(object, pad->input_magnitude);
                            }
                            if (speed > object->player.speed_boost) {
                                time = config->speed_up_time;
                            }
                        }
                    } else if (WORLD->level_idx == 140 && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && !disable_narrow_socks) {
                        speed = GetVehicleSpeedMul(object, config->run_speed * 0.75f);
                    } else {
                        speed = 0.0f;
                        if ((!IDLESPEEDINNARROWSOCKSONLY || object->player.in_narrow_socket) &&
                            (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                            if (object->player.in_narrow_socket && WORLD->level_idx == 54 && object->sock_index == g_unk0063c138[0].sock &&
                                object->sock_position.distance < g_unk0063c138[0].start) {
                                speed = (config->run_speed * 0.5f) / config->run_speed;
                            } else {
                                speed = config->idle_speed / config->run_speed;
                            }
                        }
                    }
                    rate = (1.0f / time) * FRAMETIME;
                    object->player.speed_boost = SeekLinearF(object->player.speed_boost, speed, rate);
                }
            }
            speed = object->character_data->game_character->run_speed * object->player.speed_boost;
            if (object->player_controlled && object->player.in_narrow_socket && WORLD->level_idx == 54 &&
                object->sock_index == g_unk0063c138[0].sock && object->sock_position.distance < g_unk0063c138[0].start) {
                speed += speed;
            } else if (object->player_controlled && (WORLD->level_idx == 156 || WORLD->level_idx == 157 || WORLD->level_idx == 158)) {
                speed = (getCollision_SlowDownMul(object) * 1.5f) * speed;
            } else if (object->id == 25 && WORLD->level_idx == 140 && disable_narrow_socks) {
                speed *= 0.333f;
            }
            if (object->player.in_narrow_socket) {
                other = GetOtherActivePlayer(object);
                if (other != NULL && other->player.in_narrow_socket) {
                    forwards = GoingForwardsAlongNarrowSock(object);
                    if (forwards == GoingForwardsAlongNarrowSock(other)) {
                        NUVEC direction;
                        NuVecRotateY(&direction, &v001, object->sock_heading);
                        NuVecSub(&separation, &other->position, &object->position);
                        along = separation.x * direction.x + separation.z * direction.z;
                        distance = MoveFabs(along);
                        inner = (other->bounds_radius + object->bounds_radius) * 2.0f;
                        if (distance > inner) {
                            outer = (other->bounds_radius + object->bounds_radius) * 5.0f + 0.1f;
                            amount = distance > outer ? 1.0f : (distance - inner) / (outer - inner);
                            ahead = forwards ? along > 0.0f : along < 0.0f;
                            factor = other->dead ? 1.0f : 0.75f;
                            if (!ahead) {
                                speed *= 1.0f - factor * amount;
                            }
                        }
                    }
                }
            }
            object->target_velocity.z = speed * scale;
            if (object->player.character_context == CONTEXT_ROLL) {
                if (object->player.context_phase == 0) {
                    object->target_velocity.x = 0.4f;
                } else {
                    object->target_velocity.x = -0.4f;
                }
                object->target_velocity.x *= object->character_data->game_character->run_speed;
            } else {
                object->target_velocity.x = 0.0f;
            }
            NuVecRotateY(&object->target_velocity, &object->target_velocity, object->facing_angle);
        }
        if (WORLD->level_idx == 140 && object->id == 25) {
            if (!MiniCutCam && !disable_narrow_socks && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                other = GetOtherActivePlayer(object);
                if (other != NULL && other->dead) {
                    object->target_velocity.x = 0.0f;
                    object->target_velocity.z = 0.0f;
                }
            } else if (MiniCutCam) {
                object->target_velocity.x = 0.0f;
                object->target_velocity.z = 0.0f;
            }
        }
        object->velocity.x = SeekValF(object->velocity.x, object->target_velocity.x, seek_rate);
        object->velocity.z = SeekValF(object->velocity.z, object->target_velocity.z, seek_rate);
        if (object->character_data->game_character->flags & 1) {
            rate = 8.0f;
            if (object->player.character_context != CONTEXT_TURN && object->player.character_context != CONTEXT_LOOP &&
                object->player.character_context != CONTEXT_ROLL) {
                lean = (int)((float)RotDiff(object->previous_movement_angle, object->movement_angle) / FRAMETIME);
            } else {
                lean = 0;
            }
            if (object->character_data->game_character->flags & 0x10000) {
                lean /= 4;
                rate = 4.0f;
            } else if (turn_scale != 0.0f) {
                lean = (int)((1.0f / turn_scale) * lean);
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
            object->player.movement_lean_angle = SeekRot(object->player.movement_lean_angle, lean, rate);
        } else {
            object->player.movement_lean_angle = SeekRot(object->player.movement_lean_angle, 0, 10.0f);
        }
        if (object->id == 217) {
            lean = 0;
            if (object->player.character_context != 24) {
                lean = (int)(object->player.speed_boost * -2730.0f);
            }
            object->player.secondary_lean_angle = SeekRot(object->player.secondary_lean_angle, lean, 5.0f);
        }
    }
    if (VehicleArea || (WORLD->area_index == 20 && object->id == 25)) {
        VehicleCollisionCode(object);
    }
}

void StartTurn(GAMEOBJECT *object) {
    object->player.character_context = CONTEXT_TURN;
    object->player.context_animation = 1;
    object->player.context_duration = TURNTIME;
    object->player.context_timer = TURNTIME;
    object->player.last_countdown_second = object->player.context_timer;
    PlaySfx("XWing_LoopDeLoop", &object->collision_position);
}

extern "C" void MovePlayer_ROLLING(GAMEOBJECT *object) {
    NUMTX matrix;
    NUVEC local_velocity;
    NUVEC position;
    NUVEC rate;
    float braking;
    int effect;
    int count;
    int pitch;
    int yaw;
    int roll;
    object->player.flags_e24 &= ~4;
    if (object->player.character_context == CONTEXT_TUBE) {
        object->target_velocity.y = WORLD->tubes[(u8)object->player.unknown_68f].rise_speed;
    } else {
        object->target_velocity.y = 0.0f;
    }
    rate.x = object->character_data->game_character->acceleration;
    object->target_velocity.x = 0.0f;
    object->target_velocity.z = 0.0f;
    if (object->player.character_context == 44) {
        if (object->player.turn_braking < 1.0f) {
            braking = (1.0f - object->player.turn_braking) * 0.0f;
            object->target_velocity.x = braking;
            object->target_velocity.z = braking;
            if (object->player.wall_run_state == 2) {
                object->target_velocity.x = braking * 0.5f;
                object->target_velocity.z = braking * 0.5f;
            }
        } else {
            object->target_velocity.x = object->target_velocity.z = 0.0f;
        }
        if (object->player.wall_run_state == 2) {
            NewRumble(object->player.pad->bound_pad, 0.5f * (qrand() * (1.0f / 65535.0f)));
            effect = WORLD->game_debris_sys->entries[55].effect;
            if (effect != -1) {
                count = ParticlesPerSecond(60.0f, FRAMETIME);
                if (count > 0) {
                    position.x = object->collision_position.x;
                    position.y = object->water_height;
                    position.z = object->collision_position.z;
                    AddVariableShotDebrisEffect(effect, &position, count, 0, 0);
                }
            }
        }
    }
    object->velocity.x = SeekValF(object->velocity.x, object->target_velocity.x, rate.x);
    object->velocity.z = SeekValF(object->velocity.z, object->target_velocity.z, rate.x);
    matrix = object->transform;
    object->movement_mode = 0;
    matrix._30 = matrix._31 = matrix._32 = 0.0f;
    yaw = NuAtan2D(object->velocity.x, object->velocity.z);
    NuVecRotateY(&local_velocity, &object->velocity, -yaw);
    VuMtxRotateY(&matrix, -yaw);
    VuMtxRotateX(&matrix, (int)((local_velocity.z * FRAMETIME) / object->collision_radius * 10430.378f));
    VuMtxRotateY(&matrix, yaw);
    NuMtxGetEulerXYZ(&matrix, &pitch, &yaw, &roll);
    object->pitch_angle = pitch;
    object->movement_angle = yaw;
    object->roll_angle = roll;
}

static void LoopCode(GAMEOBJECT *object, int pressed, GAMEPAD *pad) {
    GAMEOBJECT *other;
    int difference;
    int loop;
    int turn;
    int roll;
    if (object->player.character_context == CONTEXT_ROLL) {
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        }
        return;
    }
    if (object->player.character_context == CONTEXT_LOOP) {
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            object->player.secondary_lean_angle = 0;
            object->player.delayed_turn_timer = 0.3f;
        } else {
            difference = (int)((1.0f - object->player.context_timer / object->player.context_duration) * 32768.0f + 16384.0f);
            object->player.secondary_lean_angle = (int)((1.0f - (NU_SIN_LUT(difference) + 1.0f) * 0.5f) * 65536.0f);
        }
        return;
    }
    if (!(object->character_data->game_character->loop_height > 0.0f) || object->player.character_context != CHARACTER_CONTEXT_NONE) {
        return;
    }
    other = GetOtherActivePlayer(object);
    loop = 0;
    roll = 0;
    turn = 0;
    if (object->player.in_narrow_socket && other != NULL && other->player.in_narrow_socket &&
        other->player.character_context == CONTEXT_LOOP && other->player.context_timer < other->player.context_duration - 0.2f &&
        other->player.context_timer > 0.3f && GoingForwardsAlongNarrowSock(other) == GoingForwardsAlongNarrowSock(object)) {
        loop = 2;
    } else {
        if (object->player.delayed_turn_timer <= 0.0f) {
            if (object->movement_spline_position.spline == NULL && pad->input_magnitude > 0.0f) {
                difference = RotDiff(object->movement_angle, GetInputAngle(object, pad));
                roll = 0;
                if (object->id != 25) {
                    if (difference < -0x71c && difference > -0x6000) {
                        roll = 2;
                    } else if (difference > 0x71c && difference < 0x6000) {
                        roll = 1;
                    }
                }
                if (!roll) {
                    if (abs(difference) >= 0x4000) {
                        turn = 1;
                    } else {
                        loop = 1;
                    }
                }
            } else {
                loop = 1;
            }
        }
        if (!pressed) {
            return;
        }
    }
    if (loop) {
        if (loop != 2 && object->player.in_narrow_socket && other != NULL &&
            (other->player.character_context == CONTEXT_TURN || other->player.character_context == CONTEXT_LOOP ||
             other->player.character_context == CONTEXT_ROLL)) {
            return;
        }
        object->player.character_context = CONTEXT_LOOP;
        object->player.context_animation = 1;
        object->player.context_duration = VehicleLoopTime;
        object->player.context_timer = VehicleLoopTime;
        PlaySfx("XWing_LoopDeLoop", &object->collision_position);
        if (object->player_controlled && SpeedersDroppedBack()) {
            g_unk037007e4 = 1;
        }
    } else if (roll) {
        if (object->player.in_narrow_socket && other != NULL &&
            (other->player.character_context == CONTEXT_TURN || other->player.character_context == CONTEXT_LOOP)) {
            return;
        }
        object->player.character_context = CONTEXT_ROLL;
        object->player.context_animation = 1;
        object->player.context_duration = 0.75f;
        object->player.context_timer = 0.75f;
        object->player.context_phase = roll - 1;
        PlaySfx("XWing_LoopDeLoop", &object->collision_position);
    } else if (turn) {
        if (object->player.in_narrow_socket && other != NULL &&
            (other->player.character_context == CONTEXT_TURN || other->player.character_context == CONTEXT_LOOP ||
             other->player.character_context == CONTEXT_ROLL)) {
            return;
        }
        StartTurn(object);
    }
}

static void TurnCodeCamSafe(GAMEOBJECT *object, NUMTX *m) {
    static i16 myz = 180;
    static int speederroll = 30;
    static int TURNPITCH = 200;
    static i16 myang;
    float timer = object->player.context_timer;
    float half = object->player.context_duration * 0.5f;
    float quarter = half * 0.5f;
    float roll_time = g_unk0064d4b4 * object->player.context_duration;
    int id = object->id;
    i16 tilt;
    i16 angle;
    float scale;
    float turn;
    TURNPITCH = 200;
    tilt = id != 25 ? 45 : speederroll;
    myang = 20;
    switch (id) {
        default:
            if (timer < roll_time) {
                if (timer < quarter) {
                    scale = 1.0f / quarter;
                    turn = (1.0f - scale * timer) * 16384.0f + 32768.0f;
                    angle = (int)((NU_SIN_LUT((int)(turn + 16384.0f)) + 1.0f) * -3640.0f);
                    NuMtxPreRotateX(m, angle);
                }
                scale = 1.0f / roll_time;
                turn = (1.0f - scale * timer) * 32768.0f;
                angle = (int)((1.0f - ((NU_SIN_LUT((int)(turn + 16384.0f)) + 1.0f) * 0.5f)) * (myz * 65536 / 360));
                NuMtxPreRotateZ(m, angle);
            }
            break;
        case 26:
            scale = 1.0f / object->player.context_duration;
            turn = scale * timer * 180.0f;
            turn = turn * 65536.0f;
            angle = (int)((tilt * 65536 / 360) * NU_SIN_LUT((int)(turn * (1.0f / 360.0f))));
            NuMtxPreRotateZ(m, angle);
            break;
        case 25:
            scale = 1.0f / object->player.context_duration;
            turn = scale * timer * 65536.0f;
            turn = (1.0f - NU_SIN_LUT((int)(turn + 16384.0f))) * 0.5f;
            angle = (int)(turn * (tilt * 65536 / 360));
            NuMtxPreRotateZ(m, angle);
            break;
    }
}

static void LoopInToTurn(GAMEOBJECT *object, u16 angle, int *turn, int keep) {
    if ((object == Player[0] || object == Player[1]) && MoveFabs(object->player.pad->waggle_magnitude) > 0.25f) {
        return;
    }
    if (abs(RotDiff(object->movement_angle, angle)) >= 0x71c7) {
        *turn = 1;
        if (object->player.character_context == CONTEXT_LOOP) {
            if (!keep) {
                *turn = 0;
            }
            object->player.flags_e24 |= 0x1000;
        }
    }
}

static void TurnCode(GAMEOBJECT *object, int pressed, GAMEPAD *pad) {
    static int speederpitch = 50;
    GAMEOBJECT *other;
    float half;
    float quarter;
    float three_quarters;
    float scale;
    float turned;
    int outside;
    int inside;
    int in_loop;
    int turn;
    int i;
    int id = object->id;
    u16 angle;
    u16 heading;
    if (object->player.character_context == CONTEXT_TURN) {
        half = object->player.context_duration * 0.5f;
        quarter = half * 0.5f;
        three_quarters = half + quarter;
        if (object->player.loop_turn) {
            object->player.context_timer =
                object->player.context_duration - quarter * (object->player.secondary_lean_angle * (1.0f / 16384.0f));
            object->player.loop_turn = 0;
        }
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            outside = OutSideSplineArea(&object->collision_position, WORLD->camera_splines[0], NULL, NULL, 0);
            inside = OutSideSplineArea(&object->collision_position, WORLD->camera_splines[1], NULL, NULL, 1);
            if (outside == 0 && inside == 0) {
                object->player.flags_e24 &= ~0x400;
                object->facing_angle = object->movement_facing_angle = object->movement_angle = object->facing_angle + 0x8000;
                object->player.character_context = CHARACTER_CONTEXT_NONE;
                if (object->player.torpedo != NULL) {
                    for (i = 0; i < object->player.torpedo->count; i++) {
                        object->player.torpedo->pickup_yaw[i] += 0x8000;
                        object->player.torpedo->pickup_pitch[i] = 0x8000 - object->player.torpedo->pickup_pitch[i];
                    }
                }
                object->player.flags_e24 &= ~0x1000;
                object->player.secondary_lean_angle = 0;
                object->player.movement_lean_angle = 0;
                object->player.tertiary_lean_angle = 0;
                object->player.speed_boost = 1.0f;
            } else {
                object->player.context_timer = FRAMETIME;
            }
            return;
        }
        switch (id) {
            default:
                if (object->player.context_timer >= three_quarters) {
                    object->player.secondary_lean_angle =
                        (int)((1.0f - (1.0f / quarter) * (object->player.context_timer - three_quarters)) * 16384.0f);
                } else if (object->player.context_timer >= half) {
                    turned = (1.0f - (1.0f / quarter) * (object->player.context_timer - half)) * 16384.0f + 49152.0f;
                    object->player.secondary_lean_angle = (int)(NU_SIN_LUT((int)(turned + 16384.0f)) * 20024.0f + 16384.0f);
                }
                break;
            case 26:
                scale = 1.0f / object->player.context_duration;
                turned = (1.0f - scale * object->player.context_timer) * 32768.0f;
                object->player.tertiary_lean_angle = (int)((1.0f - (NU_SIN_LUT((int)(turned + 16384.0f)) + 1.0f) * 0.5f) * 32768.0f);
                break;
            case 25:
                scale = 1.0f / object->player.context_duration;
                turned = (1.0f - object->player.context_timer / object->player.context_duration) * 32768.0f;
                object->player.tertiary_lean_angle = (int)((1.0f - (NU_SIN_LUT((int)(turned + 16384.0f)) + 1.0f) * 0.5f) * 32768.0f);
                turned = scale * object->player.context_timer * 32768.0f;
                object->player.secondary_lean_angle = (int)(speederpitch * 65536 / 360 * NU_SIN_LUT((int)turned));
                break;
        }
        return;
    }
    if (object->player.character_context != CHARACTER_CONTEXT_NONE && object->player.character_context != CONTEXT_LOOP) {
        return;
    }
    other = object->player_controlled ? GetOtherActivePlayer(object) : NULL;
    in_loop = object->player.character_context == CONTEXT_LOOP && object->player.secondary_lean_angle >= 0 &&
              object->player.secondary_lean_angle <= 0x4000;
    if (object->player_controlled && object->player.delayed_turn_timer <= 0.0f && object->player.in_narrow_socket) {
        if ((object->player.character_context != CONTEXT_LOOP || in_loop) && other != NULL && other->player.in_narrow_socket &&
            GoingForwardsAlongNarrowSock(object) != GoingForwardsAlongNarrowSock(other)) {
            if (other->player.character_context == CONTEXT_TURN && other->player.context_timer >= other->player.context_duration * 0.75f) {
                return;
            }
            StartTurn(object);
            return;
        }
    }
    if (object->player.in_narrow_socket && other != NULL &&
        (other->player.character_context == CONTEXT_TURN || other->player.character_context == CONTEXT_LOOP ||
         other->player.character_context == CONTEXT_ROLL)) {
        return;
    }
    turn = 0;
    if (!(object->player.flags_e24 & 0x400) && (!pressed || object->player.character_context != CHARACTER_CONTEXT_NONE)) {
        if (!(object->flags_ef0 & 0x4000000) && !UnderPlayerControl(object)) {
            return;
        }
        if (!(pad->input_magnitude > 0.0f)) {
            return;
        }
        if (object->player.character_context == CONTEXT_LOOP) {
            switch (object->id) {
                case 10:
                case 25:
                case 26:
                    return;
            }
        }
        angle = GetInputAngle(object, pad);
        if (object->player.in_narrow_socket) {
            if (object->player.delayed_turn_timer <= 0.0f) {
                heading = object->sock_heading;
                if (abs(RotDiff(heading, object->movement_facing_angle)) <= 0x4000) {
                    if (abs(RotDiff(heading, angle)) > 0x6000) {
                        turn = 1;
                    }
                } else if (abs(RotDiff(heading, angle)) < 0x2000) {
                    turn = 1;
                }
            }
            LoopInToTurn(object, angle, &turn, in_loop);
        } else {
            LoopInToTurn(object, angle, &turn, in_loop);
        }
        if (!turn) {
            return;
        }
    }
    StartTurn(object);
}

extern "C" void ApplyExtraRotation(GAMEOBJECT *object, NUMTX *m) {
    float ratio;
    int angle;
    switch (object->player.character_context) {
        case CONTEXT_ROLL:
            if (object->id == 25) {
                ratio = object->player.context_timer / object->player.context_duration * 2.0f;
                ratio = (1.0f - ((NU_SIN_LUT((int)(ratio * 32768.0f + 16384.0f)) + 1.0f) * 0.5f)) * 10922.0f;
            } else {
                ratio = 1.0f - object->player.context_timer / object->player.context_duration;
                ratio = (1.0f - ((NU_SIN_LUT((int)(ratio * 32768.0f + 16384.0f)) + 1.0f) * 0.5f)) * 65536.0f;
            }
            angle = (int)ratio;
            if (object->player.context_phase == 0) {
                NuMtxPreRotateZ(m, angle);
            } else {
                NuMtxPreRotateZ(m, -angle);
            }
            break;
        case CONTEXT_TURN:
            TurnCodeCamSafe(object, m);
            break;
    }
    if (object->id == 135) {
        NuMtxPreRotateX(m, -0x4000);
        NuMtxPreRotateY(m, 0x8000);
    }
}

static void ThrustJetCode(GAMEOBJECT *object) {
    float speed = GetVehicleSpeedMul(object, object->player.pad->input_magnitude);
    float scale;
    float rate;
    int i;
    if (speed > 1.0f) {
        speed = 1.0f;
    }
    scale = (speed * 0.75f) + 0.75f;
    rate = 8.0f;
    if (!(object->player.thrust_effect_scale < scale)) {
        rate = 3.0f;
    }
    object->player.thrust_effect_scale = SeekValF(object->player.thrust_effect_scale, scale, rate);
    for (i = 0; i < 4; i++) {
        object->player.effect_noise[i] = qrand() >> 8;
    }
}

extern "C" void StartLaunch(GAMEOBJECT *object) {
    if (object->player.character_context != CONTEXT_LAUNCH) {
        ClearPlayerContext(object, 1);
        ResetPlayerContexts(&object->player);
        object->player.character_context = CONTEXT_LAUNCH;
        object->player.context_phase = 0;
        object->player.launch_origin = object->position;
        object->ai_update_position = object->position;
    }
}

static void FUN_0048c810(GAMEOBJECT *object) {
    float hover;
    float time;
    float blend;
    if (object->player.character_context != CONTEXT_LAUNCH) {
        return;
    }
    hover = GetHoverPosY(object);
    object->movement_mode = 0;
    switch (object->player.context_phase) {
        case 0:
            if (object->position.y >= hover) {
                object->player.context_phase = 1;
            } else {
                object->pitch_angle = 0xc000;
                object->roll_angle = 0;
                object->velocity.x = object->velocity.y = 0.0f;
                object->velocity.z = object->character_data->game_character->run_speed * 0.5f;
                break;
            }
        case 1:
            object->pitch_angle = TurnRot(object->pitch_angle, 0, 0x10000);
            object->roll_angle = 0;
            object->velocity.x = object->velocity.y = 0.0f;
            object->velocity.z = object->character_data->game_character->run_speed * 0.5f;
            if (object->pitch_angle == 0) {
                object->player.context_phase = 2;
                object->player.launch_origin.y = object->position.y;
                object->player.context_timer = 0.0f;
            }
            break;
        case 2:
            time = object->player.context_timer += FRAMETIME;
            if (time >= 1.0f) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
                time = 1.0f;
            }
            object->roll_angle = object->pitch_angle = 0;
            object->velocity.y = object->velocity.x = 0.0f;
            object->velocity.z = time * object->character_data->game_character->run_speed +
                                 (1.0f - time) * (object->character_data->game_character->run_speed * 0.5f);
            blend = 1.0f - (NU_SIN_LUT((int)(time * 32768.0f + 16384.0f)) + 1.0f) * 0.5f;
            object->position.y = blend * hover + (1.0f - blend) * object->player.launch_origin.y;
            break;
        default:
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            break;
    }
    NuVecRotateX(&object->velocity, &object->velocity, object->pitch_angle);
    NuVecRotateY(&object->velocity, &object->velocity, object->movement_angle);
}

extern "C" void StartFlatten(GAMEOBJECT *object, GAMEOBJECT *victim) {
    NUVEC direction;
    u16 angle;
    float amount;
    if (victim->player.character_context != CONTEXT_FLATTEN && victim->player.character_context != 52 &&
        !(victim->character_data->game_character->flags & 0x40) &&
        (victim->character_data->game_character->hover_height == 0.0f || victim->player.jump_variant_state != 1) &&
        !(object->flags_1fc & 4) && victim->ground_flags) {
        ClearPlayerContext(victim, 0);
        ResetPlayerContexts(&victim->player);
        victim->player.character_context = CONTEXT_FLATTEN;
        victim->player.context_animation = victim->character_model->action_animations[140] != NULL ? 140 : 5;
        victim->velocity.x *= 0.5f;
        victim->velocity.z *= 0.5f;
        victim->player.context_timer = 0.0f;
        amount = qrand();
        victim->player.context_duration = amount * (1.0f / 65535.0f) + 1.0f;
        NuVecSub(&direction, &victim->collision_position, &object->collision_position);
        angle = NuAtan2D(direction.x, direction.z);
        if (direction.x * victim->facing_direction.x + direction.z * victim->facing_direction.z < 0.0f) {
            angle -= 0x8000;
            victim->player.context_phase = 1;
        } else {
            victim->player.context_phase = 0;
        }
        if (victim->player.context_animation != 140) {
            victim->movement_facing_angle = victim->facing_angle = victim->movement_angle = angle;
        }
        victim->player.delayed_turn_timer = 0.0f;
        NewBuzzFrames(object->player.pad->bound_pad, 1);
        PlaySfxById(victim->character_data->game_character->sfx_hurt, &victim->collision_position);
        NewBuzz(victim->player.pad->bound_pad, 0.1f);
    }
}

static void TakeHitCode(GAMEOBJECT *object) {
    if (object->player.character_context == 22) {
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        }
    }
}

extern "C" TELEPORT_CONFIG *FindTeleport(GAMEOBJECT *object, float range) {
    TELEPORT_CONFIG *teleport = WORLD->teleports;
    float object_range;
    float nearest;
    int found;
    int i;
    if (teleport != NULL) {
        object_range = object->collision_radius + object->collision_radius;
        object_range = object_range * object_range;
        nearest = 1.0e8f;
        found = -1;
        for (i = 0; i < WORLD->teleport_count; i++, teleport++) {
            NUINSTANIM *anim;
            float distance;
            int own_range;
            if (teleport->active & 1) {
                continue;
            }
            if (NuSpecialExistsFn(&teleport->blocking_special)) {
                anim = NuSpecialGetInstAnim(&teleport->blocking_special);
                if (anim != NULL) {
                    if (anim->playing || anim->ltime == 1.0f) {
                        continue;
                    }
                } else if (NuSpecialGetVisibilityFn(&teleport->blocking_special)) {
                    continue;
                }
            }
            if (teleport->chain != -1 && ObstacleChain_GetPhase(WORLD, teleport->chain) != teleport->chain_phase) {
                continue;
            }
            own_range = teleport->flags & 2;
            distance = NuVecDistSqr(&object->collision_position, (NUVEC *)teleport->path->pts, NULL);
            if ((range != 0.0f && distance < range) || (own_range ? distance < teleport->range_squared : distance < object_range)) {
                if (found == -1 || distance < nearest) {
                    found = i;
                    nearest = distance;
                    FindTeleport_Direction = 0;
                }
            }
            if (!(teleport->flags & 1)) {
                distance = NuVecDistSqr(&object->collision_position, &((NUVEC *)teleport->path->pts)[teleport->path->len - 1], NULL);
                if ((range != 0.0f && distance < range) || (own_range ? distance < teleport->range_squared : distance < object_range)) {
                    if (found == -1 || distance < nearest) {
                        found = i;
                        nearest = distance;
                        FindTeleport_Direction = 1;
                    }
                }
            }
        }
        if (found != -1) {
            return &WORLD->teleports[found];
        }
    }
    return NULL;
}

static void SetTeleportCrawlTime(GAMEOBJECT *object, int from, int to) {
    if (object->character_model->action_animations[object->player.context_animation] != NULL) {
        float speed = AnimSpeed(object->character_model, object->player.context_animation);
        if (speed != 0.0f) {
            NUVEC *points = (NUVEC *)object->player.teleport->path->pts;
            object->player.context_duration = NuVecXZDist(&points[from], &points[to], NULL) / NuFabs(speed);
            return;
        }
    }
    if (object->player.teleport->flags & 4) {
        object->player.context_duration = 3.0f;
    } else {
        object->player.context_duration = 1.0f;
    }
}

/* The points of the spline between which a character in a teleport moves. */
static void FUN_0048ce00(GAMEOBJECT *object, int *start, int *end) {
    if (object->player.teleport->flags & 4) {
        if (object->player.teleport_reverse) {
            *start = 0;
            *end = 3;
        } else {
            *start = 3;
            *end = 0;
        }
    } else if (object->player.teleport_reverse) {
        if (object->player.big_jump_animation > 0) {
            *start = 2;
            *end = 3;
        } else {
            *start = 0;
            *end = 1;
        }
    } else {
        if (object->player.big_jump_animation > 0) {
            *start = 1;
            *end = 0;
        } else {
            *start = 3;
            *end = 2;
        }
    }
}

static void FUN_0048ce90(GAMEOBJECT *object, int start, int end) {
    NUVEC *points;
    float speed;

    if (object->character_model->action_animations[object->player.context_animation] != NULL) {
        speed = AnimSpeed(object->character_model, object->player.context_animation);
        if (speed != 0.0f) {
            speed = NuFabs(speed);
            points = (NUVEC *)object->player.teleport->path->pts;
            object->player.context_duration = NuVecXZDist(&points[start], &points[end], NULL) / speed;
            return;
        }
    }
    if (object->player.teleport->flags & 4) {
        object->player.context_duration = 3.0f;
    } else {
        object->player.context_duration = 1.0f;
    }
}

static void FUN_0048cf30(GAMEOBJECT *object, int pressed) {
    TELEPORT_CONFIG *teleport;
    NUVEC *points;
    NUVEC *from;
    NUVEC *to;
    NUVEC target;
    float progress;
    float height;
    float ground;
    float floor;
    int start;
    int end;
    int angle;
    int done;
    int landed;
    int i;

    if (!(object->character_data->model_flags & CHARACTER_MODEL_TELEPORT)) {
        return;
    }
    if (object->player.character_context == CONTEXT_TELEPORT) {
        if (object->player.context_phase == 0) {
            if (object->player.teleport_reverse) {
                angle = 0x4000;
            } else {
                angle = 0xc000;
            }
            for (i = 0; i < 2; i++) {
                if (NuSpecialExistsFn(&object->player.teleport->flap_special[i]) &&
                    NuVecDistSqr(&object->collision_position, NuSpecialGetDrawPos(&object->player.teleport->flap_special[i]), NULL) <
                        0.0625f) {
                    object->player.teleport->flap_target[i] = i == 0 ? (u16)angle : -(u16)angle;
                    if (!(object->player.unknown_662 & (1 << i))) {
                        object->player.unknown_662 |= 1 << i;
                        PlaySfx("env_door_flap", &object->collision_position);
                    }
                }
            }
        }
        switch (object->player.context_phase) {
            case 0:
                done = 0;
                if (object->character_model->action_animations[object->player.context_animation] == NULL ||
                    CurrentAnim(&object->anim_packet) == object->player.context_animation) {
                    object->player.context_timer -= FRAMETIME;
                    if (object->player.context_timer <= 0.0f) {
                        object->player.context_timer = 0.0f;
                        object->player.character_context = CHARACTER_CONTEXT_NONE;
                        object->player.teleport->active &= ~1;
                        done = 1;
                    }
                }
                progress = 1.0f - object->player.context_timer / object->player.context_duration;
                FUN_0048ce00(object, &start, &end);
                points = (NUVEC *)object->player.teleport->path->pts;
                from = &points[start];
                to = &points[end];
                target.x = (to->x - from->x) * progress + from->x;
                target.y = (to->y - from->y) * progress + from->y;
                target.z = ((to->z - from->z) * progress + from->z);
                SeekVec(&object->position, &object->position, &target, 10.0f);
                object->velocity = v000;
                object->floor_height = ground = GameShadow(NULL, &object->position, 5.0f, -1);
                if (ground != 2000000.0f) {
                    object->position.y = ground - object->character_bottom * object->origin_scale;
                    GetSurfaceInfo(object, 1, ground);
                } else {
                    GetSurfaceInfo(object, 0, ground);
                }
                object->position.y += progress * 0.0025f;
                if (done) {
                    if (!(object->player.teleport->flags & 4) && object->player.big_jump_animation == 0) {
                        object->player.big_jump_animation = 1;
                        object->player.character_context = CONTEXT_TELEPORT;
                        object->player.context_phase = 1;
                        object->player.context_timer = 2.0f;
                        points = (NUVEC *)object->player.teleport->path->pts;
                        object->position = object->start_position = points[object->player.teleport_reverse ? 1 : 2];
                        GameCam_Blend(GameCam, 0.5f, 0.0f, 1);
                    } else {
                        object->velocity.y = -0.1f;
                        object->ground_flags = 0;
                    }
                }
                break;
            case 1:
                landed = 0;
                object->player.context_timer -= FRAMETIME;
                floor = 2000000.0f;
                if (object->player.context_timer <= 0.0f) {
                    progress = 1.0f;
                    object->player.context_phase = 0;
                    FUN_0048ce00(object, &start, &end);
                    FUN_0048ce90(object, start, end);
                    object->player.context_timer = object->player.context_duration;
                    points = (NUVEC *)object->player.teleport->path->pts;
                    from = &points[start];
                    to = &points[end];
                    object->movement_facing_angle = object->facing_angle = object->movement_angle =
                        NuAtan2D(to->x - from->x, to->z - from->z);
                    floor = object->floor_height = height = GameShadow(NULL, &object->position, 5.0f, -1);
                    landed = 1;
                    GetSurfaceInfo(object, height != 2000000.0f, height);
                } else {
                    progress = 1.0f - object->player.context_timer * 0.5f;
                }
                if (object->player.teleport_reverse) {
                    start = 1;
                    end = 2;
                } else {
                    start = 2;
                    end = 1;
                }
                points = (NUVEC *)object->player.teleport->path->pts;
                from = &points[start];
                to = &points[end];
                object->position.x = (to->x - from->x) * progress + from->x;
                object->position.y = (to->y - from->y) * progress + from->y;
                object->position.z = (to->z - from->z) * progress + from->z;
                object->velocity = v000;
                if (landed && floor != 2000000.0f) {
                    object->position.y = floor - object->character_bottom * object->origin_scale;
                }
                break;
        }
    } else if (pressed && object->ground_flags && !object->dead &&
               (object->player.character_context == CHARACTER_CONTEXT_NONE || object->player.character_context == 1 ||
                object->player.character_context == 2 || object->player.character_context == 3 || object->player.character_context == 4)) {
        teleport = FindTeleport(object, 0.0f);
        if (teleport != NULL) {
            object->player.teleport = teleport;
            object->player.character_context = CONTEXT_TELEPORT;
            teleport->active |= 1;
            object->player.teleport_reverse = FindTeleport_Direction == 0;
            PlayJumpSfx(object, 0);
            if (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) {
                Done_AnyTeleport = 1;
            }
            object->player.context_animation = 30;
            object->player.context_phase = 0;
            object->player.big_jump_animation = 0;
            FUN_0048ce00(object, &start, &end);
            FUN_0048ce90(object, start, end);
            object->player.context_timer = object->player.context_duration;
            points = (NUVEC *)object->player.teleport->path->pts;
            from = &points[start];
            to = &points[end];
            object->movement_facing_angle = NuAtan2D(to->x - from->x, to->z - from->z);
            object->velocity = v000;
            object->player.unknown_662 = 0;
        }
    }
}

extern "C" void ResetTeleports(WORLDINFO *world) {
    TELEPORT_CONFIG *teleport = world->teleports;
    int i;
    int j;
    if (teleport != NULL) {
        for (i = 0; i < WORLD->teleport_count; i++, teleport++) {
            teleport->active &= ~1;
            for (j = 0; j < 2; j++) {
                teleport->flap_angle[j] = teleport->flap_target[j] = 0;
            }
        }
    }
}

extern "C" void UpdateTeleportsBeforeGameObjects(WORLDINFO *world) {
    TELEPORT_CONFIG *teleport = world->teleports;
    int i;
    if (teleport != NULL) {
        for (i = 0; i < WORLD->teleport_count; i++, teleport++) {
            memset(teleport->flap_target, 0, sizeof(teleport->flap_target));
        }
    }
}

extern "C" void UpdateTeleportsAfterGameObjects(WORLDINFO *world) {
    TELEPORT_CONFIG *teleport = world->teleports;
    int i;
    int j;
    NUMTX m;
    if (teleport != NULL) {
        for (i = 0; i < WORLD->teleport_count; i++, teleport++) {
            for (j = 0; j < 2; j++) {
                teleport->flap_angle[j] = SeekRot(teleport->flap_angle[j], teleport->flap_target[j], 5.0f);
                if (NuSpecialExistsFn(&teleport->flap_special[j])) {
                    m = teleport->flap_matrix[j];
                    NuMtxPreRotateX(&m, teleport->flags & 8 ? -teleport->flap_angle[j] : teleport->flap_angle[j]);
                    *NuSpecialGetDrawMtx(&teleport->flap_special[j]) = m;
                    NuSpecialUpdate(&teleport->flap_special[j]);
                }
            }
        }
    }
}

extern "C" void ResetZipUps(WORLDINFO *world) {
    ZIPUP *zipup = world->zipups;
    int i;
    if (zipup != NULL) {
        for (i = 0; i < WORLD->zipup_count; i++, zipup++) {
            zipup->occupant = NULL;
        }
    }
}

static ZIPUP *FUN_0048d7b0(GAMEOBJECT *object) {
    ZIPUP *zipup = WORLD->zipups;
    ZIPUP *nearest;
    float nearest_distance;
    float range;
    float distance;
    int i;
    if (zipup == NULL) {
        return NULL;
    }
    range = object->collision_radius + 0.25f;
    range *= range;
    nearest = NULL;
    nearest_distance = 1000000.0f;
    for (i = 0; i < WORLD->zipup_count; i++, zipup++) {
        if (zipup->path != NULL && zipup->active) {
            distance = NuVecDistSqr(&object->position, zipup->position, NULL);
            if (distance < range && (nearest == NULL || distance < nearest_distance)) {
                nearest_distance = distance;
                nearest = zipup;
            }
        }
    }
    return nearest;
}

static int FUN_0048d860(ZIPUP *zipup) {
    ZIPUP *other;
    NUVEC start;
    NUVEC landing;
    float x;
    float y;
    float z;
    int i;
    if (zipup == NULL) {
        return 0;
    }
    if (!(zipup->flags & 1)) {
        return 1;
    }
    if (zipup->flags & 2) {
        return 0;
    }
    other = WORLD->zipups;
    start = ((NUVEC *)zipup->path->pts)[0];
    for (i = 0; i < WORLD->zipup_count; i++, other++) {
        if (other != zipup && other->active && (other->flags & 1)) {
            landing = ((NUVEC *)other->path->pts)[2];
            x = start.x - landing.x;
            y = start.y - landing.y;
            z = start.z - landing.z;
            if (x * x + y * y + z * z < 1.35f * 1.35f) {
                if (other->in_use) {
                    return 0;
                }
                return 1;
            }
        }
    }
    return 1;
}

#define GET_ZIP_UP_START_POINT(object, position)                                                                                           \
    character = (object)->character_data->game_character;                                                                                  \
    if ((joint = character->variant == 1 ? 11 : character->weapon_shoot_joints[0]) != -1 &&                                                \
        object->character_model->points_of_interest[joint] != NULL && object->origin_joint_ready) {                                        \
        (position) = *(NUVEC *)&object->player.locator_matrices[joint]._30;                                                                \
    } else if ((joint = character->weapon_joints[0]) != -1 && object->character_model->points_of_interest[joint] != NULL &&                \
               object->origin_joint_ready) {                                                                                               \
        (position) = *(NUVEC *)&object->player.locator_matrices[joint]._30;                                                                \
    } else {                                                                                                                               \
        (position).x = object->collision_position.x;                                                                                       \
        (position).y = object->collision_position.y + object->collision_half_height;                                                       \
        (position).z = object->collision_position.z;                                                                                       \
    }

extern "C" void DrawZipUpLines(void) {
    GAMEOBJECT *object = Obj;
    NUVTX_TC1 vertices[3];
    int i;
    int joint;
    PLAYERCHARACTERCONFIG *character;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if (object->player.character_context == CONTEXT_ZIP_UP) {
            GET_ZIP_UP_START_POINT(object, vertices[0].pnt)
            vertices[0].diffuse = 0xffffffff;
            vertices[1].pnt = ((NUVEC *)object->player.attached_zipup->path->pts)[1];
            if (object->player.context_timer < 0.2f) {
                float ratio = object->player.context_timer * 5.0f;
                vertices[1].pnt.x = (vertices[1].pnt.x - vertices[0].pnt.x) * ratio + vertices[0].pnt.x;
                vertices[1].pnt.y = (vertices[1].pnt.y - vertices[0].pnt.y) * ratio + vertices[0].pnt.y;
                vertices[1].pnt.z = (vertices[1].pnt.z - vertices[0].pnt.z) * ratio + vertices[0].pnt.z;
            }
            vertices[1].diffuse = 0xff808080;
            DrawRopeSingle(&vertices[0].pnt, &vertices[1].pnt, 1.0f, ropemtl, object->player.context_timer, 0.2f, 3.5f, 1.0f);
        } else if (object->player.character_context == CONTEXT_ZIP_DOWN) {
            GET_ZIP_UP_START_POINT(object, vertices[0].pnt)
            vertices[0].diffuse = 0xffffffff;
            vertices[1].pnt = object->player.external_force;
            vertices[1].diffuse = 0xff808080;
            DrawRopeSingle(&vertices[0].pnt, &vertices[1].pnt, 1.0f, ropemtl, object->player.context_timer, 0.2f, 3.5f, 1.0f);
        }
    }
}

extern "C" void UpdateZipUps(WORLDINFO *world) {
    ZIPUP *zipup;
    int i;
    CanDrawZipUpSwirls = 0;
    if (world != NULL && (zipup = world->zipups) != NULL) {
        CanDrawZipUpSwirls = AvailableToPlayer(0x100000, -1, 0, 0);
        for (i = 0; i < world->zipup_count; i++, zipup++) {
            if (zipup->occupant != NULL && zipup->occupant->player.character_context == CHARACTER_CONTEXT_NONE) {
                zipup->occupant->player.flags_e24 &= ~0x100;
                zipup->flags &= ~2;
                zipup->occupant->player.attached_zipup = NULL;
                zipup->occupant = NULL;
            }
            zipup->active = 1;
            if (zipup->force != NULL && !(zipup->force->flags & 0x101)) {
                zipup->active = 0;
            } else if (zipup->chain != -1 && ObstacleChain_GetPhase(world, zipup->chain) != zipup->chain_phase) {
                zipup->active = 0;
            } else if (NuSpecialExistsFn(&zipup->special) && NuSpecialGetVisibilityFn(&zipup->special)) {
                NUINSTANIM *anim;
                zipup->active = 0;
                anim = NuSpecialGetInstAnim(&zipup->special);
                if (anim != NULL && !anim->playing) {
                    NUANIMDATA *data = zipup->special.scene->instanimdata[anim->anim_ix];
                    if (data != NULL && NuAnimEndFrameOld(data) <= anim->ltime) {
                        zipup->active = 1;
                    }
                }
            }
            if (zipup->active && zipup->hack && world->level_idx == 40) {
                int phase = world->chain_phase[0];
                if (phase == 0) {
                    zipup->active = 0;
                } else {
                    OBSTACLE *obstacle = ObstacleChains_FindPhase(world, 0, phase, NULL);
                    if (obstacle != NULL && obstacle->anim_set != NULL) {
                        float position = GameAnimSet_GetAnimPos(obstacle->anim_set, 0);
                        if (position > 0.0f && position < 1.0f) {
                            zipup->active = 0;
                        }
                    }
                }
            }
            if (!Done_AnyZipUp && CanDrawZipUpSwirls && zipup->active && ActivePlayerInRange(zipup->position, 2.0f, NULL)) {
                CanDrawZipUpSwirls = 2;
            }
        }
    }
}

extern "C" void DrawZipUps(WORLDINFO *world) {
    ZIPUP *zipup;
    NUMTX m;
    int i;
    if (world != NULL && world->level_objects[517].active && (zipup = world->zipups) != NULL && CanDrawZipUpSwirls) {
        for (i = 0; i < world->zipup_count; i++, zipup++) {
            if (zipup->active && zipup->path != NULL && !(zipup->flags & 8)) {
                NuMtxSetTranslation(&m, (NUVEC *)zipup->path->pts);
                NuSpecialDrawAtAlpha(&world->level_objects[517].special, &m, 1.0f);
            }
        }
    }
}

extern "C" void UpdateTubes(WORLDINFO *world) {
    TUBE *tube;
    int i;
    if (world != NULL && (tube = world->tubes) != NULL) {
        for (i = 0; i < world->tube_count; i++, tube++) {
            if ((tube->force == NULL || (tube->force->flags & 0x101)) &&
                (tube->chain[0] == -1 || ObstacleChain_GetPhase(world, tube->chain[0]) == tube->chain_phase[0]) &&
                (tube->chain[1] == -1 || ObstacleChain_GetPhase(world, tube->chain[1]) == tube->chain_phase[1])) {
                tube->active = 1;
            } else {
                tube->active = 0;
            }
        }
    }
}

static void TubeCode(GAMEOBJECT *object) {
    TUBE *tube;
    float x;
    float z;
    int i;
    if (object->player.character_context == CONTEXT_TUBE) {
        tube = &WORLD->tubes[(u8)object->player.unknown_68f];
        if (object->collision_max.y < tube->bottom) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        } else {
            if (object->collision_min.y > tube->top) {
                NUGSPLINE *exit = NuSplineFind(WORLD->current_gscn, tube->name);
                if (exit != NULL && exit->len == 5) {
                    switch (object->id) {
                        case 7:
                            PlaySfx("env_suckerspit_3PO", &object->position);
                            break;
                        case 12:
                            PlaySfx("env_suckerspit_gonk", &object->position);
                            break;
                    }
                    object->position = ((NUVEC *)exit->pts)[3];
                    object->velocity = v000;
                    x = ((NUVEC *)exit->pts)[4].x - ((NUVEC *)exit->pts)[3].x;
                    z = ((NUVEC *)exit->pts)[4].z - ((NUVEC *)exit->pts)[3].z;
                    object->movement_facing_angle = object->facing_angle = object->movement_angle = NuAtan2D(x, z);
                }
                object->player.character_context = CHARACTER_CONTEXT_NONE;
            } else {
                x = object->collision_position.x - tube->x;
                z = object->collision_position.z - tube->z;
                if (x * x + z * z > tube->radius_squared) {
                    object->player.character_context = CHARACTER_CONTEXT_NONE;
                }
            }
        }
        return;
    }
    if (object->player.character_context != CHARACTER_CONTEXT_BIG_JUMP && object->player.character_context != CHARACTER_CONTEXT_GET_IN &&
        (tube = WORLD->tubes) != NULL) {
        for (i = 0; i < WORLD->tube_count; i++, tube++) {
            if (tube->active && !(object->collision_max.y < tube->bottom) && !(object->collision_min.y > tube->top)) {
                x = object->collision_position.x - tube->x;
                z = object->collision_position.z - tube->z;
                if (x * x + z * z < tube->radius_squared) {
                    object->player.character_context = CONTEXT_TUBE;
                    object->player.unknown_68f = i;
                    if (object->player_controlled) {
                        PlaySfx("Jp_OQ_BackF", &object->collision_position);
                    }
                    return;
                }
            }
        }
    }
}

extern "C" void ReleaseEat(GAMEOBJECT *object) {
    if (object->player.force_target != NULL && (object->player.flags_e24 & 0x200)) {
        KillGameObject(object->player.force_target, 2);
        object->player.force_target = NULL;
    }
    if (object->player.character_context == CONTEXT_EATEN || object->player.character_context == CHARACTER_CONTEXT_GRAB) {
        object->player.force_target = NULL;
        object->player.character_context = CHARACTER_CONTEXT_NONE;
    }
    object->player.flags_e24 &= ~0x200;
}

extern "C" void GrabVictim(GAMEOBJECT *object, GAMEOBJECT *victim) {
    if (object->player.character_context == CHARACTER_CONTEXT_NONE) {
        object->player.character_context = CHARACTER_CONTEXT_GRAB;
        if (victim->id == 97 && victim->player_index == -1) {
            object->player.context_animation = 31;
        } else {
            object->player.context_animation = 102;
        }
        if (object->character_model->action_animations[object->player.context_animation] != NULL) {
            object->player.context_duration = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
        } else {
            object->player.context_duration = 2.0f;
        }
        object->player.flags_e24 &= ~0x200;
        object->player.force_target = victim;
        object->player.context_timer = 0.0f;
        object->player.force_opponent = NULL;
        object->player.throw_target = NULL;
        object->player.flags_e20 &= ~0x2000000;
    }
}

static void GrabCode(GAMEOBJECT *object) {
    GAMEOBJECT *target;
    NUVEC direction;
    float *time;
    float frame;
    float before;
    float after;
    float speed;
    u16 angle;
    int joint;
    if (object->player.character_context == CHARACTER_CONTEXT_GRAB) {
        before = object->player.context_timer;
        after = object->player.context_timer + FRAMETIME;
        object->player.context_timer = after;
        if (after >= object->player.context_duration || (object->player.context_animation != 31 && object->player.force_target == NULL)) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        } else {
            target = object->player.force_target;
            if (target != NULL && !object->player.unknown_e20_25) {
                if (object->character_model->action_animations[object->player.context_animation] != NULL) {
                    time = AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0);
                    if (time == NULL) {
                        return;
                    }
                    frame = AnimListFrame(object->character_model, object->player.context_animation, 1);
                    if (!(frame >= 1.0f)) {
                        return;
                    }
                    if (!(*time >= frame)) {
                        return;
                    }
                    frame = AnimListFrame(object->character_model, object->player.context_animation, 2);
                    if (!(frame >= 1.0f)) {
                        return;
                    }
                    if (!(*time <= frame)) {
                        return;
                    }
                } else {
                    frame = object->player.context_duration * 0.5f;
                    if (!(before < frame && after >= frame)) {
                        return;
                    }
                }
                joint = object->character_data->game_character->weapon_joints[0];
                if (object->origin_joint_ready && joint != -1 && object->character_model->points_of_interest[joint] != NULL &&
                    NuVecDistSqr((NUVEC *)&object->player.locator_matrices[joint]._30, &target->collision_position, NULL) > 0.7f * 0.7f) {
                    return;
                }
                if (target->id == 97 && object->player.context_animation == 31) {
                    object->player.flags_e20 |= 0x2000000;
                    if (target->player.character_context == 29 && target->player.force_target != NULL) {
                        target->player.force_target->player.force_target = NULL;
                    }
                    ClearPlayerContext(target, 1);
                    ResetPlayerContexts(&target->player);
                    target->player.character_context = CONTEXT_EATEN;
                    target->player.context_animation = 5;
                    target->player.external_force = object->position;
                    target->player.force_target = target;
                    target->player.force_opponent = NULL;
                    target->player.throw_target = NULL;
                    PlayDieSfx(target);
                    object->player.flags_e24 |= 0x200;
                } else if (!(target->character_data->game_character->flags & 0x8000)) {
                    object->player.flags_e20 |= 0x2000000;
                    PlaySfx("wpn_punch", &target->collision_position);
                    objhitobj_noimpactsfx = 1;
                    ObjHitObj(object, target, 2, 0);
                    angle = NuAtan2D(target->collision_position.x - object->collision_position.x,
                                     target->collision_position.z - object->collision_position.z);
                    if (object->id == 122) {
                        speed = target->character_data->game_character->run_speed;
                    } else {
                        speed = target->character_data->game_character->walk_speed;
                    }
                    direction.x = NU_SIN_LUT(angle);
                    direction.z = NU_COS_LUT(angle);
                    target->velocity.x += direction.x * speed;
                    target->velocity.z += direction.z * speed;
                }
            }
        }
    }
}

static void BeastCrushCode(GAMEOBJECT *object) {
    float *time;
    float frame;
    if (object->player.character_context == CHARACTER_CONTEXT_EAT) {
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            if (object->player.flags_e20 & 0x2000000) {
                return;
            }
        } else {
            time = AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0);
            if (time == NULL) {
                return;
            }
            frame = AnimListFrame(object->character_model, object->player.context_animation, 0);
            if (!(frame >= 1.0f && *time >= frame)) {
                return;
            }
        }
        if (object->player.force_target != NULL) {
            KillGameObject(object->player.force_target, 2);
        }
        object->player.flags_e24 &= ~0x200;
        object->player.flags_e20 |= 0x2000000;
    }
}

extern "C" void EatVictim(GAMEOBJECT *object) {
    object->player.character_context = CHARACTER_CONTEXT_NONE;
    if (object->player.force_target != NULL && (object->player.flags_e24 & 0x200)) {
        object->player.context_animation = 80;
        if (object->character_model->action_animations[80] != NULL) {
            object->player.character_context = CHARACTER_CONTEXT_EAT;
            object->player.context_timer = AnimDuration(object->id, 80, 0.0f, 0.0f, 1);
            object->player.flags_e20 &= ~0x2000000;
        }
    }
}

extern "C" int TagCode(GAMEOBJECT *from, GAMEOBJECT *to, int silent) {
    int hitpoints;
    int from_controlled;
    int to_controlled;
    GAMEPAD *pad;
    int temp;
    struct player_coin_packet_s *coin_packet;
    struct player_force_los_slot_s *los_info;
    int *los_word;
    unsigned int mask;
    unsigned int flags;
    void (*callback)(GAMEOBJECT *);
    if (!CUTSKIPLOCK) {
        pad = to->player.pad;
        hitpoints = from->current_hp;
        from_controlled = from->player_controlled;
        to_controlled = to->player_controlled;
        temp = (int)from->player.keep_time;
        to->player.pad = from->player.pad;
        from->player.pad = pad;
        from->player_controlled = to_controlled;
        to->player_controlled = from_controlled;
        from->player.keep_time = to->player.keep_time;
        to->player.keep_time = temp;
        coin_packet = from->player.coin_packet;
        from->player.coin_packet = to->player.coin_packet;
        to->player.coin_packet = coin_packet;
        temp = from->player_index;
        from->player_index = to->player_index;
        to->player_index = temp;
        los_info = from->player.gizforce_los_info;
        los_word = from->player.gizforce_blocked;
        from->player.gizforce_los_info = to->player.gizforce_los_info;
        from->player.gizforce_blocked = to->player.gizforce_blocked;
        to->player.gizforce_los_info = los_info;
        to->player.gizforce_blocked = los_word;
        mask = silent ? 0x146fd : 0x46f8;
        flags = from->flags_1f8 & mask;
        from->flags_1f8 &= ~mask;
        from->flags_1f8 |= to->flags_1f8 & mask;
        to->flags_1f8 &= ~mask;
        to->flags_1f8 |= flags & mask;
        callback = from->tag_object_callback;
        from->tag_object_callback = to->tag_object_callback;
        to->tag_object_callback = callback;
        AICreatureResumeScript(from);
        if (silent) {
            if (from->player_index != -1) {
                Player[from->player_index] = from;
            }
            if (to->player_index != -1) {
                Player[to->player_index] = to;
            }
        } else {
            from->player.hud_icon_timer = 0.0f;
            from->player.input_toggle_hold_time = TOGGLEHOLDTIME;
            from->camera_blocked_time = 0.0f;
            from->flags_ef0 = (from->flags_ef0 & ~0x30000) | 0x10;
            to->player.hud_icon_timer = 2.0f;
            to->player.input_toggle_hold_time = TOGGLEHOLDTIME;
            to->flags_ef0 |= 0x10;
            NewBuzz(to->player.pad->bound_pad, 0.1f);
            if (from->player_index != -1) {
                Player[from->player_index] = from;
                from->max_hitpoints = 4;
            } else {
                from->max_hitpoints = from->character_data->game_character->hitpoints;
            }
            if (to->player_index != -1) {
                Player[to->player_index] = to;
                to->max_hitpoints = 4;
            } else {
                to->max_hitpoints = to->character_data->game_character->hitpoints;
            }
            to->current_hp = hitpoints;
            if (to->current_hp > to->max_hitpoints) {
                to->current_hp = to->max_hitpoints;
            }
            if (to->current_hp == 0 && to->max_hitpoints > 0) {
                to->current_hp = 1;
            }
            if (from->character_data->model_flags & 0x20) {
                from->current_hp = from->player.saved_hitpoints;
            } else {
                from->current_hp = from->max_hitpoints;
            }
        }
        ResetForceLineOfSight(to);
        to->flags_ef0 &= ~0x30000;
        to->camera_blocked_time = 0.0f;
        to->player.unknown_5fc = 0.5f;
        if (from == player_tag_to && to != player_tag_from) {
            player_tag_to = NULL;
            player_tag_from = NULL;
            player_tag_timer = 0.0f;
            do_player_tag = 0;
        }
        return 1;
    }
    return 0;
}

/* A character the player can switch to. */
#define CAN_TAG(from, to)                                                                                                                  \
    ((to) != NULL && (to)->flags_1fc_bit_0 && (to)->character && (to) != (from) && !(to)->dead && !(to)->player_controlled &&              \
     !(to)->tag_disabled)

extern "C" int TagCharacter(GAMEOBJECT *from, GAMEOBJECT *to) {
    int from_controlled;
    int to_controlled;
    int i;
    int found = 0;
    GAMEOBJECT *candidate;
    if (CAN_TAG(from, to)) {
        found = 1;
    } else {
        for (i = 0; i < 8; i++) {
            candidate = Player[i];
            if (CAN_TAG(from, candidate)) {
                to = candidate;
                found = 1;
                break;
            }
        }
    }
    if (found) {
        from_controlled = from->player_controlled;
        to_controlled = to->player_controlled;
        if (TagCode(from, to, 0)) {
            to->player_controlled = from_controlled;
            from->player_controlled = to_controlled;
            return 1;
        }
    }
    return 0;
}

static GAMEOBJECT *FindComboOpponent(GAMEOBJECT *object, float range, float reach, int enemies, int attack) {
    GAMEPAD *pad;
    NUVEC offset;
    NUVEC facing;
    GAMEOBJECT *opponent;
    GAMEOBJECT *other;
    float nearest;
    float range_squared = range * range;
    float distance;
    u16 angle;
    int i;
    pad = object->player.pad;
    if (pad->input_magnitude > 0.0f) {
        if (WORLD->sock_sys != NULL && object->sock_index != -1 &&
            (WORLD->sock_sys->socks[object->sock_index].flags & SOCK_FLAG_MOVE_ANGLE)) {
            angle = WORLD->sock_sys->socks[object->sock_index].input_yaw + object->sock_heading;
        } else {
            angle = GameCam->heading;
        }
        angle += pad->input_angle;
    } else {
        angle = object->movement_facing_angle;
    }
    NuVecRotateY(&facing, &v001, angle);
    opponent = NULL;
    nearest = 1.0e8f;
    other = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, other++) {
        if (other == object || !other->flags_1fc_bit_0 || !other->character || other->dead ||
            other->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER || other->player.character_context == CONTEXT_EATEN ||
            other->player.character_context == CHARACTER_CONTEXT_GET_IN || other->player.character_context == CONTEXT_ZIP_UP ||
            other->player.character_context == CONTEXT_ZIP_DOWN || (other->character_data->game_character->flags & 0x8000) ||
            (object->player.takeover_source != NULL && other == object->player.takeover_source) ||
            (!object->player_controlled && !((object->character_data->model_flags ^ other->character_data->model_flags) & 0x204))) {
            continue;
        }
        if (attack) {
            if (other->player.character_context == CHARACTER_CONTEXT_DEACTIVATED && !other->max_hitpoints) {
                continue;
            }
            if (object->player_index != -1) {
                if (!object->player_controlled && other->player_index != -1) {
                    continue;
                }
                if (other->player_index != -1) {
                    if (object->ai_packet.opponent != NULL || other->ai_packet.opponent != NULL ||
                        ((other->flags_ef4 & 0x100) && !(object->flags_ef4 & 0x100) && object->id != 97 &&
                         FUN_00489dd0(object, other) != 2)) {
                        continue;
                    }
                } else if (!(other->flags_1f8 & 0x10005)) {
                    continue;
                }
            }
            if ((other->character_data->model_flags & 0x2000) ||
                ((other->character_data->game_character->flags & 0x40) && other->id != 179)) {
                continue;
            }
        }
        if ((enemies && (object->ai_packet.opponent == NULL || attack)) || (other->flags_1f8 & APIOBJECT_SIDE_BADDIE)) {
            distance = NuVecDistSqr(&other->position, &object->position, &offset);
            if (distance < range_squared && facing.x * offset.x + facing.z * offset.z > 0.0f) {
                if (reach > 0.0f) {
                    float touch = other->bounds_radius + object->bounds_radius + reach;
                    if (distance >= touch * touch) {
                        continue;
                    }
                }
                if (distance < nearest) {
                    opponent = other;
                    nearest = distance;
                }
            }
        }
    }
    ComboOpponent_Range2 = nearest;
    return opponent;
}

static GAMEOBJECT *FUN_0048ee40(GAMEOBJECT *object, float range, int cone) {
    NUVEC facing;
    NUVEC offset;
    GAMEOBJECT *opponent;
    GAMEOBJECT *other;
    float nearest;
    float range_squared = range * range;
    float distance;
    int difference;
    int i;
    if (object->player.pad->input_magnitude > 0.0f) {
        u16 heading;
        if (WORLD->sock_sys != NULL && object->sock_index != -1 &&
            (WORLD->sock_sys->socks[object->sock_index].flags & SOCK_FLAG_MOVE_ANGLE)) {
            heading = WORLD->sock_sys->socks[object->sock_index].input_yaw + object->sock_heading;
        } else {
            heading = GameCam->heading;
        }
        NuVecRotateY(&facing, &v001, object->player.pad->input_angle + heading);
    }
    opponent = NULL;
    nearest = 1.0e8f;
    other = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, other++) {
        if (other != object && other->flags_1fc_bit_0 && other->character && !other->dead && !(other->flags_1f8 & APIOBJECT_SIDE_BADDIE) &&
            other->player.character_context != CHARACTER_CONTEXT_BEEN_TAKEN_OVER && other->player.character_context != CONTEXT_EATEN &&
            other->player.character_context != CHARACTER_CONTEXT_GET_IN && !(other->character_data->game_character->flags & 0x8000) &&
            (object->player.takeover_source == NULL || other != object->player.takeover_source)) {
            distance = NuVecDistSqr(&other->position, &object->position, &offset);
            if (distance < range_squared &&
                !(object->player.pad->input_magnitude > 0.0f && facing.x * offset.x + facing.z * offset.z < 0.0f)) {
                if (cone) {
                    difference = RotDiff(object->movement_facing_angle,
                                         NuAtan2D(other->position.x - object->position.x, other->position.z - object->position.z));
                    if (difference < -cone || difference > cone) {
                        continue;
                    }
                }
                if (distance < nearest) {
                    opponent = other;
                    nearest = distance;
                }
            }
        }
    }
    PlayerOpponent_Range2 = nearest;
    return opponent;
}

static GIZFORCE *ForceOpponent(GAMEOBJECT *object, float range, float reach, int how) {
    GIZFORCE *force = WORLD->forces;
    GIZFORCE *found = NULL;
    NUVEC offset;
    NUVEC centre;
    float radius;
    float nearest = range;
    float distance;
    float touch;
    int i;
    for (i = 0; i < WORLD->force_count; i++, force++) {
        if (!(force->flags & 0x103) && (force->config->flags & 2) && (!object->player_controlled || (force->visible && force->active)) &&
            (force->platform == -1 || force->platform != object->supporting_platform_id)) {
            distance = NuVecDistSqr(&object->collision_position, &force->position, &offset);
            if (distance < nearest) {
                if (how == 2) {
                    nearest = distance;
                    found = force;
                } else {
                    if (reach > 0.0f) {
                        NuSpecialGetRadius(&force->special, &centre, &radius);
                        touch = radius + object->bounds_radius + reach;
                        if (distance >= touch * touch) {
                            continue;
                        }
                    }
                    NuVecRotateY(&offset, &offset, -object->movement_facing_angle);
                    if (offset.z < 0.0f) {
                        nearest = distance;
                        found = force;
                    }
                }
            }
        }
    }
    ForceOpponent_Range2 = nearest;
    return found;
}

static int SetComboOpponent(GAMEOBJECT *object, float range, int nearest_only, int turn) {
    int found = 0;
    object->player.force_target = NULL;
    object->player.force_opponent = NULL;
    if (object->player_controlled && !nearest_only && object->player.pad->input_magnitude > 0.0f) {
        object->player.force_target = FindComboOpponent(object, range, 0.0f, 0, nearest_only);
        if (object->player.force_target != NULL) {
            found = 2;
        }
    }
    if (object->player.force_target == NULL && object->ai_packet.nearest_opponent != NULL &&
        object->ai_packet.nearest_opponent_range < range) {
        object->player.force_target = (GAMEOBJECT *)object->ai_packet.nearest_opponent->objptr;
        ComboOpponent_Range2 = object->ai_packet.nearest_opponent_range;
        found = 1;
    } else if (object->player_controlled) {
        object->player.force_opponent = ForceOpponent(object, range * range, 0.0f, nearest_only);
        if (object->player.force_opponent != NULL) {
            ComboOpponent_Range2 = ForceOpponent_Range2;
            found = 3;
        } else {
            object->player.force_target = FUN_0048ee40(object, range, 0x2000);
            if (object->player.force_target != NULL) {
                ComboOpponent_Range2 = PlayerOpponent_Range2;
                found = 2;
            }
        }
    } else if (object->can_hit_force_objects) {
        object->player.force_opponent = ForceOpponent(object, range * range, 0.0f, nearest_only);
        if (object->player.force_opponent != NULL) {
            ComboOpponent_Range2 = ForceOpponent_Range2;
            found = 3;
        }
    }
    if (turn && object->player.force_target == NULL && object->player.pad->input_magnitude > 0.0f &&
        (object->player.flags_e20 & 0x40000000)) {
        object->movement_facing_angle = object->player.unknown_660;
    }
    return found;
}

static void FUN_0048f340(GAMEOBJECT *object) {
    float amount = MoveFabs(object->velocity.y) / object->character_data->game_character->run_speed * 0.15f + 0.25f;
    if (amount > 1.0f) {
        amount = 1.0f;
    }
    NewRumble(object->player.pad->bound_pad, amount);
    NewBuzzFrames(object->player.pad->bound_pad, 1);
}

extern "C" void SetWeaponOut(GAMEOBJECT *object) {
    if (object->player.character_context == CONTEXT_WEAPON_IN || object->player.character_context == CONTEXT_WEAPON_OUT) {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
    }
    object->player.flags_e20 |= 0x80000;
    object->player.weapon_scale = 1.0f;
    object->player.weapon_draw_state = 0;
}

extern "C" void FastWeaponOut(GAMEOBJECT *object, int sound) {
    int animation;
    if (object->player.character_context == CONTEXT_WEAPON_IN || object->player.character_context == CONTEXT_WEAPON_OUT) {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
    }
    if (object->id == 76) {
        SetWeaponOut(object);
        return;
    }
    if (sound && object->player.weapon_scale == 0.0f && object->player.weapon_draw_state != 1) {
        animation = CurrentAnim(&object->anim_packet);
        if (animation == -1 || !(object->character_model->animations[animation]->flags & CHARANIM_GUN_OFF)) {
            if (object->character_data->model_flags & 8) {
                PlaySfx("SaberOn", &object->collision_position);
            } else if (object->character_data->model_flags & 0x80) {
                PlaySfx("BlasterDraw", &object->collision_position);
            }
        }
    }
    object->player.weapon_draw_state = 1;
    object->player.weapon_scale_rate = 5.0f;
}

static void SlowWeaponOut(GAMEOBJECT *object) {
    int animation = object->character_data->game_character->variant == 11 && (object->character_data->model_flags & 0x80) ? 134 : 17;
    if (object->character_model->action_animations[animation] != NULL) {
        if (object->id != 76) {
            float end = NuAnimEndFrame((NUANIMDATA2 *)object->character_model->action_animations[animation]);
            float first = AnimListFrame(object->character_model, animation, 0);
            float last;
            if (first < 1.0f) {
                first = 1.0f;
            }
            if (!(first >= 1.0f) || !(first < end)) {
                FastWeaponOut(object, 1);
                return;
            }
            last = AnimListFrame(object->character_model, animation, 1);
            if (last > end) {
                last = end;
            }
            if (!(last > first)) {
                FastWeaponOut(object, 1);
                return;
            }
        }
        object->player.character_context = CONTEXT_WEAPON_OUT;
        object->player.context_animation = animation;
        object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
        object->player.weapon_scale = 0.0f;
        return;
    }
    FastWeaponOut(object, 1);
}

void WeaponOutCode(GAMEOBJECT *object) {
    int animation;
    float first;
    float last;
    if (object->player.character_context != CONTEXT_WEAPON_OUT) {
        return;
    }
    animation = object->character_data->game_character->variant == 11 && (object->character_data->model_flags & 0x80) ? 134 : 17;
    if (object->player.pad->input_magnitude > 0.0f && object->id != 17 && object->id != 154) {
        if (object->id == 76) {
            SetWeaponOut(object);
        } else if (object->player.weapon_scale == 0.0f && object->player.weapon_draw_state != 1) {
            FastWeaponOut(object, 0);
        }
        object->player.character_context = CHARACTER_CONTEXT_NONE;
        return;
    }
    if ((object->anim_packet.blending && object->anim_packet.blend_target_animation != animation) ||
        (!object->anim_packet.blending && object->anim_packet.animation_index != animation)) {
        object->player.weapon_scale = 0.0f;
        return;
    }
    first = AnimListFrame(object->character_model, animation, 0);
    object->player.context_timer -= FRAMETIME;
    if (object->player.context_timer <= 0.0f) {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
        if (object->player.weapon_scale != 0.0f) {
            return;
        }
    } else if (object->player.weapon_scale != 0.0f || object->player.weapon_draw_state == 1 ||
               object->anim_packet.requested_animation != animation ||
               !(*(object->anim_packet.blending ? &object->anim_packet.blend_target_time : &object->anim_packet.current_time) >= first)) {
        return;
    }
    last = AnimListFrame(object->character_model, animation, 1);
    object->player.weapon_draw_state = 1;
    object->player.weapon_scale_rate = 1.0f / AnimDuration(object->id, animation, first, last, 0);
    if (object->character_data->model_flags & 8) {
        PlaySfx("SaberOn", &object->collision_position);
    } else {
        PlaySfx("BlasterDraw", &object->collision_position);
    }
    ResetCharacterIdle(object, 1, GetDefaultIdle(object));
}

static void FUN_0048f7d0(GAMEOBJECT *object) {
    if (object->player.character_context == CONTEXT_WEAPON_IN || object->player.character_context == CONTEXT_WEAPON_OUT) {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
    }
    object->player.flags_e20 &= ~0x80000;
    object->player.weapon_scale = 0.0f;
    object->player.weapon_draw_state = 0;
}

extern "C" void FastWeaponIn(GAMEOBJECT *object, int sound) {
    int animation;
    if (object->player.character_context == CONTEXT_WEAPON_IN || object->player.character_context == CONTEXT_WEAPON_OUT) {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
    }
    if (object->id == 76) {
        FUN_0048f7d0(object);
        return;
    }
    if (sound && object->player.weapon_scale == 1.0f && object->player.weapon_draw_state != 2) {
        animation = CurrentAnim(&object->anim_packet);
        if (animation == -1 || !(object->character_model->animations[animation]->flags & CHARANIM_GUN_ON)) {
            if (object->character_data->model_flags & 8) {
                PlaySfx("SaberOff", &object->collision_position);
            } else if (object->character_data->model_flags & 0x80) {
                PlaySfx("BlasterHolster", &object->collision_position);
            }
        }
    }
    object->player.weapon_draw_state = 2;
    object->player.weapon_scale_rate = 5.0f;
}

static void SlowWeaponIn(GAMEOBJECT *object) {
    int animation = object->character_data->game_character->variant == 11 && (object->character_data->model_flags & 0x80) ? 133 : 16;
    if (object->character_model->action_animations[animation] != NULL) {
        if (object->id == 76) {
            PlaySfx("SBD_ArmUp", &object->collision_position);
        } else {
            float end = NuAnimEndFrame((NUANIMDATA2 *)object->character_model->action_animations[animation]);
            float first = AnimListFrame(object->character_model, animation, 0);
            float last;
            if (first < 1.0f) {
                first = 1.0f;
            }
            if (!(first >= 1.0f) || !(first < end)) {
                FastWeaponIn(object, 1);
                return;
            }
            last = AnimListFrame(object->character_model, animation, 1);
            if (last > end) {
                last = end;
            }
            if (!(last > first)) {
                FastWeaponIn(object, 1);
                return;
            }
        }
        object->player.character_context = CONTEXT_WEAPON_IN;
        object->player.context_animation = animation;
        object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
        object->player.weapon_scale = 1.0f;
        return;
    }
    FastWeaponIn(object, 1);
}

void WeaponInCode(GAMEOBJECT *object) {
    int animation;
    float first;
    float last;
    if (object->player.character_context != CONTEXT_WEAPON_IN) {
        return;
    }
    animation = object->character_data->game_character->variant == 11 && (object->character_data->model_flags & 0x80) ? 133 : 16;
    if (object->player.pad->input_magnitude > 0.0f && object->id != 17 && object->id != 154) {
        if (object->id == 76) {
            FUN_0048f7d0(object);
        } else if (object->player.weapon_scale == 1.0f && object->player.weapon_draw_state != 2) {
            FastWeaponIn(object, 0);
        }
        object->player.character_context = CHARACTER_CONTEXT_NONE;
        return;
    }
    if ((object->anim_packet.blending && object->anim_packet.blend_target_animation != animation) ||
        (!object->anim_packet.blending && object->anim_packet.animation_index != animation)) {
        object->player.weapon_scale = 1.0f;
        return;
    }
    first = AnimListFrame(object->character_model, animation, 0);
    object->player.context_timer -= FRAMETIME;
    if (object->player.context_timer <= 0.0f) {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
        if (object->player.weapon_scale != 1.0f) {
            return;
        }
    } else if (object->player.weapon_scale != 1.0f || object->player.weapon_draw_state == 2 ||
               object->anim_packet.requested_animation != animation ||
               !(*(object->anim_packet.blending ? &object->anim_packet.blend_target_time : &object->anim_packet.current_time) >= first)) {
        return;
    }
    last = AnimListFrame(object->character_model, animation, 1);
    object->player.weapon_draw_state = 2;
    object->player.weapon_scale_rate = 1.0f / AnimDuration(object->id, animation, first, last, 0);
    if (object->character_data->model_flags & 8) {
        PlaySfx("SaberOff", &object->collision_position);
    } else {
        PlaySfx("BlasterHolster", &object->collision_position);
    }
    ResetCharacterIdle(object, 1, GetDefaultIdle(object));
}

extern "C" void AutoWeaponOnOff(GAMEOBJECT *object) {
    int animation;
    if (object->player.character_context != CONTEXT_WEAPON_OUT && object->player.character_context != CONTEXT_WEAPON_IN) {
        animation = CurrentAnim(&object->anim_packet);
        if (animation != -1) {
            if (object->character_model->animations[animation]->flags & CHARANIM_GUN_OFF) {
                if (object->player.weapon_scale > 0.0f) {
                    if (object->anim_packet.flags & 4) {
                        if (object->anim_packet.blending) {
                            FastWeaponIn(object, 0);
                            return;
                        }
                    } else if (object->player.weapon_draw_state == 2) {
                        return;
                    }
                    FUN_0048f7d0(object);
                }
            } else if (object->character_model->animations[animation]->flags & CHARANIM_GUN_ON) {
                if (object->player.weapon_scale < 1.0f) {
                    if (object->anim_packet.flags & 4) {
                        if (object->anim_packet.blending) {
                            FastWeaponOut(object, 0);
                            return;
                        }
                    } else if (object->player.weapon_draw_state == 1) {
                        return;
                    }
                    SetWeaponOut(object);
                }
            }
        }
    }
}

static void WeaponScalingCode(GAMEOBJECT *object) {
    switch (object->player.weapon_draw_state) {
        case 1:
            object->player.weapon_scale = SeekLinearF(object->player.weapon_scale, 1.0f, FRAMETIME * object->player.weapon_scale_rate);
            if (object->player.weapon_scale >= 1.0f) {
                object->player.weapon_draw_state = 0;
                object->player.flags_e20 |= 0x80000;
            }
            break;
        case 2:
            object->player.weapon_scale = SeekLinearF(object->player.weapon_scale, 0.0f, FRAMETIME * object->player.weapon_scale_rate);
            if (object->player.weapon_scale <= 0.0f) {
                object->player.weapon_draw_state = 0;
                object->player.flags_e20 &= ~0x80000;
            }
            break;
    }
}

/* The character holds no weapon, or is putting it away. */
#define WEAPON_AWAY(object) (!((object)->player.flags_e20 & 0x80000) || (object)->player.weapon_draw_state == 2)

extern "C" void FindSlamOrigin(GAMEOBJECT *object, NUVEC *origin, NUVEC *end) {
    int locator;
    if (object->id == 55) {
        origin->x = object->collision_position.x;
        origin->z = object->collision_position.z;
    } else {
        locator = object->id == 97 ? 7 : object->character_data->game_character->streak_joints[0][0];
        if (locator != -1 && object->origin_joint_ready && object->character_model != NULL &&
            object->character_model->points_of_interest[locator] != NULL) {
            origin->x = object->player.locator_matrices[locator]._30;
            origin->z = object->player.locator_matrices[locator]._32;
        } else {
            origin->x = object->position.x;
            origin->z = object->position.z;
        }
    }
    origin->y = object->floor_height;
    if (end != NULL) {
        locator = object->character_data->game_character->streak_joints[0][1];
        if (locator != -1 && object->origin_joint_ready && object->character_model != NULL &&
            object->character_model->points_of_interest[locator] != NULL) {
            *end = *(NUVEC *)&object->player.locator_matrices[locator]._30;
        } else {
            *end = *origin;
        }
    }
}

extern "C" int NewBlockAction(GAMEOBJECT *object) {
    int animations[3];
    int count = 0;
    int animation;
    if (object->character_model->action_animations[26] != NULL) {
        animations[count++] = 26;
    }
    if (object->character_model->action_animations[27] != NULL) {
        animations[count++] = 27;
    }
    if (object->character_model->action_animations[28] != NULL) {
        animations[count++] = 28;
    }
    if (count == 0) {
        return 0;
    }
    if (count > 1) {
        do {
            animation = animations[qrand() / (0xffff / count + 1)];
        } while (animation == object->player.previous_block_animation);
    } else {
        animation = animations[0];
    }
    object->player.context_animation = object->player.previous_block_animation = animation;
    return 1;
}

static void FUN_0048fe60(GAMEOBJECT *object) {
    GAMEOBJECT *target = object->player.force_target;
    if (target != NULL && (target->player.character_context == 12 || target->player.character_context == 25)) {
        PlaySfx("SaberSaber01", &object->collision_position);
    }
}

static void FUN_0048fe90(GAMEOBJECT *object, int stage) {
    object->player.flags_e20 |= 0x2000000;
    object->player.sabre_flags |= 5;
    object->player.sabre_damage = stage;
    if (object->player.force_target != NULL &&
        (object->player.force_target->player.character_context == 12 || object->player.force_target->player.character_context == 25)) {
        PlaySfx("SaberSaber01", &object->collision_position);
    }
}

static void StartHold(GAMEOBJECT *object) {
    char *name;
    if (NewBlockAction(object)) {
        object->player.character_context = CONTEXT_HOLD;
        object->player.context_timer = 0.3f;
        if (object->id == 97 || object->id == 189) {
            name = "wpn_axe_swing";
        } else {
            name = "SaberMove01";
        }
        PlaySfx(name, &object->collision_position);
    } else {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
    }
}

static void StartBackFlip(GAMEOBJECT *object) {
    object->player.character_context = CONTEXT_BACKFLIP;
    ResetAnimPacket(&object->anim_packet, -1);
    if (WEAPON_AWAY(object)) {
        object->player.context_animation = 126;
    } else {
        object->player.context_animation = 12;
    }
    object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
    if (object->player.context_timer <= 0.0f) {
        object->player.context_timer = 1.0f;
    }
    object->player.delayed_turn_timer = 0.0f;
    object->player.unknown_e20_29 = 1;
    object->player.flags_e24 &= ~1;
    object->player.unknown_5c8[0] = 0.0f;
    PlayJumpSfx(object, 2);
}

static void FUN_004900b0(GAMEOBJECT *object, int hold) {
    if (object->player.character_context == 33) {
        if (object->player.unknown_e20_29 && !hold) {
            object->player.unknown_e20_29 = 0;
        }
        if (object->character_model->action_animations[object->player.context_animation] == NULL ||
            CurrentAnim(&object->anim_packet) == object->player.context_animation) {
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer <= 0.0f) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
                if (hold && !(object->player.flags_e20 & 0x20000000)) {
                    StartBackFlip(object);
                } else {
                    object->velocity.x = 0.0f;
                    object->velocity.z = 0.0f;
                }
            }
        }
    }
}

static void ShootThisFrame(GAMEOBJECT *object, int target, int hand) {
    if (object->character_data->model_flags & 0x2000) {
        NewBuzzFrames(object->player.pad->bound_pad, 1);
    } else {
        NewBuzzFrames(object->player.pad->bound_pad, 2);
    }
    object->player.shot_bolt = target;
    object->player.unknown_68b = hand;
    object->portal_flags |= 0x100;
}

static void NonJediLungeHit(GAMEOBJECT *object) {
    NewBuzz(object->player.pad->bound_pad, 0.1f);
    GameCam_Judder(GameCam, 0.5f, 0, &object->collision_position);
    object->player.slam_effect = 0;
}

extern "C" void StartFallLand(GAMEOBJECT *object) {
    PlayLandSfx(object, 0);
    if (object->character_model->action_animations[91] != NULL) {
        object->player.context_animation = 91;
    } else if (object->id == 55 && WEAPON_AWAY(object)) {
        object->player.context_animation = 130;
    } else if (object->character_data->game_character->variant != 1 && object->character_model->action_animations[10] != NULL) {
        object->player.context_animation = 10;
    } else {
        object->player.context_animation = 7;
    }
    if (object->character_model->action_animations[object->player.context_animation] != NULL) {
        object->player.character_context = CONTEXT_FALL_LAND;
        ResetAnimPacket(&object->anim_packet, -1);
        object->player.fall_animation_timer = 0.0f;
        object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
        object->player.landing_together = object->player.falling_together;
    }
    object->player.falling_together = 0;
}

static void JetPackUp(GAMEOBJECT *object) {
    object->player.jump_variant_state = 1;
    PlayJumpSfx(object, 0);
    object->velocity.y = object->character_data->game_character->jump_speed;
    if (object->character_data->game_character->variant == 1 && object->player.character_context != CONTEXT_WEAPON_OUT) {
        FastWeaponOut(object, 1);
    }
    object->player.unknown_5b8[0] = 0.0f;
}

static void StartJetPackFall(GAMEOBJECT *object, int silent) {
    object->player.jump_variant_state = 0;
    object->player.character_context = CONTEXT_JUMP;
    object->player.action_movement_state = 0;
    object->player.context_animation = 6;
    object->player.context_timer = 0.0f;
    object->player.jump_sequence = 2;
    object->player.flags_e20 &= ~0x80001000;
    object->player.airborne_collision_target = NULL;
    if (!silent && object->character_model->action_animations[75] != NULL) {
        object->player.flags_e24 &= ~1;
        object->velocity.y = object->character_data->game_character->jump_speed;
        object->player.context_animation = 75;
        PlayJumpSfx(object, 0);
    } else {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
    }
    if (object->character_data->game_character->variant == 1) {
        PlayJumpSfx(object, 1);
    }
}

static void JetPackCode(GAMEOBJECT *object, int up, int down, int unknown) {
    if (object->player.character_context == CONTEXT_LAND || object->player.character_context == CONTEXT_JETPACK_LAND ||
        (object->character_data->game_character->variant == 1 && object->player.character_context == CONTEXT_FALL_LAND)) {
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        }
    } else if (object->player.character_context == CONTEXT_JUMP) {
        if (object->ground_flags) {
            object->player.context_timer = 0.0f;
            if (object->player.context_animation == 75 && object->character_model->action_animations[76] != NULL) {
                object->player.context_animation = 76;
                object->player.context_timer = AnimDuration(object->id, 76, 0.0f, 0.0f, 1);
                if (object->player.context_timer > 0.0f) {
                    object->player.character_context = CONTEXT_JETPACK_LAND;
                }
            } else {
                object->player.context_animation = 10;
                object->player.context_timer = AnimDuration(object->id, 10, 0.0f, 0.0f, 1);
                if (object->player.context_timer > 0.0f) {
                    object->player.character_context = CONTEXT_LAND;
                }
            }
            if (object->player.context_timer > 0.0f) {
                ResetAnimPacket(&object->anim_packet, -1);
            } else {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
            }
            PlayLandSfx(object, 0);
        }
    } else if (object->player.jump_variant_state == 1) {
        if ((up || down) && object->player.character_context == CHARACTER_CONTEXT_NONE) {
            StartJetPackFall(object, down);
        }
    } else if (object->player.character_context == CONTEXT_JETPACK_UP) {
        if (AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0) != NULL) {
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer <= 0.0f) {
                JetPackUp(object);
                object->player.character_context = CHARACTER_CONTEXT_NONE;
            }
        }
    } else if (up && (object->ground_flags || object->player.ground_contact_grace_timer > 0.0f) &&
               (object->player.character_context == CHARACTER_CONTEXT_NONE || object->player.character_context == CONTEXT_WEAPON_IN ||
                object->player.character_context == CONTEXT_WEAPON_OUT || (CInfo[object->player.character_context].flags & 4))) {
        if (object->player.character_context == CONTEXT_WEAPON_IN || object->id == 5 || object->id == 222) {
            FastWeaponIn(object, 0);
        } else if (object->player.character_context == CONTEXT_WEAPON_OUT) {
            FastWeaponOut(object, 0);
        }
        object->player.context_animation = 74;
        object->player.context_timer = AnimDuration(object->id, 74, 0.0f, 0.0f, 1);
        if (object->player.context_timer <= 0.0f) {
            JetPackUp(object);
        } else {
            object->player.character_context = CONTEXT_JETPACK_UP;
            if (object->id == 5 || object->id == 222) {
                PlaySfx("Yoda_IntoHover", &object->collision_position);
            }
        }
        object->player.fall_hover_height = NO_FLOOR;
    }
}

extern "C" void StartBigJump(GAMEOBJECT *object, NUVEC *position, int slam, float height, float duration, int keep_going) {
    if (!(object->character_data->model_flags & 0x200000)) {
        ClearPlayerContext(object, 0);
        ResetPlayerContexts(&object->player);
        object->player.big_jump_animation = keep_going;
        object->player.character_context = CHARACTER_CONTEXT_BIG_JUMP;
        object->player.context_phase = 1;
        if (object->character_model->action_animations[18] != NULL) {
            object->player.context_animation = 18;
        } else if (object->id == 55 && WEAPON_AWAY(object) && object->character_model->action_animations[128] != NULL) {
            object->player.context_animation = 128;
        } else if (object->character_model->action_animations[9] != NULL) {
            object->player.context_animation = 9;
        } else {
            object->player.context_animation = 6;
        }
        object->player.context_duration = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
        if (object->player.context_duration == 0.0f) {
            object->player.context_duration = 1.0f;
            object->player.context_animation = 5;
        } else {
            ResetAnimPacket(&object->anim_packet, -1);
        }
        object->player.context_duration *= duration;
        object->player.context_timer = 0.0f;
        object->player.external_force = object->position;
        object->player.launch_origin = *position;
        if (object->id == 5 || object->id == 222) {
            object->player.launch_origin.y -= object->character_bottom * object->origin_scale;
        }
        object->movement_angle = object->facing_angle = object->movement_facing_angle =
            NuAtan2D(position->x - object->player.external_force.x, position->z - object->player.external_force.z);
        object->jump_slams = slam;
        PlayJumpSfx(object, 2);
        object->ai_packet.flags |= 0x2000000;
        object->ai_packet.jumptonode = NULL;
        object->unknown_ddc = height;
        if (object->unknown_ddc < 0.0f) {
            object->unknown_ddc = 0.0f;
        }
    }
}

extern "C" void BigJumpCode(GAMEOBJECT *object) {
    NUVEC origin;
    float ratio;
    if (object->player.character_context == CHARACTER_CONTEXT_BIG_JUMP) {
        object->respawn_timer = 0.0f;
        if (object->player.big_jump_animation && object->contact_count) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            return;
        }
        if (object->player.context_phase == 2) {
            object->player.context_timer += FRAMETIME;
            if (object->player.context_timer >= object->player.context_duration) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
            }
        } else if (object->player.context_phase == 1) {
            object->player.context_timer += FRAMETIME;
            if (object->player.context_timer >= object->player.context_duration) {
                if (object->player.context_animation == 5) {
                    object->player.character_context = CHARACTER_CONTEXT_NONE;
                } else {
                    ResetAnimPacket(&object->anim_packet, -1);
                    if (object->player.context_animation == 18) {
                        object->facing_angle -= 0x8000;
                        object->movement_facing_angle -= 0x8000;
                        object->movement_angle -= 0x8000;
                    }
                    object->player.context_phase = 2;
                    if (object->character_model->action_animations[19] != NULL) {
                        object->player.context_animation = 19;
                    } else if (object->id == 55 && WEAPON_AWAY(object) && object->character_model->action_animations[130] != NULL) {
                        object->player.context_animation = 130;
                    } else {
                        object->player.context_animation = object->character_model->action_animations[10] != NULL ? 10 : 7;
                    }
                    object->player.context_duration = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
                    if (object->player.context_duration == 0.0f) {
                        object->player.context_duration = 1.0f;
                    }
                    object->player.context_timer = 0.0f;
                    if ((object->combat_flags4 & 1) || object->jump_slams) {
                        GameCam_Judder(GameCam, -0.3f, 0, &object->collision_position);
                        PlayLandSfx(object, 3);
                    } else {
                        PlayLandSfx(object, 0);
                    }
                    NewRumbleAllPlayers(0.6f, 0, 0);
                    object->player.external_force = object->position;
                    object->velocity.x = object->velocity.y = object->velocity.z = 0.0f;
                    if (object->jump_slams) {
                        FindSlamOrigin(object, &origin, NULL);
                        AddExplosion(&origin, 2.0f, 0.4f, object, object->player.slam_effect, 25);
                    }
                    AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)object, &object->ai_packet, 255, 1);
                }
            } else {
                ratio = object->player.context_timer / object->player.context_duration;
                object->position.x =
                    (object->player.launch_origin.x - object->player.external_force.x) * ratio + object->player.external_force.x;
                object->position.y =
                    (object->player.launch_origin.y - object->player.external_force.y) * ratio + object->player.external_force.y;
                object->position.z =
                    (object->player.launch_origin.z - object->player.external_force.z) * ratio + object->player.external_force.z;
                ratio =
                    NU_SIN_LUT((int)(ratio * 32768.0f)) * object->character_data->game_character->second_jump_height * object->unknown_ddc;
                object->position.y += ratio + ratio;
                NuVecSub(&object->velocity, &object->position, &object->start_position);
                NuVecScale(&object->velocity, &object->velocity, 1.0f / FRAMETIME);
            }
        }
        if (object->player.character_context != CHARACTER_CONTEXT_NONE) {
            object->ai_packet.flags |= 0x2000000;
        }
    }
}

void ComboRotateCode(GAMEOBJECT *object, int hold) {
    float ratio;
    if (object->player.character_context != CONTEXT_COMBO_ROTATE) {
        return;
    }
    object->player.context_timer += FRAMETIME;
    if (object->player.context_timer >= object->player.context_timer) {
        if (hold) {
            StartHold(object);
        } else {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        }
        ratio = 1.0f;
    } else {
        ratio = object->player.context_timer / object->player.context_duration;
    }
    if (object->player.takeover_turn_direction == 1) {
        object->movement_angle = object->player.unknown_662 - (int)(ratio * -32768.0f);
    } else {
        object->movement_angle = object->player.unknown_662 - (int)(ratio * 32768.0f);
    }
    object->facing_angle = object->movement_facing_angle = object->movement_angle;
}

static GAMEOBJECT *FUN_00490cd0(GAMEOBJECT *object) {
    GAMEOBJECT *other;
    int i;
    if (object->character_model->action_animations[26] == NULL && object->character_model->action_animations[27] == NULL &&
        object->character_model->action_animations[28] == NULL) {
        return NULL;
    }
    other = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, other++) {
        if (other != object && other->character && !other->dead && other->player.character_context == CONTEXT_ATTACK &&
            !((other->player.flags_e20 & 0x100000) || (other->player.flags_e20 & 0x200000)) && other->player.force_target == object) {
            return other;
        }
    }
    return NULL;
}

static GAMEOBJECT *FUN_00490d50(GAMEOBJECT *object) {
    GAMEOBJECT *other;
    int i;
    /* A slip in the original: the ! belongs to the test of the flag, so this never rejects a character. */
    if (((!object->character_data->model_flags) & 8) && object->id != 59 && object->id != 189) {
        return NULL;
    }
    if (object->character_model->action_animations[26] == NULL && object->character_model->action_animations[27] == NULL &&
        object->character_model->action_animations[28] == NULL) {
        return NULL;
    }
    other = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, other++) {
        if (other != object && other->character && !other->dead && other->player.character_context == CONTEXT_FORCE &&
            other->player.force_target == object &&
            (other->id != 97 || other->player.context_animation != 88 || !(other->player.flags_e20 & 0x2000000))) {
            return other;
        }
    }
    return NULL;
}

static PART *FUN_00490e00(GAMEOBJECT *object) {
    if (object->player_index == -1) {
        return NULL;
    }
    if (object->character_model->action_animations[26] == NULL && object->character_model->action_animations[27] == NULL &&
        object->character_model->action_animations[28] == NULL) {
        return NULL;
    }
    return FindIncomingPart(object, &object->collision_position,
                            object->bounds_half_height > object->bounds_radius ? object->bounds_half_height : object->bounds_radius, 10,
                            0.0f);
}

static void StartComboJump(GAMEOBJECT *object, int forwards) {
    object->velocity.y = object->character_data->game_character->second_jump_speed;
    object->player.character_context = CONTEXT_JUMP;
    object->player.action_movement_state = 2;
    if (forwards) {
        object->player.context_animation = 12;
        object->player.flags_e20 |= 0x8000000;
    } else {
        object->player.context_animation = 18;
        object->player.flags_e20 &= ~0x8000000;
    }
    object->ground_flags = 0;
    object->terrain_contact_mask = 0;
    object->player.context_timer = 0.0f;
    object->player.flags_e24 &= ~1;
    object->player.delayed_turn_timer = 0.0f;
    object->player.unknown_5c8[0] = 0.0f;
    object->player.flags_e20 = (object->player.flags_e20 & ~0x1000) | 0x20000000;
    object->player.airborne_collision_target = NULL;
    PlayJumpSfx(object, 2);
    ResetAnimPacket(&object->anim_packet, object->player.context_animation);
    if (object->player_controlled) {
        object->portal_flags |= 0x100;
    }
}

static int StartBlock(GAMEOBJECT *object) {
    char *name;
    if (NewBlockAction(object)) {
        object->player.character_context = CONTEXT_BLOCK;
        object->player.block_latch = 0;
        if (object->player.incoming_bolt != NULL) {
            object->player.blocked_bolt = object->player.incoming_bolt;
            object->player.blocked_part = NULL;
            object->player.block_attacker = NULL;
            object->player.context_timer = 0.3f;
            object->player.blocked_attack_stage = 0;
        } else {
            object->player.blocked_bolt = NULL;
            if (object->player.incoming_part != NULL) {
                object->player.blocked_part = object->player.incoming_part;
                object->player.block_attacker = NULL;
                object->player.context_timer = 0.3f;
                object->player.blocked_attack_stage = 0;
            } else {
                object->player.context_timer = 0.1f;
                if (object->player.incoming_special != NULL) {
                    object->player.block_attacker = object->player.incoming_special;
                    object->player.blocked_part = NULL;
                    object->player.blocked_attack_stage = object->player.incoming_special->player.context_animation;
                    object->player.flags_e24 |= 0x10;
                } else {
                    object->player.block_attacker = object->player.incoming_melee;
                    object->player.blocked_part = NULL;
                    object->player.blocked_attack_stage = object->player.incoming_melee->player.combo_stage + 1;
                }
            }
        }
        if (object->id == 97 || object->id == 189) {
            name = "wpn_axe_swing";
        } else {
            name = "SaberMove01";
        }
        PlaySfx(name, &object->collision_position);
        return 1;
    }
    object->player.character_context = CHARACTER_CONTEXT_NONE;
    return 0;
}

static void BlockCode(GAMEOBJECT *object, int pressed, int held, int jump, int start) {
    GAMEOBJECT *attacker;
    BOLT *bolt;
    GAMEOBJECT *melee;
    if ((object->player.flags_e20 & 0x80000) && !object->player.weapon_draw_state) {
        if (object->character_model->action_animations[26] != NULL || object->character_model->action_animations[27] != NULL ||
            object->character_model->action_animations[28] != NULL) {
            bolt = FindIncomingBolt(object, 0, 0);
        } else {
            bolt = NULL;
        }
        object->player.incoming_bolt = bolt;
        object->player.incoming_melee = melee = FUN_00490cd0(object);
        object->player.incoming_special = FUN_00490d50(object);
        if (bolt == NULL && melee == NULL) {
            object->player.incoming_part = FUN_00490e00(object);
        }
        if (!(object->player.flags_e20 & 0x10000000) &&
            (object->player.incoming_bolt != NULL || object->player.incoming_melee != NULL || object->player.incoming_part != NULL) &&
            object->player.character_context == CHARACTER_CONTEXT_NONE) {
            object->player.flags_e20 |= 0x10000000;
        }
    }
    if (object->player.character_context == 12) {
        attacker = object->player.block_attacker;
        if (attacker != NULL && jump && object->character_model->action_animations[18] != NULL) {
            SetComboOpponent(object, 1.0f, 1, 0);
            StartComboJump(object, 0);
            return;
        }
        if (!object->player.block_latch) {
            if (attacker != NULL && object->player.blocked_attack_stage) {
                if ((attacker->flags_1fc_word & 0x1000) && !attacker->dead) {
                    if (object->player.flags_e24 & 0x10) {
                        if (attacker->player.character_context == 39 &&
                            attacker->player.context_animation == object->player.blocked_attack_stage &&
                            (attacker->id != 97 || attacker->player.context_animation != 88 || !(attacker->player.flags_e20 & 0x2000000))) {
                            return;
                        }
                        object->player.blocked_attack_stage = 0;
                        return;
                    } else {
                        if (attacker->player.character_context == 5 &&
                            attacker->player.combo_stage + 1 <= object->player.blocked_attack_stage) {
                            return;
                        }
                        object->player.blocked_attack_stage = 0;
                        return;
                    }
                }
                object->player.blocked_attack_stage = 0;
                return;
            }
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer <= 0.0f) {
                object->player.block_latch = 1;
                object->player.context_timer = 0.2f;
            }
            return;
        }
        if (object->id == 97 && !object->player_controlled) {
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer <= 0.0f) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
                object->player.block_cooldown = 1.5f;
            }
            return;
        }
        if (pressed && (object->player.incoming_bolt != NULL || object->player.incoming_melee != NULL ||
                        object->player.incoming_special != NULL || object->player.incoming_part != NULL)) {
            if (StartBlock(object)) {
                return;
            }
        }
        if (held && object->player.incoming_bolt != NULL) {
            object->player.context_timer = 0.2f;
            return;
        }
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            if (held) {
                attacker = object->player.block_attacker;
                if (attacker == NULL || attacker->id != 97 || attacker->player.character_context != 39 ||
                    attacker->player.context_animation != 88 || !(attacker->player.flags_e20 & 0x2000000)) {
                    StartHold(object);
                    return;
                }
            }
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        }
        return;
    }
    if (object->player.block_cooldown > 0.0f) {
        object->player.block_cooldown -= FRAMETIME;
        return;
    }
    if (!start || !pressed || !object->ground_flags || (CInfo[object->player.character_context].flags & 0x20) ||
        !(object->portal_flags & 2) ||
        (object->player.incoming_bolt == NULL && object->player.incoming_melee == NULL && object->player.incoming_special == NULL &&
         object->player.incoming_part == NULL)) {
        return;
    }
    StartBlock(object);
}

extern "C" void StartJump(GAMEOBJECT *object, int movement) {
    object->player.character_context = CONTEXT_JUMP;
    object->player.action_movement_state = movement;
    if (object->id == 55 && WEAPON_AWAY(object)) {
        object->player.context_animation = 127;
    } else {
        object->player.context_animation = 6;
    }
    object->ground_flags = 0;
    object->terrain_contact_mask = 0;
    object->player.context_timer = 0.0f;
    object->velocity.y = object->character_data->game_character->jump_speed;
    object->player.flags_e24 &= ~1;
    object->player.delayed_turn_timer = 0.0f;
    object->player.unknown_5c8[0] = 0.0f;
    object->player.jump_sequence = 1;
    object->player.flags_e20 = (object->player.flags_e20 & ~0x1000) | 0x20000000;
    object->player.airborne_collision_target = NULL;
    object->player.unknown_693 = 0;
    object->player.unknown_608 = object->collision_min.y;
    if ((signed char)movement != 6) {
        ResetAnimPacket(&object->anim_packet, -1);
        PlayJumpSfx(object, 0);
    }
}

static void FUN_004914a0(GAMEOBJECT *object) {
    BOLT *bolt = object->player.incoming_bolt;
    int animation = object->player.context_animation;
    NUVEC side;
    side = bolt->direction;
    NuVecRotateY(&side, &side, 0x4000);
    if (object->player.flags_e20 & 0x8000) {
        object->player.context_animation = object->player.alternate_animation == 38 ? 81 : 38;
    } else if ((object->collision_position.x - bolt->position.x) * side.x + (object->collision_position.z - bolt->position.z) * side.z <
               0.0f) {
        object->player.context_animation = 81;
    } else {
        object->player.context_animation = 38;
    }
    object->player.alternate_animation = object->player.context_animation;
    if (object->character_model->action_animations[object->player.context_animation] != NULL) {
        object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 0);
        if (object->player.context_timer > 0.0f) {
            object->player.character_context = 38;
            object->player.force_opponent = NULL;
            object->player.landing_followup = 0;
            ResetAnimPacket(&object->anim_packet, -1);
            if (object->player.context_animation == 90 && object->player.pad->input_magnitude > 0.0f) {
                object->player.force_target = NULL;
            } else {
                object->player.force_target = bolt->owner;
                if (FaceOpponent(object, NULL)) {
                    object->facing_angle = object->movement_angle = object->movement_facing_angle;
                }
            }
        }
    }
    if (object->player.character_context != 38) {
        object->player.context_animation = animation;
    }
}

static void PunchCode(GAMEOBJECT *object, int pressed, int held, int opponents_only, int single, float wait) {
    GAMEOBJECT *target;
    GAMEOBJECT *opponent;
    NUVEC delta;
    NUVEC forward;
    float *frame;
    float hit_frame;
    float distance;
    float speed;
    int was_hit;
    int damage;
    u16 angle;
    if (object->player.character_context == 39) {
        if (object->player.context_animation == 102 && object->player.force_target == NULL) {
            if (object->player.weapon_was_out) {
                FastWeaponOut(object, 1);
            }
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            if (wait != 0.0f) {
                object->player.quick_shoot_timer = wait;
            }
            return;
        }
        was_hit = object->player.unknown_e20_25;
        target = NULL;
        frame = AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0);
        if (frame != NULL) {
            if (!(object->player.flags_e20 & 0x800000) && pressed) {
                object->player.flags_e20 |= 0x800000;
            }
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer <= 0.0f) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
                if (object->player.context_animation == 102) {
                    if (object->player.context_phase == 1) {
                        if (object->player.force_target->player_controlled && ExtrasCheats[11].on) {
                            damage = 1;
                        } else {
                            damage = -1;
                        }
                        ObjHitObj(object, object->player.force_target, damage, 0);
                    }
                } else {
                    if (!(object->player.flags_e20 & 0x2000000)) {
                        target = object->player.force_target;
                        object->player.flags_e20 |= 0x2000000;
                    }
                    if (!single && object->player.combo_stage < 2 && (object->player.flags_e20 & 0x800000)) {
                        object->player.force_target = NULL;
                        object->player.force_opponent = NULL;
                        object->player.force_target = FindComboOpponent(object, 1.25f, 0.3f, 1, 1);
                        if (object->player.force_target != NULL || !opponents_only) {
                            object->player.combo_stage++;
                            if (object->player.combo_stage == 1) {
                                object->player.context_animation = 87;
                            } else {
                                object->player.context_animation = 88;
                            }
                            if (object->character_model->action_animations[object->player.context_animation] != NULL) {
                                object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 0);
                                if (object->player.context_timer > 0.0f) {
                                    object->player.character_context = 39;
                                    object->player.force_opponent = NULL;
                                    object->player.flags_e20 &= ~0x2800000;
                                    ResetAnimPacket(&object->anim_packet, -1);
                                    if (!opponents_only && object->player.force_target == NULL && object->player_controlled) {
                                        object->player.force_opponent = ForceOpponent(object, 4.0f, 0.3f, 4);
                                    }
                                    if (object->player.force_target == NULL && object->player.force_opponent == NULL) {
                                        object->movement_facing_angle = GetInputAngle(object, object->player.pad);
                                    }
                                }
                            }
                        }
                    } else if (!opponents_only && held) {
                        StartHold(object);
                    }
                }
                if (object->player.character_context == CHARACTER_CONTEXT_NONE) {
                    if (object->player.weapon_was_out) {
                        FastWeaponOut(object, 1);
                    }
                    if (wait != 0.0f) {
                        object->player.quick_shoot_timer = wait;
                    }
                }
            }
            if (!(object->player.flags_e20 & 0x2000000)) {
                hit_frame = AnimListFrame(object->character_model, object->player.context_animation, 0);
                if (hit_frame > 0.0f && *frame >= hit_frame) {
                    object->player.flags_e20 |= 0x2000000;
                }
            }
        }
        if (was_hit || !(object->player.flags_e20 & 0x2000000)) {
            return;
        }
        if (target == NULL) {
            target = object->player.force_target;
        }
        if (object->id == 97 && object->player.context_animation == 88) {
            NewRumbleAllPlayers(0.4f, 0.0f, 1);
            NewRumble(object->player.pad->bound_pad, 0.7f);
            GameCam_Judder(GameCam, 0.25f, 0, &object->collision_position);
            PlaySfx("fs_gamorr_land", &object->lower_position);
        }
        if (target != NULL) {
            if ((target->flags_1fc_word & 1) && (target->flags_1fc_word & 0x1000) && target->dead == 0) {
                if (target->player.character_context == CONTEXT_HOLD) {
                    NewBlockAction(target);
                    return;
                }
                NuVecRotateY(&forward, &v001, object->movement_angle);
                distance = NuVecDistSqr(&target->position, &object->position, &delta);
                if (forward.x * delta.x + forward.z * delta.z > 0.0f) {
                    speed = target->bounds_radius + object->bounds_radius + 0.3f;
                    if (distance < speed * speed) {
                        if (target->player.character_context == CONTEXT_BLOCK || CannotKill(target)) {
                            NewRumble(object->player.pad->bound_pad, 0.5f);
                            NewRumble(target->player.pad->bound_pad, 0.5f);
                        } else {
                            DamageGameObject(object, target, 3);
                        }
                        if (!(target->flags_1fc & 2)) {
                            speed = target->character_data->game_character->run_speed;
                            if (object->scaled_radius > 1.0f) {
                                speed /= object->scaled_radius;
                            }
                            target->velocity.x += speed * NU_SIN_LUT(object->movement_facing_angle);
                            target->velocity.z += speed * NU_COS_LUT(object->movement_facing_angle);
                        }
                    }
                }
            }
        } else if (object->player.force_opponent != NULL && !(object->player.force_opponent->flags & 0x101) &&
                   NuSpecialGetVisibilityFn(&object->player.force_opponent->special)) {
            if (SmashForce(object, object->player.force_opponent, NULL, 4, 1, 0)) {
                NewBuzz(object->player.pad->bound_pad, 0.1f);
            }
            NewRumble(object->player.pad->bound_pad, 0.5f);
        }
        return;
    }
    if (wait != 0.0f && object->player.quick_shoot_timer > 0.0f) {
        object->player.quick_shoot_timer -= FRAMETIME;
        return;
    }
    if (!pressed || !object->ground_flags || object->player.character_context != CHARACTER_CONTEXT_NONE) {
        return;
    }
    object->player.force_target = NULL;
    object->player.force_opponent = NULL;
    opponent = object->player.force_target = FindComboOpponent(object, 1.25f, 0.3f, 1, 1);
    if (opponent == NULL && (!(object->flags_1fc & 0x80) || opponents_only)) {
        return;
    }
    if (object->player.force_target != NULL && (object->flags_1fc & 0x80) && opponent->player.character_context != CONTEXT_FORCED &&
        (object->player.context_phase = FUN_00489dd0(object, opponent)) != 0) {
        object->player.context_animation = 102;
        object->player.combo_stage = 2;
    } else {
        object->player.context_animation = 83;
        object->player.combo_stage = 0;
        if (!opponents_only && opponent == NULL && object->player_controlled) {
            object->player.force_opponent = ForceOpponent(object, 4.0f, 0.3f, 4);
        }
    }
    if (object->character_model->action_animations[object->player.context_animation] != NULL) {
        object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 0);
        if (object->player.context_timer > 0.0f) {
            object->player.flags_e20 &= ~0x2800000;
            object->player.character_context = 39;
            ResetAnimPacket(&object->anim_packet, -1);
            if (object->character_data->game_character->flags & 0x20) {
                object->player.weapon_was_out = 1;
                SetWeaponOut(object);
            } else {
                object->player.weapon_was_out = (object->player.flags_e20 & 0x80000) || object->player.weapon_draw_state == 1;
                FUN_0048f7d0(object);
            }
            if (object->player.context_animation == 102) {
                opponent->player.character_context = CONTEXT_FORCED;
                opponent->player.context_phase = object->player.context_phase;
                opponent->player.force_target = object;
                opponent->player.context_animation = 107;
                opponent->player.context_timer = AnimDuration(opponent->id, 107, 0.0f, 0.0f, 0);
                ResetAnimPacket(&opponent->anim_packet, -1);
                angle = NuAtan2D(opponent->position.x - object->position.x, opponent->position.z - object->position.z);
                object->movement_facing_angle = angle;
                opponent->movement_facing_angle = angle + 0x8000;
            }
        }
    }
}

static void StartBuck(GAMEOBJECT *object) {
    NUVEC offset;
    NUVEC position;
    float height;
    int i;
    if (object->character_model->action_animations[42] != NULL) {
        object->player.character_context = CONTEXT_BUCK;
        object->player.context_animation = 42;
        object->player.context_timer = AnimDuration(object->id, 42, 0.0f, 0.0f, 1);
        if (WORLD->level_idx == 78 && object->id == 198) {
            for (i = 0; i < 8; i++) {
                if (Player[i] != NULL && Player[i]->flags_1fc_bit_0 && Player[i]->character && !Player[i]->dead &&
                    Player[i]->player.takeover_source == NULL) {
                    NuVecSub(&offset, &Player[i]->lower_position, (NUVEC *)&object->player.locator_matrices[1]._30);
                    if (offset.y > buck_miny && offset.y < buck_maxy &&
                        offset.x * offset.x + offset.z * offset.z < buck_xzrange * buck_xzrange) {
                        NuVecRotateY(&position, &buck_offset, object->movement_angle);
                        NuVecAdd(&position, &position, &Player[i]->collision_position);
                        height = GameShadow(NULL, &position, 5.0f, -1);
                        if (height != NO_FLOOR) {
                            position.y = height;
                        }
                        StartBigJump(Player[i], &position, 0, buck_jump_factor, buck_jump_time_mul, 1);
                    }
                }
            }
            PlaySfx("JumpLunge", &object->collision_position);
        }
    }
}

extern "C" void GetTakeOverPos(GAMEOBJECT *object, NUVEC *position) {
    int locator = object->character_data->game_character->ride_locator;
    if (locator != -1 && object->character_model->points_of_interest[locator] != NULL) {
        *position = *(NUVEC *)&object->player.locator_matrices[locator]._30;
    } else {
        position->x = object->position.x;
        position->y = object->upper_position.y;
        position->z = object->position.z;
    }
}

static void SetTakeOverPosition(GAMEOBJECT *object, NUVEC *position) {
    if (object->player.takeover_source != NULL) {
        if (position != NULL) {
            object->position = *position;
        } else {
            GetTakeOverPos(object->player.takeover_source, &object->position);
        }
        object->pitch_angle = 0;
        object->roll_angle = 0;
        object->movement_angle = object->player.takeover_source->facing_angle;
        object->facing_angle = object->player.takeover_source->facing_angle;
        object->movement_facing_angle = object->player.takeover_source->facing_angle;
    }
    GameObjectOrigin(object);
}

extern "C" void ReleaseTakeOver(GAMEOBJECT *object) {
    GAMEOBJECT *ridden;
    GAMEOBJECT *rider;
    GAMEOBJECT *other = object->player.takeover_source;
    AISCRIPTPROCESS rider_processor;
    AISCRIPTPROCESS ridden_processor;
    float scale;
    float height;
    unsigned int rider_controlled;
    unsigned int ridden_controlled;
    if (other == NULL) {
        return;
    }
    if (object->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER) {
        rider = object;
        ridden = other;
    } else {
        rider = other;
        ridden = object;
    }
    rider_processor = rider->ai_packet.processor;
    ridden_processor = ridden->ai_packet.processor;
    rider_controlled = rider->ai_controlled;
    ridden_controlled = ridden->ai_controlled;
    if ((rider->flags_ef0 & 0x40000000) || TagCode(rider, ridden, 1)) {
        rider->ai_packet.processor = ridden_processor;
        ridden->ai_packet.processor = rider_processor;
        AICreatureResumeScript(ridden);
        rider->ai_controlled = ridden_controlled;
        ridden->ai_controlled = rider_controlled;
        SetTakeOverPosition(rider, NULL);
        rider->player.takeover_source = NULL;
        rider->player.character_context = CHARACTER_CONTEXT_NONE;
        rider->velocity.x = 0.1f * (qrand() * (1.0f / 65535.0f)) - 0.05f;
        rider->velocity.z = 0.1f * (qrand() * (1.0f / 65535.0f)) - 0.05f;
        if (ridden->id == 42 && WORLD->level_idx == 140) {
            scale = SpeederChaseATATInOutMul(&rider->position, &SpeederChaseATATExitLandPos);
            StartBigJump(rider, &SpeederChaseATATExitLandPos, 0, ATATJUMPOUTHEIGHTMUL * scale, ATATJUMPOUTTIMEMUL * scale, 0);
            GameCam_Blend(GameCam, 2.0f, 0.0f, 1);
        } else {
            StartJump(rider, 0);
        }
        rider->player.airborne_collision_target = ridden;
        if (WORLD->level_idx == 112) {
            rider->velocity.x = NU_SIN_LUT(0xd556);
            rider->velocity.z = NU_COS_LUT(0xd556);
        } else {
            rider->velocity.x = 0.0f;
            rider->velocity.z = 0.0f;
        }
        rider->player.flags_e24 |= 0x80;
        rider->player.pad->buttons_held = 0;
        rider->player.pad->buttons_pressed = 0;
        height = ridden->upper_position.y;
        if (ridden->id == 132 || ridden->id == 103) {
            height += 1.0f;
        }
        height = height - rider->lower_position.y + 0.1f;
        if (height > rider->character_data->game_character->jump_height) {
            height = height * rider->character_data->game_character->gravity * -2.0f;
            rider->velocity.y = NuFsqrt(height);
        }
        if (ridden->character_data->game_character->hover_height > 0.0f) {
            ridden->velocity.y -= rider->velocity.y * 0.5f;
        }
        if (ridden->id == 132 || ridden->id == 103) {
            StartBuck(ridden);
            NewRumble(rider->player.pad->bound_pad, 0.6f);
        }
        ridden->player.takeover_source = NULL;
        rider->player.flags_e24 &= ~0x40;
        ridden->player.flags_e24 &= ~0x40;
        rider->ai_packet.pathinfo.onpath = 0;
        ridden->ai_update_position = ridden->position;
        if (rider->player_index != -1 || ridden->player_index != -1) {
            GameCam_Blend(GameCam, 0.3f, 0.0f, 1);
        }
        if (AIScriptSetBaseScriptStateByName(&rider->ai_packet.processor, "ReleasedTakeOver")) {
            AIScriptProcess(WORLD->ai_sys, (APIOBJECT *)rider, &rider->ai_packet, &rider->ai_packet.processor, FRAMETIME);
        }
        if (AIScriptSetBaseScriptStateByName(&ridden->ai_packet.processor, "ReleasedTakeOver")) {
            AIScriptProcess(WORLD->ai_sys, (APIOBJECT *)ridden, &ridden->ai_packet, &ridden->ai_packet.processor, FRAMETIME);
        }
        if (ridden->id == 198) {
            if (ridden->player.character_context == CONTEXT_BUCK) {
                ridden->player.context_timer -= FRAMETIME;
                if (ridden->player.context_timer <= 0.0f) {
                    ridden->player.character_context = CHARACTER_CONTEXT_NONE;
                }
            } else if (ridden->player.character_context == CHARACTER_CONTEXT_NONE) {
                StartBuck(ridden);
            }
        }
    }
    if (WORLD->level_idx == 36) {
        GameCam_Blend(GameCam, 0.5f, 0.0f, 1);
    }
}

extern "C" void FUN_00492580(void) {
    int i;
    for (i = 0; i < 8; i++) {
        if (Player[i] != NULL) {
            ReleaseTakeOver(Player[i]);
        }
    }
}

static void SetRideAction(GAMEOBJECT *object, GAMEOBJECT *vehicle) {
    int animation;
    object->player.context_animation = 110;
    if (vehicle->character_data->game_character->variant == 12) {
        if (CurrentAnim(&vehicle->anim_packet) == 3 || CurrentAnim(&vehicle->anim_packet) == 23) {
            animation = 139;
        } else {
            animation = 138;
        }
    } else {
        switch (vehicle->id) {
            case 101:
            case 179:
                animation = 114;
                break;
            case 132:
                animation = 115;
                break;
            case 10:
                animation = 116;
                break;
            case 103:
                animation = 117;
                break;
            case 25:
                animation = 118;
                break;
            case 195:
                animation = 141;
                if (object->character_model->action_animations[141] != NULL) {
                    break;
                }
            case 133:
            case 205:
                animation = 119;
                break;
            default:
                return;
        }
    }
    if (object->character_model->action_animations[animation] != NULL) {
        object->player.context_animation = animation;
    }
}

static void TakeOver2GetIn(GAMEOBJECT *object, GAMEOBJECT *vehicle) {
    NUVEC position;
    float scale;
    if (object != NULL && object->flags_1fc_bit_0 && vehicle != NULL && vehicle->flags_1fc_bit_0 &&
        object->player.takeover_source == NULL && vehicle->player.takeover_source == NULL) {
        object->player.character_context = CHARACTER_CONTEXT_GET_IN;
        if (object->character_model->action_animations[6] != NULL) {
            ResetAnimPacket(&object->anim_packet, -1);
            if (object->id == 55 && WEAPON_AWAY(object)) {
                object->player.context_animation = 127;
            } else {
                object->player.context_animation = 6;
            }
            object->player.context_duration = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
        } else {
            object->player.context_animation = 5;
            object->player.context_duration = 0.5f;
        }
        if (vehicle->id == 42 && WORLD->level_idx == 140) {
            GetTakeOverPos(vehicle, &position);
            scale = SpeederChaseATATInOutMul(&object->position, &position);
            object->player.context_duration = object->player.context_duration * (scale * 2.0f);
            if (LevGizObst[1] != NULL) {
                Obstacle_PlayForwards(NULL, LevGizObst[1], 1, 0);
            }
        }
        object->player.external_force = object->position;
        object->player.unknown_662 = object->movement_angle;
        object->player.context_timer = 0.0f;
        object->player.force_target = vehicle;
        object->reciprocal_target = NULL;
        vehicle->reciprocal_target = NULL;
        PlayJumpSfx(object, 0);
    }
}

extern "C" void FUN_004928e0(void) {
    memset(takeoverobjects, 0, sizeof(takeoverobjects));
    num_takeoverobjects = 0;
}

extern "C" void RegisterTakeOverObject(GAMEOBJECT *object) {
    int i;
    int area;
    if (!(object->character_data->game_character->flags & 0x80) && (object->flags_1f8 & 0x4000) && WORLD->level_idx != 140) {
        area = LDataList[WORLD->level_idx].unknown_031;
        if (num_takeoverobjects < 8 && (object->flags_1f8 & 0x400)) {
            for (i = 0; i < num_takeoverobjects; i++) {
                if (takeoverobjects[i].object == object) {
                    return;
                }
            }
            takeoverobjects[i].object = object;
            if (object->ai_packet.processor.aiscript != NULL && object->ai_packet.processor.aiscript->name != NULL) {
                NuStrNCpy(takeoverobjects[i].script, object->ai_packet.processor.aiscript->name, sizeof(takeoverobjects[i].script));
            }
            takeoverobjects[i].id = object->id;
            takeoverobjects[i].creature = object->ai_packet.creatdataix;
            takeoverobjects[i].start_area = area;
            takeoverobjects[i].area = area;
            num_takeoverobjects++;
        }
    }
}

extern "C" void StoreStatusTakeOverObjectSys(void) {
    TAKEOVEROBJECT *takeover;
    int area = LDataList[WORLD->level_idx].unknown_031;
    unsigned char character;
    int i;
    for (i = 0; i < num_takeoverobjects; i++) {
        takeover = &takeoverobjects[i];
        if (takeover->object != NULL) {
            takeover->position = takeover->object->last_safe_position;
            takeover->angle = takeover->object->movement_angle;
            if (takeover->object->player.takeover_source != NULL &&
                takeover->object->player.takeover_source->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER &&
                takeover->object->player_index != -1 && last_door != NULL && last_door->characters != 0 &&
                (last_door->characters == (u64)-1 ||
                 ((character = LevelCharacterID(takeover->object->id)) < 63 && ((1u << character) & last_door->characters)))) {
                takeover->player_index = takeover->object->player_index;
            } else {
                takeover->player_index = -1;
            }
            takeover->hitpoints = takeover->object->current_hp;
            if (takeover->hitpoints == 0 && takeover->object->max_hitpoints) {
                takeover->hitpoints = takeover->object->max_hitpoints;
            }
            takeover->area = area;
        }
    }
}

static void PushCode(GAMEOBJECT *object) {
    GIZSPINNER *spinner;
    int context;
    int material;
    int i;
    if (VehicleArea || object->player_index == -1 || object->character_model->action_animations[84] == NULL) {
        return;
    }
    context = object->player.character_context;
    if (Pushing(object, NULL, &material)) {
        if (object->floor_surface == 17) {
            object->player.platform_push_timer = 0.5f;
        } else {
            object->player.platform_push_timer += FRAMETIME + FRAMETIME;
            if (object->player.platform_push_timer > 0.25f) {
                object->player.platform_push_timer = 0.5f;
            }
        }
    } else if (object->player.pad->input_magnitude <= 0.0f) {
        object->player.platform_push_timer = 0.0f;
    } else {
        object->player.platform_push_timer -= FRAMETIME;
        if (object->player.platform_push_timer < 0.0f) {
            object->player.platform_push_timer = 0.0f;
        }
    }
    if (object->player.character_context != 40 && object->player.character_context != 41) {
        if (object->ground_flags && object->player.character_context == CHARACTER_CONTEXT_NONE &&
            object->player.platform_push_timer >= 0.25f) {
            if (material != SPINNER_PUSH_FORWARDS && material != SPINNER_PUSH_BACKWARDS) {
                object->player.character_context = 40;
            } else {
                spinner = object->player.pushed_spinner = Spinner_Find(WORLD, &object->collision_position, 1);
                if (spinner != NULL && spinner->player == -1 && spinner->timer <= 0.0f) {
                    for (i = 0; i < 8; i++) {
                        if (Player[i] != NULL && Player[i] != object && Player[i]->player.character_context == 41 &&
                            Player[i]->player.pushed_spinner == spinner) {
                            break;
                        }
                    }
                    if (i == 8) {
                        object->player.character_context = 41;
                        object->player.unknown_6a6 = material;
                        FastWeaponIn(object, 0);
                    }
                }
            }
            if (object->player.character_context != CHARACTER_CONTEXT_NONE) {
                object->player.context_animation = 84;
                SetPushAngle(object);
            }
        }
    } else if (object->player.platform_push_timer <= 0.0f) {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
    }
    if (object->player.character_context == 41) {
        if (Spinner_Push(object->player.pushed_spinner, (signed char)object->player.unknown_6a6)) {
            if (object->player_controlled) {
                NewRumble(object->player.pad->bound_pad, 0.4f * (qrand() * (1.0f / 65535.0f)));
            }
            PlaySfx("fly_paddle_rotate_lp", &object->collision_position);
        } else if (qrand() < 0x800) {
            Spinner_PushFail(object, object->player.pushed_spinner);
        } else {
            object->player.pushed_spinner->flags &= ~0x300;
        }
    } else {
        PushBlock(object);
    }
    if ((object->player.character_context == 40 || object->player.character_context == 41) && object->player.character_context != context) {
        FastWeaponIn(object, 0);
        PlayGruntSfx(object);
    }
}

extern "C" void ReleasePush(GAMEOBJECT *object) {
    if (object->player.character_context == 40 || object->player.character_context == CHARACTER_CONTEXT_PUSH_SPINNER) {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
        object->player.platform_push_timer = 0.0f;
    }
}

extern "C" void MakeThrowVector(NUVEC *velocity, NUVEC *from, NUVEC *to, NUVEC *to_velocity, float speed, float gravity) {
    NUVEC target;
    NUVEC start;
    NUVEC offset;
    float time;
    float rise;
    u16 angle;
    int i;
    target = *to;
    for (i = 0; i < 3; i++) {
        start.x = from->x;
        start.y = 0.0f;
        start.z = from->z;
        NuVecSub(&offset, &target, &start);
        time = NuVecMag(&offset) * (1.0f / speed);
        NuVecAddScale(&target, to, to_velocity, time);
    }
    time = NuVecXZDist(&target, from, NULL) * (1.0f / speed);
    rise = (target.y - from->y) / (time + FRAMETIME) - time * (gravity * 0.5f);
    angle = NuAtan2D(target.x - from->x, target.z - from->z);
    velocity->x = speed * NU_SIN_LUT(angle);
    velocity->y = rise;
    velocity->z = speed * NU_COS_LUT(angle);
}

static int GetSabreLocators(GAMEOBJECT *object, int *locators, int index, int *hand) {
    int unused;
    if (!object->origin_joint_ready || !(object->player.flags_e24 & 2)) {
        return 0;
    }
    if (hand == NULL) {
        hand = &unused;
    }
    if (object->id == 56 &&
        ((object->player.character_context == CONTEXT_ATTACK &&
          (object->player.context_animation == 47 || object->player.context_animation == 48 || object->player.context_animation == 50 ||
           object->player.context_animation == 51 || object->player.context_animation == 52 || object->player.context_animation == 53 ||
           object->player.context_animation == 55 || object->player.context_animation == 57 || object->player.context_animation == 58 ||
           object->player.context_animation == 61)) ||
         (object->player.character_context == CONTEXT_JUMP && object->player.action_movement_state == 4))) {
        *hand = index != 1;
    } else {
        *hand = index;
    }
    locators[0] = object->character_data->game_character->streak_joints[*hand][0];
    if (locators[0] != -1 && object->character_model->points_of_interest[locators[0]] != NULL) {
        locators[1] = object->character_data->game_character->streak_joints[*hand][1];
        if (locators[1] != -1 && object->character_model->points_of_interest[locators[1]] != NULL) {
            return 1;
        }
    }
    return 0;
}

static void LightSabreStreakCode(GAMEOBJECT *object, int blade, int effect) {
    int joints[2];
    int streak;
    NUVEC points[3];
    NUVEC difference;
    NUVEC minimum;
    NUVEC maximum;
    NUVEC direction;
    NUVEC reflected[2];
    float distances[3];
    float length;
    float extent;
    GAMEOBJECT *nearest;
    GAMEOBJECT *target;
    int nearest_point;
    float nearest_distance;
    PART *part;
    int point;
    int i;
    u16 angle;

    if (object->player.weapon_scale < 1.0f) {
        return;
    }
    if ((object->player.character_context == CONTEXT_JUMP &&
         (object->player.action_movement_state == 2 || object->player.action_movement_state == 4)) ||
        object->player.character_context == CONTEXT_LAND_COMBO_JUMP || object->player.character_context == CONTEXT_SWIPE ||
        (object->player.character_context == CONTEXT_LAND_LUNGE && object->id != 1) ||
        object->player.character_context == CONTEXT_LAND_SLAM) {
        object->player.sabre_flags |= SABRE_STREAK;
    }
    if (object->player.character_context == CONTEXT_BIG_JUMP && object->player.context_phase == 1) {
        object->player.sabre_flags |= SABRE_STREAK;
    }
    if (object->id == 189) {
        object->player.sabre_flags &= ~(SABRE_PUSH | SABRE_STREAK);
    }
    if (!object->player.sabre_flags) {
        return;
    }
    if (!GetSabreLocators(object, joints, blade, &streak)) {
        return;
    }
    object->player.blade_colours[blade] = -1;
    points[0] = *(NUVEC *)&object->player.locator_matrices[joints[0]]._30;
    points[1] = *(NUVEC *)&object->player.locator_matrices[joints[1]]._30;
    if (object->player.sabre_flags & SABRE_STREAK) {
        BLADE *tab;
        unsigned int colour;
        if (g_unk00643a86) {
            object->player.blade_colours[blade] = 3;
        } else if (object->id == 55 && (blade == 1 || blade == 2)) {
            object->player.blade_colours[blade] = 1;
        } else {
            object->player.blade_colours[blade] = g_unk037135c0[object->id].streak_color;
        }
        tab = &BladeTab[object->player.blade_colours[blade]];
        colour = (((0xffffff00 | tab->colour[2]) << 8 | tab->colour[1]) << 8) | tab->colour[0];
        if (object->model_draw_result) {
            AddStreakPoints(points, 0.25f, colour, &object->player.sabre_streaks[streak][0], 0, object);
            if (object->reflection_enabled && object->reflection_height != 2000000.0f) {
                float plane =
                    WORLD->current_level->reflection_y != 2000000.0f ? WORLD->current_level->reflection_y : object->reflection_height;
                reflected[0].x = points[0].x;
                reflected[0].y = plane - (points[0].y - plane);
                reflected[0].z = points[0].z;
                reflected[1].x = points[1].x;
                reflected[1].y = plane - (points[1].y - plane);
                reflected[1].z = points[1].z;
                AddStreakPoints(reflected, 0.25f, colour, &object->player.sabre_streaks[streak][1], 1, object);
            }
        }
    }
    if (!(object->player.sabre_flags & (SABRE_PUSH | SABRE_STREAK | SABRE_DAMAGE))) {
        return;
    }
    if (g_unk00643a86) {
        effect = 3;
    } else if (object->id == 55) {
        effect = blade == 0 || blade == 3 ? 2 : 1;
    }
    if (object->character_data->game_character->variant == CHARVARIANT_LUKE && object->player.character_context == CONTEXT_ATTACK &&
        object->player.combo_stage == 2 && object->player.context_animation == 53 &&
        object->character_model->points_of_interest[4] != NULL) {
        joints[0] = 4;
        points[0] = *(NUVEC *)&object->player.locator_matrices[joints[0]]._30;
        NuVecAdd(&points[1], &points[0], &object->collision_position);
        NuVecScale(&points[1], &points[1], 0.5f);
    }
    length = NuVecDist(&points[0], &points[1], &difference);
    if (object->id == 59) {
        difference.x += difference.x;
        difference.y += difference.y;
        difference.z += difference.z;
        points[0].x += points[0].x - points[1].x;
        points[0].y += points[0].y - points[1].y;
        points[0].z += points[0].z - points[1].z;
    }
    points[2].x = difference.x * 0.5f + points[1].x;
    points[2].y = difference.y * 0.5f + points[1].y;
    points[2].z = difference.z * 0.5f + points[1].z;
    object->player.sabre_collision_radius = length * 0.25f;
    extent = length * 1.5f;
    minimum.x = points[2].x - extent;
    minimum.y = points[2].y - extent;
    minimum.z = points[2].z - extent;
    maximum.x = points[2].x + extent;
    maximum.y = points[2].y + extent;
    maximum.z = points[2].z + extent;
    if (object->player.sabre_flags & SABRE_DAMAGE) {
        if (object->id == 189) {
            distances[0] = object->bounds_radius + 0.05f;
            distances[1] = distances[0] + 0.1f;
            distances[2] = distances[1] + 0.1f;
        } else {
            distances[0] = NuVecXZDist(&object->collision_position, &points[0], NULL);
            distances[1] = NuVecXZDist(&object->collision_position, &points[1], NULL);
            distances[2] = NuVecXZDist(&object->collision_position, &points[2], NULL);
        }
        if (object->player.character_context == CONTEXT_SWIPE) {
            angle = object->movement_angle + 0x8000;
        } else {
            angle = object->movement_angle;
        }
        NuVecRotateY(&direction, &v001, angle);
        NuVecScale(&difference, &direction, distances[0]);
        NuVecAdd(&points[0], &object->collision_position, &difference);
        NuVecScale(&difference, &direction, distances[1]);
        NuVecAdd(&points[1], &object->collision_position, &difference);
        NuVecScale(&difference, &direction, distances[2]);
        NuVecAdd(&points[2], &object->collision_position, &difference);
        if (object->id == 55 || object->player.character_context == CONTEXT_LAND_LUNGE) {
            points[0].y = points[1].y = points[2].y =
                object->lower_position.y + (object->upper_position.y - object->lower_position.y) * 0.333f;
        }
    }
    if (object->player.sabre_flags & (SABRE_PUSH | SABRE_DAMAGE)) {
        nearest = NULL;
        nearest_distance = 1000000.0f;
        nearest_point = 0;
        target = Obj;
        for (i = 0; i < HIGHGAMEOBJECT; i++, target++) {
            if (target == object || !(target->flags_1fc_word & APIOBJECT_FLAG_IN_USE) ||
                !(target->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) || target->use_model_origin < 2 || target->dead ||
                target->player.character_context == CONTEXT_TAKEN_OVER || target->player.character_context == CONTEXT_EATEN ||
                target->player.character_context == CONTEXT_GET_IN ||
                (target->character_data->game_character->flags & CHARACTER_GAME_GHOST) || maximum.x < target->collision_min.x ||
                minimum.x > target->collision_max.x || maximum.z < target->collision_min.z || minimum.z > target->collision_max.z ||
                maximum.y < target->collision_min.y || minimum.y > target->collision_max.y) {
                continue;
            }
            for (point = 2; point >= 0; point--) {
                float distance;
                if (!SphereSphereOverlapScaleY(&target->collision_position, target->bounds_radius, target->bounds_half_height,
                                               &points[point], object->player.sabre_collision_radius,
                                               object->player.sabre_collision_radius)) {
                    continue;
                }
                if (object->player.sabre_flags & SABRE_PUSH) {
                    if (!(target->flags_1fc & 2) && !(target->character_data->game_character->flags & 0x1040)) {
                        float maximum_speed;
                        float speed;
                        NuVecSub(&difference, &target->collision_position, &object->collision_position);
                        if (difference.x == 0.0f && difference.z == 0.0f) {
                            difference.x = qrand() * (1.0f / 65535.0f) - 0.5f;
                            difference.z = qrand() * (1.0f / 65535.0f) - 0.5f;
                        }
                        NuVecNorm(&difference, &difference);
                        target->movement_direction.x =
                            target->character_data->game_character->walk_speed * difference.x + target->velocity.x;
                        target->movement_direction.z =
                            target->character_data->game_character->walk_speed * difference.z + target->velocity.z;
                        maximum_speed = target->character_data->game_character->run_speed;
                        speed = target->movement_direction.x * target->movement_direction.x +
                                target->movement_direction.z * target->movement_direction.z;
                        if (speed > maximum_speed * maximum_speed) {
                            maximum_speed /= NuFsqrt(speed);
                            target->movement_direction.x *= maximum_speed;
                            target->movement_direction.z *= maximum_speed;
                        }
                    }
                    AddGameDebrisRot(WORLD->game_debris_sys, effect, &points[point], ParticlesPerSecond(10.0f, FRAMETIME), 0, 0);
                    if (g_unk0066abd4 <= 0.0f && !object->anim_packet.blending && object->player.character_context != CONTEXT_ATTACK &&
                        object->player.character_context != CONTEXT_SWIPE && object->player.character_context != CONTEXT_LAND_LUNGE &&
                        object->player.character_context != CONTEXT_LAND_SLAM && object->player.character_context != CONTEXT_BLOCK &&
                        object->player.character_context != CONTEXT_HOLD && target->player.character_context != CONTEXT_ATTACK &&
                        target->player.character_context != CONTEXT_SWIPE && target->player.character_context != CONTEXT_LAND_LUNGE &&
                        target->player.character_context != CONTEXT_LAND_SLAM && target->player.character_context != CONTEXT_BLOCK &&
                        target->player.character_context != CONTEXT_HOLD) {
                        PlaySfx("SaberSparks", &points[point]);
                        g_unk0066abd4 = ((qrand() * (1.0f / 65535.0f)) * 0.3f) + 0.3f;
                        NewRumble(object->player.pad->bound_pad, ((qrand() * (1.0f / 65535.0f)) * 0.2f) + 0.2f);
                        NewRumble(target->player.pad->bound_pad, ((qrand() * (1.0f / 65535.0f)) * 0.2f) + 0.2f);
                    }
                }
                distance = NuVecDistSqr(&object->collision_position, &target->collision_position, NULL);
                if (distance < nearest_distance) {
                    nearest_distance = distance;
                    nearest = target;
                    nearest_point = point;
                }
            }
        }
        if (nearest != NULL && (object->player.sabre_flags & SABRE_DAMAGE)) {
            AddGameDebris(WORLD->game_debris_sys, effect, &points[nearest_point]);
            if (!CannotKill(nearest)) {
                DamageGameObject(object, nearest, 0);
                return;
            }
            NewRumble(object->player.pad->bound_pad, 0.5f);
            NewRumble(nearest->player.pad->bound_pad, 0.5f);
            return;
        }
        if ((object->player_controlled || (object->portal_flags & 0x10)) && (object->player.sabre_flags & SABRE_DAMAGE)) {
            if (!object->player_controlled && !object->model_draw_result) {
                if (object->player.force_opponent != NULL) {
                    SmashForce(object, object->player.force_opponent, NULL, -1, 1, 0);
                    AlertSurroundingCreatures(object, &points[0]);
                }
            } else if (HitForce(object, points, 3, object->player.sabre_collision_radius, &minimum, &maximum, NULL, 0, NULL)) {
                for (i = 0; i < 3; i++) {
                    AddGameDebris(WORLD->game_debris_sys, effect, &points[i]);
                }
                NewRumble(object->player.pad->bound_pad, 0.75f);
                return;
            }
        }
    }
    if (object->player.sabre_flags & (SABRE_STREAK | SABRE_DAMAGE)) {
        part = HitParts(object, points, 3, object->player.sabre_collision_radius, &minimum, &maximum, 0x8000008);
        if (part != NULL) {
            if (!(part->flags & 8)) {
                KillPart(part, 0);
            } else {
                DeflectPart(part, object, GameDeflectPartSpeed, GameDeflectPartGravity, 0, effect);
            }
            AlertSurroundingCreatures(object, &points[0]);
        }
    }
}

static void AfterAnimationSabreCode(GAMEOBJECT *object, int effect) {
    int reset_streak = 0;
    unsigned char blade_flags[2];
    unsigned char streak;
    unsigned char damage;
    int blade;

    if ((object->character_data->game_character->variant == 2 || object->id == 55 || object->id == 98) &&
        object->player.character_context == CONTEXT_JUMP && object->player.action_movement_state == 3) {
        object->player.sabre_flags |= SABRE_STREAK;
    } else if (object->id == 55 &&
               (object->player.character_context == CONTEXT_HOLD || object->player.character_context == CONTEXT_BLOCK) &&
               object->player.context_animation == 26) {
        reset_streak = 1;
        object->player.sabre_flags |= SABRE_STREAK;
    } else if (object->id == 59 &&
               (object->player.character_context == CONTEXT_HOLD || object->player.character_context == CONTEXT_BLOCK) &&
               (object->player.context_animation == 26 || object->player.context_animation == 27)) {
        object->player.sabre_flags |= SABRE_STREAK;
    }
    blade_flags[0] = object->player.sabre_flags;
    blade_flags[1] = object->player.sabre_flags;
    streak = object->player.sabre_flags & SABRE_STREAK;
    damage = object->player.sabre_flags & SABRE_DAMAGE;
    switch (object->id) {
        case 55: {
            int first = -1;
            int second = -1;
            if (damage) {
                if (object->player.character_context == CONTEXT_LAND_LUNGE) {
                    second = 0;
                    first = 2;
                } else if (object->player.character_context == CONTEXT_SWIPE) {
                    first = 3;
                    second = 2;
                } else if (object->player.character_context == CONTEXT_ATTACK) {
                    switch (object->player.context_animation) {
                        case 47:
                            second = 0;
                            break;
                        case 48:
                        case 49:
                            second = 3;
                            break;
                        case 50:
                            second = 0;
                            first = 2;
                            break;
                        case 51:
                            second = 0;
                            first = 2;
                            break;
                        case 52:
                            second = 0;
                            first = 2;
                            break;
                        case 53:
                            second = 0;
                            first = 2;
                            break;
                        case 55:
                            second = 0;
                            first = 1;
                            break;
                        case 56:
                            first = 3;
                            second = 2;
                            break;
                        case 57:
                            first = 3;
                            second = 2;
                            break;
                        case 58:
                        case 59:
                        case 60:
                        case 61:
                            second = 2;
                            break;
                    }
                }
            }
            for (blade = 0; blade < 4; blade++) {
                if (reset_streak && blade == 2) {
                    streak = 0;
                }
                object->player.sabre_flags = streak | SABRE_PUSH;
                if (damage && (blade == second || blade == first)) {
                    object->player.sabre_flags |= damage;
                }
                if (object->player.character_context == CONTEXT_SWIPE) {
                    if (blade == 2 || blade == 3) {
                        object->player.sabre_flags |= SABRE_STREAK;
                    } else {
                        object->player.sabre_flags &= ~SABRE_STREAK;
                    }
                }
                LightSabreStreakCode(object, blade, effect);
            }
            break;
        }
        case 56:
            LightSabreStreakCode(object, 0, effect);
            object->player.sabre_flags = SABRE_PUSH;
            LightSabreStreakCode(object, 1, effect);
            break;
        case 59:
            if (object->player.character_context == CONTEXT_ATTACK) {
                if (damage) {
                    if (object->player.combo_stage == 2) {
                        blade_flags[0] &= ~SABRE_DAMAGE;
                        blade_flags[1] |= SABRE_DAMAGE;
                    } else {
                        blade_flags[0] |= SABRE_DAMAGE;
                        blade_flags[1] &= ~SABRE_DAMAGE;
                    }
                }
            } else if (object->player.character_context == CONTEXT_JUMP && object->player.action_movement_state == 4) {
                blade_flags[0] |= SABRE_STREAK;
                blade_flags[1] |= SABRE_STREAK;
            }
            for (blade = 0; blade < 2; blade++) {
                object->player.sabre_flags = blade_flags[blade];
                LightSabreStreakCode(object, blade, effect);
            }
            break;
        default:
            LightSabreStreakCode(object, 0, effect);
            break;
    }
}

extern "C" void LightSabreDebris(GAMEOBJECT *object) {
    int locators[2];
    NUVEC points[3];
    int colour;
    int debris;
    int count;
    int i;
    int j;
    if (object->player.blade_index != -1) {
        colour = BladeTab[object->player.blade_index].force_colour;
    } else {
        colour = -1;
    }
    if (object->id == 55) {
        count = 4;
    } else {
        count = object->id == 56 ? 2 : 1;
    }
    for (i = 0; i < count; i++) {
        debris = colour;
        if (!ExtrasCheats[9].on && object->id == 55) {
            debris = i == 0 || i == 3 ? 2 : 1;
        } else if (debris == -1) {
            continue;
        }
        if (GetSabreLocators(object, locators, i, NULL)) {
            points[0] = *(NUVEC *)&object->player.locator_matrices[locators[0]]._30;
            points[2] = *(NUVEC *)&object->player.locator_matrices[locators[1]]._30;
            NuVecAdd(&points[1], &points[0], &points[2]);
            NuVecScale(&points[1], &points[1], 0.5f);
            for (j = 0; j < 3; j++) {
                AddGameDebris(WORLD->game_debris_sys, debris, &points[j]);
            }
        }
    }
}

extern "C" void EndForce(GAMEOBJECT *object, int unknown) {
    GIZFORCE *force;
    GIZFORCEGROUP *group;
    NUINSTANIM *animation;
    int index;
    int i;
    if (object != NULL) {
        force = object->player.gizforce_target;
        if (force != NULL) {
            if (force->config->type == 1) {
                index = force->config->group_index;
                group = &WORLD->force_groups[index];
                if (Level == 99 && (index == 15 || index == 13 || index == 11)) {
                    force = group->forces[0];
                    animation = NuSpecialGetInstAnim(&force->special);
                    if (animation->ltime == 128.0f && !animation->playing) {
                        for (i = 0; i < group->count; i++) {
                            force = group->forces[i];
                            animation = NuSpecialGetInstAnim(&force->special);
                            if (animation != NULL) {
                                animation->ltime -= FRAMETIME;
                            }
                        }
                    }
                }
                for (i = 0; i < group->count; i++) {
                    force = group->forces[i];
                    force->flags &= 0xefbc;
                    force->playback = 0.0f;
                }
            } else {
                force->flags &= 0xefbc;
                object->player.gizforce_target->playback = 0.0f;
            }
        }
        object->player.gizforce_target = NULL;
        object->player.glow_object = NULL;
        object->player.flags_e20 &= ~0x400000;
        object->player.glow_pending = NULL;
        object->player.character_context = CHARACTER_CONTEXT_NONE;
    }
    GameCam_Blend(GameCam, FORCEBLENDTIME, 0.0f, 1);
}

static void JediLightCode(GAMEOBJECT *object) {
    NUCOLOUR3 colour;
    NUVEC position;
    NUCOLOUR3 other;
    NUVEC delta;
    GAMEOBJECT *target;
    float amount;
    float blend;
    int locators[2];
    int count;
    int blade;
    int i;
    if (object->player.dynamic_light_id == -1) {
        return;
    }
    if (object->player.character_context == 28 && (object->player.flags_e20 & 0x200) && !(object->player.flags_e20 & 0x800) &&
        (target = object->player.force_target) != NULL) {
        rtlDynamicEnable(object->player.dynamic_light_id, 1);
        amount = NuVecDist(&target->collision_position, &object->collision_position, &delta) * 0.5f;
        rtlDynamicSetRadii(object->player.dynamic_light_id, amount, amount + 0.5f);
        colour.r = 0.0f;
        colour.b = colour.g = qrand() < 0x8000 ? 2.0f : 0.25f;
        rtlDynamicSetColours(object->player.dynamic_light_id, &colour, NULL);
        position.x = delta.x * 0.5f + object->collision_position.x;
        position.y = delta.y * 0.5f + object->collision_position.y;
        position.z = delta.z * 0.5f + object->collision_position.z;
        rtlDynamicSetPos(object->player.dynamic_light_id, &position);
        return;
    }
    if (object->player.weapon_scale > 0.0f && object->player.sabre_flags) {
        position = v000;
        count = 0;
        for (i = 0; i < 4; i++) {
            if (GetSabreLocators(object, locators, i, NULL)) {
                NuVecAdd(&position, &position, (NUVEC *)&object->player.locator_matrices[locators[0]]._30);
                NuVecAdd(&position, &position, (NUVEC *)&object->player.locator_matrices[locators[1]]._30);
                count += 2;
            }
        }
        if (count > 0) {
            NuVecScale(&position, &position, 1.0f / count);
            rtlDynamicEnable(object->player.dynamic_light_id, 1);
            amount = object->player.sabre_collision_radius * object->origin_scale * object->player.weapon_scale * 3.0f;
            rtlDynamicSetRadii(object->player.dynamic_light_id, amount + 0.25f, amount + 0.5f);
            amount = qrand() < 0x8000 ? 1.0f / 255.0f : 2.0f / 255.0f;
            if (ExtrasCheats[9].on) {
                blade = 3;
            } else if (object->id == 55) {
                colour.r = BladeTab[1].colour[0];
                colour.g = BladeTab[1].colour[1];
                colour.b = BladeTab[1].colour[2];
                other.r = BladeTab[2].colour[0];
                other.g = BladeTab[2].colour[1];
                other.b = BladeTab[2].colour[2];
                blend = (NU_SIN_LUT((int)((NuFmod(GameTimer.time_elapsed, 2.0f) * 0.5f) * 65536.0f)) + 1.0f) * 0.5f;
                colour.r += (other.r - colour.r) * blend;
                colour.g += (other.g - colour.g) * blend;
                colour.b += (other.b - colour.b) * blend;
                colour.r *= amount;
                colour.g *= amount;
                colour.b *= amount;
                blade = -1;
            } else {
                blade = (signed char)object->character_data->game_character->streak_color;
            }
            if (blade != -1) {
                colour.r = BladeTab[blade].colour[0] * amount;
                colour.g = BladeTab[blade].colour[1] * amount;
                colour.b = BladeTab[blade].colour[2] * amount;
            }
            rtlDynamicSetColours(object->player.dynamic_light_id, &colour, NULL);
            rtlDynamicSetColours(object->player.dynamic_light_id, &colour, NULL);
            rtlDynamicSetPos(object->player.dynamic_light_id, &position);
        }
    }
}

static void LightSabreComboCode(GAMEOBJECT *object, int pressed, int held, int jump, int interact) {
    char *name;
    float *frames;
    float *time;
    float frame;
    float blend;
    int forwards;
    int was_hit;
    int can_queue;
    int rising;
    i8 context;
    object->player.combo_ended = 0;
    context = object->player.character_context;
    if (context == CONTEXT_ATTACK) {
        object->portal_flags |= 0x100;
        if (object->player.combo_waiting) {
            if ((pressed || object->player.combo_input_latched) && object->player.combo_stage < 2) {
                switch (object->player.combo_stage) {
                    case 0:
                        SetComboOpponent(object, 1.0f, 0, 1);
                        object->player.combo_stage = 1;
                        object->player.combo_waiting = 0;
                        if (object->id != 189) {
                            if (object->id != 97) {
                                name = "SaberMove01";
                            } else {
                                name = "wpn_axe_swing";
                            }
                            PlaySfx(name, &object->collision_position);
                        }
                        if (object->id == 59 || object->id == 189) {
                            object->player.combo_branch = 2;
                        } else if (object->player.combo_in_time) {
                            object->player.combo_branch = 3;
                            NewRumble(object->player.pad->bound_pad, 0.5f);
                            if (object->id != 189) {
                                PlaySfx("ComboSaber2", &object->collision_position);
                            }
                        } else {
                            object->player.combo_branch = 2;
                            NewRumble(object->player.pad->bound_pad, 0.35f);
                        }
                        object->player.context_animation = object->player.queued_context_animation + object->player.combo_branch;
                        object->player.flags_e20 = (object->player.flags_e20 & ~0x3800000) | 0x80;
                        break;
                    case 1:
                        SetComboOpponent(object, 1.0f, 0, 1);
                        object->player.combo_stage = 2;
                        object->player.combo_waiting = 0;
                        if (object->id != 189) {
                            if (object->id != 97) {
                                name = "SaberMove01";
                            } else {
                                name = "wpn_axe_swing";
                            }
                            PlaySfx(name, &object->collision_position);
                        }
                        NewRumble(object->player.pad->bound_pad, 0.35f);
                        if (object->id == 59 || object->id == 189) {
                            object->player.combo_branch = 4;
                        } else if (object->player.combo_branch == 2) {
                            object->player.combo_branch = ((u8)object->player.flags_e20 >> 7) | 4;
                        } else if (object->player.combo_in_time) {
                            object->player.combo_branch = 7;
                            NewRumble(object->player.pad->bound_pad, 0.6f);
                            if (object->id != 189) {
                                PlaySfx("ComboSaber1", &object->collision_position);
                            }
                        } else {
                            object->player.combo_branch = 6;
                        }
                        object->player.context_animation = object->player.queued_context_animation + object->player.combo_branch;
                        object->player.flags_e20 = (object->player.flags_e20 & ~0x3800000) | 0x80;
                        break;
                }
            } else {
                forwards = object->id == 56 && object->player.context_animation == 56;
                object->player.combo_input_timer -= FRAMETIME;
                if (object->player.combo_input_timer <= 0.0f) {
                    object->player.character_context = CHARACTER_CONTEXT_NONE;
                    object->player.combo_ended = 1;
                    if (forwards) {
                        blend = BlendTimeBetweenAnims(object->character_model, object->player.context_animation, 25);
                        if (blend > 0.0f) {
                            object->player.context_duration = blend;
                            object->player.character_context = CONTEXT_COMBO_ROTATE;
                            object->player.context_animation = 25;
                            object->player.unknown_662 = object->movement_angle;
                            object->player.context_timer = 0.0f;
                            object->player.takeover_turn_direction = forwards;
                        } else if (held) {
                            StartHold(object);
                        }
                    } else if (held) {
                        StartHold(object);
                    }
                } else if (object->player.combo_stage < 2 && jump && object->character_model->action_animations[18] != NULL) {
                    SetComboOpponent(object, 1.0f, 1, 0);
                    StartComboJump(object, forwards);
                }
            }
        } else if (object->anim_packet.animation_index == object->player.context_animation && !object->anim_packet.blending &&
                   object->anim_packet.requested_animation == object->player.context_animation &&
                   (object->player.combo_stage == 2 || (object->anim_packet.flags & 1))) {
            if (object->player.combo_stage == 2) {
                was_hit = object->player.unknown_e20_25;
                frames = AnimListFrameArray(object->character_model, object->player.context_animation);
                if (!object->player.unknown_e20_25) {
                    frame = frames[0];
                    if (frame > 0.0f && object->anim_packet.current_time >= frame) {
                        FUN_0048fe90(object, object->player.combo_branch == 7 ? 3 : 1);
                    }
                }
                frame = frames[1];
                if (frame > 0.0f && object->anim_packet.current_time >= frame) {
                    object->player.unknown_e20_21 = 1;
                }
                if (object->anim_packet.flags & 1) {
                    object->player.character_context = CHARACTER_CONTEXT_NONE;
                    object->player.combo_ended = 1;
                } else {
                    blend = object->character_model->animation_configs[object->player.context_animation]->blend_out_time;
                    if (blend > 0.0f &&
                        AnimDuration(object->id, object->player.context_animation, object->anim_packet.current_time, 0.0f, 0) < blend) {
                        object->player.character_context = CHARACTER_CONTEXT_NONE;
                        object->player.combo_ended = 1;
                    }
                }
                object->player.sabre_flags |= 2;
                if (!object->player.unknown_e20_25 &&
                    ((object->player.unknown_e20_21 &&
                      (frame = AnimListFrame(object->character_model, object->player.context_animation, 0)) == 0.0f) ||
                     object->player.combo_ended)) {
                    FUN_0048fe90(object, object->player.combo_branch == 7 ? 3 : 1);
                }
                if (object->player.character_context == CHARACTER_CONTEXT_NONE && held &&
                    (object->id != 189 || object->player.combo_stage != 2)) {
                    StartHold(object);
                }
                if (object->player.unknown_e20_25 && !was_hit) {
                    NewRumble(object->player.pad->bound_pad, object->player.combo_branch == 7 ? 0.7f : 0.35f);
                }
            } else if (object->anim_packet.flags & 1) {
                object->player.combo_input_timer = 0.2f;
                object->player.combo_waiting = 1;
                FUN_0048fe60(object);
                object->player.sabre_flags |= 2;
                if (!object->player.unknown_e20_25) {
                    FUN_0048fe90(object, 1);
                }
            }
        } else {
            can_queue = 0;
            time = AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0);
            if (time != NULL) {
                if (!object->player.unknown_e20_25) {
                    frame = AnimListFrame(object->character_model, object->player.context_animation, 0);
                    if (frame > 0.0f && *time >= frame) {
                        FUN_0048fe90(object, object->player.combo_branch == 3 ? 2 : 1);
                    }
                }
                if (!object->player.unknown_e20_24) {
                    frame = AnimListFrame(object->character_model, object->player.context_animation, 1);
                    if (frame > 0.0f && *time >= frame) {
                        object->player.unknown_e20_24 = 1;
                    }
                }
                frame = AnimDuration(object->id, object->player.context_animation, *time, 0.0f, 0);
                if (frame < 0.1f) {
                    can_queue = 1;
                    object->player.unknown_e20_28 = 1;
                }
            }
            if (pressed && !object->player.combo_input_latched) {
                if (can_queue) {
                    object->player.combo_input_latched = 1;
                } else {
                    object->player.combo_in_time = 0;
                }
            }
            object->player.sabre_flags |= 3;
        }
    } else if (pressed && context != 22 && context != CONTEXT_JETPACK_UP &&
               (object->player_controlled || (context != CONTEXT_WEAPON_IN && context != CONTEXT_WEAPON_OUT)) &&
               context != CHARACTER_CONTEXT_FORCE_PUSH && context != 8) {
        if (!object->player.weapon_out) {
            if (!object->player.weapon_draw_state && object->ground_flags && object->player.pad->input_magnitude == 0.0f &&
                object->character_model->action_animations[object->character_data->game_character->variant == 11 &&
                                                                   (object->character_data->model_flags & 0x80)
                                                               ? 134
                                                               : 17] != NULL &&
                (context == CHARACTER_CONTEXT_NONE || context == CONTEXT_FALL_LAND || context == CONTEXT_LAND || context == 4 ||
                 context == 3)) {
                SlowWeaponOut(object);
            } else {
                FastWeaponOut(object, 1);
            }
            return;
        }
        rising = object->player.unknown_693 && context == CONTEXT_JUMP && object->player.context_animation != 75 &&
                 object->player.incoming_bolt == NULL && object->player.incoming_melee == NULL;
        if (!(object->player.flags_e20 & 4) && (object->player_controlled || !object->player.weapon_draw_state) &&
            (object->ground_flags || rising) &&
            (rising || context == CHARACTER_CONTEXT_NONE || context == CONTEXT_FALL_LAND || context == CONTEXT_LAND || context == 4 ||
             context == 3 || context == CONTEXT_WEAPON_IN || context == CONTEXT_WEAPON_OUT)) {
            SetWeaponOut(object);
            if ((object->player.incoming_bolt == NULL && object->player.incoming_melee == NULL && object->player.incoming_special == NULL &&
                 object->player.incoming_part == NULL) ||
                !StartBlock(object)) {
                if ((object->flags_1fc & 0x80) || (object->character_data->model_flags & 4) || (object->combat_flags & 0x80) ||
                    WORLD->level_idx == 176) {
                    SetComboOpponent(object, 1.0f, 0, 1);
                    object->player.character_context = CONTEXT_ATTACK;
                    object->player.combo_input_timer = 0.0f;
                    object->player.combo_stage = 0;
                    if (object->id == 59 || object->id == 189 || object->character_model->action_animations[55] == NULL) {
                        object->player.combo_style = 1;
                    }
                    if (!object->player.combo_style) {
                        object->player.combo_style = 1;
                        object->player.queued_context_animation = 54;
                    } else {
                        object->player.combo_style = 0;
                        object->player.queued_context_animation = 46;
                    }
                    object->player.combo_branch = 1;
                    object->player.context_animation = object->player.queued_context_animation + 1;
                    object->player.weapon_scale = 1.0f;
                    object->player.weapon_draw_state = 0;
                    object->player.flags_e20 = (object->player.flags_e20 & ~0x3b00000) | 0x80080;
                    object->velocity.y = 0.0f;
                    if (object->id != 189) {
                        if (object->id != 97) {
                            name = "SaberMove01";
                        } else {
                            name = "wpn_axe_swing";
                        }
                        PlaySfx(name, &object->collision_position);
                    }
                    if (object->character_model->action_animations[object->player.context_animation] == NULL) {
                        object->player.character_context = CHARACTER_CONTEXT_NONE;
                    }
                }
            }
        }
    } else if (((object->player.pad->runtime_flags & 4) || interact) && object->player.weapon_out && !object->player.weapon_draw_state &&
               context != CONTEXT_WEAPON_IN && context != CONTEXT_WEAPON_OUT && context != 19 && context != CHARACTER_CONTEXT_FORCE_PUSH &&
               context != 30 &&
               !(object->player.character_context == CONTEXT_JUMP &&
                 (object->player.action_movement_state == 3 || object->player.action_movement_state == 4)) &&
               context != 13 && context != 14 && context != CONTEXT_BLOCK && context != CONTEXT_HOLD && context != 8 && object->id != 59) {
        if (object->ground_flags && object->player.pad->input_magnitude == 0.0f &&
            object->character_model->action_animations
                    [object->character_data->game_character->variant == 11 && (object->character_data->model_flags & 0x80) ? 133 : 16] !=
                NULL &&
            (context == CHARACTER_CONTEXT_NONE || (CInfo[context].flags & 4))) {
            SlowWeaponIn(object);
        } else {
            FastWeaponIn(object, 1);
        }
    }
    if (object->player.weapon_scale == 1.0f && !object->player.unknown_e20_28 && object->player.character_context == CONTEXT_ATTACK &&
        object->player.combo_waiting) {
        object->player.unknown_e20_28 = 1;
    }
}

static void SwipeCode(GAMEOBJECT *object, int pressed, int held) {
    NUVEC delta;
    NUVEC *position;
    float *frame;
    float hit_frame;
    int found;
    char *name;
    if (object->player.character_context == 16) {
        frame = AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0);
        if (frame == NULL) {
            return;
        }
        if (!(object->player.flags_e20 & 0x2000000)) {
            hit_frame = AnimListFrame(object->character_model, object->player.context_animation, 0);
            if (hit_frame >= 1.0f && *frame >= hit_frame) {
                FUN_0048fe90(object, 1);
            }
        }
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            object->player.flags_e20 |= 4;
            if (object->player.context_animation == 41) {
                if (!(object->player.flags_e20 & 0x2000000)) {
                    FUN_0048fe90(object, 1);
                    object->player.character_context = 16;
                    object->player.context_timer = 0.001f;
                } else if (held) {
                    StartHold(object);
                }
            }
        }
        return;
    }
    if (!(object->player.flags_e20 & 0x80000) || object->player.weapon_draw_state != 0 || !pressed || !object->ground_flags ||
        object->character_model == NULL) {
        return;
    }
    if (object->player.character_context != CHARACTER_CONTEXT_NONE && object->player.character_context != CONTEXT_FALL_LAND &&
        object->player.character_context != CONTEXT_LAND && object->player.character_context != 4 &&
        object->player.character_context != 3) {
        return;
    }
    found = SetComboOpponent(object, 0.6f, 2, 0);
    if (found != 1 && found != 3) {
        return;
    }
    if (object->player.force_target != NULL) {
        position = &object->player.force_target->position;
    } else if (object->player.force_opponent != NULL) {
        position = &object->player.force_opponent->position;
    } else {
        return;
    }
    if (position == NULL) {
        return;
    }
    NuVecSub(&delta, position, &object->position);
    NuVecRotateY(&delta, &delta, -object->movement_facing_angle);
    if ((!(object->player.pad->input_magnitude > 0.0f) || !(MoveFabs(delta.x) > MoveFabs(delta.z))) && delta.z < 0.0f &&
        ComboOpponent_Range2 < 0.48999998f) {
        object->player.context_animation = 41;
        if (object->character_model->action_animations[41] != NULL) {
            object->player.context_timer = AnimDuration(object->id, 41, 0.0f, 0.0f, 1);
            if (object->player.context_timer > 0.0f) {
                object->player.character_context = 16;
                object->player.flags_e20 &= ~0x2000000;
                if (object->id == 97 || object->id == 189) {
                    name = "wpn_axe_swing";
                } else {
                    name = "SaberMove01";
                }
                PlaySfx(name, &object->collision_position);
                NewRumble(object->player.pad->bound_pad, 0.4f);
            }
        }
    }
}

void ForceLightning_Origin(GAMEOBJECT *object, NUVEC *origin, NUVEC *second) {
    int locator;
    *origin = object->collision_position;
    if (second != NULL) {
        second->y = 1000000000.0f;
    }
    if (object->origin_joint_ready) {
        locator = object->character_data->game_character->hand_locators[0];
        if (locator != -1 && object->character_model->points_of_interest[locator] != NULL) {
            *origin = *(NUVEC *)&object->player.locator_matrices[locator]._30;
            if (second != NULL && (object->player.weapon_scale == 0.0f || object->player.weapon_draw_state == 2)) {
                locator = object->character_data->game_character->hand_locators[1];
                if (locator != -1 && object->character_model->points_of_interest[locator] != NULL) {
                    *second = *(NUVEC *)&object->player.locator_matrices[locator]._30;
                }
            }
        }
    }
}

void PartImpact_ThermalDetonator(PART *part) {
    int stuck = 0;
    int surface;
    float water;
    if (part->hit_tertype != -1 && part->hit_tertype >= 0 && part->hit_tertype < 32 && (TerSurface[part->hit_tertype].flags & 0x1000)) {
        stuck = 2;
    } else {
        GameShadow(NULL, (NUVEC *)&part->mtx._30, 5.0f, -1);
        surface = ShadowInfo();
        if (surface >= 0 && surface < 32) {
            if (TerSurface[surface].flags & 0x1000) {
                stuck = 2;
            } else if ((water = EShadY) != 2000000.0f) {
                surface = EShadowInfo();
                if ((surface == 1 || surface == 9) && part->mtx._31 < water) {
                    stuck = 1;
                }
            }
        }
    }
    if (stuck != 0) {
        if (stuck == 2) {
            PlaySfx("imp_thermalDet_attach", (NUVEC *)&part->mtx._30);
        } else {
            PlaySfx("FS_WaterJump", (NUVEC *)&part->mtx._30);
        }
        part->stopped = 1;
        if (part->StopFn != NULL) {
            part->StopFn(part);
        }
    }
    if (stuck != 2) {
        PartImpact_Brick(part);
    }
}

void PartUpdate_ThermalDetonator(PART *part) {
    if (!part->misc1 && part->stopped && part->lifeleft > 0.0f && part->lifeleft < 1.0f) {
        PlaySfx("ThermalDet_Beep", (NUVEC *)&part->mtx._30);
        part->misc1 = 1;
    }
}

extern "C" void ThermalDetonate(NUVEC *position) {
    AddGameDebris(WORLD->game_debris_sys, 70, position);
    AddGameDebris(WORLD->game_debris_sys, 71, position);
    AddGameDebris(WORLD->game_debris_sys, 72, position);
    AddPartDebris(WORLD->part_debris_sys, 2, position);
    GameCam_NewShake(GameCam, 1.0f, 1.0f, 1.0f);
    NewRumbleAllPlayers(1.0f, 0.1f, 0);
    PlaySfx("exp_thermalDet", position);
    AddExplosion(position, 0.75f, 0.5f, 0, -1, 0x67);
}

void PartKill_ThermalDetonator(PART *part, int reason) {
    ThermalDetonate((NUVEC *)&part->mtx._30);
}

extern "C" int GetThrowLocator(GAMEOBJECT *object) {
    if (object->id == 2) {
        if (object->player.jump_variant_state != 1 && !object->player.weapon_out && object->player.weapon_draw_state != 1) {
            return 0;
        }
        return 1;
    }
    return object->character_data->game_character->throw_locator;
}

static void ThermalDetonator_Throw(GAMEOBJECT *object) {
    ADDPART params = Default_ADDPART;
    NUMTX matrix;
    NUVEC movement;
    NUVEC velocity;
    NUVEC origin;
    NUVEC centre;
    int blocked;
    int locator;
    u16 angle;
    PART *part;

    if (!WORLD->level_objects[523].active) {
        return;
    }
    if ((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && WORLD->area_index == 18 && !FreePlay &&
        object->helmet == HELMET_BOUNTY_HUNTER) {
        Done_AnyBHHatThrow = 1;
    }
    blocked = 0;
    locator = GetThrowLocator(object);
    if (locator != -1 && object->character_model->points_of_interest[locator] != NULL) {
        matrix = object->player.locator_matrices[locator];
        NuVecNorm((NUVEC *)&matrix._00, (NUVEC *)&matrix._00);
        NuVecNorm((NUVEC *)&matrix._10, (NUVEC *)&matrix._10);
        NuVecNorm((NUVEC *)&matrix._20, (NUVEC *)&matrix._20);
        origin.x = object->collision_position.x;
        origin.y = ((object->collision_max.y - object->collision_min.y) * 0.75f) + object->collision_min.y;
        origin.z = object->collision_position.z;
        NuVecSub(&movement, (NUVEC *)&matrix._30, &origin);
        if (NewRayCast(&origin, &movement, 0.0f, 0)) {
            blocked = 1;
        }
    } else {
        NuMtxSetTranslation(&matrix, &object->collision_position);
    }
    velocity.x = (NU_SIN_LUT(object->movement_facing_angle) * 2.0f) + object->velocity.x;
    velocity.y = 2.0f;
    velocity.z = (NU_COS_LUT(object->movement_facing_angle) * 2.0f) + object->velocity.z;
    if (blocked) {
        angle = NuAtan2D(object->collision_position.x - matrix._30, object->collision_position.z - matrix._32);
        velocity.x = NU_SIN_LUT(angle) * 2.0f;
        velocity.z = NU_COS_LUT(angle) * 2.0f;
        matrix._30 = object->collision_position.x;
        matrix._32 = object->collision_position.z;
    }
    params.mtx = &matrix;
    params.mom = &velocity;
    NuSpecialGetRadius(&WORLD->level_objects[523].special, &centre, &params.radius);
    params.collide_radius = params.radius;
    params.gravity = -5.0f;
    params.hspecial = &WORLD->level_objects[523].special;
    params.flags = 0x8000292;
    params.owner = object;
    params.owner_flags = ObjHitObj_Flags(object);
    params.StopFn = PartStop_Flickerer;
    params.DrawFn = PartDraw_Flickerer;
    params.ImpactFn = PartImpact_ThermalDetonator;
    params.KillFn = PartKill_ThermalDetonator;
    params.CollideFn = PartCollide_3D;
    params.frametime = FRAMETIME;
    params.lifeleft = 10.0f;
    part = AddPart(&params);
    if (part != NULL) {
        part->id = 0;
        part->UpdateFn = PartUpdate_ThermalDetonator;
    }
    PlaySfx("ThrowDet", &object->collision_position);
    NewBuzzFrames(object->player.pad->bound_pad, 2);
}

static void ThermalDetonatorCode(GAMEOBJECT *object, int pressed) {
    PART *part;
    float *time;
    float frame;
    if (object->player.character_context == CONTEXT_THROW_DETONATOR) {
        time = NULL;
        if (object->character_model->action_animations[object->player.context_animation] != NULL) {
            time = AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0);
            if (time == NULL) {
                return;
            }
        }
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            if (!object->player.unknown_e20_25) {
                object->player.unknown_e20_17 = 1;
            }
        } else if (!object->player.unknown_e20_25) {
            if (object->character_model->action_animations[object->player.context_animation] != NULL) {
                frame = AnimListFrame(object->character_model, object->player.context_animation, 2);
                if (time != NULL && *time > 0.0f && *time >= frame) {
                    object->player.unknown_e20_17 = 1;
                }
            } else if (object->player.context_timer < 0.5f) {
                object->player.unknown_e20_17 = 1;
            }
        }
        if (object->player.unknown_e20_17) {
            object->player.unknown_e20_25 = 1;
        }
    } else if (WORLD->level_objects[523].active && object->player_controlled && pressed &&
               (object->ground_flags || object->player.jump_variant_state == 1) &&
               (object->player.character_context == CHARACTER_CONTEXT_NONE || object->player.character_context == CONTEXT_WEAPON_IN ||
                object->player.character_context == CONTEXT_WEAPON_OUT || (CInfo[object->player.character_context].flags & 4)) &&
               (object->id != 180 || object->helmet == 6)) {
        part = FindPart(NULL, 0, object);
        if (part != NULL) {
            if (!part->stopped || part->lifeleft > 1.0f) {
                KillPart(part, 0);
            }
            return;
        }
        object->player.character_context = CONTEXT_THROW_DETONATOR;
        if (object->player.jump_variant_state == 1) {
            object->player.context_animation = 113;
        } else if (object->player.weapon_out) {
            object->player.context_animation = 112;
        } else {
            object->player.context_animation = 103;
        }
        if (object->character_model->action_animations[object->player.context_animation] == NULL) {
            object->player.context_animation = 103;
        }
        if (AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 1)) {
            ResetAnimPacket(&object->anim_packet, -1);
        }
        object->player.unknown_e20_25 = 0;
        if (object->character_model->action_animations[object->player.context_animation] != NULL) {
            object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
        } else {
            object->player.context_timer = 1.0f;
        }
    }
}

extern "C" void ResetForceBack(void) {
    ForceBackObj = NULL;
    ForceBackPos = NULL;
}

extern "C" void SetForceBack(GAMEOBJECT *object, NUVEC *position, float radius, int type) {
    ForceBackObj = object;
    ForceBackPos = object != NULL ? &object->collision_position : position;
    ForceBackType = type;
    ForceBackRadius = radius * radius;
    ForceBackRadius2 = radius;
}

static void ForcedBackCode(GAMEOBJECT *object) {
    float distance;
    GAMEOBJECT *other;
    int flat;
    if (WORLD->level_idx == 22) {
        flat = 1;
    } else {
        flat = 0;
    }
    if (ForceBackPos != NULL && !(object->flags_ef0 & APIOBJECT_CANNOT_BE_FORCED_BACK)) {
        if (flat) {
            distance = NuVecXZDistSqr(&object->collision_position, ForceBackPos, NULL);
        } else {
            distance = NuVecDistSqr(&object->collision_position, ForceBackPos, NULL);
        }
    } else {
        distance = 1000000.0f;
    }
    if (object->player.character_context == CHARACTER_CONTEXT_FORCED_BACK) {
        if (MosEisleyC_PastBarrier(object)) {
            object->position.z = 5.85f;
        }
        if (object->player.context_timer > 0.0f) {
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer < 0.0f) {
                object->player.context_timer = 0.0f;
            }
        }
        if ((ForceBackPos == NULL || distance > (ForceBackRadius2 + 0.2f) * (ForceBackRadius2 + 0.2f)) &&
            object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            object->player.ground_contact_grace_timer = 0.0f;
            object->flags_ef0 &= ~0x400000;
            object->player.tag_flags |= 2;
        }
        if (ForceBackType == 2) {
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[108].effect, &object->collision_position, 50, FRAMETIME, 0, 0,
                                              0);
        }
        NewRumble(object->player.pad->bound_pad, (qrand() * (1.0f / 65535.0f)) * 0.6f);
        return;
    }
    if (ForceBackPos != NULL && object != ForceBackObj && (ForceBackType != 2 || (object->character_data->model_flags & 0x10)) &&
        !MosEisleyC_PastBarrier(object) && (ForceBackType != 3 || ForceBackObj == NULL || ForceBackObj->player.force_target == object) &&
        distance < (ForceBackRadius2 - 0.2f) * (ForceBackRadius2 - 0.2f)) {
        ClearPlayerContext(object, 1);
        ResetPlayerContexts(&object->player);
        object->player.character_context = CHARACTER_CONTEXT_FORCED_BACK;
        object->player.context_animation = 5;
        object->player.context_timer = 0.5f;
        PlaySfx("JForcePush", &object->collision_position);
        if (WORLD->level_idx == 3 && ForceBackObj != NULL) {
            other = ForceBackObj;
            other->player.pad->runtime_flags |= 0x10;
            other->player.force_action_target = (unsigned int)object;
            other->player.character_context = CHARACTER_CONTEXT_NONE;
            other->player.flags_e20 = (other->player.flags_e20 & ~0x400000) | 0x800;
        }
    }
}

extern "C" void ResetForceGlow(PLAYERPACKET *player) {
    player->glow_alpha = 0.0f;
    player->glow_target = 0.0f;
    player->glow_hold = 0.0f;
    player->glow_object = NULL;
    player->glow_pending = NULL;
    player->glow_recovery = 0.2f;
}

extern "C" void DrawForceGlowSprite(NUVEC *position, float radius, int model, float alpha) {
    NUVEC direction;
    NUVEC scale;
    NUVEC centre;
    NUMTX matrix;
    float distance;
    float offset;
    if (model != -1 && WORLD->level_objects[model].active) {
        NuVecSub(&direction, position, (NUVEC *)&pNuCam->mtx._30);
        distance = offset = NuFsqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
        NuVecNorm(&direction, &direction);
        if (radius < offset - 0.2f) {
            offset = radius;
        } else if (offset < 0.2f) {
            offset = 0.0f;
        } else {
            offset = offset - 0.2f;
        }
        NuVecScale(&direction, &direction, offset);
        NuVecSub(&centre, position, &direction);
        if (offset == 0.0f) {
            scale.x = scale.y = scale.z = radius;
        } else {
            scale.x = scale.y = scale.z = (distance - offset) / distance * radius;
        }
        NuMtxSetScale(&matrix, &scale);
        VuMtxRotateZ(&matrix, (int)-(65536.0f * (NuFmod(GameTimer.time_elapsed, 20.0f) / 20.0f)));
        NuMtxMulR(&matrix, &matrix, &GameCam->render_mtx);
        NuMtxTranslate(&matrix, &centre);
        NuSpecialDrawAtAlpha(&WORLD->level_objects[model].special, &matrix, alpha);
        model++;
        if (WORLD->level_objects[model].active) {
            NuMtxSetScale(&matrix, &scale);
            VuMtxRotateZ(&matrix, (int)(65536.0f * (NuFmod(GameTimer.time_elapsed, 16.777f) / 16.777f)));
            NuMtxMulR(&matrix, &matrix, &GameCam->render_mtx);
            NuMtxTranslate(&matrix, &centre);
            NuSpecialDrawAtAlpha(&WORLD->level_objects[model].special, &matrix, alpha);
        }
    }
}

extern "C" void ForceGlowCentreAndRadius(void *glow, GAMEOBJECT *object, NUVEC *centre, float *radius) {
    NUVEC minimum;
    NUVEC maximum;
    NUVEC group_minimum;
    NUVEC group_maximum;
    NUVEC group_centre;
    NUVEC middle;
    NUVEC4 position;
    GIZFORCE *force;
    GIZFORCE *member;
    NUMTX *matrix;
    NUMTX *member_matrix;
    NUVEC *origin;

    float x;
    float y;
    float z;
    float size;
    float swap;
    int kind;
    int count;
    int i;
    int absolute = 0;
    if ((object == NULL && glow == NULL) || centre == NULL || radius == NULL) {
        return;
    }
    if (object != NULL) {
        kind = object->player.glow_kind;
        glow = object->player.glow_object;
        object->player.glow_radius = 0.0f;
    } else {
        kind = 0;
    }
    force = NULL;
    switch (kind) {
        default:
            force = (GIZFORCE *)glow;
            matrix = NuSpecialGetDrawMtx(&force->special);
            NuSpecialGetBounds(&force->special, &minimum, &maximum);
            origin = (NUVEC *)&matrix->_30;
            break;
        case 2:
            NuVecSub(&minimum, &((PART *)glow)->min, (NUVEC *)&((PART *)glow)->mtx._30);
            NuVecSub(&maximum, &((PART *)glow)->max, (NUVEC *)&((PART *)glow)->mtx._30);
            origin = (NUVEC *)&((PART *)glow)->mtx._30;
            matrix = NULL;
            break;

        case 1:
            NuVecSub(&minimum, &((GAMEOBJECT *)glow)->collision_min, &((GAMEOBJECT *)glow)->collision_position);
            NuVecSub(&maximum, &((GAMEOBJECT *)glow)->collision_max, &((GAMEOBJECT *)glow)->collision_position);
            origin = &((GAMEOBJECT *)glow)->collision_position;
            matrix = NULL;
            break;
    }
    if (force != NULL && force->config->type == 1) {
        group_centre.x = 0.0f;
        group_centre.y = 0.0f;
        group_centre.z = 0.0f;

        group_minimum.x = 10000.0f;
        group_minimum.y = 10000.0f;
        group_minimum.z = 10000.0f;
        group_maximum.x = -10000.0f;
        group_maximum.y = -10000.0f;
        group_maximum.z = -10000.0f;
        count = WORLD->force_groups[force->config->group_index].count;
        for (i = 0; i < count; i++) {
            member = WORLD->force_groups[force->config->group_index].forces[i];
            if ((member->config->flags & 9) && !(member->config->flags & 0x800)) {
                float member_radius;
                member_matrix = NuSpecialGetDrawMtx(&member->special);
                NuSpecialGetRadius(&member->special, (NUVEC *)&position, &member_radius);
                member_radius *= 0.75f;
                position.w = 1.0f;
                NuVec4MtxTransformH(&position, &position, member_matrix);
                minimum.x = position.x - member_radius;
                if (minimum.x < group_minimum.x) {
                    group_minimum.x = minimum.x;
                }
                maximum.x = position.x + member_radius;
                if (maximum.x > group_maximum.x) {
                    group_maximum.x = maximum.x;
                }
                minimum.y = position.y - member_radius;
                if (minimum.y < group_minimum.y) {
                    group_minimum.y = minimum.y;
                }
                maximum.y = position.y + member_radius;
                if (maximum.y > group_maximum.y) {
                    group_maximum.y = maximum.y;
                }
                minimum.z = position.z - member_radius;
                if (minimum.z < group_minimum.z) {
                    group_minimum.z = minimum.z;
                }
                maximum.z = position.z + member_radius;
                if (maximum.z > group_maximum.z) {
                    group_maximum.z = maximum.z;
                }
                if (member->config->flags & 0x200) {
                    absolute = 1;
                }
            }
        }
        if (absolute == 1) {
            origin = &group_centre;
            group_centre.x = (group_maximum.x + group_minimum.x) * 0.5f;
            group_centre.y = (group_maximum.y + group_minimum.y) * 0.5f;
            group_centre.z = (group_maximum.z + group_minimum.z) * 0.5f;
            minimum.x = group_minimum.x - group_centre.x;
            minimum.y = group_minimum.y - group_centre.y;
            minimum.z = group_minimum.z - group_centre.z;
            maximum.x = group_maximum.x - group_centre.x;
            maximum.y = group_maximum.y - group_centre.y;
            maximum.z = group_maximum.z - group_centre.z;
        }
    }
    x = maximum.x - minimum.x;
    y = maximum.y - minimum.y;
    z = maximum.z - minimum.z;
    middle.x = x * 0.5f + minimum.x;
    middle.y = y * 0.5f + minimum.y;
    middle.z = z * 0.5f + minimum.z;
    if (matrix != NULL && !absolute) {
        NuVecMtxRotate(&middle, &middle, matrix);
    }
    NuVecAdd(&middle, &middle, origin);
    *centre = middle;
    if (x > y) {
        swap = x;
        x = y;
        y = swap;
    }
    if (y > z) {
        swap = y;
        y = z;
        z = swap;
    }
    if (x > y) {
        swap = x;
        x = y;
        y = swap;
    }
    if (y * 3.0f < z) {
        size = (y + z + x) * (1.0f / 3.0f);
    } else {
        size = z;
    }
    size *= FORCEGLOWSPRITESCALE;
    if (size > 1.0f) {
        size = 1.0f;
    }
    if (object != NULL && dagobah_training && object->player.takeover_source == NULL && !FreePlay) {
        size *= 0.5f;
    }
    *radius = size;
}

static void ForceGlowCode(GAMEOBJECT *object, int model) {
    NUVEC centre;
    float radius;
    float wanted;
    float previous;
    if (object->dead != 0 || Fade != -0.1f) {
        object->player.glow_alpha = 0.0f;
        object->player.glow_target = 0.0f;
        object->player.glow_hold = 0.0f;
        object->player.glow_object = NULL;
        object->player.glow_pending = NULL;
        object->player.glow_recovery = 0.2f;
        return;
    }
    if (object->player.glow_recovery > 0.0f) {
        object->player.glow_recovery -= FRAMETIME;
        return;
    }
    if (object->player.glow_alpha == 0.0f) {
        object->player.glow_object = object->player.glow_pending;
        object->player.glow_kind = object->player.glow_pending_kind;
    }
    if (object->player.glow_object != NULL && object->player.glow_object == object->player.glow_pending) {
        if (object->player_controlled || object->player.glow_kind != 0 || object->player.character_context == 8 ||
            AnimPlaying(&object->anim_packet, 11, 1, 1) != NULL || AnimPlaying(&object->anim_packet, 39, 1, 1) != NULL) {
            wanted = FORCEGLOWTIME;
        } else {
            wanted = 0.0f;
        }
    } else if (object->player.glow_alpha == FORCEGLOWTIME && object->player.glow_hold > 0.0f) {
        object->player.glow_hold -= FRAMETIME;
        wanted = FORCEGLOWTIME;
    } else {
        wanted = 0.0f;
    }
    if (object->player.glow_alpha == object->player.glow_target) {
        object->player.glow_target = wanted;
    } else {
        previous = object->player.glow_alpha;
        if (object->player.glow_target < object->player.glow_alpha) {
            object->player.glow_alpha -= FRAMETIME * 0.5f;
            if (object->player.glow_alpha < 0.0f) {
                object->player.glow_alpha = 0.0f;
            }
        } else {
            object->player.glow_alpha += FRAMETIME;
            if (object->player.glow_alpha > object->player.glow_target) {
                object->player.glow_alpha = object->player.glow_target;
            }
        }
        if (object->player.glow_alpha == FORCEGLOWTIME && previous != FORCEGLOWTIME) {
            object->player.glow_hold = FORCEGLOWHOLD;
        }
    }
    if (object->player.glow_alpha > 0.0f && object->player.glow_object == NULL) {
        ResetForceGlow(&object->player);
    }
    if (!(object->player.glow_alpha > 0.0f)) {
        return;
    }
    ForceGlowCentreAndRadius(NULL, object, &centre, &radius);
    object->player.glow_radius = radius;
    object->player.glow_model = model;
    object->player.glow_position = centre;
}

static void BuildItCode(GAMEOBJECT *object, int pressed, int held) {
    GIZBUILDIT *buildit;
    if (object->character_data->model_flags & 0x2010) {
        return;
    }
    if (object->player.character_context == 46) {
        AlertSurroundingCreatures(object, &object->collision_position);
        BuildIt_SetHeadTarget(object->player.buildit, object);
        if (object->character_model->action_animations[object->player.context_animation] != NULL &&
            !AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0)) {
            return;
        }
        if (!object->player.buildit->complete && held && object->player.context_timer < 0.2f) {
            object->player.context_timer = 0.2f;
        } else {
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer <= 0.0f) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
            }
        }
        if (object->player.character_context != CHARACTER_CONTEXT_NONE) {
            object->player.buildit->being_built = 1;
            object->player.buildit->reacting = 1;
        }
    } else if (!AnimPlaying(&object->anim_packet, 97, 1, 1) && object->ground_flags &&
               (object->player.character_context == CHARACTER_CONTEXT_NONE || object->player.character_context == CONTEXT_WEAPON_IN ||
                object->player.character_context == CONTEXT_WEAPON_OUT || (CInfo[object->player.character_context].flags & 4))) {
        buildit = BuildIt_FindNearest(WORLD, object, 1);
        if (buildit != NULL && object->player_controlled) {
            if (object->ground_flags && (buildit->flags & 4)) {
                BuildItPushAwayFromStart(object, buildit);
            }
            BuildIt_SetHeadTarget(buildit, object);
            buildit->reacting = 1;
            if (pressed && LevBuildIt_CanStart(WORLD, buildit)) {
                object->player.character_context = 46;
                object->player.context_animation = 97;
                object->player.context_timer = 0.4f;
                object->player.buildit = buildit;
                object->player.flags_e20 &= ~0x10000;
                object->player.buildit_speed = 0;
                BuildIt_SetStepTime(buildit, object);
                GameCam_Blend(GameCam, FORCEBLENDTIME, 0.0f, 1);
            }
        }
        if (object->player_controlled && object->ground_flags) {
            BuildItPushAwayFromEnd(object);
        }
    }
}

static void MoveAnim_Manage(GAMEOBJECT *object, float speed, int tiptoe, int weapon) {
    if (tiptoe &&
        speed <= (object->character_data->game_character->tiptoe_speed + object->character_data->game_character->walk_speed) * 0.5f) {
        if (weapon && (object->player.weapon_scale == 1.0f || object->player.weapon_draw_state == 1) &&
            object->character_model->action_animations[65] != NULL) {
            object->anim_packet.requested_animation = 65;
        } else {
            object->anim_packet.requested_animation = 4;
        }
    } else if (speed <= (object->character_data->game_character->walk_speed + object->character_data->game_character->run_speed) * 0.5f) {
        if (weapon && (object->player.weapon_scale == 1.0f || object->player.weapon_draw_state == 1) &&
            object->character_model->action_animations[66] != NULL) {
            object->anim_packet.requested_animation = 66;
        } else if (object->character_model->action_animations[82] != NULL && (object->flags_ef0 & 0x800)) {
            object->anim_packet.requested_animation = 82;
        } else {
            object->anim_packet.requested_animation = 0;
        }
    } else {
        if (weapon && (object->player.weapon_scale == 1.0f || object->player.weapon_draw_state == 1) &&
            object->character_model->action_animations[23] != NULL) {
            object->anim_packet.requested_animation = 23;
        } else {
            object->anim_packet.requested_animation = 3;
        }
    }
}

extern "C" PART *TargetPart(GAMEOBJECT *object, NUVEC *origin, NUVEC *direction, float range, float range_squared, int directed, int bolt) {
    NUVEC forward;
    NUVEC delta;
    NUVEC minimum;
    NUVEC maximum;
    BOLTTYPE *type;
    PART *part;
    PART *best;
    PART *current;
    float nearest;
    float distance;
    float dot;
    u16 angle;
    int i;
    current = NULL;
    forward = *direction;
    type = GetBoltTypeByID(bolt, WORLD);
    part = Part;
    best = NULL;
    nearest = range_squared;
    minimum.x = origin->x - range;
    minimum.z = origin->z - range;
    maximum.x = origin->x + range;
    maximum.z = origin->z + range;
    if (directed) {
        forward = *direction;
        if (type->flags & 0x10000) {
            forward.y = 0.0f;
            NuVecNorm(&forward, &forward);
        }
    }
    for (i = 0; i < MAXPARTS; i++, part++) {
        if (part->active && ((part->flags & 0x8000000) || (part->flags & 10) == 10) && !(part->mtx._30 < minimum.x) &&
            !(part->mtx._30 > maximum.x) && !(part->mtx._32 < minimum.z) && !(part->mtx._32 > maximum.z)) {
            distance = NuVecDistSqr((NUVEC *)&part->mtx._30, origin, &delta);
            if (distance < range_squared) {
                if (!directed) {
                    NuVecRotateY(&forward, &v001, NuAtan2D(part->mtx._30 - origin->x, part->mtx._32 - origin->z));
                }
                if (type->flags & 0x10000) {
                    delta.y = 0.0f;
                }
                NuVecNorm(&delta, &delta);
                dot = NuVecDot(&delta, &forward);
                if (distance < TargetDist_Near2 && directed) {
                    angle = TargetDeg_Near;
                } else if (distance < TargetDist_Mid2) {
                    angle = TargetDeg_Mid;
                } else {
                    angle = TargetDeg_Far;
                }
                if (dot > NU_COS_LUT(angle) && distance < nearest) {
                    if (part == (PART *)object->player.collision_target) {
                        current = part;
                    } else {
                        best = part;
                        nearest = distance;
                    }
                }
            }
        }
    }
    if (best == NULL && current != NULL) {
        best = current;
    }
    return best;
}

void BobaRocket_Move(PART *part, float elapsed) {
    static float freefall_range = 1.0f;
    NUVEC delta;
    NUVEC next;
    NUVEC scale;
    GAMEOBJECT *target = (GAMEOBJECT *)part->target;
    float distance;
    int yaw;
    int pitch;
    int count;
    if (part->use_target_pos) {
        NuVecSub(&delta, &part->target_pos, (NUVEC *)&part->mtx._30);
        yaw = NuAtan2D(delta.x, delta.z);
        NuVecRotateY(&delta, &delta, -yaw);
        pitch = -NuAtan2D(delta.y, delta.z);
        part->xrot = SeekRot(part->xrot, pitch, 8.0f);
        part->yrot = SeekRot(part->yrot, yaw, 8.0f);
        part->rotate_speed[0] = (int)SeekValF((float)part->rotate_speed[0], 0.0f, 1.0f);
    } else {
        if (target != NULL) {
            NuVecSub(&delta, &target->collision_position, (NUVEC *)&part->mtx._30);
            distance = delta.z * delta.z;
            distance += delta.x * delta.x;
            yaw = NuAtan2D(delta.x, delta.z);
            NuVecRotateY(&delta, &delta, -yaw);
            delta.y = target->collision_position.y + 0.5f - part->mtx._31;
            pitch = -NuAtan2D(delta.y, delta.z);
            part->xrot = SeekRot(part->xrot, pitch, 1.0f);
            part->yrot = SeekRot(part->yrot, yaw, 4.0f);
            float limit = freefall_range * freefall_range;
            if (distance < limit) {
                part->use_target_pos = 1;
                NuVecSub(&delta, &target->collision_position, (NUVEC *)&part->mtx._30);
                NuVecScale(&delta, &delta, 5.0f);
                NuVecAdd(&part->target_pos, (NUVEC *)&part->mtx._30, &delta);
                part->target = NULL;
                distance += delta.y * delta.y;
                distance = NuFsqrt(distance);
                part->lifeleft = distance / rocket_speed;
            }
        }
        part->rotate_speed[0] = 60000;
    }
    part->zrot += (int)(part->rotate_speed[0] * FRAMETIME);
    part->mom.x = 0.0f;
    part->mom.y = 0.0f;
    part->mom.z = rocket_speed;
    NuVecRotateX(&part->mom, &part->mom, part->xrot);
    NuVecRotateY(&part->mom, &part->mom, part->yrot);
    next.x = part->mom.x * elapsed + part->mtx._30;
    next.y = part->gravity * elapsed;
    next.y = part->mom.y * elapsed + next.y + part->mtx._31;
    next.z = part->mom.z * elapsed + part->mtx._32;
    NuMtxSetRotationX(&part->mtx, NuAngAdd(part->xrot, 0x4000));
    NuMtxRotateY(&part->mtx, part->yrot);
    NuMtxPreRotateY(&part->mtx, part->zrot);
    NuMtxTranslate(&part->mtx, &next);
    if (part->life < 0.2f) {
        scale.x = scale.y = scale.z = part->life / 0.2f;
        NuMtxPreScale(&part->mtx, &scale);
    }
    if (part->use_target_pos) {
        count = ParticlesPerFrame(1.0f, FRAMETIME);
        delta.x = -part->mom.x;
        delta.y = -part->mom.y;
        delta.z = -part->mom.z;
        AddGameDebrisMom(WORLD->game_debris_sys, 10, &next, count, &delta);
    }
}

void BobaRocket_Deflect(PART *part) {
    part->flags = (part->flags & ~0x4000) | PART_FLAG_ROTATE_RANDOMLY;
    NewPartRotation(part);
}

static void FUN_00497d70(GAMEOBJECT *object, int pressed) {
    float *frame;
    float fire;
    int locator;
    if (object->player.character_context == 21) {
        frame = AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0);
        if (frame != NULL) {
            if (!(object->player.flags_e20 & 0x4000000)) {
                fire = AnimListFrame(object->character_model, object->player.context_animation, 0);
                if (fire >= 1.0f && fire <= *frame) {
                    object->player.flags_e20 |= 0x4000020;
                    PlaySfx("JgRocket", &object->collision_position);
                }
            }
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer <= 0.0f) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
            }
        }
    } else if (pressed && object->player.character_context == CHARACTER_CONTEXT_NONE &&
               (locator = object->character_data->game_character->rocket_locator) != -1 &&
               object->character_model->points_of_interest[locator] != NULL &&
               (object->player_index == -1 || (object->player_controlled && g_unk00643b62))) {
        if (pressed == 16 && object->player.hud_icon_timer == 2.0f) {
            object->player.hud_icon_timer = 0.0f;
            FindGameMsgsWithID(6, 1);
        }
        object->player.context_animation = object->ground_flags ? 2 : 79;
        object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
        object->player.flags_e20 &= ~0x4000000;
        if (object->player.context_timer > 0.0f) {
            object->player.character_context = 21;
        }
    }
}

extern "C" u16 GetShootDirection(GAMEOBJECT *object) {
    NUVEC direction;
    u16 angle;
    if (object->character_data->game_character->weapon_shoot_joints[0] != -1 &&
        ((object->id == 42 && !(object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) || object->id == 13 || object->id == 160 ||
         object->id == 225)) {
        direction.x = direction.y = 0.0f;
        direction.z = object->id == 42 ? 1.0f : -1.0f;
        NuVecMtxRotate(&direction, &direction,
                       &object->player.locator_matrices[object->character_data->game_character->weapon_shoot_joints[0]]);
        return NuAtan2D(direction.x, direction.z);
    }
    if ((object->character_data->model_flags & 0x2000) || (object->character_data->game_character->flags & CHARACTER_GAME_DONT_MOVE)) {
        angle = object->facing_angle;
        if (object->player.character_context == CONTEXT_TURN &&
            1.0f - object->player.context_timer / object->player.context_duration >= 0.25f) {
            angle += 0x8000;
        }
        return angle;
    }
    return object->movement_facing_angle;
}

extern "C" float TargetPosYAdjust(GAMEOBJECT *object) {
    float height = object->collision_half_height;
    return qrand() * ((height + height) * (1.0f / 65535.0f)) - height;
}

extern "C" int SetObjTarget(GAMEOBJECT *object, GAMEOBJECT *target) {
    object->player.attack_target_position = target->collision_position;
    if (!(object->character_data->model_flags & 0x2000) && (object->flags_1f8 & APIOBJECT_SIDE_BADDIE)) {
        object->player.attack_target_position.y += TargetPosYAdjust(target);
    }
    object->player.attack_target_velocity = v000;
    object->player.flags_e20 |= 0x2000;
    object->player.collision_target = VehicleArea ? NULL : target;
    return 1;
}

extern "C" int SetForceTarget(GAMEOBJECT *object, GIZFORCE *target) {
    object->player.attack_target_position = target->position;
    object->player.attack_target_velocity = v000;
    object->player.flags_e20 |= 0x2000;
    object->player.collision_target = VehicleArea ? NULL : (GAMEOBJECT *)target;
    return 1;
}

extern "C" int SetPartTarget(GAMEOBJECT *object, PART *target) {
    object->player.attack_target_position = *(NUVEC *)&target->mtx._30;
    object->player.attack_target_velocity = target->mom;
    object->player.flags_e20 |= 0x2000;
    object->player.collision_target = VehicleArea ? NULL : (GAMEOBJECT *)target;
    return 1;
}

extern "C" int SetSpinnerTarget(GAMEOBJECT *object, NUVEC *position) {
    object->player.attack_target_position = *position;
    object->player.attack_target_velocity = v000;
    object->player.flags_e20 |= 0x2000;
    object->player.collision_target = NULL;
    return 1;
}

extern "C" NUVEC *GetZapOrigin(GAMEOBJECT *object) {
    PLAYERCHARACTERCONFIG *config;
    int joint;
    if (object->origin_joint_ready) {
        config = object->character_data->game_character;
        joint = config->weapon_shoot_joints[0];
        if (joint != -1 && object->character_model->points_of_interest[joint] != NULL) {
            return (NUVEC *)&object->player.locator_matrices[joint]._30;
        }
        joint = config->weapon_joints[0];
        if (joint != -1 && object->character_model->points_of_interest[joint] != NULL) {
            return (NUVEC *)&object->player.locator_matrices[joint]._30;
        }
    }
    return &object->collision_position;
}

extern "C" int ZapTarget(GAMEOBJECT *object) {
    if (object->flags_1fc_bit_0 && object->character && !object->dead && (object->character_data->model_flags & 0x10) &&
        (object->id == 14 || object->character_model->action_animations[67] != NULL) &&
        (!(object->character_data->model_flags & 0x20) ||
         (object->character_model->action_animations[68] != NULL && object->character_model->action_animations[69] != NULL &&
          object->character_model->action_animations[70] != NULL)) &&
        object->player.character_context != 22 && object->player.character_context != CHARACTER_CONTEXT_DEACTIVATED &&
        object->player.character_context != 67 && object->player.character_context != CONTEXT_SLIDE &&
        object->player.character_context != CHARACTER_CONTEXT_BEEN_TAKEN_OVER && object->player.character_context != CONTEXT_EATEN) {
        return 1;
    }
    return 0;
}

extern "C" void GetFireOrigin(GAMEOBJECT *object, NUVEC *origin, int bolt_id) {
    *origin = object->collision_position;
    if (object->id == 42) {
        origin->x += NU_SIN_LUT(object->movement_angle) * object->bounds_radius * 1.5f;
        origin->z += NU_COS_LUT(object->movement_angle) * object->bounds_radius * 1.5f;
    }
}

static void JumpAnimCode(GAMEOBJECT *object) {
    if ((object->player.flags_e24 & 1) && object->character_model->action_animations[5] != NULL) {
        object->anim_packet.requested_animation = 5;
    } else {
        object->anim_packet.requested_animation = object->player.context_animation;
        if (!(object->player.flags_e24 & 1) && object->anim_packet.requested_animation != 75 &&
            (object->player.action_movement_state == 0 || object->player.action_movement_state == 1 ||
             object->player.action_movement_state == 6)) {
            if (!object->anim_packet.blending && object->anim_packet.animation_index == object->anim_packet.requested_animation &&
                (object->anim_packet.flags & 1)) {
                if (JUMPENDTIME > 0.0f) {
                    object->player.unknown_5c8[0] += FRAMETIME;
                } else {
                    object->player.flags_e24 |= 1;
                }
            } else {
                object->player.unknown_5c8[0] = 0.0f;
            }
            if (JUMPENDTIME > 0.0f && object->player.unknown_5c8[0] >= JUMPENDTIME &&
                (object->player.nearby_floor_distance == NO_FLOOR || object->player.nearby_floor_distance > 0.35f)) {
                object->player.flags_e24 |= 1;
            }
        }
    }
}

void CableCode(GAMEOBJECT *object, int pressed, float unused) {
    GAMEOBJECT *target;
    GAMEMESSAGE *message;
    if ((object->flags_1fc & 0x80) && object->player.character_context == CHARACTER_CONTEXT_NONE && object->cable == NULL) {
        target = CableTargetGameObject(object, &object->collision_position, max_cable_length * 1.5f);
        if (target != NULL) {
            object->player.flags_e24 |= 0x4000;
            if (pressed) {
                object->cable = CreateCable(object, target, 1);
            } else {
                object->player.glow_pending = target;
                object->player.glow_pending_kind = 1;
            }
        }
    }
    ForceGlowCode(object, 0x203);
    if ((object->flags_1fc & 0x80) && object->player.glow_pending_kind && object->player.glow_pending != NULL &&
        object->player.glow_alpha > 0.0f) {
        message = AddGameMessage("X", &((GAMEOBJECT *)object->player.glow_pending)->collision_position,
                                 AreaPickupScale * DRAGBOMBTARGETMSGSCALE, NULL, 0.0f, 255, 0, 0, 0x10c7, 0.0f);
        if (message != NULL) {
            message->id = 9;
            message->alpha = (int)(object->player.glow_alpha / FORCEGLOWTIME * 128.0f);
        }
    }
}

static OBSTACLE *FUN_004980e0(GAMEOBJECT *object, unsigned int kinds) {
    NUVEC forward;
    NUVEC along;
    NUVEC *points;
    OBSTACLE *obstacle;
    OBSTACLE *nearest;
    float nearest_distance;
    float distance;
    float top;
    float bottom;
    float x;
    float z;
    int i;
    if (WORLD->obstacle_buffer == NULL) {
        return NULL;
    }
    top = object->collision_max.y;
    bottom = object->collision_min.y;
    NuVecRotateY(&forward, &v001, object->movement_facing_angle);
    nearest = NULL;
    nearest_distance = 100000000.0f;
    for (i = 0; i < WORLD->obstacle_count; i++) {
        obstacle = WORLD->obstacles[i];
        if (obstacle->trigger_type == 6 &&
            (obstacle->next_chain == -1 || ObstacleChain_GetPhase(WORLD, obstacle->next_chain) == obstacle->next_chain_phase) &&
            !obstacle->disabled && obstacle->locked && obstacle->anim_state == 0 && (!(obstacle->flags & 0x2000) || (kinds & 0x2000)) &&
            (!(obstacle->flags & 0x1180c) || (obstacle->flags & kinds & 0x1180c))) {
            points = (NUVEC *)obstacle->lever->pts;
            if (!(points[1].y < bottom) && !(points[1].y > top)) {
                x = points[0].x - object->position.x;
                z = points[0].z - object->position.z;
                distance = x * x + z * z;
                if (distance < 0.25f) {
                    x = points[1].x - object->position.x;
                    z = points[1].z - object->position.z;
                    if (forward.x * x + forward.z * z > 0.0f) {
                        along.x = points[1].x - points[0].x;
                        along.y = 0.0f;
                        along.z = points[1].z - points[0].z;
                        NuVecNorm(&along, &along);
                        if (along.x * x + along.z * z > -object->bounds_radius && distance < nearest_distance) {
                            nearest = obstacle;
                            nearest_distance = distance;
                        }
                    }
                }
            }
        }
    }
    return nearest;
}

static void CommunicateCode(GAMEOBJECT *object, int pressed, int weapon) {
    float *frame;
    float *times;
    if (object->player.character_context == 27) {
        frame = AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0);
        if (frame == NULL) {
            return;
        }
        if (!weapon) {
            times = AnimListFrameArray(object->character_model, object->player.context_animation);
            if (times != NULL && times[0] >= 1.0f && times[1] >= 1.0f && times[2] >= 1.0f && times[3] >= 1.0f) {
                if (*frame <= times[0]) {
                    object->player.communicate_blend = 0.0f;
                } else if (*frame < times[1]) {
                    object->player.communicate_blend = (*frame - times[0]) / (times[1] - times[0]);
                } else if (*frame < times[2]) {
                    object->player.communicate_blend = 1.0f;
                } else if (*frame < times[3]) {
                    object->player.communicate_blend = 1.0f - (*frame - times[2]) / (times[3] - times[2]);
                } else {
                    object->player.communicate_blend = 0.0f;
                }
            }
        }
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            object->player.communicate_blend = 0.0f;
        }
    } else if (pressed && object->player.character_context == CHARACTER_CONTEXT_NONE &&
               object->character_model->action_animations[109] != NULL) {
        object->player.character_context = 27;
        object->player.context_animation = 109;
        object->player.context_timer = AnimDuration(object->id, 109, 0.0f, 0.0f, 1);
        if (weapon) {
            FastWeaponOut(object, 0);
        }
    }
}

static void UnRoll(GAMEOBJECT *object) {
    object->player.character_context = 51;
    object->player.context_animation = 35;
    object->player.context_timer = AnimDuration(object->id, 35, 0.0f, 0.0f, 1);
    PlaySfx("DDekaFold", &object->collision_position);
}

static void FUN_004984e0(GAMEOBJECT *object) {
    if (object->player.character_context == 51) {
        if (object->player.pad->input_magnitude >= (object->character_data->game_character->run_speed - 0.1f)) {
            object->player.character_context = 50;
            object->player.context_animation = 3;
        } else {
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer <= 0.0f) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
            }
        }
    } else if (object->player.character_context == 50) {
        PlaySfx("DDekaRoll", &object->collision_position);
        if (AnimPlaying(&object->anim_packet, object->player.context_animation, 0, 0) && object->player.pad->input_magnitude == 0.0f &&
            object->ground_flags) {
            ResetAnimPacket(&object->anim_packet, -1);
            if (object->character_model->action_animations[35] != NULL) {
                UnRoll(object);
            } else {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
            }
        }
    } else if (object->player.character_context == CHARACTER_CONTEXT_NONE && object->ground_flags) {
        if (object->player.pad->input_magnitude >= object->character_data->game_character->run_speed - 0.1f) {
            object->player.character_context = 50;
            object->player.context_animation = 3;
        } else if (CurrentAnim(&object->anim_packet) == 5 && object->character_model->action_animations[35] != NULL) {
            UnRoll(object);
        }
    }
}

static int FUN_00498720(GAMEOBJECT *object) {
    if ((CInfo[object->player.character_context].flags & 8) && object->character_model->action_animations[5] != NULL) {
        return 1;
    }
    return 0;
}

static void FUN_00498750(GAMEOBJECT *object) {
    float target = 0.0f;
    float previous;
    int animation;
    if (object->player.shield_hitpoints > 0) {
        animation = CurrentAnim(&object->anim_packet);
        if ((object->ground_flags || object->player.ground_contact_grace_timer > 0.0f) && animation != -1 && animation != 3 &&
            animation != 35 && animation != 5 && object->player.character_context != CHARACTER_CONTEXT_DEACTIVATED) {
            target = 1.0f;
        }
    }
    previous = object->player.shield_scale;
    object->player.shield_scale = SeekLinearF(object->player.shield_scale, target, 5.0f * FRAMETIME);
    if ((previous == 0.0f && object->player.shield_scale > 0.0f) || (previous == 1.0f && object->player.shield_scale < 1.0f)) {
        PlaySfx("DDekaShOn", &object->collision_position);
    }
}

extern "C" int StartSlide(GAMEOBJECT *object, int check_contact) {
    int result = 0;
    int can_slide;
    int surface;
    if (VehicleArea || object->ignore_slide_terrain || object->player.character_context == 44 ||
        object->player.character_context == CHARACTER_CONTEXT_BIG_JUMP || object->id == 160 || object->id == 142 || object->id == 225 ||
        object->id == 42 || object->id == 143 || object->id == 114) {
        return 0;
    }
    if (object->floor_surface >= 0 && object->floor_surface < 32 && (TerSurface[object->floor_surface].flags & 0x400)) {
        can_slide = 1;
    } else {
        can_slide = 0;
    }
    if (((!check_contact || object->ground_flags) && can_slide) ||
        (object->contact_count && can_slide && object->collision_position.y > object->contact_position.y &&
         (surface = (signed char)object->contact_material[0]) >= 0 && surface < 32 && (TerSurface[surface].flags & 0x400))) {
        object->player.character_context = CONTEXT_SLIDE;
        result = 1;
        object->player.context_animation = object->character_model->action_animations[108] != NULL ? 108 : 5;
        object->player.context_duration = 0.3f;
        object->player.jump_variant_state = 0;
    }
    return result;
}

static void SlideCode(GAMEOBJECT *object) {
    if (object->player.character_context == 52) {
        if (object->ground_flags && object->floor_surface >= 0 && object->floor_surface < 32 &&
            (TerSurface[object->floor_surface].flags & 0x400)) {
            object->player.context_duration = 0.3f;
        } else if (object->player.context_duration > 0.0f) {
            object->player.context_duration -= FRAMETIME;
            if (object->player.context_duration <= 0.0f) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
            }
        }
        if (object->ground_flags) {
            PlaySfx("Char_Slide_Lp", &object->lower_position);
        }
    } else {
        StartSlide(object, 1);
    }
}

static void FUN_00498a30(GAMEOBJECT *object) {
    if (object->player.character_context == 36 || object->player.character_context == 37) {
        object->player.context_timer += FRAMETIME;
        if (object->player.context_timer >= object->player.context_duration) {
            if (object->player.character_context == 37) {
                object->position = (object == Player[0] ? Player[1] : Player[0])->position;
            }
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            if (!(object->character_data->model_flags & 0x2000)) {
                object->ground_flags = 0;
                object->velocity.y = -0.1f;
            }
        }
    }
}

extern "C" void StartDropIn(GAMEOBJECT *object) {
    object->player.character_context = CONTEXT_DROP_IN;
    if (object->character_data->model_flags & 0x2000) {
        object->player.context_animation = 1;
    } else {
        object->player.context_animation = 5;
    }
    object->player.context_timer = 0.0f;
    object->player.context_duration = 0.5f;
}

extern "C" void StartDropOut(GAMEOBJECT *object) {
    object->player.character_context = CONTEXT_DROP_OUT;
    object->player.context_animation = CurrentAnim(&object->anim_packet);
    object->player.context_timer = 0.0f;
    object->player.context_duration = 0.5f;
}

extern "C" void SetHeadTarget(GAMEOBJECT *object, NUVEC *target, int priority, float time, float minimum_delay, float maximum_delay) {
    float random;
    if (target != NULL) {
        if (object->head_target == NULL || (target != object->head_target && (signed char)priority >= object->head_target_priority)) {
            random = qrand() * (1.0f / 65535.0f);
            object->head_target = target;
            object->head_target_priority = priority;
            random = random * maximum_delay + (1.0f - random) * minimum_delay;
            object->head_target_timer = time + random;
            object->head_target_delay = random;
        }
        object->head_target_position = *object->head_target;
    } else {
        object->head_target = NULL;
        object->head_target_timer = 0.0f;
        object->head_target_priority = 0;
        object->head_target_delay = 0.0f;
    }
}

extern "C" void SetObjAsHeadTarget(GAMEOBJECT *object, GAMEOBJECT *target, int priority, float time, float minimum_delay,
                                   float maximum_delay) {
    int joint;
    if (object != NULL && target != NULL && target->character_data != NULL) {
        joint = target->character_data->game_character->head_locator;
        if (joint != -1) {
            SetHeadTarget(object, (NUVEC *)&target->player.locator_matrices[joint]._30, 2, 1.0f, 0.0f, 0.0f);
        } else {
            SetHeadTarget(object, &target->collision_position, 2, 1.0f, 0.0f, 0.0f);
        }
    }
}

static void FUN_00498c60(GAMEOBJECT *object) {
    float first;
    float second;
    float blend;
    float angle;
    int allowed;
    i16 animation;

    NUVEC direction;

    allowed = 1;

    if (object->joint_override_count >= 3 || object->character_data->game_character->head_joint == -1) {
        return;
    }

    first = 0.0f;
    second = 0.0f;
    if (object->anim_packet.blending) {
        animation = object->anim_packet.blend_target_animation;
        if (animation >= 0 && animation < apicharsys->model_id_capacity && object->character_model->action_animations[animation] != NULL &&
            (object->character_model->animation_configs[animation]->flags & 0x40) != 0) {
            allowed = 0;
        } else {
            animation = object->anim_packet.blend_source_animation;
            if (animation >= 0 && animation < apicharsys->model_id_capacity &&
                object->character_model->action_animations[animation] != NULL &&
                (object->character_model->animation_configs[animation]->flags & 0x40) != 0) {
                allowed = 0;
            }
        }
    } else {
        animation = object->anim_packet.animation_index;
        if (animation >= 0 && animation < apicharsys->model_id_capacity && object->character_model->action_animations[animation] != NULL &&
            (object->character_model->animation_configs[animation]->flags & 0x40) != 0) {
            allowed = 0;
        }
    }
    if (object->head_target != NULL && object->head_target_timer >= object->head_target_delay &&
        object->character_data->game_character->head_locator != -1 && allowed) {
        NuVecInvMtxTransform(&direction, &object->head_target_position,
                             &object->player.locator_matrices[object->character_data->game_character->head_locator]);
        if (direction.z < 0.0f) {
            float yaw = NuAtan2(-direction.x, -direction.z);
            first = object->joint_overrides[object->joint_override_count].rx - yaw;
            if (first >= object->character_data->game_character->head_yaw_limit) {
                first = object->character_data->game_character->head_yaw_limit;
            } else if (first <= -object->character_data->game_character->head_yaw_limit) {
                first = -object->character_data->game_character->head_yaw_limit;
            }
            angle = NuAtan2(-direction.y, -direction.z);
            second = object->joint_overrides[object->joint_override_count].ry - angle;
            if (second >= object->character_data->game_character->head_pitch_limit) {
                second = object->character_data->game_character->head_pitch_limit;
            } else if (second <= -object->character_data->game_character->head_pitch_limit) {
                second = -object->character_data->game_character->head_pitch_limit;
            }
        }
    }
    object->joint_overrides[object->joint_override_count].joint_id = object->character_data->game_character->head_joint;
    object->joint_overrides[object->joint_override_count].flags = 0;
    blend = object->character_data->game_character->head_turn_rate * FRAMETIME;
    if (blend > 1.0f) {
        blend = 1.0f;
    }
    object->joint_overrides[object->joint_override_count].rx =
        (object->joint_overrides[object->joint_override_count].rx * (1.0f - blend)) + (first * blend);
    object->joint_overrides[object->joint_override_count].max_rx =
        (int)(object->character_data->game_character->head_yaw_limit * 10430.378f);
    object->joint_overrides[object->joint_override_count].min_rx =
        (int)(object->character_data->game_character->head_yaw_limit * -10430.378f);
    object->joint_overrides[object->joint_override_count].ry =
        (object->joint_overrides[object->joint_override_count].ry * (1.0f - blend)) + (second * blend);
    object->joint_overrides[object->joint_override_count].max_ry =
        (int)(object->character_data->game_character->head_pitch_limit * 10430.378f);
    object->joint_overrides[object->joint_override_count].min_ry =
        (int)(object->character_data->game_character->head_pitch_limit * -10430.378f);
    object->joint_overrides[object->joint_override_count].rz = 0.0f;
    if (object->joint_overrides[object->joint_override_count].rx > testlimit ||
        object->joint_overrides[object->joint_override_count].rx < -testlimit ||
        object->joint_overrides[object->joint_override_count].ry > testlimit ||
        object->joint_overrides[object->joint_override_count].ry < -testlimit) {
        object->joint_overrides[object->joint_override_count].flags = NUJOINTANIM_ROTATE;
        if (allowed) {
            if (object->joint_overrides[object->joint_override_count].rx != 0.0f) {
                object->joint_overrides[object->joint_override_count].flags |= NUJOINTANIM_APPLY_X_ROTATE_LIMITS;
            }
            if (object->joint_overrides[object->joint_override_count].ry != 0.0f) {
                object->joint_overrides[object->joint_override_count].flags |= NUJOINTANIM_APPLY_Y_ROTATE_LIMITS;
            }
        }
    }
    if (object->head_target != NULL) {
        object->head_target_timer -= FRAMETIME;
        if (object->head_target_timer < 0.0f) {
            object->head_target = NULL;
            object->head_target_timer = 0.0f;
            object->head_target_priority = 0;
            object->head_target_delay = 0.0f;
        }
    }
    object->joint_override_count = object->joint_override_count + 1;
}

static void FUN_004990f0(GAMEOBJECT *object) {
    float first;
    float second;
    float blend;
    float angle;
    int allowed;
    i16 animation;

    NUVEC direction;

    allowed = 1;
    if (object->joint_override_count < 3 && object->character_data->game_character->head_joint != -1) {
        first = 0.0f;
        second = 0.0f;
        object->flags_ef0 &= ~0x2000;
        if (object->anim_packet.blending) {
            animation = object->anim_packet.blend_target_animation;
            if (animation >= 0 && animation < apicharsys->model_id_capacity &&
                object->character_model->action_animations[animation] != NULL &&
                (object->character_model->animation_configs[animation]->flags & 0x40) != 0) {
                allowed = 0;
            } else {
                animation = object->anim_packet.blend_source_animation;
                if (animation >= 0 && animation < apicharsys->model_id_capacity &&
                    object->character_model->action_animations[animation] != NULL &&
                    (object->character_model->animation_configs[animation]->flags & 0x40) != 0) {
                    allowed = 0;
                }
            }
        } else {
            animation = object->anim_packet.animation_index;
            if (animation >= 0 && animation < apicharsys->model_id_capacity &&
                object->character_model->action_animations[animation] != NULL &&
                (object->character_model->animation_configs[animation]->flags & 0x40) != 0) {
                allowed = 0;
            }
        }

        if (object->head_target != NULL && object->head_target_timer >= object->head_target_delay &&
            object->character_data->game_character->head_locator != -1 && allowed) {
            object->flags_ef0 |= 0x2000;

            NuVecInvMtxTransform(&direction, &object->head_target_position,
                                 &object->player.locator_matrices[object->character_data->game_character->head_locator]);
            if (direction.z < 0.0f) {
                float pitch = NuAtan2(-direction.y, NuFsqrt(direction.x * direction.x + direction.z * direction.z));
                first = pitch - object->joint_overrides[object->joint_override_count].ry;
                if (first >= object->character_data->game_character->head_pitch_limit) {
                    first = object->character_data->game_character->head_pitch_limit;
                } else if (first <= -object->character_data->game_character->head_pitch_limit) {
                    first = -object->character_data->game_character->head_pitch_limit;
                }
                angle = -NuAtan2(-direction.x, -direction.z);
                second = angle - object->joint_overrides[object->joint_override_count].rz;
                if (second >= object->character_data->game_character->head_yaw_limit) {
                    second = object->character_data->game_character->head_yaw_limit;
                } else if (second <= -object->character_data->game_character->head_yaw_limit) {
                    second = -object->character_data->game_character->head_yaw_limit;
                } else {
                    object->flags_ef0 &= ~0x2000;
                }
            }
        }
        object->joint_overrides[object->joint_override_count].joint_id = object->character_data->game_character->head_joint;
        object->joint_overrides[object->joint_override_count].flags = 0;
        blend = object->character_data->game_character->head_turn_rate * FRAMETIME;
        if (blend > 1.0f) {
            blend = 1.0f;
        }
        object->joint_overrides[object->joint_override_count].rx = 0.0f;
        object->joint_overrides[object->joint_override_count].ry =
            (object->joint_overrides[object->joint_override_count].ry * (1.0f - blend)) + (first * blend);
        object->joint_overrides[object->joint_override_count].max_ry =
            (int)(object->character_data->game_character->head_pitch_limit * 10430.378f);
        object->joint_overrides[object->joint_override_count].min_ry =
            (int)(object->character_data->game_character->head_pitch_limit * -10430.378f);
        object->joint_overrides[object->joint_override_count].rz =
            (object->joint_overrides[object->joint_override_count].rz * (1.0f - blend)) + (second * blend);
        object->joint_overrides[object->joint_override_count].max_rz =
            (int)(object->character_data->game_character->head_yaw_limit * 10430.378f);
        object->joint_overrides[object->joint_override_count].min_rz =
            (int)(object->character_data->game_character->head_yaw_limit * -10430.378f);
        if (object->joint_overrides[object->joint_override_count].ry > testlimit ||
            object->joint_overrides[object->joint_override_count].ry < -testlimit ||
            object->joint_overrides[object->joint_override_count].rz > testlimit ||
            object->joint_overrides[object->joint_override_count].rz < -testlimit) {
            object->joint_overrides[object->joint_override_count].flags = NUJOINTANIM_ROTATE;
            if (allowed) {
                if (object->joint_overrides[object->joint_override_count].ry != 0.0f) {
                    object->joint_overrides[object->joint_override_count].flags |= NUJOINTANIM_APPLY_Y_ROTATE_LIMITS;
                }
                if (object->joint_overrides[object->joint_override_count].rz != 0.0f) {
                    object->joint_overrides[object->joint_override_count].flags |= NUJOINTANIM_APPLY_Z_ROTATE_LIMITS;
                }
            }
        }
        if (object->head_target != NULL) {
            object->head_target_timer -= FRAMETIME;
            if (object->head_target_timer < 0.0f) {
                object->head_target = NULL;
                object->head_target_timer = 0.0f;
                object->head_target_priority = 0;
                object->head_target_delay = 0.0f;
            }
        }
        object->joint_override_count = object->joint_override_count + 1;
    }
}

static void FUN_004995d0(GAMEOBJECT *object) {
    float first;
    float second;
    float blend;
    float angle;
    int allowed;
    i16 animation;

    NUVEC direction;

    allowed = 1;
    if (object->joint_override_count < 3 && object->character_data->game_character->head_joint != -1) {
        first = 0.0f;
        second = 0.0f;
        object->flags_ef0 &= ~0x2000;
        if (object->anim_packet.blending) {
            animation = object->anim_packet.blend_target_animation;
            if (animation >= 0 && animation < apicharsys->model_id_capacity &&
                object->character_model->action_animations[animation] != NULL &&
                (object->character_model->animation_configs[animation]->flags & 0x40) != 0) {
                allowed = 0;
            } else {
                animation = object->anim_packet.blend_source_animation;
                if (animation >= 0 && animation < apicharsys->model_id_capacity &&
                    object->character_model->action_animations[animation] != NULL &&
                    (object->character_model->animation_configs[animation]->flags & 0x40) != 0) {
                    allowed = 0;
                }
            }
        } else {
            animation = object->anim_packet.animation_index;
            if (animation >= 0 && animation < apicharsys->model_id_capacity &&
                object->character_model->action_animations[animation] != NULL &&
                (object->character_model->animation_configs[animation]->flags & 0x40) != 0) {
                allowed = 0;
            }
        }

        if (object->head_target != NULL && object->head_target_timer >= object->head_target_delay &&
            object->character_data->game_character->head_locator != -1 && allowed) {
            object->flags_ef0 |= 0x2000;

            NuVecInvMtxTransform(&direction, &object->head_target_position,
                                 &object->player.locator_matrices[object->character_data->game_character->head_locator]);
            if (direction.z < 0.0f) {
                float pitch = NuAtan2(-direction.y, NuFsqrt(direction.x * direction.x + direction.z * direction.z));
                first = object->joint_overrides[object->joint_override_count].ry - pitch;
                if (first >= object->character_data->game_character->head_pitch_limit) {
                    first = object->character_data->game_character->head_pitch_limit;
                } else if (first <= -object->character_data->game_character->head_pitch_limit) {
                    first = -object->character_data->game_character->head_pitch_limit;
                }
                angle = -NuAtan2(-direction.x, -direction.z);
                second = object->joint_overrides[object->joint_override_count].rz - angle;
                if (second >= object->character_data->game_character->head_yaw_limit) {
                    second = object->character_data->game_character->head_yaw_limit;
                } else if (second <= -object->character_data->game_character->head_yaw_limit) {
                    second = -object->character_data->game_character->head_yaw_limit;
                } else {
                    object->flags_ef0 &= ~0x2000;
                }
            }
        }
        object->joint_overrides[object->joint_override_count].joint_id = object->character_data->game_character->head_joint;
        object->joint_overrides[object->joint_override_count].flags = 0;
        blend = object->character_data->game_character->head_turn_rate * FRAMETIME;
        if (blend > 1.0f) {
            blend = 1.0f;
        }
        object->joint_overrides[object->joint_override_count].rx = 0.0f;
        object->joint_overrides[object->joint_override_count].ry =
            (object->joint_overrides[object->joint_override_count].ry * (1.0f - blend)) + (first * blend);
        object->joint_overrides[object->joint_override_count].max_ry =
            (int)(object->character_data->game_character->head_pitch_limit * 10430.378f);
        object->joint_overrides[object->joint_override_count].min_ry =
            (int)(object->character_data->game_character->head_pitch_limit * -10430.378f);
        object->joint_overrides[object->joint_override_count].rz =
            (object->joint_overrides[object->joint_override_count].rz * (1.0f - blend)) + (second * blend);
        object->joint_overrides[object->joint_override_count].max_rz =
            (int)(object->character_data->game_character->head_yaw_limit * 10430.378f);
        object->joint_overrides[object->joint_override_count].min_rz =
            (int)(object->character_data->game_character->head_yaw_limit * -10430.378f);
        if (object->joint_overrides[object->joint_override_count].ry > testlimit ||
            object->joint_overrides[object->joint_override_count].ry < -testlimit ||
            object->joint_overrides[object->joint_override_count].rz > testlimit ||
            object->joint_overrides[object->joint_override_count].rz < -testlimit) {
            object->joint_overrides[object->joint_override_count].flags = NUJOINTANIM_ROTATE;
            if (allowed) {
                if (object->joint_overrides[object->joint_override_count].ry != 0.0f) {
                    object->joint_overrides[object->joint_override_count].flags |= NUJOINTANIM_APPLY_Y_ROTATE_LIMITS;
                }
                if (object->joint_overrides[object->joint_override_count].rz != 0.0f) {
                    object->joint_overrides[object->joint_override_count].flags |= NUJOINTANIM_APPLY_Z_ROTATE_LIMITS;
                }
            }
        }
        if (object->head_target != NULL) {
            object->head_target_timer -= FRAMETIME;
            if (object->head_target_timer < 0.0f) {
                object->head_target = NULL;
                object->head_target_timer = 0.0f;
                object->head_target_priority = 0;
                object->head_target_delay = 0.0f;
            }
        }
        object->joint_override_count = object->joint_override_count + 1;
    }
}

void HeadMovement(GAMEOBJECT *object) {
    if (object->player.character_context == CHARACTER_CONTEXT_DEACTIVATED || object->player.character_context == 67) {
        return;
    }
    if (object->id == 42) {
        FUN_004990f0(object);
    } else if (object->character_data->model_flags & 0x20000) {
        FUN_00498c60(object);
    } else {
        FUN_004995d0(object);
    }
}

static void CloakMovement(GAMEOBJECT *object) {
    float amount;
    if (object->joint_override_count >= 3 || object->character_data->game_character->cloak_joint == -1) {
        return;
    }
    amount = (object->joint_overrides[object->joint_override_count].rz - object->character_data->game_character->lean_min) /
             (object->character_data->game_character->lean_max - object->character_data->game_character->lean_min);
    amount = NuFsqrt(amount);
    if ((object->anim_packet.blending && object->anim_packet.blend_target_animation == 5) ||
        (!object->anim_packet.blending && object->anim_packet.animation_index == 5)) {
        amount += FRAMETIME * g_unk0064d564;
        if (amount > 1.0f) {
            amount = 1.0f;
        }
    } else {
        amount -= FRAMETIME * g_unk0064d568;
        if (amount < 0.0f) {
            amount = 0.0f;
        }
    }
    amount *= amount;
    object->joint_overrides[object->joint_override_count].joint_id = object->character_data->game_character->cloak_joint;
    object->joint_overrides[object->joint_override_count].rz =
        ((1.0f - amount) * object->character_data->game_character->lean_min) + (amount * object->character_data->game_character->lean_max);
    if (object->joint_overrides[object->joint_override_count].rz != 0.0f) {
        object->joint_overrides[object->joint_override_count].flags = NUJOINTANIM_ROTATE | NUJOINTANIM_APPLY_Z_ROTATE_LIMITS;
        if (object->character_data->game_character->lean_min > object->character_data->game_character->lean_max) {
            object->joint_overrides[object->joint_override_count].max_rz =
                (int)(object->character_data->game_character->lean_min * 10430.378f);
            object->joint_overrides[object->joint_override_count].min_rz =
                (int)(object->character_data->game_character->lean_max * 10430.378f);
        } else {
            object->joint_overrides[object->joint_override_count].max_rz =
                (int)(object->character_data->game_character->lean_max * 10430.378f);
            object->joint_overrides[object->joint_override_count].min_rz =
                (int)(object->character_data->game_character->lean_min * 10430.378f);
        }
    } else {
        object->joint_overrides[object->joint_override_count].flags = 0;
    }
    object->joint_override_count++;
}

static void HairMovement(GAMEOBJECT *object) {
    float amount;
    if (object->joint_override_count >= 3 || object->character_data->game_character->cloak_joint_2 == -1) {
        return;
    }
    amount = (object->joint_overrides[object->joint_override_count].rz - g_unk0066ac0c) / (g_unk0064d56c - g_unk0066ac0c);
    amount = NuFsqrt(amount);
    if ((object->anim_packet.blending && object->anim_packet.blend_target_animation == 5) ||
        (!object->anim_packet.blending && object->anim_packet.animation_index == 5)) {
        amount += FRAMETIME * g_unk0064d570;
        if (amount > 1.0f) {
            amount = 1.0f;
        }
    } else {
        amount -= FRAMETIME * g_unk0064d574;
        if (amount < 0.0f) {
            amount = 0.0f;
        }
    }
    amount *= amount;
    object->joint_overrides[object->joint_override_count].joint_id = object->character_data->game_character->cloak_joint_2;
    object->joint_overrides[object->joint_override_count].rz = ((1.0f - amount) * g_unk0066ac0c) + (amount * g_unk0064d56c);
    if (object->joint_overrides[object->joint_override_count].rz != 0.0f) {
        object->joint_overrides[object->joint_override_count].flags = NUJOINTANIM_ROTATE | NUJOINTANIM_APPLY_Z_ROTATE_LIMITS;
        if (g_unk0066ac0c > g_unk0064d56c) {
            object->joint_overrides[object->joint_override_count].max_rz = (int)(g_unk0066ac0c * 10430.378f);
            object->joint_overrides[object->joint_override_count].min_rz = (int)(g_unk0064d56c * 10430.378f);
        } else {
            object->joint_overrides[object->joint_override_count].max_rz = (int)(g_unk0064d56c * 10430.378f);
            object->joint_overrides[object->joint_override_count].min_rz = (int)(g_unk0066ac0c * 10430.378f);
        }
    }
    object->joint_override_count++;
}

static void FallLandCode(GAMEOBJECT *object) {
    if (object->player.character_context == CHARACTER_CONTEXT_NONE && !object->player.jump_variant_state && object->ground_flags &&
        !object->previous_ground_flags) {
        if ((object->player.fall_animation_timer >= MINFALLTIME || (object->player.tag_flags & 2)) &&
            ((object->player.tag_flags & 2) || object->player.pad->input_magnitude == 0.0f ||
             (!object->player_controlled && object->character_model->action_animations[91] != NULL))) {
            StartFallLand(object);
        }
    }
    if (object->ground_flags) {
        object->player.tag_flags &= ~2;
    }
}

static void DefaultAnim(GAMEOBJECT *object) {
    object->anim_packet.requested_animation = 5;
    if (object->player.character_context != 44 &&
        (object->ground_flags || object->player.ground_contact_grace_timer > 0.0f ||
         object->character_model->action_animations[5] == NULL ||
         (object->player.fall_animation_timer < MINFALLTIME && object->player.nearby_floor_distance != NO_FLOOR &&
          object->player.nearby_floor_distance < 0.25f && object->velocity.y < 0.0f)) &&
        !(object->character_data->game_character->hover_height > 0.0f && !object->ground_flags &&
          object->character_model->action_animations[5] != NULL)) {
        object->anim_packet.requested_animation = GetDefaultIdle(object);
    }
}

/* Walks or runs, whichever the character has an animation for. */
static void FUN_00499fb0(GAMEOBJECT *object, int pressed) {
    ADDPART params;
    NUMTX matrix;
    NUVEC position;
    NUVEC velocity;
    NUVEC centre;
    PART *part;
    float previous;
    float half;
    int locator;

    if (!WORLD->level_objects[17].active) {
        return;
    }
    locator = object->character_data->game_character->poo_locator;
    if (locator != -1 && object->character_model->points_of_interest[locator] != NULL) {
        position = *(NUVEC *)&object->player.locator_matrices[locator]._30;
    } else {
        position.x = object->collision_position.x - (NU_SIN_LUT(object->movement_angle) * object->bounds_radius);
        position.y = object->collision_position.y;
        position.z = object->collision_position.z - (NU_COS_LUT(object->movement_angle) * object->bounds_radius);
    }
    if (object->player.character_context == CONTEXT_POO) {
        previous = object->player.context_timer;
        object->player.context_timer += FRAMETIME;
        if (object->player.context_timer >= object->player.context_duration) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        } else {
            half = object->player.context_duration * 0.5f;
            if (previous < half && object->player.context_timer >= half) {
                params = Default_ADDPART;
                VuMtxSetRotationX(&matrix, qrand());
                VuMtxRotateY(&matrix, qrand());
                VuMtxRotateZ(&matrix, qrand());
                NuMtxTranslate(&matrix, &position);
                velocity.x = ((qrand() * (1.0f / 65535.0f)) - 0.5f) - NU_SIN_LUT(object->movement_angle);
                velocity.y = (qrand() * (1.0f / 65535.0f)) - 0.5f;
                velocity.z = (qrand() * (1.0f / 65535.0f)) - 0.5f - NU_COS_LUT(object->movement_angle);
                PlaySfx("Lego_Poo", (NUVEC *)&matrix._30);
                params.mtx = &matrix;
                params.mom = &velocity;
                NuSpecialGetRadius(&WORLD->level_objects[17].special, &centre, &params.radius);
                params.collide_radius = params.radius;
                params.gravity = -6.0f;
                params.i_obj = 17;
                params.hspecial = &WORLD->level_objects[17].special;
                params.flags = 0x390;
                params.owner = object;
                params.owner_flags = ObjHitObj_Flags(object);
                params.StopFn = PartStop_Flickerer;
                params.DrawFn = PartDraw_Flickerer;
                params.frametime = FRAMETIME;
                params.lifeleft = 5.0f;
                part = AddPart(&params);
                if (part != NULL) {
                    part->owner = object;
                }
            }
        }
    } else if (pressed && object->player.character_context == CHARACTER_CONTEXT_NONE && object->ground_flags &&
               (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && (GAMEDEMO || ExtrasCheats[2].on)) {
        object->player.character_context = CONTEXT_POO;
        object->player.context_timer = 0.0f;
        object->player.context_duration = 0.6f;
        object->player.context_animation = 1;
    }
    if (object->flags_ef4 & 2) {
        part = FindPart(NULL, -1, object);
        object->player.engine_level = SeekLinearF(object->player.engine_level, part != NULL ? 1.0f : 0.0f, FRAMETIME);
        if (object->player.engine_level > 0.0f) {
            PlaySfxAndSetVolume("FliesLp", &position, object->player.engine_level);
        }
    } else {
        object->player.engine_level = 0.0f;
    }
}

static void FUN_0049a380(GAMEOBJECT *object) {
    int walk = object->character_model->action_animations[0] != NULL;
    int run = object->character_model->action_animations[3] != NULL;
    if (walk && !run) {
        object->anim_packet.requested_animation = 0;
    } else if (!walk && run) {
        object->anim_packet.requested_animation = 3;
    } else if (walk) {
        if (object->player.pad->input_magnitude <=
            (object->character_data->game_character->walk_speed + object->character_data->game_character->run_speed) * 0.5f) {
            object->anim_packet.requested_animation = 0;
        } else {
            object->anim_packet.requested_animation = 3;
        }
    }
}

static void SelfDestructCode(GAMEOBJECT *object, int pressed) {
    if ((object->character_data->model_flags & 0x10) && !(object->player.tag_flags & 1) && ExtrasCheats[13].on &&
        object->player_controlled && !object->dead && object->player.character_context != 44 && pressed) {
        InstantKillParts(object, 1, 0);
        ThermalDetonate(&object->collision_position);
        KillPlayer(object, 2, 1, 0);
        if (object->player.camera_screen_position.z > 0.0f) {
            AddFancyMessage(TTab[681], object->player.camera_screen_position.x, object->player.camera_screen_position.y, 0.25f, 1.0f, 1, 0);
        }
    }
}

static void UpdateFallAnimationTimer(GAMEOBJECT *object) {
    if (object->anim_packet.requested_animation == 5 ||
        ((object->character_data->model_flags & 0x20) &&
         (object->anim_packet.requested_animation == 40 || object->anim_packet.requested_animation == 77 ||
          object->anim_packet.requested_animation == 78))) {
        object->player.fall_animation_timer += FRAMETIME;
    } else {
        object->player.fall_animation_timer = 0.0f;
    }
}

void Animate_BLASTER(GAMEOBJECT *object) {
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else if (object->player.character_context == 8) {
        object->anim_packet.requested_animation = 11;
    } else {
        DefaultAnim(object);
        if (object->player.character_context == CONTEXT_JUMP) {
            JumpAnimCode(object);
        } else if (FUN_00498720(object)) {
            object->anim_packet.requested_animation = 5;
        } else if (object->player.character_context == CHARACTER_CONTEXT_NONE && object->player.jump_variant_state == 1) {
            if (object->player.pad->input_magnitude > 0.0f) {
                object->anim_packet.requested_animation = 37;
            } else {
                object->anim_packet.requested_animation = 15;
            }
        } else if (object->anim_packet.requested_animation != 5) {
            if (!(object->player.pad->runtime_flags & 2) && object->player.pad->input_magnitude > 0.0f) {
                if (!(object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) &&
                    object->character_data->game_character->variant == CHARVARIANT_STORMTROOPER) {
                    MoveAnim_Manage(object, object->player.pad->input_magnitude, 0, 1);
                } else {
                    MoveAnim_Manage(object, object->player.pad->input_magnitude, !(object->character_data->game_character->flags & 8), 1);
                }
            } else if ((object->player.weapon_out || object->player.weapon_draw_state == 1) &&
                       object->character_model->action_animations[25] != NULL) {
                object->anim_packet.requested_animation = 25;
            }
        }
    }
    if (object->player_controlled && (object->player.pad->buttons_held & 0x20)) {
        switch (object->id) {
            case 157:
                if (object->anim_packet.requested_animation == 1) {
                    object->anim_packet.requested_animation = 98;
                }
                break;
            case 97:
                if (object->anim_packet.requested_animation == 25) {
                    object->anim_packet.requested_animation = 15;
                }
                break;
        }
    }
    UpdateCharacterIdle(object);
    UpdateFallAnimationTimer(object);
}

void PostAnimate_FETT(GAMEOBJECT *object) {
    int count;
    int locator;
    if (!object->dead &&
        (object->player.character_context == CHARACTER_CONTEXT_NONE ||
         (object->player.character_context == 22 && object->player.context_animation == 64) ||
         (object->player.character_context == 21 && object->player.context_animation == 79) ||
         (object->player.character_context == CONTEXT_THROW_DETONATOR && object->player.context_animation == 113) ||
         (object->player.character_context == 10 && object->player.context_animation == 62)) &&
        object->player.jump_variant_state == 1 && object->origin_joint_ready) {
        count = ParticlesPerSecond(100.0f, FRAMETIME);
        locator = object->id == 2 ? 10 : 7;
        if (object->character_model->points_of_interest[locator] != NULL) {
            AddGameDebrisRot(WORLD->game_debris_sys, 25, (NUVEC *)&object->player.locator_matrices[locator]._30, count, 0,
                             object->facing_angle);
        }
        if (object->character_model->points_of_interest[8] != NULL) {
            AddGameDebrisRot(WORLD->game_debris_sys, 25, (NUVEC *)&object->player.locator_matrices[8]._30, count, 0, object->facing_angle);
        }
        PlaySfx("JgThrust", &object->collision_position);
    }
}

static void LightSabreSfxCode(GAMEOBJECT *object) {
    int sound;
    if (object->player.weapon_scale > 0.0f) {
        if (object->id == 59) {
            sound = GetSfxId("Grv_GuardWeaponLp");
        } else if (object->character_data->model_flags & 4) {
            sound = GetSfxId("SaberLoopB");
        } else {
            sound = GetSfxId("SaberLoopJ");
        }
        PlaySfxByIdAndSetVolume(sound, &object->collision_position, object->player.weapon_scale);
    }
}

void Animate_JEDI(GAMEOBJECT *object) {
    char *name;
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else {
        DefaultAnim(object);
        if (object->player.character_context == CONTEXT_JUMP) {
            JumpAnimCode(object);
        } else if (FUN_00498720(object)) {
            object->anim_packet.requested_animation = 5;
        } else if (object->player.character_context == CHARACTER_CONTEXT_FORCE_PUSH && !(object->player.flags_e20 & 0xb00)) {
            object->anim_packet.requested_animation = object->character_model->action_animations[39] != NULL ? 39 : 11;
        } else if (object->player.character_context == CHARACTER_CONTEXT_FORCE_PUSH || object->player.character_context == 30 ||
                   object->player.character_context == 19 || object->player.character_context == 8) {
            if ((object->player.weapon_out || object->player.weapon_draw_state == 1) &&
                object->character_model->action_animations[39] != NULL) {
                object->anim_packet.requested_animation = 39;
            } else {
                object->anim_packet.requested_animation = 11;
            }
        } else if (object->anim_packet.requested_animation != 5) {
            if (!(object->player.pad->runtime_flags & 2) && object->player.pad->input_magnitude > 0.0f) {
                if (object->id == 5 || object->id == 222) {
                    object->anim_packet.requested_animation =
                        (object->player.weapon_scale == 1.0f || object->player.weapon_draw_state == 1) &&
                                object->character_model->action_animations[65] != NULL
                            ? 65
                            : 4;
                } else {
                    MoveAnim_Manage(object, object->player.pad->input_magnitude, !(object->character_data->game_character->flags & 8), 1);
                }
            } else if ((object->player.weapon_out || object->player.weapon_draw_state == 1) &&
                       object->character_model->action_animations[25] != NULL) {
                object->anim_packet.requested_animation = 25;
            }
        }
        if (object->id == 55 && (!object->player.weapon_out || object->player.weapon_draw_state == 2)) {
            switch (object->anim_packet.requested_animation) {
                case 1:
                    object->anim_packet.requested_animation = 124;
                    break;
                case 4:
                    object->anim_packet.requested_animation = 120;
                    break;
                case 0:
                    object->anim_packet.requested_animation = 121;
                    break;
                case 3:
                    object->anim_packet.requested_animation = 122;
                    break;
                case 5:
                    object->anim_packet.requested_animation = 123;
                    break;
            }
        }
    }
    UpdateCharacterIdle(object);
    UpdateFallAnimationTimer(object);
    LightSabreSfxCode(object);
    switch (object->id) {
        case 55:
        case 59:
            if (object->anim_packet.requested_animation == 26) {
                PlaySfx("GrievSpinBlock", &object->collision_position);
            }
            break;
        case 35:
            if (object->anim_packet.requested_animation == 1 || object->anim_packet.requested_animation == 25) {
                name = "VaderBreatheLpFar";
                if (!object->unknown_dcc_24) {
                    name = "VaderBreatheLp";
                }
                PlaySfx(name, &object->collision_position);
            }
            break;
    }
}

void Animate_ASTROMECH(GAMEOBJECT *object) {
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else if (object->context_target_position != NULL && object->character_model->action_animations[5] != NULL) {
        object->anim_packet.requested_animation = 5;
    } else {
        DefaultAnim(object);
        if (object->player.character_context == CONTEXT_JUMP) {
            if (object->player.pad->input_magnitude > 0.0f) {
                object->anim_packet.requested_animation = 37;
            } else {
                object->anim_packet.requested_animation = 36;
            }
        } else if (FUN_00498720(object)) {
            object->anim_packet.requested_animation = 5;
        } else if (object->anim_packet.requested_animation != 5 && !(object->player.pad->runtime_flags & 2) &&
                   object->player.pad->input_magnitude > 0.0f) {
            object->anim_packet.requested_animation = 0;
        }
    }
    UpdateCharacterIdle(object);
    UpdateFallAnimationTimer(object);
}

void PostAnimate_ASTROMECH(GAMEOBJECT *object) {
    NUVEC position;
    int effect;
    int locator;
    float amount;
    int count;
    if (!object->dead && object->player.character_context == CONTEXT_JUMP && object->model_draw_result && object->origin_joint_ready &&
        (object->player.jump_variant_state != 3 || (object->player.pad->buttons_held & 0x40))) {
        amount = object->player.jump_variant_state == 3 ? 0.25f : 1.0f;
        count = ParticlesPerFrame(amount, FRAMETIME);
        if (count > 0) {
            if (object->character_model->points_of_interest[2] != NULL) {
                AddGameDebrisRot(WORLD->game_debris_sys, 10, (NUVEC *)&object->player.locator_matrices[2]._30, count, 0x71c7,
                                 object->facing_angle);
            }
            if (object->character_model->points_of_interest[3] != NULL) {
                AddGameDebrisRot(WORLD->game_debris_sys, 10, (NUVEC *)&object->player.locator_matrices[3]._30, count, 0x8e38,
                                 object->facing_angle);
            }
        }
        PlaySfxAndSetVolume("R2Thrust", &object->collision_position, object->player.jump_variant_state == 3 ? 0.5f : 1.0f);
    } else if (object->player.character_context == CHARACTER_CONTEXT_NONE && object->player.pad->input_magnitude > 0.0f) {
        if (object->player.communicate_blend > 0.0f) {
            PlaySfx("drd_r2_mvt_water_lp", &object->upper_position);
        } else if (object->ground_flags) {
            PlaySfx("R2Move", &object->collision_position);
        }
    }
    if (object->player.communicate_blend > 0.0f && object->player.communicate_blend < 1.0f) {
        effect = WORLD->game_debris_sys->entries[2].effect;
        if (effect != -1) {
            count = ParticlesPerSecond(100.0f, FRAMETIME);
            if (count > 0) {
                locator = object->character_data->game_character->thingy_locator;
                position = *(NUVEC *)&object->player.locator_matrices[locator]._30;
                if (object->ground_layer == 9 && position.y < object->water_height) {
                    position.y = object->water_height;
                }
                AddVariableShotDebrisEffect(effect, &position, count, 0, 0);
            }
        }
    }
}

void Animate_BATTLEDROID(GAMEOBJECT *object) {
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else if (object->context_target_position != NULL && object->character_model->action_animations[43] != NULL) {
        object->anim_packet.requested_animation = 43;
    } else {
        DefaultAnim(object);
        if (FUN_00498720(object)) {
            object->anim_packet.requested_animation = 5;
        } else if (!(object->player.pad->runtime_flags & 2) && object->player.pad->input_magnitude > 0.0f) {
            MoveAnim_Manage(object, object->player.pad->input_magnitude, !(object->character_data->game_character->flags & 8), 0);
        }
    }
    UpdateFallAnimationTimer(object);
}

void Animate_SUPERBATTLEDROID(GAMEOBJECT *object) {
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else if (object->context_target_position != NULL && object->character_model->action_animations[43] != NULL) {
        object->anim_packet.requested_animation = 43;
    } else {
        DefaultAnim(object);
        if (FUN_00498720(object)) {
            object->anim_packet.requested_animation = 5;
        } else if (!(object->player.pad->runtime_flags & 2) && object->player.pad->input_magnitude > 0.0f) {
            if (object->player.pad->input_magnitude <=
                (object->character_data->game_character->walk_speed + object->character_data->game_character->run_speed) * 0.5f) {
                if (object->player.weapon_out || object->player.weapon_scale > 0.0f) {
                    object->anim_packet.requested_animation = 66;
                } else {
                    object->anim_packet.requested_animation = 0;
                }
            } else if (object->player.weapon_out || object->player.weapon_scale > 0.0f) {
                object->anim_packet.requested_animation = 23;
            } else {
                object->anim_packet.requested_animation = 3;
            }
        } else if (object->character_model->action_animations[25] != NULL && object->player.weapon_scale >= 0.5f) {
            object->anim_packet.requested_animation = 25;
        }
    }
    UpdateCharacterIdle(object);
    UpdateFallAnimationTimer(object);
}

void SetProtocolDroidDeactivatedAction(GAMEOBJECT *object) {
    if (object->player.saved_hitpoints == 3) {
        object->player.context_animation = 68;
    } else if (object->player.saved_hitpoints == 2) {
        object->player.context_animation = 69;
    } else if (object->player.saved_hitpoints == 1) {
        object->player.context_animation = 70;
    }
}

void SetProtocolDroidInterfaceAction(GAMEOBJECT *object) {
    if (object->player.saved_hitpoints == 3) {
        object->player.context_animation = 71;
    } else if (object->player.saved_hitpoints == 2) {
        object->player.context_animation = 72;
    } else if (object->player.saved_hitpoints == 1) {
        object->player.context_animation = 73;
    }
}

int SetProtocolDroidFallAnim(GAMEOBJECT *object) {
    switch (object->player.saved_hitpoints) {
        case 3:
            return 40;
        case 2:
            return 77;
        case 1:
            return 78;
    }
    return 5;
}

void Animate_PROTOCOL(GAMEOBJECT *object) {
    int falling = 0;
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else if (object->context_target_position != NULL) {
        object->anim_packet.requested_animation = SetProtocolDroidFallAnim(object);
    } else {
        DefaultAnim(object);
        if (object->anim_packet.requested_animation == 5) {
            object->anim_packet.requested_animation = SetProtocolDroidFallAnim(object);
            falling = 1;
        } else {
            switch (object->player.saved_hitpoints) {
                case 1:
                    object->anim_packet.requested_animation = 8;
                    break;
                case 2:
                    object->anim_packet.requested_animation = 20;
                    break;
                case 3:
                    object->anim_packet.requested_animation = 15;
                    break;
                default:
                    object->anim_packet.requested_animation = 1;
                    break;
            }
        }
        if (FUN_00498720(object)) {
            object->anim_packet.requested_animation = 5;
        } else if (!falling && !(object->player.pad->runtime_flags & 2) && object->player.pad->input_magnitude > 0.0f) {
            switch (object->player.saved_hitpoints) {
                case 1:
                    object->anim_packet.requested_animation = 29;
                    break;
                case 2:
                    object->anim_packet.requested_animation = 23;
                    break;
                case 3:
                    object->anim_packet.requested_animation = 3;
                    break;
                default:
                    object->anim_packet.requested_animation = 0;
                    break;
            }
        }
    }
    if (object->anim_packet.requested_animation == 5) {
        object->anim_packet.requested_animation = SetProtocolDroidFallAnim(object);
    }
    UpdateCharacterIdle(object);
    UpdateFallAnimationTimer(object);
}

void Animate_DROID(GAMEOBJECT *object) {
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else if (object->context_target_position != NULL && object->character_model->action_animations[43] != NULL) {
        object->anim_packet.requested_animation = 43;
    } else {
        DefaultAnim(object);
        if (FUN_00498720(object)) {
            object->anim_packet.requested_animation = 5;
        } else if (!(object->player.pad->runtime_flags & 2) && object->player.pad->input_magnitude > 0.0f) {
            if (object->id == 95) {
                MoveAnim_Manage(object, object->player.pad->input_magnitude, !(object->character_data->game_character->flags & 8), 0);
            } else {
                object->anim_packet.requested_animation = object->id == 41 ? 1 : 0;
            }
        }
    }
    UpdateCharacterIdle(object);
    UpdateFallAnimationTimer(object);
    if (object->id == 41) {
        ChatterSfx(object, "Probot_Chat", 0);
    }
}

void Animate_WALKER(GAMEOBJECT *object) {
    GAMEPAD *pad = object->player.pad;
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else {
        object->anim_packet.requested_animation = 1;
        if (!(pad->runtime_flags & 2) && pad->input_magnitude > 0.0f) {
            object->anim_packet.requested_animation = 0;
        }
    }
}

void Animate_TRAININGREMOTE(GAMEOBJECT *object) {
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else if (object->player.character_context == 31 && object->character_model->action_animations[5] != NULL) {
        object->anim_packet.requested_animation = 5;
    } else {
        object->anim_packet.requested_animation = 1;
    }
}

void Animate_CRITTER(GAMEOBJECT *object) {
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else if (object->player.character_context == 31 && object->character_model->action_animations[5] != NULL) {
        object->anim_packet.requested_animation = 5;
    } else {
        DefaultAnim(object);
        if (FUN_00498720(object)) {
            object->anim_packet.requested_animation = 5;
        } else if (object->anim_packet.requested_animation != 5 && !(object->player.pad->runtime_flags & 2) &&
                   object->player.pad->input_magnitude > 0.0f) {
            FUN_0049a380(object);
        }
    }
}

void Animate_BARMAN(GAMEOBJECT *object) {
    object->anim_packet.requested_animation = 1;
    if (!(object->player.pad->runtime_flags & 2) && object->player.pad->input_magnitude > 0.0f) {
        object->anim_packet.requested_animation = 0;
    }
    UpdateCharacterIdle(object);
}

void Animate_ATAT(GAMEOBJECT *object) {
    GAMEPAD *pad = object->player.pad;
    int difference;
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else {
        object->anim_packet.requested_animation = 1;
        if (object->player_controlled && object->character_model->action_animations[15] != NULL) {
            object->anim_packet.requested_animation = 15;
        }
        if (!(pad->runtime_flags & 2) && pad->input_magnitude > 0.0f) {
            object->anim_packet.requested_animation = 0;
        }
    }
    if (object->anim_packet.requested_animation == 1) {
        difference = RotDiff(object->previous_movement_angle, object->movement_angle);
        if (difference < 0 && object->character_model->action_animations[38] != NULL) {
            object->anim_packet.requested_animation = 38;
        } else if (difference > 0 && object->character_model->action_animations[81] != NULL) {
            object->anim_packet.requested_animation = 81;
        }
    }
}

void Animate_DROIDEKA(GAMEOBJECT *object) {
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else {
        DefaultAnim(object);
        if (FUN_00498720(object) || (object->player.character_context == CHARACTER_CONTEXT_NONE && !object->ground_flags)) {
            object->anim_packet.requested_animation = 5;
        } else if (!(object->player.pad->runtime_flags & 2) && object->player.pad->input_magnitude > 0.0f) {
            if (object->player.pad->input_magnitude <=
                (object->character_data->game_character->tiptoe_speed + object->character_data->game_character->walk_speed) * 0.5f) {
                object->anim_packet.requested_animation = 4;
            } else {
                object->anim_packet.requested_animation = 0;
            }
        }
    }
    UpdateFallAnimationTimer(object);
}

void Animate_GEONOSIAN(GAMEOBJECT *object) {
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else {
        DefaultAnim(object);
        if (FUN_00498720(object)) {
            object->anim_packet.requested_animation = 5;
        } else if (object->player.character_context == CHARACTER_CONTEXT_NONE && object->player.jump_variant_state == 1) {
            if (object->player.pad->input_magnitude > 0.0f) {
                object->anim_packet.requested_animation = 37;
            } else {
                object->anim_packet.requested_animation = 15;
            }
        } else if (object->anim_packet.requested_animation != 5 && !(object->player.pad->runtime_flags & 2) &&
                   object->player.pad->input_magnitude > 0.0f) {
            object->anim_packet.requested_animation = 0;
        }
    }
    UpdateCharacterIdle(object);
    UpdateFallAnimationTimer(object);
}

void Animate_GENERAL(GAMEOBJECT *object) {
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else {
        DefaultAnim(object);
        if (object->player.character_context == CONTEXT_JUMP) {
            JumpAnimCode(object);
        } else if (FUN_00498720(object)) {
            object->anim_packet.requested_animation = 5;
        } else if (object->anim_packet.requested_animation != 5) {
            if (!(object->player.pad->runtime_flags & 2) && object->player.pad->input_magnitude > 0.0f) {
                if (object->id == 88 || object->id == 89) {
                    object->anim_packet.requested_animation = 3;
                } else if (object->id == 100) {
                    object->anim_packet.requested_animation = 0;
                } else {
                    MoveAnim_Manage(object, object->player.pad->input_magnitude, !(object->character_data->game_character->flags & 8), 1);
                }
            } else if ((object->player.weapon_out || object->player.weapon_draw_state == 1) &&
                       object->character_model->action_animations[25] != NULL) {
                object->anim_packet.requested_animation = 25;
            }
        }
    }
    UpdateCharacterIdle(object);
    UpdateFallAnimationTimer(object);
}

void Animate_FIGHTER(GAMEOBJECT *object) {
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else {
        object->anim_packet.requested_animation = 1;
    }
}

void Animate_BEAST(GAMEOBJECT *object) {
    GAMEPAD *pad = object->player.pad;
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else {
        DefaultAnim(object);
        if (FUN_00498720(object)) {
            object->anim_packet.requested_animation = 5;
        } else if (object->anim_packet.requested_animation != 5 && !(object->player.pad->runtime_flags & 2) &&
                   pad->input_magnitude > 0.0f) {
            FUN_0049a380(object);
            if (object->anim_packet.requested_animation == 0 && (object->player.flags_e24 & 0x200)) {
                object->anim_packet.requested_animation = 66;
            }
        }
        if (object->anim_packet.requested_animation == 5 && object->character_model->action_animations[5] == NULL) {
            object->anim_packet.requested_animation = 1;
        }
    }
    UpdateCharacterIdle(object);
    UpdateFallAnimationTimer(object);
}

void Animate_CANNON(GAMEOBJECT *object) {
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else if (object->id == 182 || object->id == 183 || object->id == 184 || object->id == 186 || object->id == 198) {
        object->anim_packet.requested_animation = 3;
    } else {
        object->anim_packet.requested_animation = 1;
    }
}

void Animate_WEIRDO(GAMEOBJECT *object) {
    int model;
    if (CInfo[object->player.character_context].flags & 0x10) {
        object->anim_packet.requested_animation = object->player.context_animation;
    } else {
        DefaultAnim(object);
        if (object->player.character_context == CONTEXT_JUMP) {
            JumpAnimCode(object);
        } else if (FUN_00498720(object)) {
            object->anim_packet.requested_animation = 5;
        } else if (object->player.character_context == CHARACTER_CONTEXT_FORCE_PUSH && !(object->player.flags_e20 & 0xb00)) {
            object->anim_packet.requested_animation = object->character_model->action_animations[39] != NULL ? 39 : 11;
        } else if (object->player.character_context == CHARACTER_CONTEXT_FORCE_PUSH || object->player.character_context == 30 ||
                   object->player.character_context == 19 || object->player.character_context == 8) {
            if ((object->player.weapon_out || object->player.weapon_draw_state == 1) &&
                object->character_model->action_animations[39] != NULL) {
                object->anim_packet.requested_animation = 39;
            } else {
                object->anim_packet.requested_animation = 11;
            }
        } else if (object->anim_packet.requested_animation != 5) {
            if (!(object->player.pad->runtime_flags & 2) && object->player.pad->input_magnitude > 0.0f) {
                MoveAnim_Manage(object, object->player.pad->input_magnitude, 1, 1);
            } else if (object->player.weapon_out || object->player.weapon_draw_state == 1) {
                if (object->character_data->game_character->variant == CHARVARIANT_WEIRDO && (object->character_data->model_flags & 0x80)) {
                    if (object->character_model->action_animations[125] != NULL) {
                        object->anim_packet.requested_animation = 125;
                    }
                } else if (object->character_model->action_animations[25] != NULL) {
                    object->anim_packet.requested_animation = 25;
                }
            }
        }
        if (object->character_data->game_character->variant == CHARVARIANT_WEIRDO && (object->character_data->model_flags & 0x80)) {
            switch (object->anim_packet.requested_animation) {
                case 66:
                    object->anim_packet.requested_animation = 121;
                    break;
                case 23:
                    object->anim_packet.requested_animation = 122;
                    break;
            }
        }
    }
    UpdateCharacterIdle(object);
    UpdateFallAnimationTimer(object);
    model = object->character_data->game_character->weapon_model;
    if (model == 33 || model == 35 || model == 37 || model == 39) {
        LightSabreSfxCode(object);
    }
}

extern "C" void Animate_DEFAULT(GAMEOBJECT *object) {
    object->anim_packet.requested_animation = 1;
    if (object->id == 178 && WORLD->level_idx == 176) {
        if (object->player.pad->input_magnitude > 0.0f && object->character_model->action_animations[0] != NULL) {
            object->anim_packet.requested_animation = 0;
        } else if (object->character_model->action_animations[15] != NULL && map_jabbaawake > 0.0f) {
            object->anim_packet.requested_animation = 15;
        }
    }
}

void Disorientate(GAMEOBJECT *object, NUVEC *target) {
    NUVEC velocity;
    NUVEC delta;
    float speed;
    float fraction;
    int seconds = (int)object->player.context_timer;
    if (seconds % 2 == 0 && object->player.last_countdown_second != (float)seconds) {
        object->player.last_countdown_second = (float)seconds;
        disorientAxis = 0;
        do {
            if (NuFloatRand(&GAMERAND) < 0.5f) {
                disorientAxis |= 1;
            }
            if (NuFloatRand(&GAMERAND) < 0.5f) {
                disorientAxis |= 2;
            }
            if (NuFloatRand(&GAMERAND) < 0.5f) {
                disorientAxis |= 4;
            }
        } while (!(disorientAxis & 5));
    }
    if (disorientAxis & 1) {
        object->pitch_angle = SeekRot(object->pitch_angle, object->pitch_angle + 0x4000, 3.0f);
    }
    if (disorientAxis & 2) {
        object->movement_angle = SeekRot(object->movement_angle, object->movement_angle + 0x4000, 3.0f);
    }
    if (disorientAxis & 4) {
        object->roll_angle = SeekRot(object->roll_angle, object->roll_angle + 0x4000, 3.0f);
    }
    speed = 75.0f / (NuVecDistSqr(&object->collision_position, &object->player.external_force, &delta) / 6.0f + 1.0f);
    fraction = 1.0f / ((delta.x + 0.01f) / (delta.z + 0.01f));
    velocity.x = (1.0f - fraction) * speed;
    velocity.y = 0.0f;
    velocity.z = fraction * speed;
    if (velocity.x > 100.0f) {
        velocity.x = 100.0f;
    } else if (velocity.z > 100.0f) {
        velocity.z = 100.0f;
    }
    if ((delta.x < 0.0f && velocity.x > 0.0f) || (delta.x > 0.0f && velocity.x < 0.0f)) {
        velocity.x = -velocity.x;
    }
    if ((delta.z < 0.0f && velocity.z > 0.0f) || (delta.z > 0.0f && velocity.z < 0.0f)) {
        velocity.z = -velocity.z;
    }
    object->movement_direction = velocity;
}

extern "C" void DisorientateCode(GAMEOBJECT *object, NUVEC *target, float distance) {
    if (target != NULL) {
        if (object->player.character_context != 66) {
            object->player.context_timer = 0.0f;
        }
        object->player.character_context = 66;
        object->player.external_force = *target;
    }
    if (object->player.character_context == 66) {
        Disorientate(object, &object->player.external_force);
        object->player.context_timer += FRAMETIME;
        if (NuVecDistSqr(&object->collision_position, &object->player.external_force, NULL) > distance * 1.5f &&
            object->player.context_timer > 3.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            StartTurn(object);
        }
    }
}

extern "C" void FUN_0049c400(GAMEOBJECT *object) {
    NUVEC delta;
    NUCOLOUR3 colour;
    NUVEC middle;
    GIZFORCEBLOWUP *blowup;
    float distance;
    if (WORLD->level_idx == 155 && object->player.dynamic_light_id != -1) {
        blowup = FUN_004741d0(object);
        if (blowup != NULL) {
            rtlDynamicEnable(object->player.dynamic_light_id, 1);
            distance = NuVecDist(&blowup->force->position, &object->collision_position, &delta) * 0.5f;
            rtlDynamicSetRadii(object->player.dynamic_light_id, distance, distance + 5.0f);
            qrand();
            colour.r = 0.0f;
            colour.b = colour.g = qrand() < 0x8000 ? 2.0f : 0.25f;
            rtlDynamicSetColours(object->player.dynamic_light_id, &colour, NULL);
            middle.x = delta.x * 0.5f + object->collision_position.x;
            middle.y = delta.y * 0.5f + object->collision_position.y;
            middle.z = delta.z * 0.5f + object->collision_position.z;
            rtlDynamicSetPos(object->player.dynamic_light_id, &middle);
            distance = NuVecDist(&object->collision_position, &blowup->force->position, &delta);
            NuLgtLaser(testlaser_type, testlaser_sizew, testlaser_sizel, testlaser_sizewab, &blowup->force->position, &delta, 0xff808040,
                       testlaser_endw, distance);
            NewRumble(object->player.pad->bound_pad, 0.3f * (qrand() * (1.0f / 65535.0f)));
            if (qrand() < 0x1000) {
                NewBuzzFrames(object->player.pad->bound_pad, 1);
            }
            GameCam_NewShake(GameCam, 1.0f, 1.0f, 1.0f);
            PlaySfx("ForceLightningLp", &object->collision_position);
            DisorientateCode(object, &blowup->force->position, 225.0f);
        }
    }
}

/* The player that this one can become: the nearest behind it. */
static int FUN_0049c600(GAMEOBJECT *object) {
    NUVEC delta;
    float nearest = 1000000000.0f;
    float distance;
    int best = -1;
    int i;
    for (i = 0; i < 8; i++) {
        if (Player[i] != NULL && Player[i]->flags_1fc_bit_0 && Player[i]->character && Player[i] != object && !Player[i]->dead &&
            !Player[i]->tag_disabled && (!(Player[i]->flags_ef0 & 0x40000000) || object->id == 153) &&
            Player[i]->player.character_context != CHARACTER_CONTEXT_DEACTIVATED &&
            Player[i]->player.character_context != CONTEXT_FLATTEN) {
            distance = NuVecDistSqr(&object->position, &Player[i]->position, &delta);
            if (distance < nearest) {
                if (object->player.character_context == CHARACTER_CONTEXT_DEACTIVATED) {
                    if (!(distance < 1.44f)) {
                        continue;
                    }
                } else {
                    if (!(distance < 0.48999998f)) {
                        continue;
                    }
                    NuVecRotateY(&delta, &delta, -object->movement_angle);
                    if (!(delta.z < 0.0f)) {
                        continue;
                    }
                }
                best = i;
                nearest = distance;
            }
        }
    }
    return best;
}

/* The same among all characters. */
static GAMEOBJECT *FUN_0049c730(GAMEOBJECT *object) {
    NUVEC delta;
    GAMEOBJECT *other;
    GAMEOBJECT *best = NULL;
    float nearest = 1000000000.0f;
    float distance;
    int i;
    for (i = 0, other = Obj; i < HIGHGAMEOBJECT; i++, other++) {
        if (other != NULL && other->flags_1fc_bit_0 && other->character && other != object && !other->dead && !other->tag_disabled &&
            other->player.character_context != CHARACTER_CONTEXT_DEACTIVATED && other->id != 161) {
            distance = NuVecDistSqr(&object->position, &other->position, &delta);
            if (distance < nearest) {
                if (object->player.character_context == CHARACTER_CONTEXT_DEACTIVATED) {
                    if (!(distance < 1.44f)) {
                        continue;
                    }
                } else {
                    if (!(distance < 0.48999998f)) {
                        continue;
                    }
                    NuVecRotateY(&delta, &delta, -object->movement_angle);
                    if (!(delta.z < 0.0f)) {
                        continue;
                    }
                }
                best = other;
                nearest = distance;
            }
        }
    }
    return best;
}

extern "C" void TagCheck(GAMEOBJECT *object) {
    NUVEC position;
    GAMEOBJECT *other;
    GAMEMESSAGE *message;
    int first;
    int second;
    if (object->player.flags_e24 & 0x80) {
        object->player.hud_icon_timer = 0.0f;
        object->flags_ef0 &= ~0x30000;
        object->camera_blocked_time = 0.0f;
        return;
    }
    if (WORLD->level_idx == 4 && LevGizObst[1] != NULL && !Obstacle_AtStart(LevGizObst[1]) && !Obstacle_Finished(LevGizObst[1])) {
        return;
    }
    if (object->player_index == -1) {
        return;
    }
    object->player.tag_player_index = -1;
    if (object->player_controlled && !object->dead && object->player.character_context != CHARACTER_CONTEXT_BEEN_TAKEN_OVER &&
        object->player.character_context != CONTEXT_EATEN && !object->ai_controlled && object->player.unknown_5fc <= 0.0f) {
        if (VehicleArea) {
            if (object->player.pad->buttons_pressed & 0x10) {
                object->player.hud_icon_timer = 2.0f;
            }
        } else if (object->player.pad->buttons_pressed & 0x10) {
            other = NULL;
            if (CUTSKIPLOCK) {
                object->player.hud_icon_timer = 2.0f;
                object->player.input_toggle_hold_time = TOGGLEHOLDTIME;
            } else if (WORLD->level_idx != 176) {
                if (object->player.character_context == CHARACTER_CONTEXT_NONE ||
                    object->player.character_context == CHARACTER_CONTEXT_DEACTIVATED ||
                    (CInfo[object->player.character_context].flags & 4)) {
                    object->player.tag_player_index = FUN_0049c600(object);
                } else {
                    object->player.tag_player_index = -1;
                }
                if (object->player.tag_player_index >= 0) {
                    other = Player[object->player.tag_player_index];
                }
            } else {
                if (object->player.character_context == CHARACTER_CONTEXT_NONE || (CInfo[object->player.character_context].flags & 4)) {
                    other = FUN_0049c730(object);
                    if (other != NULL && (other->id == 164 || other->id == 197)) {
                        PlaySfx("MenuNoEntry", &object->collision_position);
                        NewRumble(object->player.pad->bound_pad, 0.5f);
                        if (AIScriptSetBaseScriptStateByName(&other->ai_packet.processor, "MapRunAway")) {
                            AIScriptProcess(WORLD->ai_sys, (APIOBJECT *)other, &other->ai_packet, &other->ai_packet.processor, FRAMETIME);
                        }
                        other = NULL;
                    }
                }
            }
            if (other != NULL) {
                if (other->flags_ef0 & 0x40000000) {
                    TakeOver2GetIn(other, object);
                } else if (object->player_controlled && other->player_controlled) {
                    if (player_tag_timer > 0.0f && player_tag_to == object && player_tag_from == other) {
                        do_player_tag = 1;
                    } else {
                        player_tag_to = other;
                        player_tag_from = object;
                        player_tag_timer = 1.0f;
                    }
                } else if (TagCode(object, other, 0)) {
                    PlaySfx("SwChar", &object->collision_position);
                    GameCam_Blend(GameCam, 0.5f, 0.0f, 1);
                    if (Player[1] != NULL) {
                        second = Player[1]->id;
                    } else {
                        second = -1;
                    }
                    if (Player[0] != NULL) {
                        first = Player[0]->id;
                    } else {
                        first = -1;
                    }
                    RememberPlayerIDs(0, first, second);
                    NewTransfer(object, other);
                }
            } else if (object->player.takeover_source == NULL) {
                object->player.hud_icon_timer = 2.0f;
            }
        }
    }
    if (!VehicleArea && Fade == -0.1f && object->player_controlled &&
        ((object->flags_ef0 & 0x20000) ||
         (object->player.hud_icon_timer > 0.0f &&
          (object->player.hud_icon_timer >= 2.0f || NuFmod(object->player.hud_icon_timer, 0.4f) >= 0.2f)))) {
        position.x = object->collision_position.x;
        position.y = object->collision_max.y + 0.1f;
        position.z = object->collision_position.z;
        gamemsg_i_obj = apicharsys->char_data[object->id].icon_model;
        gamemsg_panel_zadjust = 0.0f;
        if (object->player_index == 1) {
            gamemsg_panel_zadjust = 0.002f;
        }
        message = AddGameMessage(NULL, &position, ICONSIZE + ICONSIZE, NULL, 0.0f, 0, 0, 0, 0x87, 0.0f);
        if (message != NULL) {
            message->id = 6;
        }
        gamemsg_i_obj = object->player_index == 0 ? 455 : 453;
        gamemsg_panel_zadjust = 0.0f;
        if (object->player_index == 1) {
            gamemsg_panel_zadjust = 0.002f;
        }
        message = AddGameMessage(NULL, &position, ICONSIZE + ICONSIZE, NULL, 0.0f, 0, 0, 0, 0x87, 0.0f);
        if (message != NULL) {
            message->id = 6;
        }
        gamemsg_i_obj = object->player_index == 0 ? 456 : 454;
        gamemsg_panel_zadjust = 0.0f;
        if (object->player_index == 1) {
            gamemsg_panel_zadjust = 0.002f;
        }
        message = AddGameMessage(NULL, &position, ICONSIZE + ICONSIZE, NULL, 0.0f, 0, 0, 0, 0x87, 0.0f);
        if (message != NULL) {
            message->id = 6;
        }
    }
}

extern "C" void ShoveObjectSysReset(void) {
    shovesys.count = 0;
}

extern "C" void AddShoveObject(NUHSPECIAL *special, u16 platform) {
    NUMTX *matrix;
    if (shovesys.count < 16) {
        shovesys.objects[shovesys.count].special = special;
        shovesys.objects[shovesys.count].platform = platform;
        NuSpecialGetRadius(special, &shovesys.objects[shovesys.count].position, &shovesys.objects[shovesys.count].radius);
        matrix = NuSpecialGetDrawMtx(special);
        NuVecMtxTransform(&shovesys.objects[shovesys.count].position, &shovesys.objects[shovesys.count].position, matrix);
        shovesys.count++;
    }
}

extern "C" void ShoveSystemCheckGameObject(GAMEOBJECT *object) {
    NUVEC point;
    NUVEC offset;
    NUVEC maximum;
    NUVEC minimum;
    SHOVEOBJECT *shove;
    NUMTX *matrix;
    float deepest = 0.0f;
    float range;
    float speed;
    float depth;
    float distance;
    int i;
    if (object->portal_flags & APIOBJECT_IGNORE_SHOVE_SYSTEM) {
        return;
    }
    for (i = 0, shove = shovesys.objects; i < shovesys.count; i++, shove++) {
        if (shove->platform == object->supporting_platform_id && object->contact_normal.y > 0.707f) {
            continue;
        }
        distance = object->collision_position.x - shove->position.x;
        depth = MoveFabs(distance);
        range = shove->radius + object->bounds_radius + shove_extra;
        if (depth < range && MoveFabs(object->collision_position.z - shove->position.z) < range &&
            object->collision_min.y < shove->position.y + shove->radius) {
            matrix = NuSpecialGetDrawMtx(shove->special);
            NuSpecialGetBounds(shove->special, &minimum, &maximum);
            if (BoundingBoxToLine(&minimum, &maximum, matrix, &object->collision_min, &object->collision_max,
                                  shove_extra + object->bounds_radius, &point)) {
                if (point.x == 0.0f && point.y == 0.0f && point.z == 0.0f) {
                    point = object->collision_position;
                } else {
                    NuVecMtxTransform(&point, &point, matrix);
                }
                offset.x = point.x - shove->position.x;
                offset.z = point.z - shove->position.z;
                if (offset.x == 0.0f && offset.z == 0.0f) {
                    object->movement_direction.x = shovemom;
                    object->movement_direction.z = 0.0f;
                    object->excluded_platform_id = shove->platform;
                    return;
                }
                distance = NuFsqrt(offset.x * offset.x + offset.z * offset.z);
                depth = shove_extra + shove->radius - distance;
                if (depth > deepest) {
                    deepest = depth;
                    if (depth > shovemax) {
                        depth = shovemax;
                    }
                    speed = depth * shovemom;
                    speed /= shovemax;
                    distance = 1.0f / distance;
                    object->movement_direction.x = speed * offset.x * distance;
                    object->movement_direction.z = speed * offset.z * distance;
                    object->excluded_platform_id = shove->platform;
                }
            }
        }
    }
}

extern "C" int MovingBackwards(GAMEOBJECT *object) {
    int difference;
    if (object->player.pad->operator_data != NULL && object->player.pad->input_magnitude != 0.0f) {
        difference = RotDiff(object->player.pad->input_angle + GameCam->heading, object->movement_angle);
        if (difference < -0x4000 || difference > 0x4000) {
            return 1;
        }
    }
    return 0;
}

extern "C" void PushAway(NUVEC *position, float radius, NUVEC *minimum, NUVEC *maximum, GAMEOBJECT *object, GAMEOBJECT *excluded,
                         float speed_multiplier, int flags) {
    NUVEC bounds_minimum;
    NUVEC bounds_maximum;
    NUVEC target;
    float reach;
    float x;
    float z;
    float speed;
    u16 angle;
    int count;
    int i;
    if (object == NULL) {
        object = Obj;
        count = HIGHGAMEOBJECT;
    } else {
        count = 1;
    }
    if (minimum == NULL || maximum == NULL) {
        bounds_minimum.x = position->x - radius;
        bounds_minimum.y = position->y - radius;
        bounds_minimum.z = position->z - radius;
        bounds_maximum.x = position->x + radius;
        bounds_maximum.y = position->y + radius;
        bounds_maximum.z = position->z + radius;
        minimum = &bounds_minimum;
        maximum = &bounds_maximum;
    }
    for (i = 0; i < count; i++, object++) {
        if (object == excluded || !object->flags_1fc_bit_0 || !object->character || object->dead || (object->player.flags_e20 & 0x40) ||
            ((flags & 2) && !object->ground_flags) || object->player.character_context == CONTEXT_EATEN ||
            object->player.character_context == CHARACTER_CONTEXT_GET_IN ||
            object->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER || object->player.character_context == CONTEXT_ZIP_UP ||
            object->player.character_context == CONTEXT_SLIDE || (object->character_data->game_character->flags & CHARACTER_GAME_GHOST) ||
            minimum->x > object->collision_max.x || maximum->x < object->collision_min.x || minimum->z > object->collision_max.z ||
            maximum->z < object->collision_min.z ||
            ((flags & 1) && (minimum->y > object->collision_max.y || maximum->y < object->collision_min.y))) {
            continue;
        }
        reach = radius + object->bounds_radius;
        x = object->position.x - position->x;
        z = object->position.z - position->z;
        if (x * x + z * z < reach * reach) {
            if (x == 0.0f && z == 0.0f) {
                angle = qrand();
            } else {
                angle = NuAtan2D(x, z);
            }
            speed = speed_multiplier * object->character_data->game_character->run_speed;
            if (speed < 1.0f) {
                speed = 1.0f;
            } else if (speed > 3.0f) {
                speed = 3.0f;
            }
            target.x = speed * NU_SIN_LUT(angle);
            target.z = speed * NU_COS_LUT(angle);
            object->velocity.x = SeekValF(object->velocity.x, target.x, 10.0f);
            object->velocity.z = SeekValF(object->velocity.z, target.z, 10.0f);
        }
    }
}

extern "C" void ApplyGravity(GAMEOBJECT *object, float *gravity, float hover_height, float seek_rate, float *ground_height) {
    float extra_hover_offset = applygravity_extrahoveroffset;
    int hover_mode;
    int hold_jump;
    float height;
    float offset;
    float origin_height;
    float previous_velocity;
    GAMEOBJECT *target;
    int flags;
    hover_mode = 0;
    applygravity_extrahoveroffset = 0.0f;
    if (object->movement_spline_position.spline != NULL || object->move_override != NULL) {
        return;
    }
    flags = object->flags_1fc_word;
    if ((flags & 4) || (object->portal_flags & 0x10000000) || object->player.character_context == 45) {
        return;
    }
    if ((object->player.flags_e20 & 0x40) || (!(object->character_data->model_flags & 0x2000) &&
                                              (object->player.character_context == 36 || object->player.character_context == 37))) {
        object->velocity.y = 0.0f;
        return;
    }
    if (object->player.character_context == 31) {
        hover_height = FORCEFROZENHEIGHT;
        seek_rate = 8.0f;
    } else if (object->player.character_context == 35) {
        hover_height = PUSHEDBACKHEIGHT;
        seek_rate = 8.0f;
    } else if (object->player.character_context == 68) {
        hover_height = ZAPPEDBYFLOORHEIGHT;
        seek_rate = 8.0f;
    } else if (object->player.character_context == 29) {
        target = object->player.force_target;
        if (target != NULL && (target->player.flags_e20 & 0x100) && !(target->player.flags_e20 & 0x800) &&
            (!(target->player.flags_e20 & 0x200) || !(object->character_data->game_character->flags & 0x4000))) {
            height = target->lower_position.y;
            ground_height = &height;
            hover_height = target->upper_position.y - target->lower_position.y;
            seek_rate = 8.0f;
        }
    }
    if (object->gravity_height != 1.0e9f) {
        hover_height = object->gravity_height;
    }
    if (hover_height != 0.0f && object->player.fall_recovery_timer > 0.0f) {
        if (object->character_data->game_character->variant == 1 && (flags & 0x80)) {
            if (object->player.fall_recovery_timer > 0.0f && object->player.fall_hover_height != NO_FLOOR) {
                hover_mode = 2;
                if (object->player.fall_recovery_timer >= 0.6f) {
                    object->player.fall_hover_height -= FRAMETIME * 3.0f;
                }
            }
        } else {
            hover_height -= object->player.fall_recovery_timer * 0.5f;
        }
    }
    if (object->player.character_context == 17 || object->player.character_context == CONTEXT_TUBE) {
        return;
    }
    if (object->player.character_context != 52) {
        if ((object->ground_flags & 1) && !object->contact_count && object->velocity.y == 0.0f &&
            object->surface_normal.y > NU_COS_LUT(0x38e)) {
            object->ground_flags &= ~1;
        }
        if (hover_height == 0.0f && (object->ground_flags & 1)) {
            object->velocity.y = 0.0f;
            return;
        }
    }
    hold_jump = 0;
    if (gravity != NULL) {
        height = *gravity;
    } else {
        if (hover_height != 0.0f && object->floor_height != NO_FLOOR) {
            if (object->player.character_context != 44) {
                if (hover_mode == 2) {
                    object->player.terrain_origin_floor_offset = 0.0f;
                    height =
                        (object->position.y - object->player.fall_hover_height) * object->character_data->game_character->gravity * 0.333f;
                    object->velocity.y = SeekValF(object->velocity.y, height, seek_rate);
                    return;
                }
                if (object->ground_layer == 7) {
                    GetVehicleHoverHeight(object, &height);
                    height = object->water_height + height;
                    if (object->gravity_height != 1.0e9f) {
                        height += object->gravity_height;
                    }
                    offset = VehicleTurnOrLoopOffset(object) + height;
                    height = LukeAppGravHack && !object->model_draw_result && !(FRAMETIME < 1.0f / 60.0f)
                                 ? (object->collision_position.y - offset) * object->character_data->game_character->gravity /
                                       (FRAMETIME * 180.0f)
                                 : (object->collision_position.y - offset) * object->character_data->game_character->gravity * 0.333f;
                    object->velocity.y = SeekValF(object->velocity.y, height, seek_rate);
                    return;
                }
                if (ground_height != NULL && *ground_height != NO_FLOOR) {
                    height = *ground_height;
                } else {
                    height = object->floor_height;
                }
                if (object->water_height != NO_FLOOR && object->water_height > height && object->ground_layer != 5) {
                    height = object->water_height;
                }
                offset = VehicleTurnOrLoopOffset(object);
                height += extra_hover_offset;
                height += offset;
                hover_height += offset;
                origin_height = object->collision_origin.y;
                if (!(GamePlayTimer.time_elapsed >= 1.0f) || !(origin_height > hover_height * 5.0f + height)) {
                    object->player.terrain_origin_floor_offset = hover_height;
                    height = LukeAppGravHack && !object->model_draw_result && !(FRAMETIME < 1.0f / 60.0f)
                                 ? (origin_height - (height + hover_height)) * object->character_data->game_character->gravity /
                                       (FRAMETIME * 180.0f)
                                 : (origin_height - (height + hover_height)) * object->character_data->game_character->gravity * 0.333f;
                    object->velocity.y = SeekValF(object->velocity.y, height, seek_rate);
                    return;
                }
            }
        } else if (object->player.character_context == 0 && object->player.action_movement_state == 3) {
            height = object->character_data->game_character->lunge_gravity;
            goto check_fall;
        } else if (object->player.character_context == 0 && object->player.action_movement_state == 4) {
            height = object->character_data->game_character->slam_gravity;
            goto check_fall;
        } else if (object->player.character_context == 0 && object->player.action_movement_state == 5) {
            if (object->floor_surface == 26) {
                object->player.jump_variant_state = 3;
            } else if (object->player.pad->buttons_held & 0x40) {
                if (object->player.jump_variant_state == 3) {
                    height = -1.0f;
                    goto check_fall;
                }
                if (object->player.jump_variant_state == 2) {
                    object->velocity.y = 0.0f;
                    return;
                }
                hold_jump = 1;
                goto default_gravity;
            }
            if (object->player.jump_variant_state == 2) {
                object->player.jump_variant_state = 3;
            }
            object->player.unknown_5b8[0] = 0.0f;
        }
    default_gravity:
        height = object->character_data->game_character->gravity;
        if (object->player.character_context == 44) {
            if (object->player.wall_run_state == 3) {
                height = -height;
            } else if (object->player.wall_run_state == 2) {
                height = MUDGRAVITY;
            }
        }
    check_fall:
        if ((!object->ground_flags && object->contact_count && object->contact_position.y < object->collision_position.y &&
             !object->anim_packet.blending && object->character_model->action_animations[object->anim_packet.animation_index] &&
             FUN_004891d0(object->anim_packet.animation_index)) ||
            FUN_00489040(object)) {
            height += height;
            if (height > -5.0f) {
                height = -5.0f;
            }
        }
    }
    previous_velocity = object->velocity.y;
    if (!object->ground_flags || object->ground_flags == 2 || object->id == 49) {
        object->velocity.y += FRAMETIME * height;
    }
    if (hold_jump && previous_velocity > 0.0f && object->velocity.y <= 0.0f) {
        if (object->character_data->game_character->jump_hold_duration > 0.0f) {
            object->velocity.y = 0.0f;
            object->player.unknown_5b8[0] = object->character_data->game_character->jump_hold_duration;
            if (!(object->flags_1fc & 0x80)) {
                object->player.unknown_5b8[0] *= 1.5f;
            }
            object->player.jump_variant_state = 2;
        } else {
            object->player.jump_variant_state = 3;
        }
    }
}

// Filler: takes values and leaves no code
static void ValuesUsed(const void *values, ...) {
}

extern "C" void MovePlayer_DIRECTIONAL(GAMEOBJECT *object) {
    GAMEPAD *pad = object->player.pad;
    int animation;
    GAMEOBJECT *vehicle;
    u16 input_angle;
    u16 angle;
    u16 pitch;
    u16 roll;
    NUVEC position;
    NUVEC *focus;
    NUVEC seek;
    float speed;
    float scale;
    float distance;
    float stop_frame;
    float *frame;
    float animation_speed;
    float velocity;
    float target;
    int direct;
    int lean;
    int count;
    int effect;
    int armed;

    animation = CurrentAnim(&object->anim_packet);
    if ((object->player.flags_e20 & 0x40) && object->player.character_context != CONTEXT_DROP_IN &&
        object->player.character_context != CONTEXT_DROP_OUT) {
        MoveInactiveVehicle(object, 0, &vehicle);
        if (vehicle != NULL) {
            object->facing_angle = object->movement_facing_angle = object->movement_angle = vehicle->movement_angle;
            object->velocity = vehicle->velocity;
            object->player.speed_boost = vehicle->player.speed_boost;
            object->player.movement_lean_angle = 0;
            object->player.tertiary_lean_angle = 0;
            object->player.secondary_lean_angle = 0;
            object->roll_angle = 0;
            object->pitch_angle = 0;
        }
        return;
    }
    object->player.flags_e24 &= ~4;
    if (MovingBackwards(object) || (object->flags_ef0 & 0x1000)) {
        object->flags_ef0 |= 0x800;
    }
    if (object->player.character_context == CONTEXT_ZIP_DOWN) {
        if (object->ground_flags) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        } else {
            PlaySfx("GrapWindLp", &object->collision_position);
        }
    }
    speed = 8.0f;
    input_angle = GetInputAngle(object, pad);
    object->player.unknown_e20_30 = 1;
    object->player.unknown_660 = input_angle;
    if (object->player.delayed_turn_timer > 0.0f) {
        if (pad->input_magnitude > 0.0f) {
            object->player.unknown_65c = input_angle;
        }
        object->player.delayed_turn_timer -= FRAMETIME;
        if (object->player.delayed_turn_timer <= 0.0f) {
            object->movement_facing_angle = object->player.unknown_65c;
        }
    } else if (object->character_model != NULL && object->character_model->action_animations[12] != NULL &&
               (object->player.character_context == CHARACTER_CONTEXT_NONE || object->player.character_context == CONTEXT_FALL_LAND) &&
               pad->input_magnitude > 0.0f) {
        if (abs(RotDiff(object->movement_facing_angle, input_angle)) > 0x6aaa) {
            object->player.delayed_turn_timer = 0.2f;
            object->player.unknown_65c = input_angle;
        }
    }
    if (object->player.character_context == CONTEXT_SLIDE && (object->character_data->game_character->flags & 0x200)) {
        object->movement_mode = 2;
    } else if ((object->character_data->model_flags & 0x100100) == 0x100000) {
        object->movement_mode = 0;
        if (object->player.character_context == CONTEXT_ZIP_UP) {
            pitch = object->player.unknown_662;
            if (object->player.attached_zipup != NULL && (object->player.attached_zipup->flags & 1)) {
                pitch -= (object->player.context_timer * (1.0f / 1.5f)) * object->player.attached_zipup->swing_angle;
            }
        } else {
            pitch = 0;
        }
        object->pitch_angle = SeekRot(object->pitch_angle, pitch, 8.0f);
        object->roll_angle = SeekRot(object->roll_angle, 0, 8.0f);
    } else if (object->id == 130 || object->id == 159) {
        object->movement_mode = 2;
        if (pad->input_magnitude > 0.0f) {
            NuVecRotateX(&position, &v010, (int)(pad->input_magnitude / object->character_data->game_character->run_speed * 2730.0f));
            NuVecRotateY(&position, &position, input_angle);
            FindAnglesZX(&position, &pitch, &roll);
        } else {
            roll = 0;
            pitch = 0;
        }
        object->pitch_angle = SeekRot(object->pitch_angle, pitch, 8.0f);
        object->roll_angle = SeekRot(object->roll_angle, roll, 8.0f);
    }

    if (CInfo[object->player.character_context].flags & 0x40) {
        if (object->velocity.x != 0.0f || object->velocity.z != 0.0f) {
            object->movement_facing_angle = NuAtan2D(object->velocity.x, object->velocity.z);
        }
    } else if (object->id == 130 || object->id == 159) {
        if (WORLD->grabber != NULL) {
            focus = Grabber_GetGrabPos(WORLD->grabber, NULL);
            object->movement_facing_angle = NuAtan2D(focus->x - object->collision_position.x, focus->z - object->collision_position.z);
        }
    } else if (object->player.character_context != CONTEXT_FLATTEN && object->player.character_context != 22 &&
               object->player.character_context != 15 && object->player.character_context != CONTEXT_FORCE_THROW &&
               object->player.character_context != CONTEXT_BIG_JUMP && object->player.character_context != CONTEXT_GET_IN &&
               object->player.character_context != 24 && object->player.character_context != 67 &&
               object->player.character_context != CHARACTER_CONTEXT_INTERFACE &&
               (object->player.character_context != CONTEXT_JUMP || object->player.action_movement_state != 6) &&
               object->player.character_context != CONTEXT_ZIP_UP &&
               (object->player.character_context != 42 || object->character_model->action_animations[89] != NULL) &&
               ((object->flags_ef0 & 0x400000) || CurrentAnim(&object->anim_packet) != 5) &&
               object->player.character_context != CONTEXT_ZIP_DOWN) {
        if (object->player.character_context == 23 || object->player.character_context == CONTEXT_FORCE_PUSH ||
            object->player.character_context == CONTEXT_FORCE_PUSHED) {
            FaceOpponent(object, NULL);
        } else if (object->player.character_context == 35) {
            if (ForceBackPos != NULL) {
                FaceOpponent(object, ForceBackPos);
            }
        } else if (object->player.character_context == CONTEXT_FORCE_DEFLECT) {
            if (object->player.force_part != NULL && object->player.force_part->active) {
                object->movement_facing_angle = NuAtan2D(object->player.force_part->mtx._30 - object->collision_position.x,
                                                         object->player.force_part->mtx._32 - object->collision_position.z);
            }
        } else if (object->player.character_context == 8) {
            object->movement_facing_angle = object->player.force_heading;
        } else if (object->player.character_context == 46) {
            GetBuildItPlayerPos(object, NULL, &position);
            if (object->player.buildit != NULL && (object->player.buildit->flags & 0x20)) {
                BuildItPushAwayFromStart(object, object->player.buildit);
            }
            object->movement_facing_angle = NuAtan2D(position.x - object->position.x, position.z - object->position.z);
        } else if (object->player.character_context == CONTEXT_SWIPE && !object->player.unknown_e20_25) {
            if (FaceOpponent(object, NULL)) {
                object->movement_facing_angle += 0x8000;
            }
        } else if (object->player.character_context == CONTEXT_SLIDE) {
            if (object->velocity.x != 0.0f || object->velocity.z != 0.0f) {
                object->movement_facing_angle = NuAtan2D(object->velocity.x, object->velocity.z);
            }
        } else if (object->player.character_context == CONTEXT_ATTACK) {
            if (!(object->player.flags_e20 & 0x300000)) {
                FaceOpponent(object, NULL);
            }
        } else if (object->player.character_context == CONTEXT_FORCE) {
            if (object->player.context_animation != 102) {
                FaceOpponent(object, NULL);
            }
        } else if (object->player.character_context == 40 || object->player.character_context == 41) {
            SetPushAngle(object);
        } else if (object->player.character_context == CONTEXT_SHOOT &&
                   (object->player.context_animation == 92 || object->player.context_animation == 93 ||
                    object->player.context_animation == 94)) {
            object->movement_facing_angle = NuAtan2D(object->player.attack_target_position.x - object->position.x,
                                                     object->player.attack_target_position.z - object->position.z);
            if (object->player.context_animation == 92) {
                object->movement_facing_angle += 0x4000;
            } else if (object->player.context_animation == 93) {
                object->movement_facing_angle -= 0x4000;
            } else {
                object->movement_facing_angle += 0x8000;
            }
        } else if (object->player.character_context == CONTEXT_BLOCK) {
            if (!object->player.block_latch) {
                focus = NULL;
                if (object->player.blocked_bolt != NULL) {
                    if (object->player.blocked_bolt->active) {
                        focus = &object->player.blocked_bolt->position;
                    }
                } else if (object->player.block_attacker != NULL) {
                    if ((object->player.block_attacker->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) &&
                        !object->player.block_attacker->dead) {
                        focus = &object->player.block_attacker->position;
                    }
                } else if (object->player.blocked_part != NULL) {
                    if (object->player.blocked_part->active) {
                        focus = (NUVEC *)&object->player.blocked_part->mtx._30;
                    }
                }
                if (focus != NULL) {
                    object->movement_facing_angle = NuAtan2D(focus->x - object->position.x, focus->z - object->position.z);
                }
            }
        } else if (object->player.character_context == CONTEXT_HOLD) {
            focus = NULL;
            if (object->player.incoming_bolt != NULL) {
                if (object->player.incoming_bolt->active) {
                    focus = &object->player.incoming_bolt->position;
                }
            } else if (object->player.incoming_melee != NULL) {
                if ((object->player.incoming_melee->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) && !object->player.incoming_melee->dead) {
                    focus = &object->player.incoming_melee->position;
                }
            } else if (object->player.incoming_part != NULL) {
                if (object->player.incoming_part->active) {
                    focus = (NUVEC *)&object->player.incoming_part->mtx._30;
                }
            }
            if (focus != NULL) {
                object->movement_facing_angle = NuAtan2D(focus->x - object->position.x, focus->z - object->position.z);
            }
        } else if (object->player.character_context == CONTEXT_DODGE && object->player.context_animation != 90) {
            FaceOpponent(object, NULL);
        } else if (object->player.character_context == CONTEXT_JUMP && object->player.action_movement_state == 3) {
            FaceOpponent(object, NULL);
        } else if (object->context_target_position != NULL) {
            FaceOpponent(object, object->context_target_position);
            object->movement_facing_angle += 0x8000;
        } else if (pad->operator_data != NULL && !(CInfo[object->player.character_context].flags & 1)) {
            focus = pad->operator_data;
            object->movement_facing_angle = NuAtan2D(focus->x - object->position.x, focus->z - object->position.z);
        } else if (object->player_index != -1 && object->player_index == BonusWinner) {
            object->movement_facing_angle = NuAtan2D(GameCam->position.x - object->position.x, GameCam->position.z - object->position.z);
        } else if (pad->input_magnitude > 0.0f && !(CInfo[object->player.character_context].flags & 1) &&
                   object->player.delayed_turn_timer <= 0.0f && object->player.character_context != CONTEXT_JETPACK_UP &&
                   !(object->flags_ef4 & 0x40) &&
                   (object->player.character_context != CONTEXT_JUMP || object->player.action_movement_state == 0 ||
                    object->player.action_movement_state == 5 || object->player.action_movement_state == 7)) {
            if ((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) || object->player.character_context != CHARACTER_CONTEXT_NONE ||
                object->ground_flags || !FUN_004891d0(CurrentAnim(&object->anim_packet))) {
                object->movement_facing_angle = input_angle;
            }
        }
    }

    if (object->player.character_context == CONTEXT_SLIDE || (object->flags_ef0 & 0x80)) {
        direct = 1;
    } else if (object->player.character_context >= CONTEXT_SLIDE && object->player.character_context <= CONTEXT_SLIDE) {
        // Filler: this branch, never taken, makes the function exact; nothing shows what the original had here
        direct = 0;
    } else {
        direct = 0;
    }
    if (object->player.character_context != CONTEXT_FORCE_PUSHED && object->player.character_context != CONTEXT_SLIDE) {
        speed = object->character_data->game_character->turn_rate * 8.0f;
        if (object->id == 42 && WORLD->level_idx == 140) {
            speed += speed;
        }
    }
    if ((object->flags_ef0 & 0x1000) && !(CInfo[object->player.character_context].flags & 1)) {
        object->movement_facing_angle += 0x8000;
    }
    if (object->flags_ef0 & 0x80) {
        object->movement_angle = object->facing_angle = object->movement_facing_angle;
    } else if ((object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) && !direct) {
        object->facing_angle = TurnRot(object->facing_angle, object->movement_facing_angle, (int)(speed * 16384.0f));
        object->movement_angle = SeekRot(object->movement_angle, object->facing_angle, 10.0f);
        object->movement_facing_angle = object->facing_angle;
    } else {
        object->facing_angle = SeekRot(object->facing_angle, object->movement_facing_angle, speed);
        object->movement_angle = object->facing_angle;
    }

    if (object->player.character_context == CONTEXT_TUBE) {
        object->target_velocity.y = WORLD->tubes[(u8)object->player.unknown_68f].rise_speed;
    } else {
        object->target_velocity.y = 0.0f;
    }
    seek.x = object->character_data->game_character->acceleration;
    if (object->movement_direction.x != 0.0f || object->movement_direction.z != 0.0f) {
        object->player.flags_e24 |= 4;
        object->target_velocity.x = object->movement_direction.x;
        object->target_velocity.z = object->movement_direction.z;
        object->movement_direction.x = object->movement_direction.z = 0.0f;
    } else if (object->player.character_context == 40 || object->player.character_context == 41) {
        object->velocity.x = object->target_velocity.x = NU_SIN_LUT(object->movement_facing_angle) * g_unk0064cee4;
        object->velocity.z = object->target_velocity.z = NU_COS_LUT(object->movement_facing_angle) * g_unk0064cee4;
    } else if (object->player.character_context != CONTEXT_ATTACK &&
               (animation_speed = AnimSpeed(object->character_model, animation)) != 0.0f) {
        stop_frame = AnimStopFrame(object->character_model, animation);
        if (stop_frame > 1.0f && (frame = AnimPlaying(&object->anim_packet, animation, 1, 0)) != NULL && *frame >= stop_frame) {
            object->target_velocity.x = 0.0f;
            object->target_velocity.z = 0.0f;
            if (!object->ground_flags || object->floor_surface < 0 || object->floor_surface >= 32 ||
                !(TerSurface[object->floor_surface].movement_scale < 1.0f)) {
                object->velocity.x = 0.0f;
                object->velocity.z = 0.0f;
            }
        } else {
            angle = (object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) && !direct
                        ? object->facing_angle
                        : object->movement_facing_angle;
            object->target_velocity.x = animation_speed * NU_SIN_LUT(angle);
            object->target_velocity.z = animation_speed * NU_COS_LUT(angle);
            if (object->player.character_context == CONTEXT_DODGE && object->player.context_animation != 90) {
                NuVecRotateY(&object->target_velocity, &object->target_velocity, 0x4000);
            }
        }
    } else if (object->player.character_context == CONTEXT_FORCE && object->player.context_animation == 102 &&
               object->player.force_target != NULL) {
        switch (object->player.context_phase) {
            case 1:
                distance = 0.15f;
                break;
            case 2:
                distance = 0.175f;
                break;
            default:
                distance = 0.25f;
                break;
        }
        position.x = object->player.force_target->position.x - NU_SIN_LUT(object->movement_facing_angle) * distance;
        position.z = object->player.force_target->position.z - NU_COS_LUT(object->movement_facing_angle) * distance;
        object->velocity.x = object->target_velocity.x = (position.x - object->position.x) * 10.0f;
        object->velocity.z = object->target_velocity.z = (position.z - object->position.z) * 10.0f;
    } else if (object->player.character_context == CONTEXT_SLIDE) {
        if (object->ground_flags && (object->surface_normal.x != 0.0f || object->surface_normal.z != 0.0f)) {
            angle = NuAtan2D(object->surface_normal.x, object->surface_normal.z);
        } else {
            angle = object->movement_facing_angle;
        }
        object->target_velocity.x = NU_SIN_LUT(angle) * 1.2f;
        object->target_velocity.z = NU_COS_LUT(angle) * 1.2f;
        if (object->ground_flags && pad->input_magnitude > 0.0f) {
            position.x = NU_SIN_LUT(input_angle) * pad->input_magnitude;
            position.z = NU_COS_LUT(input_angle) * pad->input_magnitude;
            NuVecRotateY(&position, &position, -angle);
            position.z = 0.0f;
            NuVecRotateY(&position, &position, angle);
            object->target_velocity.x += position.x;
            object->target_velocity.z += position.z;
        }
    } else if (CInfo[object->player.character_context].flags & 2) {
        object->target_velocity.x = 0.0f;
        object->target_velocity.z = 0.0f;
    } else if (object->player.character_context == 34) {
        object->target_velocity.x = -(NU_SIN_LUT(object->movement_facing_angle) * g_unk0064cee0);
        object->target_velocity.z = -(NU_COS_LUT(object->movement_facing_angle) * g_unk0064cee0);
    } else if (object->player.character_context == 35) {
        object->target_velocity.x = -(NU_SIN_LUT(object->movement_facing_angle) * g_unk0064cefc);
        object->target_velocity.z = -(NU_COS_LUT(object->movement_facing_angle) * g_unk0064cefc);
    } else if (object->player.character_context == CONTEXT_JUMP && object->player.action_movement_state == 3) {
        if (!StepBackFromTarget(object)) {
            object->target_velocity.x = NU_SIN_LUT(object->movement_facing_angle) * object->character_data->game_character->lunge_speed;
            object->target_velocity.z = NU_COS_LUT(object->movement_facing_angle) * object->character_data->game_character->lunge_speed;
        }
    } else if (object->player.character_context == CONTEXT_BLOCK || object->player.character_context == CONTEXT_HOLD) {
        if (object->player.incoming_bolt != NULL && pad->input_magnitude > 0.0f && !(pad->runtime_flags & 2) &&
            (object->player.character_context == CONTEXT_HOLD || !object->player.block_latch)) {
            object->target_velocity.x = NU_SIN_LUT(input_angle) * object->character_data->game_character->run_speed;
            object->target_velocity.z = NU_COS_LUT(input_angle) * object->character_data->game_character->run_speed;
        } else {
            object->target_velocity.x = object->target_velocity.z = 0.0f;
        }
    } else if (object->player.character_context == 24 || object->player.character_context == 67 ||
               object->player.character_context == CONTEXT_BIG_JUMP || object->player.character_context == CONTEXT_GET_IN ||
               (object->player.character_context == 42 && object->character_model->action_animations[89] == NULL)) {
        object->target_velocity.x = 0.0f;
        object->target_velocity.z = 0.0f;
    } else if (object->player.character_context == 56) {
        object->target_velocity.x = NU_SIN_LUT(object->facing_angle) * object->character_data->game_character->lunge_speed;
        object->target_velocity.z = NU_COS_LUT(object->facing_angle) * object->character_data->game_character->lunge_speed;
    } else if (object->player.character_context == 46) {
        GetBuildItPlayerPos(object, &position, NULL);
        object->target_velocity.x = (position.x - object->position.x) * 3.0f;
        object->target_velocity.z = (position.z - object->position.z) * 3.0f;
    } else if (object->player.character_context == CONTEXT_FORCE_PUSHED) {
        if (object->player.force_target != NULL) {
            if (object->player.force_target->player.flags_e20 & 0x100) {
                object->target_velocity.x = object->target_velocity.z = 0.0f;
            } else {
                angle = NuAtan2D(object->collision_position.x - object->player.force_target->collision_position.x,
                                 object->collision_position.z - object->player.force_target->collision_position.z);
                object->target_velocity.x = NU_SIN_LUT(angle) * g_unk0064ced8;
                object->target_velocity.z = NU_COS_LUT(angle) * g_unk0064ced8;
            }
        } else {
            object->target_velocity.x = object->target_velocity.z = 0.0f;
        }
    } else if (object->player.character_context == CONTEXT_JETPACK_LAND || object->player.character_context == CONTEXT_FALL_LAND ||
               object->player.character_context == CONTEXT_LAND || object->player.character_context == 3 ||
               object->player.character_context == CONTEXT_LAND_COMBO_JUMP || object->player.character_context == CONTEXT_LAND_LUNGE ||
               object->player.character_context == CONTEXT_LAND_SLAM || object->player.character_context == CONTEXT_COMBO_ROTATE ||
               object->player.character_context == CONTEXT_SHOOT || object->player.character_context == 23 ||
               object->player.character_context == CONTEXT_FORCE_DEFLECT || object->player.character_context == CONTEXT_FORCE_PUSH ||
               object->player.character_context == CONTEXT_FORCE_THROW || object->player.character_context == 8 ||
               object->player.character_context == CONTEXT_JETPACK_UP || object->player.character_context == 21 ||
               (object->player.character_context == CONTEXT_JUMP && object->player.action_movement_state == 4)) {
        if (CInfo[object->player.character_context].flags & 0x10) {
            speed = AnimSpeed(object->character_model, object->player.context_animation);
            object->target_velocity.x = speed * NU_SIN_LUT(object->movement_facing_angle);
            object->target_velocity.z = speed * NU_COS_LUT(object->movement_facing_angle);
        } else {
            object->target_velocity.x = object->target_velocity.z = 0.0f;
        }
    } else if (object->player.character_context == CONTEXT_ATTACK) {
        if (!(object->player.flags_e20 & 0x1300000)) {
            if (!StepBackFromTarget(object)) {
                speed = AnimSpeed(object->character_model, object->player.context_animation);
                object->target_velocity.x = speed * NU_SIN_LUT(object->movement_facing_angle);
                object->target_velocity.z = speed * NU_COS_LUT(object->movement_facing_angle);
            }
        } else {
            object->velocity.x = object->target_velocity.x = 0.0f;
            object->velocity.z = object->target_velocity.z = 0.0f;
        }
    } else if (object->player.character_context == CONTEXT_JUMP &&
               (object->player.action_movement_state == 2 || object->player.action_movement_state == 6)) {
        if (object->player.action_movement_state == 6) {
            scale = object->player.unknown_5b0;
        } else {
            scale = (object->player.flags_e20 & 0x8000000) ? -object->character_data->game_character->run_speed
                                                           : object->character_data->game_character->run_speed;
        }
        object->target_velocity.x = NU_SIN_LUT(object->movement_facing_angle) * scale;
        object->target_velocity.z = NU_COS_LUT(object->movement_facing_angle) * scale;
    } else if (object->player.character_context == 22) {
        scale = AnimSpeed(object->character_model, object->player.context_animation);
        object->target_velocity.x = NU_SIN_LUT(object->movement_facing_angle) * scale;
        object->target_velocity.z = NU_COS_LUT(object->movement_facing_angle) * scale;
    } else if (object->player.character_context == CHARACTER_CONTEXT_INTERFACE) {
        if (object->player.obstacle != NULL) {
            if ((object->player.obstacle->flags & 0x800) && object->player.obstacle->lever->len > 3 &&
                object->player.context_timer <= 0.0f) {
                focus = &((NUVEC *)object->player.obstacle->lever->pts)[2];
            } else {
                focus = (NUVEC *)object->player.obstacle->lever->pts;
            }
            object->target_velocity.x = (focus->x - object->position.x) * 3.0f;
            object->target_velocity.z = (focus->z - object->position.z) * 3.0f;
        } else {
            object->target_velocity.x = object->target_velocity.z = 0.0f;
        }
    } else if (object->player.character_context != 15) {
        if (object->player.character_context == CONTEXT_ZIP_UP) {
            if (object->player.attached_zipup->flags & 1) {
                SeekVec(&object->position, &object->position, &object->player.attached_zipup->rope, g_unk0064d498);
            } else {
                NuVecSub(&object->target_velocity, &((NUVEC *)object->player.attached_zipup->path->pts)[1], &object->position);
                NuVecNorm(&object->target_velocity, &object->target_velocity);
                NuVecScale(&object->target_velocity, &object->target_velocity, 2.0f);
            }
        } else if (object->player.character_context == CONTEXT_SWIPE) {
            if (object->player.context_animation == 41) {
                speed = AnimSpeed(object->character_model, 41);
            } else {
                speed = object->character_data->game_character->run_speed;
            }
            object->target_velocity.x = speed * NU_SIN_LUT(object->movement_facing_angle);
            object->target_velocity.z = speed * NU_COS_LUT(object->movement_facing_angle);
        } else if (object->player.character_context == 50 && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
            object->target_velocity.x = NU_SIN_LUT(object->movement_facing_angle) * object->character_data->game_character->run_speed;
            object->target_velocity.z = NU_COS_LUT(object->movement_facing_angle) * object->character_data->game_character->run_speed;
        } else if (pad->runtime_flags & 2) {
            object->target_velocity.x = 0.0f;
            object->target_velocity.z = 0.0f;
        } else if (object->player.character_context == CONTEXT_ZIP_DOWN) {
            object->target_velocity.x = 0.0f;
            object->target_velocity.z = 0.0f;
        } else if (pad->input_magnitude > 0.0f ||
                   ((object->id == 160 || object->id == 142 || object->id == 225 || object->id == 42 || object->id == 143 ||
                     object->id == 114) &&
                    CurrentAnim(&object->anim_packet) == 0) ||
                   (object->id == 122 && (CurrentAnim(&object->anim_packet) == 0 || CurrentAnim(&object->anim_packet) == 66))) {
            if (object->water_intersects && object->id != 5 && object->id != 222) {
                scale = (object->water_height - object->collision_min.y) / object->bounds_half_height;
                if (scale < 0.0f) {
                    scale = 0.0f;
                } else if (scale > 0.5f) {
                    scale = g_unk0064cebc;
                } else {
                    scale = 1.0f - (1.0f - g_unk0064cebc) * scale * 2.0f;
                }
            } else {
                scale = 1.0f;
            }
            if (!(object->flags_ef0 & 0x400000) && FUN_004891d0(CurrentAnim(&object->anim_packet))) {
                speed = 0.0f;
            } else {
                if (pad->input_magnitude > 0.0f && object->ground_flags && object->floor_surface == 14 && WORLD->level_idx == 77 &&
                    object->character_model->action_animations[4] != NULL) {
                    pad->input_magnitude = object->character_data->game_character->tiptoe_speed;
                }
                speed = pad->input_magnitude;
                switch (object->id) {
                    case 5:
                    case 222:
                        if (object->player.weapon_scale == 1.0f || object->player.weapon_draw_state == 1) {
                            armed = 1;
                        } else {
                            armed = 0;
                        }
                        if (object->player.character_context == CONTEXT_JUMP && object->player.action_movement_state == 0) {
                            speed = 1.2f;
                        } else if (armed && pad->input_magnitude > 0.0f) {
                            speed = object->character_data->game_character->run_speed;
                        } else if (AnimPlaying(&object->anim_packet, 5, 1, 0) != NULL) {
                            speed = FUN_00489b40(object, 0.7f);
                        } else if (!armed && pad->input_magnitude > 0.0f && object->player.character_context != CONTEXT_JUMP) {
                            speed = object->character_data->game_character->tiptoe_speed;
                        }
                        break;
                    case 90:
                        if (object->player.jump_variant_state == 1) {
                            speed = FUN_00489b40(object, 1.0f);
                        } else {
                            speed = object->character_data->game_character->walk_speed;
                        }
                        break;
                    case 12:
                        if (CurrentAnim(&object->anim_packet) == 5) {
                            speed = object->character_data->game_character->run_speed * 6.0f;
                        }
                        break;
                    case 7:
                    case 66:
                        if (object->player.character_context == CHARACTER_CONTEXT_NONE && object->player.use_cooldown > 0.0f) {
                            speed = FUN_00489b40(object, 0.6f);
                        }
                        break;
                    case 60:
                        if (object->anim_packet.requested_animation == 5) {
                            speed *= 0.5f;
                        }
                        break;
                    case 42:
                    case 114:
                    case 122:
                    case 142:
                    case 143:
                    case 160:
                    case 225:
                        speed = object->character_data->game_character->run_speed;
                        break;
                }
            }
            if (object->player.character_context == CONTEXT_JUMP && object->player.action_movement_state == 0) {
                speed *= object->character_data->game_character->jump_move_speed_scale;
            }
            if (object->flags_ef0 & 0x800) {
                speed *= object->character_data->game_character->backwards_factor;
            }
            angle = (object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) && !direct ? object->facing_angle
                                                                                                               : input_angle;
            object->target_velocity.x = NU_SIN_LUT(angle) * speed * scale;
            object->target_velocity.z = NU_COS_LUT(angle) * speed * scale;
        } else if (object->anim_packet.blending &&
                   (speed = AnimSpeed(object->character_model, object->anim_packet.blend_source_animation)) != 0.0f &&
                   ((object->character_model->animations[object->anim_packet.blend_source_animation]->flags & 2) ||
                    NuAnimEndFrame((NUANIMDATA2 *)object->character_model->action_animations[object->anim_packet.blend_source_animation]) >
                        object->anim_packet.blend_source_time)) {
            if ((object->anim_packet.blend_source_animation >= 46 && object->anim_packet.blend_source_animation <= 61) ||
                ((stop_frame = AnimStopFrame(object->character_model, object->anim_packet.blend_source_animation)) > 0.0f &&
                 stop_frame <= object->anim_packet.blend_source_time)) {
                object->target_velocity.x = 0.0f;
                object->target_velocity.z = 0.0f;
                if (!object->ground_flags || object->floor_surface < 0 || object->floor_surface >= 32 ||
                    !(TerSurface[object->floor_surface].movement_scale < 1.0f)) {
                    object->velocity.x = 0.0f;
                    object->velocity.z = 0.0f;
                }
            } else {
                angle = (object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE) && !direct
                            ? object->facing_angle
                            : object->movement_facing_angle;
                object->target_velocity.x = speed * NU_SIN_LUT(angle);
                object->target_velocity.z = speed * NU_COS_LUT(angle);
                if (object->anim_packet.blend_source_animation == 38 || object->anim_packet.blend_source_animation == 81) {
                    NuVecRotateY(&object->target_velocity, &object->target_velocity, 0x4000);
                }
            }
        } else {
            object->target_velocity.x = 0.0f;
            object->target_velocity.z = 0.0f;
        }
    }

    if (object->flags_ef0 & 0x1000) {
        NuVecRotateY(&object->target_velocity, &object->target_velocity, 0x8000);
    } else if ((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) &&
               (object->character_data->game_character->flags & CHARACTER_GAME_TURNING_CIRCLE)) {
        FUN_00489f00(object, &object->target_velocity);
    }
    seek.y = object->character_data->game_character->acceleration;
    seek.z = seek.x;
    if (object->ground_flags && object->floor_surface != -1) {
        scale = TerSurface[object->floor_surface].movement_scale;
        if (scale != 1.0f) {
            seek.x *= scale;
            seek.z *= scale;
        }
    }
    if (object->player.character_context == 44) {
        if (object->player.turn_braking < 1.0f) {
            scale = 1.0f - object->player.turn_braking;
            object->target_velocity.x *= scale;
            object->target_velocity.z *= scale;
            if (object->player.wall_run_state == 2) {
                object->target_velocity.x *= 0.5f;
                object->target_velocity.z *= 0.5f;
            }
        } else {
            object->target_velocity.x = object->target_velocity.z = 0.0f;
        }
        if (object->player.wall_run_state == 2) {
            NewRumble(pad->bound_pad, (qrand() * (1.0f / 65535.0f)) * 0.5f);
            effect = WORLD->game_debris_sys->entries[55].effect;
            if (effect != -1) {
                count = ParticlesPerSecond(60.0f, FRAMETIME);
                if (count > 0) {
                    position.x = object->collision_position.x;
                    position.y = object->water_height;
                    position.z = object->collision_position.z;
                    AddVariableShotDebrisEffect(effect, &position, count, 0, 0);
                }
            }
        }
    }
    if (!(object->player.flags_e24 & 4) && object->ground_flags && object->floor_surface != -1 &&
        (((unsigned char *)&TerSurface[object->floor_surface].flags)[1] & 1)) {
        ConveyorCode(object, &object->target_velocity);
    }
    if (object->player.character_context != CONTEXT_ZIP_UP && object->player.character_context != CONTEXT_TUBE) {
        if ((object->player.flags_e20 & 8) && object->ground_flags) {
            velocity = NuVecMag(&object->velocity);
            // Filler: makes the function exact; nothing shows what the original had here
            ValuesUsed(object, &scale);
            target = NuVecMag(&object->target_velocity);
            if (target > 0.0f) {
                scale = velocity / target;
                if (scale > 1.0f) {
                    scale = 1.0f - (scale - 1.0f);
                }
            } else {
                scale = 0.0f;
            }
            if (scale < 0.7f) {
                scale = 5.0f;
            } else if (scale < 0.8f) {
                scale = 4.0f;
            } else if (scale < 0.9f) {
                scale = 3.0f;
            } else if (scale < 1.0f) {
                scale = 2.0f - (scale - 0.9f) / 0.1f;
            } else {
                scale = 1.0f;
            }
            object->player.unknown_5c8[3] = SeekLinearF(object->player.unknown_5c8[3], scale, FRAMETIME * 5.0f);
            if (object->player.unknown_5c8[3] > 1.0f) {
                seek.x *= object->player.unknown_5c8[3];
                seek.z *= object->player.unknown_5c8[3];
            }
        } else {
            object->player.unknown_5c8[3] = 1.0f;
        }
        object->velocity.x = SeekValF(object->velocity.x, object->target_velocity.x, seek.x);
        object->velocity.z = SeekValF(object->velocity.z, object->target_velocity.z, seek.z);
    } else {
        if (object->player.attached_zipup != NULL && (object->player.attached_zipup->flags & 1)) {
            seek.x *= g_unk0064d49c;
            seek.y *= g_unk0064d49c;
            seek.z *= g_unk0064d49c;
        }
        object->velocity.x = SeekValF(object->velocity.x, object->target_velocity.x, seek.x);
        object->velocity.y = SeekValF(object->velocity.y, object->target_velocity.y, seek.y);
        object->velocity.z = SeekValF(object->velocity.z, object->target_velocity.z, seek.z);
    }
    if (object->player.gizforce_target != NULL) {
        object->player.force_heading = AngleToForce(&object->position, object->player.gizforce_target);
    }
    if (object->character_data->game_character->flags & 1) {
        lean = (int)((float)RotDiff(object->previous_movement_angle, object->movement_angle) / FRAMETIME);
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
        object->player.movement_lean_angle = SeekRot(object->player.movement_lean_angle, lean, 8.0f);
    }
    if (object->player.character_context == CONTEXT_FLATTEN && object->player.context_animation != 140) {
        lean = object->player.context_phase ? 0x3c71 : -0x31c7;
    } else if (object->player.character_context == 48 && object->player.context_animation == 5) {
        lean = -0x4000;
    } else {
        lean = 0;
    }
    object->player.secondary_lean_angle = SeekRot(object->player.secondary_lean_angle, lean, 5.0f);
}

static void FlattenCode(GAMEOBJECT *object) {
    NUVEC direction;
    GAMEOBJECT *nearest = NULL;
    GAMEOBJECT *other;
    float best;
    float range;
    float distance;
    int i;
    if (object->player.character_context == 63) {
        best = 1.0e9f;
        for (i = 0, other = Obj; i < HIGHGAMEOBJECT; i++, other++) {
            if ((other->flags_1fc_word & 1) && (other->flags_1fc_word & 0x1000) && !other->dead &&
                (other->character_data->game_character->flags & 0x1000)) {
                range = other->bounds_radius + object->bounds_radius + 0.1f;
                distance = NuVecDistSqr(&object->collision_position, &other->collision_position, NULL);
                if (distance < range * range && !object->player_controlled) {
                    object->player.context_timer = 0.0f;
                    return;
                }
                if (distance < best && other != object) {
                    best = distance;
                    nearest = other;
                }
            }
        }
        object->player.context_timer += FRAMETIME;
        if (object->player.context_timer >= object->player.context_duration) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            if (object->character_model->action_animations[6] != NULL) {
                StartJump(object, 0);
                if (nearest != NULL && object->player_controlled) {
                    NuVecSub(&direction, &object->position, &nearest->position);
                    direction.y = 0.0f;
                    NuVecNorm(&direction, &direction);
                    NuVecScale(&direction, &direction, 12.0f);
                    NuVecAdd(&object->velocity, &object->velocity, &direction);
                }
            }
        } else {
            NewRumble(object->player.pad->bound_pad, 0.4f * (qrand() * (1.0f / 65535.0f)));
        }
    }
}

static void DeactivatedCode(GAMEOBJECT *object) {
    float *playing;
    if (object->player.character_context == 67) {
        if (AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0)) {
            if (object->player.context_duration == 0.0f && object->id == 42) {
                PlaySfx("AT_AT_Activate", &object->collision_position);
            }
            object->player.context_duration += FRAMETIME;
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer <= 0.0f) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
            }
        }
        return;
    }
    if (object->character_data->model_flags & 0x20000000) {
        if (object->player.takeover_source == NULL && !object->player_controlled) {
            if (object->player.character_context != 64 && object->player.character_context != 44) {
                if (object->player.character_context == CHARACTER_CONTEXT_DEACTIVATED) {
                    object->player.context_timer = 1.0e9f;
                } else {
                    DeactivatePlayer(object, 1.0e9f, NULL);
                }
            }
        } else if (object->player.character_context == CHARACTER_CONTEXT_DEACTIVATED) {
            ActivatePlayer(object);
        }
    }
    if (object->player.character_context == CHARACTER_CONTEXT_DEACTIVATED) {
        playing = NULL;
        if (object->character_model->action_animations[object->player.context_animation] != NULL) {
            playing = AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0);
            if (playing == NULL) {
                return;
            }
        }
        if (object->player.context_duration == 0.0f && object->player.context_animation == 136 && object->id == 42) {
            PlaySfx("AT_AT_Fall", &object->collision_position);
        }
        object->player.context_duration += FRAMETIME;
        if (playing != NULL) {
            if (object->player.context_animation == 136) {
                if (AnimDuration(object->id, 136, 0.0f, 0.0f, 1) <= object->player.context_duration) {
                    if (object->character_model->action_animations[67] == NULL) {
                        ActivatePlayer(object);
                        return;
                    }
                    object->player.context_animation = 67;
                    if (object->player.context_timer != 1.0e9f) {
                        object->player.context_timer -= object->player.context_duration;
                    }
                    object->player.context_duration = 0.0f;
                }
            } else if (!(object->character_model->animations[object->player.context_animation]->flags & 2) &&
                       AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1) <= object->player.context_duration) {
                ActivatePlayer(object);
                return;
            }
        }
        if (object->player.context_timer != 1.0e9f && object->player.context_duration > object->player.context_timer) {
            ActivatePlayer(object);
            return;
        }
        if (object->flags_1f8 & 0x20) {
            SetProtocolDroidDeactivatedAction(object);
        }
    }
}

static void ZipUpCode(GAMEOBJECT *object, int pressed) {
    ZIPUP *zipup;
    NUVEC *points;
    NUVEC *hook;
    NUVEC landing;
    NUVEC rope;
    float x;
    float z;
    float swing;
    float before;
    float half;
    float swing_angle;

    int angle;
    int elevation;
    int turn;
    int pitch;
    if (object->player.character_context == CONTEXT_ZIP_UP) {
        if (!(object->player.attached_zipup->flags & 1) &&
            NuVecDistSqr(&object->position, &((NUVEC *)object->player.attached_zipup->path->pts)[1], NULL) < 0.1f * 0.1f) {
            StartJump(object, 6);
            PlaySfx("GrapDetach", &object->collision_position);
            if (object->flags_1fc & 0x80) {
                Done_AnyZipUp = 1;
            }
            object->player.unknown_5b0 = NuVecXZDist(&object->position, &((NUVEC *)object->player.attached_zipup->path->pts)[2], NULL) /
                                         object->character_data->game_character->jump_duration;
            object->player.flags_e24 &= ~0x100;
            object->player.attached_zipup->flags &= ~2;
            object->player.attached_zipup = NULL;
            return;
        }
        zipup = object->player.attached_zipup;
        // Filler: makes the function exact; nothing shows what the original had here
        if (zipup->active && (*(volatile unsigned char *)&zipup->flags & 2) && // Filler: volatile, see above
            (object->player.flags_e24 & 0x100)) {
            if (zipup->flags & 1) {
                if (object->player.context_timer >= g_unk0064d4c8) {
                    object->player.character_context = CHARACTER_CONTEXT_NONE;
                    object->player.context_timer = 0.0f;
                    zipup->occupant = NULL;
                    object->player.flags_e24 &= ~0x100;
                    object->player.attached_zipup->flags &= ~2;
                    object->player.fall_animation_timer = MINFALLTIME;
                    object->player.attached_zipup = NULL;
                    object->player.unknown_662 = 0;
                    object->target_velocity = v000;
                    object->target_velocity.y = -1.0f;
                    object->velocity = v000;
                    object->velocity.y = -1.0f;
                    PlaySfx("GrapDetach", &object->collision_position);
                    if (object->flags_1fc & 0x80) {
                        Done_AnyZipUp = 1;
                    }
                } else {
                    zipup->flags |= 4;
                    if (zipup->flags & 4) {
                        angle = NuAtan2D(zipup->from_landing.x, zipup->from_landing.z);
                        points = (NUVEC *)object->player.attached_zipup->path->pts;
                        NuVecSub(&landing, &points[2], &points[1]);
                        landing.y += g_unk0064d4d0;
                        turn = 32768 - (u16)RotDiff(angle, NuAtan2D(landing.x, landing.z));
                        turn = (int)(abs(turn) * 0.5f);
                        if ((u16)angle > 32768) {
                            angle += turn;
                        } else {
                            angle -= turn;
                        }
                        rope = zipup->from_landing;
                        NuVecRotateY(&rope, &rope, (u16)-angle);
                        swing = object->player.context_timer / g_unk0064d4c8 * 32768.0f;
                        swing_angle = zipup->swing_angle;
                        pitch = (int)((1.0f - (NU_SIN_LUT_F(swing + 16384.0f) + 1.0f) * 0.5f) * swing_angle);
                        NuVecRotateX(&zipup->rope, &rope, pitch);
                        NuVecRotateY(&zipup->rope, &zipup->rope, (u16)angle);

                        zipup->rope.y *= 1.0f - (1.0f - g_unk0389f460) * NU_SIN_LUT_F(swing);
                        NuVecAdd(&zipup->rope, &((NUVEC *)object->player.attached_zipup->path->pts)[1], &zipup->rope);
                    }
                    before = object->player.context_timer;
                    object->player.context_timer += FRAMETIME;
                    half = g_unk0064d4c8 * 0.5f - 0.2f;
                    if (before < half && object->player.context_timer >= half) {
                        PlaySfx("GrapSwing", &object->collision_position);
                    }
                }
            } else {
                object->player.context_timer += FRAMETIME;
                PlaySfx("GrapWindLp", &object->collision_position);
            }
        } else {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            object->player.flags_e24 &= ~0x100;
            zipup->flags &= ~2;
            object->player.attached_zipup = NULL;
        }
    } else if (object->player.character_context == CHARACTER_CONTEXT_NONE || (CInfo[object->player.character_context].flags & 4) ||
               object->player.character_context == CONTEXT_WEAPON_IN || object->player.character_context == CONTEXT_WEAPON_OUT) {
        zipup = FUN_0048d7b0(object);
        object->player.attached_zipup = zipup;
        if (zipup != NULL) {
            if (pressed && FUN_0048d860(zipup)) {
                zipup->occupant = object;
                object->player.flags_e24 |= 0x100;
                object->player.character_context = CONTEXT_ZIP_UP;
                object->player.attached_zipup->flags |= 2;
                object->player.context_animation = 42;
                points = (NUVEC *)object->player.attached_zipup->path->pts;
                object->movement_facing_angle = NuAtan2D(points[2].x - points[0].x, points[2].z - points[0].z);
                object->velocity.y = 0.0f;
                if (object->character_data->game_character->variant == 1) {
                    FastWeaponOut(object, 1);
                }
                object->player.context_timer = 0.0f;
                PlaySfx("GrapAttach", &object->upper_position);
                FastWeaponOut(object, 0);
                object->player.jump_variant_state = 0;
                hook = &((NUVEC *)object->player.attached_zipup->path->pts)[1];
                x = hook->x - points[0].x;
                z = hook->z - points[0].z;
                elevation = NuAtan2D(hook->y - points[0].y, NuFsqrt(x * x + z * z));
                turn = 16384 - abs(elevation);
                if (elevation < 0) {
                    turn = -turn;
                }
                object->player.unknown_662 = turn;
                if (object->player.attached_zipup->flags & 1) {
                    points = (NUVEC *)object->player.attached_zipup->path->pts;
                    NuVecSub(&object->player.attached_zipup->from_landing, &points[0], &points[1]);
                    points = (NUVEC *)object->player.attached_zipup->path->pts;
                    NuVecSub(&landing, &points[2], &points[1]);
                    landing.y += g_unk0064d4d0;
                    object->player.attached_zipup->from_landing.x *= g_unk0064d4cc;
                    object->player.attached_zipup->from_landing.y *= g_unk0064d4cc;
                    object->player.attached_zipup->from_landing.y += object->scaled_height * g_unk0064d4d0;
                    object->player.attached_zipup->from_landing.z *= g_unk0064d4cc;
                    angle = NuAtan2D(object->player.attached_zipup->from_landing.x, object->player.attached_zipup->from_landing.z);
                    rope = object->player.attached_zipup->from_landing;
                    NuVecRotateY(&rope, &rope, -(u16)angle);
                    NuVecRotateY(&landing, &landing, -(u16)angle);
                    NuVecNorm(&rope, &rope);
                    NuVecNorm(&landing, &landing);
                    object->player.attached_zipup->swing_angle = NuACos(rope.y * landing.y + rope.z * landing.z);
                    object->player.attached_zipup->rope = object->player.attached_zipup->from_landing;
                    NuVecAdd(&object->player.attached_zipup->rope, &((NUVEC *)object->player.attached_zipup->path->pts)[1],
                             &object->player.attached_zipup->rope);
                }
            } else {
                SetHeadTarget(object, &((NUVEC *)zipup->path->pts)[1], 4, 2.0f, 1.0f, 2.0f);
            }
        }
    }
}

static void TractorBeamCode(GAMEOBJECT *object) {
    GAMEOBJECT *other;
    NUVEC direction;
    float range = object->bounds_radius * 10.0f;
    float range_squared = range * range;
    float distance;
    float radius;
    u16 x_rotation;
    u16 y_rotation;
    int i;
    for (i = 0; i < HIGHGAMEOBJECT; i++) {
        other = &Obj[i];
        if (other == NULL || !(other->flags_1fc_word & 1) || !(other->flags_1fc_word & 0x1000) ||
            !(other->character_data->model_flags & 4) || other->player_index != -1 || other->ground_flags) {
            continue;
        }
        distance = NuVecDistSqr(&other->collision_position, &object->collision_position, &direction);
        radius = other->bounds_radius + object->bounds_radius;
        if (distance <= radius * radius) {
            ObjHitObj(NULL, other, -1, 0);
        } else if (distance < range_squared) {
            GetRotationAngles(&direction, &x_rotation, &y_rotation);
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[125].effect, &object->position, 90, FRAMETIME, x_rotation,
                                              y_rotation, NULL);
            radius = (1.0f - distance / range_squared) * 16384.0f + 32768.0f;
            radius = (NU_SIN_LUT((int)(radius + 16384.0f)) + 1.0f) * 25.0f;
            NuVecNeg(&direction, &direction);
            NuVecAdd(&direction, &direction, &object->velocity);
            SeekVec(&other->velocity, &other->velocity, &direction, radius);
            direction.x = 1000000000.0f;
            direction.y = 1000000000.0f;
            direction.z = 1000000000.0f;
            DisorientateCode(other, &direction, range);
        }
    }
    PlaySfx("env_tractorbeam_lp", &object->collision_position);
}

static void StartQuickShoot(GAMEOBJECT *object, int animation) {
    NUVEC direction;
    GIZFORCE *force;
    PART *part;
    NUVEC *spinner;
    GAMEOBJECT *target;
    float range;
    float range_squared;
    int bolt;
    u16 angle;
    object->player.flags_e20 &= ~0x2000;
    bolt = GetBoltTypeIDByCreature(object->id);
    angle = GetShootDirection(object);
    direction.x = NU_SIN_LUT(angle);
    direction.y = 0.0f;
    direction.z = NU_COS_LUT(angle);
    range = GetBoltTypeByID(bolt, WORLD)->speed * GetBoltTypeByID(bolt, WORLD)->lifetime;
    range_squared = range * range;
    target = TargetGameObject(object, &object->collision_position, &direction, range, range_squared, 0, 1, 0, bolt);
    if (target != NULL) {
        SetObjTarget(object, target);
    } else if (object->player_controlled) {
        force = TargetForce(object, &object->collision_position, &direction, range, range_squared, 0, 1, 0, bolt);
        if (force != NULL) {
            SetForceTarget(object, force);
        } else if ((part = TargetPart(object, &object->collision_position, &direction, range, range_squared, 1, bolt)) != NULL) {
            SetPartTarget(object, part);
        } else if ((spinner = Spinner_Target(WORLD, &object->collision_position, &direction, range, range_squared, 1)) != NULL) {
            SetSpinnerTarget(object, spinner);
        } else if ((target = TargetGameObject(object, &object->collision_position, &direction, range, range_squared, 0x200, 1, 0, bolt)) !=
                   NULL) {
            SetObjTarget(object, target);
        }
    }
    object->player.context_animation = animation;
    object->player.character_context = 10;
    object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, animation != 89);
    ResetAnimPacket(&object->anim_packet, -1);
    object->anim_packet.flags |= 0x10;
    ShootThisFrame(object, GetBoltTypeIDByCreature(object->id),
                   AnimListFrame(object->character_model, object->player.context_animation, 1) > 1.0f ? 1 : 3);
    object->player.quick_shoot_timer = 0.0f;
    object->player.unknown_699[1]++;
    if (object->player.character_context == CONTEXT_WEAPON_IN || object->player.character_context == CONTEXT_WEAPON_OUT) {
        object->player.character_context = CHARACTER_CONTEXT_NONE;
    }
    object->player.flags_e20 |= 0x80000;
    object->player.weapon_scale = 1.0f;
    object->player.weapon_draw_state = 0;
}

static void DodgeCode(GAMEOBJECT *object, int pressed, int shoot) {
    if (object->player.character_context == 38) {
        if (shoot) {
            object->player.landing_followup = 2;
        } else if (pressed && object->player.context_animation == 90) {
            object->player.landing_followup = 1;
        }
        if (AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0)) {
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer <= 0.0f) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
                ResetAnimPacket(&object->anim_packet, -1);
                object->velocity.x = object->velocity.z = 0.0f;
                if (FaceOpponent(object, NULL)) {
                    object->facing_angle = object->movement_angle = object->movement_facing_angle;
                }
                if (object->player.landing_followup == 2) {
                    if (object->player.context_animation == 90 && object->player.pad->input_magnitude > 0.0f) {
                        SetWeaponOut(object);
                        ShootThisFrame(object, GetBoltTypeIDByCreature(object->id), 3);
                    } else {
                        StartQuickShoot(object, 22);
                    }
                    object->player.quick_shoot_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
                } else if (object->player.landing_followup == 1) {
                    StartJump(object, 0);
                }
            }
        }
    } else if (object->player_controlled && object->ground_flags &&
               (object->player.character_context == CHARACTER_CONTEXT_NONE ||
                (object->player.character_context == 10 && object->player.context_animation != 89)) &&
               object->player.pad->input_magnitude <=
                   (object->character_data->game_character->walk_speed + object->character_data->game_character->run_speed) * 0.5f) {
        object->player.incoming_bolt = FindIncomingBolt(object, 1, 1);
        if (object->player.incoming_bolt != NULL && shoot) {
            FUN_004914a0(object);
        }
    }
}

/* What the game objects do with the joints that their animation has just set. */
extern "C" void GameObjectStuffAfterAnimation(void) {
    static int exhaust_joints[3] = {2, 3, 4};
    GAMEOBJECT *object = Obj;
    ADDPART params;
    NUMTX matrix;
    NUVEC points[2];
    NUVEC point;
    NUVEC position;
    NUVEC velocity;
    NUVEC direction;
    NUVEC delta;
    NUVEC laser;
    NUVEC *origin;
    GAMEOBJECT *target;
    float speed;
    float value;
    float range;
    float length;
    int joints[2];
    int drawn;
    int joint;
    int effect;
    int count;
    int hit;
    int side;
    int i;
    int j;
    u16 angle;

    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if (!(object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) || !(object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) || object->dead ||
            !object->origin_joint_ready) {
            continue;
        }
        if (object->model_draw_result) {
            drawn = 1;
        } else {
            drawn = 0;
        }
        if (drawn || (object->flags_1044 & 4)) {
            if (object->aim_target != NULL && !(object->aim_target->flags_1fc & APIOBJECT_FLAG_IN_USE)) {
                object->aim_target = NULL;
            }
            if (object->player.shot_bolt != -1) {
                ShootBolt(object, object->player.shot_bolt, object->player.unknown_68b);
                if (object->player.shot_bolt == 26) {
                    object->player.flags_e20 |= 0x2000000;
                }
            }
            if (object->player.flags_e20 & 0x10) {
                position = object->player.torpedo->pickup_positions[object->player.torpedo->count - 1];
                GetShootDirection(object);
                VuMtxSetRotationY(&matrix, GetShootDirection(object));
                AddBolt(object, &position, &matrix, 14, 0);
                object->player.torpedo->count--;
                object->player.torpedo->flags |= TORPEDO_FIRED;
                if (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) {
                    Done_AnyTorpedo = 1;
                }
            }
        }
        if (drawn && ((object->character_data->model_flags & CHARACTER_MODEL_JEDI) || object->id == 59 || object->id == 189)) {
            AfterAnimationSabreCode(object, object->player.blade_index != -1 ? BladeTab[object->player.blade_index].force_colour : -1);
        }
        if (object->player.slam_effect != -1) {
            AddSlamDebris(object);
        }
        if (object->player.flags_e20 & 0x20) {
            joint = drawn ? object->character_data->game_character->rocket_locator : -1;
            if (joint != -1 && object->character_model->points_of_interest[joint] != NULL) {
                matrix = object->player.locator_matrices[joint];
            } else {
                matrix = object->transform;
                matrix._30 = object->collision_position.x;
                matrix._31 = object->collision_position.y;
                matrix._32 = object->collision_position.z;
                NuMtxPreRotateX(&matrix, -0x4000);
            }
            params = Default_ADDPART;
            params.mtx = &matrix;
            params.mom = &velocity;
            params.radius = 0.1f;
            params.collide_radius = 0.1f;
            params.i_obj = 522;
            params.hspecial = &WORLD->level_objects[522].special;
            params.flags = 0xc11b;
            if (!(object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                params.flags = 0xc31b;
            }
            params.owner = object;
            params.owner_flags = ObjHitObj_Flags(object);
            params.ignore_id = object->id;
            params.KillFn = PartKill_ThermalDetonator;
            params.MoveFn = BobaRocket_Move;
            params.DeflectFn = BobaRocket_Deflect;
            params.CollideFn = PartCollide_3D;
            params.frametime = FRAMETIME;
            params.gravity = 0.0f;
            params.lifeleft = object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE ? (qrand() * (1.0f / 65535.0f)) * 2.0f + 4.0f : 10.0f;
            angle = GetShootDirection(object);
            direction.x = NU_SIN_LUT(angle);
            direction.y = 0.0f;
            direction.z = NU_COS_LUT(angle);
            range = params.lifeleft * rocket_speed;
            params.target = TargetGameObject(object, &object->collision_position, &direction, range, range * range, 0, 1, 0, -1);
            velocity.x = 0.0f;
            velocity.y = 0.0f;
            velocity.z = 1.0f;
            NuVecMtxRotate(&velocity, &velocity, &matrix);
            AddPart(&params);
        }
        if (object->player.flags_e20 & 0x20000) {
            ThermalDetonator_Throw(object);
        }
        if (object->player.flags_e24 & 8) {
            target = object->player.force_target;
            if (target != NULL) {
                origin = GetZapOrigin(object);
                length = NuVecDist(&target->collision_position, origin, &laser);
                NuLgtLaser(g_unk0066abd8, g_unk0064ceec, g_unk0064cef0, g_unk0064cef4, origin, &laser, 0xff808040, g_unk0064cef8, length);
            }
        }
        if (drawn && (object->character_data->model_flags & CHARACTER_MODEL_JEDI) && object->player.weapon_scale == 1.0f) {
            for (j = 0; j < 4; j++) {
                if (!GetSabreLocators(object, joints, j, NULL)) {
                    continue;
                }
                points[0] = *(NUVEC *)&object->player.locator_matrices[joints[0]]._30;
                points[1] = *(NUVEC *)&object->player.locator_matrices[joints[1]]._30;
                if (object->player.blade_colours[j] != -1 && object->player.character_context == CONTEXT_ATTACK &&
                    !object->player.combo_waiting && !object->player.unknown_e20_21 && !object->player.unknown_e20_24 &&
                    (object->player.combo_branch == 3 || object->player.combo_branch == 7)) {
                    if (object->player.combo_branch == 7) {
                        effect = BladeTab[object->player.blade_colours[j]].force_colour;
                    } else {
                        effect = BladeTab[object->player.blade_colours[j]].combo_effect;
                    }
                    effect = WORLD->game_debris_sys->entries[effect].effect;
                    if (effect != -1) {
                        count = ParticlesPerSecond(100.0f, FRAMETIME);
                        if (count > 0) {
                            value = qrand();
                            value *= 1.0f / 65535.0f;
                            point.x = points[0].x + (points[1].x - points[0].x) * value;
                            point.y = points[0].y + (points[1].y - points[0].y) * value;
                            point.z = points[0].z + (points[1].z - points[0].z) * value;
                            AddVariableShotDebrisEffect(effect, &point, count, 0, 0);
                        }
                    }
                }
                if (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) {
                    hit = 0;
                    for (side = 0; side < 2; side++) {
                        int other = 1 - side;
                        NuVecSub(&delta, &points[other], &points[side]);
                        if (NewRayCast(&points[side], &delta, 0.0f, 0)) {
                            value = NewRayCastGetTOFI();
                            point.x = points[side].x + (points[other].x - points[side].x) * value;
                            point.y = points[side].y + (points[other].y - points[side].y) * value;
                            point.z = points[side].z + (points[other].z - points[side].z) * value;
                            if (!g_unk00643a86 && object->id == 55 && (j == 1 || j == 2)) {
                                effect = 63;
                            } else {
                                effect = object->player.blade_index != -1 ? BladeTab[object->player.blade_index].spark_effect : -1;
                            }
                            if (effect != -1) {
                                effect = WORLD->game_debris_sys->entries[effect].effect;
                                if (effect != -1) {
                                    count = ParticlesPerSecond(g_unk0064d540, FRAMETIME);
                                    if (count > 0) {
                                        AddVariableShotDebrisEffect(effect, &point, count, 0, 0);
                                    }
                                }
                            }
                            hit = 1;
                        }
                    }
                    if (hit && g_unk0066abd4 <= 0.0f && !object->anim_packet.blending &&
                        object->player.character_context != CONTEXT_ATTACK && object->player.character_context != CONTEXT_SWIPE &&
                        object->player.character_context != CONTEXT_LAND_LUNGE && object->player.character_context != CONTEXT_LAND_SLAM &&
                        object->player.character_context != CONTEXT_BLOCK && object->player.character_context != CONTEXT_HOLD) {
                        /* as in the original: the points have two entries, the blades four */
                        PlaySfx("SaberSparks", &points[j]);
                        g_unk0066abd4 = ((qrand() * (1.0f / 65535.0f)) * 0.3f) + 0.3f;
                        NewRumble(object->player.pad->bound_pad, ((qrand() * (1.0f / 65535.0f)) * 0.2f) + 0.2f);
                    }
                }
            }
        }
        if (object->id == 10 && drawn) {
            speed = object->player.pad->input_magnitude / object->character_data->game_character->run_speed;
            if (WORLD->game_debris_sys->entries[102].effect != -1) {
                AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[102].effect, &object->lower_position, 60, FRAMETIME, 0, 0,
                                                  NULL);
            }
            effect = WORLD->game_debris_sys->entries[101].effect;
            if (effect != -1) {
                for (j = 0; j < 3; j++) {
                    joint = exhaust_joints[j];
                    if (object->character_model->points_of_interest[joint] != NULL) {
                        count = (int)(speed * 60.0f);
                        if (count > 0) {
                            AddVariableShotDebrisEffectTimed1(effect, (NUVEC *)&object->player.locator_matrices[joint]._30, count,
                                                              FRAMETIME, 0, 0, NULL);
                        }
                    }
                }
            }
            effect = WORLD->game_debris_sys->entries[100].effect;
            if (effect != -1 && object->floor_height != 2000000.0f) {
                for (j = 0; j < 3; j++) {
                    joint = exhaust_joints[j];
                    if (object->character_model->points_of_interest[joint] != NULL) {
                        value = object->player.locator_matrices[joint]._31 - object->floor_height;
                        if (value > 0.0f && value <= 0.2f) {
                            if (value < 0.1f) {
                                value = 0.1f;
                            }
                            count = (int)((1.0f - (value - 0.1f) / 0.1f) * speed * 25.0f);
                            if (count > 0) {
                                points[0].x = object->player.locator_matrices[joint]._30;
                                points[0].y = object->floor_height;
                                points[0].z = object->player.locator_matrices[joint]._32;
                                AddVariableShotDebrisEffectTimed1(effect, &points[0], 60, FRAMETIME, 0, 0, NULL);
                            }
                        }
                    }
                }
            }
        }
        if (VehicleArea && (object->player_index == 0 || object->player_index == 1)) {
            int slot = object->player_index;
            if (object->id == 33 && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && (object->player.flags_e24 & 0x2000) &&
                object->character_model->points_of_interest[2] != NULL) {
                if (FalconDebKey[slot] == -1) {
                    AddDebrisEffect(&FalconDebKey[slot], WORLD->game_debris_sys->entries[133].effect, 0.0f, 0.0f, 0.0f);
                } else {
                    matrix = object->player.locator_matrices[2];
                    NuMtxPreRotateX(&matrix, 0x4000);
                    DebrisPosOrientationMtx(FalconDebKey[slot], &matrix);
                }
            } else {
                DebFreeInstantly(&FalconDebKey[slot]);
            }
        }
    }
}

static void ZapCode(GAMEOBJECT *object, int pressed, int retract) {
    NUVEC position;
    NUCOLOUR3 colour;
    NUVEC delta;
    NUVEC direction;
    NUVEC forward;
    GAMEOBJECT *target;
    GAMEOBJECT *other;
    NUVEC *origin;
    float *frame;
    float end;
    float first;
    float last;
    float nearest;
    float distance;
    int animation;
    int hit;
    int i;
    u16 angle;
    if (object->player.character_context == 23) {
        frame = AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0);
        if (frame == NULL) {
            return;
        }
        target = object->player.force_target;
        origin = GetZapOrigin(object);
        if (!(object->player.flags_e20 & 0x2000000)) {
            first = AnimListFrame(object->character_model, object->player.context_animation, 0);
            if (first >= 1.0f) {
                if (*frame >= first) {
                    object->player.flags_e20 |= 0x2000000;
                }
            } else {
                object->player.flags_e20 |= 0x2000000;
            }
            if (object->player.flags_e20 & 0x2000000) {
                AddGameDebris(WORLD->game_debris_sys, 2, origin);
                NewBuzz(object->player.pad->bound_pad, 0.1f);
                if (object->character_data->game_character->sfx_shoot != -1) {
                    PlaySfxById(object->character_data->game_character->sfx_shoot, &object->collision_position);
                } else {
                    PlaySfx("R2Zap", &object->collision_position);
                }
                if (target != NULL) {
                    angle = NuAtan2D(object->collision_position.x - target->collision_position.x,
                                     object->collision_position.z - target->collision_position.z);
                    position.x = NU_SIN_LUT(angle) * target->collision_radius + target->collision_position.x;
                    position.y = target->collision_position.y;
                    position.z = NU_COS_LUT(angle) * target->collision_radius + target->collision_position.z;
                    AddGameDebris(WORLD->game_debris_sys, 2, &position);
                    if (object->player_controlled && ExtrasCheats[19].on && (target->character_data->model_flags & 0x10)) {
                        objhitobj_noimpactsfx = 1;
                        if (ObjHitObj(object, target, -1, 1) != 2) {
                            DeactivatePlayer(target, 8.0f, NULL);
                        }
                    } else {
                        DeactivatePlayer(object->player.force_target, 8.0f, object);
                    }
                } else {
                    AddGameDebris(WORLD->game_debris_sys, 85, origin);
                }
            }
        }
        if (target != NULL) {
            end = NuAnimEndFrame((NUANIMDATA2 *)object->character_model->action_animations[object->player.context_animation]);
            first = AnimListFrame(object->character_model, object->player.context_animation, 1);
            if (first >= 1.0f && first < end) {
                last = AnimListFrame(object->character_model, object->player.context_animation, 2);
                if (last > first) {
                    if (last > end) {
                        last = end;
                    }
                    if (*frame >= first && *frame <= last) {
                        object->player.flags_e24 |= 8;
                        PlaySfx("ForceLightningLp", &target->collision_position);
                        if (object->player.dynamic_light_id != -1) {
                            rtlDynamicEnable(object->player.dynamic_light_id, 1);
                            distance = NuVecDist(&target->collision_position, &object->collision_position, &delta) * 0.5f;
                            rtlDynamicSetRadii(object->player.dynamic_light_id, distance, distance + 0.5f);
                            qrand();
                            colour.r = 0.0f;
                            colour.b = colour.g = qrand() < 0x8000 ? 2.0f : 0.25f;
                            rtlDynamicSetColours(object->player.dynamic_light_id, &colour, NULL);
                            position.x = delta.x * 0.5f + object->collision_position.x;
                            position.y = delta.y * 0.5f + object->collision_position.y;
                            position.z = delta.z * 0.5f + object->collision_position.z;
                            rtlDynamicSetPos(object->player.dynamic_light_id, &position);
                        }
                    }
                }
            }
        }
        SetObjAsHeadTarget(object, target, 2, 1.0f, 0.0f, 0.0f);
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        }
        return;
    }
    if (pressed) {
        if (object->id == 17 || object->id == 154) {
            if (!object->player.weapon_out && object->player.character_context != CONTEXT_WEAPON_OUT &&
                object->player.character_context != CONTEXT_WEAPON_IN) {
                if (object->player.weapon_draw_state == 0 && object->ground_flags && object->player.pad->input_magnitude == 0.0f) {
                    animation =
                        object->character_data->game_character->variant == 11 && (object->character_data->model_flags & 0x80) ? 134 : 17;
                    if (object->character_model->action_animations[animation] != NULL && object->player.pad->input_magnitude == 0.0f &&
                        (object->player.character_context == CHARACTER_CONTEXT_NONE ||
                         (CInfo[object->player.character_context].flags & 4))) {
                        SlowWeaponOut(object);
                        return;
                    }
                }
                FastWeaponOut(object, 1);
                return;
            }
            if (object->player.weapon_draw_state != 0 || !object->player.weapon_out) {
                return;
            }
        }
        if (object->character_model->action_animations[22] != NULL && object->ground_flags &&
            (object->player.character_context == CHARACTER_CONTEXT_NONE || (CInfo[object->player.character_context].flags & 4))) {
            nearest = 0.36f;
            object->player.force_target = NULL;
            NuVecRotateY(&forward, &v001, object->movement_facing_angle);
            other = Obj;
            for (i = 0; i < HIGHGAMEOBJECT; i++, other++) {
                if (other == object) {
                    continue;
                }
                hit = ZapTarget(other);
                if (!hit) {
                    if (!object->player_controlled || !(other->flags_1fc_word & 1) || !(other->flags_1fc_word & 0x1000) ||
                        other->dead != 0 || other->player.character_context == CHARACTER_CONTEXT_DEACTIVATED) {
                        continue;
                    }
                    if ((object->character_data->model_flags & 0x40) && other->character_data->game_character->variant == 0) {
                        hit = 1;
                    }
                    if (!((object->character_data->model_flags & 0x40) && other->id == 128) &&
                        !(ExtrasCheats[19].on && other->character_model->action_animations[67] != NULL) && !hit) {
                        continue;
                    }
                }
                distance = NuVecDistSqr(&other->collision_position, &object->collision_position, &direction);
                if (distance < nearest && direction.x * forward.x + direction.z * forward.z > 0.0f) {
                    nearest = distance;
                    object->player.force_target = other;
                }
            }
            object->player.character_context = 23;
            object->player.context_animation = 22;
            object->player.context_timer = AnimDuration(object->id, 22, 0.0f, 0.0f, 1);
            object->player.flags_e20 &= ~0x2000000;
            SetWeaponOut(object);
        }
    } else if (retract && (object->id == 17 || object->id == 154) && object->player.weapon_out && object->player.weapon_draw_state == 0 &&
               object->player.character_context != CONTEXT_WEAPON_IN && object->player.character_context != CONTEXT_WEAPON_OUT) {
        if (object->ground_flags && object->player.pad->input_magnitude == 0.0f) {
            animation = object->character_data->game_character->variant == 11 && (object->character_data->model_flags & 0x80) ? 133 : 16;
            if (object->character_model->action_animations[animation] != NULL &&
                (object->player.character_context == CHARACTER_CONTEXT_NONE || (CInfo[object->player.character_context].flags & 4))) {
                SlowWeaponIn(object);
                return;
            }
        }
        FastWeaponIn(object, 1);
    }
}

static void FireCode(GAMEOBJECT *object, int pressed, int held, float wait, int waits) {
    BOLTTYPE *bolt;
    GAMEOBJECT *target;
    GAMEOBJECT *collision_target;
    GIZFORCE *force;
    PART *part;
    NUVEC *spinner;
    NUVEC origin;
    NUVEC direction;
    NUVEC side;
    NUVEC position;
    float range;
    float range_squared;
    float factor;
    int bolt_id;
    int directed;
    int fire;
    int targeted;
    int remote;
    int animation;
    u16 angle;
    if (object->player.quick_shoot_timer > 0.0f) {
        object->player.quick_shoot_timer -= FRAMETIME;
    }
    if (BonusWinner != -1) {
        return;
    }
    if (object->player.character_context != CHARACTER_CONTEXT_NONE && object->player.character_context != CONTEXT_TURN &&
        object->player.character_context != CONTEXT_LOOP && object->player.character_context != CONTEXT_ROLL) {
        return;
    }
    if (object->dead) {
        return;
    }
    if (object->player.character_context == CONTEXT_LOOP) {
        factor = 1.0f - object->player.context_timer / object->player.context_duration;
        if (factor > 0.2f && factor < 0.666f) {
            return;
        }
    }
    if (waits && object->player.quick_shoot_timer > 0.0f) {
        fire = 0;
    } else if (pressed) {
        fire = 2;
    } else if (held && object->player.quick_shoot_timer <= 0.0f) {
        fire = 1;
    } else {
        fire = 0;
    }
    targeted = 0;
    remote = object->id == 42;
    if (!remote && !fire) {
        return;
    }
    if (Level == 136 && ((Player[0] != NULL && object == Player[0] && Player[0]->id == 205) ||
                         (Player[1] != NULL && object == Player[1] && Player[1]->id == 205))) {
        if (LevFlag[0] <= 0) {
            return;
        }
        LevFlag[0]--;
    }
    if (object->character_data->model_flags & 0x4000000) {
        switch (object->id) {
            case 38:
            case 110:
            case 115:
            case 134:
            case 139:
            case 140:
            case 143:
            case 144:
            case 151:
                bolt_id = 21;
                break;
            case 36:
                bolt_id = object->player.unknown_699[0] ? 20 : 19;
                break;
            default:
                bolt_id = 19;
                break;
        }
    } else {
        switch (object->id) {
            case 33:
                bolt_id = object->player.unknown_699[0] ? 9 : 7;
                if (bolt_id == 7 && (WORLD->level_idx == 152 || WORLD->level_idx == 86)) {
                    bolt_id = 8;
                }
                break;
            case 6:
            case 31:
                bolt_id = 6;
                break;
            case 25:
            case 26:
                bolt_id = 10;
                break;
            case 27:
            case 41:
                bolt_id = 11;
                break;
            case 32:
            case 123:
            case 177:
            case 193:
            case 204:
                bolt_id = WORLD->level_idx == 54 ? 13 : 12;
                break;
            case 129:
            case 133:
            case 155:
            case 175:
            case 195:
            case 205:
                bolt_id = 18;
                break;
            case 42:
                bolt_id = 22;
                break;
            default:
                bolt_id = 5;
                break;
        }
    }
    bolt = GetBoltTypeByID(bolt_id, WORLD);
    directed = !(bolt->flags & 0x2000);
    collision_target = object->player.collision_target;
    if (object->player_controlled) {
        angle = GetShootDirection(object);
        direction.x = NU_SIN_LUT(angle);
        direction.y = 0.0f;
        direction.z = NU_COS_LUT(angle);
        animation = object->player.context_animation;
        range = bolt->speed * bolt->lifetime;
        range_squared = range * range;
        object->player.context_animation = 2;
        GetFireOrigin(object, &origin, bolt_id);
        if (!(bolt->flags & 0x400)) {
            target = TargetGameObject(object, &origin, &direction, range, range_squared, 0, directed, 0, bolt_id);
            if (target != NULL) {
                targeted = SetObjTarget(object, target);
                if (VehicleArea && (target->character_data->model_flags & 0x2000)) {
                    NuVecRotateY(&side, &v001, NuAtan2D(target->velocity.x, target->velocity.z) + 0x4000);
                    factor = MoveFabs(side.x * direction.x + side.z * direction.z) * 0.5f;
                    factor = factor * bolt->lifetime;
                    position.x = target->velocity.x * factor + target->collision_position.x;
                    position.y = target->velocity.y * factor + target->collision_position.y;
                    position.z = target->velocity.z * factor + target->collision_position.z;
                    NuVecSub(&position, &position, &origin);
                    NuVecNorm(&position, &position);
                    NuVecScale(&position, &position, range);
                    NuVecAdd(&object->player.attack_target_position, &origin, &position);
                }
            } else if ((force = TargetForce(object, &origin, &direction, range, range_squared, 0, directed, 0, bolt_id)) != NULL) {
                targeted = SetForceTarget(object, force);
            } else if ((part = TargetPart(object, &origin, &direction, range, range_squared, directed, bolt_id)) != NULL) {
                targeted = SetPartTarget(object, part);
            } else if ((spinner = Spinner_Target(WORLD, &origin, &direction, range, range_squared, directed)) != NULL) {
                targeted = SetSpinnerTarget(object, spinner);
            } else if (bolt->flags & 0x200) {
                object->player.attack_target_position.x = object->velocity.x * bolt->lifetime + range * direction.x + origin.x;
                object->player.attack_target_position.y = origin.y;
                object->player.attack_target_position.z = object->velocity.z * bolt->lifetime + range * direction.z + origin.z;
                object->player.attack_target_velocity = v000;
                object->player.flags_e20 |= 0x2000;
            }
        }
        object->player.context_animation = animation;
        if (remote && targeted) {
            SetHeadTarget(object, &object->player.attack_target_position, 2, 1.0f, 0.0f, 0.0f);
            if (!fire) {
                object->player.collision_target = collision_target;
                object->player.flags_e20 &= ~0x2000;
                return;
            }
        }
    }
    if (fire) {
        ShootThisFrame(object, bolt_id, 3);
        object->player.quick_shoot_timer = wait;
        object->player.unknown_699[0] = !object->player.unknown_699[0];
        if (object->id == 205) {
            GameCam_Judder(GameCam, 0.1f, 0, NULL);
            GameCam_NewShake(GameCam, 0.5f, 0.5f, 1.0f);
        }
    }
}

static void AwkwardShapeCode(GAMEOBJECT *object) {
    NUVEC movement;
    float radii[8];
    NUVEC extension;
    int solid[8];
    int locators[8];
    NUVEC hit;
    NUVEC *position;
    int count;
    int i;
    if (!object->origin_joint_ready || !object->model_draw_result) {
        return;
    }
    count = 0;
    switch (object->id) {
        case 132:
            locators[0] = 1;
            radii[0] = 0.2f;
            solid[0] = 1;
            locators[1] = 2;
            radii[1] = 0.125f;
            solid[1] = 0;
            locators[2] = 3;
            radii[2] = 0.1f;
            solid[2] = 0;
            locators[3] = 4;
            radii[3] = 0.075f;
            solid[3] = 0;
            count = 4;
            break;
        case 101:
            locators[0] = 1;
            radii[0] = 0.25f;
            solid[0] = 1;
            count = 1;
            break;
        case 42:
            locators[0] = 7;
            radii[0] = 1.2f;
            solid[0] = 1;
            count = 1;
            break;
        case 155:
            locators[0] = 1;
            radii[0] = 0.25f;
            solid[0] = 0;
            count = 1;
            break;
        case 25:
            if (WORLD->level_idx == 140 && disable_narrow_socks) {
                locators[0] = 2;
                radii[0] = 0.325f;
                solid[0] = 0;
                count = 1;
            }
            break;
    }
    for (i = 0; i < count; i++) {
        if (object->character_model->points_of_interest[locators[i]] == NULL) {
            continue;
        }
        position = (NUVEC *)&object->player.locator_matrices[locators[i]]._30;
        PushAway(position, radii[i], NULL, NULL, NULL, object, 2.0f, 5);
        if (solid[i] && (object->player_controlled || (object->flags_ef4 & 0x10))) {
            NuVecSub(&movement, position, &object->collision_position);
            NuVecNorm(&extension, &movement);
            NuVecScale(&extension, &extension, radii[i]);
            NuVecAdd(&movement, &movement, &extension);
            if (NewRayCast(&object->collision_position, &movement, radii[i] * 0.5f, 0)) {
                NuVecAdd(&hit, &object->collision_position, &movement);
                PushAway(&hit, 10.0f, NULL, NULL, object, NULL, 3.0f, 1);
            }
        }
    }
}

extern "C" void TakeOverCode(GAMEOBJECT *object, int pressed) {
    GAMEOBJECT *target;
    GAMEOBJECT *nearest;
    NUVEC position;
    float fraction;
    float height;
    float nearest_distance;
    float distance;
    float range;
    float phase;
    unsigned int buttons;
    int animation;
    int i;
    if (object->player.character_context == CHARACTER_CONTEXT_GET_IN) {
        target = object->player.force_target;
        if (target == NULL) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            return;
        }
        object->player.context_timer += FRAMETIME;
        if (object->player.context_timer >= object->player.context_duration) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            if (object->flags_1fc & 0x80) {
                if (target->id == 42 && WORLD->level_idx == 140) {
                    Done_ATATTakeOver = 1;
                    GameCam_Blend(GameCam, 2.0f, 0.0f, 1);
                } else if (target->id == 130 || target->id == 159) {
                    Done_AnyGrabberTakeOver = 1;
                } else if (target->character_data->move_fn == Move_BEAST) {
                    Done_AnyBeastTakeOver = 1;
                } else {
                    Done_AnyVehicleTakeOver = 1;
                }
            }
            if (WORLD->grabber != NULL && (object->player.force_target->id == 130 || object->player.force_target->id == 159)) {
                PlaySfx("env_crane_in", &object->collision_position);
            } else {
                PlayLandSfx(object, 0);
            }
            NewBuzz(object->player.pad->bound_pad, 0.1f);
            TakeOverGameObject2(object, object->player.force_target, 1);
            return;
        }
        fraction = object->player.context_timer / object->player.context_duration;
        GetTakeOverPos(target, &position);
        object->position.x = (position.x - object->player.external_force.x) * fraction + object->player.external_force.x;
        object->position.y = (position.y - object->player.external_force.y) * fraction + object->player.external_force.y;
        object->position.z = (position.z - object->player.external_force.z) * fraction + object->player.external_force.z;
        height = target->bounds_half_height;
        if (object->player.context_animation == 6 && object->character_data->game_character->jump_height > height) {
            height = object->character_data->game_character->jump_height;
        }
        if (target->id == 42 && WORLD->level_idx == 140) {
            height = SpeederChaseATATInOutMul(&position, &object->player.external_force) * g_unk0064d504 * height;
        }
        phase = fraction * 32768.0f;
        object->position.y += NU_SIN_LUT_F(phase) * height;
        object->facing_angle = object->movement_facing_angle = object->movement_angle =
            (int)(object->player.unknown_662 + RotDiff(object->player.unknown_662, object->player.force_target->movement_angle) *
                                                   (1.0f - (NU_SIN_LUT_F(phase + 16384.0f) + 1.0f) * 0.5f));
        return;
    }
    object->player.flags_e24 &= ~0x80;
    target = object->player.takeover_source;
    if (target != NULL) {
        if (object->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER) {
            if (!players_cannot_exit_speeder || target->id != 25) {
                buttons = target->player.pad->buttons_pressed;
                if (object->flags_ef0 & 0x40000000) {
                    buttons &= ~0x40;
                }
                if (target->player.character_context != CHARACTER_CONTEXT_TURN && (buttons & 0x50)) {
                    ReleaseTakeOver(object);
                    if (object->flags_1fc & 0x80) {
                        Done_AnyGetOut = 1;
                    }
                    return;
                }
            }
            SetTakeOverPosition(object, NULL);
            object->player.takeover_timer = 1.0f;
        } else if (object->character_data->game_character->variant == 12) {
            if (CurrentAnim(&object->anim_packet) == 3 || CurrentAnim(&object->anim_packet) == 23) {
                animation = 139;
            } else {
                animation = 138;
            }
            if (object->player.takeover_source->character_model->action_animations[animation] != NULL) {
                object->player.takeover_source->player.context_animation = animation;
            }
        }
        return;
    }
    if (object->player.takeover_timer >= 0.0f) {
        object->player.takeover_timer -= FRAMETIME;
        return;
    }
    if (!MiniCutCam && (object->flags_1fc & 0x80) && !object->dead && object->player.takeover_timer <= 0.0f &&
        object->player.character_context != 44 &&
        (object->player.character_context == CHARACTER_CONTEXT_NONE ||
         (object->player.character_context == CONTEXT_JUMP && object->player.action_movement_state != 3 &&
          object->player.action_movement_state != 4))) {
        nearest = NULL;
        nearest_distance = 9.0f;
        if (object->ground_flags) {
            for (i = 0, target = Obj; i < HIGHGAMEOBJECT; i++, target++) {
                if (target->flags_1fc_bit_0 && target->character && !target->dead && target->player_index == -1 &&
                    target->player.takeover_source == NULL && (target->character_data->game_character->flags & 0x40) &&
                    (!(target->character_data->model_flags & 0x40000000) ||
                     (target->player.character_context != CHARACTER_CONTEXT_DEACTIVATED &&
                      target->player.character_context != CONTEXT_BUCK)) &&
                    !(target->portal_flags & 0x200000)) {
                    if (object->character_data->model_flags & 0x40) {
                        if (target->id != 159) {
                            continue;
                        }
                    } else if (target->id == 159) {
                        continue;
                    }
                    if (target->id == 42 && WORLD->level_idx == 140) {
                        if (object->floor_surface == 19) {
                            nearest = target;
                        }
                    } else if (!(object->collision_min.y > target->collision_max.y) &&
                               !(object->collision_max.y < target->collision_min.y)) {
                        range = target->bounds_radius + target->bounds_radius + object->bounds_radius;
                        position.x = target->collision_position.x - object->collision_position.x;
                        position.z = target->collision_position.z - object->collision_position.z;
                        if (position.x * object->facing_direction.x + position.z * object->facing_direction.z > 0.0f) {
                            distance = position.x * position.x + position.z * position.z;
                            if (distance < range * range && distance < nearest_distance) {
                                nearest = target;
                                nearest_distance = distance;
                            }
                        }
                    }
                }
            }
            if (nearest != NULL) {
                if (pressed || (nearest->id == 42 && WORLD->level_idx == 140)) {
                    TakeOver2GetIn(object, nearest);
                } else {
                    object->player.flags_e24 |= 0x80;
                    nearest->player.flags_e24 |= 0x40;
                }
            }
        }
    }
}

/* The blast of a combat roll starts and ends with other animations when a character without its own gun does it. */
#define COMBATROLL_ANIMATION(object, own, borrowed)                                                                                        \
    ((object)->character_data->game_character->variant == 11 && ((object)->character_data->model_flags & CHARACTER_MODEL_BLASTER)          \
         ? (borrowed)                                                                                                                      \
         : (own))

static void JumpCode(GAMEOBJECT *object, int pressed, int held, unsigned int kinds, int attack, int attack_held, int colour) {
    NUVEC start;
    NUVEC end;
    GAMEOBJECT *other;
    GAMEOBJECT *target;
    float *time;
    float frame;
    float amount;
    float height;
    float speed;
    float nearest;
    float distance;
    int turned = -1;
    int again;
    int sound;
    int count;
    int i;
    if (object->player.jump_reentry_timer > 0.0f) {
        object->player.jump_reentry_timer -= FRAMETIME;
    }
    if (object->player.unknown_5b8[1] > 0.0f) {
        object->player.unknown_5b8[1] -= FRAMETIME;
    }
    if (object->player.character_context == CONTEXT_FALL_LAND || object->player.character_context == CONTEXT_LAND ||
        object->player.character_context == 3 || object->player.character_context == 4 || object->player.character_context == 13 ||
        object->player.character_context == 14 || object->player.character_context == 42) {
        if (object->player.character_context == 13 && !(object->player.flags_e20 & 0x2000000) && object->id != 189) {
            frame = AnimListFrame(object->character_model, object->player.context_animation, 0);
            if (frame > 0.0f) {
                time = AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0);
                if (time != NULL && *time >= frame) {
                    FUN_0048fe90(object, 1);
                    if ((kinds & 0x50) == 0x40) {
                        NonJediLungeHit(object);
                        if (object->id == 97) {
                            PlaySfx("fs_gamorr_land", &object->lower_position);
                        }
                    }
                }
            }
        }
        if (pressed && object->player.character_context != 13 && object->player.character_context != 14 &&
            object->player.character_context != 42) {
            goto jump;
        }
        if (((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) || object->player.character_context != CONTEXT_FALL_LAND ||
             object->player.context_animation != 91) &&
            object->player.character_context != 13 && object->player.character_context != 14 && object->player.character_context != 42 &&
            object->player.pad->input_magnitude > 0.0f && !(object->player.tag_flags & 4)) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            return;
        }
        if (object->player.character_context == 42 && object->character_model->action_animations[89] != NULL) {
            if (attack) {
                object->player.landing_followup = 2;
            } else if (pressed) {
                object->player.landing_followup = 1;
            }
        }
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            if (object->player.character_context == 42) {
                if (object->player.landing_followup == 2) {
                    object->player.unknown_699[1] = 0;
                    object->facing_angle = object->movement_facing_angle = object->movement_angle =
                        GetInputAngle(object, object->player.pad);
                    StartQuickShoot(object, 89);
                    object->player.quick_shoot_timer = 0.1f;
                    return;
                }
                if (object->player.landing_followup == 1) {
                    goto jump;
                }
                object->player.character_context = CHARACTER_CONTEXT_NONE;
                return;
            }
            if (object->player.character_context == 13 && !(object->player.flags_e20 & 0x2000000) && object->id != 189) {
                FUN_0048fe90(object, 1);
                if ((kinds & 0x50) == 0x40) {
                    NonJediLungeHit(object);
                    if (object->id == 97) {
                        PlaySfx("fs_gamorr_land", &object->lower_position);
                    }
                }
            }
            if ((object->player.character_context == 13 || object->player.character_context == 14) && attack_held) {
                StartHold(object);
                return;
            }
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        } else if (object->player.character_context == 14 && object->id != 5 && object->id != 222 && object->id != 55 && object->id != 59 &&
                   object->id != 189) {
            count = ParticlesPerSecond(25.0f, FRAMETIME);
            FindSlamOrigin(object, &start, &end);
            AddGameDebrisRot(WORLD->game_debris_sys, colour, &start, ParticlesPerSecond(20.0f, FRAMETIME), 0, 0);
            for (i = 0; i < count; i++) {
                NUVEC position;
                amount = qrand();
                amount = (amount * (1.0f / 65535.0f));
                position.x = (end.x - start.x) * amount + start.x;
                position.y = (end.y - start.y) * amount + start.y;
                position.z = (end.z - start.z) * amount + start.z;
                AddGameDebrisRot(WORLD->game_debris_sys, colour, &position, 1, 0, 0);
            }
        }
    } else if (object->player.character_context == CONTEXT_JUMP) {
        if ((object->player.flags_e20 & 0x20000000) && !held) {
            object->player.flags_e20 &= ~0x20000000;
        }
        if (object->velocity.y < 0.0f) {
            object->player.airborne_collision_target = NULL;
        }
        if (object->player.action_movement_state == 5 && object->player.jump_variant_state == 2 && object->player.unknown_5b8[0] > 0.0f) {
            object->player.unknown_5b8[0] -= FRAMETIME;
            if (object->player.unknown_5b8[0] <= 0.0f) {
                object->player.jump_variant_state = 3;
            }
        }
        object->player.context_timer += FRAMETIME;
        if ((object->player.action_movement_state == 7 || object->player.action_movement_state == 2 ||
             object->player.action_movement_state == 0) &&
            object->player.context_timer >= 2.0f && object->position.y >= object->start_position.y && !object->ground_flags) {
            object->player.jump_reentry_timer = 0.0f;
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            object->player.fall_animation_timer = MINFALLTIME;
            return;
        }
        if ((object->player.action_movement_state == 5 && (object->ground_flags & 1)) ||
            (object->player.action_movement_state != 5 && object->ground_flags && object->player.context_timer >= 0.1f) ||
            ((object->player.action_movement_state == 4 || object->player.action_movement_state == 3) &&
             object->player.context_timer >= 2.5f)) {
            again = 0;
            if (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) {
                object->portal_flags |= 0x100;
            }
            if (held && !(object->player.flags_e20 & 0x20000000) && object->player.action_movement_state != 3 &&
                object->player.action_movement_state != 4 && object->player.action_movement_state != 5 &&
                object->player.action_movement_state != 7) {
                if ((object->player.action_movement_state == 1 && object->player.pad->input_magnitude > 0.0f &&
                     (object->player.flags_e20 & 0x40000000) &&
                     abs(RotDiff(object->movement_facing_angle, object->player.unknown_660)) > 0x6aaa) ||
                    (object->player.action_movement_state == 2 && object->player.pad->input_magnitude > 0.0f &&
                     (object->player.flags_e20 & 0x40000000) &&
                     abs(RotDiff(object->movement_facing_angle, object->player.unknown_660)) < 0x1555)) {
                    turned = 1;
                }
                again = 1;
            }
            sound = 0;
            if (object->player.action_movement_state == 3 && object->character_model->action_animations[32] != NULL) {
                NewRumble(object->player.pad->bound_pad, 0.6f);
                object->player.character_context = 13;
                object->player.context_animation = 32;
                object->player.context_timer = AnimDuration(object->id, 32, 0.0f, 0.0f, 1);
                object->player.jump_reentry_timer = 0.0f;
                object->player.flags_e20 &= ~0x2000000;
                if (!again) {
                    ResetAnimPacket(&object->anim_packet, -1);
                }
                sound = 1;
                if (object->id == 1) {
                    FUN_0048fe90(object, 1);
                }
            } else if (object->player.action_movement_state == 4 && object->character_model->action_animations[34] != NULL) {
                GameCam_Judder(GameCam, 0.5f, 0, &object->collision_position);
                NewRumble(object->player.pad->bound_pad, 0.75f);
                if (g_unk00643a86) {
                    object->player.slam_effect = 3;
                } else if (object->id == 55) {
                    object->player.slam_effect = qrand() < 0x8000 ? 1 : 2;
                } else if (colour != -1) {
                    object->player.slam_effect = colour;
                } else {
                    object->player.slam_effect = 1;
                }
                object->player.character_context = 14;
                object->player.context_animation = 34;
                object->player.context_timer = AnimDuration(object->id, 34, 0.0f, 0.0f, 1);
                object->player.jump_reentry_timer = 0.0f;
                if (!again) {
                    ResetAnimPacket(&object->anim_packet, -1);
                }
                sound = 2;
            } else if (object->player.action_movement_state == 2 && object->character_model->action_animations[19] != NULL) {
                if (!(object->player.flags_e20 & 0x8000000)) {
                    object->movement_angle += 0x8000;
                    object->facing_angle += 0x8000;
                    object->movement_facing_angle += 0x8000;
                    if (!again) {
                        ResetAnimPacket(&object->anim_packet, -1);
                    }
                }
                object->player.jump_reentry_timer = 0.0f;
                if (object->player.pad->input_magnitude == 0.0f) {
                    object->player.character_context = 4;
                    if ((object->player.flags_e20 & 0x8000000) && object->character_model->action_animations[13] != NULL) {
                        object->player.context_animation = 13;
                    } else {
                        object->player.context_animation = 19;
                    }
                    object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
                } else {
                    object->player.character_context = CHARACTER_CONTEXT_NONE;
                }
            } else if (object->player.action_movement_state == 1 && object->character_model->action_animations[13] != NULL) {
                object->player.jump_reentry_timer = 0.0f;
                if (object->player.pad->input_magnitude == 0.0f) {
                    object->player.character_context = 3;
                    object->player.context_animation = 13;
                    object->player.context_timer = AnimDuration(object->id, 13, 0.0f, 0.0f, 1);
                    if (!again) {
                        ResetAnimPacket(&object->anim_packet, -1);
                    }
                } else {
                    object->player.character_context = CHARACTER_CONTEXT_NONE;
                }
            } else if (object->player.action_movement_state == 7 &&
                       object->character_model->action_animations[COMBATROLL_ANIMATION(object, 32, 132)] != NULL) {
                NewRumble(object->player.pad->bound_pad, 0.4f);
                object->player.character_context = 42;
                object->player.context_animation = COMBATROLL_ANIMATION(object, 32, 132);
                object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
                object->player.jump_reentry_timer = 0.0f;
                object->player.flags_e20 &= ~0x2000000;
                if (!again) {
                    ResetAnimPacket(&object->anim_packet, -1);
                }
                object->player.landing_followup = 0;
                sound = 1;
                if (object->character_model->action_animations[89] != NULL) {
                    if (attack_held) {
                        object->player.landing_followup = 2;
                    } else if (held && !(object->player.flags_e20 & 0x20000000)) {
                        object->player.landing_followup = 1;
                    }
                }
            } else if (object->player.action_movement_state == 0 && object->player.jump_sequence > 1 &&
                       ((!(object->player.flags_e20 >> 31) && object->character_model->action_animations[10] != NULL) ||
                        ((object->player.flags_e20 >> 31) && (object->character_model->action_animations[10] != NULL ||
                                                              object->character_model->action_animations[21] != NULL)))) {
                object->player.jump_reentry_timer = 0.0f;
                if (object->player.pad->input_magnitude == 0.0f) {
                    if (object->player.fall_animation_timer >= MINFALLTIME) {
                        StartFallLand(object);
                    } else {
                        object->player.character_context = CONTEXT_LAND;
                        if ((object->player.flags_e20 >> 31) && object->character_model->action_animations[21] != NULL) {
                            object->player.context_animation = 21;
                        } else if (object->id == 55 && WEAPON_AWAY(object)) {
                            object->player.context_animation = 130;
                        } else {
                            object->player.context_animation = 10;
                        }
                        object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
                        if (!again) {
                            ResetAnimPacket(&object->anim_packet, -1);
                        }
                    }
                } else {
                    object->player.character_context = CHARACTER_CONTEXT_NONE;
                }
            } else if ((object->player.action_movement_state == 0 || object->player.action_movement_state == 6) &&
                       object->character_model->action_animations[7] != NULL && object->player.pad->input_magnitude == 0.0f) {
                if (object->player.fall_animation_timer >= MINFALLTIME) {
                    StartFallLand(object);
                } else {
                    object->player.character_context = CONTEXT_FALL_LAND;
                    if (object->id == 55 && WEAPON_AWAY(object)) {
                        object->player.context_animation = 129;
                    } else {
                        object->player.context_animation = 7;
                    }
                    object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
                    object->player.jump_reentry_timer = 0.2f;
                    if (!again) {
                        ResetAnimPacket(&object->anim_packet, -1);
                    }
                }
            } else {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
                object->player.jump_reentry_timer = 0.2f;
                if (object->player.action_movement_state == 5) {
                    object->player.unknown_5b8[1] = g_unk0066ac04;
                }
            }
            PlayLandSfx(object, sound);
            if (!again) {
                return;
            }
            UpdateLastSafePosition(object);
            goto jump;
        }
        if (attack && (kinds & 0x50) && object->player.action_movement_state != 7 && (object->player.flags_e20 & 0x80000) &&
            object->player.weapon_draw_state == 0 && object->player.unknown_693 == 0 &&
            (object->player.action_movement_state == 0 || object->player.action_movement_state == 1 ||
             object->player.action_movement_state == 2)) {
            if (object->player.jump_sequence < 2 && object->id != 59 && object->player.action_movement_state != 1 &&
                object->player.action_movement_state != 2) {
                if (!(object->player.flags_e24 & 1) && object->character_model->action_animations[31] != NULL) {
                    object->player.force_target = NULL;
                    object->player.force_opponent = NULL;
                    object->player.action_movement_state = 3;
                    object->player.context_animation = 31;
                    object->player.context_timer = 0.0f;
                    if (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) {
                        object->portal_flags |= 0x100;
                    }
                    object->player.jump_sequence = 0;
                    object->velocity.y = object->character_data->game_character->lunge_jump_speed;
                    if (object->id != 189) {
                        PlaySfx(object->id != 97 ? (char *)"SaberMove01" : (char *)"wpn_axe_swing", &object->collision_position);
                    }
                    PlayJumpSfx(object, 3);
                    NewRumble(object->player.pad->bound_pad, 0.5f);
                    target = NULL;
                    if (object->id != 189) {
                        NUVEC delta;
                        NUVEC direction;
                        nearest = 100000000.0f;
                        NuVecRotateY(&direction, &v001, object->movement_facing_angle);
                        for (i = 0, other = Obj; i < HIGHGAMEOBJECT; i++, other++) {
                            if (other != object && other->character && !other->dead &&
                                ((other->flags_1f8 ^ object->flags_1f8) & APIOBJECT_SIDE_BADDIE)) {
                                distance = NuVecXZDistSqr(&other->position, &object->position, &delta);
                                if (distance > 0.0f && distance < 4.0f && delta.x * direction.x + delta.z * direction.z > 0.0f &&
                                    distance < nearest) {
                                    target = other;
                                    nearest = distance;
                                }
                            }
                        }
                    }
                    if (target != NULL) {
                        object->player.force_target = target;
                    } else if ((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && object->id != 189) {
                        object->player.force_opponent = ForceOpponent(object, 4.0f, 0.0f, 3);
                    }
                }
            } else if ((kinds & 0x10) && !(object->player.flags_e24 & 1) && object->character_model->action_animations[33] != NULL) {
                if (object->player.action_movement_state == 1 || object->player.action_movement_state == 2) {
                    ResetAnimPacket(&object->anim_packet, -1);
                    if (object->player.action_movement_state == 2 && !(object->player.flags_e20 & 0x8000000)) {
                        object->movement_angle += 0x8000;
                        object->facing_angle += 0x8000;
                        object->movement_facing_angle += 0x8000;
                    }
                }
                object->player.action_movement_state = 4;
                object->player.context_animation = 33;
                object->player.context_timer = 0.0f;
                if (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) {
                    object->portal_flags |= 0x100;
                }
                object->player.jump_sequence = 0;
                object->velocity.y = object->character_data->game_character->slam_jump_speed;
                PlaySfx(object->id == 97 || object->id == 189 ? (char *)"wpn_axe_swing" : (char *)"SaberMove01",
                        &object->collision_position);
                PlayJumpSfx(object, 4);
                NewRumble(object->player.pad->bound_pad, 0.5f);
            }
        } else if ((kinds & 8) && pressed && object->player.action_movement_state == 0 && object->player.jump_sequence < 2 &&
                   object->velocity.y > -1.25f &&
                   (object->id == 94 || object->character_data->game_character->variant == CHARVARIANT_FETT || (kinds & 0x10) ||
                    object->character_model->action_animations[31] != NULL)) {
            if (object->character_data->game_character->variant == CHARVARIANT_FETT) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
                object->player.jump_variant_state = 1;
                object->player.unknown_5b8[0] = 0.0f;
                FastWeaponOut(object, 1);
                return;
            }
            if ((kinds & 0x10) || object->id == 94) {
                height = object->character_data->game_character->second_jump_height;
            } else {
                height = object->character_data->game_character->jump_height;
            }
            height -= object->collision_min.y - object->player.unknown_608;
            if (height > 0.0f) {
                height = height * object->character_data->game_character->gravity * -2.0f;
                speed = NuFsqrt(height);
                if (speed > object->velocity.y) {
                    object->velocity.y = speed;
                }
            }
            object->player.jump_sequence++;
            object->player.flags_e20 |= 0x80000000;
            if (!(kinds & 0x10) && object->id != 94) {
                object->player.action_movement_state = 7;
                object->player.context_animation = COMBATROLL_ANIMATION(object, 31, 131);
            } else {
                object->player.action_movement_state = 0;
                if (object->character_model->action_animations[14] != NULL) {
                    object->player.context_animation = 14;
                } else if (object->id == 55 && WEAPON_AWAY(object)) {
                    object->player.context_animation = 128;
                } else {
                    object->player.context_animation = 9;
                }
            }
            object->player.context_timer = 0.0f;
            object->player.flags_e20 |= 0x20000000;
            object->player.unknown_693 = 0;
            PlayJumpSfx(object, 1);
            if (!(kinds & 0x10)) {
                object->player.flags_e20 |= 0x1000;
            }
        }
    } else if (((pressed && (!(kinds & 0x20) || (object->player.character_context != CONTEXT_WEAPON_IN && !WEAPON_AWAY(object)))) ||
                ((kinds & 0x20) && (object->player.flags_e20 & 0x80000) && object->player.weapon_draw_state == 0 &&
                 object->player.character_context != CONTEXT_WEAPON_IN && object->player.pad->input_magnitude > 0.0f)) &&
               (object->ground_flags || object->player.ground_contact_grace_timer > 0.0f) &&
               (object->player.character_context == CHARACTER_CONTEXT_NONE || object->player.character_context == CONTEXT_WEAPON_IN ||
                object->player.character_context == CONTEXT_WEAPON_OUT) &&
               (!(kinds & 4) ||
                (!(object->player.unknown_5b8[1] > 0.0f) && (!object->in_water || object->player.communicate_blend == 0.0f)))) {
    jump:
        if (object->player.character_context == CONTEXT_WEAPON_OUT) {
            FastWeaponOut(object, 0);
        } else if (object->player.character_context == CONTEXT_WEAPON_IN) {
            FastWeaponIn(object, 0);
        }
        object->player.unknown_693 = 0;
        if (object->player.jump_reentry_timer <= 0.0f) {
            object->player.jump_sequence = 0;
        }
        if ((kinds & 2) && (object->player.delayed_turn_timer > 0.0f || turned == 1)) {
            if (object->id == 55) {
                StartBackFlip(object);
                return;
            }
            object->player.action_movement_state = 1;
            object->player.context_animation = 12;
            ResetAnimPacket(&object->anim_packet, 12);
            object->velocity.y = object->character_data->game_character->second_jump_speed;
        } else {
            if (kinds & 4) {
                object->player.action_movement_state = 5;
            } else {
                object->player.action_movement_state = 0;
            }
            if (object->id == 55 && WEAPON_AWAY(object)) {
                object->player.context_animation = 127;
            } else {
                object->player.context_animation = 6;
            }
            if (!pressed && (kinds & 0x20)) {
                object->player.unknown_693 = qrand() / 0x5556 + 1;
                if (object->player.unknown_693 == 1) {
                    object->player.context_animation = 3;
                } else {
                    object->player.context_animation = object->player.unknown_693 == 2 ? 23 : 29;
                }
            } else {
                object->player.unknown_693 = 0;
            }
            if (!(kinds & 1)) {
                object->player.jump_sequence = 0;
            }
            object->player.jump_sequence++;
            if (object->player.jump_sequence > 1) {
                if (object->id == 55 && WEAPON_AWAY(object) && object->character_model->action_animations[128] != NULL) {
                    object->player.context_animation = 128;
                } else if (object->character_model->action_animations[9] != NULL) {
                    object->player.context_animation = 9;
                }
                object->velocity.y = object->character_data->game_character->second_jump_speed;
                ResetAnimPacket(&object->anim_packet, object->player.context_animation);
                object->player.flags_e20 &= ~0x80000000;
            } else {
                object->velocity.y = object->character_data->game_character->jump_speed;
                if (object->player.action_movement_state != 5) {
                    ResetAnimPacket(&object->anim_packet, object->player.context_animation);
                }
            }
        }
        object->player.character_context = CONTEXT_JUMP;
        object->player.context_timer = 0.0f;
        object->player.flags_e20 &= ~0x1000;
        if (object->player.unknown_693 == 0 && object->player.action_movement_state == 1) {
            object->player.context_animation = 12;
        }
        object->ground_flags = 0;
        object->terrain_contact_mask = 0;
        object->player.delayed_turn_timer = 0.0f;
        object->player.flags_e20 |= 0x20000000;
        object->player.unknown_608 = object->collision_min.y;
        if (kinds & 4) {
            object->player.unknown_5b8[0] = object->character_data->game_character->jump_hold_duration;
            if (!(object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                object->player.unknown_5b8[0] *= 1.5f;
            }
            object->player.jump_variant_state = 1;
        }
        object->player.flags_e24 &= ~1;
        object->player.unknown_5c8[0] = 0.0f;
        object->player.airborne_collision_target = NULL;
        PlayJumpSfx(object, object->player.jump_sequence > 1);
        if (object->ground_layer == 1 && object->collision_min.y < object->water_height) {
            AddGameDebrisXYZ(WORLD->game_debris_sys, 11, object->collision_position.x, object->water_height, object->collision_position.z);
            PlaySfx("FS_WaterOut", &object->collision_position);
            FUN_0048f340(object);
        }
    }
}

static void FUN_004a29d0(GAMEOBJECT *object, GIZFORCE *force) {
    object->player.flags_e20 |= 0x400000;
    object->player.glow_pending = force;
    object->player.glow_pending_kind = 0;
    if (force != NULL) {
        SetHeadTarget(object, &force->position, 1, 2.0f, 5.0f, 10.0f);
    }
}

/* A force object that is put on others. */
static void ForceCode(GAMEOBJECT *object, int pressed, int held, int jedi) {
    GIZFORCE *forces[384];
    int indices[384];
    int types[384];
    float distances[384];
    NUVEC delta = {0.0f, 0.0f, 0.0f};
    NUVEC direction;
    GIZFORCE *force;
    float waiting_time = 0.0f;
    GIZFORCE *waiting = NULL;
    GIZFORCEGROUP *group;
    GIZFORCEBLOWUP *blowup;
    NUINSTANIM *animation;
    float *value;

    float nearest;
    float radius_squared;
    float distance;
    float x;
    float y;
    float z;
    float end;
    int waiting_index = 0;
    int waiting_type = -1;
    int shakes = 0;
    int count;
    int busy;
    int check_sight;
    int stacked;
    int platform;
    int index;
    int i;
    int j;
    if (WORLD->unknown_7e8 || SHOPACTIVE) {
        return;
    }
    object->player.force_in_reach = NULL;
    if (jedi) {
        object->player.engine_level =
            SeekLinearF(object->player.engine_level, object->player.character_context == 8 ? 1.0f : 0.0f, FRAMETIME);
        if (object->player.engine_level > 0.0f) {
            PlaySfxAndSetVolume("JForceUse", &object->collision_position, object->player.engine_level);
        }
    }
    if (object->player.character_context == 8) {
        AlertSurroundingCreatures(object, &object->collision_position);
        if (object->player.context_timer > 0.0f) {
            object->player.context_timer -= FRAMETIME;
        }
        if (((object->player.pad->runtime_flags & 4) || (held && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE))) && jedi) {
            if (object->player.context_timer < 0.2f) {
                object->player.context_timer = 0.2f;
            }
        } else if (object->player.context_timer <= 0.0f) {
            EndForce(object, 0);
        }
        if ((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && object->model_draw_result &&
            object->player.camera_screen_position.z > 0.0f &&
            (object->player.camera_screen_position.x < -0.85f || object->player.camera_screen_position.x > 0.85f)) {
            EndForce(object, 0);
        }
        if (object->player.gizforce_target != NULL && !NuSpecialGetVisibilityFn(&object->player.gizforce_target->special)) {
            EndForce(object, 0);
        }
        if (object->player.character_context == 8) {
            object->player.gizforce_target->user = object;
            animation = NuSpecialGetInstAnim(&object->player.gizforce_target->special);
            if (animation != NULL && animation->playing && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                ConstantForceRumble(object->player.pad->bound_pad, (qrand() * (1.0f / 65535.0f)) * 0.5f, object->object_id * 0.3f);
            }
            if (Level == 97 && object->id == 153) {
                if (LevForceObj[0] == object->player.gizforce_target) {
                    end = NuAnimEndFrameOld(object->player.gizforce_target->special.scene->instanimdata[animation->anim_ix]);
                    if (animation->playing && animation->ltime > end * 0.5f) {
                        EndForce(object, 0);
                        PlaySfx("JForcePush", &object->collision_position);
                    }
                }
            } else if (dagobah_training && object->player.rider == NULL && !FreePlay) {
                EndForce(object, 0);
                PlaySfx("JForcePush", &object->collision_position);
            }
            if (object->player.gizforce_target != NULL &&
                (((object->character_data->model_flags & CHARACTER_MODEL_JEDI) && object->player.gizforce_target->config->light_side) ||
                 ((object->character_data->model_flags & CharCategory[1].model_flags) == CharCategory[1].model_flags &&
                  (object->player.gizforce_target->config->flags & 9)))) {
                stacked = FORCE_IS_STACK(object->player.gizforce_target);
                if (stacked) {
                    if (object->player.gizforce_target->height != -1 &&
                        WORLD->force_stacks[object->player.gizforce_target->config->group_index].first != NULL) {
                        object->player.gizforce_target = WORLD->force_stacks[object->player.gizforce_target->config->group_index].first;
                    }
                    if (object->player.gizforce_target->flags & 1) {
                        if ((!object->player.gizforce_target->flags) & 0x80) {
                            object->player.gizforce_target->user->player.character_context = CHARACTER_CONTEXT_NONE;
                            EndForce(object->player.gizforce_target->user, 0);
                        }
                        StartForceUnstack(object->player.gizforce_target);
                    }
                }
                if (!object->player.gizforce_target->complete) {
                    object->player.gizforce_target->user = object;
                    if (object->player.gizforce_target->config->type == 1) {
                        index = object->player.gizforce_target->config->group_index;
                        for (i = 0; i < WORLD->force_groups[index].count; i++) {
                            WORLD->force_groups[index].forces[i]->user = object;
                        }
                    }
                    object->player.gizforce_target->flags |= 0x40;
                    object->player.gizforce_target->flags |= 2;
                    object->player.gizforce_target->flags |= 0x1000;
                    object->player.gizforce_target->flags &= ~0x4000;
                    object->player.gizforce_target->flags &= ~0x8000;
                    if (!stacked) {
                        object->player.gizforce_target->flags &= ~0x80;
                    }
                    ProcessForceObject(object->player.gizforce_target);
                    object->player.flags_e20 |= 0x400000;
                    object->player.glow_pending = object->player.gizforce_target;
                    object->player.glow_pending_kind = 0;
                    ConstantForceRumble(object->player.pad->bound_pad, (qrand() * (1.0f / 65535.0f)) * 0.3f, object->object_id * 0.3f);
                }
            }
            if (object->player.gizforce_target != NULL && (object->player.gizforce_target->flags & 1) &&
                !(object->player.gizforce_target->config->flags & 0x1000)) {
                EndForce(object, 0);
            }
        } else if (object->player.gizforce_target != NULL && object->player.gizforce_target->user != NULL) {
            object->player.gizforce_target->user = NULL;
            object->player.gizforce_target->flags &= ~2;
            object->player.gizforce_target->flags &= ~0x1000;
            switch (object->player.gizforce_target->config->type) {
                case 0x10:
                case 0x20:
                    value = &object->player.gizforce_target->offset.x;
                    object->player.gizforce_target->offset.y = 0.0f;
                    object->player.gizforce_target->offset.z = 0.0f;
                    break;
                case 0x100:
                case 0x200:
                    object->player.gizforce_target->offset.x = 0.0f;
                    object->player.gizforce_target->offset.y = 0.0f;
                    value = &object->player.gizforce_target->offset.z;
                    break;
                case 0x40:
                case 0x80:
                    object->player.gizforce_target->offset.x = 0.0f;
                    value = &object->player.gizforce_target->offset.y;
                    object->player.gizforce_target->offset.z = 0.0f;
                    break;
                default:
                    object->player.gizforce_target->offset.x = 0.0f;
                    value = &object->player.gizforce_target->offset.y;
                    object->player.gizforce_target->offset.z = 0.0f;
                    break;
            }
            if (object->player.gizforce_target->config->type != 0x40 && object->player.gizforce_target->config->type != 0x80) {
                SetForceOffset(NuSpecialGetInstanceMtx(&object->player.gizforce_target->special), object->player.gizforce_target->origin,
                               *value, object->player.gizforce_target->config->type);
            }
            if (object->player.gizforce_target->config->type == 1) {
                group = object->player.gizforce_target->group;
                for (i = 0; i < group->count; i++) {
                    force = group->forces[i];
                    force->user = NULL;
                    if (force != object->player.gizforce_target) {
                        force->flags &= 0xeffd;
                    }
                }
            }
        }
        return;
    }
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    force = NULL;
    if (object->player.pad->runtime_flags & 4) {
        if (object->player.gizforce_target != NULL) {
            if ((object->player.gizforce_target->config->flags & 0x20) && (object->player.gizforce_target->config->flags & 8) &&
                !(object->player.gizforce_target->flags & 0x103)) {
                force = NULL;
            } else {
                force = object->player.gizforce_target;
            }
        }
    }
    if (force == NULL) {
        if (object->creature && object->player.character_context != CONTEXT_EATEN) {
            return;
        }
        direction.x = NU_SIN_LUT(object->movement_facing_angle);
        direction.z = NU_COS_LUT(object->movement_facing_angle);
        if ((object->ground_flags || VehicleArea) &&
            (object->player.character_context == CHARACTER_CONTEXT_NONE || (CInfo[object->player.character_context].flags & 4))) {
            busy = 0;
        } else {
            busy = 1;
        }
        count = 0;
        check_sight = object->player.gizforce_los_info != NULL && !VehicleArea;
        for (i = 0; i < g_unk037122a0; i++) {
            force = g_unk03711540[i];
            if ((object->player.flags_e20 & 0x400000) && force->config->type != 0x2000) {
                continue;
            }
            if ((g_unk0064d514 & force->config->type) || (force->flags & 0x102) || (force->config->type != 0x2000 && busy)) {
                continue;
            }
            if (!FORCE_IS_STACK(force) && (force->flags & 1) && !(force->config->flags & 0x1000) && force->config->time == 0.0f) {
                continue;
            }
            if ((force->flags & 1) && force->config->time > 0.0f) {
                continue;
            }
            if (!NuSpecialGetVisibilityFn(&force->special)) {
                continue;
            }
            if (force->config->type != 0x2000) {
                if (force->config->light_side && !(object->character_data->model_flags & CHARACTER_MODEL_JEDI)) {
                    continue;
                }
                if (force->config->dark_side && !force->config->light_side &&
                    (!(object->character_data->model_flags & CHARACTER_MODEL_BADDIE) ||
                     !(object->character_data->model_flags & CHARACTER_MODEL_JEDI))) {
                    continue;
                }
                if (!force->config->dark_side && !force->config->light_side) {
                    continue;
                }
            }
            if ((force->config->flags & 0x800) || (force->platform != -1 && force->platform == object->supporting_platform_id)) {
                continue;
            }
            if (FORCE_IS_STACK(force) && WORLD->force_stacks[force->config->group_index].state == 3) {
                continue;
            }
            radius_squared =
                force->config->type == 0x2000 ? force->config->unknown_28 * force->config->unknown_28 : force->use_range_squared;
            x = object->collision_position.x - force->position.x;
            delta.x = x;
            y = object->collision_position.y - force->position.y;
            delta.y = y;
            z = object->collision_position.z - force->position.z;
            delta.z = z;
            distance = x * x + y * y + z * z;
            if (!(distance < radius_squared)) {
                continue;
            }
            if (force->config->type == 0x2000) {
                blowup = FindForceBlowUp(WORLD, force, NULL, NULL);
                if (blowup != NULL) {
                    if ((blowup->flags & 0x400) && (!(object->character_data->game_character->flags & CHARACTER_GAME_CAN_TAKE_OVER) ||
                                                    object->player.takeover_source == NULL)) {
                        continue;
                    }
                    if (!(object->character_data->model_flags & CHARACTER_MODEL_VEHICLE) && object->id != 160 && object->id != 225 &&
                        object->id != 101 && (blowup->flags & 0x200)) {
                        continue;
                    }
                }
                force->flags |= 0x1002;
                force->user = object;
                if (WORLD->level_idx != 14 || NuStrCmp(force->name, "chute_null")) {
                    shakes++;
                }
            } else if ((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && !(x * direction.x + z * direction.z < 0.0f)) {
                if (check_sight) {
                    object->player.gizforce_los_info->times[i] = 0.0f;
                    object->player.gizforce_blocked[i >> 5] &= ~(1 << (i & 31));
                }
            } else {
                indices[count] = force->index;
                forces[count] = force;
                types[count] = force->config->type;
                distances[force->index] = distance;
                count++;
            }
        }
        if (check_sight) {
            for (j = 0; j < count; j++) {
                if (object->player.gizforce_los_info->times[indices[j]] > waiting_time) {
                    waiting_time = object->player.gizforce_los_info->times[indices[j]];
                    waiting_index = indices[j];
                    waiting = forces[j];
                    waiting_type = types[j];
                }
            }
            if (waiting != NULL) {
                object->player.gizforce_blocked[waiting_index >> 5] &= ~(1 << (waiting_index & 31));
                if (waiting_type != 0x2000) {
                    if (waiting->config->flags & 0x40) {
                        object->player.gizforce_blocked[waiting_index >> 5] &= ~(1 << (waiting_index & 31));
                    } else {
                        animation = NuSpecialGetInstAnim(&waiting->special);
                        if (animation != NULL) {
                            NuVecSub(&delta, (NUVEC *)&animation->mtx._30, &object->collision_position);
                        } else {
                            NuVecSub(&delta, (NUVEC *)&NuSpecialGetInstanceMtx(&waiting->special)->_30, &object->collision_position);
                        }
                        if (NewRayCast(&object->collision_position, &delta, 0.0f, 0)) {
                            platform = TerrainPlatId();
                            if (waiting->config->type == 1) {
                                group = &WORLD->force_groups[waiting->config->group_index];
                                if (platform != -1) {
                                    for (j = 0; j < group->count; j++) {
                                        if (group->forces[j]->platform == platform) {
                                            break;
                                        }
                                    }
                                    if (j == group->count) {
                                        object->player.gizforce_blocked[waiting_index >> 5] |= 1 << (waiting_index & 31);
                                        object->player.gizforce_los_info->times[waiting_index] = 0.0f;
                                    }
                                } else {
                                    object->player.gizforce_blocked[waiting_index >> 5] |= 1 << (waiting_index & 31);
                                    object->player.gizforce_los_info->times[waiting_index] = 0.0f;
                                }
                            } else {
                                if (platform != -1) {
                                    if (waiting->platform != platform) {
                                        object->player.gizforce_blocked[waiting_index >> 5] |= 1 << (waiting_index & 31);
                                        object->player.gizforce_los_info->times[waiting_index] = 0.0f;
                                    }
                                } else {
                                    object->player.gizforce_blocked[waiting_index >> 5] |= 1 << (waiting_index & 31);
                                    object->player.gizforce_los_info->times[waiting_index] = 0.0f;
                                }
                            }
                        }
                    }
                }
                object->player.gizforce_los_info->times[waiting_index] = 0.0f;
            }
        }
        nearest = 1000000.0f;
        force = NULL;
        for (j = 0; j < count; j++) {
            index = indices[j];
            if (check_sight && (object->player.gizforce_blocked[index >> 5] & (1 << (index & 31)))) {
                continue;
            }
            if (distances[index] < nearest) {
                force = forces[j];
                nearest = distances[index];
            }
        }
    }
    if (force != NULL) {
        if (FORCE_IS_STACK(force) && force->height != -1 && WORLD->force_stacks[force->config->group_index].first != NULL) {
            force = WORLD->force_stacks[force->config->group_index].first;
        }
        object->player.force_in_reach = force;
        if (jedi) {
            FUN_004a29d0(object, force);
            if ((pressed && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) || (object->player.pad->runtime_flags & 4)) {
                if (object->player.character_context != 19) {
                    object->player.character_context = 8;
                    object->player.context_timer = 0.5f;
                    NewRumble(object->player.pad->bound_pad, 0.6f);
                    object->player.gizforce_target = force;
                } else { // Exact, but this spelling is a guess: the target is set in both branches.
                    object->player.gizforce_target = force;
                }
                object->player.gizforce_target->flags |= 2;
                object->player.gizforce_target->flags |= 0x1000;
                GameCam_Blend(GameCam, FORCEBLENDTIME, 0.0f, 1);
                object->player.force_heading = AngleToForce(&object->position, object->player.gizforce_target);
                animation = NuSpecialGetInstAnim(&object->player.gizforce_target->special);
                if (animation != NULL &&
                    NuAnimEndFrameOld(object->player.gizforce_target->special.scene->instanimdata[animation->anim_ix]) <=
                        animation->ltime) {
                    object->player.gizforce_target->flags |= 0x80;
                }
            }
        }
    }
    if (shakes > 0) {
        NewRumble(object->player.pad->bound_pad, 0.7f);
        if (VehicleArea) {
            GameCam_Judder(GameCam, 0.2f, 0, NULL);
        }
    }
}

static void ForceDeflectCode(GAMEOBJECT *object, int pressed, int held) {
    PART *assist = NULL;
    PART *part;
    NUVEC direction;
    NUVEC velocity;
    int player_bit;
    if (object->player.character_context == CONTEXT_FORCE_DEFLECT) {
        object->player.flags_e20 |= 0x400000;
        object->player.context_timer += FRAMETIME;
        if (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) {
            NewRumble(object->player.pad->bound_pad, (qrand() * (1.0f / 65535.0f)) * 0.6f);
        }
        if (object->player.force_part != NULL) {
            object->player.force_part->owner_flags |= 1;
            object->player.force_part->flags &= ~0x4000;
            if (object->player.context_timer < 0.2f) {
                object->player.force_part->mom.y =
                    SeekValF(object->player.force_part->mom.y, g_unk0064d518 * 0.5f, g_unk0064d51c + g_unk0064d51c);
            }
            if (object->player.force_part->owner != NULL && ((GAMEOBJECT *)object->player.force_part->owner)->player_index == -1) {
                NuVecSub(&direction, &((GAMEOBJECT *)object->player.force_part->owner)->collision_position,
                         (NUVEC *)&object->player.force_part->mtx._30);
                NuVecNorm(&direction, &direction);
            } else {
                NuVecRotateY(&direction, &v001, object->facing_angle);
            }
            NuVecScale(&velocity, &direction, g_unk0064d518);
            SeekVec(&object->player.force_part->mom, &object->player.force_part->mom, &velocity, g_unk0064d51c);
            object->player.glow_pending = object->player.force_part;
            object->player.glow_pending_kind = 2;
            SetHeadTarget(object, (NUVEC *)&object->player.force_part->mtx._30, 2, 1.0f, 0.0f, 0.0f);
            if (object->player.force_part->MoveFn == BobaRocket_Move) {
                object->player.force_part->MoveFn = NULL;
                object->player.force_part->DeflectFn = NULL;
                object->player.force_part->flags &= ~0x4000;
                object->player.force_part->flags |= 0x80;
                NewPartRotation(object->player.force_part);
            }
        }
        if ((held || object->deflect_players_part) && object->player.force_part != NULL && object->player.context_duration >= 0.2f &&
            object->player.context_timer < 1.0f) {
            object->player.context_duration -= FRAMETIME;
            if (object->player.context_duration <= 0.2f) {
                object->player.context_duration = 0.2f;
            }
        } else {
            object->player.context_duration -= FRAMETIME;
            if (object->player.context_duration <= 0.0f) {
                ReleaseForce(object, 0);
            }
        }
        return;
    }
    if (!object->player_controlled && object->deflect_players_part && player != NULL) {
        assist = player->player.force_part;
    }
    if ((object->player_controlled || assist != NULL) && object->ground_flags &&
        (object->player.character_context == CHARACTER_CONTEXT_NONE || (CInfo[object->player.character_context].flags & 4) ||
         object->player.character_context == CONTEXT_WEAPON_IN || object->player.character_context == CONTEXT_WEAPON_OUT)) {
        if (assist != NULL) {
            part = assist;
        } else {
            part = FindIncomingPart(object, &object->collision_position,
                                    object->bounds_half_height > object->bounds_radius ? object->bounds_half_height : object->bounds_radius,
                                    0x800a, 4.0f);
        }
        if (part != NULL) {
            object->player.flags_e20 |= 0x400000;
            object->player.glow_pending = part;
            object->player.glow_pending_kind = 2;
            SetHeadTarget(object, (NUVEC *)&part->mtx._30, 2, 1.0f, 0.0f, 0.0f);
            if (pressed || assist != NULL) {
                object->player.force_part = part;
                part->gravity = 0.0f;
                object->player.force_part->flags |= 0x10000;
                player_bit = 1 << object->player_slot;
                object->player.force_target = NULL;
                object->player.force_opponent = NULL;
                object->player.character_context = CONTEXT_FORCE_DEFLECT;
                object->player.context_timer = 0.0f;
                object->player.context_duration = 0.3f;
                if (object->player.force_part->id == -1) {
                    object->player.force_part->id = player_bit;
                } else {
                    object->player.force_part->id |= player_bit;
                }
                GameCam_Blend(GameCam, FORCEBLENDTIME, 0.0f, 1);
                PlaySfx("JForcePush", &object->collision_position);
            }
        }
    }
}

/* The lightning from the hands of a character to its victim. */
#define DRAW_FORCE_LIGHTNING(object, target, kind)                                                                                         \
    ForceLightning_Origin(object, &origins[0], &origins[1]);                                                                               \
    position.x = target->collision_position.x;                                                                                             \
    position.z = target->collision_position.z;                                                                                             \
    height = target->upper_position.y - target->lower_position.y;                                                                          \
    for (i = 0; i < 2; i++) {                                                                                                              \
        if (origins[i].y != 1000000000.0f) {                                                                                               \
            position.y = (((qrand() * (1.0f / 65535.0f)) * height) * 0.5f) + (height * 0.25f) + target->lower_position.y;                  \
            distance = NuVecDist(&position, &origins[i], &delta);                                                                          \
            NuLgtLaser(lightning_type, lightning_sizew[kind], lightning_sizel[kind], lightning_sizewab[kind], &origins[i], &delta,         \
                       lightning_col[kind], lightning_endw[kind], distance);                                                               \
            PlaySfx("ForceLightningLp", &target->collision_position);                                                                      \
        }                                                                                                                                  \
    }

static void ForcePushCode(GAMEOBJECT *object, int held) {
    GAMEOBJECT *caught;
    GAMEOBJECT *target;
    NUVEC origins[2];
    NUVEC position;
    NUVEC delta;
    float height;
    float distance;
    int i;
    int damage;
    int immune;
    PLAYERPACKET *player = &object->player;
    int flags;

    if (player->character_context != CONTEXT_FORCE_PUSH) {
        return;
    }
    if (player->pad->runtime_flags & 0x10) {
        held = 1;
    }
    player->flags_e20 |= 0x400000;
    caught = player->force_target;
    if (caught != NULL) {
        if ((caught->flags_1fc_word & APIOBJECT_FLAG_IN_USE) && (caught->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) && !caught->dead) {
            if (!(player->flags_e20 & 0xc00) && caught->player.character_context != CONTEXT_FORCE_PUSHED) {
                caught->player.force_target = NULL;
                EndForce(caught, 0);
            }
        } else {
            player->force_target = NULL;
        }
    }
    if (player->force_target != NULL) {
        target = player->force_target;
        if (player->flags_e20 & 0x800) {
            player->glow_pending = target;
            player->glow_pending_kind = 1;
            SetObjAsHeadTarget(object, target, 2, 1.0f, 0.0f, 0.0f);
            if (target != NULL && (player->flags_e20 & 0x200)) {
                DRAW_FORCE_LIGHTNING(object, target, 0)
            }
        } else {
            NewRumble(target->player.pad->bound_pad, (qrand() * (1.0f / 65535.0f)) * 0.4f);
            if (player->flags_e20 & 0x200) {
                DRAW_FORCE_LIGHTNING(object, target, 1)
            }
            player->glow_pending = target;
            player->glow_pending_kind = 1;
            SetObjAsHeadTarget(object, target, 2, 1.0f, 0.0f, 0.0f);
            if (target->player.character_context != CONTEXT_FORCE_PUSHED ||
                target->character_model->action_animations[target->player.context_animation] == NULL ||
                CurrentAnim(&target->anim_packet) == target->player.context_animation) {
                player->context_timer += FRAMETIME;
            }
            NewRumble(player->pad->bound_pad, (qrand() * (1.0f / 65535.0f)) * 0.4f);
            if (player->context_timer >= (player->mind_trick            ? g_unk0064d528
                                          : target->id == 14            ? 0.5f
                                          : (player->flags_e20 & 0x100) ? g_unk0064d524
                                                                        : g_unk0064d520) ||
                (!(player->flags_e20 & 0x100) && !player->mind_trick && player->context_timer >= 0.2f && caught->contact_count &&
                 (caught->id == 14 || MoveFabs(caught->contact_normal.y) < NU_COS_LUT(0x2aaa)))) {
                if (!player->mind_trick && target->id != 12 &&
                    (!(target->character_data->model_flags & CHARACTER_MODEL_DROID) || target->max_hitpoints <= 1)) {
                    immune = FreePlay && (player->flags_e20 & 0x200) &&
                             (target->character_data->game_character->flags & CHARACTER_GAME_RESIST_ZAP);
                    damage = immune ? 0 : target->player_index != -1 ? 1 : target->current_hp;
                    flags = WORLD->level_idx == 3 && object->creature;
                    if (ObjHitObj(object, target, damage, flags) == 2) {
                        KillRumble(object);
                    } else {
                        NewBuzz(player->pad->bound_pad, 0.1f);
                        NewBuzz(target->player.pad->bound_pad, 0.1f);
                        if ((player->flags_e20 & 0x100) && !immune) {
                            target->player.fall_animation_timer = MINFALLTIME;
                        }
                    }
                    caught = player->force_target;
                    if (caught != NULL) {
                        caught->player.force_target = NULL;
                        EndForce(caught, 0);
                    }
                    player->force_target = NULL;
                    player->pad->runtime_flags &= ~0x10;
                    player->force_action_target = 0;
                } else {
                    if (player->mind_trick) {
                        if (DeactivatePlayer(target, 5.0f, NULL) && target->id == 17) {
                            PlaySfx("Jawa_Dizzy", &target->collision_position);
                        }
                    } else {
                        DeactivatePlayer(target, 8.0f, NULL);
                    }
                    NewBuzz(player->pad->bound_pad, 0.1f);
                }
                player->context_duration = 0.0f;
            }
        }
    }
    if (player->context_duration >= 0.2f && held && player->force_target != NULL) {
        player->context_duration -= FRAMETIME;
        if (player->context_duration <= 0.2f) {
            player->context_duration = 0.2f;
        }
    } else {
        player->context_duration -= FRAMETIME;
        if (player->context_duration <= 0.0f) {
            target = player->force_target;
            if (player->context_timer >= 0.4f && target != NULL && (target->flags_1fc_word & APIOBJECT_FLAG_IN_USE) && !target->dead &&
                (target->id == 62 || target->id == 65 || target->id == 64 || target->id == 12 || target->id == 95)) {
                DeactivatePlayer(target, 4.0f, NULL);
                NewRumble(player->pad->bound_pad, 0.5f);
            }
            ReleaseForce(object, 0);
            if ((player->flags_e20 & 0x100) && target != NULL) {
                target->player.fall_animation_timer = MINFALLTIME;
            }
        }
    }
}

void FindForcePushTarget(GAMEOBJECT *object, int pressed, int kind) {
    NUVEC delta;
    GAMEOBJECT *best;
    GAMEOBJECT *other;
    float best_distance;
    float distance;
    unsigned int flags;
    int choke;
    int lightning;
    int best_choke;
    int best_lightning;
    int best_trick;
    int other_choke;
    int other_lightning;
    int other_trick;
    int i;
    if (object->player.character_context == CONTEXT_FORCE_PUSH || (object->player.flags_e20 & 0x400000) ||
        (object->player_index != -1 && MiniCutCam)) {
        return;
    }
    if (object->player.pad->push_force) {
        pressed = 1;
    }
    if (!(object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && !object->player.pad->push_force) {
        return;
    }
    if (!object->ground_flags ||
        (object->player.character_context != CHARACTER_CONTEXT_NONE && !(CInfo[object->player.character_context].flags & 4) &&
         object->player.character_context != CONTEXT_WEAPON_IN && object->player.character_context != CONTEXT_WEAPON_OUT)) {
        return;
    }
    int can_choke = object->character_data->game_character->flags & CHARACTER_GAME_CHOKE;
    lightning = object->character_data->game_character->flags & CHARACTER_GAME_LIGHTNING;
    if (object->player.pad->push_force && object->player.force_action_target) {
        best = (GAMEOBJECT *)object->player.force_action_target;
        other_choke = can_choke;
        other_lightning = lightning;
        best_trick = 0;
        if (!(best->character_data->model_flags & CHARACTER_MODEL_DROID) &&
            (best->character_data->game_character->flags & CHARACTER_GAME_CAN_TAKE_OVER) &&
            best->character_model->action_animations[67] != NULL) {
            best_trick = 1;
        } else if (can_choke == 0 && lightning == 0) {
            if (!(best->character_data->model_flags & CHARACTER_MODEL_DROID) && best->character_model->action_animations[67] != NULL) {
                best_trick = 1;
            } else if (best->character_model->action_animations[43] == NULL &&
                       (!(best->character_data->model_flags & CHARACTER_MODEL_DROID) ||
                        best->character_model->action_animations[5] == NULL)) {
                return;
            }
        } else if (lightning != 0) {
            if (best->character_model->action_animations[86] == NULL) {
                if (!(best->character_data->model_flags & CHARACTER_MODEL_DROID)) {
                    return;
                }
                best_trick = 0;
                other_lightning = 0;
                other_choke = 0;
            }
        } else if (best->character_model->action_animations[85] == NULL) {
            if (!(best->character_data->model_flags & CHARACTER_MODEL_DROID)) {
                return;
            }
            best_trick = 0;
            other_lightning = 0;
            other_choke = 0;
        }
        best_lightning = other_lightning;
        best_choke = other_choke;
    } else {
        best = NULL;
        best_distance = 1.5625f;
        best_choke = 0;
        best_lightning = 0;
        best_trick = 0;
        for (i = 0, other = Obj; i < HIGHGAMEOBJECT; i++, other++) {
            if (!(other->flags_1fc_word & APIOBJECT_FLAG_IN_USE) || other == object ||
                !(other->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) || other->dead || other->player.character_context == CONTEXT_EATEN ||
                other->player.character_context == CONTEXT_GET_IN || other->player.character_context == CONTEXT_TAKEN_OVER ||
                !other->model_draw_result || other->player.character_context == CHARACTER_CONTEXT_DEACTIVATED ||
                other->player.character_context == CHARACTER_CONTEXT_ACTIVATE || other->player.character_context == 15 ||
                other->player.character_context == CONTEXT_ZIP_UP) {
                continue;
            }
            flags = other->character_data->game_character->flags;
            if (flags & CHARACTER_GAME_GHOST) {
                continue;
            }
            if (WORLD->area_index == 22 && ((other->unknown_dcc_24) || other->player_index != -1)) {
                continue;
            }
            if (kind == 1) {
                if (other->player_index != -1) {
                    continue;
                }
                if ((other->flags_1f8 & (APIOBJECT_SIDE_BADDIE | APIOBJECT_SIDE_NEUTRAL)) &&
                    !(((u64)1 << other->object_id) & WORLD->object_sys->line_of_sight[object->object_id])) {
                    continue;
                }
            } else if (kind == 2 && other->player_index == -1) {
                continue;
            }
            if (other->unknown_dcc_24) {
                continue;
            }
            other_choke = can_choke;
            other_lightning = lightning;
            other_trick = 0;
            if (!other_choke && object->character_data->game_character->variant == CHARVARIANT_LUKE &&
                (object->character_data->model_flags & CHARACTER_MODEL_JEDI) && other->id == 97) {
                other_choke = 1;
            }
            if (!(other->character_data->model_flags & CHARACTER_MODEL_DROID) && (flags & CHARACTER_GAME_CAN_TAKE_OVER) &&
                other->character_model->action_animations[67] != NULL) {
                other_trick = 1;
            } else if (other_choke) {
                if (lightning) {
                    if (other->character_model->action_animations[86] == NULL) {
                        if (!(other->character_data->model_flags & CHARACTER_MODEL_DROID)) {
                            continue;
                        }
                        other_trick = 0;
                        other_lightning = 0;
                        other_choke = 0;
                    }
                } else if (other->character_model->action_animations[85] == NULL) {
                    if (!(other->character_data->model_flags & CHARACTER_MODEL_DROID)) {
                        continue;
                    }
                    other_trick = 0;
                    other_lightning = 0;
                    other_choke = 0;
                }
            } else if (!(other->character_data->model_flags & CHARACTER_MODEL_DROID) &&
                       other->character_model->action_animations[67] != NULL) {
                other_trick = 1;
            } else if (other->character_model->action_animations[43] == NULL &&
                       (!(other->character_data->model_flags & CHARACTER_MODEL_DROID) ||
                        other->character_model->action_animations[5] == NULL)) {
                continue;
            }
            NUVEC *start = &object->collision_position;
            NUVEC *end = &other->collision_position;
            distance = NuVecDistSqr(start, end, &delta);
            if (other->id == 160) {
                distance *= 1.0f / 3.0f;
            }
            if (distance < best_distance && delta.x * object->facing_direction.x + delta.z * object->facing_direction.z < 0.0f) {
                best_distance = distance;
                best = other;
                best_trick = other_trick;
                best_lightning = other_lightning;
                best_choke = other_choke;
            }
        }
    }
    if (best == NULL) {
        return;
    }
    object->player.flags_e20 |= 0x400000;
    object->player.glow_pending = best;
    object->player.glow_pending_kind = 1;
    SetObjAsHeadTarget(object, best, 2, 1.0f, 0.0f, 0.0f);
    if (!pressed) {
        return;
    }
    object->player.force_target = best;
    object->player.force_opponent = NULL;
    object->player.character_context = CONTEXT_FORCE_PUSH;
    object->player.context_timer = 0.0f;
    object->player.context_duration = 0.3f;
    GameCam_Blend(GameCam, FORCEBLENDTIME, 0.0f, 1);
    object->player.flags_e20 &= ~0x700;
    if (best_trick) {
        object->player.flags_e20 |= 0x400;
    } else if (best_choke || best_lightning) {
        object->player.flags_e20 |= 0x100;
        if (best_lightning) {
            object->player.flags_e20 |= 0x200;
        }
    }
    if (!(object->player.flags_e20 & 0x800)) {
        if (object->player.flags_e20 & 0x400) {
            PlaySfx("ForceMindTrick", &object->collision_position);
        } else {
            ClearPlayerContext(best, 1);
            ResetPlayerContexts(&best->player);
            if (object->player.flags_e20 & 0x200) {
                best->player.context_animation = 86;
            } else if (object->player.flags_e20 & 0x100) {
                PlaySfx("ForceChokeCrunch", &best->collision_position);
                best->player.context_animation = 85;
            } else if (best->character_model->action_animations[43] == NULL && best->character_model->action_animations[5] != NULL) {
                best->player.context_animation = 5;
            } else {
                best->player.context_animation = 43;
            }
            best->player.force_target = object;
            best->player.character_context = CONTEXT_FORCE_PUSHED;
            FastWeaponIn(best, 0);
        }
    }
    PlaySfx("JForcePush", &object->collision_position);
}

/* The animated matrix of a special, or that of its instance when nothing animates it. */
static inline NUMTX *SpecialMatrix(NUHSPECIAL *special) {
    NUINSTANIM *animation = NuSpecialGetInstAnim(special);
    if (animation != NULL) {
        return &animation->mtx;
    }
    return NuSpecialGetInstanceMtx(special);
}

static inline int UsingForce(GAMEOBJECT *object) {
    if (object->player.unknown_e20_22) {
        return 1;
    }
    return 0;
}

void ForceThrowCode(GAMEOBJECT *object, int pressed, int model) {
    ADDPART params;
    NUVEC momentum;
    NUVEC delta;
    NUHSPECIAL *special;
    NUMTX *matrix;
    GIZFORCE *force;
    OBSTACLE *obstacle;
    float previous;
    float gravity;
    float nearest;
    float distance;
    int i;
    int using_force;
    if (object->player.character_context == CONTEXT_FORCE_THROW) {
        if (object->character_model->action_animations[object->player.context_animation] != NULL &&
            CurrentAnim(&object->anim_packet) != object->player.context_animation) {
            return;
        }
        previous = object->player.context_timer;
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            return;
        }
        NewRumble(object->player.pad->bound_pad, (qrand() * (1.0f / 65535.0f)) * 0.5f);
        if (object->player.context_timer > 1.0f && object->player.throw_highlight != NULL) {
            FUN_004a29d0(object, object->player.throw_highlight);
        }
        if (previous > 1.0f && object->player.context_timer <= 1.0f) {
            gravity = GameDeflectPartGravity;
            MakeThrowVector(&momentum, (NUVEC *)&object->player.throw_matrix->_30, &object->player.throw_target->collision_position, &v000,
                            GameDeflectPartSpeed, gravity);
            params = Default_ADDPART;
            params.mtx = object->player.throw_matrix;
            params.mom = &momentum;
            params.radius = 0.15f;
            params.collide_radius = 0.15f;
            params.gravity = gravity;
            params.hspecial = object->player.throw_special;
            params.flags = 0xc39b;
            params.owner = object;
            params.ignore_id = object->id;
            params.owner_flags = ObjHitObj_Flags(object);
            params.CollideFn = PartCollide_3D;
            params.KillFn = FUN_004398e0;
            params.frametime = FRAMETIME;
            AddPart(&params);
            NewRumble(object->player.pad->bound_pad, 0.5f);
            PlaySfx("JForcePush", &object->collision_position);
            force = object->player.thrown_force;
            if (force != NULL) {
                NuSpecialSetVisibility(&force->special, 0);
                force->flags = (force->flags & ~2) | 1;
                CompleteForceObjects(force);
                obstacle = Obstacle_FindFromHSpecial(WORLD, &force->special, NULL);
                if (obstacle != NULL) {
                    if (obstacle->chain != -1) {
                        ObstacleChain_SetPhase(WORLD, obstacle->chain, 0, 0);
                    } else {
                        Obstacle_Reset(WORLD, obstacle, NULL, 0);
                    }
                }
            }
        }
        return;
    }
    if (!object->ground_flags ||
        (object->player.character_context != CHARACTER_CONTEXT_NONE && !(CInfo[object->player.character_context].flags & 4) &&
         object->player.character_context != CONTEXT_WEAPON_IN && object->player.character_context != CONTEXT_WEAPON_OUT)) {
        return;
    }
    using_force = UsingForce(object);
    object->player.throw_highlight = NULL;
    if (using_force || object->player_index != -1 || !(object->character_data->model_flags & CHARACTER_MODEL_BADDIE) ||
        !object->player.pad->use_force) {
        return;
    }
    force = object->player.gizforce_target;
    if (force == NULL || !(force->config->flags & 0x20) || !(force->config->flags & 8)) {
        return;
    }
    if (object->player.gizforce_target->flags & 0x103) {
        return;
    }
    special = (force->flags & 0x104) == 0x104 ? &force->second_special : &force->special;
    matrix = SpecialMatrix(special);
    object->player.throw_highlight = force;
    FUN_004a29d0(object, force);
    if (!(pressed && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) && !object->player.pad->use_force) {
        return;
    }
    object->player.throw_target = NULL;
    nearest = 1000000000.0f;
    for (i = 0; i < 8; i++) {
        if (Player[i] != NULL && (Player[i]->flags_1fc_word & APIOBJECT_FLAG_IN_USE) &&
            (Player[i]->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) && !Player[i]->dead &&
            !(Player[i]->character_data->model_flags & CHARACTER_MODEL_UNTARGETABLE)) {
            distance = NuVecDistSqr(&object->position, &Player[i]->position, &delta);
            if (distance < nearest ||
                (object->player.throw_target != NULL && !(object->player.throw_target->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) &&
                 (Player[i]->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE))) {
                object->player.throw_target = Player[i];
                nearest = distance;
            }
        }
    }
    if (object->player.throw_target != NULL) {
        if (object->player.character_context == CONTEXT_WEAPON_OUT || object->player.weapon_draw_state == 1) {
            FastWeaponOut(object, 0);
        } else if (object->player.character_context == CONTEXT_WEAPON_IN || object->player.weapon_draw_state == 2) {
            FastWeaponIn(object, 0);
        }
        object->player.character_context = CONTEXT_FORCE_THROW;
        object->player.context_animation = 39;
        if (object->character_model->action_animations[39] == NULL) {
            object->player.context_animation = 11;
        }
        object->player.context_timer = 2.0f;
        object->player.unknown_692 = 0;
        object->player.throw_matrix = matrix;
        object->player.thrown_force = force;
        object->player.throw_special = &force->special;
    } else {
        FastWeaponIn(object, 1);
        object->player.pad->use_force = 0;
        object->player.gizforce_target = NULL;
    }
}

static void InterfaceCode(GAMEOBJECT *object, int pressed, unsigned int kinds) {
    OBSTACLE *obstacle;
    NUVEC *points;
    float frame;
    int finished;
    if (object->player.use_cooldown > 0.0f) {
        object->player.use_cooldown -= FRAMETIME;
    }
    if (object->player.character_context == CHARACTER_CONTEXT_INTERFACE) {
        obstacle = object->player.obstacle;
        if (object->character_model->action_animations[object->player.context_animation] != NULL &&
            !AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0)) {
            return;
        }
        if (obstacle != NULL && (obstacle->flags & OBSTACLE_LEVER)) {
            if (obstacle->flags & OBSTACLE_HELMET) {
                object->player.context_timer -= FRAMETIME;
                frame = GameAnimSet_GetCurrentFrame(obstacle->anim_set, 0);
                switch (object->player.context_phase) {
                    case 0:
                        if (object->player.context_timer <= 0.0f) {
                            if (object->character_model->action_animations[111] != NULL &&
                                ((object->character_data->game_character->flags & CHARACTER_GAME_ALREADY_GOT_HAT) ||
                                 (object->id == 124 && (FreePlay || WORLD->level_idx == 176)))) {
                                if (frame > g_unk0064d554) {
                                    object->player.context_animation = 111;
                                    object->player.context_timer = AnimDuration(object->id, 111, 0.0f, 0.0f, 1);
                                    object->player.context_phase = 1;
                                } else {
                                    object->player.context_animation = 1;
                                }
                            } else if (object->character_model->action_animations[96] != NULL) {
                                if (frame > g_unk0064d554) {
                                    object->player.context_animation = 96;
                                    object->player.context_timer = AnimDuration(object->id, 96, 0.0f, 0.0f, 1);
                                    object->player.context_phase = 1;
                                } else {
                                    object->player.context_animation = 1;
                                }
                            } else {
                                object->player.context_animation = 1;
                                object->player.context_phase = 1;
                            }
                        }
                        return;
                    case 1:
                        if (!(frame > g_unk0064d558)) {
                            return;
                        }
                        if (!(object->character_data->game_character->flags & CHARACTER_GAME_ALREADY_GOT_HAT) &&
                            (object->id != 124 || (!FreePlay && WORLD->level_idx != 176))) {
                            PlaySfx("HatOn", &object->upper_position);
                            object->helmet = obstacle->helmet;
                            if (object->helmet == HELMET_STORMTROOPER) {
                                MakeBaddiesForgetAboutParty(1);
                            }
                        }
                        obstacle->helmet = 0;
                        object->player.context_phase = 2;
                    case 2:
                        if (object->player.context_timer <= 0.0f) {
                            object->player.context_timer = 0.0f;
                            object->player.character_context = CHARACTER_CONTEXT_NONE;
                        }
                        return;
                }
            } else {
                finished = 0;
                if (!(object->player.flags_e20 & 0x4000) && GameAnimSet_GetState(obstacle->anim_set) == 2) {
                    finished = 1;
                }
                object->player.context_timer -= FRAMETIME;
                if (object->player.context_timer <= 0.0f) {
                    object->player.character_context = CHARACTER_CONTEXT_NONE;
                    if (!(object->player.flags_e20 & 0x4000)) {
                        finished = 1;
                    }
                }
                if (finished) {
                    object->player.flags_e20 |= 0x4000;
                }
            }
            return;
        }
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            if (object->player.obstacle != NULL) {
                Obstacle_Unlock(NULL, obstacle);
                Obstacle_PlayForwards(NULL, obstacle, 1, 0);
                NewBuzz(object->player.pad->bound_pad, 0.1f);
                if (obstacle->flags & 0x11000) {
                    obstacle->activation_time = 0.6f;
                }
                if (obstacle->flags & 0x10000) {
                    PlaySfx("Hunter_Granted", &object->collision_position);
                }
                if (obstacle->flags & 0x1000) {
                    PlaySfx("Trooper_Granted", &object->collision_position);
                }
            } else {
                NewRumble(object->player.pad->bound_pad, 0.5f);
            }
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            if (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) {
                if (obstacle->flags & 0xc) {
                    if (MissionMode) {
                        Done_AnyBHDroidPanel = 1;
                    } else {
                        Done_AnyDroidPanel = 1;
                    }
                } else if (obstacle->flags & 0x1000) {
                    Done_AnyStormTrooperPanel = 1;
                } else if (obstacle->flags & 0x10000) {
                    Done_AnyBountyHunterPanel = 1;
                }
            }
        } else if (object->character_data->model_flags & CHARACTER_MODEL_PROTOCOL) {
            SetProtocolDroidInterfaceAction(object);
        }
        return;
    }
    if (!pressed && (Done_AnyLever || !object->can_pull_levers || !(object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE))) {
        return;
    }
    if (object->player.character_context != CHARACTER_CONTEXT_NONE && object->player.character_context != CONTEXT_FALL_LAND &&
        object->player.character_context != CONTEXT_LAND) {
        return;
    }
    if (object->can_pull_levers) {
        kinds |= OBSTACLE_LEVER;
    }
    obstacle = object->player.obstacle = FUN_004980e0(object, kinds);
    if (obstacle != NULL) {
        if (!pressed) {
            if (obstacle->flags & OBSTACLE_LEVER) {
                g_unk037060b8 = 1;
            }
            object->player.obstacle = NULL;
            return;
        }
        if (!Done_AnyLever && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && (obstacle->flags & OBSTACLE_LEVER)) {
            Done_AnyLever = 1;
        }
        points = (NUVEC *)obstacle->lever->pts;
        object->movement_facing_angle = NuAtan2D(points[1].x - points[0].x, points[1].z - points[0].z);
        object->player.flags_e20 &= ~0x4000;
        object->player.character_context = CHARACTER_CONTEXT_INTERFACE;
        object->player.context_phase = 0;
        object->player.delayed_turn_timer = 0.0f;
        FastWeaponIn(object, 0);
        object->player.tag_flags |= 1;
        if (obstacle->flags & OBSTACLE_LEVER) {
            object->player.context_animation = 95;
            obstacle->being_used = 1;
            if (obstacle->flags & OBSTACLE_HELMET) {
                LoseHelmet(object, 0, 0);
            }
            NewRumble(object->player.pad->bound_pad, 0.5f);
            if (object->anim_packet.blending) {
                ResetAnimPacket(&object->anim_packet, -1);
            }
            AlertSurroundingCreatures(object, &object->collision_position);
        } else if (obstacle->flags & 0x10000) {
            if (object->character_model->action_animations[72] != NULL) {
                object->player.context_animation = 72;
            } else {
                object->player.context_animation = 71;
            }
        } else if (obstacle->flags & 0x1000) {
            object->player.context_animation = 71;
            MakeBaddiesForgetAboutParty(1);
        } else {
            object->player.context_animation = 24;
            if (obstacle->flags & 4) {
                PlaySfx("TC14_VLA", &object->collision_position);
                if (object->character_data->model_flags & CHARACTER_MODEL_PROTOCOL) {
                    SetProtocolDroidInterfaceAction(object);
                }
            } else {
                PlaySfx("R2D2_VLA", &object->collision_position);
            }
        }
        object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
        if (object->player.context_timer <= 0.0f) {
            object->player.context_timer = 2.0f;
        }
        object->player.use_cooldown = 0.0f;
    } else if ((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && (object->character_data->model_flags & CHARACTER_MODEL_PROTOCOL) &&
               object->player.use_cooldown <= 0.0f) {
        PlaySfx("TC14_VLN", &object->collision_position);
        object->player.use_cooldown = 0.5f;
    }
}

void Move_PROTOCOL(GAMEOBJECT *object) {
    ResetCode(object);
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, 0.0f, 8.0f, NULL);
    TakeHitCode(object);
    FlattenCode(object);
    SlideCode(object);
    ForcedBackCode(object);
    TubeCode(object);
    DeactivatedCode(object);
    InterfaceCode(object, object->player.pad->buttons_pressed & 0xa0, 4);
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    FallLandCode(object);
    SelfDestructCode(object, object->player.pad->buttons_pressed & 0x20);
    if (WORLD->level_idx == 78) {
        BigJumpCode(object);
    }
}

void Move_DROID(GAMEOBJECT *object) {
    ResetCode(object);
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, object->character_data->game_character->hover_height, 8.0f, NULL);
    if (!VehicleArea) {
        TakeHitCode(object);
        FlattenCode(object);
        SlideCode(object);
        ForcedBackCode(object);
        TubeCode(object);
    }
    DeactivatedCode(object);
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    if (!VehicleArea) {
        FallLandCode(object);
    }
    if (object->id == 169 || object->id == 170 || object->id == 172 || object->id == 39) {
        if (object->ground_flags && object->player.character_context == CHARACTER_CONTEXT_NONE &&
            object->player.pad->input_magnitude > 0.0f) {
            char *name;
            if (object->id == 39) {
                name = "drd_mousebot_lp";
            } else {
                name = "R2Move";
            }
            PlaySfx(name, &object->collision_position);
        }
    } else if (object->id == 41) {
        PlaySfx("Probot_EngLp", &object->collision_position);
        FireCode(object, object->player.pad->buttons_pressed & 0x80, object->player.pad->buttons_pressed & 0x80, 0.5f, 1);
    }
    if (object->id == 39) {
        ChatterSfx(object, "drd_mousebot", 0.0f);
    }
    SelfDestructCode(object, object->player.pad->buttons_pressed & 0x20);
}

void Move_CRITTER(GAMEOBJECT *object) {
    int i;
    ResetCode(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    if (object->player.character_context == CHARACTER_CONTEXT_DEACTIVATED) {
        ApplyGravity(object, NULL, 0.0f, 8.0f, NULL);
    } else if (object->id == 128 && object->ground_layer == 9) {
        applygravity_extrahoveroffset = g_unk0064d578;
        ApplyGravity(object, NULL, 0.01f, 8.0f, NULL);
    } else {
        if (object->id == 127 && object->ground_layer == 3) {
            applygravity_extrahoveroffset = g_unk0064d57c;
        }
        ApplyGravity(object, NULL, object->character_data->game_character->hover_height, 8.0f, NULL);
    }
    FlattenCode(object);
    if (object->id != 127) {
        SlideCode(object);
    }
    ForcedBackCode(object);
    TubeCode(object);
    DeactivatedCode(object);
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    switch (object->id) {
        case 127:
            ChatterSfx(object, "Bat_Squawk", 0.0f);
            if (dagobah_training) {
                for (i = 0; i < 3; i++) {
                    if (Player[i] != NULL && Player[i]->id == 5) {
                        object->excluded_opponents |= (u64)1 << Player[i]->object_id;
                        break;
                    }
                }
            }
            break;
        case 128:
            if (object->snake_body == NULL) {
                CreateSnakeBody(object, 11);
            }
            if (object->snake_body != NULL) {
                UpdateSnakeBody(object);
            }
            ChatterSfx(object, "ctr_snake_hiss", 0.0f);
            break;
        case 161:
            ChatterSfx(object, "Womprat_Call", 0.0f);
            break;
    }
}

void Move_BARMAN(GAMEOBJECT *object) {
    ResetCode(object);
    FUN_00498a30(object);
    if (!(object->player.flags_e20 & 0x40)) {
        ApplyGravity(object, NULL, 0.0f, 0.0f, NULL);
    }
}

void Move_DRAGBOMB(GAMEOBJECT *object) {
    ResetCode(object);
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, 0.0f, 0.0f, NULL);
    if (object->supporting_platform_id != -1) {
        KillGameObject(object, 2);
    } else if (object->collision_contact_mask) {
        int players;
        if (player2 != NULL) {
            players = (int)player->collision_identity_mask | (int)player2->collision_identity_mask;
        } else {
            players = (int)player->collision_identity_mask;
        }
        if (object->collision_contact_mask & ~players) {
            KillGameObject(object, 2);
        }
    }
    if (object->player.character_context == 53) {
        object->player.context_timer += FRAMETIME;
        if (object->player.context_timer > 10.0f) {
            KillGameObject(object, 2);
        }
    }
}

void Move_SPEEDERBIKE(GAMEOBJECT *object) {
    GAMEPAD *pad = object->player.pad;
    NUVEC position;
    NUVEC offset;
    float hover;
    float along;
    int effect;
    int count;
    int i;
    ResetCode(object);
    object->player.flags_e20 |= 0x80000;
    object->player.weapon_scale = 1.0f;
    object->player.weapon_draw_state = 0;
    object->portal_flags |= 4;
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    if (object->id == 217 && object->player.character_context == CHARACTER_CONTEXT_DEACTIVATED) {
        hover = 0.0f;
    } else {
        hover = GetVehicleHoverHeight(object, NULL);
    }
    ApplyGravity(object, NULL, hover, 10.0f, NULL);
    if (object->character_data->game_character->hover_height > 0.0f && !(object->character_data->game_character->flags & 0x10000) &&
        (WORLD->level_idx != 140 || !disable_narrow_socks)) {
        LoopCode(object, pad->buttons_pressed & 0x40, pad);
        TurnCode(object, 0, pad);
    }
    DeactivatedCode(object);
    if (object->character_data->model_flags & 0x10000000) {
        FireCode(object, pad->buttons_pressed & 0x80, pad->buttons_held & 0x80, 0.2f, 0);
    }
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    ThrustJetCode(object);
    if (object->player.torpedo != NULL && object->id != 147) {
        TorpedoCode(object, pad->buttons_pressed & 0x20, 0.5f);
    }
    if (object->id == 144 && ExtrasCheats[10].on && object->player_controlled) {
        TractorBeamCode(object);
    }
    if (object->id == 25) {
        AwkwardShapeCode(object);
    }
    if (object->id == 25) {
        if (object->current_hp < 3) {
            effect = WORLD->game_debris_sys->entries[131].effect;
            if (effect != -1) {
                count = ParticlesPerSecond(speeder_smoke_rate, FRAMETIME) * (3 - object->current_hp);
                for (i = 0; i < count; i++) {
                    along = qrand();
                    along *= 1.0f / 65535.0f;
                    position.x = (object->initial_position.x - object->collision_position.x) * along + object->collision_position.x;
                    position.y = (object->initial_position.y - object->collision_position.y) * along + object->collision_position.y;
                    position.z = (object->initial_position.z - object->collision_position.z) * along + object->collision_position.z;
                    AddVariableShotDebrisEffect(effect, &position, 1, 0, 0);
                }
            }
        }
        if (object->movement_spline_position.spline != NULL) {
            for (i = 0; i < 2; i++) {
                if (Player[i] != NULL && Player[i]->player_controlled && Player[i]->player.takeover_source != NULL &&
                    (Player[i]->collision_contact_mask & object->collision_identity_mask) && object->vehicle_hit_timer <= 0.0f) {
                    offset.x = Player[i]->position.x - object->position.x;
                    offset.z = Player[i]->position.z - object->position.z;
                    NuVecRotateY(&offset, &offset, -object->movement_angle);
                    if (offset.x < 0.0f) {
                        object->movement_spline_lateral_speed += speeder_offset_speed;
                    } else {
                        object->movement_spline_lateral_speed -= speeder_offset_speed;
                    }
                }
            }
        }
    }
    EngineNoiseCode(object);
}

void Move_FIGHTER(GAMEOBJECT *object) {
    GAMEPAD *pad = object->player.pad;
    NUVEC position;
    float along;
    int effect;
    int count;
    int i;
    ResetCode(object);
    object->player.flags_e20 |= 0x80000;
    object->player.weapon_scale = 1.0f;
    object->player.weapon_draw_state = 0;
    object->portal_flags |= 4;
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, GetVehicleHoverHeight(object, NULL), 10.0f, NULL);
    if (object->character_data->game_character->hover_height > 0.0f) {
        LoopCode(object, pad->buttons_pressed & 0x40, pad);
        TurnCode(object, 0, pad);
        DisorientateCode(object, NULL, 225.0f);
    }
    if (object->player.torpedo != NULL && object->id != 108 && object->id != 119 && object->id != 141) {
        TorpedoCode(object, pad->buttons_pressed & 0x20, 0.5f);
    }
    if (object->character_data->model_flags & 0x10000000) {
        FireCode(object, pad->buttons_pressed & 0x80, pad->buttons_held & 0x80, 0.15f, 0);
    }
    if (object->character_data->game_character->flags & 0x400) {
        CableCode(object, pad->buttons_pressed & 0x20, 0.5f);
    }
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    if (ExtrasCheats[10].on && object->player_controlled) {
        TractorBeamCode(object);
    }
    ThrustJetCode(object);
    FUN_0048c810(object);
    EngineNoiseCode(object);
    if (((object->player_controlled && object->current_hp == 1) || (!object->player_controlled && object->current_hp < 2)) &&
        object->character_data->game_character->variant == 9 && !(object->character_data->model_flags & 0x4000000)) {
        effect = WORLD->game_debris_sys->entries[93].effect;
        if (effect != -1) {
            count = ParticlesPerSecond(50.0f, FRAMETIME);
            for (i = 0; i < count; i++) {
                along = qrand();
                along *= 1.0f / 65535.0f;
                position.x = (object->initial_position.x - object->collision_position.x) * along + object->collision_position.x;
                position.y = (object->initial_position.y - object->collision_position.y) * along + object->collision_position.y;
                position.z = (object->initial_position.z - object->collision_position.z) * along + object->collision_position.z;
                AddVariableShotDebrisEffect(effect, &position, 1, 0, 0);
            }
        }
    }
}

extern "C" void Move_BEAST(GAMEOBJECT *object) {
    GAMEPAD *pad = object->player.pad;
    ResetCode(object);
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, 0.0f, 8.0f, NULL);
    object->player.flags_e20 |= 0x80000;
    object->player.weapon_scale = 1.0f;
    object->player.weapon_draw_state = 0;
    object->portal_flags |= 4;
    TakeHitCode(object);
    FlattenCode(object);
    SlideCode(object);
    ForcedBackCode(object);
    if ((object->id == 132 || object->id == 103) && object->player.character_context == 64) {
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        }
    }
    DeactivatedCode(object);
    if (object->id == 122) {
        BeastCrushCode(object);
        GrabCode(object);
    }
    if (object->id == 132) {
        PunchCode(object, pad->buttons_pressed & 0x80, 0, 0, 1, object->player_controlled ? 1.0f : 2.0f);
    }
    FUN_00499fb0(object, pad->buttons_pressed & 0x20);
    ForceCode(object, 0, 0, 0);
    FallLandCode(object);
    AwkwardShapeCode(object);
    switch (object->id) {
        case 132:
            ChatterSfx(object, "Dewback_Call", 3.0f);
            break;
        case 101:
            ChatterSfx(object, "Bantha_Call", 0.0f);
            break;
        case 103:
            ChatterSfx(object, "Tauntaun_Call", 0.0f);
            break;
        case 122:
            ChatterSfx(object, "Rancor_Breath", 0.0f);
            break;
    }
}

extern "C" void Move_CANNON(GAMEOBJECT *object) {
    GAMEPAD *pad = object->player.pad;
    int turning;
    int pressed;
    ResetCode(object);
    object->player.flags_e20 |= 0x80000;
    object->player.weapon_scale = 1.0f;
    object->player.weapon_draw_state = 0;
    object->portal_flags |= 4;
    ApplyGravity(object, NULL,
                 object->player.character_context == CHARACTER_CONTEXT_DEACTIVATED ? 0.0f
                                                                                   : object->character_data->game_character->hover_height,
                 8.0f, NULL);
    if (object->id == 198) {
        pressed = pad->buttons_pressed & 0xa0;
        if (object->player.character_context == CONTEXT_BUCK) {
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer <= 0.0f) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
            }
        } else if (object->player.character_context == CHARACTER_CONTEXT_NONE && pressed) {
            StartBuck(object);
        }
    }
    DeactivatedCode(object);
    if (object->id == 155) {
        ShootCode(object, pad->buttons_pressed & 0xa0, 0, 0, 0, 0);
    } else if (object->id != 130 && object->id != 159 && object->id != 156 && object->id != 182 && object->id != 183 && object->id != 184 &&
               object->id != 186 && object->id != 198) {
        FireCode(object, pad->buttons_pressed & 0x80, 0, 0.4f, 1);
    }
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    if (pad->input_magnitude > 0.0f && (float)abs(RotDiff(object->previous_movement_angle, object->movement_angle)) > FRAMETIME * 910.0f) {
        turning = 1;
    } else {
        turning = 0;
    }
    if (object->id == 155) {
        AwkwardShapeCode(object);
        if (turning) {
            PlaySfx("fly_paddle_rotate_lp", &object->collision_position);
        }
    } else if (turning && (object->id == 133 || object->id == 205 || object->id == 129 || object->id == 175 || object->id == 195)) {
        PlaySfx("R2Move", &object->collision_position);
    }
    if (object->id == 156 || object->id == 182 || object->id == 183 || object->id == 184 || object->id == 186 || object->id == 198) {
        object->joint_overrides[0].joint_id = 0;
        object->joint_overrides[0].flags = NUJOINTANIM_ROTATE;
        object->joint_overrides[0].rx = 0.0f;
        object->joint_overrides[0].ry =
            -(RotDiff(object->previous_movement_angle, object->movement_angle) * (6.2831855f / 65536.0f) / (FRAMETIME * 6.0f));
        object->joint_overrides[0].rz = 0.0f;
        object->joint_override_count = 2;
        object->joint_overrides[1] = object->joint_overrides[0];
        object->joint_overrides[1].joint_id = 1;
        EngineNoiseCode(object);
        if (object->id == 183 && WORLD->level_idx == 145 && object->ground_layer == 1 &&
            object->horizontal_velocity_magnitude > object->character_data->game_character->tiptoe_speed * 0.75f) {
            PlaySfx("drd_r2_mvt_water_lp", &object->lower_position);
        }
    }
}

extern "C" void Move_DEFAULT(GAMEOBJECT *object) {
    ResetCode(object);
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, 0.0f, 0.0f, NULL);
    if (object->id == 178) {
        ChatterSfx(object, "chr_jabba_vox", 0.0f);
    }
}

int ShootCode(GAMEOBJECT *object, int pressed, int interact, int weapon, int in_jump, int remote) {
    int finished = 0;
    GAMEOBJECT *target;
    GIZFORCE *force;
    PART *part;
    NUVEC *spinner;
    PLAYERCHARACTERCONFIG *config;
    NUVEC position;
    NUVEC direction;
    NUVEC forward;
    float range;
    float range_squared;
    float frame;
    float duration;
    int bolt;
    int previous_animation;
    int locator;
    signed char context;
    u16 angle;
    bolt = GetBoltTypeIDByCreature(object->id);
    if (object->player.quick_shoot_timer > 0.0f) {
        object->player.quick_shoot_timer -= FRAMETIME;
    }
    context = object->player.character_context;
    if (context == CONTEXT_SHOOT) {
        if (!AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 0)) {
            return 0;
        }
        if (pressed && object->player.quick_shoot_timer <= 0.0f && object->player.context_animation == 89 &&
            object->player.unknown_699[1] < 3) {
            if (object->player.pad->input_magnitude > 0.0f) {
                object->facing_angle = object->movement_facing_angle = object->movement_angle = GetInputAngle(object, object->player.pad);
            }
            StartQuickShoot(object, 89);
            if (object->player.unknown_699[1] == 3) {
                object->player.quick_shoot_timer = 0.5f;
            }
            return 0;
        }
        if (object->player.context_animation != 92 && object->player.context_animation != 93 && object->player.context_animation != 94) {
            if (!object->player.shot_latched) {
                frame = AnimListFrame(object->character_model, object->player.context_animation, 1);
                if (frame > 1.0f &&
                    (object->anim_packet.blending ? object->anim_packet.blend_target_time : object->anim_packet.current_time) >= frame) {
                    ShootThisFrame(object, bolt, 2);
                    object->player.shot_latched = 1;
                }
            }
        } else if (!(object->player.flags_e20 & 0x4000000)) {
            frame = AnimListFrame(object->character_model, object->player.context_animation, 0);
            if (frame > 1.0f &&
                (object->anim_packet.blending ? object->anim_packet.blend_target_time : object->anim_packet.current_time) >= frame) {
                ShootThisFrame(object, bolt, 1);
                object->player.flags_e20 |= 0x2000;
                object->player.flags_e20 |= 0x4000000;
            }
        }
        object->player.context_timer -= FRAMETIME;
        if (object->player.context_timer <= 0.0f) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
            object->player.flags_e20 &= ~0x2000;
            if ((object->player.context_animation == 92 || object->player.context_animation == 93 ||
                 object->player.context_animation == 94) &&
                !(object->player.flags_e20 & 0x4000000)) {
                ShootThisFrame(object, bolt, 1);
            }
        }
        return 0;
    }
    if (pressed && !(CInfo[context].flags & 0x20) &&
        (object->player_controlled || (context != CONTEXT_WEAPON_IN && context != CONTEXT_WEAPON_OUT)) &&
        (object->player_controlled || context != CONTEXT_FALL_LAND || object->player.context_animation != 91)) {
        if (BonusWinner != -1) {
            return 0;
        }
        if (weapon && !(object->player.flags_e20 & 0x80000)) {
            if (weapon == 2) {
                SetWeaponOut(object);
            } else {
                if (object->player.weapon_draw_state == 0 && object->ground_flags && object->player.pad->input_magnitude == 0.0f &&
                    object->character_model->action_animations[object->character_data->game_character->variant == 11 &&
                                                                       (object->character_data->model_flags & 0x80)
                                                                   ? 134
                                                                   : 17] != NULL &&
                    (context == CHARACTER_CONTEXT_NONE || (CInfo[context].flags & 4))) {
                    SlowWeaponOut(object);
                } else {
                    FastWeaponOut(object, 1);
                }
                return 0;
            }
        }
        if (object->player.character_context == CHARACTER_CONTEXT_NONE && object->player.jump_variant_state == 1) {
            remote = 2;
        }
        if (!(object->player.quick_shoot_timer <= 0.0f) || object->dead) {
            return 0;
        }
        if (!remote && !object->ground_flags && (object->player.character_context != CONTEXT_JUMP || !in_jump)) {
            return 0;
        }
        if (object->player.character_context == CONTEXT_DODGE) {
            return 0;
        }
        if (object->player.character_context == CONTEXT_JUMP && object->player.jump_sequence > 1) {
            return 0;
        }
        previous_animation = object->player.context_animation;
        object->player.context_animation = 22;
        if (remote == 2) {
            object->player.context_animation = 62;
        } else if (UnderPlayerControl(object)) {
            position = object->collision_position;
            if (object->id == 42 && object->player.locators_updated) {
                locator = object->character_data->game_character->ride_locator;
                if (locator != -1 && object->character_model->points_of_interest[locator] != NULL) {
                    position = *(NUVEC *)&object->player.locator_matrices[locator]._30;
                }
            }
            angle = GetShootDirection(object);
            direction.x = NU_SIN_LUT(angle);
            direction.y = 0.0f;
            direction.z = NU_COS_LUT(angle);
            forward = direction;
            range = GetBoltTypeByID(bolt, WORLD)->lifetime * GetBoltTypeByID(bolt, WORLD)->speed;
            range_squared = range * range;
            target = TargetGameObject(object, &position, &direction, range, range_squared, 0, 1, 0, bolt);
            if (target == NULL && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && object->player.pad->input_magnitude == 0.0f &&
                object->ground_flags && object->player.character_context != CONTEXT_JUMP) {
                if (object->character_model->action_animations[93] != NULL && !AnimPlaying(&object->anim_packet, 93, 1, 1)) {
                    direction.x = forward.z;
                    direction.z = -forward.x;
                    target = TargetGameObject(object, &position, &direction, range, range_squared, 0, 1, 1, bolt);
                    if (target != NULL) {
                        object->player.context_animation = 93;
                    }
                }
                if (target == NULL && object->character_model->action_animations[92] != NULL &&
                    !AnimPlaying(&object->anim_packet, 92, 1, 1)) {
                    direction.x = -forward.z;
                    direction.z = forward.x;
                    target = TargetGameObject(object, &position, &direction, range, range_squared, 0, 1, 1, bolt);
                    if (target != NULL) {
                        object->player.context_animation = 92;
                    }
                }
                if (target == NULL && object->character_model->action_animations[94] != NULL &&
                    !AnimPlaying(&object->anim_packet, 94, 1, 1)) {
                    direction.x = -forward.x;
                    direction.z = -forward.z;
                    target = TargetGameObject(object, &position, &direction, range, range_squared, 0, 1, 1, bolt);
                    if (target != NULL) {
                        object->player.context_animation = 94;
                    }
                }
            }
            if (target != NULL) {
                SetObjTarget(object, target);
            } else {
                force = TargetForce(object, &position, &forward, range, range_squared, 0, 1, 0, bolt);
                if (force != NULL) {
                    SetForceTarget(object, force);
                } else {
                    part = TargetPart(object, &position, &forward, range, range_squared, 1, bolt);
                    if (part != NULL) {
                        SetPartTarget(object, part);
                    } else {
                        spinner = Spinner_Target(WORLD, &position, &forward, range, range_squared, 1);
                        if (spinner != NULL) {
                            SetSpinnerTarget(object, spinner);
                        } else {
                            target = TargetGameObject(object, &position, &forward, range, range_squared, 0x200, 1, 0, bolt);
                            if (target != NULL) {
                                SetObjTarget(object, target);
                            }
                        }
                    }
                }
            }
        }
        object->player.quick_shoot_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 0);
        object->player.flags_e20 &= ~0x4000000;
        object->player.shot_latched = 0;
        if (((object->id == 160 || object->id == 142 || object->id == 225 || object->id == 42 || object->id == 143 || object->id == 114) &&
             !AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 1) && !AnimPlaying(&object->anim_packet, 1, 0, 0)) ||
            (object->player.context_animation != 92 && object->player.context_animation != 93 && object->player.context_animation != 94 &&
             object->id != 194 && object->id != 218 && object->id != 155 &&
             ((object->character_data->game_character->variant == 3 && object->anim_packet.animation_index == 3) ||
              (object->anim_packet.animation_index == 23 && object->character_model->action_animations[23] != NULL) ||
              (object->character_data->game_character->variant == 11 && object->anim_packet.animation_index == 122 &&
               object->character_model->action_animations[122] != NULL) ||
              (object->anim_packet.animation_index == 6 && object->character_model->action_animations[6] != NULL)))) {
            ShootThisFrame(object, bolt, 3);
            object->velocity.x = object->velocity.z = 0.0f;
        } else if ((object->player.context_animation == 92 || object->player.context_animation == 93 ||
                    object->player.context_animation == 94) &&
                   AnimListFrame(object->character_model, object->player.context_animation, 0) > 1.0f) {
            object->player.context_timer = object->player.quick_shoot_timer - animduration_blendouttime;
            if (object->player.context_timer > 0.0f) {
                object->player.character_context = CONTEXT_SHOOT;
            } else {
                finished = 1;
            }
        } else if (object->id != 76 || CurrentAnim(&object->anim_packet) != 23) {
            duration = object->player.quick_shoot_timer - animduration_blendouttime;
            if (duration > 0.0f) {
                object->player.character_context = CONTEXT_SHOOT;
                object->player.context_timer = duration;
                if ((object->id != 160 && object->id != 142 && object->id != 225 && object->id != 42 && object->id != 143 &&
                     object->id != 114) ||
                    AnimPlaying(&object->anim_packet, object->player.context_animation, 1, 1)) {
                    ResetAnimPacket(&object->anim_packet, -1);
                }
                object->anim_packet.flags |= 0x10;
                SetWeaponOut(object);
                if (object->id == 155) {
                    NewRumble(object->player.pad->bound_pad, 0.6f);
                    GameCam_NewShake(GameCam, 0.5f, 0.5f, 1.0f);
                }
            }
            if (object->id != 194 && object->id != 218 && object->id != 155) {
                ShootThisFrame(object, bolt,
                               duration > 0.0f && AnimListFrame(object->character_model, object->player.context_animation, 1) > 1.0f ? 1
                                                                                                                                     : 3);
            }
        } else {
            finished = 1;
        }
        if (!finished) {
            if (object->player.quick_shoot_timer <= 0.0f) {
                object->player.quick_shoot_timer = ((qrand() * (1.0f / 65535.0f)) * 0.2f) + 0.2f;
                if (object->id == 174) {
                    object->player.quick_shoot_timer *= 5.0f;
                }
            }
        } else {
            object->player.quick_shoot_timer = 0.0f;
        }
        if (object->player.character_context != CONTEXT_SHOOT) {
            object->player.context_animation = previous_animation;
        } else {
            object->player.flags_e20 &= ~0x2000000;
            if (object->character_data->move_fn == Move_CANNON) {
                object->movement_facing_angle = object->facing_angle = object->movement_angle;
            }
        }
        return 1;
    }
    if (weapon && ((object->player.pad->runtime_flags & 4) || interact) && (object->player.flags_e20 & 0x80000) &&
        object->player.weapon_draw_state == 0 && context != CONTEXT_WEAPON_IN && context != CONTEXT_WEAPON_OUT &&
        context != CONTEXT_ZIP_UP && context != CHARACTER_CONTEXT_INTERFACE && context != CONTEXT_THROW_DETONATOR &&
        (object->character_data->game_character->variant != 1 || object->player.jump_variant_state != 1)) {
        if (weapon == 2) {
            FUN_0048f7d0(object);
        } else if (object->ground_flags && object->player.pad->input_magnitude == 0.0f &&
                   object->character_model->action_animations[object->character_data->game_character->variant == 11 &&
                                                                      (object->character_data->model_flags & 0x80)
                                                                  ? 133
                                                                  : 16] != NULL &&
                   (context == CHARACTER_CONTEXT_NONE || (CInfo[context].flags & 4))) {
            SlowWeaponIn(object);
        } else {
            FastWeaponIn(object, 1);
        }
    }
    return 0;
}

void Move_BLASTER(GAMEOBJECT *object) {
    int shoot = object->player.pad->buttons_pressed & 0x80;
    int shoot_held = object->player.pad->buttons_held & 0x80;
    int jump = object->player.pad->buttons_pressed & 0x40;
    int jump_held = object->player.pad->buttons_held & 0x40;
    int interact = object->player.pad->buttons_pressed & 0x20;
    int interact_held = object->player.pad->buttons_held & 0x20;
    int tag = object->player.pad->buttons_pressed & 0x10;
    unsigned int kinds = 0;
    ResetCode(object);
    if (object->id == 97) {
        object->player.flags_e20 |= 0x80000;
        object->player.weapon_scale = 1.0f;
        object->player.weapon_draw_state = 0;
        object->portal_flags |= 4;
    }
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    if (object->player_controlled && (object->character_data->game_character->variant == 1 || object->id == 90) &&
        object->player.character_context != 44 && object->player.jump_variant_state == 1) {
        object->player.unknown_5b8[0] +=
            object->horizontal_velocity_magnitude / object->character_data->game_character->run_speed * FRAMETIME;
        if (object->ground_flags) {
            object->player.jump_variant_state = 0;
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        } else if (object->player.unknown_5b8[0] >= object->character_data->game_character->jump_hold_duration ||
                   object->floor_surface == 26) {
            StartJetPackFall(object, 0);
        } else {
            object->velocity.y = 0.0f;
            goto moved;
        }
    }
    if ((object->character_data->game_character->variant == 1 || object->id == 90) && object->player.jump_variant_state == 1) {
        ApplyGravity(object, NULL, object->character_data->game_character->hover_height, 8.0f, NULL);
    } else {
        ApplyGravity(object, NULL, 0.0f, 8.0f, NULL);
    }
moved:
    TakeHitCode(object);
    FlattenCode(object);
    SlideCode(object);
    ForcedBackCode(object);
    TubeCode(object);
    DeactivatedCode(object);
    PushCode(object);
    TakeOverCode(object, tag);
    if (object->character_data->game_character->variant == 1 && object->player.jump_variant_state == 1) {
        JetPackCode(object, jump, 0, 0);
    } else {
        int jump_kinds;
        if (object->id == 97) {
            jump_kinds = 64;
        } else {
            jump_kinds = 8;
        }
        JumpCode(object, jump, jump_held, jump_kinds, shoot, shoot_held, -1);
    }
    if (object->character_data->game_character->variant == 0 || object->helmet == 5 ||
        (object->character_data->game_character->flags & 0x40000) || object->id == 126 || object->id == 9 || object->id == 48) {
        kinds = 0x1000;
    }
    if (object->character_data->game_character->helmet_locator != -1) {
        kinds |= 0x800;
    }
    if ((object->character_data->model_flags & 0x1000000) || object->helmet == 6) {
        kinds |= 0x10000;
    }
    if (object->id == 192 || object->id == 220) {
        kinds |= 12;
    }
    InterfaceCode(object, interact, kinds);
    if (object->character_data->model_flags & 0x100000) {
        ZipUpCode(object, interact);
    }
    BuildItCode(object, interact, interact_held);
    ThermalDetonatorCode(object, kinds & 0x10000 ? interact : 0);
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    WeaponOutCode(object);
    WeaponInCode(object);
    WeaponScalingCode(object);
    if (object->player.character_context == 49) {
        if (object->player.force_target != NULL) {
            object->player.context_timer -= FRAMETIME;
            if (object->player.context_timer <= 0.0f) {
                object->player.character_context = CHARACTER_CONTEXT_NONE;
            }
        } else {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        }
    }
    if (object->player.character_context == 25) {
        if (object->player.context_timer > 0.0f) {
            object->player.context_timer -= FRAMETIME;
        } else if (!shoot_held) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        }
    }
    BlockCode(object, shoot, shoot_held, 0, !(object->character_data->model_flags & 0x80));
    PunchCode(object, shoot, shoot_held, object->character_data->model_flags & 0x80, 0, 0.0f);
    DodgeCode(object, jump, shoot);
    if (object->character_data->model_flags & 0x80) {
        ShootCode(object, shoot, interact, 1, 1, 0);
    }
    FUN_00497d70(object, kinds & 0x10000 ? tag : 0);
    FallLandCode(object);
    HeadMovement(object);
    CloakMovement(object);
    HairMovement(object);
    switch (object->id) {
        case 97:
            ChatterSfx(object, "Gamorr_Chatter", 2.0f);
            break;
        case 4:
            ChatterSfx(object, "Tusken_Call", 3.0f);
            break;
        case 165:
            ChatterSfx(object, "chr_greedo_vox", 5.0f);
            break;
        case 220:
            ChatterSfx(object, "drd_4lom_chatter", 5.0f);
            break;
        case 192:
            ChatterSfx(object, "drd_ig88_chatter", 5.0f);
            break;
    }
}

void Move_JEDI(GAMEOBJECT *object) {
    int swipe = object->player.pad->buttons_pressed & 0x80;
    int swipe_held = object->player.pad->buttons_held & 0x80;
    int jump = object->player.pad->buttons_pressed & 0x40;
    int jump_held = object->player.pad->buttons_held & 0x40;
    int interact = object->player.pad->buttons_pressed & 0x20;
    int interact_held = object->player.pad->buttons_held & 0x20;
    int colour;
    int model;
    unsigned int kinds = 0;
    ResetCode(object);
    if (object->id == 59) {
        object->player.flags_e20 |= 0x80000;
        object->player.weapon_scale = 1.0f;
        object->player.weapon_draw_state = 0;
        object->portal_flags |= 4;
    }
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, 0.0f, 8.0f, NULL);
    colour = object->player.blade_index != -1 ? BladeTab[object->player.blade_index].force_colour : -1;
    model = object->player.blade_index != -1 ? BladeTab[object->player.blade_index].model : -1;
    TakeHitCode(object);
    FlattenCode(object);
    SlideCode(object);
    ForcedBackCode(object);
    TubeCode(object);
    DeactivatedCode(object);
    PushCode(object);
    if (object->id != 55 && object->id != 59) {
        TakeOverCode(object, object->player.pad->buttons_pressed & 0x10);
    }
    if (object->id == 55) {
        FUN_004900b0(object, jump_held);
    }
    if (object->id != 59 && object->id != 189) {
        JumpCode(object, jump, jump_held, 27, swipe, swipe_held, colour);
    } else {
        JumpCode(object, jump, jump_held, 16, swipe, swipe_held, colour);
    }
    if (object->character_data->game_character->variant == 0 || object->helmet == 5 ||
        (object->character_data->game_character->flags & 0x40000) || object->id == 35 || object->id == 1) {
        kinds = 0x1000;
    }
    if ((object->character_data->model_flags & 0x1000000) || object->helmet == 6) {
        kinds |= 0x10000;
    }
    if (object->character_data->game_character->helmet_locator != -1) {
        kinds |= 0x800;
    }
    InterfaceCode(object, interact, kinds);
    if (object->id != 55 && object->id != 59) {
        BuildItCode(object, interact, interact_held);
    }
    if (object->id != 55 && object->id != 59 && object->id != 189) {
        ForceDeflectCode(object, interact, interact_held);
        ForcePushCode(object, interact_held);
        FindForcePushTarget(object, interact, 1);
        ForceThrowCode(object, interact, model);
        ForceCode(object, interact, interact_held, 1);
        FindForcePushTarget(object, interact, 2);
        ForceGlowCode(object, model);
    } else {
        ForceCode(object, 0, 0, 0);
    }
    ThermalDetonatorCode(object, kinds & 0x10000 ? interact : 0);
    ComboRotateCode(object, swipe_held);
    if (object->id != 59) {
        WeaponOutCode(object);
        WeaponInCode(object);
        WeaponScalingCode(object);
    }
    if (object->player.character_context == 25) {
        if (object->player.context_timer > 0.0f) {
            object->player.context_timer -= FRAMETIME;
        } else if (!swipe_held) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        }
    }
    BlockCode(object, swipe, swipe_held, jump, 0);
    SwipeCode(object, swipe, swipe_held);
    LightSabreComboCode(object, swipe, swipe_held, jump, interact);
    if ((object->id == 5 || object->id == 222) && object->player.character_context == 0 && object->player.action_movement_state == 3) {
        object->player.sabre_flags |= 2;
    }
    if (object->id != 189) {
        JediLightCode(object);
        if (object->character_data->game_character->flags & 0x8000) {
            int effect = WORLD->game_debris_sys->entries[121].effect;
            if (effect != -1) {
                AddVariableShotDebrisEffectTimed1(effect, &object->collision_position, 6, FRAMETIME, 0, 0, 0);
            }
        }
    }
    FallLandCode(object);
    HeadMovement(object);
    CloakMovement(object);
    HairMovement(object);
    switch (object->id) {
        case 1:
            ChatterSfx(object, "chr_emp_laugh", 6.0f);
            break;
    }
}

void Move_ASTROMECH(GAMEOBJECT *object) {
    int jump = object->player.pad->buttons_pressed & 0x40;
    int jump_held = object->player.pad->buttons_held & 0x40;
    int zap = object->player.pad->buttons_pressed & 0xa0;
    float scope;
    float target;
    int locator;
    if (ExtrasCheats[13].on) {
        zap = object->player.pad->buttons_pressed & 0x80;
    }
    ResetCode(object);
    object->player.flags_e20 &= ~0x80000;
    object->player.weapon_scale = 0.0f;
    object->player.weapon_draw_state = 0;
    object->portal_flags &= ~4;
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, 0.0f, 8.0f, NULL);
    TakeHitCode(object);
    FlattenCode(object);
    SlideCode(object);
    ForcedBackCode(object);
    TubeCode(object);
    DeactivatedCode(object);
    TakeOverCode(object, object->player.pad->buttons_pressed & 0x10);
    JumpCode(object, jump, jump_held, 4, 0, 0, -1);
    InterfaceCode(object, zap, 8);
    ZapCode(object, zap, 0);
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    FallLandCode(object);
    scope = object->player.communicate_blend;
    target = 0.0f;
    if ((object->character_data->model_flags & 0x40) && object->ground_layer == 9 && object->dead == 0 && WORLD->level_objects[18].active) {
        locator = object->character_data->game_character->thingy_locator;
        if (locator != -1 && object->character_model->points_of_interest[locator] != NULL &&
            object->player.locator_matrices[locator]._31 < object->water_height) {
            target = 1.0f;
        }
    }
    object->player.communicate_blend = SeekLinearF(object->player.communicate_blend, target, FRAMETIME * 5.0f);
    if (scope == 0.0f && object->player.communicate_blend > 0.0f) {
        PlaySfx("drd_r2_scope_up", &object->upper_position);
    } else if (scope == 1.0f && object->player.communicate_blend < 1.0f) {
        PlaySfx("drd_r2_scope_down", &object->upper_position);
    }
    if (object->player.use_cooldown > 0.0f) {
        object->player.use_cooldown -= FRAMETIME;
        if (object->player.use_cooldown <= 0.0f) {
            if (object->dead == 0) {
                PlaySfx("R2D201", &object->collision_position);
            }
            object->player.use_cooldown = (qrand() * (1.0f / 65535.0f)) * 10.0f + 20.0f;
        }
    } else {
        object->player.use_cooldown = (qrand() * (1.0f / 65535.0f)) * 10.0f + 20.0f;
    }
    SelfDestructCode(object, object->player.pad->buttons_pressed & 0x20);
}

void Move_BATTLEDROID(GAMEOBJECT *object) {
    ResetCode(object);
    object->player.flags_e20 |= 0x80000;
    object->player.weapon_scale = 1.0f;
    object->player.weapon_draw_state = 0;
    object->portal_flags |= 4;
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, 0.0f, 0.0f, NULL);
    TakeHitCode(object);
    FlattenCode(object);
    SlideCode(object);
    ForcedBackCode(object);
    TubeCode(object);
    DeactivatedCode(object);
    ShootCode(object, object->player.pad->buttons_pressed & 0x80, 0, 0, 0, 0);
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    if (object->id == 63) {
        CommunicateCode(object, object->player.pad->buttons_pressed & 0x20, 0);
    }
    FallLandCode(object);
    SelfDestructCode(object, object->player.pad->buttons_pressed & 0x20);
}

void Move_SUPERBATTLEDROID(GAMEOBJECT *object) {
    ResetCode(object);
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, 0.0f, 8.0f, NULL);
    TakeHitCode(object);
    FlattenCode(object);
    SlideCode(object);
    ForcedBackCode(object);
    TubeCode(object);
    DeactivatedCode(object);
    WeaponOutCode(object);
    WeaponInCode(object);
    WeaponScalingCode(object);
    ShootCode(object, object->player.pad->buttons_pressed & 0x80, object->player.pad->buttons_pressed & 0x20, 1, 0, 0);
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    FallLandCode(object);
    SelfDestructCode(object, object->player.pad->buttons_pressed & 0x20);
}

void Move_WALKER(GAMEOBJECT *object) {
    GAMEPAD *pad = object->player.pad;
    ResetCode(object);
    object->player.flags_e20 |= 0x80000;
    object->player.weapon_scale = 1.0f;
    object->player.weapon_draw_state = 0;
    object->portal_flags |= 4;
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, 0.0f, 0.0f, NULL);
    HeadMovement(object);
    if (object->player.character_context == 63 && object->player.context_timer > object->player.context_duration + 0.5f) {
        KillParts(object, -1, -1, 0, 0);
        KillGameObject(object, 2);
    }
    TakeHitCode(object);
    SlideCode(object);
    DeactivatedCode(object);
    if (ShootCode(object, pad->buttons_pressed & 0x80, 0, 0, 0, 0)) {
        object->player.unknown_699[0] = !object->player.unknown_699[0];
    }
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    if (object->player.character_context != CHARACTER_CONTEXT_DEACTIVATED && object->player.character_context != 67) {
        PlaySfxById(object->character_data->game_character->sfx_engine, &object->collision_position);
    }
    if (object->player_controlled && WORLD->level_idx == 146 && object->floor_surface == 14) {
        NewTerrPlatformsOff();
        if (GameShadow(NULL, &object->position, 5.0f, -1) != NO_FLOOR && ShadowInfo() == 14) {
            object->velocity.y = -3.0f;
        }
    }
}

void Move_TRAININGREMOTE(GAMEOBJECT *object) {
    ResetCode(object);
    FUN_00498a30(object);
    FlattenCode(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL,
                 object->player.character_context == CHARACTER_CONTEXT_DEACTIVATED ? 0.0f
                                                                                   : object->character_data->game_character->hover_height,
                 8.0f, NULL);
    DeactivatedCode(object);
    ShootCode(object, object->player.pad->buttons_pressed & 0x80, 0, 0, 0, 1);
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    if (object->player.pad->input_magnitude > 0.0f) {
        PlaySfxById(object->character_data->game_character->sfx_engine, &object->collision_position);
    }
    SelfDestructCode(object, object->player.pad->buttons_pressed & 0x20);
}

void Move_ATAT(GAMEOBJECT *object) {
    GAMEPAD *pad = object->player.pad;
    ResetCode(object);
    object->player.flags_e20 |= 0x80000;
    object->player.weapon_scale = 1.0f;
    object->player.weapon_draw_state = 0;
    object->portal_flags |= 4;
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, 0.0f, 0.0f, NULL);
    TakeHitCode(object);
    DeactivatedCode(object);
    if (ShootCode(object, pad->buttons_pressed & 0x80, 0, 0, 0, 0)) {
        object->player.unknown_699[0] = !object->player.unknown_699[0];
    }
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    AwkwardShapeCode(object);
    HeadMovement(object);
    if (CurrentAnim(&object->anim_packet) == 0 && object->player.character_context != CHARACTER_CONTEXT_DEACTIVATED &&
        object->player.character_context != 67) {
        PlaySfxById(object->character_data->game_character->sfx_engine, &object->collision_position);
    }
}

void Move_DROIDEKA(GAMEOBJECT *object) {
    int shoot = object->player.pad->buttons_pressed & 0x80;
    int interact = object->player.pad->buttons_pressed & 0x20;
    ResetCode(object);
    object->player.flags_e20 |= 0x80000;
    object->player.weapon_scale = 1.0f;
    object->player.weapon_draw_state = 0;
    object->portal_flags |= 4;
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, 0.0f, 0.0f, NULL);
    TakeHitCode(object);
    FlattenCode(object);
    SlideCode(object);
    ForcedBackCode(object);
    TubeCode(object);
    DeactivatedCode(object);
    ShootCode(object, shoot, interact, 0, 0, 0);
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    FUN_004984e0(object);
    FUN_00498750(object);
    FallLandCode(object);
    SelfDestructCode(object, interact);
}

void Move_GEONOSIAN(GAMEOBJECT *object) {
    int shoot = object->player.pad->buttons_pressed & 0x80;
    int jump = object->player.pad->buttons_pressed & 0x40;
    int interact = object->player.pad->buttons_pressed & 0x20;
    ResetCode(object);
    object->player.flags_e20 |= 0x80000;
    object->player.weapon_scale = 1.0f;
    object->player.weapon_draw_state = 0;
    object->portal_flags |= 4;
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, object->player.jump_variant_state == 1 ? object->character_data->game_character->hover_height : 0.0f, 8.0f,
                 NULL);
    TakeHitCode(object);
    FlattenCode(object);
    SlideCode(object);
    ForcedBackCode(object);
    TubeCode(object);
    DeactivatedCode(object);
    PushCode(object);
    TakeOverCode(object, object->player.pad->buttons_pressed & 0x10);
    JetPackCode(object, jump, 0, 0);
    ShootCode(object, shoot, interact, 0, 1, 0);
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    FallLandCode(object);
    if (object->player.jump_variant_state == 1) {
        PlaySfx("GeonWingsLp", &object->collision_position);
    }
}

void Move_GENERAL(GAMEOBJECT *object) {
    int tag = object->player.pad->buttons_pressed & 0x10;
    int jump = object->player.pad->buttons_pressed & 0x40;
    int jump_held = object->player.pad->buttons_held & 0x40;
    int shoot = object->player.pad->buttons_pressed & 0x80;
    int shoot_held = object->player.pad->buttons_held & 0x80;
    int interact = object->player.pad->buttons_pressed & 0x20;
    int interact_held = object->player.pad->buttons_held & 0x20;
    unsigned int kinds = 0;
    ResetCode(object);
    FUN_00498a30(object);
    if (object->player.flags_e20 & 0x40) {
        return;
    }
    ApplyGravity(object, NULL, 0.0f, 8.0f, NULL);
    if (object->id == 194 || object->id == 218) {
        object->player.flags_e20 |= 0x80000;
        object->player.weapon_scale = 1.0f;
        object->player.weapon_draw_state = 0;
        object->portal_flags |= 4;
    }
    TakeHitCode(object);
    FlattenCode(object);
    SlideCode(object);
    ForcedBackCode(object);
    TubeCode(object);
    DeactivatedCode(object);
    PushCode(object);
    TakeOverCode(object, tag);
    if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    if (object->id != 100 && object->id != 226) {
        if (object->id == 94) {
            JumpCode(object, jump, jump_held, 9, shoot, shoot_held, -1);
        } else {
            JumpCode(object, jump, jump_held, 0, 0, 0, -1);
        }
    }
    if (object->character_data->game_character->variant == 0 || object->helmet == 5 ||
        (object->character_data->game_character->flags & 0x40000)) {
        kinds = 0x1000;
    }
    if ((object->character_data->model_flags & 0x1000000) || object->helmet == 6 || object->id == 180) {
        kinds |= 0x10000;
    }
    if (object->character_data->game_character->helmet_locator != -1) {
        kinds |= 0x800;
    }
    InterfaceCode(object, interact, kinds);
    if (object->character_data->model_flags & 0x100000) {
        ZipUpCode(object, interact);
    }
    if (object->id != 226 && object->id != 100) {
        BuildItCode(object, interact, interact_held);
    }
    ThermalDetonatorCode(object, kinds & 0x10000 ? interact : 0);
    if (object->id == 180 || object->id == 187 || object->id == 226) {
        PunchCode(object, shoot, 0, 0, 0, 0.0f);
    }
    if (object->id == 17 || object->id == 154) {
        WeaponOutCode(object);
        WeaponInCode(object);
        WeaponScalingCode(object);
        ZapCode(object, shoot, interact);
    } else if (object->id == 194 || object->id == 218) {
        ShootCode(object, shoot, 0, 0, 0, 0);
    }
    if (object->character_data->model_flags & 0x40000) {
        FUN_0048cf30(object, interact);
    }
    if (object->id == 166 || object->id == 187) {
        CommunicateCode(object, object->player.pad->buttons_pressed & 0x20, 0);
    }
    FallLandCode(object);
    HeadMovement(object);
    CloakMovement(object);
    switch (object->id) {
        case 194:
        case 218:
            ChatterSfx(object, "ctr_ewok_chatter", 6.0f);
            break;
        case 17:
            ChatterSfx(object, "Jawa_Mutter", 0.0f);
            break;
    }
    if (object->character_data->model_flags & 0x10) {
        SelfDestructCode(object, interact);
    }
}

void Move_WEIRDO(GAMEOBJECT *object) {
    int swipe = object->player.pad->buttons_pressed & 0x80;
    int swipe_held = object->player.pad->buttons_held & 0x80;
    int jump = object->player.pad->buttons_pressed & 0x40;
    int jump_held = object->player.pad->buttons_held & 0x40;
    int interact = object->player.pad->buttons_pressed & 0x20;
    int interact_held = object->player.pad->buttons_held & 0x20;
    int tag = object->player.pad->buttons_pressed & 0x10;
    int colour = object->player.blade_index != -1 ? BladeTab[object->player.blade_index].force_colour : -1;
    int model = object->player.blade_index != -1 ? BladeTab[object->player.blade_index].model : -1;
    unsigned int kinds = 0;
    int jedi;
    int weapon;
    ResetCode(object);
    FUN_00498a30(object);
    ApplyGravity(object, NULL, 0.0f, 8.0f, NULL);
    weapon = object->character_data->game_character->weapon_model;
    jedi = weapon == 33 || weapon == 35 || weapon == 37 || weapon == 39;
    TakeHitCode(object);
    FlattenCode(object);
    SlideCode(object);
    ForcedBackCode(object);
    TubeCode(object);
    DeactivatedCode(object);
    PushCode(object);
    TakeOverCode(object, tag);
    if (jedi) {
        JumpCode(object, jump, jump_held, 27, swipe, swipe_held, colour);
    } else {
        JumpCode(object, jump, jump_held, 8, swipe, swipe_held, -1);
    }
    if (object->character_data->game_character->variant == 0 || object->helmet == 5 ||
        (object->character_data->game_character->flags & 0x40000)) {
        kinds = 0x1000;
    }
    if (object->character_data->game_character->helmet_locator != -1) {
        kinds |= 0x800;
    }
    if ((object->character_data->model_flags & 0x1000000) || object->helmet == 6) {
        kinds |= 0x10000;
    }
    InterfaceCode(object, interact, kinds);
    if (object->character_data->model_flags & 0x100000) {
        ZipUpCode(object, interact);
    }
    BuildItCode(object, interact, interact_held);
    if (jedi) {
        ForceDeflectCode(object, interact, interact_held);
        ForcePushCode(object, interact_held);
        FindForcePushTarget(object, interact, 1);
        ForceThrowCode(object, interact, model);
        ForceCode(object, interact, interact_held, 1);
        FindForcePushTarget(object, interact, 2);
        ForceGlowCode(object, model);
    } else if (object->player_controlled) {
        ForceCode(object, 0, 0, 0);
    }
    ThermalDetonatorCode(object, kinds & 0x10000 ? interact : 0);
    ComboRotateCode(object, swipe_held);
    WeaponOutCode(object);
    WeaponInCode(object);
    WeaponScalingCode(object);
    if (object->player.character_context == 25) {
        if (object->player.context_timer > 0.0f) {
            object->player.context_timer -= FRAMETIME;
        } else if (!swipe_held) {
            object->player.character_context = CHARACTER_CONTEXT_NONE;
        }
    }
    if (jedi) {
        BlockCode(object, swipe, swipe_held, jump, 0);
        SwipeCode(object, swipe, swipe_held);
        LightSabreComboCode(object, swipe, swipe_held, jump, interact);
        JediLightCode(object);
    } else {
        BlockCode(object, swipe, swipe_held, 0, 0);
        PunchCode(object, swipe, swipe_held, 1, 0, 0.0f);
        DodgeCode(object, jump, swipe);
        ShootCode(object, swipe, interact, 1, 1, 0);
    }
    FallLandCode(object);
    HeadMovement(object);
    CloakMovement(object);
    HairMovement(object);
}

extern "C" void TakeOverYoda(GAMEOBJECT *object, GAMEOBJECT *vehicle, int blend_camera) {
    ReleaseForce(object, 0);
    ReleaseBuildIt(object, 0);
    ReleasePush(object);
    ResetPlayerContexts(&object->player);
    if (!(object->combat_flags & 4)) {
        FUN_0048f7d0(object);
    }
    object->player.takeover_source = vehicle;
    vehicle->player.takeover_source = object;
    object->reciprocal_target = NULL;
    vehicle->reciprocal_target = NULL;
    object->player.takeover_owner = vehicle;
    object->player.character_context = CHARACTER_CONTEXT_BEEN_TAKEN_OVER;
    SetRideAction(object, object->player.takeover_source);
    object->player.takeover_timer = 1.0f;
    object->player.external_force = object->position;
    if (blend_camera) {
        GameCam_Blend(GameCam, 0.5f, 0.0f, 1);
    }
    NewBuzz(vehicle->player.pad->bound_pad, 0.1f);
    GameCam_Judder(GameCam, 0.1f, 0, NULL);
    Done_YodaTakeOver = 1;
}

extern "C" void TakeOverGameObject2(GAMEOBJECT *object, GAMEOBJECT *vehicle, int blend_camera) {
    AISCRIPTPROCESS object_processor;
    AISCRIPTPROCESS vehicle_processor;
    unsigned int object_controlled;
    unsigned int vehicle_controlled;
    if (object != NULL && object->flags_1fc_bit_0 && vehicle != NULL && vehicle->flags_1fc_bit_0 &&
        object->player.takeover_source == NULL && vehicle->player.takeover_source == NULL) {
        if (object->flags_ef0 & 0x40000000) {
            TakeOverYoda(object, vehicle, blend_camera);
            return;
        }
        if (WORLD->level_idx == 140 && disable_narrow_socks == 0 && object->player_controlled) {
            blend_camera = 1;
        }
        object_processor = object->ai_packet.processor;
        vehicle_processor = vehicle->ai_packet.processor;
        object_controlled = object->ai_controlled;
        vehicle_controlled = vehicle->ai_controlled;
        RegisterTakeOverObject(vehicle);
        if (TagCode(object, vehicle, 1)) {
            if (AIScriptSetBaseScriptStateByName(&vehicle->ai_packet.processor, "JustBeenTakenOver")) {
                AIScriptProcess(WORLD->ai_sys, (APIOBJECT *)vehicle, &vehicle->ai_packet, &vehicle->ai_packet.processor, FRAMETIME);
            }
            object->ai_packet.processor = vehicle_processor;
            AICreatureResumeScript(object);
            vehicle->ai_packet.processor = object_processor;
            object->ai_controlled = vehicle_controlled;
            vehicle->ai_controlled = object_controlled;
            ReleaseForce(object, 0);
            ReleaseBuildIt(object, 0);
            ReleasePush(object);
            ResetPlayerContexts(&object->player);
            if (!(object->combat_flags & 4)) {
                FUN_0048f7d0(object);
            }
            object->player.takeover_source = vehicle;
            vehicle->player.takeover_source = object;
            object->reciprocal_target = NULL;
            vehicle->reciprocal_target = NULL;
            object->player.takeover_owner = vehicle;
            object->player.character_context = CHARACTER_CONTEXT_BEEN_TAKEN_OVER;
            SetRideAction(object, object->player.takeover_source);
            object->player.takeover_timer = 1.0f;
            object->player.external_force = object->position;
            if (blend_camera) {
                GameCam_Blend(GameCam, 0.5f, 0.0f, 1);
            }
            if (vehicle->character_data->game_character->hover_height > 0.0f) {
                vehicle->velocity.y -= object->character_data->game_character->jump_speed * 0.5f;
            }
        }
    }
}

extern "C" void TakeOverGameObject(GAMEOBJECT *object, GAMEOBJECT *vehicle, int blend_camera, int immediate) {
    if (immediate) {
        TakeOverGameObject2(object, vehicle, blend_camera);
    } else {
        TakeOver2GetIn(object, vehicle);
    }
}

extern "C" void ReStoreStatusTakeOverObjectSys(int restore_progress) {
    GAMEOBJECT *object;
    GAMEOBJECT *controller;
    int area = LDataList[WORLD->level_idx].unknown_031;
    int i;
    int j;
    for (i = 0; i < num_takeoverobjects; i++) {
        if (restore_progress != 0 || takeoverobjects[i].area != area) {
            takeoverobjects[i].object = NULL;
        }
        if (takeoverobjects[i].player_index != 0xff) {
            takeoverobjects[i].area = area;
        }
        if (takeoverobjects[i].start_area == area) {
            if (takeoverobjects[i].object == NULL) {
                if (takeoverobjects[i].creature == 0xff) {
                    if (takeoverobjects[i].area == area) {
                        takeoverobjects[i].object =
                            AddDynamicCreature(takeoverobjects[i].id, &takeoverobjects[i].position, takeoverobjects[i].angle,
                                               takeoverobjects[i].script, NULL, NULL, 1, NULL, NULL, 0, 0);
                    }
                } else {
                    object = Obj;
                    for (j = 0; j < HIGHGAMEOBJECT; j++, object++) {
                        if (object->ai_packet.creatdataix == takeoverobjects[i].creature) {
                            takeoverobjects[i].object = object;
                            break;
                        }
                    }
                }
            }
            if (takeoverobjects[i].object != NULL && takeoverobjects[i].area != area) {
                KillGameObject(takeoverobjects[i].object, 4);
                takeoverobjects[i].object = NULL;
            }
        } else if (takeoverobjects[i].area == area && takeoverobjects[i].object == NULL) {
            takeoverobjects[i].object = AddDynamicCreature(takeoverobjects[i].id, &takeoverobjects[i].position, takeoverobjects[i].angle,
                                                           takeoverobjects[i].script, NULL, NULL, 1, NULL, NULL, 0, 0);
        }
        if (takeoverobjects[i].object != NULL) {
            takeoverobjects[i].object->current_hp = takeoverobjects[i].hitpoints;
            if (takeoverobjects[i].player_index != 0xff && (controller = Player[takeoverobjects[i].player_index]) != NULL) {
                takeoverobjects[i].object->dead = 0;
                takeoverobjects[i].object->flags_1fc_word |= 0x1000;
                takeoverobjects[i].object->flags_1fc_word |= 1;
                takeoverobjects[i].object->ai_packet.state = 2;
                SnapCreaturePos(takeoverobjects[i].object, &controller->position, controller->movement_angle,
                                &controller->ai_packet.pathinfo, 1);
                InitPlayerAI(controller);
                TakeOverGameObject2(controller, takeoverobjects[i].object, 0);
            } else {
                SnapCreaturePos(takeoverobjects[i].object, &takeoverobjects[i].position, takeoverobjects[i].angle, NULL, 1);
            }
        }
    }
}
