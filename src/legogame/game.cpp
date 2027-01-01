// from saga-pc src/legogame/game.cpp and src/legoapi/utilities.cpp
#include "legogame/game.h"
#include "legogame/oldgame.h"
#include "legogame/grabber.h"

extern "C" {
#include "nu2api/nusound3/nusound.h"
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "legoapi/areas.h"
#include "legoapi/audio.h"
#include "legoapi/cheats.h"
#include "legoapi/cutscenes.h"
#include "legoapi/fx.h"
#include "legoapi/gameanim.h"
#include "legoapi/gamepads.h"
#include "legoapi/levels.h"
#include "legoapi/minitroopers.h"
#include "legoapi/parts.h"
#include "legoapi/screen.h"
#include "legoapi/surfaces.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/creature.h"
#include "legogame/game_obj.h"
#include "legogame/gamecam.h"
#include "legogame/gizmopickup.h"
#include "legogame/missions.h"
#include "legogame/move.h"
#include "legogame/panel.h"
#include "legogame/players.h"
#include "legogame/torpedo.h"
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/gamelib/apiobject.h"
#include "legoapi/bolts.h"
#include "legoapi/explosions.h"
#include "legoapi/faders.h"
#include "legoapi/gamemessages.h"
#include "legoapi/gizforce.h"
#include "legoapi/gizturret.h"
#include "legoapi/lighting.h"
#include "legoapi/obstacles.h"
#include "legoapi/pushblocks.h"
#include "legoapi/spinners.h"
#include "legoapi/text.h"
#include "legogame/collection.h"
#include "legogame/customise.h"
#include "legogame/game_deb.h"
#include "legogame/gameai.h"
#include "legogame/gizbombgen.h"
#include "legogame/hint.h"
#include "legogame/hub.h"
#include "legogame/levels.h"

extern "C" {
#include "gameapi/gamelib/NewTerrain.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "gameapi/gui/gamemenu/apisave.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/gamelib/saveload.h"
#include "nu2api/nu3d/nuanim.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/nu3d/nutexanim.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nulang.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/vumtx.h"

    extern int g_unk0064bb70; /* set while there is no new mode to go to */
    extern GAMECAMERA *g_unk0063c07c;
    extern int g_unk0064f714;    /* the language */
    extern int g_unk00641cdc[6]; /* the pieces that the two made up characters start with */
    extern int g_unk0066a32c;    /* every area of the episodes is complete */
    extern int g_unk0370fed8[2];
    extern int DemoCoinTrigger; /* how many characters the coins of the demo brought */
    extern int PlayerID[2];
    extern CHARACTERDATA CDataList[];
    extern int g_unk0066bed0; /* the console shows PAL pictures */
    extern float g_unk036f60b4;
    extern char g_unk037064f0[]; /* the product code */
    extern char *g_unk0064c8a4;
    extern char g_unk0064c8a8[3][16]; /* the product codes whose saves the game reads */
    extern char g_unk0064c860[];
    extern int g_unk03700470;
    extern int g_unk037004f8;
    extern VARIPTR permbuffer_base;
    extern VARIPTR g_unk0066a3fc;
    extern VARIPTR g_unk0066a3d4;
    extern MENUFNINFO g_unk0064ca60[27];
    extern int g_unk03707740; /* the most levels that an area has */
    extern int GOLDBRICKPOINTS;
    extern int g_unk03713070;
    extern OLDGAMESAVE Old_Game;
    extern GAMESAVE AutoLoadGame;
    extern CUTSCENEPLAYERCLIP g_unk00643860[];
    extern int g_unk03700520[81];
    void FUN_004840d0(MENU *menu, float y);
    void InitGameCData(void);
    int CompletionCharacter(COLLECT_ITEM *item);
    void Obstacles_OpenAllDoors(void);
    int ResetWorldInfo(WORLDINFO *world, int level);
    int PCGetConfigValue(int index);
    void dummyFunc();
    void SetAnimBlendMode(int mode);
    void SetAPIObjPlaySfxByIdFn(void (*play_sfx)(int, NUVEC *));
    extern TIMER g_unk036f6070;
    extern TIMER PauseTimer;
    extern float JoinInTime;
    extern int g_unk0066bedc;
    extern float g_unk0066b6e0[2];
    extern unsigned int BonusCoinTotal;
    extern unsigned int BonusCoinTarget;
    extern int makebaddiesforgetinresetbits;
    extern u64 LevHSpecialExists;
    extern int g_unk00660c5c;
    extern int g_unk00660c64;
    extern int g_unk0066a2ac;
    extern NUVEC g_unk03735f90;
    extern NUVEC g_unk03735c30;
    extern CUTINFO *newmode_cutinfo;
    void InitMenuButtons(void);
    void ShoveObjectSysReset(void);
    void ResetTeleports(WORLDINFO *world);
    void ResetForceBack(void);
    void ReStoreStatusTakeOverObjectSys(int restore_progress);
    void BuildIts_Reset(WORLDINFO *world);
    void LevBuildIt_Reset(WORLDINFO *world);
    void StartCutAudio(void);
    void GameCameraMakeMiniCut2(NUVEC *position, NUVEC *target, float start, float end, float blend_in, float blend_out, int follow_target,
                                int borders);
    void GameCameraMakeMiniCut(NUGSPLINE *spline, float start, float end, float blend_in, float blend_out, int borders, int unknown);
    extern PART *g_unk006620c4; /* the part that hits a force object */
    extern BLADE BladeTab[];
    void NewLanguage(int language);
    void StopPadMotors(void);
    void Grabber_Reset(WORLDINFO *world);
    extern float g_unk03706228;
    extern int SuperStoryEpisode; /* the episode of the super story */
    extern TIMER SuperStoryTimer; /* and how long it takes */
    extern float DEFAULTFPS;
    extern VARIPTR g_unk0066a3dc;
    extern VARIPTR g_unk0066a3e0;
    extern NUGSCN *vehicle_scene;
    extern NUGSCN *g_unk0066a3d0;
    extern NUGSCN *g_unk0066a3c0;
    extern NUGSCN *g_unk0066a3c4;
    void NuSpecialUpdate(NUHSPECIAL *special);
    void SetPlayer(void);
    void ConfigureComplexShadow(int);
    float GetVehicleAreaRememberSpeed(void);
    void LightSabreDebris(GAMEOBJECT *object);
    void RotateGameMatrix(NUMTX *matrix, int order, u16 x_rotation, u16 y_rotation, u16 z_rotation);
    int NuPortalSetActive(NUGSCN *scene, int portal, int active);
}

extern NUGSCN *g_unk03713120[]; /* the scenes of the characters */
extern PLAYERCHARACTERCONFIG g_unk037135c0[];
extern i16 g_unk00641a88[];
extern int g_unk037135b8;
extern int SHOPHINTCOUNT;
extern i16 ShopHintIds[24];

/* A spline of the level that the game finds by its name. */
typedef struct SPLINETABLE {
    NUGSCN **scene; /* 0x00, NULL: the level's */
    char *name;     /* 0x04 */
    u16 minimum;    /* 0x08, how many points it must have, 0: any */
    u16 maximum;    /* 0x0a */
    i16 level;      /* 0x0c, the one level it is for, -1: all */
    i16 area;       /* 0x0e */
} SPLINETABLE;

#define SPLINE_COUNT 22
#define OBJECT_COUNT 0x220

extern "C" {
    i16 DemoCoinTriggerID[3] = {46, 17, 165};
    unsigned int DemoCoinTriggerTotal[3] = {50000, 80000, 150000};
}
float g_unk006439bc = 0.1f;  /* how near the end of a level of difficulty counts */
float g_unk006439c0 = 30.0f; /* and for how many seconds */
extern "C" {
    struct nunrand_s GAMERAND = {0x1f3ad27f};
}
int qseed = 0x3039;
extern "C" {
    int new_mode = -1;
    EXTRASCHEAT ExtrasCheats[26] = {
        {674, 0, -1, 2059293282, {128, 241, 93}, 250000, "shop_tool25"},  {672, 0, -1, 3170523652, {128, 241, 93}, 30000, "shop_tool1"},
        {671, 0, -1, 2713303820, {128, 241, 93}, 10000, "shop_tool2"},    {668, 0, -1, 96928720, {128, 241, 93}, 10000, "shop_tool3"},
        {677, 0, -1, 1382646398, {128, 241, 93}, 5000, "shop_tool4"},     {669, 0, -1, 871423405, {128, 241, 93}, 10000, "shop_tool5"},
        {678, 0, -1, 933946690, {128, 241, 93}, 5000, "shop_tool6"},      {682, 0, -1, 1343987654, {128, 241, 93}, 30000, "shop_tool7"},
        {685, 0, -1, 161968705, {128, 241, 93}, 25000, "shop_tool8"},     {667, 0, -1, 390352534, {128, 241, 93}, 26000, "shop_tool9"},
        {687, 0, -1, 539242021, {128, 241, 93}, 40000, "shop_tool10"},    {664, 0, -1, 2248485487, {128, 241, 93}, 900000, "shop_tool11"},
        {666, 0, -1, 1611189978, {128, 241, 93}, 2000000, "shop_tool13"}, {681, 0, -1, 895774193, {128, 241, 93}, 20000, "shop_tool12"},
        {684, 0, -1, 4255185557, {128, 241, 93}, 40000, "shop_tool14"},   {670, 0, -1, 4174604840, {128, 241, 93}, 6000000, "shop_tool15"},
        {683, 0, -1, 1959207862, {128, 241, 93}, 290000, "shop_tool16"},  {665, 0, -1, 1001519881, {128, 241, 93}, 500000, "shop_tool17"},
        {676, 0, -1, 933594506, {128, 241, 93}, 12000000, "shop_tool18"}, {688, 0, -1, 1963095400, {128, 241, 93}, 15000, "shop_tool19"},
        {673, 0, -1, 3015295118, {128, 241, 93}, 75000, "shop_tool20"},   {679, 0, -1, 1973122011, {128, 241, 93}, 20000000, "shop_tool21"},
        {689, 0, -1, 1186931199, {128, 241, 93}, 50000, "shop_tool22"},   {686, 0, -1, 1155723845, {128, 241, 93}, 90000, "shop_tool23"},
        {680, 0, -1, 69556847, {128, 241, 93}, 30000000, "shop_tool24"},  {690, 0, -1, 0, {128, 241, 93}, 0, "shop_tool1"},
    };
}
SPLINETABLE SplineTable[SPLINE_COUNT] = {
    {NULL, "start", 2, 0, -1, -1},        {NULL, "start_cam", 2, 0, -1, -1},        {NULL, "point_cam", 2, 2, -1, -1},
    {NULL, "finish_line", 2, 2, -1, -1},  {NULL, "cam_start", 2, 2, -1, -1},        {NULL, "split", 2, 2, -1, -1},
    {NULL, "map_cam", 2, 0, -1, -1},      {NULL, "map_look", 2, 0, -1, -1},         {NULL, "e4_entrance", 2, 2, 176, -1},
    {NULL, "e5_entrance", 2, 2, 176, -1}, {NULL, "e6_entrance", 2, 2, 176, -1},     {NULL, "jabba_entrance1", 2, 2, 176, -1},
    {NULL, "char_cam", 2, 2, 176, -1},    {NULL, "Turn_Around_1", 2, 1024, -1, -1}, {NULL, "Turn_Around_2", 2, 1024, -1, -1},
    {NULL, "custard", 4, 4, 176, -1},     {NULL, "bonus_zone_1", 3, 0, -1, -1},     {NULL, "bonus_zone_2", 3, 0, -1, -1},
    {NULL, "bonus_zone_3", 3, 0, -1, -1}, {NULL, "bonus_zone_4", 3, 0, -1, -1},     {NULL, "bonus_zone_5", 3, 0, -1, -1},
    {NULL, "mission_cam", 2, 2, 176, -1},
};
OBJECTTABLE ObjectTable[OBJECT_COUNT] = {{1, "parallax"},
                                         {1, "rod"},
                                         {1, "phone"},
                                         {1, "legal"},
                                         {1, "back"},
                                         {1, "slave1_level"},
                                         {4, "mem_card"},
                                         {0, "blaster"},
                                         {0, "walkie_talkie"},
                                         {0, "pistolgrey"},
                                         {0, "pistolchrome"},
                                         {0, "lightsabrehandle"},
                                         {0, "doublelightsabrehandle"},
                                         {0, "gun"},
                                         {0, "bowcaster"},
                                         {0, "blaster_blue"},
                                         {0, "submachinegun"},
                                         {0, "poop"},
                                         {0, "peri"},
                                         {0, "spear"},
                                         {0, "storm_target"},
                                         {0, "bounty_target"},
                                         {0, "lever_glow"},
                                         {0, "blasterbolt"},
                                         {0, "blasterboltglow"},
                                         {0, "blasterbolt_red"},
                                         {0, "blasterboltglow_red"},
                                         {0, "blasterbolt_green"},
                                         {0, "blasterboltglow_green"},
                                         {0, "blasterbolt_blue"},
                                         {0, "blasterboltglow_blue"},
                                         {0, "double_blasterBolt"},
                                         {0, "double_blasterBoltglow"},
                                         {0, "lightsabrered"},
                                         {0, "lightsabreglowred"},
                                         {0, "lightsabregreen"},
                                         {0, "lightsabreglowgreen"},
                                         {0, "lightsabreblue"},
                                         {0, "lightsabreglow"},
                                         {0, "lightsabrepurple"},
                                         {0, "lightsabreglowpurple"},
                                         {0, "doublelightsabrered"},
                                         {0, "doublelightsabreglow"},
                                         {2, "destroyershield"},
                                         {2, "destroyershield_red"},
                                         {3, "xwingbolt"},
                                         {3, "xwingboltglow"},
                                         {3, "laser_green"},
                                         {3, "laser_green"},
                                         {0, "green_blob"},
                                         {0, "green_blob_glow"},
                                         {3, "xwing_thruster"},
                                         {3, "xwing_thruster_glow"},
                                         {3, "photontorpedo"},
                                         {3, "photontorpedoglow"},
                                         {3, "photontorpedoglow1"},
                                         {0, "blasterbolt_ref"},
                                         {0, "blasterboltglow_ref"},
                                         {0, "blasterbolt_red_ref"},
                                         {0, "blasterboltglow_red_ref"},
                                         {0, "blasterbolt_green_ref"},
                                         {0, "blasterboltglow_green_ref"},
                                         {0, "blasterbolt_blue_ref"},
                                         {0, "blasterboltglow_blue_ref"},
                                         {0, "double_blasterbolt_ref"},
                                         {0, "double_blasterboltGlow_ref"},
                                         {0, "lightsabrered_ref"},
                                         {0, "lightsabreglowred_ref"},
                                         {0, "lightsabregreen_ref"},
                                         {0, "lightsabreglowgreen_ref"},
                                         {0, "lightsabreblue_ref"},
                                         {0, "lightsabreglow_ref"},
                                         {0, "lightsabrepurple_ref"},
                                         {0, "lightsabreglowpurple_ref"},
                                         {0, "doublelightsabrered_ref"},
                                         {0, "doublelightsabreglow_ref"},
                                         {2, "destroyershield_ref"},
                                         {2, "destroyershield_red_ref"},
                                         {3, "xwingbolt_ref"},
                                         {3, "xwingboltglow_ref"},
                                         {3, "laser_green_ref"},
                                         {3, "laserglow_green_ref"},
                                         {0, "green_blob_ref"},
                                         {0, "green_blob_glow_ref"},
                                         {3, "xwing_thruster_ref"},
                                         {3, "xwing_thruster_glow_ref"},
                                         {3, "photontorpedo_ref"},
                                         {3, "photontorpedo_glow_ref"},
                                         {3, "photontorpedoshadow"},
                                         {3, "arrow"},
                                         {3, "death_star"},
                                         {2, "question_icon"},
                                         {2, "mouse_glow"},
                                         {2, "lando_calrissian_icon"},
                                         {2, "lando_calrissian_icon1"},
                                         {2, "boba_fett_icon"},
                                         {2, "bob_fett_icon1"},
                                         {2, "darth_vader_icon"},
                                         {2, "darth_vader_icon1"},
                                         {2, "obiwan_jedi_icon"},
                                         {2, "obiwan_jedi_icon1"},
                                         {2, "r2d2_icon"},
                                         {2, "r2d2_icon1"},
                                         {2, "r4p17_icon"},
                                         {2, "r4p17_icon1"},
                                         {2, "c3p0_icon"},
                                         {2, "c3p0_icon1"},
                                         {2, "tc14_icon"},
                                         {2, "tc14_icon1"},
                                         {2, "luke_trooper_icon"},
                                         {2, "luke_trooper_icon1"},
                                         {2, "luke_tatooine_icon"},
                                         {2, "luke_tatooine_icon1"},
                                         {2, "luke_jedi_icon"},
                                         {2, "luke_jedi_icon1"},
                                         {2, "luke_bespin_icon"},
                                         {2, "luke_bespin_icon1"},
                                         {2, "luke_endor_icon"},
                                         {2, "luke_endor_icon1"},
                                         {2, "luke_pilot_icon"},
                                         {2, "luke_pilot_icon1"},
                                         {2, "luke_dagobah_icon"},
                                         {2, "luke_dagobah_icon1"},
                                         {2, "han_solo_icon"},
                                         {2, "han_solo_icon1"},
                                         {2, "han_trooper_icon"},
                                         {2, "han_trooper_icon1"},
                                         {2, "han_solo_skiff_icon"},
                                         {2, "han_solo_skiff_icon1"},
                                         {2, "han_solo_hood_icon"},
                                         {2, "han_solo_hood_icon1"},
                                         {2, "han_solo_hoth_icon"},
                                         {2, "han_solo_hoth_icon1"},
                                         {2, "leia_hoth_icon"},
                                         {2, "leia_hoth_icon1"},
                                         {2, "princess_leia_icon"},
                                         {2, "princess_leia_icon1"},
                                         {2, "rebel_trooper_icon"},
                                         {2, "rebel_trooper_icon1"},
                                         {2, "dack_pilot_icon"},
                                         {2, "dack_pilot_icon1"},
                                         {2, "reble_friend_icon"},
                                         {2, "reble_friend_icon1"},
                                         {2, "chewbacca_icon"},
                                         {2, "chewbacca_icon1"},
                                         {2, "storm_trooper_icon"},
                                         {2, "storm_trooper_icon1"},
                                         {2, "yoda_icon"},
                                         {2, "yoda_icon1"},
                                         {2, "gonk_droid_icon"},
                                         {2, "gonk_droid_icon1"},
                                         {2, "leia_bespin_icon"},
                                         {2, "leia_bespin_icon1"},
                                         {2, "tuskan_raider_icon"},
                                         {2, "tuskan_raider_icon1"},
                                         {2, "death_star_trooper_icon"},
                                         {2, "death_star_trooper_icon1"},
                                         {2, "imperial_shuttle_pilot_icon"},
                                         {2, "imperial_shuttle_pilot_icon1"},
                                         {2, "imperial_officer_icon"},
                                         {2, "imperial_officer_icon1"},
                                         {2, "jawa_icon"},
                                         {2, "jawa_icon1"},
                                         {2, "tie_fighter_pilot_icon"},
                                         {2, "tie_fighter_pilot_icon1"},
                                         {2, "snow_trooper_icon"},
                                         {2, "snow_trooper_icon1"},
                                         {2, "beach_trooper_icon"},
                                         {2, "beach_trooper_icon1"},
                                         {2, "sand_trooper_icon"},
                                         {2, "sand_trooper_icon1"},
                                         {2, "scout_trooper_icon"},
                                         {2, "scout_trooper_icon1"},
                                         {2, "jango_fett_icon"},
                                         {2, "jango_fett_icon1"},
                                         {2, "the_emperor_icon"},
                                         {2, "the_emperor_icon1"},
                                         {2, "grievous_icon"},
                                         {2, "grievous_icon1"},
                                         {2, "darth_maul_icon"},
                                         {2, "darth_maul_icon1"},
                                         {2, "mace_windu_icon"},
                                         {2, "mace_windu_icon1"},
                                         {2, "mace_windu_e3_icon"},
                                         {2, "mace_windu_e3_icon1"},
                                         {2, "body_guard_icon"},
                                         {2, "body_guard_icon1"},
                                         {2, "droideka_icon"},
                                         {2, "droideka_icon1"},
                                         {2, "mouse_droid_icon"},
                                         {2, "mouse_droid_icon1"},
                                         {2, "battle_droid_icon"},
                                         {2, "battle_droid_icon1"},
                                         {2, "battle_droid_com_icon"},
                                         {2, "battle_droid_com_icon1"},
                                         {2, "battle_droid_geo_icon"},
                                         {2, "battle_droid_geo_icon1"},
                                         {2, "battle_droid_sec_icon"},
                                         {2, "battle_droid_sec_icon1"},
                                         {2, "wookie_icon"},
                                         {2, "wookie_icon1"},
                                         {2, "palpatine_icon"},
                                         {2, "palpatine_icon1"},
                                         {2, "obiwan_padawan_icon"},
                                         {2, "obiwan_padawan_icon1"},
                                         {2, "obiwan_e3_icon"},
                                         {2, "obiwan_e3_icon1"},
                                         {2, "obiwan_icon"},
                                         {2, "obiwan_icon1"},
                                         {2, "padme_icon"},
                                         {2, "padme_icon1"},
                                         {2, "padme_battle_icon"},
                                         {2, "padme_battle_icon1"},
                                         {2, "padme_clawed_icon"},
                                         {2, "padme_clawed_icon1"},
                                         {2, "padme_geo_icon"},
                                         {2, "padme_geo_icon1"},
                                         {2, "amidala_icon"},
                                         {2, "amidala_icon1"},
                                         {2, "battle_droid_super_icon"},
                                         {2, "battle_droid_super_icon1"},
                                         {2, "ki_adimundi_icon"},
                                         {2, "ki_adimundi_icon1"},
                                         {2, "kit_fisto_icon"},
                                         {2, "kit_fisto_icon1"},
                                         {2, "luminare_icon"},
                                         {2, "luminare_icon1"},
                                         {2, "shaak_ti_icon"},
                                         {2, "shaak_ti_icon1"},
                                         {2, "clone_trooper_icon"},
                                         {2, "clone_trooper_icon1"},
                                         {2, "clone_trooper_e3_icon"},
                                         {2, "clone_trooper_e3_icon1"},
                                         {2, "clone_pilot_icon"},
                                         {2, "clone_pilot_icon1"},
                                         {2, "clone_sand_icon"},
                                         {2, "clone_sand_icon1"},
                                         {2, "clone_swamp_icon"},
                                         {2, "clone_swamp_icon1"},
                                         {2, "clone_walker_icon"},
                                         {2, "clone_walker_icon1"},
                                         {2, "clone_intruder_icon"},
                                         {2, "clone_intruder_icon1"},
                                         {2, "anakin_boy_icon"},
                                         {2, "anakin_boy_icon1"},
                                         {2, "boba_fett_boy_icon"},
                                         {2, "boba_fett_boy_icon1"},
                                         {2, "geonosian_icon"},
                                         {2, "geonosian_icon1"},
                                         {2, "anakin_jedi_icon"},
                                         {2, "anakin_jedi_icon1"},
                                         {2, "anakin_padawan_icon"},
                                         {2, "anakin_padawan_icon1"},
                                         {2, "panaka_icon"},
                                         {2, "panaka_icon1"},
                                         {2, "jarjar_icon"},
                                         {2, "jarjar_icon1"},
                                         {2, "pk_droid_icon"},
                                         {2, "pk_droid_icon1"},
                                         {2, "royal_guard_icon"},
                                         {2, "royal_guard_icon1"},
                                         {2, "gamorrean_guard_icon"},
                                         {2, "gamorrean_guard_icon1"},
                                         {2, "count_dooku_icon"},
                                         {2, "count_dooku_icon1"},
                                         {2, "quigon_icon"},
                                         {2, "quigon_icon1"},
                                         {2, "han_solo_carbonite_icon"},
                                         {2, "han_solo_carbonite_icon1"},
                                         {2, "rebel_trooper_hoth_icon"},
                                         {2, "rebel_trooper_hoth_icon1"},
                                         {2, "leia_boushh_icon"},
                                         {2, "leia_boushh_icon1"},
                                         {2, "leia_boushh_hat_icon"},
                                         {2, "leia_boushh_hat_icon1"},
                                         {2, "grand_moth_tarkin_icon"},
                                         {2, "grand_moth_tarkin_icon1"},
                                         {2, "ugnaught_icon"},
                                         {2, "ugnaught_icon1"},
                                         {2, "leia_slave_icon"},
                                         {2, "leia_slave_icon1"},
                                         {2, "leia_endor_icon"},
                                         {2, "leia_endor_icon1"},
                                         {2, "greedo_icon"},
                                         {2, "greedo_icon1"},
                                         {2, "imperial_spy_icon"},
                                         {2, "imperial_spy_icon1"},
                                         {2, "bib_fortuna_icon"},
                                         {2, "bib_fortuna_icon1"},
                                         {2, "skiff_guard_icon"},
                                         {2, "skiff_guard_icon1"},
                                         {2, "womp_rat_icon"},
                                         {2, "womp_rat_icon1"},
                                         {2, "silhouette_icon"},
                                         {2, "silhouette_icon1"},
                                         {2, "lobot_icon"},
                                         {2, "lobot_icon1"},
                                         {2, "bespin_guard_icon"},
                                         {2, "bespin_guard_icon1"},
                                         {2, "imperial_gaurd_icon"},
                                         {2, "imperial_gaurd_icon1"},
                                         {2, "obiwan_ghost_icon"},
                                         {2, "obiwan_ghost_icon1"},
                                         {2, "palace_guard_1_icon"},
                                         {2, "palace_guard_1_icon1"},
                                         {2, "ig88_icon"},
                                         {2, "ig88_icon1"},
                                         {2, "ewok_icon"},
                                         {2, "ewok_icon1"},
                                         {2, "wicket_icon"},
                                         {2, "wicket_icon1"},
                                         {2, "lando_palace_guard_icon"},
                                         {2, "lando_palace_guard_icon1"},
                                         {2, "luke_hoth_icon"},
                                         {2, "luke_hoth_icon1"},
                                         {2, "leia_prisoner_icon"},
                                         {2, "leia_prisoner_icon1"},
                                         {2, "han_endor_icon"},
                                         {2, "han_endor_icon1"},
                                         {2, "captain_antilles_icon"},
                                         {2, "captain_antilles_icon1"},
                                         {2, "admiral_ackbar_icon"},
                                         {2, "admiral_ackbar_icon1"},
                                         {2, "bossk_icon"},
                                         {2, "bossk_icon1"},
                                         {2, "dengar_icon"},
                                         {2, "dengar_icon1"},
                                         {2, "flom_icon"},
                                         {2, "flom_icon1"},
                                         {2, "anakin_ghost_icon"},
                                         {2, "anakin_ghost_icon1"},
                                         {2, "yoda_ghost_icon"},
                                         {2, "yoda_ghost_icon1"},
                                         {2, "atat_driver_icon"},
                                         {2, "atat_driver_icon1"},
                                         {2, "skeleton_icon"},
                                         {2, "skeleton_icon1"},
                                         {2, "naff_droid_1_icon"},
                                         {2, "naff_droid_1_icon1"},
                                         {2, "naff_droid_2_icon"},
                                         {2, "naff_droid_2_icon1"},
                                         {2, "naff_droid_3_icon"},
                                         {2, "naff_droid_3_icon1"},
                                         {2, "naff_droid_4_icon"},
                                         {2, "naff_droid_4_icon1"},
                                         {2, "engineer_icon"},
                                         {2, "engineer_icon1"},
                                         {2, "engineer2_icon"},
                                         {2, "engineer2_icon1"},
                                         {2, "rancor_icon"},
                                         {2, "rancor_icon1"},
                                         {2, "xwing_icon"},
                                         {2, "xwing_icon1"},
                                         {2, "ywing_icon"},
                                         {2, "ywing_icon1"},
                                         {2, "snowspeeder_icon"},
                                         {2, "snowspeeder_icon1"},
                                         {2, "falcon_icon"},
                                         {2, "falcon_icon1"},
                                         {2, "tie_fighter_icon"},
                                         {2, "tie_fighter_icon1"},
                                         {2, "tie_interceptor_icon"},
                                         {2, "tie_interceptor_icon1"},
                                         {2, "slave1_icon"},
                                         {2, "slave1_icon1"},
                                         {2, "tie_advance_icon"},
                                         {2, "tie_advance_icon1"},
                                         {2, "tie_bomber_icon"},
                                         {2, "tie_bomber_icon1"},
                                         {2, "imperial_shuttle_icon"},
                                         {2, "imperial_shuttle_icon1"},
                                         {2, "speeder_bike_icon"},
                                         {2, "speeder_bike_icon1"},
                                         {2, "mini_republic_cruiser_icon"},
                                         {2, "mini_republic_cruiser_icon1"},
                                         {2, "mini_gungan_bongo_icon"},
                                         {2, "mini_gungan_bongo_icon1"},
                                         {2, "mini_royal_starship_icon"},
                                         {2, "mini_royal_starship_icon1"},
                                         {2, "mini_sebulba_pod_icon"},
                                         {2, "mini_sebulba_pod_icon1"},
                                         {2, "mini_naboo_starfighter_icon"},
                                         {2, "mini_naboo_starfighter_icon1"},
                                         {2, "mini_sith_infiltrator_icon"},
                                         {2, "mini_sith_infiltrator_icon1"},
                                         {2, "mini_jedi_starfighter_icon"},
                                         {2, "mini_jedi_starfighter_icon1"},
                                         {2, "droideka_icon"},
                                         {2, "droideka_icon1"},
                                         {2, "mini_gunship_icon"},
                                         {2, "mini_gunship_icon1"},
                                         {2, "mini_atte_icon"},
                                         {2, "mini_atte_icon1"},
                                         {2, "mini_solar_sailor_icon"},
                                         {2, "mini_solar_sailor_icon1"},
                                         {2, "mini_dropship_icon"},
                                         {2, "mini_dropship_icon1"},
                                         {2, "mini_emergency_ship_icon"},
                                         {2, "mini_emergency_ship_icon1"},
                                         {2, "mini_e3_jedi_starfighter_icon"},
                                         {2, "mini_e3_jedi_starfighter_icon1"},
                                         {2, "mini_wookie_cat_icon"},
                                         {2, "mini_wookie_cat_icon1"},
                                         {2, "mini_e3_x_wing_icon"},
                                         {2, "mini_e3_x_wing_icon1"},
                                         {2, "mini_v_wing_icon"},
                                         {2, "mini_v_wing_icon1"},
                                         {3, "atat_icon"},
                                         {3, "atat_icon1"},
                                         {3, "atst_icon"},
                                         {3, "atst_icon1"},
                                         {3, "probe_icon"},
                                         {3, "probe_icon1"},
                                         {2, "mini_millennium_falcon_icon"},
                                         {2, "mini_millennium_falcon_icon1"},
                                         {2, "mini_x_wing_icon"},
                                         {2, "mini_x_wing_icon1"},
                                         {2, "mini_tie_interceptor_icon"},
                                         {2, "mini_tie_interceptor_icon1"},
                                         {2, "mini_imperial_shuttle_icon"},
                                         {2, "mini_imperial_shuttle_icon1"},
                                         {2, "mini_slave1_icon"},
                                         {2, "mini_slave1_icon1"},
                                         {2, "mini_tie_advance_icon"},
                                         {2, "mini_tie_advance_icon1"},
                                         {2, "mini_tie_fighter_icon"},
                                         {2, "mini_tie_fighter_icon1"},
                                         {2, "mini_sand_crawler_icon"},
                                         {2, "mini_sand_crawler_icon1"},
                                         {2, "mini_atst_icon"},
                                         {2, "mini_atst_icon1"},
                                         {2, "mini_atat_icon"},
                                         {2, "mini_atat_icon1"},
                                         {2, "mini_star_destroyer_icon"},
                                         {2, "mini_star_destroyer_icon1"},
                                         {2, "mini_y_wing_icon"},
                                         {2, "mini_y_wing_icon1"},
                                         {2, "mini_snow_speeder_icon"},
                                         {2, "mini_snow_speeder_icon1"},
                                         {2, "mini_land_speeder_icon"},
                                         {2, "mini_land_speeder_icon1"},
                                         {2, "mini_sail_barge_icon"},
                                         {2, "mini_sail_barge_icon1"},
                                         {2, "mini_desert_skiff_icon"},
                                         {2, "mini_desert_skiff_icon1"},
                                         {2, "mini_cloud_car_icon"},
                                         {2, "mini_cloud_car_icon1"},
                                         {2, "mini_tie_bomber_icon"},
                                         {2, "mini_tie_bomber_icon1"},
                                         {2, "catapult_icon"},
                                         {2, "catapult_icon"},
                                         {3, "gun_turret_icon"},
                                         {3, "gun_turret_icon1"},
                                         {0, "icon_back_green1"},
                                         {0, "icon_back_green"},
                                         {0, "icon_back_blue1"},
                                         {0, "icon_back_blue"},
                                         {0, "icon_back_neutral1"},
                                         {0, "icon_back_neutral"},
                                         {0, "coin_side1"},
                                         {0, "coin_side2"},
                                         {0, "coin_side3"},
                                         {0, "coin_side4"},
                                         {0, "coin_side5"},
                                         {0, "coin_side6"},
                                         {0, "coin_side7"},
                                         {0, "coin_side8"},
                                         {0, "coin_side9"},
                                         {0, "coin_side10"},
                                         {0, "silver_pan_coin1"},
                                         {0, "silver_pan_coin2"},
                                         {0, "silver_pan_coin3"},
                                         {0, "silver_pan_coin4"},
                                         {0, "silver_coin1"},
                                         {0, "silver_coin2"},
                                         {0, "silver_coin3"},
                                         {0, "silver_coin4"},
                                         {0, "gold_pan_coin1"},
                                         {0, "gold_pan_coin2"},
                                         {0, "gold_pan_coin3"},
                                         {0, "gold_pan_coin4"},
                                         {0, "gold_coin1"},
                                         {0, "gold_coin2"},
                                         {0, "gold_coin3"},
                                         {0, "gold_coin4"},
                                         {0, "blue_pan_coin1"},
                                         {0, "blue_pan_coin2"},
                                         {0, "blue_pan_coin3"},
                                         {0, "blue_pan_coin4"},
                                         {0, "blue_coin1"},
                                         {0, "blue_coin2"},
                                         {0, "blue_coin3"},
                                         {0, "blue_coin4"},
                                         {0, "heart"},
                                         {0, "flat_heart"},
                                         {0, "silver_heart"},
                                         {0, "mini_kit_pickup"},
                                         {0, "char_pickup"},
                                         {0, "red_brick"},
                                         {0, "gold_brick"},
                                         {0, "info"},
                                         {3, "purple_coin1"},
                                         {3, "purple_coin2"},
                                         {3, "purple_coin3"},
                                         {3, "purple_coin4"},
                                         {3, "purple_pan_coin1"},
                                         {3, "purple_pan_coin2"},
                                         {3, "purple_pan_coin3"},
                                         {3, "purple_pan_coin4"},
                                         {0, "ripple_green"},
                                         {0, "ripple_green1"},
                                         {0, "ripple_red"},
                                         {0, "ripple_red1"},
                                         {0, "ripple_blue"},
                                         {0, "ripple_blue1"},
                                         {0, "ripple_purple"},
                                         {0, "ripple_purple1"},
                                         {0, "zip_ring"},
                                         {1, "crate"},
                                         {0, "moustache"},
                                         {0, "nose"},
                                         {0, "beard"},
                                         {0, "jango_rocket"},
                                         {0, "thermal"},
                                         {0, "thermal_red_off"},
                                         {0, "thermal_red_on"},
                                         {2, "part_boulder"},
                                         {2, "pebble_ewok"},
                                         {2, "photontorpedo_ewok"},
                                         {2, "photontorpedoglow_ewok"},
                                         {2, "pebble_wicket"},
                                         {2, "photontorpedo_wicket"},
                                         {2, "photontorpedoglow_wicket"},
                                         {0, "hat_1"},
                                         {0, "hat_3"},
                                         {0, "hat_4"},
                                         {0, "hat_5"},
                                         {0, "stormTrooperHelmet"},
                                         {0, "bountyHelmet"},
                                         {3, "ATAT_PART_1"},
                                         {0, "zip_flower1"},
                                         {0, "zip_flower2"},
                                         {0, "zip_flower3"},
                                         {3, "FalconGlow"}};
static int PartSpread = 30;
char *TexAnimScripts[] = {"arrow",          "blink_01", "blink_02",  "blink_03",    "coin",   "coin_pause", "control",    "ds_esc_intro_1",
                          "ds_esc_intro_2", "ds_1",     "helpmeobi", "lightening1", "plasma", "screen",     "Dso_screen", NULL};
/* The snow troopers: what they look like at each step, how fast they go and turn, how high they hop. */
static int TrooperStepFrames[4] = {1, 2, 1, 0};
static float trooperspeedtab[4] = {0.3f, 0.4f, 0.5f, 0.6f};
static float MiniTrooperTurnRate = 3.0f;
static float MiniTrooperHopHeight = 0.04f;
static int MiniTrooperGroundRefreshMask = 15;
static int trooperteamcount;
static float teamswitchtimer;

unsigned int texanimbits;
NUMTL *g_unk037106f0;
NUMTL *g_unk037106f4;
NUMTL *SolidMtl;
NUMTL *FadeMtl2;

#define ANGLE_FROM_DEGREES(degrees) ((degrees) * 0x10000 / 360)

/* In the demo, the coins of both players bring new characters. */
extern "C" void DemoCoinCode(void) {
    char text[32];
    int i;

    if (Player[0] != NULL && Player[0]->player.coin_packet != NULL) {
        g_unk0370fed8[0] = Player[0]->player.coin_packet->coins;
    }
    if (Player[1] != NULL) {
        g_unk0370fed8[1] = Player[1]->player.coin_packet->coins;
    }
    for (i = 0; i < 3; i++) {
        if (DemoCoinTrigger <= i && (unsigned int)(g_unk0370fed8[0] + g_unk0370fed8[1]) >= DemoCoinTriggerTotal[i]) {
            NuStrCpy(text, TTab[CDataList[DemoCoinTriggerID[DemoCoinTrigger]].name_id]);
            NuStrCat(text, " ");
            NuStrCat(text, TTab[79]);
            AddFancyMessage(text, 0.0f, -0.3f, 0.5f, 2.0f, 1, 0);
            if (!FreePlay) {
                CancelHint();
                SetHint(0x26f, 0);
            }
            DemoCoinTrigger++;
        }
    }
}

extern "C" float AdaptiveDifficultyChange(ADAPTIVEDIFFICULTY *difficulty, float amount) {
    if (difficulty != NULL && ExtrasCheats[25].on && !BonusArea && !GAMEDEMO) {
        difficulty->accumulator += amount;
        if (difficulty->accumulator >= 1.0f) {
            if (difficulty->level < 4) {
                difficulty->level++;
                difficulty->accumulator = 0.5f;
                difficulty->unknown_8 = 0.0f;
            }
        } else if (difficulty->accumulator <= 0.0f && difficulty->level > -4) {
            difficulty->level--;
            difficulty->accumulator = 0.5f;
            difficulty->unknown_8 = 0.0f;
        }
    }
    return difficulty->accumulator;
}

extern "C" float AdaptiveDifficultyUpdate(ADAPTIVEDIFFICULTY *difficulty) {
    int up;

    if (difficulty != NULL && ExtrasCheats[25].on && !BonusArea && !GAMEDEMO) {
        if (difficulty->accumulator < 1.0f && difficulty->accumulator > 1.0f - g_unk006439bc) {
            up = 1;
        } else {
            up = 0;
            if (!(difficulty->accumulator > 0.0f) || !(difficulty->accumulator < g_unk006439bc)) {
                return difficulty->accumulator;
            }
        }
        difficulty->unknown_8 += FRAMETIME;
        if (difficulty->unknown_8 >= g_unk006439c0) {
            difficulty->accumulator = 0.5f;
            if (up) {
                difficulty->level++;
            } else {
                difficulty->level--;
            }
            difficulty->unknown_8 = 0.0f;
        }
    }
    return difficulty->accumulator;
}

extern "C" void *GameBufferAlloc(VARIPTR *buffer, VARIPTR *end, int size) {
    void *result;

    result = NULL;
    if (buffer != NULL && end != NULL && buffer->intaddr + size < end->intaddr) {
        result = (void *)((buffer->intaddr + 3) & ~3);
        buffer->intaddr = ((buffer->intaddr + 3) & ~3) + size;
        if (result != NULL) {
            memset(result, 0, size);
        }
    }
    return result;
}

extern "C" int ResetObjectAnim(NUHSPECIAL *special) {
    NUINSTANIM *animation;

    if (NuSpecialExistsFn(special)) {
        animation = NuSpecialGetInstAnim(special);
        if (animation != NULL) {
            animation->playing = 0;
            animation->ltime = 1.0f;
            return 1;
        }
    }
    return 0;
}

extern "C" int qrand(void) {
    qseed = (qseed * 0x24cd + 1) & 0xffff;
    return qseed;
}

extern "C" float GameGetMusicVolume(OPTIONSSAVE *options) {
    float master;
    float music;

    master = options->master_volume * 0.1f;
    music = options->music_volume * 0.1f;
    return master * music;
}

extern "C" float GameSetMusicVolume(OPTIONSSAVE *options) {
    float volume;

    volume = GameGetMusicVolume(options);
    if (!options->music_enabled && WORLD->level_idx == 0xb1) {
        volume = 0.0f;
    }
    SetMusicVolume(volume);
    return volume;
}

extern "C" float GameSetSoundVolume(OPTIONSSAVE *options) {
    float master;
    float sound;
    float volume;

    master = options->master_volume;
    sound = options->sound_volume * 0.1f;
    volume = sound * (master * 0.1f);
    SetCutVolume(master * 0.085f);
    return volume;
}

extern "C" int MakeSaveHash(void) {
    return Game.completion_points;
}

static void ResetSeeds(void) {
    srand(0);
    qseed = 0x3039;
    GAMERAND.idum = 0x1f3ad27f;
    NuRandSeed(0);
    DebrisSetSeed(0);
    NuRandSetSeed(NULL, 0);
    FUN_004ecb60(0);
}

extern "C" void InitGame(void) {
    int i;
    int j;
    int k;
    int level;
    int area;
    int index;
    EPISODE_DATA *episode;
    AREA_DATA *area_data;
    LEVELDATA *level_data;
    HINT *hint;

    if (g_unk0066bed0) {
        NuStrCpy(g_unk037064f0, "BESLES-54221");
        NuStrCpy(g_unk0064c8a8[0], "BESLES-53194");
        g_unk036f60b4 = 0.02f;
    } else {
        NuStrCpy(g_unk037064f0, "BASLUS-21409");
        NuStrCpy(g_unk0064c8a8[0], "BASLUS-21083");
        g_unk036f60b4 = 1.0f / 60.0f;
    }
    g_unk0064c8a8[1][0] = 0;
    g_unk0064c8a8[2][0] = 0;
    g_unk03700470 = -20;
    g_unk037004f8 = 20;
    FRAMETIME = g_unk036f60b4;
    DEFAULTFPS = 1.0f / g_unk036f60b4;
    g_unk0066a3dc = permbuffer_base;
    g_unk0066a3e0 = g_unk0066a3fc;
    saveloadInit(&permbuffer_base, g_unk0066a3fc, sizeof(GAMESAVE), g_unk037064f0, g_unk0064c8a4, g_unk0064c860, 4);
    g_unk0066a3d4 = permbuffer_base;
    SaveSystemInitialiseEx(6, (unsigned int (*)(void))MakeSaveHash, &Game, sizeof(GAMESAVE), 1, Obstacles_OpenAllDoors);
    ResetSeeds();
    MenuInitialise(g_unk0064ca60, 27, 14, FUN_004840d0, 1, 0);
    MenuReset();
    ResetTimer(&GlobalTimer, 0.0f);
    ResetTimer(&g_unk036f6100, 0.0f);
    InitGameCData();

    MasterCollection.extra_count = 0;
    MasterCollection.grid_count = 0;
    while (MasterCollection.extra_count < 128 && MasterCollection.items[MasterCollection.extra_count].id != -1) {
        if (CompletionCharacter(&MasterCollection.items[MasterCollection.extra_count])) {
            COMPLETIONPOINTS++;
        }
        if (MasterCollection.items[MasterCollection.extra_count].kind != 4) {
            MasterCollection.grid_count++;
        }
        MasterCollection.extra_count++;
    }
    for (g_unk037135b8 = 0; g_unk037135b8 < 128 && g_unk00641a88[g_unk037135b8] != -1; g_unk037135b8++) {
    }
    MasterCollection.count = 0;
    while (MasterCollection.items[MasterCollection.count].kind == 1) {
        MasterCollection.count++;
    }
    for (i = 0; i < 240; i++) {
        index = CollectIndex(&MasterCollection, i);
        g_unk037135c0[i].collect_index = index;
        if (index != -1 && MasterCollection.items[index].kind == 4) {
            g_unk037135c0[i].flags_0f7 |= 1;
        }
    }
    g_unk00641bb0.extra_count = 0;
    while (g_unk00641bb0.items[g_unk00641bb0.extra_count].id != -1) {
        g_unk00641bb0.extra_count++;
    }
    g_unk00641bb0.grid_count = 18;
    SetAnimBlendMode(2);
    SetAPIObjPlaySfxByIdFn(PlaySfxById);
    memset(g_unk03713120, 0, 240 * sizeof(g_unk03713120[0]));

    episode = EDataList;
    for (i = 0; i < 3; i++, episode++) {
        episode->unknown_13 = -1;
        episode->unknown_14 = -1;
        for (episode->all_count = 0; episode->all_count < 12; episode->all_count++) {
            if (episode->areas[episode->all_count] == -1) {
                break;
            }
            area = episode->areas[episode->all_count];
            if (!(AData[area].flags & 6)) {
                episode->area_count++;
            }
            if (AData[area].flags & 4) {
                if (AData[area].flags & 1) {
                    episode->unknown_14 = area;
                } else {
                    episode->unknown_13 = area;
                }
            }
        }
        COMPLETIONPOINTS += 3;
        GOLDBRICKPOINTS++;
    }

    g_unk03707740 = 0;
    area_data = AData;
    for (i = 0; i < AREA_COUNT; i++, area_data++) {
        area_data->save = &Game.area_save[i];
        area_data->level_count = 0;
        area_data->unknown_3a = -1;
        if (area_data->levels != NULL) {
            while ((level = area_data->levels[area_data->level_count]) != -1) {
                area_data->level_count++;
                if (LDataList[level].flags & LEVEL_STATUS) {
                    area_data->unknown_3a = level;
                }
            }
        }
        if (area_data->level_count > g_unk03707740) {
            g_unk03707740 = area_data->level_count;
        }
        area_data->episode_index = -1;
        area_data->area_index = -1;
        area_data->cheat_index = -1;
        for (j = 0; area_data->episode_index == -1 && j < 3; j++) {
            for (k = 0; area_data->episode_index == -1 && k < EDataList[j].all_count; k++) {
                if (EDataList[j].areas[k] == i) {
                    area_data->episode_index = j;
                    area_data->area_index = k;
                    if (area_data->episode_index < 3 && area_data->area_index < 6) {
                        area_data->cheat_index = area_data->episode_index * 6 + area_data->area_index + 7;
                    }
                }
            }
        }
        if (area_data->name_id == -1) {
            area_data->name_id = 1;
        }
        area_data->buildup_target[0] = 0;
        area_data->buildup_target[1] = 0;
        area_data->challenge_trial_time = 0;
        if (i == 27) {
            COMPLETIONPOINTS += 3;
        } else if (area_data->flags & 4) {
            area_data->challenge_trial_time = 300;
            COMPLETIONPOINTS++;
            GOLDBRICKPOINTS++;
        } else if (i != 28 && !(area_data->flags & 2)) {
            COMPLETIONPOINTS += 6;
            if (!(area_data->flags & 0x40)) {
                GOLDBRICKPOINTS++;
            }
            if ((AData[i].flags & 0x50) == 0x10) {
                GOLDBRICKPOINTS += 3;
                COMPLETIONPOINTS += 7;
            }
            area_data->buildup_target[0] = 10000;
            area_data->buildup_target[1] = 20000;
        }
        area_data->free_play_characters = NULL;
        area_data->music_index = -1;
    }
    COMPLETIONPOINTS += 20;
    GOLDBRICKPOINTS += 10;
    for (i = 0; i < 10; i++) {
        Mission[i].index = i;
    }

    level_data = LDataList;
    for (i = 0; i < LEVELCOUNT; i++, level_data++) {
        if (level_data->name_id < 0 || level_data->name_id >= 0x621) {
            level_data->name_id = 1;
        }
        level_data->area_index = -1;
        level_data->unknown_031 = -1;
        for (j = 0; level_data->area_index == -1 && j < AREA_COUNT; j++) {
            for (k = 0; level_data->area_index == -1 && k < AData[j].level_count; k++) {
                if (AData[j].levels[k] == i) {
                    level_data->area_index = j;
                    level_data->unknown_031 = k;
                }
            }
        }
        if (level_data->area_index != -1) {
            if (AData[level_data->area_index].episode_index != -1 && level_data->area_index != 27 &&
                !(AData[level_data->area_index].flags & 6) && !(level_data->flags & 0x60)) {
                level_data->flags |= 0x200;
            }
            if (AData[level_data->area_index].flags & 1) {
                level_data->reflection_range = 50;
                level_data->raycast_step = 20;
            }
        }
    }
    CountLanguages();
    dummyFunc();
    Game.options_save.rumble_1 = 1;
    Game.options_save.rumble_2 = 1;
    Game.options_save.dolby_surround = 0;
    Game.options_save.music_volume = 10;
    Game.options_save.sound_volume = 10;
    Game.options_save.screen_x = 0;
    Game.options_save.screen_y = 0;
    Game.options_save.master_volume = 10;
    Game.options_save.music_enabled = 1;
    Game.options_save.option_000a = 0;
    Game.options_save.sound_volume = PCGetConfigValue(6);
    Game.options_save.music_volume = PCGetConfigValue(5);
    Game.options_save.music_enabled = PCGetConfigValue(16);
    Game.options_save.rumble_1 = PCGetConfigValue(17);
    Game.options_save.rumble_2 = PCGetConfigValue(17);
    InitScreenPos();
    GameSetSoundVolume(&Game.options_save);
    GameSetMusicVolume(&Game.options_save);
    if (g_unk0064f714 != 0 && g_unk0064f714 != 13) {
        /* Both kinds of console ask the system in the same way. */
        g_unk0064f714 = g_unk0066bed0 ? NuLanguageGet() : NuLanguageGet();
    }
    InitSurfaceInfo();
    GameAISysInit();
    ResetWorldInfo(&WorldInfo[0], -1);
    ResetWorldInfo(&WorldInfo[1], -1);
    InitTextStrings();
    memset(GameCam, 0, sizeof(GameCam));
    memset(g_unk03700520, 0, sizeof(g_unk03700520));
    COMPLETIONPOINTS += 24;
    SHOPHINTCOUNT = 0;
    for (hint = FindHint(0x276); hint->id >= 0x276 && hint->id <= 0x283 && SHOPHINTCOUNT < 24; hint++) {
        ShopHintIds[SHOPHINTCOUNT++] = hint->id;
        if ((unsigned int)hint->price > 0) {
            COMPLETIONPOINTS++;
        }
    }
    COMPLETIONPOINTS += 8;
    GOLDBRICKPOINTS += 8;
    memset(&Old_Game, 0, sizeof(Old_Game));
    Old_Game.missing = 1;
    AutoLoadGame.header_00 = 1;
    for (i = 7; i < 25; i++) {
        j = 0;
        while (ExtrasCheats[i].area_index == -1 && j < AREA_COUNT) {
            if (AData[j].cheat_index == i) {
                ExtrasCheats[i].area_index = j;
            } else {
                j++;
            }
        }
    }
    Game.extra_purchased_bits |= 0x2000000;
    for (g_unk03713070 = 0; g_unk00643860[g_unk03713070].level != -1; g_unk03713070++) {
    }
}

/* Counts the completion points and the gold bricks of the save again. */
extern "C" void ReCalculateCompletionPoints(void) {
    int i;
    unsigned char flags;

    Game.completion_points = 0;
    Game.gold_bricks = 0;
    for (i = 0; i < MasterCollection.extra_count; i++) {
        if (CompletionCharacter(&MasterCollection.items[i]) && Collected(MasterCollection.items[i].id)) {
            Game.completion_points++;
        }
    }
    for (i = 0; i < 29; i++) {
        if (i == 0x1b) {
            if (Game.area_save[0x1b].complete) {
                Game.completion_points += 3;
            }
        } else {
            flags = AData[i].flags;
            if (flags & 4) {
                if (Game.area_save[i].challenge_time < AData[i].challenge_trial_time) {
                    Game.completion_points++;
                    Game.gold_bricks++;
                }
            } else if (i != 0x1c && !(flags & 2)) {
                if (Game.area_save[i].complete) {
                    Game.completion_points += 6;
                    if (!(flags & 0x40)) {
                        Game.gold_bricks++;
                    }
                }
                if ((flags & 0x50) == 0x10) {
                    if (Game.area_save[i].minikit_complete) {
                        Game.completion_points += 2;
                        Game.gold_bricks++;
                    }
                    if (Game.area_save[i].buildup_done[0]) {
                        Game.completion_points += 2;
                        Game.gold_bricks++;
                    }
                    if (Game.area_save[i].buildup_done[1]) {
                        Game.completion_points += 2;
                        Game.gold_bricks++;
                    }
                    if (Game.area_save[i].red_brick_collected) {
                        Game.completion_points++;
                    }
                }
            }
        }
    }
    for (i = 0; i < 10; i++) {
        if (Game.missions_complete[i]) {
            Game.completion_points += 2;
            Game.gold_bricks++;
        }
    }
    for (i = 0; i < 3; i++) {
        if (Game.episode_save[i].superstory_complete) {
            Game.completion_points += 3;
            Game.gold_bricks++;
        }
    }
    for (i = 0; i < 25; i++) {
        if ((Game.extra_purchased_bits & (1 << i)) && i != 0) {
            Game.completion_points++;
        }
    }
    for (i = 0; i < 64; i++) {
        if (Game.hint_purchased_bits[(unsigned int)i >> 5] & ((u64)1 << (i & 0x1f))) {
            Game.completion_points++;
        }
    }
    for (i = 0; i < 8; i++) {
        if (Game.gold_brick_purchased_bits[0] & ((u64)1 << i)) {
            Game.completion_points++;
            Game.gold_bricks++;
        }
    }
}

extern "C" void SetBonusWinner(int winner) {
    BonusWinner = winner;
    GameCam_Blend(GameCam, 1.5f, 0, 1);
}

/* Switches the extras off: all of them, or only the ones that multiply the score. */
extern "C" void TurnCheatsOff(int score_only) {
    int i;

    for (i = 0; i < 26; i++) {
        if (!score_only || i == 12 || i == 15 || i == 18 || i == 21 || i == 24) {
            ExtrasCheats[i].on = 0;
        }
    }
}

extern "C" void InitGameMode(void) {
    int i;
    float speed;
    GAMEOBJECT *object;

    if (WORLD->current_level->flags & 2) {
        ((void (*)(int, int, int))MenuReset)(-1, -1, -1);
    }
    for (i = 0; i < 8; i++) {
        if (Player[i] != NULL && !(Player[i]->flags_ef0 & 0x200000)) {
            ResetPlayer(Player[i], 1, NULL, 1);
        }
    }
    speed = GetVehicleAreaRememberSpeed();
    if (speed > g_unk03706228) {
        g_unk03706228 = speed;
    }
    SetPlayer();
    if (WORLD->area != NULL) {
        drawn_minipieces = Game.area_save[WORLD->area_index].minikit_count;
    } else {
        drawn_minipieces = 0;
    }
    new_level = -1;
    new_mode = -1;
    for (i = 0; i < 2; i++) {
        if (Player[i] != NULL && Player[i]->player.coin_packet != NULL) {
            Player[i]->player.coin_packet->i_obj = pickuptable[GetRandomCoinType()].i_obj;
        }
    }
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if (object->flags_1fc_word & 1 && object->flags_1fc_word & 0x1000) {
            object->flags_ef0 |= 0x10;
        }
    }
    ResetGameFog();
    ConfigureComplexShadow(0);
}

