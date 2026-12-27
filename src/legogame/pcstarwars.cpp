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

    extern WORLDINFO *LWORLD;
    extern GAMEOBJECT *player;
    extern int next_level;
    extern int waiting_for_level;
    extern int level_already_loaded;
    extern int casting_shadowmap;
    extern int g_unk0064f714;
    extern int g_unk0370fd0c;
    extern int g_unk0370e4e4;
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
    int PCGetConfigValue(int index);
}

void DrawGameObjects(void);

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

extern "C" void FUN_004b8410(void) {
    if (g_unk0064f714 == 0) {
        g_unk0370fd0c = 0x20;
        g_unk0370e4e4 = 0x10;
    } else {
        g_unk0370fd0c = 0x40;
        g_unk0370e4e4 = 0x130;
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
    ((unsigned char *)&rumble)[0] = Game.options_save.rumble[0];
    ((unsigned char *)&rumble)[1] = Game.options_save.rumble[1];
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
    Game.options_save.rumble[0] = ((unsigned char *)&rumble)[0];
    Game.options_save.rumble[1] = ((unsigned char *)&rumble)[1];
    PcMousePlayer = PCGetConfigValue(7);
}
