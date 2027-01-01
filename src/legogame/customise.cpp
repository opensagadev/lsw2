// from saga-pc src/legogame/customise.cpp
#include "legogame/customise.h"
#include "legoapi/characters.h"
#include "legoapi/lighting.h"
#include "legoapi/parts.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/collection.h"
#include "legogame/game.h"
#include "legogame/gamecam.h"
#include "legoapi/gamepads.h"
#include "legogame/hub.h"
#include "legogame/missions.h"
#include "legogame/panel.h"
#include "legogame/players.h"

extern "C" {
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "gameapi/gui/gamemenu/apitext.h"
#include "gameapi/rtl/rtl.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/nuhgobj.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
}

#include "nu2api/numath/vumtx.h"
#include <stdio.h>
#include <string.h>

#define MENU_CUSTOMISE 10

/* What the menu lets a player do with the name of a character (CustomiseMode). */
#define CUSTOMISE_NAME_EDIT 1
#define CUSTOMISE_NAME_OWN 2

extern "C" {
    extern CHARACTERDATA CDataList[240];
    extern float FRAMETIME;
    extern char *g_unk036f7700[];
    extern int customise_quit;
    extern int customise_changed;
    extern unsigned char g_unk03710b2e;
    extern int g_unk0064f714;
    /* The time and the count of the repeats of each direction, by player. */
    extern float g_unk03706268[2];
    extern float g_unk03706278[2];
    extern float g_unk03706280[2];
    extern float g_unk037062a8[2];
    extern unsigned char g_unk03706264[2];
    extern unsigned char g_unk03706298[2];
    extern unsigned char g_unk037062a4[2];
    extern unsigned char g_unk037063c0[2];
    extern VARIPTR g_unk0066a3ec;
    extern VARIPTR g_unk0066a3f0;

    int MatrixReflection(NUMTX *mtx, int mode, float height, NUMTX *reflection);
    void SetKillPartMom(NUVEC *momentum);
    void PartStop_Flickerer(struct PART_s *part);
    void PartImpact_Brick(struct PART_s *part);
    int FUN_004b89c0(struct PART_s *part);
}

int GetMenuID(void);
extern NUMTL *ScreenFadeMtl;

static CUSTOMACCESSORY g_unk00661c18[2][CUSTOM_CATEGORIES];
static int g_unk00661e58[2];
static float g_unk00661e60[2];
static char g_unk00661e68[2][128];
static CUSTOMPIECEANIM g_unk00661f68[2];
static int g_unk00661f90[2];
static u16 g_unk00661f98[2];
static u16 g_unk00661f9c[2];
static float g_unk00661fa8[2];
static CUSTOMPIECEANIM g_unk00661bec[2];
static CUSTOMPIECEANIM g_unk00661fb4[2];
static float g_unk00661fdc[2];
static u16 g_unk00661fe4[2];
static u16 g_unk00661fe8[2];
static float g_unk00661fec[2];
static int g_unk00661ff4[2];
static NUVEC g_unk00661ffc[2];
static float g_unk00662014;
static int g_unk00662018[2];
/* The arrows that light up: right, left, up and down, by player. */
static unsigned char g_unk00661fa0[2];
static unsigned char g_unk00661fa4[2];
static unsigned char g_unk00661fb0[2];
static unsigned char g_unk00661be8[2];
NUVEC g_unk037130a0[2];
NUVEC g_unk037130c0[2];
NUVEC g_unk037130e0[2];