extern "C" void NewGameMode(int mode) {
    new_mode = mode;
    g_unk0064bb70 = mode == -1;
}

/* The splines that InitSplineTable finds, in the order of its table. */
#define WORLD_SPLINES(world) ((NUGSPLINE **)&(world)->player_starts)

extern "C" void InitSplineTable(WORLDINFO *world) {
    char name[0x40];
    NUGSCN *scene;
    int i;
    for (i = 0; i < SPLINE_COUNT; i++) {
        SPLINETABLE *entry = &SplineTable[i];
        if (entry->area != -1 && world->area_index != entry->area) {
            continue;
        }
        if (SplineTable[i].level != -1 && world->level_idx != SplineTable[i].level) {
            continue;
        }
        scene = *(SplineTable[i].scene != NULL ? SplineTable[i].scene : &world->current_gscn);
        if (scene != NULL) {
            WORLD_SPLINES(world)[i] = NuSplineFind(scene, SplineTable[i].name);
            if (WORLD_SPLINES(world)[i] != NULL) {
                if (SplineTable[i].minimum > 0 && WORLD_SPLINES(world)[i]->len < SplineTable[i].minimum) {
                    WORLD_SPLINES(world)[i] = NULL;
                } else if (SplineTable[i].maximum > 0 && SplineTable[i].maximum >= SplineTable[i].minimum &&
                           WORLD_SPLINES(world)[i]->len > SplineTable[i].maximum) {
                    WORLD_SPLINES(world)[i] = NULL;
                }
            }
        }
        name[0] = 0;
        if (MissionMode) {
            NuStrCpy(name, "bounty_start");
        }
        if (world->level_idx == 0xb0 && RenderHubFromCutscenePlayer) {
            NuStrCpy(name, "shop_start");
        }
        if (name[0]) {
            NUGSPLINE *start = NuSplineFind(scene, name);
            if (start != NULL && start->len >= 2) {
                WORLD_SPLINES(world)[0] = start;
                WORLD_SPLINES(world)[1] = NULL;
            }
        }
    }
}

