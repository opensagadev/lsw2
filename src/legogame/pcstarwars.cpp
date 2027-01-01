// from saga-pc src/legogame/pcbatman.cpp
#include "legogame/pcstarwars.h"

#include "legoapi/areas.h"
#include "legoapi/gameobject.h"
#include "legoapi/text.h"
#include "legoapi/world.h"
#include "legoapi/gamepads.h"
#include "legogame/creature.h"
#include "legogame/game.h"

#include "nu2api/nu3d/d3d9_api.h"

extern "C" {
#include "gameapi/gui/gamemenu/nuconfig.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nucore/bgproc.h"
#include "nu2api/nucore/nustring.h"
#include "legoapi/text.h"
#include <string.h>

    extern WORLDINFO *LWORLD;
    extern GAMEOBJECT *player;
    extern int next_level;
    extern volatile int waiting_for_level;    // shared with the thread that loads levels; saga-pc declares it so
    extern volatile int level_already_loaded; // shared with the thread that loads levels; saga-pc declares it so
    extern int casting_shadowmap;
    extern int g_unk0064f714;
    extern int g_unk00684fd8;
    extern int g_unk00684fdc;
    extern int g_unk00684fe0;
    extern int PcMousePlayer;
    void PCResetDevice(void);
    int ResetWorldInfo(WORLDINFO *world, int level);
    void LoadWorldInfo(WORLDINFO *world);
    void FUN_0055f420(void);
    int NuRndrShadowsEnabled(void);
    void FUN_0055fd50(int unknown, float x, float y, float z);
    void FUN_0055fea0(int unknown);
    void FUN_0055f530(int unknown);
    void NudxTx_GetTextureSurface(void *texture, int level, void **surface);
    void PCCopyBackBuffer(void *surface);
    void PCSetConfigValue(int index, int value);

    /* What the input code shows. */
    extern char *(*menunames)[2];
    extern char *(*g_unk0066a980)[2];
    extern char *g_unk00651cd8;
    extern char *PcCtlLabel;
    extern char **PcCtlNames2;
    extern char *g_unk03739a88;
    extern char **PcMouseKeyNames;
    extern char **PcPadKeyNames;
    extern char **PcCtlNames1;
    extern char *g_unk03739d00;
    extern char *g_unk03739d08;
    extern char *g_unk03739d0c;
    extern char *g_unk03739d10;
    extern char **TextInputKeyNames;
    extern char **g_unk03739d1c;
    extern char *g_unk03739d2c;
    extern char *g_unk03739d30;
    extern char *g_unk03739d3c;
    extern char *g_unk03739d40;
    int PCGetConfigValue(int index);
}

void DrawGameObjects(void);

char *g_unk0064e2d4 = "LEGO_DATA";
int g_unk0064e2d8 = 100;
int g_unk0064e2dc = 1;
int g_unk0064e2e0 = 1310720;
extern "C" {
    char *g_unk0064e2e4 = "stuff\\pc_bits.gsc";
    int g_unk0064e2e8 = 1;
    int g_unk0064e2ec = 83886080;
    int g_unk0064e2f0 = 13631488;
}
char *g_unk0064e2f4[5] = {"Translate", "Translate", "Translate", "Translate", "Translate"};
char *g_unk0064e308[4] = {"J1 SLD1LOW", "J1 SLD1HIGH", "J1 SLD2LOW", "J1 SLD2HIGH"};
static char *g_unk0066ad08[24];
static char *g_unk0066ad68[64];
static char *g_unk0066ae68[3];
static char *g_unk0066ae74[6];
static char g_unk0066ae90[0x400];
static char *g_unk0066b290[24];

extern "C" void WorldInfo_StreamLevel(BGPROCINFO *info) {
    PCResetDevice();
    if (LWORLD == WORLD && (Area == -1 || !(AData[Area].flags & 8))) {
        LWORLD = LWORLD == &WorldInfo[0] ? &WorldInfo[1] : &WorldInfo[0];
    }
    if (ResetWorldInfo(LWORLD, next_level) != 0) {
        waiting_for_level = next_level;
        LoadWorldInfo(LWORLD);
    }
    waiting_for_level = -1;
    if (LWORLD->loaded != 0) {
        level_already_loaded = next_level;
    }
}