int g_unk00641ca0[3] = {162, 163, 0};
float g_unk00641cac[2] = {0.21f, 0.0f};
NUVEC g_unk00641cb4 = {0.0f, 0.2515f, -0.0076f};
NUVEC g_unk00641cc0 = {0.0f, 0.1046f, -0.0064f};
NUVEC g_unk00641ccc = {-0.095f, -0.1f, -0.05f};
int g_unk00641cd8 = -45;
extern "C" {
    int g_unk00641cdc[6] = {0xa000509, 0x40000, 0x3, 0x6020406, 0x50000, 0x3};
    char CustomiseLetter[39] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ- 0123456789";
    float g_unk00641d1c = 0.57f;
    float g_unk00641d20 = -0.091f;
    static CUSTOMISEPIECE g_unk00641d28[18] = {
        {"hat_hair_01", 2, {0, 1315, 1316}, -1, -1, -1, -1, 1, 4, 16777216, 16},
        {"hat_hair_02", -1, {0}, 7, -1, 28, -1, 1},
        {"hat_hair_03", 15, {1327, 0, 1328}, -1, -1, -1, -1, 1, 4, 0, 262160},
        {"hat_hair_04", 35, {1313, 0, 1314}, -1, -1, -1, -1, 1, 4, 0, 16},
        {"hat_hair_05", 157, {1302}, -1, -1, -1, -1, 1},
        {"hat_hair_06", -1, {1341}, -1, -1, 166, -1, 1, 16, 0, 16},
        {"hat_hair_07", 202, {1311, 0, 1328}, -1, -1, -1, -1, 1, 0, 0, 16},
        {"hat_hair_08", 53, {1311, 0, 1312}, -1, -1, -1, -1, 1, 2, 0, 16},
        {"hat_hair_09", 44, {1323, 0, 1328}, -1, -1, -1, -1, 1, 2, 0, 16},
        {"hat_hair_10", 18, {1300}, -1, -1, -1, -1, 1},
        {"hat_hair_11", -1, {1340}, -1, -1, 9, -1, 1, 2, 0, 16},
        {"hat_hair_12", 9, {1333, 0, 1329}, 1, -1, -1, -1, 1, 0, 0, 16},
        {"hat_hair_13", 48, {1333, 0, 1312}, -1, -1, -1, -1, 1, 0, 0, 16},
        {"hat_hair_14", -1, {1342}, 5, -1, 9, -1, 1, 0, 0, 16},
        {"hat_hair_15", -1, {0}, 3, -1, 9, -1, 1, 0, 0, 16},
        {"hat_hair_16", -1, {0}, -1, -1, -1, -1, 1, 34, 0, 16},
        {"no_hat", -1, {0}, -1, -1, -1, -1, 1, 2},
        {0},
    };
    static CUSTOMISEPIECE g_unk00641ff8[31] = {
        {"head_01", 51, {1330, 1307, 1322}, -1, -1, -1, -1, 1},
        {"head_02", 23, {0, 1320, 1321}, -1, -1, -1, -1, 1},
        {"head_03", 4, {1305, 0, 1306}, -1, -1, -1, -1, 1},
        {"head_04", 56, {1313, 0, 1301}, -1, -1, -1, -1, 1},
        {"head_05", 18, {1300, 1317}, -1, -1, -1, -1, 1},
        {"head_06", -1, {0, 1338}, -1, -1, -1, -1, 1},
        {"head_07", 28, {0, 1318, 1319}, -1, -1, -1, -1, 1, 2},
        {"head_08", -1, {0, 1339}, -1, -1, -1, -1, 1},
        {"head_09", 7, {0, 1309, 1310}, -1, -1, -1, -1, 1, 1},
        {"head_10", 165, {0, 206}, -1, -1, -1, -1, 1, 1, 16777216},
        {"head_11", 5, {0, 109}, -1, -1, -1, -1, 1, 3},
        {"head_12", 126, {0, 0, 1303}, -1, -1, -1, -1, 1, 2},
        {"head_13", 166, {1333, 0, 1304}, -1, -1, -1, -1, 1, 1},
        {"head_14", -1, {0, 1334, 1335}, -1, -1, -1, -1, 1, 9},
        {"head_15", 1, {1324, 0, 1332}, -1, -1, -1, -1, 1, 2},
        {"head_16", 17, {0, 0, 125}, -1, -1, -1, -1, 1},
        {"head_17", -1, {0, 1336, 1337}, -1, -1, -1, -1, 1, 1},
        {"head_18", 11, {0, 1325, 1326}, -1, -1, -1, -1, 1, 1},
        {"head_19", -1, {0}, -1, -1, 7, -1, 1, 1},
        {"head_20", 194, {0}, -1, -1, -1, -1, 1, 1},
        {"head_21", 218, {0}, -1, -1, -1, -1, 1, 1},
        {"head_22", 206, {0}, -1, -1, -1, -1, 1, 9},
        {"head_23", 97, {0}, -1, -1, -1, -1, 1, 1},
        {"head_24", 154, {0}, -1, -1, -1, -1, 1, 1},
        {"head_25", 192, {0}, -1, -1, -1, -1, 1, 9, 16777216},
        {"head_26", -1, {0}, -1, -1, 77, -1, 1, 9},
        {"head_27", -1, {0}, -1, -1, 7, -1, 1, 1},
        {"head_28", 220, {0}, -1, -1, -1, -1, 1, 1, 16777216},
        {"head_29", 207, {0}, -1, -1, -1, -1, 1, 1, 16777216},
        {"head_30", -1, {0}, -1, -1, 97, -1, 1, 1},
        {0},
    };
    static CUSTOMISEPIECE g_unk006424d0[7] = {
        {"cape_00", -1, {0}, -1, -1, -1, -1, 1},
        {"cape_01", -1, {0}, 2, -1, -1, -1, 1},
        {"cape_02", -1, {0}, 0, -1, -1, -1, 1},
        {"cape_03", -1, {0}, 3, -1, -1, -1, 1},
        {"cape_04", -1, {0}, 1, -1, -1, -1, 1},
        {"cape_05", -1, {0}, 7, -1, -1, -1, 1},
        {0},
    };
    static CUSTOMISEPIECE g_unk006425e8[35] = {
        {"body_01", -1, {0}, 0, -1, -1, -1, 1},
        {"body_02", -1, {0}, 1, -1, -1, -1, 1},
        {"body_03", -1, {0}, 1, -1, -1, -1, 1},
        {"body_04", -1, {0}, 2, -1, -1, -1, 1},
        {"body_05", -1, {0}, 3, -1, -1, -1, 1},
        {"body_06", -1, {0}, 4, -1, -1, -1, 1},
        {"body_07", -1, {0}, 4, -1, -1, -1, 1},
        {"body_08", -1, {0}, 5, -1, -1, -1, 1},
        {"body_09", -1, {0}, 6, -1, -1, -1, 1},
        {"body_10", -1, {0}, 4, -1, -1, -1, 1},
        {"body_11", -1, {0}, 5, -1, -1, -1, 1},
        {"body_12", -1, {0}, -1, -1, -1, -1, 1},
        {"body_13", -1, {0}, 8, -1, -1, -1, 1},
        {"body_14", -1, {0}, 9, -1, -1, -1, 1},
        {"body_15", -1, {0}, 5, -1, -1, -1, 1},
        {"body_16", 157, {1302, 1317}, -1, -1, -1, -1, 1},
        {"body_17", 28, {0, 1318, 1319}, -1, -1, -1, -1, 1},
        {"body_18", 23, {0, 1320, 1321}, -1, -1, -1, -1, 1},
        {"body_19", 53, {1311, 0, 1312}, -1, -1, -1, -1, 1},
        {"body_20", 22, {1331, 1320, 1321}, -1, -1, -1, -1, 1},
        {"body_21", 2, {0, 1315, 1316}, -1, -1, -1, -1, 1},
        {"body_22", 51, {1330, 1307, 1322}, -1, -1, -1, -1, 1},
        {"body_23", 4, {1305, 0, 1306}, -1, -1, -1, -1, 1},
        {"body_24", -1, {0}, -1, -1, -1, -1, 1},
        {"body_25", -1, {0}, 7, -1, -1, -1, 1},
        {"body_26", 165, {0, 206}, -1, -1, -1, -1, 1},
        {"body_27", 7, {0, 1309, 1310}, -1, -1, -1, -1, 9},
        {"body_28", 126, {1308, 0, 1303}, -1, -1, -1, -1, 9},
        {"body_29", 18, {1300, 1317}, -1, -1, -1, -1, 1},
        {"body_30", 207, {0}, -1, -1, -1, -1, 1},
        {"body_31", 180, {0}, -1, -1, -1, -1, 1},
        {"body_32", 208, {0}, -1, -1, -1, -1, 1},
        {"body_33", 40, {0}, -1, -1, -1, -1, 1},
        {"body_34", -1, {0}, -1, -1, -1, -1, 1},
        {0},
    };
    static CUSTOMISEPIECE g_unk00642b60[12] = {
        {"arm_01", -1, {0}, 0, -1, -1, -1, 1},   {"arm_02", -1, {0}, 1, -1, -1, -1, 1},      {"arm_03", -1, {0}, 1, -1, -1, -1, 1},
        {"arm_04", -1, {0}, 2, -1, -1, -1, 1},   {"arm_05", -1, {0}, 3, -1, -1, -1, 1},      {"arm_06", -1, {0}, 4, -1, -1, -1, 1},
        {"arm_07", 165, {0}, -1, -1, -1, -1, 1}, {"arm_08", -1, {0}, -1, -1, -1, -1, 1},     {"arm_09", -1, {0}, 7, -1, -1, -1, 1},
        {"arm_10", 7, {0}, -1, -1, -1, -1, 1},   {"arm_11", -1, {0}, -1, -1, -1, -1, 1, 32}, {0},
    };
    static CUSTOMISEPIECE g_unk00642d40[8] = {
        {"hand_01", -1, {0}, -1, -1, -1, -1, 1},  {"hand_02", -1, {0}, -1, -1, -1, -1, 1},
        {"hand_03", -1, {0}, -1, -1, -1, -1, 1},  {"hand_04", -1, {0}, -1, -1, -1, -1, 1},
        {"hand_05", 22, {0}, -1, -1, -1, -1, 1},  {"hand_06", 7, {0}, -1, -1, -1, -1, 1},
        {"hand_07", 165, {0}, -1, -1, -1, -1, 1}, {0},
    };
    static CUSTOMISEPIECE g_unk00642e80[10] = {
        {"blue_sabre", -1, {1331}, -1, 2, -1, 37, 1, 0, 8},     {"green_sabre", -1, {1331}, -1, 1, -1, 35, 1, 0, 8},
        {"red_sabre", -1, {1331}, -1, 0, -1, 33, 1, 0, 12, 2},  {"purple_sabre", -1, {1331}, -1, 3, -1, 39, 1, 0, 8},
        {"red_blaster", -1, {0}, -1, -1, -1, 7, 1, 0, 1048704}, {"blue_blaster", -1, {0}, -1, -1, -1, 15, 1, 0, 1048704},
        {"grey_pistol", -1, {0}, -1, -1, -1, 9, 1, 0, 1048704}, {"chrome_pistol", -1, {0}, -1, -1, -1, 10, 1, 0, 1048704},
        {"bowcaster", -1, {0}, -1, -1, -1, 14, 1, 0, 1048704},  {0},
    };
    static CUSTOMISEPIECE g_unk00643010[19] = {
        {"under_pants_01", -1, {0}, 0, -1, -1, -1, 1},
        {"under_pants_02", -1, {0}, 1, -1, -1, -1, 1},
        {"under_pants_03", -1, {0}, 1, -1, -1, -1, 1},
        {"under_pants_04", -1, {0}, 2, -1, -1, -1, 1},
        {"under_pants_05", -1, {0}, 3, -1, -1, -1, 1},
        {"under_pants_06", -1, {0}, 4, -1, -1, -1, 1},
        {"under_pants_07", -1, {0}, 4, -1, -1, -1, 1},
        {"under_pants_08", -1, {0}, 5, -1, -1, -1, 1},
        {"under_pants_09", -1, {0}, 6, -1, -1, -1, 1},
        {"under_pants_10", -1, {0}, 4, -1, -1, -1, 1},
        {"under_pants_11", -1, {0}, 5, -1, -1, -1, 1},
        {"under_pants_12", -1, {0}, -1, -1, -1, -1, 1},
        {"under_pants_13", -1, {0}, 8, -1, -1, -1, 1},
        {"under_pants_14", -1, {0}, 9, -1, -1, -1, 1},
        {"under_pants_15", 28, {0}, -1, -1, -1, -1, 1},
        {"under_pants_16", 157, {0}, -1, -1, -1, -1, 1},
        {"under_pants_17", -1, {0}, 7, -1, -1, -1, 1},
        {"under_pants_18", 7, {0}, -1, -1, -1, -1, 1},
        {0},
    };
    static CUSTOMISEPIECE g_unk00643308[19] = {
        {"leg_01", -1, {0}, 0, -1, -1, -1, 1},
        {"leg_02", -1, {0}, 1, -1, -1, -1, 1},
        {"leg_03", -1, {0}, 1, -1, -1, -1, 1},
        {"leg_04", -1, {0}, 2, -1, -1, -1, 1},
        {"leg_05", -1, {0}, 3, -1, -1, -1, 1},
        {"leg_06", -1, {0}, 4, -1, -1, -1, 1},
        {"leg_07", -1, {0}, 4, -1, -1, -1, 1},
        {"leg_08", -1, {0}, 5, -1, -1, -1, 1},
        {"leg_09", -1, {0}, 6, -1, -1, -1, 1},
        {"leg_10", -1, {0}, 4, -1, -1, -1, 1},
        {"leg_11", -1, {0}, 5, -1, -1, -1, 1},
        {"leg_12", -1, {0}, -1, -1, -1, -1, 1},
        {"leg_13", -1, {0}, 8, -1, -1, -1, 1},
        {"leg_14", -1, {0}, 9, -1, -1, -1, 1},
        {"leg_15", 28, {0}, -1, -1, -1, -1, 1},
        {"leg_16", 157, {0}, -1, -1, -1, -1, 1},
        {"leg_17", -1, {0}, 7, -1, -1, -1, 1},
        {"leg_18", 7, {0}, -1, -1, -1, -1, 1},
        {0},
    };
    CUSTOMISECATEGORY g_unk00643600[CUSTOM_CATEGORIES] = {
        {g_unk00641d28, "hat_hair", 1, -1, 1}, {g_unk00641ff8, "head", 1, -1},          {g_unk006424d0, "cape", 0, 3, 2},
        {g_unk006425e8, "body", 0, 1, 3},      {g_unk00642b60, "arm", 0, 2, 1},         {g_unk00642d40, "hand", 0, 4},
        {g_unk00642e80, NULL, 0, 4},           {g_unk00643010, "under_pants", 0, 6, 1}, {g_unk00643308, "leg", 0, 5, 2},
    };
}
float g_unk0064366c = 0.5f;
float g_unk00643670 = 0.0525f;
float g_unk00643674 = 0.06f;
float g_unk00643678 = 0.6f;
float g_unk0064367c = 0.1f;
float g_unk00643680 = 0.42f;
float g_unk00643684 = 0.16f;