extern "C" void InitObjectTable(WORLDINFO *world) {
    NUGSCN *scene;
    int found;
    int i;
    int j;

    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    world->level_objects = (LEVEL_OBJECT_RUNTIME *)world->giz_buffer.intaddr;
    world->giz_buffer.intaddr += OBJECT_COUNT * sizeof(LEVEL_OBJECT_RUNTIME);
    memset(world->level_objects, 0, OBJECT_COUNT * sizeof(LEVEL_OBJECT_RUNTIME));
    for (i = 0; i < OBJECT_COUNT; i++) {
        found = 0;
        scene = NULL;
        switch (ObjectTable[i].scene) {
            case 2:
                for (j = 0; !found && j < 240; j++) {
                    if (g_unk03713120[j] != NULL &&
                        NuSpecialFind(g_unk03713120[j], &world->level_objects[i].special, ObjectTable[i].name, 1)) {
                        found = 1;
                    }
                }
                if (!found) {
                    scene = g_unk0066a3d0 != NULL ? g_unk0066a3d0 : world->icons_scene;
                }
                break;
            case 3:
                scene = vehicle_scene != NULL ? vehicle_scene : world->current_gscn;
                break;
            case 1:
                scene = world->current_gscn;
                break;
            case 4:
                scene = g_unk0066a3c0;
                break;
            default:
                scene = g_unk0066a3c4;
                break;
        }
        if (!found) {
            if (scene == NULL) {
                continue;
            }
            NuSpecialFind(scene, &world->level_objects[i].special, ObjectTable[i].name, 1);
        }
        world->level_objects[i].active = NuSpecialExistsFn(&world->level_objects[i].special);
        if (world->level_objects[i].active) {
            NuSpecialSetVisibility(&world->level_objects[i].special, i == 4);
        }
    }
}