extern "C" int ExpandButtonString(char *name, char *output) {
    if (NuStrICmp(name, "[TAG]") == 0 || NuStrICmp(name, "[TRIANGLE]") == 0 || NuStrICmp(name, "[T]") == 0) {
        NuStrCpy(output, GetButtonIconString(8, TTab[0x330], TTab[0x331]));
        return 1;
    } else if (NuStrICmp(name, "[ACTION]") == 0 || NuStrICmp(name, "[SQUARE]") == 0 || NuStrICmp(name, "[S]") == 0) {
        NuStrCpy(output, GetButtonIconString(11, TTab[0x330], TTab[0x331]));
        return 1;
    } else if (NuStrICmp(name, "[SPECIAL]") == 0 || NuStrICmp(name, "[CIRCLE]") == 0 || NuStrICmp(name, "[O]") == 0) {
        NuStrCpy(output, GetButtonIconString(9, TTab[0x330], TTab[0x331]));
        return 1;
    } else if (NuStrICmp(name, "[JUMP]") == 0 || NuStrICmp(name, "[CROSS]") == 0 || NuStrICmp(name, "[X]") == 0) {
        NuStrCpy(output, GetButtonIconString(10, TTab[0x330], TTab[0x331]));
        return 1;
    } else if (NuStrICmp(name, "[TOGGLELEFT]") == 0) {
        NuStrCpy(output, GetButtonIconString(16, TTab[0x330], TTab[0x331]));
        return 1;
    } else if (NuStrICmp(name, "[TOGGLERIGHT]") == 0) {
        NuStrCpy(output, GetButtonIconString(18, TTab[0x330], TTab[0x331]));
        return 1;
    }
    return 0;
}

extern "C" void process_shadowmap_casting(void) {
    FUN_0055f420();
    if (NuRndrShadowsEnabled() && player != NULL) {
        FUN_0055fd50(1, player->position.x, player->position.y + 1.5f, player->position.z);
        FUN_0055fea0(0);
        casting_shadowmap = 1;
        DrawGameObjects();
        casting_shadowmap = 0;
        NuRndrEndScene();
        FUN_0055f530(0);
        NuRndrBeginScene(1);
    }
}

extern "C" void InitMenuButtons(void) {
    if (g_unk0064f714 == 0) {
        GAMEPAD_MENUSELECT = 0x20;
        GAMEPAD_MENUCANCEL = 0x10;
    } else {
        GAMEPAD_MENUSELECT = 0x40;
        GAMEPAD_MENUCANCEL = 0x130;
    }
}

extern "C" void NudxTx_CopyBackBuffer0(int texture) {
    IDirect3DSurface9 *surface;

    NudxTx_GetTextureSurface(NuTexGetD3DTexture(texture), 0, (void **)&surface);
    PCCopyBackBuffer(surface);
    surface->Release();
}

extern "C" void SetMasterConfigData(void) {
    int rumble;

    PCSetConfigValue(6, Game.options_save.sound_volume);
    PCSetConfigValue(5, Game.options_save.music_volume);
    PCSetConfigValue(16, Game.options_save.music_enabled);
    PCSetConfigValue(4, Game.options_save.master_volume);
    PCSetConfigValue(18, Game.options_save.option_000a);
    ((unsigned char *)&rumble)[0] = Game.options_save.rumble_1;
    ((unsigned char *)&rumble)[1] = Game.options_save.rumble_2;
    ((unsigned char *)&rumble)[2] = 0;
    ((unsigned char *)&rumble)[3] = 0;
    PCSetConfigValue(17, rumble);
    PCSetConfigValue(7, PcMousePlayer);
}