static int Customise_FindLetter(char character) {
    int letter;

    for (letter = 0; letter < 38; letter++) {
        if (CustomiseLetter[letter] == character) {
            break;
        }
    }
    if (letter >= 38) {
        letter = 0;
    }
    return letter;
}

extern "C" void FinishWeirdoNames(int which) {
    int length;

    if (which != 1) {
        NuStrUpr(Game.weirdo_names[0], Game.weirdo_names[0]);
        for (length = NuStrLen(Game.weirdo_names[0]); length < 15; length++) {
            Game.weirdo_names[0][length] = ' ';
        }
        Game.weirdo_names[0][15] = '\0';
    }
    if (which != 0) {
        NuStrUpr(Game.weirdo_names[1], Game.weirdo_names[1]);
        for (length = NuStrLen(Game.weirdo_names[1]); length < 15; length++) {
            Game.weirdo_names[1][length] = ' ';
        }
        Game.weirdo_names[1][15] = '\0';
    }
}

static void UpdateCustomPieceAnim(CUSTOMPIECEANIM *anim, u16 minimum, u16 maximum) {
    float difference;

    if (anim->elapsed < anim->duration) {
        anim->elapsed += FRAMETIME;
        if (anim->elapsed >= anim->duration) {
            anim->elapsed = anim->duration;
            anim->hold_time = (float)(0.5f * (qrand() * (1.0f / 65535.0f))) + 0.5f;
        }
        anim->current_angle = RotDiff(anim->start_angle, anim->target_angle) *
                                  (1.0f - (NU_SIN_LUT((int)(anim->elapsed / anim->duration * 32768.0f + 16384.0f)) + 1.0f) * 0.5f) +
                              anim->start_angle;
    } else {
        anim->hold_time -= FRAMETIME;
        if (anim->hold_time <= 0.0f) {
            anim->start_angle = anim->current_angle;
            difference = RotDiff(minimum, maximum);
            anim->target_angle = difference * (qrand() * (1.0f / 65535.0f)) + minimum;
            anim->elapsed = 0.0f;
            anim->duration = qrand() * (1.0f / 65535.0f) + 1.0f;
        }
    }
}

static void ResetCustomPieceAnim(CUSTOMPIECEANIM *anim) {
    anim->current_angle = 0;
    float amount = qrand();
    amount *= 1.0f / 65535.0f;
    anim->hold_time = 0.5f * (0.5f * amount);
    anim->start_angle = 0;
    anim->target_angle = 0;
    anim->elapsed = 0.0f;
    anim->duration = 0.0f;
}

extern "C" void Customise_InitNames(void) {
    char *name;

    name = TTab[204];
    if (!name) {
        name = "Stranger 1";
    }
    NuStrCpy(g_unk00661e68[0], name);
    TTab[204] = g_unk00661e68[0];
    name = TTab[205];
    if (!name) {
        name = "Stranger 2";
    }
    NuStrCpy(g_unk00661e68[1], name);
    TTab[205] = g_unk00661e68[1];
}

static void Customise_SetNameAndIcon(int index) {
    int best = -1;
    int side;
    int i;
    int id;
    unsigned char *selection = Game.customiser[0];

    for (side = 0; side < 2; side++, selection += 12) {
        int counts[11];

        struct NAMEPART {
            char name[64];
            CUSTOMISEPIECE *piece;
        };

        CUSTOMISEPIECE *first;
        NAMEPART second;
        NAMEPART third;
        CUSTOMISEPIECE *piece;
        char *name;

        if (index != -1 && side != index) {
            continue;
        }
        name = g_unk00661e68[side];
        name[0] = '\0';
        first = NULL;
        third.piece = NULL;
        second.piece = NULL;
        for (i = 0; i < 11; i++) {
            counts[i] = 0;
        }
        for (i = 0; i < CUSTOM_CATEGORIES; i++) {
            if (i == CUSTOM_CATEGORY_HAT && (g_unk00643600[1].pieces[selection[1]].flags & CUSTOM_PIECE_NO_HAT)) {
                continue;
            }
            if (i == CUSTOM_CATEGORY_HEAD && (g_unk00643600[0].pieces[selection[0]].flags & CUSTOM_PIECE_HELMET) &&
                !(g_unk00643600[1].pieces[selection[1]].flags & CUSTOM_PIECE_NO_HAT)) {
                continue;
            }
            piece = &g_unk00643600[i].pieces[selection[i]];
            if (piece->bonus_group != -1) {
                counts[piece->bonus_group] += g_unk00643600[i].name_points;
            }
            if (!first && piece->part_slots[0]) {
                first = piece;
            } else if (!second.piece && piece->part_slots[1]) {
                second.piece = piece;
            } else if (!third.piece && piece->part_slots[2]) {
                third.piece = piece;
            }
        }
        for (i = 0; i < 11; i++) {
            if (counts[i] >= 4 && (best == -1 || counts[i] > counts[best])) {
                best = i;
            }
        }
        if (best == -1 && !first && !second.piece && !third.piece) {
            sprintf(name, "%s %i", TTab[85], side + 1);
        } else if (g_unk0064f714 == 5) {
            if (third.piece) {
                NuStrCat(name, TTab[third.piece->part_slots[2]]);
                if (first || second.piece || best != -1) {
                    NuStrCat(name, " ");
                }
            }
            if (first) {
                NuStrCat(name, TTab[first->part_slots[0]]);
                if (second.piece || best != -1) {
                    NuStrCat(name, " ");
                }
            }
            if (second.piece) {
                NuStrCat(name, TTab[second.piece->part_slots[1]]);
                if (best != -1) {
                    NuStrCat(name, " ");
                }
            }
            if (best != -1) {
                NuStrCat(name, "(");
                NuStrCat(name, g_unk036f7700[best]);
                NuStrCat(name, ")");
            }
        } else if (g_unk0064f714 != 1) {
            if (first) {
                NuStrCat(name, TTab[first->part_slots[0]]);
                if (second.piece || third.piece || best != -1) {
                    NuStrCat(name, " ");
                }
            }
            if (second.piece) {
                NuStrCat(name, TTab[second.piece->part_slots[1]]);
                if (third.piece || best != -1) {
                    NuStrCat(name, " ");
                }
            }
            if (third.piece) {
                NuStrCat(name, TTab[third.piece->part_slots[2]]);
                if (best != -1) {
                    NuStrCat(name, " ");
                }
            }
            if (best != -1) {
                NuStrCat(name, "(");
                NuStrCat(name, g_unk036f7700[best]);
                NuStrCat(name, ")");
            }
        } else {
            if (best != -1) {
                NuStrCat(name, g_unk036f7700[best]);
                if (first || second.piece || third.piece) {
                    NuStrCat(name, " ");
                }
            }
            if (first) {
                NuStrCat(name, TTab[first->part_slots[0]]);
                if (second.piece || third.piece) {
                    NuStrCat(name, " ");
                }
            }
            if (second.piece) {
                NuStrCat(name, TTab[second.piece->part_slots[1]]);
                if (third.piece) {
                    NuStrCat(name, " ");
                }
            }
            if (third.piece) {
                NuStrCat(name, TTab[third.piece->part_slots[2]]);
            }
        }
        id = -1;
        if (!(g_unk00643600[1].pieces[selection[1]].flags & CUSTOM_PIECE_NO_HAT)) {
            id = g_unk00643600[0].pieces[selection[0]].character_id;
            if (id == -1) {
                id = g_unk00643600[0].pieces[selection[0]].icon_character_id;
            }
        }
        if (id == -1) {
            id = g_unk00643600[1].pieces[selection[1]].character_id;
            if (id == -1) {
                id = g_unk00643600[1].pieces[selection[1]].icon_character_id;
            }
        }
        if (id != -1) {
            CDataList[g_unk00641ca0[side]].icon_model = CDataList[id].icon_model;
        } else {
            CDataList[g_unk00641ca0[side]].icon_model = 0x125;
        }
    }
}