extern "C" void FindLevObjPlatIDs(WORLDINFO *world) {
    int i;

    for (i = 0; i < OBJECT_COUNT; i++) {
        world->level_objects[i].platform_id = -1;
        if (world->terrain != NULL && NuSpecialExistsFn(&world->level_objects[i].special) && ObjectTable[i].scene == 1) {
            world->level_objects[i].platform_id = FindPlatInst(NuSpecialGetInstanceix(&world->level_objects[i].special));
        }
    }
}

/* The number of the object that is seen in a mirror in place of another. */
extern "C" int GetRefObj(int object) {
    if (object != -1 && object >= 0x17 && object < 0x38) {
        object += 0x21;
    }
    return object;
}

extern "C" int Draw3DObject(int object, NUVEC *position, u16 x_rotation, u16 y_rotation, u16 z_rotation, float x_scale, float y_scale,
                            float z_scale, int order) {
    NUVEC scale;
    NUMTX matrix;

    if (object == -1) {
        return 1;
    }
    if (WORLD->level_objects[object].active && (x_scale != 0.0f || y_scale != 0.0f || z_scale != 0.0f)) {
        scale.x = x_scale;
        scale.y = y_scale;
        scale.z = z_scale;
        NuMtxSetScale(&matrix, &scale);
        RotateGameMatrix(&matrix, order, x_rotation, y_rotation, z_rotation);
        NuMtxTranslate(&matrix, position);
        return NuSpecialDrawAt(&WORLD->level_objects[object].special, &matrix);
    }
    return 0;
}