extern "C" void GetMasterConfigData(void) {
    int rumble;

    Game.options_save.sound_volume = PCGetConfigValue(6);
    Game.options_save.music_volume = PCGetConfigValue(5);
    Game.options_save.music_enabled = PCGetConfigValue(16);
    Game.options_save.master_volume = PCGetConfigValue(4);
    Game.options_save.option_000a = PCGetConfigValue(18);
    g_unk00684fd8 = Game.options_save.option_000a;
    g_unk00684fe0 = PCGetConfigValue(9);
    g_unk00684fdc = g_unk00684fd8;
    rumble = PCGetConfigValue(17);
    Game.options_save.rumble_1 = ((unsigned char *)&rumble)[0];
    Game.options_save.rumble_2 = ((unsigned char *)&rumble)[1];
    PcMousePlayer = PCGetConfigValue(7);
}

extern "C" void InitAPISTrings(void) {
    char *name = g_unk0066ae90;
    int i;
    g_unk03739d3c = TTab[1217];
    g_unk03739d40 = TTab[1216];
    g_unk03739d08 = TTab[1250];
    g_unk03739d0c = TTab[1251];
    g_unk03739d30 = g_unk0064e2f4[0];
    g_unk03739d2c = TTab[722];
    g_unk03739a88 = TTab[723];
    g_unk00651cd8 = TTab[723];
    g_unk0066ae68[0] = TTab[1550];
    g_unk0066ae68[1] = TTab[816];
    g_unk0066ae68[2] = TTab[817];
    g_unk03739d1c = g_unk0066ae68;
    PcCtlLabel = TTab[1551];
    g_unk03739d00 = TTab[727];
    g_unk03739d10 = TTab[1552];
    memset(g_unk0066b290, 0, sizeof(g_unk0066b290));
    PcCtlNames1 = g_unk0066b290;
    PcCtlNames1[0] = TTab[1187];
    PcCtlNames1[1] = TTab[1188];
    PcCtlNames1[2] = TTab[1189];
    PcCtlNames1[3] = TTab[1190];
    PcCtlNames1[8] = TTab[1191];
    PcCtlNames1[9] = TTab[1192];
    PcCtlNames1[10] = TTab[1193];
    PcCtlNames1[11] = TTab[1194];
    PcCtlNames1[16] = TTab[1195];
    PcCtlNames1[18] = TTab[1196];
    PcCtlNames1[20] = TTab[1197];
    memset(g_unk0066ad08, 0, sizeof(g_unk0066ad08));
    PcCtlNames2 = g_unk0066ad08;
    PcCtlNames2[0] = TTab[1553];
    PcCtlNames2[1] = TTab[1554];
    PcCtlNames2[2] = TTab[1189];
    PcCtlNames2[3] = TTab[1190];
    PcCtlNames2[8] = TTab[1191];
    PcCtlNames2[9] = TTab[1192];
    PcCtlNames2[10] = TTab[1193];
    PcCtlNames2[11] = TTab[1194];
    PcCtlNames2[16] = TTab[1195];
    PcCtlNames2[18] = TTab[1196];
    PcCtlNames2[20] = TTab[1197];
    PcMouseKeyNames = g_unk0066ad68;
    for (i = 0; i < 12; ++i) {
        PcMouseKeyNames[i] = TTab[1153 + i];
    }
    for (i = 0; i < 4; ++i) {
        PcMouseKeyNames[12 + i] = g_unk0064e308[i];
    }
    for (i = 16; i < 32; ++i) {
        PcMouseKeyNames[i] = TTab[1149 + i];
    }
    for (i = 0; i < 32; ++i) {
        PcMouseKeyNames[32 + i] = name;
        NuStrCpy(name, PcMouseKeyNames[i]);
        name[1] = '2';
        name += NuStrLen(name) + 1;
    }
    PcPadKeyNames = g_unk0066ae74;
    PcPadKeyNames[0] = TTab[1555];
    PcPadKeyNames[1] = TTab[1556];
    PcPadKeyNames[2] = TTab[1557];
    PcPadKeyNames[3] = TTab[1558];
    PcPadKeyNames[4] = TTab[1559];
    PcPadKeyNames[5] = TTab[1560];
    menunames = (char *(*)[2]) & TTab[1561];
    g_unk0066a980 = (char *(*)[2]) & TTab[1567];
    TextInputKeyNames = &TTab[931];
}