static int Customise_PieceAvailable(CUSTOMISEPIECE *piece) {
    int i;

    if (GAMEDEMO) {
        if (piece->flags & CUSTOM_PIECE_NOT_DEMO) {
            return 0;
        }
    } else {
        if ((piece->flags & CUSTOM_PIECE_100_PERCENT) && !Game.unknown_390) {
            return 0;
        }
        if (piece->character_id != -1 && !Collected(piece->character_id)) {
            return 0;
        }
        if (piece->blade_colour != -1) {
            for (i = 0; i < 240; i++) {
                if ((CDataList[i].model_flags & 8) && Collected(i)) {
                    return 1;
                }
            }
            return 0;
        }
    }
    return 1;
}

static int Customise_SelectLeft(int index, int count, int player, int category) {
    int i = 0;
    int found = 0;

    while (!found && i < count) {
        index--;
        if (index < 0) {
            index += count;
        }
        if (Customise_PieceAvailable(&g_unk00643600[category].pieces[index])) {
            found = 1;
        } else {
            i++;
        }
    }
    return index;
}

static int Customise_SelectRight(int index, int count, int player, int category) {
    int i = 0;
    int found = 0;

    while (!found && i < count) {
        index++;
        if (index >= count) {
            index -= count;
        }
        if (Customise_PieceAvailable(&g_unk00643600[category].pieces[index])) {
            found = 1;
        } else {
            i++;
        }
    }
    return index;
}

extern "C" void Customise_Init(void) {
    CUSTOMISEPIECE *piece;
    int i;
    int j;

    g_unk00661f90[0] = Game.weirdo_named[0] ? CUSTOMISE_NAME_OWN : 0;
    g_unk00661f90[1] = Game.weirdo_named[1] ? CUSTOMISE_NAME_OWN : 0;
    for (i = 0; i < CUSTOM_CATEGORIES; i++) {
        g_unk00643600[i].count = 0;
        for (piece = g_unk00643600[i].pieces; piece->name; piece++) {
            if (piece->weapon_model == -1 && NuSpecialFind(WORLD->current_gscn, &piece->special, piece->name, 1)) {
                NuSpecialSetVisibility(&piece->special, 0);
            }
            g_unk00643600[i].count++;
        }
    }
    if (WORLD->customise_spline) {
        for (i = 0; i < 2; i++) {
            g_unk037130c0[i] = ((NUVEC *)WORLD->customise_spline->pts)[i * 2];
            ResetCustomPieceAnim(&g_unk00661fb4[i]);
            ResetCustomPieceAnim(&g_unk00661bec[i]);
            ResetCustomPieceAnim(&g_unk00661f68[i]);
        }
        g_unk00661fe8[0] = qrand();
        g_unk00661fe8[1] = g_unk00661fe8[0] + 0x4000;
        g_unk00661f98[0] = qrand();
        g_unk00661f98[1] = g_unk00661f98[0] + 0x8000;
        g_unk00661fe4[0] = qrand();
        g_unk00661fe4[1] = g_unk00661fe4[0] + 0x8000;
        g_unk00661f9c[0] = qrand();
        g_unk00661f9c[1] = g_unk00661f9c[0] + 0x8000;
    }
    Customise_SetNameAndIcon(-1);
    g_unk00662014 = 0.0f;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < CUSTOM_CATEGORIES; j++) {
            Game.customiser[i][j] = Customise_SelectRight(Game.customiser[i][j] - 1, g_unk00643600[j].count, i, j);
        }
    }
    g_unk00661e60[1] = 0.0f;
    g_unk00661fdc[0] = 0.0f;
    g_unk00661fec[1] = 1.0f;
    g_unk00661fec[0] = 1.0f;
}

extern "C" void Customise_Reset(void) {
    g_unk00661fa8[0] = 0.0f;
    g_unk00661fa8[1] = 0.0f;
}

extern "C" void Customise_Update(void) {
    int yrot = FRAMETIME * 10922.0f;
    int xrot = FRAMETIME * 12379.0f;
    int zrot = FRAMETIME * 10376.0f;
    int bob = FRAMETIME * 20206.0f;
    int i;
    int flags;
    float offset;

    for (i = 0; i < 2; i++) {
        g_unk00661fe8[i] += yrot;
        g_unk00661f98[i] += xrot;
        g_unk00661fe4[i] += zrot;
        g_unk00661f9c[i] += bob;
        UpdateCustomPieceAnim(&g_unk00661fb4[i], 0xd556, 0x2aaa);
        UpdateCustomPieceAnim(&g_unk00661bec[i], 0x1555, 0x4000);
        UpdateCustomPieceAnim(&g_unk00661f68[i], 0xe000, 0x4000);
        flags = g_unk00643600[1].pieces[Game.customiser[i][1]].flags;
        if (flags & CUSTOM_PIECE_NO_HAT) {
            if (flags & CUSTOM_PIECE_BIG_HEAD) {
                if (g_unk00643600[0].pieces[Game.customiser[i][0]].flags & CUSTOM_PIECE_BIG_HAT) {
                    offset = g_unk00641cac[0];
                } else {
                    offset = g_unk00641cac[0] * 0.8f;
                }
            } else {
                if (g_unk00643600[0].pieces[Game.customiser[i][0]].flags & CUSTOM_PIECE_BIG_HAT) {
                    offset = g_unk00641cac[0] * 0.8f;
                } else {
                    offset = g_unk00641cac[0] * 0.6f;
                }
            }
        } else {
            offset = 0.0f;
        }
        g_unk00661ffc[i].y = SeekValF(g_unk00661ffc[i].y, offset, 10.0f);
        g_unk037130e0[i].x = 0.03f * (qrand() * (1.0f / 65535.0f)) - 0.015f;
        g_unk037130e0[i].y = 0.03f * (qrand() * (1.0f / 65535.0f)) - 0.015f;
        g_unk037130e0[i].z = 0.03f * (qrand() * (1.0f / 65535.0f)) - 0.015f;
        g_unk00661fa8[i] += FRAMETIME;
    }
    g_unk00662014 = SeekLinearF(g_unk00662014, GetMenuID() == MENU_CUSTOMISE && !customise_quit ? 1.0f : 0.0f, FRAMETIME * 1.5f);
}