extern "C" int Draw3DObjectMtx(int object, NUMTX *matrix) {
    if (object == -1) {
        return 1;
    }
    if (WORLD->level_objects[object].active) {
        return NuSpecialDrawAt(&WORLD->level_objects[object].special, matrix);
    }
    return 0;
}

/* The sky, which stays around the camera. */
extern "C" void DrawParallax(void) {
    NUVEC scale;
    NUMTX matrix;

    scale.x = scale.y = scale.z = pNuCam->farclip * 0.05f;
    NuMtxSetScale(&matrix, &scale);
    matrix._30 = g_unk0063c07c->render_mtx._30;
    matrix._31 = g_unk0063c07c->render_mtx._31;
    matrix._32 = g_unk0063c07c->render_mtx._32;
    if (WORLD->level_objects[0].active) {
        NuSpecialDrawAt(&WORLD->level_objects[0].special, &matrix);
    }
}

/* A direction to throw a part in: around the normal when there is one, else anywhere up. */
extern "C" void MakePartVector(NUVEC *result, NUVEC *normal, float scale) {
    float random;
    int spread;
    int range;
    int x;
    int z;

    if (normal != NULL) {
        FindAnglesZX(normal, NULL, NULL);
        *result = v010;
        spread = PartSpread;
        range = spread * 2 + 1;
        x = qrand() / (0xffff / ANGLE_FROM_DEGREES(range) + 1) - ANGLE_FROM_DEGREES(spread);
        z = qrand() / (0xffff / ANGLE_FROM_DEGREES(range) + 1) - ANGLE_FROM_DEGREES(spread);
        NuVecRotateZ(result, result, (u16)(temp_xrot + x));
        NuVecRotateX(result, result, (u16)(temp_zrot + z));
        NuVecScale(result, result, scale);
    } else {
        random = qrand() / 65535.0f;
        result->x = random * 2.0f - 1.0f;
        if (AreaPickupGravity == 0.0f) {
            result->y = 0.0f;
        } else {
            result->y = qrand() * (1.0f / 65535.0f) + 1.0f;
        }
        random = qrand() / 65535.0f;
        result->z = random * 2.0f - 1.0f;
        if (WORLD->level_idx != 0x8c || !disable_narrow_socks) {
            NuVecScale(result, result, g_unk037007d0);
        }
    }
}

/* A part that hits a character who fends it off flies back at its owner, or away. */
extern "C" void DeflectPart(PART *part, GAMEOBJECT *object, float speed, float gravity, int deflect, int debris) {
    NUMTX matrix;
    ADDPART params;
    NUVEC momentum;
    PART *added;
    GAMEOBJECT *owner;
    unsigned int flags;
    NUHSPECIAL *special;
    int part_object;
    float radius;
    float random;

    matrix = part->mtx;
    owner = (GAMEOBJECT *)part->owner;
    flags = part->flags;
    part_object = part->i_obj;
    special = part->ptr_hspecial;
    radius = part->collide_radius;
    KillPart(part, 0);
    if (deflect && owner != NULL) {
        if (object->player_controlled && owner->player_index == -1) {
            MakeThrowVector(&momentum, (NUVEC *)&matrix._30, &owner->collision_position, &owner->velocity, speed, gravity);
        } else {
            momentum.x = momentum.y = 0.0f;
            momentum.z = 2.0f;
            random = qrand() / 65535.0f;
            NuVecRotateX(&momentum, &momentum, (int)(random * -5461.0f));
            random = qrand() / 65535.0f;
            NuVecRotateY(&momentum, &momentum, (int)((random * 10922.0f) + (object->movement_facing_angle - 0x1555)));
        }
        params = Default_ADDPART;
        params.mtx = &matrix;
        params.mom = &momentum;
        params.radius = radius;
        params.gravity = gravity;
        params.i_obj = part_object;
        params.hspecial = special;
        params.flags = flags;
        params.owner = object;
        params.owner_flags = ObjHitObj_Flags(object);
        params.CollideFn = (PartFn_Collide *)PartCollide_3D;
        params.frametime = FRAMETIME;
        added = AddPart(&params);
        if (part->DeflectFn != NULL && added != NULL) {
            part->DeflectFn(added);
        }
    }
    if (object != NULL) {
        if (object->player.character_context == 0x19) {
            NewBlockAction(object);
        }
        NewRumble(object->player.pad->bound_pad, 0.75f);
        GameCam_Judder(GameCam, -0.2f, 0, NULL);
        if (debris != -1) {
            LightSabreDebris(object);
        }
    }
}

/* A part against every character: it hits them, or they pick it up. */
static void PartCollidePC(PART *part, int three_dimensional) {
    PICKUP pickup;
    NUVEC direction;
    NUVEC minimum;
    NUVEC maximum;
    GAMEOBJECT *object;
    float speed;
    int slot;
    u16 angle;
    int i;

    minimum.x = part->mtx._30 - part->collide_radius;
    maximum.x = part->collide_radius + part->mtx._30;
    minimum.y = part->mtx._31 - part->collide_radius;
    maximum.y = part->collide_radius + part->mtx._31;
    minimum.z = part->mtx._32 - part->collide_radius;
    maximum.z = part->collide_radius + part->mtx._32;
    slot = (unsigned int)((char *)part - (char *)Part) / sizeof(PART);
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if (!(object->flags_1fc_word & 1) || !(object->flags_1fc_word & 0x1000) || object->dead || (object->player.flags_e20 & 0x40)) {
            continue;
        }
        if (part->id == 0 && !(object->character_data->game_character->flags & 0x40)) {
            continue;
        }
        if (object->player.character_context == 0x3d || object->player.character_context == 0x3b ||
            object->player.character_context == 0x3e) {
            continue;
        }
        if ((part->flags & 0x4000) && part->ignoreId == object->id) {
            continue;
        }
        if (!(part->flags & 0x8000) && part->owner == object) {
            continue;
        }
        if ((part->flags & 4) && !object->player_controlled) {
            continue;
        }
        if (minimum.x > object->collision_max.x || maximum.x < object->collision_min.x || minimum.z > object->collision_max.z ||
            maximum.z < object->collision_min.z) {
            continue;
        }
        if (three_dimensional) {
            if ((object->character_data->model_flags & 0x2000) && (part->flags & 0x40)) {
                goto collect;
            }
            if (minimum.y > object->collision_max.y || maximum.y < object->collision_min.y) {
                continue;
            }
        }
        if (!(part->flags & 0x40)) {
            if (object->character_data->game_character->flags & 0x8000) {
                continue;
            }
            if (!SphereSphereOverlapScaleY((NUVEC *)&part->mtx._30, part->collide_radius, part->collide_radius, &object->collision_position,
                                           object->collision_radius, object->bounds_half_height)) {
                continue;
            }
            if (!part->stopped || (part->flags & 0x1000008) != 0x1000008) {
                KillPart(part, 1);
            }
            if ((part->flags & 8) && (!(part->flags & 0x1000000) || !part->stopped) &&
                (object->player_controlled || !(part->flags & 0x800000))) {
                if (object->player.character_context == 0xc || object->player.character_context == 0x19) {
                    DeflectPart(part, object, GameDeflectPartSpeed, GameDeflectPartGravity, 0,
                                object->player.blade_index != -1 ? BladeTab[object->player.blade_index].force_colour : -1);
                } else {
                    GameCam_Judder(GameCam, 0.2f, 0, NULL);
                    ReleaseForce(object, 0);
                    ReleaseBuildIt(object, 0);
                    ReleasePush(object);
                    if (object->player.shield_scale == 1.0f) {
                        ObjHitShield((GAMEOBJECT *)part->owner, object, object->player.shield_hitpoints);
                    } else if (CannotKill(object)) {
                        NewRumble(((GAMEOBJECT *)part->owner)->player.pad->bound_pad, 0.5f);
                        NewRumble(object->player.pad->bound_pad, 0.5f);
                    } else if (ObjHitObj((part->flags & 0x10000) ? NULL : (GAMEOBJECT *)part->owner, object, part->damage,
                                         part->owner_flags) == 2) {
                        if (part->owner != NULL) {
                            KillRumble((GAMEOBJECT *)part->owner);
                        }
                    } else if (part->owner != NULL) {
                        NewRumble(((GAMEOBJECT *)part->owner)->player.pad->bound_pad, 0.5f);
                    }
                }
            }
            if (object->dead || (object->flags_1fc & 2)) {
                continue;
            }
            if (!part->active) {
                speed = object->character_data->game_character->run_speed;
                if (object->scaled_radius > 1.0f) {
                    speed /= object->scaled_radius;
                }
                NuVecNorm(&direction, &part->mom);
                object->velocity.x += direction.x * speed;
                object->velocity.z += direction.z * speed;
            }
            if ((part->flags & 0x2000000) && (!(part->flags & 0x4000000) || part->stopped)) {
                angle = NuAtan2D(object->position.x - part->mtx._30, object->position.z - part->mtx._32);
                object->movement_direction_x = NU_SIN_LUT(angle) * object->character_data->game_character->run_speed;
                object->movement_direction_z = NU_COS_LUT(angle) * object->character_data->game_character->run_speed;
            }
        } else {
        collect:
            if (!part->stopped) {
                if (part->i_obj != 0x1ed || !(part->life >= 0.5f) ||
                    !VehicleArea && (object->current_hp <= 0 || object->current_hp >= object->max_hitpoints)) {
                    if (part->i_obj == 0x1ed || !(part->life >= slot % 11 * 0.05f + 0.75f)) {
                        continue;
                    }
                }
            }
            if (part->i_obj == 0x1ed) {
                PickupHitPoint(object, (NUVEC *)&part->mtx._30);
                KillPart(part, 2);
            } else if (part->id == 3) {
                if (!(object->character_data->model_flags & 0x2000)) {
                    continue;
                }
                if (object->player.torpedo != NULL && object->player.torpedo->count < getMaxTorpedos(object)) {
                    object->player.torpedo->pickup_positions[object->player.torpedo->count] = *(NUVEC *)&part->mtx._30;
                    object->player.torpedo->pickup_yaw[object->player.torpedo->count] = part->rotate_x;
                    object->player.torpedo->pickup_pitch[object->player.torpedo->count] = part->rotate_y;
                    object->player.torpedo->count++;
                    object->player.torpedo->pickup_timer = 0.0f;
                    KillPart(part, 2);
                }
            } else if (part->id == 4) {
                if (!(object->character_data->game_character->flags & 0x8000)) {
                    ObjHitObj(NULL, object, 1, 0);
                    KillPart(part, 2);
                    AddVariableShotDebrisEffect(WORLD->game_debris_sys->entries[69].effect, &object->position, 30, 0, 0);
                }
            } else {
                SetCoinType(part->i_obj, &pickup);
                pickup.position = *(NUVEC *)&part->mtx._30;
                AddPickupEffects(&pickup, object, pickuptable[pickup.type].score);
                KillPart(part, 2);
            }
        }
    }
    if (part->id != 0 && part->active && (part->player_id == 0 || part->player_id == 1) && Player[part->player_id]->player_controlled) {
        g_unk006620c4 = part;
        if (HitForce(Player[part->player_id], (NUVEC *)&part->mtx._30, 1, part->collide_radius, &part->min, &part->max, NULL, 1, NULL)) {
            NewRumble(Player[part->player_id]->player.pad->bound_pad, 0.6f);
            PlaySfx((char *)"BlastHit", (NUVEC *)&part->mtx._30);
            KillPart(part, 1);
        }
    }
}

extern "C" void PartCollide_3D(PART *part) {
    PartCollidePC(part, 1);
}

/* A part that a character held with the force is gone. */
extern "C" void Game_KillPart(PART *part, int reason) {
    GAMEOBJECT *object;
    int i;

    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if (object->flags_1fc & 1 && object->player.force_part == part) {
            ReleaseForce(object, 0);
        }
    }
    if (reason == 1 && part->id != -1) {
        if (part->id & 1 && Player[0] != NULL) {
            NewBuzz(Player[0]->player.pad->bound_pad, 0.2f);
            NewRumble(Player[0]->player.pad->bound_pad, 0.8f);
        }
        if (part->id & 2 && Player[1] != NULL) {
            NewBuzz(Player[1]->player.pad->bound_pad, 0.2f);
            NewRumble(Player[1]->player.pad->bound_pad, 0.8f);
        }
    }
}

extern "C" void FUN_004398e0(PART *part, int reason) {
    if (WORLD->level_idx == 0x71) {
        AddGameDebris(WORLD->game_debris_sys, 0x72, (NUVEC *)&part->mtx._30);
        AddPartDebris(WORLD->part_debris_sys, 8, (NUVEC *)&part->mtx._30);
    }
    NewRumbleAllPlayers(0.7f, 0.0f, 0);
    GameCam_Judder(GameCam, qrand() < 0x8000 ? 0.4f : -0.4f, 2, NULL);
    GameCam_NewShake(GameCam, 0.6f, 0.6f, 1.0f);
    PlaySfx((char *)"Explode1", (NUVEC *)&part->mtx._30);
}

/* The part that comes at a place, or with a range the nearest one inside it. */
extern "C" PART *FindIncomingPart(void *owner, NUVEC *position, float radius, unsigned int flags, float range) {
    PART *part;
    float speed;
    PART *nearest;
    NUVEC direction;
    float reach;
    float distance;
    float radius_squared;
    int i;

    part = Part;
    radius_squared = radius * radius;
    nearest = NULL;
    if (range > 0.0f) {
        radius = range;
    } else {
        radius = 100.0f;
    }
    for (i = 0; i < MAXPARTS; i++, part++) {
        if (!part->active || part->owner == owner || (part->flags & flags) != flags) {
            continue;
        }
        if (range > 0.0f) {
            distance = NuVecDistSqr((NUVEC *)&part->mtx._30, position, NULL);
            if (distance < radius) {
                radius = distance;
                nearest = part;
            }
        } else {
            speed = NuVecMag(&part->mom);
            NuVecScale(&direction, &part->mom, 1.0f / speed);
            reach = speed * 0.5f;
            distance = NuVecDistSqr((NUVEC *)&part->mtx._30, position, NULL);
            if (distance < reach * reach && LineIntersectSphere((NUVEC *)&part->mtx._30, &direction, position, radius_squared, NULL)) {
                nearest = part;
                radius = distance;
            }
        }
    }
    return nearest;
}

extern "C" void InitTexAnimScripts(void) {
    char path[0x40];
    char **script;

    for (script = TexAnimScripts; *script != NULL; script++) {
        g_unk0066a3dc.intaddr = (g_unk0066a3dc.intaddr + 3) & ~3;
        NuStrCpy(path, "ats\\");
        NuStrCat(path, *script);
        NuStrCat(path, ".ats");
        NuTexAnimProgParseFile(path, &g_unk0066a3dc, g_unk0066a3e0, (int)DEFAULTFPS);
    }
    g_unk0066a3dc.intaddr = (g_unk0066a3dc.intaddr + 15) & ~15;
}

extern "C" void SetTexAnimSignals(void) {
    NuTexAnimSetSignals(texanimbits);
}

extern "C" void CreateUsefulMaterials(void) {
    g_unk037106f4 = NuMtlCreate(1);
    g_unk037106f4->attrib.zmode = 3;
    g_unk037106f4->attrib.filter = 1;
    g_unk037106f4->attrib.lighting = 2;
    g_unk037106f4->attrib.utc = 1;
    g_unk037106f4->attrib.vtc = 1;
    g_unk037106f4->attrib.colour = 1;
    g_unk037106f4->attrib.alpha = 3;
    NuMtlUpdate(g_unk037106f4);
    FadeMtl2 = NuMtlCreate(1);
    FadeMtl2->attrib.zmode = 3;
    FadeMtl2->attrib.filter = 1;
    FadeMtl2->attrib.lighting = 2;
    FadeMtl2->attrib.utc = 1;
    FadeMtl2->attrib.vtc = 1;
    FadeMtl2->attrib.colour = 1;
    FadeMtl2->attrib.alpha = 1;
    NuMtlUpdate(FadeMtl2);
    SolidMtl = NuMtlCreate(1);
    SolidMtl->attrib.zmode = 0;
    SolidMtl->attrib.alpha = 0;
    SolidMtl->attrib.colour = 1;
    NuMtlUpdate(SolidMtl);
    g_unk037106f0 = NuMtlCreate(1);
    g_unk037106f0->attrib.zmode = 0;
    g_unk037106f0->attrib.alpha = 0;
    g_unk037106f0->attrib.colour = 1;
    NuMtlUpdate(g_unk037106f0);
}

/* Where the animation of an object has it at a frame. */
void EvalAnim(NUHSPECIAL *special, NUINSTANIM *animation, float frame, NUMTX *matrix) {
    if (animation != NULL && matrix != NULL && special->scene->instanimdata[animation->anim_ix] != NULL) {
        NuAnimData2CalcMatrix(special->scene->instanimdata[animation->anim_ix], 0, frame, matrix);
    }
}

/* Puts an object where its animation has it at a frame. */
void EvalAnim2(NUHSPECIAL *special, float frame) {
    NUINSTANIM *animation;
    NUANIMDATA *data;
    NUGSCN *scene;
    NUMTX *matrix;

    animation = NuSpecialGetInstAnim(special);
    if (animation != NULL) {
        scene = special->scene;
        data = scene->instanimdata[animation->anim_ix];
        if (data != NULL) {
            matrix = NuSpecialGetMtx(special);
            NuAnimData2CalcMatrix(data, 0, frame, &animation->mtx);
            animation->prev_eval_time = frame;
            scene->prev_eval_mtx[animation - scene->instanimblock] = animation->mtx;
            animation->mtx._30 += matrix->_30;
            animation->mtx._31 += matrix->_31;
            animation->mtx._32 += matrix->_32;
            NuSpecialUpdate(special);
        }
    }
}

/* A number from 0 to count - 1. */
#define QRAND_RANGE(count) (qrand() / (0xffff / (count) + 1))
#define QRAND_FLOAT ((float)qrand())
#define QRAND_SCALED(scale) (QRAND_FLOAT * ((scale) / 65535.0f))

/* The places in the formation: a crowd, four ranks, or all over the place. */
void GenerateTrooperTeamShape(MINITROOPERTEAM *team, int initialize_rotation) {
    NUVEC width;
    NUVEC depth;
    NUVEC position;
    NUVEC row_position;
    MINISNOWTROOPER *trooper;
    int row;
    int i;

    switch (team->formation_shape) {
        case 0:
            width.x = team->formation_width;
            width.z = 0.0f;
            NuVecRotateY(&width, &width, team->facing_angle);
            depth.x = 0.0f;
            depth.z = team->formation_depth;
            NuVecRotateY(&depth, &depth, team->facing_angle);
            trooper = team->troopers;
            for (i = 0; i < MINITROOPERS; i++, trooper++) {
                trooper->formation_x = (width.x * (QRAND_SCALED(2.0f) - 1.0f)) + (depth.x * (QRAND_SCALED(2.0f) - 1.0f));
                trooper->formation_z = (width.z * (QRAND_SCALED(2.0f) - 1.0f)) + (depth.z * (QRAND_SCALED(2.0f) - 1.0f));
            }
            break;
        case 1:
            width.x = team->formation_width * 0.125f;
            width.z = 0.0f;
            depth.x = 0.0f;
            depth.z = team->formation_depth * 0.25f;
            position.x = -(width.x * 4.0f);
            position.z = -(depth.z * 2.0f);
            NuVecRotateY(&width, &width, team->facing_angle + 0x8000);
            NuVecRotateY(&depth, &depth, team->facing_angle + 0x8000);
            NuVecRotateY(&position, &position, team->facing_angle + 0x8000);
            trooper = team->troopers;
            for (i = 0; i < 4; i++) {
                row_position = position;
                for (row = 0; row < 8; row++, trooper++) {
                    trooper->formation_x = row_position.x;
                    trooper->formation_z = row_position.z;
                    row_position.x += width.x;
                    row_position.z += width.z;
                    if (initialize_rotation) {
                        trooper->rotation = team->facing_angle;
                        trooper->target_rotation = team->facing_angle;
                    } else {
                        trooper->target_rotation = team->facing_angle;
                    }
                }
                position.x += depth.x;
                position.z += depth.z;
            }
            break;
        default:
            trooper = team->troopers;
            for (i = 0; i < MINITROOPERS; i++, trooper++) {
                width.x = 0.0f;
                width.z = QRAND_SCALED(1.0f) * team->formation_width;
                NuVecRotateY(&width, &width, qrand());
                trooper->formation_x = width.x;
                trooper->formation_z = width.z;
            }
            break;
    }
}

extern "C" void InitMiniSnowTroopers(WORLDINFO *world) {
    NUVEC shadow_position = v000;
    char name[16];
    NUHSPECIAL special;
    MINITROOPERTEAM *team;
    NUVEC delta;
    int i;
    int k;

    if (world != NULL) {
        if (Level == 0x48) {
            for (i = 0; i < 5; i++) {
                sprintf(name, "spawn%d", i + 1);
                NuSpecialFind(world->current_gscn, &special, name, 1);
                if (NuSpecialExistsFn(&special)) {
                    NuSpecialSetVisibility(&special, 0);
                }
            }
        }
        switch (Level) {
            case 0x44:
            case 0x46:
                trooperteamcount = 2;
                break;
            case 0x48:
                trooperteamcount = 10;
                break;
            default:
                trooperteamcount = 0;
                break;
        }
        if (world->mini_trooper_teams == NULL) {
            world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
            world->mini_trooper_teams = (MINITROOPERTEAM *)world->giz_buffer.voidptr;
            world->giz_buffer.intaddr = (world->giz_buffer.intaddr + trooperteamcount * sizeof(MINITROOPERTEAM) + 3) & ~3;
        }
        if (world->mini_trooper_packets == NULL) {
            world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
            for (i = 0; i < trooperteamcount; i++) {
                world->mini_trooper_packets = world->giz_buffer.voidptr;
                world->mini_trooper_teams[i].troopers = (MINISNOWTROOPER *)world->giz_buffer.voidptr;
                world->giz_buffer.intaddr += MINITROOPERS * sizeof(MINISNOWTROOPER);
            }
            world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
        }
        if (world->mini_trooper_matrices == NULL) {
            world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 63) & ~63;
            world->mini_trooper_matrices = (NUMTX *)world->giz_buffer.voidptr;
            world->giz_buffer.intaddr = (world->giz_buffer.intaddr + trooperteamcount * MINITROOPERS * 3 * sizeof(NUMTX) + 63) & ~63;
        }
        for (k = 0; k < trooperteamcount; k++) {
            team = &world->mini_trooper_teams[k];
            team->waypoint_count = 0;
        }
        for (int j = 0; j < trooperteamcount; j++) {
            team = &world->mini_trooper_teams[j];
            switch (Level) {
                case 0x44:
                case 0x46:
                    switch (j) {
                        case 0:
                            team->team_side = 0;
                            team->bolt_type = GetBoltTypeIDByName("trooper_red", world);
                            break;
                        case 1:
                            team->team_side = 1;
                            team->bolt_type = GetBoltTypeIDByName("trooper_green", world);
                            break;
                    }
                    break;
                case 0x48:
                    switch (j) {
                        case 0:
                        case 1:
                        case 2:
                        case 3:
                        case 4:
                            team->team_side = 0;
                            team->bolt_type = GetBoltTypeIDByName("trooper_red", world);
                            break;
                        case 5:
                        case 6:
                        case 7:
                        case 8:
                        case 9:
                            team->team_side = 1;
                            team->bolt_type = GetBoltTypeIDByName("trooper_green", world);
                            break;
                    }
                    break;
            }
            team->debris_timer = QRAND_SCALED(10.0f);
            team->debris_timer += 4.0f;
            sprintf(name, "group%d", j + 1);
            team->path = NuSplineFind(world->current_gscn, name);
            if (team->path != NULL) {
                team->state_flags |= 4;
                team->waypoint_count = team->path->len;
                team->route_index = j % 5;
                team->origin_x = ((NUVEC *)team->path->pts)[0].x;
                team->origin_z = ((NUVEC *)team->path->pts)[0].z;
                team->route_point = &((NUVEC *)team->path->pts)[0];
                team->formation_width = 7.0f;
                team->formation_depth = 3.5f;
                team->state_flags |= 1;
                team->trooper_count = MINITROOPERS;
                team->facing_angle = qrand();
                team->formation_shape = QRAND_RANGE(3);
                GenerateTrooperTeamShape(team, 1);
                switch (team->formation_shape) {
                    case 0:
                    case 2:
                        team->formation_mode = 3;
                        break;
                    case 1:
                        team->formation_mode = 0;
                        team->state_timer = QRAND_SCALED(10.0f);
                        break;
                }
                team->formation_mode = 3;
                for (i = 0; i < MINITROOPERS; i++) {
                    team->troopers[i].slot = QRAND_RANGE(3) + 1;
                    team->troopers[i].step_frame = 0;
                    team->troopers[i].speed_divisor = 6;
                    if (team->formation_shape != 1) {
                        team->troopers[i].timer = i * (1.0f / MINITROOPERS);
                        team->troopers[i].rotation = team->facing_angle;
                    } else {
                        team->troopers[i].timer = 0.0f;
                    }
                    team->troopers[i].shot_position.x = team->troopers[i].formation_x + team->route_point->x;
                    shadow_position.x = team->troopers[i].shot_position.x;
                    team->troopers[i].shot_position.z = team->troopers[i].formation_z + team->route_point->z;
                    shadow_position.z = team->troopers[i].shot_position.z;
                    shadow_position.y = 10.0f;
                    shadow_position.y = GameShadow(NULL, &shadow_position, 5.0f, -1);
                    team->troopers[i].shot_position.y = shadow_position.y;
                }
                MINISNOWTROOPER *trooper = team->troopers;
                for (k = 0; k < MINITROOPERS; k++, trooper++) {
                    trooper->formation_index = k;
                    NUVEC *offset = &delta;
                    offset->x = trooper->shot_position.x - (team->troopers[trooper->formation_index].formation_x + team->route_point->x);
                    offset->z = trooper->shot_position.z - (team->troopers[trooper->formation_index].formation_z + team->route_point->z);
                    team->troopers->target_rotation = NuAtan2D(delta.x, delta.z);
                }
            } else {
                team->state_flags &= ~4;
            }
        }
    }
    teamswitchtimer = 120.0f;
}

/* The nearest squad of the other side in view, and how far it is, squared. */
extern "C" MINITROOPERTEAM *NearestTeam(WORLDINFO *world, MINITROOPERTEAM *team, int team_index, float *distance) {
    MINITROOPERTEAM *result;
    MINITROOPERTEAM *candidate;
    NUVEC delta;
    float nearest;
    float squared;
    int i;

    nearest = 1.0e9f;
    result = NULL;
    *distance = 0.0f;
    for (i = 0; i < trooperteamcount; i++) {
        if (i != team_index) {
            candidate = &world->mini_trooper_teams[i];
            if ((candidate->state_flags & 1) && (team->team_side != 0 || candidate->team_side != 0) &&
                (team->team_side != 1 || candidate->team_side == 0)) {
                delta.x = candidate->position.x - team->position.x;
                delta.z = candidate->position.z - team->position.z;
                squared = delta.x * delta.x + delta.z * delta.z;
                if (squared < nearest) {
                    nearest = squared;
                    result = candidate;
                    team->target_index = i;
                }
            }
        }
    }
    *distance = nearest;
    return result;
}

/* A soldier stops when he is at his place. */
extern "C" int TrooperTurnCode(MINITROOPERTEAM *team, MINISNOWTROOPER *trooper) {
    NUVEC delta;

    delta.x = trooper->shot_position.x - (team->troopers[trooper->formation_index].formation_x + team->origin_x);
    delta.z = trooper->shot_position.z - (team->troopers[trooper->formation_index].formation_z + team->origin_z);
    if (delta.x * delta.x + delta.z * delta.z <= 0.2f * 0.2f) {
        trooper->stopped = 1;
        return 1;
    }
    return 0;
}

extern "C" void TrooperMoveCode(MINISNOWTROOPER *trooper) {
    NUVEC movement;

    if (!trooper->stopped) {
        movement = v001;
        movement.z = (FRAMETIME * movement.z) * trooperspeedtab[trooper->slot];
        NuVecRotateY(&movement, &movement, trooper->rotation);
        trooper->shot_position.x += movement.x;
        trooper->shot_position.z += movement.z;
    }
}

extern "C" void TrooperAnimateCode(MINISNOWTROOPER *trooper) {
    if (trooper->timer >= 1.0f / trooper->speed_divisor) {
        trooper->step_frame++;
        if (trooper->step_frame > 3) {
            trooper->step_frame = 0;
        }
        trooper->timer = 0.0f;
    }
    trooper->timer += FRAMETIME;
}

/* The squad has done what it was at: the next thing to do, and where. */
extern "C" void TrooperTeamSetStateCode(MINITROOPERTEAM *team) {
    MINISNOWTROOPER *trooper;
    NUVEC delta;
    int i;

    team->route_index = team->waypoint_index;
    team->waypoint_index = QRAND_RANGE(team->waypoint_count);
    team->route_point = &((NUVEC *)team->path->pts)[team->route_index];
    team->formation_mode = QRAND_RANGE(4);
    team->state_timer = QRAND_SCALED(4.0f) + 1.0f;
    delta.x = ((NUVEC *)team->path->pts)[team->waypoint_index].x - ((NUVEC *)team->path->pts)[team->route_index].x;
    delta.z = ((NUVEC *)team->path->pts)[team->waypoint_index].z - ((NUVEC *)team->path->pts)[team->route_index].z;
    team->facing_angle = NuAtan2D(delta.x, delta.z);
    if (team->formation_mode == 1) {
        team->formation_shape = 1;
        GenerateTrooperTeamShape(team, 0);
    } else {
        team->formation_shape = QRAND_RANGE(3);
        GenerateTrooperTeamShape(team, 0);
    }
    trooper = team->troopers;
    for (i = 0; i < MINITROOPERS; i++, trooper++) {
        trooper->stopped = 0;
        trooper->slot = QRAND_RANGE(3) + 1;
        trooper->formation_index = i;
    }
    team->mode_changed = 1;
}