extern "C" void Customise_SetUpCharacterData(void) {
    CHARACTERDATA *data;
    PLAYERCHARACTERCONFIG *config;
    unsigned char *selection;
    int mask;
    int i;
    int j;

    selection = Game.customiser[0];
    for (i = 0; i < 2; i++, selection += 12) {
        data = &CDataList[g_unk00641ca0[i]];
        config = data->game_character;
        mask = 1;
        if (selection[CUSTOM_CATEGORY_CAPE]) {
            mask = 3;
        }
        config->layer_mask_special = mask;
        config->layer_mask = mask;
        config->layer_mask_medium = mask;
        config->layer_mask_low = mask;
        config->layer_mask_dead = mask;
        config->flags = 0;
        data->model_flags &= 3;
        for (j = 0; j < CUSTOM_CATEGORIES; j++) {
            if (j != CUSTOM_CATEGORY_HAT || !(g_unk00643600[1].pieces[selection[1]].flags & CUSTOM_PIECE_NO_HAT)) {
                data->model_flags |= g_unk00643600[j].pieces[selection[j]].model_flags;
            }
            if (data->model_flags & 0x80) {
                data->model_flags |= 0x10000000;
            }
            config->flags |= g_unk00643600[j].pieces[selection[j]].gameplay_flags;
        }
        if (g_unk00643600[1].pieces[selection[1]].flags & CUSTOM_PIECE_NO_HAT) {
            config->flags |= 0x10;
        }
        config->weapon_model = g_unk00643600[CUSTOM_CATEGORY_WEAPON].pieces[selection[CUSTOM_CATEGORY_WEAPON]].weapon_model;
        config->streak_color = g_unk00643600[CUSTOM_CATEGORY_WEAPON].pieces[selection[CUSTOM_CATEGORY_WEAPON]].blade_colour;
    }
    Customise_SetNameAndIcon(-1);
}

extern "C" void Customise_LoadAccessories(APICHARACTERMODELLIST *models) {
    char path[128];
    char name[128];
    CHARACTER_MODEL_LAYERS *model;
    CUSTOMACCESSORY *accessory;
    int side;
    int id;
    int i;
    int j;

    for (; (id = models->model_id) != -1; models++) {
        if (id == g_unk00641ca0[0]) {
            side = 0;
        } else if (id == g_unk00641ca0[1]) {
            side = 1;
        } else {
            continue;
        }
        model = &apicharsys->models[apicharsys->playermodelids[id]];
        accessory = g_unk00661c18[side];
        for (i = 0; i < CUSTOM_CATEGORIES; i++, accessory++) {
            memset(accessory, 0, sizeof(*accessory));
            if (i == CUSTOM_CATEGORY_WEAPON) {
                continue;
            }
            accessory->character_model = model;
            NuStrCpy(name, g_unk00643600[i].pieces[Game.customiser[side][i]].name);
            NuStrCpy(path, "chars\\weirdo\\");
            NuStrCat(path, g_unk00643600[i].name);
            NuStrCat(path, "\\");
            NuStrCat(path, name);
            if (g_unk00643600[i].uses_special) {
                NuStrCat(path, ".gsc");
                accessory->scene = NuGScnRead(&g_unk0066a3ec, g_unk0066a3f0, path);
                if (accessory->scene) {
                    NuSpecialFind(accessory->scene, &accessory->special, name, 1);
                }
            } else if (g_unk00643600[i].material_tag != -1) {
                NuStrCat(path, ".pnt");
                accessory->texture_id = NuTexRead(path, &g_unk0066a3ec, g_unk0066a3f0);
                if (accessory->texture_id) {
                    for (j = 0; j < model->hierarchy->nummtl; j++) {
                        if (model->hierarchy->mtls[j]->special_id == g_unk00643600[i].material_tag) {
                            accessory->material_index = j;
                            accessory->original_texture_id = model->hierarchy->mtls[j]->tid;
                            model->hierarchy->mtls[j]->tid = accessory->texture_id;
                            NuMtlUpdate(model->hierarchy->mtls[j]);
                        }
                    }
                }
            }
        }
    }
}

extern "C" void Customise_DrawAccessories(GAMEOBJECT *obj, NUMTX *matrices) {
    CUSTOMACCESSORY *accessory;
    NUMTX mtx;
    NUMTX reflection;
    int joint;
    int side;
    int i;

    joint = obj->character_data->game_character->helmet_locator;
    if (joint == -1 || !obj->character_model->points_of_interest[joint]) {
        return;
    }
    side = obj->id != g_unk00641ca0[0];
    accessory = g_unk00661c18[side];
    for (i = 0; i < CUSTOM_CATEGORIES; i++, accessory++) {
        if (i == CUSTOM_CATEGORY_WEAPON) {
            continue;
        }
        if (i == CUSTOM_CATEGORY_HAT && ((g_unk00643600[1].pieces[Game.customiser[side][1]].flags & CUSTOM_PIECE_NO_HAT) || obj->helmet)) {
            continue;
        }
        if (!NuSpecialExistsFn(&accessory->special)) {
            continue;
        }
        if (matrices) {
            mtx = matrices[joint];
        } else {
            mtx = obj->player.locator_matrices[joint];
        }
        NuSpecialDrawAt(&accessory->special, &mtx);
        if (obj->reflection_active && MatrixReflection(&mtx, obj->reflection_enabled, obj->reflection_height, &reflection)) {
            NuRndrStartReflectionRender(0);
            NuSpecialDrawAt(&accessory->special, &reflection);
            NuRndrEndReflectionRender();
        }
    }
}

extern "C" void Customise_AddPartAccessories(GAMEOBJECT *obj, int animation, int mode, float scale) {
    CUSTOMACCESSORY *accessory;
    ADDPART params;
    NUVEC momentum;
    int joint;
    int side;
    int i;

    joint = obj->character_data->game_character->helmet_locator;
    if (joint == -1 || !obj->character_model->points_of_interest[joint]) {
        return;
    }
    side = obj->id != g_unk00641ca0[0];
    accessory = g_unk00661c18[side];
    for (i = 0; i < CUSTOM_CATEGORIES; i++, accessory++) {
        if (i == CUSTOM_CATEGORY_WEAPON) {
            continue;
        }
        if (i == CUSTOM_CATEGORY_HAT && (g_unk00643600[1].pieces[Game.customiser[side][1]].flags & CUSTOM_PIECE_NO_HAT)) {
            continue;
        }
        if (!NuSpecialExistsFn(&accessory->special)) {
            continue;
        }
        SetKillPartMom(&momentum);
        momentum.y += scale;
        if (animation != -1) {
            momentum.y += 1.0f;
        }
        params = Default_ADDPART;
        params.mtx = &obj->player.locator_matrices[joint];
        params.mom = &momentum;
        params.radius = 0.1f;
        params.collide_radius = 0.1f;
        params.gravity = -5.0f;
        params.hspecial = &accessory->special;
        params.rtl = &obj->lighting_packet;
        params.flags = mode ? 0x90 : 0x480;
        params.frametime = FRAMETIME;
        params.StopFn = PartStop_Flickerer;
        params.DrawFn = FUN_004b89c0;
        params.ImpactFn = PartImpact_Brick;
        AddPart(&params);
    }
}

extern "C" void Customise_DumpAccessories(void) {
    CUSTOMACCESSORY *accessory;
    int side;
    int i;

    for (side = 0; side < 2; side++) {
        if (apicharsys->playermodelids[g_unk00641ca0[side]] == -1) {
            continue;
        }
        accessory = g_unk00661c18[side];
        for (i = 0; i < CUSTOM_CATEGORIES; i++, accessory++) {
            if (i == CUSTOM_CATEGORY_WEAPON) {
                continue;
            }
            if (accessory->scene) {
                NuGScnRemove(accessory->scene);
                accessory->scene = NULL;
            } else if (accessory->texture_id) {
                int material = accessory->material_index;

                accessory->character_model->hierarchy->mtls[material]->tid = accessory->original_texture_id;
                NuMtlUpdate(accessory->character_model->hierarchy->mtls[material]);
            }
        }
    }
}

extern "C" void Customiser_GetActiveWeirdoIndex(int *index, int *count) {
    if (MapPacket.active_player[0] != 0) {
        if (MapPacket.active_player[1] == 0) {
            *index = 0;
            *count = 1;
            return;
        }
    } else if (MapPacket.active_player[1] != 0) {
        *index = 1;
        *count = 1;
        return;
    }
    *index = 0;
    *count = 2;
}

extern "C" void Customise_DrawNames(void) {
    char letter[2];
    int side;
    int count;
    int i;
    int j;
    int colour;
    int red;
    int green;
    int blue;
    int old_red;
    int old_green;
    int old_blue;
    float gap;
    float x;
    float scale;

    if (g_unk00662014 > 0.0f) {
        Customiser_GetActiveWeirdoIndex(&side, &count);
        if (count == 1 && MapPacket.customise_other_player[side]) {
            side = side == 0;
        }
        for (i = 0; i < count; i++, side++) {
            if (side == 0) {
                red = 0;
                green = 191;
                blue = 255;
            } else {
                red = 127;
                green = 255;
                blue = 0;
            }
            if (g_unk00661f90[side] == CUSTOMISE_NAME_EDIT) {
                gap = g_unk00643670;
                letter[1] = '\0';
                old_red = red;
                old_green = blue;
                old_blue = blue;
                if (Game.options_save.option_000a) {
                    gap = g_unk00643670 * 0.8f;
                }
                x = g_unk037130a0[side].x - gap * 7.0f;
                if (count == 2) {
                    x += side == 0 ? -g_unk00643674 : g_unk00643674;
                }
                for (j = 0; j < 15; j++) {
                    if (j == g_unk00662018[side]) {
                        letter[0] = CustomiseLetter[g_unk00661e58[side]];
                        colour = menu_flash ? 191 : 255;
                        Text3D("\xc2\xac", x, g_unk0064367c - 0.65f, 1.0f, g_unk00643678, g_unk00643678, g_unk00643678, 0, colour, colour,
                               colour);
                        Text3D("\xc2\xa3", x, -0.65f - g_unk0064367c, 1.0f, g_unk00643678, g_unk00643678, g_unk00643678, 0, colour, colour,
                               colour);
                        scale = g_unk00661fec[side];
                        red = 255;
                        green = menu_flash ? 0 : 255;
                        blue = 255;
                    } else {
                        letter[0] = Game.weirdo_names[side][j];
                        red = old_red;
                        green = old_green;
                        blue = old_blue;
                        scale = 1.0f;
                    }
                    Text3D(letter, x, -0.65f, 1.0f, scale * g_unk0064366c, scale * 0.5f, 0.5f, 0, red, green, blue);
                    x += gap;
                }
            } else if (g_unk00661f90[side] == CUSTOMISE_NAME_OWN) {
                SmartTextEx((unsigned char *)Game.weirdo_names[side], g_unk037130a0[side].x, -0.65f, 1.0f, 0.5f, 0.5f, 0.5f, 0, red, green,
                            blue, 0.75f, 2, NULL, 0, g_unk00662014 * 128.0f);
            } else {
                SmartTextEx((unsigned char *)g_unk00661e68[side], g_unk037130a0[side].x, -0.65f, 1.0f, 0.5f, 0.5f, 0.5f, 0, red, green,
                            blue, 0.75f, 2, NULL, 0, g_unk00662014 * 128.0f);
            }
        }
    }
}