/* A shot hits the ground at one of them. */
void TeamAddDebris(MINITROOPERTEAM *team, int trooper_index) {
    NUVEC position;

    position.x = team->troopers[trooper_index].shot_position.x;
    position.y = team->height;
    position.z = team->troopers[trooper_index].shot_position.z;
    AddVariableShotDebrisEffect(LookupDebrisEffect((char *)"SNOW_POP_2"), &position, 80, 0, 0);
    AddGameDebris(WORLD->game_debris_sys, 70, &position);
    AddGameDebris(WORLD->game_debris_sys, 71, &position);
    AddGameDebris(WORLD->game_debris_sys, 72, &position);
    team->debris_timer = QRAND_SCALED(4.0f) + 2.0f;
}

GAMEOBJECT *NearestPlayer(MINITROOPERTEAM *team) {
    NUVEC first;
    NUVEC second;

    if (player != NULL) {
        first.x = player->collision_position.x - team->position.x;
        first.z = player->collision_position.z - team->position.z;
        if (player2 != NULL) {
            second.x = player2->collision_position.x - team->position.x;
            second.z = player2->collision_position.z - team->position.z;
            if (first.x < second.x && first.z < second.z) {
                return player2;
            }
        }
        return player;
    }
    return NULL;
}

/* One of them shoots at the nearest squad of the other side, or at the nearest walker or player. */
int TrooperShoot(WORLDINFO *world, MINITROOPERTEAM *team, MINISNOWTROOPER *trooper, u16 *shot_angle, int team_index) {
    float team_distance;
    float object_distance;
    MINITROOPERTEAM *target;
    GAMEOBJECT *object;
    NUVEC shot_position;
    NUVEC direction;
    NUMTX matrix;
    u16 pitch;
    int bolt;

    object = NULL;
    team_distance = 1.0e9f;
    object_distance = 1.0e9f;
    target = NearestTeam(world, team, team_index, &team_distance);
    if (team->team_side) {
        object = NearestATST(team, &object_distance);
    } else if (Level == 0x44 || Level == 0x46) {
        object = NearestPlayer(team);
        object_distance = 0.0f;
    }
    shot_position.x = trooper->shot_position.x;
    shot_position.y = trooper->shot_position.y;
    shot_position.z = trooper->shot_position.z;
    if (team_distance < object_distance) {
        if (target == NULL || team_distance == 1.0e9f) {
            return 0;
        }
        direction.x = target->position.x - shot_position.x;
        direction.y = target->position.y - shot_position.y;
        direction.z = target->position.z - shot_position.z;
    } else {
        if (object == NULL || object_distance == 1.0e9f) {
            return 0;
        }
        direction.x = object->collision_position.x - shot_position.x;
        direction.y = object->collision_position.y - shot_position.y;
        direction.z = object->collision_position.z - shot_position.z;
    }
    *shot_angle = NuAtan2D(direction.x, direction.z) + QRAND_RANGE(1820) - 910;
    FindAnglesXY(&direction, &pitch, shot_angle);
    VuMtxSetRotationX(&matrix, pitch);
    VuMtxRotateY(&matrix, *shot_angle);
    bolt = AddBolt(NULL, &shot_position, &matrix, team->bolt_type, 0);
    if (bolt != -1) {
        Bolt[bolt].flags &= ~2;
    }
    return 1;
}

#define TROOPER_TURN(trooper) SeekRot((trooper)->rotation, (trooper)->target_rotation, QRAND_SCALED(MiniTrooperTurnRate))

extern "C" void UpdateMiniSnowTroopers(WORLDINFO *world) {
    NUVEC camera_dir;
    NUVEC camera_position;
    NUVEC total;
    NUVEC delta;
    MINITROOPERTEAM *team;
    MINISNOWTROOPER *trooper;
    int team_index;
    int i;
    int selected;
    int shot;
    int shoot_due;
    u16 shot_angle;
    unsigned char stopped_count;
    unsigned char aligned_count;

    if (hothtroopers == NULL) {
        return;
    }
    camera_dir = GameCam->dir;
    camera_position = GameCam->position;
    for (team_index = 0; team_index < trooperteamcount; team_index++) {
        team = &world->mini_trooper_teams[team_index];
        if (!(team->state_flags & 4)) {
            continue;
        }
        shot = 0;
        total = v000;
        shoot_due = 0;
        team->fire_timer -= FRAMETIME;
        if (team->fire_timer <= 0.0f) {
            if (team->state_flags & 1) {
                shoot_due = 1;
            }
            if (team->team_side == 0) {
                team->fire_timer = 1.0f;
            } else {
                team->fire_timer = 0.5f;
            }
        }
        stopped_count = 0;
        aligned_count = 0;
        team->origin_x = team->route_point->x;
        team->origin_z = team->route_point->z;
        delta.x = team->position.x - camera_position.x;
        delta.z = team->position.z - camera_position.z;
        if (delta.x * camera_dir.x + delta.z * camera_dir.z <= 0.1f) {
            team->state_flags &= ~1;
        } else {
            team->state_flags |= 1;
        }
        if (team->previous_mode != team->formation_mode) {
            team->mode_changed = 1;
        } else {
            team->mode_changed = 0;
        }
        trooper = team->troopers;
        switch (team->formation_mode) {
            case 0:
                selected = QRAND_RANGE(MINITROOPERS);
                for (i = 0; i < MINITROOPERS; i++, trooper++) {
                    if (i == selected && shoot_due) {
                        shot = TrooperShoot(world, team, trooper, &shot_angle, team_index);
                    }
                    trooper->step_frame = 1;
                    trooper->rotation = TROOPER_TURN(trooper);
                    if (trooper->rotation - trooper->target_rotation <= 0x16c) {
                        if (shot) {
                            trooper->target_rotation = QRAND_RANGE(910) + shot_angle;
                        } else {
                            trooper->target_rotation = qrand();
                        }
                    }
                    total.x += trooper->shot_position.x;
                    total.z += trooper->shot_position.z;
                }
                team->state_timer -= FRAMETIME;
                if (team->state_timer <= 0.0f) {
                    TrooperTeamSetStateCode(team);
                }
                break;
            case 1:
                selected = QRAND_RANGE(MINITROOPERS);
                if (team->mode_changed) {
                    team->mode_changed = 0;
                    if (team->path != NULL) {
                        team->waypoint_current = team->waypoint_index;
                        delta.x = ((NUVEC *)team->path->pts)[team->waypoint_current].x - team->origin_x;
                        delta.z = ((NUVEC *)team->path->pts)[team->waypoint_current].z - team->origin_z;
                        team->facing_angle = NuAtan2D(delta.x, delta.z);
                        team->formation_shape = 1;
                        GenerateTrooperTeamShape(team, 0);
                        trooper = team->troopers;
                        for (i = 0; i < MINITROOPERS; i++, trooper++) {
                            trooper->formation_index = i;
                        }
                    }
                }
                for (i = 0; i < MINITROOPERS; i++, trooper++) {
                    if (i == selected && shoot_due) {
                        shot = TrooperShoot(world, team, trooper, &shot_angle, team_index);
                    }
                    if (!trooper->stopped) {
                        if (TrooperTurnCode(team, trooper)) {
                            stopped_count++;
                        }
                    } else {
                        stopped_count++;
                        trooper->rotation = TROOPER_TURN(trooper);
                        if (trooper->rotation - trooper->target_rotation <= 0x16c) {
                            if (shot) {
                                trooper->target_rotation = QRAND_RANGE(910) + shot_angle;
                            } else {
                                trooper->target_rotation = qrand();
                            }
                        }
                    }
                    if (!trooper->stopped) {
                        delta.x = team->troopers[trooper->formation_index].formation_x + team->origin_x - trooper->shot_position.x;
                        delta.z = team->troopers[trooper->formation_index].formation_z + team->origin_z - trooper->shot_position.z;
                        trooper->target_rotation = NuAtan2D(delta.x, delta.z);
                        trooper->rotation = TROOPER_TURN(trooper);
                    }
                    if (trooper->aligned) {
                        aligned_count++;
                    } else if (trooper->stopped) {
                        if (abs((i16)(trooper->rotation - team->facing_angle)) <= 0x16c) {
                            trooper->aligned = 1;
                            aligned_count++;
                        }
                    }
                    if (!trooper->stopped) {
                        TrooperMoveCode(trooper);
                        TrooperAnimateCode(trooper);
                    }
                    total.x += trooper->shot_position.x;
                    total.z += trooper->shot_position.z;
                }
                if (aligned_count == team->trooper_count && stopped_count == team->trooper_count) {
                    TrooperTeamSetStateCode(team);
                }
                break;
            case 2:
                selected = QRAND_RANGE(MINITROOPERS);
                for (i = 0; i < MINITROOPERS; i++, trooper++) {
                    if (i == selected && shoot_due) {
                        shot = TrooperShoot(world, team, trooper, &shot_angle, team_index);
                    }
                    if (!trooper->stopped) {
                        if (TrooperTurnCode(team, trooper)) {
                            stopped_count++;
                        }
                    } else {
                        stopped_count++;
                        trooper->rotation = TROOPER_TURN(trooper);
                        if (trooper->rotation - trooper->target_rotation <= 0x16c) {
                            if (shot) {
                                trooper->target_rotation = QRAND_RANGE(910) + shot_angle;
                            } else {
                                trooper->target_rotation = qrand();
                            }
                        }
                    }
                    if (!trooper->stopped) {
                        delta.x = team->troopers[trooper->formation_index].formation_x + team->origin_x - trooper->shot_position.x;
                        delta.z = team->troopers[trooper->formation_index].formation_z + team->origin_z - trooper->shot_position.z;
                        trooper->target_rotation = NuAtan2D(delta.x, delta.z);
                        trooper->rotation = TROOPER_TURN(trooper);
                        if (!trooper->stopped) {
                            TrooperMoveCode(trooper);
                            TrooperAnimateCode(trooper);
                        }
                    }
                    total.x += trooper->shot_position.x;
                    total.z += trooper->shot_position.z;
                }
                if (stopped_count == team->trooper_count) {
                    TrooperTeamSetStateCode(team);
                }
                break;
            default:
                selected = QRAND_RANGE(MINITROOPERS);
                for (i = 0; i < MINITROOPERS; i++, trooper++) {
                    if (i == selected && shoot_due) {
                        shot = TrooperShoot(world, team, trooper, &shot_angle, team_index);
                    }
                    delta.x = trooper->shot_position.x - (team->troopers[trooper->formation_index].formation_x + team->origin_x);
                    delta.z = trooper->shot_position.z - (team->troopers[trooper->formation_index].formation_z + team->origin_z);
                    if (delta.x * delta.x + delta.z * delta.z <= 0.2f * 0.2f) {
                        trooper->formation_index = QRAND_RANGE(MINITROOPERS);
                        trooper->slot = QRAND_RANGE(3) + 1;
                    }
                    delta.x = team->troopers[trooper->formation_index].formation_x + team->origin_x - trooper->shot_position.x;
                    delta.z = team->troopers[trooper->formation_index].formation_z + team->origin_z - trooper->shot_position.z;
                    trooper->target_rotation = NuAtan2D(delta.x, delta.z);
                    trooper->rotation = TROOPER_TURN(trooper);
                    if (!trooper->stopped) {
                        TrooperMoveCode(trooper);
                        TrooperAnimateCode(trooper);
                    } else {
                        trooper->rotation = TROOPER_TURN(trooper);
                        if (trooper->rotation - trooper->target_rotation <= 0x16c) {
                            if (shot) {
                                trooper->target_rotation = QRAND_RANGE(910) + shot_angle;
                            } else {
                                trooper->target_rotation = qrand();
                            }
                        }
                    }
                    total.x += trooper->shot_position.x;
                    total.z += trooper->shot_position.z;
                }
                team->state_timer -= FRAMETIME;
                if (team->state_timer <= 0.0f) {
                    TrooperTeamSetStateCode(team);
                }
                break;
        }
        total.x /= MINITROOPERS;
        total.z /= MINITROOPERS;
        team->position = total;
        if (Level != 0x44 && Level != 0x46 || team->team_side) {
            if (team->debris_timer > 0.0f) {
                team->debris_timer -= FRAMETIME;
                if (team->debris_timer <= 0.0f) {
                    TeamAddDebris(team, QRAND_RANGE(MINITROOPERS));
                    team->debris_timer = QRAND_SCALED(2.0f);
                }
            }
        }
        team->previous_mode = team->formation_mode;
    }
}

extern "C" void DrawMiniSnowTroopers(WORLDINFO *world) {
    char *walk;
    NUMTX *matrices[3];
    NUMTX **frames = matrices;
    NUMTX *second_side[3];
    NUMTX *next[3];
    NUVEC position;
    MINITROOPERTEAM *team;
    MINISNOWTROOPER *trooper;
    NUMTX *matrix;
    int size = trooperteamcount * (MINITROOPERS * sizeof(NUMTX));
    int counts[3];
    int first_side_counts[3];
    int team_index;
    int i;
    int frame;
    float step_time;
    float hop;
    float magnitude;
    u16 phase;

    if (hothtroopers == NULL) {
        return;
    }
    walk = (char *)world->mini_trooper_matrices;
    frames[0] = (NUMTX *)walk;
    walk += size;
    frames[1] = (NUMTX *)walk;
    walk += size;
    frames[2] = (NUMTX *)walk;
    counts[0] = counts[1] = counts[2] = 0;
    next[0] = frames[0];
    next[1] = frames[1];
    next[2] = frames[2];
    first_side_counts[0] = 0;
    first_side_counts[1] = 0;
    first_side_counts[2] = 0;
    for (team_index = 0; team_index < trooperteamcount; team_index++) {
        team = &world->mini_trooper_teams[team_index];
        if (!(team->state_flags & 4) || !(team->state_flags & 1)) {
            continue;
        }
        trooper = team->troopers;
        team->height = 0.0f;
        for (i = 0; i < MINITROOPERS; i++, trooper++) {
            position.x = trooper->shot_position.x;
            position.z = trooper->shot_position.z;
            if (((GameTimer.update_count + i) & MiniTrooperGroundRefreshMask) == 0) {
                position.y = 10.0f;
                position.y = GameShadow(NULL, &position, 5.0f, -1);
                trooper->shot_position.y = position.y;
            } else {
                position.y = trooper->shot_position.y;
            }
            team->height = team->height + trooper->shot_position.y;
            frame = TrooperStepFrames[trooper->step_frame];
            matrix = next[frame];
            VuMtxSetRotationY(matrix, trooper->rotation + 0x8000);
            step_time = 1.0f / trooper->speed_divisor;
            phase = ((1.0f - (NU_SIN_LUT((int)(trooper->timer * (1.0f / step_time) * 32768.0f + 16384.0f)) + 1.0f) * 0.5f) * 16384.0f) +
                    (u16)(trooper->step_frame << 14);
            hop = NuTrigTable[phase >> 1];
            *(int *)&magnitude = *(int *)&hop & 0x7fffffff;
            position.y += magnitude * MiniTrooperHopHeight;
            NuMtxTranslate(matrix, &position);
            next[frame] = matrix + 1;
            counts[frame]++;
            if (!team->team_side) {
                first_side_counts[frame]++;
            }
        }
        team->height /= MINITROOPERS;
    }
    next[0] = frames[0];
    next[1] = frames[1];
    next[2] = frames[2];
    for (i = 0; i < 3; i++) {
        NuSpecialBurstDrawAt(&hothtroopers[i], first_side_counts[i], next[i], 1);
        second_side[i] = next[i] + first_side_counts[i];
    }
    for (i = 0; i < 3; i++) {
        NuSpecialBurstDrawAt(&hothtroopers[i + 3], counts[i] - first_side_counts[i], second_side[i], 1);
    }
}

/* Opens the portal behind each door as the door leaves its start, and shuts it when it is back. */
extern "C" void UpdatePortalDoors(WORLDINFO *world) {
    PORTALDOOR *door;
    NUINSTANIM *animation;
    float end;
    int i;

    door = world->portal_doors;
    if (door != NULL) {
        for (i = 0; i < world->portal_door_count; i++, door++) {
            animation = NuSpecialGetInstAnim(&door->special);
            if (animation != NULL) {
                end = NuAnimEndFrameOld(door->special.scene->instanimdata[animation->anim_ix]);
                if ((door->flags & PORTALDOOR_OPEN_AT_END) ? animation->ltime >= end : animation->ltime > 1.0f) {
                    if (!(door->flags & PORTALDOOR_OPEN)) {
                        NuPortalSetActive(world->current_gscn, door->portal, 1);
                        door->flags |= PORTALDOOR_OPEN;
                        door->flags &= ~PORTALDOOR_SHUT;
                    }
                } else if ((door->flags & PORTALDOOR_OPEN) || !(door->flags & PORTALDOOR_SHUT)) {
                    NuPortalSetActive(world->current_gscn, door->portal, 0);
                    door->flags &= ~PORTALDOOR_OPEN;
                    door->flags |= PORTALDOOR_SHUT;
                }
            }
        }
    }
}

extern "C" void DrawCameraRain(WORLDINFO *world, GAMECAMERA *camera) {
    NUVEC position;

    switch (Level) {
        case 0x5f:
        case 0x60:
        case 0x61:
        case 0x63:
            position = camera->position;
            position.x += (camera->dir.x * 2.0f);
            position.y += (camera->dir.y * 2.0f);
            position.z += (camera->dir.z * 2.0f);
            AddVariableShotDebrisEffectTimed1(world->game_debris_sys->entries[119].effect, &position, 64, FRAMETIME, 0, 0, 0);
            break;
    }
}

extern "C" void RestoreOptions(void) {
    RestoreScreenPos();
    SetCutVolume(Game.options_save.master_volume * 0.085f);
    GameSetMusicVolume(&Game.options_save);
}

/* Clears the save, but keeps the options, and gives what is there from the start. */
extern "C" void NewGame(void) {
    OPTIONSSAVE saved_options;
    int i;

    saved_options = Game.options_save;
    memset(&Game, 0, sizeof(Game));
    TempOptions = saved_options;
    Game.options_save = saved_options;
    memset(&adaptivedifficulty, 0, sizeof(adaptivedifficulty));
    adaptivedifficulty.level = 0;
    adaptivedifficulty.accumulator = 0.5f;
    adaptivedifficulty.unknown_8 = 0.0f;
    NewLanguage(g_unk0064f714);
    Game.difficulty = 5;
    Game.area_save[EDataList[0].areas[0]].unlocked = 1;
    Game.character_purchased_bits[0] |= 0x40000;
    Game.character_purchased_bits[6] |= 0x400;
    Game.character_purchased_bits[5] |= 0xc;
    if (GAMEDEMO) {
        Game.character_purchased_bits[0] |= 0x800000;
        Game.character_purchased_bits[1] |= 0x80000;
        PlayerID[0] = 0x17;
        PlayerID[1] = 0x33;
        g_unk0370fed8[0] = 0;
        g_unk0370fed8[1] = 0;
        DemoCoinTrigger = 0;
    } else {
        PlayerID[0] = 0x12;
        PlayerID[1] = 0xca;
    }
    SetCollectionFromGameState();
    g_unk0066a32c = 0;
    TurnCheatsOff(0);
    Game.extra_purchased_bits |= 0x2000000;
    ExtrasCheats[25].on = 1;
    ClearHintsAndDoneFlags();
    InitMenuButtons();
    for (i = 0; i < 3; i++) {
        Game.episode_save[i].superstory_time_limit = 3600.0f;
        Game.episode_save[i].superstory_score_target = 100000;
    }
    for (i = 0; i < 29; i++) {
        Game.area_save[i].challenge_time = AData[i].challenge_trial_time;
    }
    NuMemMove(Game.customiser, g_unk00641cdc, sizeof(Game.customiser));
    if (TTab[816] != NULL) {
        NuStrCpy(Game.weirdo_names[0], TTab[816]);
    }
    if (TTab[817] != NULL) {
        NuStrCpy(Game.weirdo_names[1], TTab[817]);
    }
    FinishWeirdoNames(-1);
    map_forceshopsave = 0;
}

extern "C" void InitSuperStory(int episode) {
    int i;

    SuperStory = 1;
    SuperStoryEpisode = episode;
    ResetTimer(&SuperStoryTimer, 0.0f);
    SuperStoryScore = 0;
    NextArea_FreePlay = 0;
    FreePlay = 0;
    for (i = 0; i < 26; i++) {
        ExtrasCheats[i].on = 0;
    }
}

/* Puts the level back to how it starts, as much of it as ResetBits says. */
extern "C" void CheckResetBits(void) {
    char script[0x20];
    int i;

    if (ResetBits & 0x80) {
        RestoreSceneState(WORLD->current_gscn, WORLD->scene_state);
    }
    texanimbits = 0;
    SetTexAnimSignals();
    SetTexAnimSignals();
    ResetCutScenes();
    if (!NOSOUND) {
        NuSoundUpdate();
    }
    InitGameMode();
    if (!NOSOUND) {
        NuSoundUpdate();
    }
    ResetPushBlocks(WORLD, 0);
    Customise_SetUpCharacterData();
    ResetStreaks();
    ResetBolts();
    ResetParts();
    ResetExplosions();
    ShoveObjectSysReset();
    ResetPanelPositions();
    GameCam_Reset(GameCam);
    ResetGameMessages();
    ResetTransfers();
    ResetHints();
    CancelHint();
    ResetTeleports(WORLD);
    StopPadMotors();
    ResetTimer(&GameTimer, 0.0f);
    ResetTimer(&GamePlayTimer, 0.0f);
    ResetTimer(&g_unk036f6070, 0.0f);
    ResetTimer(&PauseTimer, 0.0f);
    JoinInTime = 0.0f;
    g_unk0066bedc = 0;
    SetHint(-1, 0);
    ResetRepeatSfx();
    DEFAULT_MOVE_RANGE = 0.0f;
    alert_obj = NULL;
    alert_timer = 0.0f;
    drop_back_in_timer = 0.0f;
    SetCoinVariations(WORLD->pickups, 0x100);
    Spinners_Reset(WORLD);
    Grabber_Reset(WORLD);
    Faders_Reset(WORLD);
    ChatterWait = 3.0f;
    LastChatterSfx = -1;
    g_unk0066b6e0[0] = 1.0f;
    g_unk0066b6e0[1] = 1.0f;
    FalconDebKey[1] = -1;
    FalconDebKey[0] = -1;
    memset(&LevelLightingData, 0, sizeof(LevelLightingData));
    if (VehicleArea) {
        if (WORLD->area_index == 0x14) {
            TargetDist_Near2 = 1.0f;
            TargetDist_Mid2 = 9.0f;
        } else {
            TargetDist_Near2 = 6.25f;
            TargetDist_Mid2 = 100.0f;
        }
        TargetDeg_Near = 0x2aaa;
        TargetDeg_Mid = 0x1c71;
        TargetDeg_Far = 0xe38;
    } else {
        TargetDist_Near2 = 0.25f;
        TargetDist_Mid2 = 1.0f;
        TargetDeg_Near = 0x2aaa;
        TargetDeg_Mid = 0x2000;
        TargetDeg_Far = 0x1555;
    }
    party_under_cover = 0;
    nbaddies_can_see_players = 0;
    if (reset_restart) {
        LevTime[1] = 0.0f;
        LevTime[0] = 0.0f;
        ResetPickups(WORLD);
        ResetForce(WORLD);
        ResetPushBlocks(WORLD, 0);
        BonusCoinTotal = 0;
    }
    if (WORLD->object_sys != NULL) {
        WORLD->object_sys->flags_word &= ~1;
    }
    if (ResetBits & 1) {
        ResetForceBack();
        ResetTurrets(WORLD);
        ClearAICreatures();
        GameAISysReset(WORLD->ai_sys);
        ReStoreStatusTakeOverObjectSys(1);
        AIScriptInitConditions(WORLD->ai_sys);
        for (i = 0; i < 8; i++) {
            if (Player[i] == NULL) {
                continue;
            }
            InitPlayerAI(Player[i]);
            if (FreePlay) {
                if (AIScriptFind(WORLD->ai_sys, "Freeplay", 0, 1, 0) != NULL) {
                    sprintf(script, "Freeplay");
                } else if (AIScriptFind(WORLD->ai_sys, "party", 0, 1, 0) != NULL) {
                    sprintf(script, "party");
                } else {
                    sprintf(script, "GeneralParty");
                }
            } else if (MissionMode) {
                if (AIScriptFind(WORLD->ai_sys, "Mission", 0, 1, 0) != NULL) {
                    sprintf(script, "Mission");
                } else if (AIScriptFind(WORLD->ai_sys, "party", 0, 1, 0) != NULL) {
                    sprintf(script, "party");
                } else {
                    sprintf(script, "GeneralParty");
                }
            } else if (AIScriptFind(WORLD->ai_sys, Player[i]->character_data->name, 0, 1, 0) != NULL) {
                sprintf(script, Player[i]->character_data->name);
            } else {
                if (Player[i]->character_data->model_flags & 8) {
                    sprintf(script, "Jedi");
                } else if (Player[i]->character_data->model_flags & 0x80) {
                    sprintf(script, "Blaster");
                } else {
                    sprintf(script, "NoWeapon");
                }
                if (AIScriptFind(WORLD->ai_sys, script, 0, 1, 0) == NULL) {
                    if (AIScriptFind(WORLD->ai_sys, "party", 0, 1, 0) != NULL) {
                        sprintf(script, "party");
                    } else {
                        sprintf(script, "GeneralParty");
                    }
                }
            }
            AIScriptProcessorInit(WORLD->ai_sys, &Player[i]->ai_packet, &Player[i]->ai_packet.processor, NULL, script, NULL, 1, NULL, NULL);
            if (!FreePlay && !MissionMode && Player[i]->player.rider == NULL &&
                AIScriptSetBaseScriptStateByName(&Player[i]->ai_packet.processor, "InActive")) {
                Player[i]->flags_1fc_word &= ~0x1000;
            }
        }
    } else {
        ReStoreStatusTakeOverObjectSys(0);
    }
    BuildIts_Reset(WORLD);
    if (makebaddiesforgetinresetbits) {
        MakeBaddiesForgetAboutParty(0);
    }
    if (ResetBits & 2) {
        for (i = 0; i < 8; i++) {
            if (Player[i] != NULL) {
                Player[i]->player.saved_hitpoints = 4;
            }
        }
    }
    if (ResetBits & 4) {
        for (i = 0; i < 2; i++) {
            if (Player[i] != NULL && Player[i]->player_controlled) {
                Player[i]->spawn_protection_timer = 2.5f;
            }
        }
    }
    if (ResetBits & 0x20) {
        Obstacles_ResetProgress(WORLD);
    }
    Obstacles_Reset(WORLD);
    ObstacleChains_Reset(WORLD);
    LevBuildIt_Reset(WORLD);
    ResetUpdateLevChainChars();
    ResetForce(WORLD);
    ResetPushBlocks(WORLD, 0);
    ResetBlowUps(WORLD);
    ResetBlowUpEffectKeys(WORLD);
    Force_FixUpBlowUpsAndTurrets(WORLD);
    ResetBombGenerators(WORLD->bomb_generators);
    if (ResetBits & 0x10) {
        for (i = 0; i < 8; i++) {
            if (Player[i] != NULL) {
                ResetPlayer(Player[i], 1, NULL, 0);
            }
        }
        g_unk03706228 = GetVehicleAreaRememberSpeed();
    }
    LevHSpecialExists = 0;
    for (i = 0; i < 88; i++) {
        if (NuSpecialExistsFn(&LevHSpecial[i])) {
            LevHSpecialExists |= (u64)1 << i;
        }
    }
    ResetMinikitPickupIDs(WORLD);
    if (WORLD->current_level->reset != NULL) {
        WORLD->current_level->reset(WORLD);
    }
    if (WORLD->level_idx == 0xb0 && g_unk00660c5c == 2) {
        GameCameraMakeMiniCut2(&g_unk03735f90, &g_unk03735c30, 0.0f, 3.0f, 0.0f, 1.0f, 0, 0);
        g_unk00660c5c = 0;
    }
    ResetLevVehicleHSpecials();
    SetSoundFadeDist();
    TempOptions.sound_volume = Game.options_save.sound_volume;
    TempOptions.music_volume = Game.options_save.music_volume;
    TempOptions.master_volume = Game.options_save.master_volume;
    if (WORLD->level_progress != NULL && !(WORLD->level_progress->flags & 2) && WORLD->start_cam_spline != NULL && !g_unk0066a2ac &&
        !gone_through_door_to_new_level) {
        GameCameraMakeMiniCut(WORLD->start_cam_spline, 0.0f, 2.0f, 0.0f, 1.0f, 0, 1);
    }
    g_unk0066a2ac = 0;
    if (newmode_cutinfo != NULL) {
        NewCutScene(newmode_cutinfo, NULL, NULL);
        newmode_cutinfo = NULL;
    }
    if (BonusArea || WORLD->area_index == 0x1b) {
        TurnCheatsOff(1);
    }
    BonusCoinTarget = TotalLevelCoinTally(WORLD, NULL, NULL, NULL);
    if (BonusCoinTarget > 1000000) {
        BonusCoinTarget = 1000000;
    }
    ResetBits = 0;
    reset_restart = 0;
    g_unk036f60d0 = 0;
    StartCutAudio();
    if (!NOSOUND) {
        NuSoundUpdate();
    }
    WORLD->reset_flags = 1;
    g_unk00660c64 = 0;
}

extern "C" void SetAnimFrame(NUHSPECIAL *special, float frame) {
    NUMTX matrix;
    NUINSTANIM *animation;
    NUANIMDATA *data;
    NUMTX *instance;
    float end;

    if (NuSpecialExistsFn(special)) {
        NuMtxCopy(&matrix, &numtx_identity);
        animation = NuSpecialGetInstAnim(special);
        if (animation != NULL) {
            data = special->scene->instanimdata[animation->anim_ix];
            if (data != NULL) {
                end = data->time;
                if (frame == 1000000000.0f) {
                    frame = end;
                }
                if (frame >= 1.0f && frame <= end) {
                    NuAnimData2CalcMatrix(data, 0, frame, &matrix);
                    animation->mtx = matrix;
                    instance = NuSpecialGetInstanceMtx(special);
                    animation->mtx._30 = instance->_30;
                    animation->mtx._31 = instance->_31;
                    animation->mtx._32 = instance->_32;
                    animation->ltime = frame;
                }
            }
        }
    }
}