/* The menu where the players dress and name their own characters. Returns whether it is to be left. */
extern "C" int Customise_UpdateMenu(MENU *menu) {
    int index;
    int count;
    int player;
    int side;
    int held;
    int pressed;
    int i;

    Customiser_GetActiveWeirdoIndex(&index, &count);
    g_unk00661be8[0] = g_unk00661be8[1] = g_unk00661fb0[0] = g_unk00661fb0[1] = g_unk00661fa0[0] = g_unk00661fa0[1] = g_unk00661fa4[0] =
        g_unk00661fa4[1] = 0;
    for (i = 0; i < 2; i++) {
        g_unk00661e60[i] = g_unk00661f90[i] == CUSTOMISE_NAME_EDIT ? 1.0f : 0.0f;
        g_unk00661fdc[i] = SeekLinearF(g_unk00661fdc[i], g_unk00661e60[i], FRAMETIME * 4.0f);
        g_unk00661fec[i] = SeekLinearF(g_unk00661fec[i], 1.0f, FRAMETIME * 5.0f);
    }
    if (MapPacket.active_player[0] && MapPacket.active_player[1] && g_unk00661f90[0] != CUSTOMISE_NAME_EDIT &&
        g_unk00661f90[1] != CUSTOMISE_NAME_EDIT) {
        for (i = 0; i < 2; i++) {
            if (GamePad[i].buttons_pressed & GAMEPAD_TAG) {
                MapPacket.selected[i] = MapPacket.selected[i] == 0;
            }
            if (MapPacket.selected[0] && MapPacket.selected[1]) {
                return 1;
            }
        }
        return 0;
    }
    if ((MapPacket.active_player[0] && (GamePad[0].buttons_pressed & GAMEPAD_TAG)) ||
        (MapPacket.active_player[1] && (GamePad[1].buttons_pressed & GAMEPAD_TAG))) {
        return 1;
    }
    if (menu->SELECT && count == 1 && g_unk00661f90[0] != CUSTOMISE_NAME_EDIT && g_unk00661f90[1] != CUSTOMISE_NAME_EDIT) {
        MapPacket.customise_other_player[index] = MapPacket.customise_other_player[index] == 0;
        GameCam_Blend(GameCam, 1.0f, 0.0f, 1);
        NewBuzzFrames(Player[index]->player.pad->bound_pad, 1);
        return 0;
    }
    for (player = 0; player < 2; player++) {
        if (!MapPacket.active_player[player]) {
            continue;
        }
        held = GamePad[player].left_held | GamePad[player].buttons_held;
        pressed = GamePad[player].left_pressed | GamePad[player].buttons_pressed;
        side = player;
        if (count == 1 && MapPacket.customise_other_player[player]) {
            side = player == 0;
        }
        if ((pressed & GAMEPAD_ACTION) && g_unk00661f90[side] != CUSTOMISE_NAME_EDIT) {
            NUVEC *position = &g_unk037130c0[side];
            NUVEC offset;
            NUMTX matrix;
            int piece;

            PlaySfx("ToggleChar", position);
            NewBuzzFrames(GamePad[player].bound_pad, 1);
            for (int j = 0; j < CUSTOM_CATEGORIES; j++) {
                int available;

                do {
                    piece = qrand() / (0xffff / g_unk00643600[j].count + 1);
                    available = Customise_PieceAvailable(&g_unk00643600[j].pieces[piece]);
                    // Filler: the test of the piece makes the function exact; nothing shows what the original had here
                } while ((piece >= 0 || !available) && !available);
                Game.customiser[side][j] = piece;
            }
            Customise_SetNameAndIcon(side);
            offset.x = 0.0f;
            offset.y = 0.21f;
            offset.z = 0.0f;
            VuMtxSetRotationZ(&matrix, NU_SIN_LUT(g_unk00661fe4[side]) * 910.0f);
            VuMtxRotateX(&matrix, NU_SIN_LUT(g_unk00661f98[side]) * 910.0f);
            VuMtxRotateY(&matrix, NU_SIN_LUT(g_unk00661fe8[side]) * 10922.0f);
            NuVecMtxRotate(&offset, &offset, &matrix);
            NuVecAdd(&offset, &offset, position);
            AddGameDebris(WORLD->game_debris_sys, 0x78, &offset);
            AddGameDebris(WORLD->game_debris_sys, 0x59, &offset);
        } else if ((g_unk0064f714 && (pressed & GAMEPAD_SPECIAL)) || (!g_unk0064f714 && (pressed & GAMEPAD_TAG))) {
            int old_mode;
            int length;

            PlaySfx("MenuSelect", NULL);
            old_mode = g_unk00661f90[side];
            g_unk00661f90[side]++;
            if (g_unk00661f90[side] == 3) {
                g_unk00661f90[side] = 0;
            }
            if (g_unk00661f90[side] == CUSTOMISE_NAME_EDIT) {
                length = NuStrLen(Game.weirdo_names[side]);
                if (length < 15) {
                    Game.weirdo_names[side][length] = ' ';
                }
                g_unk00661e58[side] = Customise_FindLetter(Game.weirdo_names[side][g_unk00662018[side]]);
                g_unk00661fec[side] = 1.0f;
                Game.weirdo_named[side] = 1;
            } else {
                if (old_mode == CUSTOMISE_NAME_EDIT) {
                    Game.weirdo_names[side][g_unk00662018[side]] = CustomiseLetter[g_unk00661e58[side]];
                    length = 14;
                    while (Game.weirdo_names[side][length] == ' ') {
                        length--;
                    }
                    if (length < 0) {
                        NuStrCpy(Game.weirdo_names[side], TTab[side ? 817 : 816]);
                        FinishWeirdoNames(side);
                    } else {
                        Game.weirdo_names[side][length + 1] = '\0';
                    }
                }
                Game.weirdo_named[side] = 1;
            }
        } else {
            float delay = g_unk00661f90[side] == CUSTOMISE_NAME_EDIT ? 0.1f : 0.25f;
            int category = g_unk00661ff4[side];
            int pieces = g_unk00643600[category].count;
            int old_category = category;
            unsigned char *row = Game.customiser[side];
            int piece = row[category];
            int old_piece = piece;
            int up = pressed & 0x1000;
            int up_held = held & 0x1000;
            int down = pressed & 0x4000;
            int down_held = held & 0x4000;
            int left = pressed & 0x8000;
            int left_held = held & 0x8000;
            int right = pressed & 0x2000;
            int right_held = held & 0x2000;

            if (up && down) {
                up = down = 0;
            }
            if (left && right) {
                left = right = 0;
            }
            if (up_held && down_held) {
                up_held = down_held = 0;
            }
            if (left_held && right_held) {
                left_held = right_held = 0;
            }
            MenuRepeat(&up_held, &up, &g_unk03706280[player], &g_unk037062a4[player], 0.1f, FRAMETIME);
            MenuRepeat(&down_held, &down, &g_unk03706278[player], &g_unk037063c0[player], 0.1f, FRAMETIME);
            MenuRepeat(&left_held, &left, &g_unk037062a8[player], &g_unk03706298[player], delay, FRAMETIME);
            MenuRepeat(&right_held, &right, &g_unk03706268[player], &g_unk03706264[player], delay, FRAMETIME);
            if (g_unk00661f90[side] == CUSTOMISE_NAME_EDIT) {
                int old_cursor = g_unk00662018[side];
                int old_letter = g_unk00661e58[side];

                if (left) {
                    if (g_unk00662018[side] > 0) {
                        Game.weirdo_names[side][g_unk00662018[side]] = CustomiseLetter[g_unk00661e58[side]];
                        g_unk00662018[side]--;
                        g_unk00661e58[side] = Customise_FindLetter(Game.weirdo_names[side][g_unk00662018[side]]);
                    }
                } else if (right) {
                    NuStrLen(Game.weirdo_names[side]);
                    if (g_unk00662018[side] < 14) {
                        Game.weirdo_names[side][g_unk00662018[side]] = CustomiseLetter[g_unk00661e58[side]];
                        g_unk00662018[side]++;
                        g_unk00661e58[side] = Customise_FindLetter(Game.weirdo_names[side][g_unk00662018[side]]);
                    }
                } else if (up) {
                    g_unk00661e58[side]++;
                    if (g_unk00661e58[side] == 38) {
                        g_unk00661e58[side] = 0;
                    }
                } else if (down) {
                    g_unk00661e58[side]--;
                    if (g_unk00661e58[side] == -1) {
                        g_unk00661e58[side] = 37;
                    }
                }
                if (g_unk00662018[side] != old_cursor || g_unk00661e58[side] != old_letter) {
                    PlaySfx("MenuMove", NULL);
                    g_unk00661fec[side] = 1.5f;
                }
            } else {
                if (up_held && category > 0) {
                    g_unk00661fb0[player] = 1;
                } else if (down_held && category < CUSTOM_CATEGORIES - 1) {
                    g_unk00661be8[player] = 1;
                }
                if (left_held) {
                    g_unk00661fa4[player] = 1;
                } else if (right_held) {
                    g_unk00661fa0[player] = 1;
                }
                if (up) {
                    if (category > 0) {
                        category--;
                    }
                } else if (down) {
                    if (category < CUSTOM_CATEGORIES - 1) {
                        category++;
                    }
                } else if (left) {
                    piece = Customise_SelectLeft(piece, pieces, side, category);
                } else if (right) {
                    piece = Customise_SelectRight(piece, pieces, side, category);
                }
                Game.customiser[side][old_category] = piece;
                g_unk00661ff4[side] = category;
                if (piece != old_piece || category != old_category) {
                    PlaySfx("MenuMove", NULL);
                    g_unk00661fa8[side] = 0.0f;
                }
                if (piece != old_piece) {
                    Customise_SetNameAndIcon(side);
                }
            }
        }
    }
    return 0;
}

extern "C" void Customise_Draw3D(void) {
    int side;
    int count;
    int preview;
    NUMTX mtx;
    NUMTX hand;
    NUMTX rot;
    RTLDATA lights;
    NUVEC scale;
    float arms_scale;
    unsigned char *selection;
    CUSTOMISEPIECE *piece;
    NUHSPECIAL *special;
    int selected;
    int flash;
    int i;
    int j;
    int blade;

    if (!WORLD->customise_spline) {
        return;
    }
    Customiser_GetActiveWeirdoIndex(&side, &count);
    preview = -1;
    if (count == 1) {
        preview = MapPacket.customise_other_player[side] ? side == 0 : side;
    }
    arms_scale = 1.0f;
    selection = Game.customiser[0];
    for (i = 0; i < 2; i++, selection += 12) {
        rtlResetEx(&lights, 1);
        rtlApplySetScale(WORLD->rtl_set, &lights, &g_unk037130c0[i], NULL, -1, 1.0f);
        VuMtxSetRotationZ(&rot, NU_SIN_LUT(g_unk00661fe4[i]) * 910.0f);
        VuMtxRotateX(&rot, NU_SIN_LUT(g_unk00661f98[i]) * 910.0f);
        VuMtxRotateY(&rot, NU_SIN_LUT(g_unk00661fe8[i]) * 10922.0f);
        selected = g_unk00661ff4[i];
        for (j = 0; j < CUSTOM_CATEGORIES; j++) {
            piece = &g_unk00643600[j].pieces[selection[j]];
            flash = 0;
            if (GetMenuID() == MENU_CUSTOMISE && !customise_quit && j == selected && (count == 2 || i == preview)) {
                if (NuFmod(g_unk00661fa8[i], 0.3f) < 0.1f) {
                    flash = 1;
                }
            } else if (j == CUSTOM_CATEGORY_HAT) {
                if (!NuStrICmp(piece->name, "no_hat")) {
                    continue;
                }
            } else if (j == CUSTOM_CATEGORY_CAPE) {
                if (!NuStrICmp(piece->name, "cape_00")) {
                    continue;
                }
            }
            SetLights_RTLDATA(&lights, flash ? 3.0f : 1.0f);
            if (j == CUSTOM_CATEGORY_WEAPON) {
                if (piece->weapon_model == -1 || !WORLD->level_objects[piece->weapon_model].active) {
                    continue;
                }
                VuMtxCopy(&mtx, &hand);
                NuMtxPreTranslate(&mtx, &g_unk00641ccc);
                NuMtxPreRotateX(&mtx, g_unk00641cd8 * 65536 / 360);
                if (g_unk00661fa8[i] < 0.2f) {
                    if (flash) {
                        scale.x = scale.y = scale.z = (1.0f - g_unk00661fa8[i] * 5.0f) * 0.3f + 1.0f;
                        NuMtxPreScale(&mtx, &scale);
                    } else if (selected == 5) {
                        scale.x = scale.y = scale.z = 1.0f / arms_scale;
                        NuMtxPreScale(&mtx, &scale);
                    }
                }
                NuSpecialDrawAt(&WORLD->level_objects[piece->weapon_model].special, &mtx);
                if (piece->blade_colour == -1) {
                    continue;
                }
                if (&WORLD->level_objects[11].special) {
                    NuSpecialDrawAt(&WORLD->level_objects[11].special, &mtx);
                }
                blade = piece->weapon_model + 1;
                if (&WORLD->level_objects[blade].special) {
                    NuSpecialDrawAt(&WORLD->level_objects[blade].special, &mtx);
                    if (flash) {
                        NuVecAdd((NUVEC *)&mtx._30, (NUVEC *)&mtx._30, &g_unk037130e0[i]);
                        NuSpecialDrawAt(&WORLD->level_objects[blade].special, &mtx);
                    }
                }
                continue;
            }
            special = &piece->special;
            if (!NuSpecialExistsFn(special)) {
                continue;
            }
            if (j == CUSTOM_CATEGORY_HAT) {
                NuMtxSetTranslation(&mtx, &g_unk00661ffc[i]);
                NuMtxMul(&mtx, &mtx, &rot);
            } else if (j == 4 || j == 5) {
                NuMtxSetTranslation(&mtx, &g_unk00641cb4);
                NuMtxMul(&mtx, &mtx, &rot);
            } else if (j == 8) {
                NuMtxSetTranslation(&mtx, &g_unk00641cc0);
                NuMtxMul(&mtx, &mtx, &rot);
            } else {
                mtx = rot;
            }
            NuMtxTranslate(&mtx, &g_unk037130c0[i]);
            mtx._31 += NU_SIN_LUT(g_unk00661f9c[i]) * 0.025f;
            if (j == CUSTOM_CATEGORY_HEAD || j == CUSTOM_CATEGORY_HAT) {
                NuMtxPreRotateY(&mtx, g_unk00661fb4[i].current_angle);
            } else if (j == CUSTOM_CATEGORY_CAPE) {
                NuMtxPreRotateY(&mtx, RotDiff(0, g_unk00661fb4[i].current_angle) / 2);
            } else if (j == 4 || j == 5) {
                NuMtxPreRotateX(&mtx, g_unk00661bec[i].current_angle);
            } else if (j == 8) {
                NuMtxPreRotateX(&mtx, g_unk00661f68[i].current_angle);
            }
            if (g_unk00661fa8[i] < 0.2f && (flash || (j == CUSTOM_CATEGORY_HAT && selected == CUSTOM_CATEGORY_HEAD))) {
                scale.x = scale.z = (1.0f - g_unk00661fa8[i] * 5.0f) * 0.3f + 1.0f;
                if (j == 4 || j == 5) {
                    scale.y = scale.z;
                    if (flash) {
                        arms_scale = scale.y;
                    }
                } else {
                    scale.y = 1.0f;
                }
                NuMtxPreScale(&mtx, &scale);
            }
            NuSpecialDrawAt(special, &mtx);
            if (j == 4) {
                scale.x = -1.0f;
                scale.y = scale.z = 1.0f;
                NuMtxPreScale(&mtx, &scale);
                NuSpecialDrawAt(special, &mtx);
            } else if (j == 5) {
                hand = mtx;
            }
        }
    }
    SetLevelLights(1.0f);
}

/* The icons of the players, what their buttons do and the arrows round the name. */
extern "C" void Customise_MenuDrawPanel(void) {
    int index;
    int count;
    int other[2];
    int alternate[2];
    int select[2];
    int back[2];
    int side;
    int colour;
    int i;
    float alpha;
    float size;
    float x;
    float y;

    Customiser_GetActiveWeirdoIndex(&index, &count);
    alpha = MapPacket.active_player[0] ? 1.0f : DROPINALPHA;
    DrawPlayerIcon(MapPacket.player_model[0], -ICONX, STATSPOSY, 0.0f, ICONSIZE, 0x1c7, alpha, alpha, 1);
    alpha = MapPacket.active_player[1] ? 1.0f : DROPINALPHA;
    DrawPlayerIcon(MapPacket.player_model[1], ICONX, STATSPOSY, 0.0f, ICONSIZE, 0x1c5, alpha, alpha, 1);
    select[0] = select[1] = count == 1 ? 0x51 : -1;
    other[0] = other[1] = 0x53;
    alternate[0] = alternate[1] = -1;
    if (GAMEDEMO) {
        if (MapPacket.active_player[0] && MapPacket.active_player[1]) {
            for (i = 0; i < 2; i++) {
                if (MapPacket.selected[i]) {
                    select[i] = -1;
                    other[i] = -1;
                    back[i] = 0x2d8;
                } else {
                    back[i] = 0x56;
                }
            }
        } else {
            back[0] = back[1] = 0x2ca;
        }
    } else {
        for (i = 0; i < 2; i++) {
            if (count == 1 && MapPacket.customise_other_player[i]) {
                side = i == 0;
            } else {
                side = i;
            }
            if (g_unk00661f90[side] == CUSTOMISE_NAME_EDIT) {
                select[i] = other[i] = back[i] = -1;
                alternate[i] = 0x14e;
            } else if (g_unk00661f90[side] == 0) {
                alternate[i] = 0x14d;
            } else {
                alternate[i] = 0x14f;
            }
            if (g_unk00661fdc[side] > 0.0f && MapPacket.active_player[i]) {
                x = (g_unk037130a0[side].x + 1.0f) * 0.5f;
                if (count == 2) {
                    x += side == 0 ? -(g_unk00643674 * 0.5f) : g_unk00643674 * 0.5f;
                }
                size = g_unk00643680;
                if (g_unk03710b2e) {
                    size = g_unk00643680 * 0.8f;
                }
                NuRndrRect2di((int)((x - size * 0.5f) * 10240.0f), (int)((0.825f - g_unk00643684 * 0.5f) * 3584.0f), (int)(size * 10240.0f),
                              (int)(g_unk00643684 * 3584.0f), (int)(g_unk00661fdc[side] * 96.0f) << 24, ScreenFadeMtl);
            }
            back[i] = -1;
            if (g_unk00661f90[0] != CUSTOMISE_NAME_EDIT && g_unk00661f90[1] != CUSTOMISE_NAME_EDIT) {
                back[i] = customise_changed ? 0x52 : 0x2c5;
            }
        }
    }
    DrawPlayerIconPrompts(MapPacket.active_player[0], select[0], 1.0f, other[0], back[0], alternate[0], MapPacket.active_player[1],
                          select[1], 1.0f, other[1], back[1], alternate[1]);
    colour = menu_flash ? 0xbf : 0xff;
    x = -ICONX;
    for (i = 0; i < 2; i++, x += ICONX * 2.0f) {
        if (count == 1 && MapPacket.customise_other_player[i]) {
            side = i == 0;
        } else {
            side = i;
        }
        if (MapPacket.active_player[i] && g_unk00661f90[side] != CUSTOMISE_NAME_EDIT) {
            y = STATSPOSY - 0.225f;
            Text3D("<", x - 0.05f - (g_unk00661fa4[i] ? 0.05f * 0.3f : 0.0f), y, 1.0f, 0.5f, 0.5f, 0.5f, 0, colour, colour, colour);
            Text3D(">", x + (g_unk00661fa0[i] ? 0.05f * 0.3f : 0.0f) + 0.05f, y, 1.0f, 0.5f, 0.5f, 0.5f, 0, colour, colour, colour);
            Text3DEx((unsigned char *)"\xc2\xac", x, y - -0.07f - (g_unk00661fb0[i] ? -0.07f * 0.3f : 0.0f), 1.0f, 0.5f, 0.5f, 0.5f, 0,
                     colour, colour, colour, g_unk00661ff4[side] > 0 ? 0x80 : 0x20);
            Text3DEx((unsigned char *)"\xc2\xa3", x, y + (g_unk00661be8[i] ? -0.07f * 0.3f : 0.0f) - 0.07f, 1.0f, 0.5f, 0.5f, 0.5f, 0,
                     colour, colour, colour, g_unk00661ff4[side] < 8 ? 0x80 : 0x20);
            SmartTextEx((unsigned char *)TTab[0x2d6], x, STATSPOSY - 0.375f, 1.0f, 0.3f, 0.3f, 0.3f, 0, colour, colour, colour, 0.15f, 1,
                        NULL, 0, 0x80);
        }
    }
}
