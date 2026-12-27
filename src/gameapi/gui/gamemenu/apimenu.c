// from matohero src/gameapi/gui/gamemenu/apimenu.c
#include "gameapi/gui/gamemenu/apimenu.h"
#include "gameapi/gui/gamemenu/apisave.h"

#include "gameapi/gamelib/audio.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/gamelib/saveload.h"

#include <stdio.h>

void MenuEnterAutoSaveCancel(MENU *menu);
void MenuEnterCardWarning(MENU *menu);
void MenuExitSave(MENU *menu);
void MenuExitLoad(MENU *menu);
void MenuExitCardWarning(MENU *menu);
void Draw_LOADCORRUPT(void);
void Draw_FORMATTINGCOMPLETE(void);
void Draw_DELETECOMPLETE(void);
void Draw_AUTOSAVEWARNING(void);
void MenuUpdateFormatting(MENU *menu);
void MenuUpdateSaving(MENU *menu);
void MenuUpdateAutoSaveWarning(MENU *menu);
void MenuUpdateLoad(MENU *menu);
void MenuUpdateLoading(MENU *menu);
void MenuUpdateCardWarning(MENU *menu);
void MenuDrawSave(MENU *menu);
void MenuDrawLoad(MENU *menu);
void MenuDrawSaveCancel(MENU *menu);
void MenuDrawLoadCancel(MENU *menu);

void PcInput_SetKeyboardUiOverride(int value);

extern int SAVESLOTS;
extern int apisave_609eb4;
extern int apisave_609eb8;
extern int apisave_6c9604;
extern int apisave_617170;
extern int apisave_61716c;
extern int apisave_617174;
extern int apisave_34b72bc;
extern int apisave_6c9540;
extern int apisave_6c956c;
extern float apisave_6c9570;
extern float apisave_6c9574;
extern int memcard_cardchanged;
extern int memcard_autosaveenabled;
extern int memcard_autosavedisabled;

/* The menu state. */
int MenuDisableHeaders;

int GameMenuLevel = -1;

int MenuResult;

int Menu_InSaveFlow;

int Menu_InHeaderSave;

int Menu_LastFlow;

int MENUSFX_MENUSELECT = -1;

int MENUSFX_MENUBACK = -1;

int MENUSFX_MENUNOENTRY = -1;

float MenuAlpha;

int MenuA;

float MENUTOPY = 0.8f;

float MENUBOTY = -0.8f;

char *apiGameName = "Game";

float MENUTEXTSCALE = 0.5f;

float MENUDY = -0.10664f;

static int lastslot;

static int slideleft;

static int slideright;

unsigned char MENUNORMALR = 0xff;

unsigned char MENUNORMALG = 0x7f;

unsigned char MENUNORMALB;

unsigned char MENUHEADERR;

unsigned char MENUHEADERG = 0x7f;

unsigned char MENUHEADERB = 0xff;

char MenuHeader[64];

static int header_r;

static int header_g;

static int header_b;

MENU GameMenu[10];

void PcCtlReadPads(void);
void MenuDrawAutoSaveCancel(MENU *menu);
void MenuDrawAutoSaveWarning(MENU *menu);
void MenuDrawDeleting(MENU *menu);
void MenuDrawFileCorrupt(MENU *menu);
void MenuDrawFormatting(MENU *menu);
void MenuDrawInsertCard(MENU *menu);
void MenuDrawLoadConfirm(MENU *menu);
void MenuDrawLoading(MENU *menu);
void MenuDrawNoData(MENU *menu);
void MenuDrawNoMemoryCard(MENU *menu);
void MenuDrawNotEnoughSpace(MENU *menu);
void MenuDrawSaveConfirm(MENU *menu);
void MenuDrawSaving(MENU *menu);
void MenuEnterAutoSaveWarning(MENU *menu);
void MenuEnterHeaderSave(MENU *menu);
void MenuEnterLoad(MENU *menu);
void MenuEnterSave(MENU *menu);
void MenuEnterSaveConfirm(MENU *menu);
void MenuEnterStartNewGame(MENU *menu);
void MenuUpdateAutoSaveCancel(MENU *menu);
void MenuUpdateDeleting(MENU *menu);
void MenuUpdateDoNotRemoveCard(MENU *menu);
void MenuUpdateFileCorrupt(MENU *menu);
void MenuUpdateFormatConfirm(MENU *menu);
void MenuUpdateInsertCard(MENU *menu);
void MenuUpdateLoadConfirm(MENU *menu);
void MenuUpdateNoData(MENU *menu);
void MenuUpdateNoMemoryCard(MENU *menu);
void MenuUpdateNotEnoughSpace(MENU *menu);
void MenuUpdateSave(MENU *menu);
void MenuUpdateSaveCancel(MENU *menu);
void MenuUpdateSaveConfirm(MENU *menu);
void FUN_0053df20(MENU *menu);
void FUN_0053e210(MENU *menu);
void FUN_0053e2c0(MENU *menu);
void FUN_0053e360(MENU *menu);
void FUN_0053ef00(MENU *menu);
void FUN_0053f450(MENU *menu);
void FUN_0053fa90(MENU *menu);

MENUFNINFO MenuInfo[100] = {
    {1000, MenuEnterSave, MenuDrawSave, MenuUpdateSave, MenuExitSave, -1, -1, 0},
    {1001, 0, (void (*)(MENU *))NuEmptyFolded, MenuUpdateDoNotRemoveCard, 0, -1, -1, 0},
    {1002, (void (*)(MENU *))NuEmptyFolded, MenuDrawInsertCard, MenuUpdateInsertCard, 0, -1, -1, 0},
    {1004, (void (*)(MENU *))NuEmptyFolded, MenuDrawNoMemoryCard, MenuUpdateNoMemoryCard, 0, -1, -1, 0},
    {1003, 0, MenuDrawNotEnoughSpace, MenuUpdateNotEnoughSpace, 0, -1, -1, 0},
    {1005, 0, MenuDrawNoData, MenuUpdateNoData, 0, -1, -1, 0},
    {1006, 0, (void (*)(MENU *))NuEmptyFolded, MenuUpdateFormatConfirm, 0, -1, -1, 0},
    {1007, 0, MenuDrawFormatting, MenuUpdateFormatting, 0, -1, -1, 0},
    {1008, MenuEnterSaveConfirm, MenuDrawSaveConfirm, MenuUpdateSaveConfirm, 0, -1, -1, 0},
    {1009, 0, MenuDrawSaving, MenuUpdateSaving, 0, -1, -1, 0},
    {1010, MenuEnterAutoSaveWarning, MenuDrawAutoSaveWarning, MenuUpdateAutoSaveWarning, 0, -1, -1, 0},
    {1011, MenuEnterAutoSaveCancel, MenuDrawAutoSaveCancel, MenuUpdateAutoSaveCancel, 0, -1, -1, 0},
    {1012, MenuEnterLoad, MenuDrawLoad, MenuUpdateLoad, MenuExitLoad, -1, -1, 0},
    {1013, 0, MenuDrawLoadConfirm, MenuUpdateLoadConfirm, 0, -1, -1, 0},
    {1014, 0, MenuDrawLoading, MenuUpdateLoading, 0, -1, -1, 0},
    {1015, 0, MenuDrawDeleting, MenuUpdateDeleting, 0, -1, -1, 0},
    {1016, 0, MenuDrawSaveCancel, MenuUpdateSaveCancel, 0, -1, -1, 0},
    {1017, 0, MenuDrawLoadCancel, MenuUpdateSaveCancel, 0, -1, -1, 0},
    {1018, MenuEnterCardWarning, MenuDrawInsertCard, MenuUpdateCardWarning, MenuExitCardWarning, -1, -1, 0},
    {1019, 0, MenuDrawFileCorrupt, MenuUpdateFileCorrupt, 0, -1, -1, 0},
    {1020, MenuEnterHeaderSave, 0, 0, 0, -1, -1, 0},
    {1021, MenuEnterStartNewGame, 0, 0, 0, -1, -1, 0},
    {1022, FUN_0053f450, FUN_0053ef00, FUN_0053fa90, 0, -1, -1, 0},
    {1023, 0, FUN_0053df20, FUN_0053e360, 0, -1, -1, 0},
    {1024, 0, FUN_0053e210, FUN_0053e2c0, 0, -1, -1, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
};

char *apitxt_SAVEGAME = "Save Game";

/* The save/load screens' texts, loaded from the TCR string table by LoadTCRStrings (game/main.cpp). */
char *apitxt_YES = "Yes";

char *apitxt_NO = "No";

char *apitxt_OK = "OK";

char *apitxt_CANCEL = "Cancel";

char *apitxt_RETRY = "Retry";

char *apitxt_LOADGAME = "Load Game";

char *apitxt_DELETEGAME = "Delete Game";

char *apitxt_GAMESAVED = "Game Saved";

char *apitxt_GAMELOADED = "Game Loaded";

char *apitxt_DELETING = "Deleting...";

char *apitxt_FORMATTING = "Formatting...";

char *apitxt_CORRUPTLOAD = "Load Corrupted";

char *apitxt_CONFIRMLOAD = "Confirm Load?";

char *apitxt_CONFIRMSAVE = "Confirm Save?";

char *apitxt_CONFIRMOVERWRITE = "Do you wish to overwrite previous Save?";

char *apitxt_GAMESAVING = "Saving game...";

char *apitxt_GAMELOADING = "Loading game...";

char *apitxt_FAILEDTOLOAD = "Failed to Load";

char *apitxt_FAILEDTOSAVE = "Failed to Save";

char *apitxt_FAILEDTOOVERWRITE = "Failed to Overwrite";

char *apitxt_NODATAAVAILABLE = "No %s data present";

char *apitxt_NOTENOUGHSPACE = "Insufficient drive space to save games.";

#define MENU_MEMORY_X(m) (MenuInfo[(m)].memory_x)
#define MENU_MEMORY_Y(m) (MenuInfo[(m)].memory_y)

void MenuInitialiseEx(MENUFNINFO *menu_info, int menu_id_count, int language_count, void (*draw_save_slots_info_fn)(float, float, int, int),
                      int is_fade_enabled, int is_shadow_enabled);
extern void (*drawslotsfn)(float x, float y, int highlight, int slot);

void MenuInitialise(MENUFNINFO *menu_info, int menu_id_count, int language_count, void (*fn)(float x, float y, int highlight, int slot),
                    int is_fade_enabled, int is_shadow_enabled) {
    MenuInitialiseEx(menu_info, menu_id_count, language_count, NULL, is_fade_enabled, is_shadow_enabled);
    if (fn != NULL) {
        drawslotsfn = fn;
    }
}

void MenuReset(void) {
    memset(GameMenu, 0, sizeof(GameMenu));
    GameMenu[0].menu = -1;
    GameMenu[0].sfx = -1;
    GameMenuLevel = 0;
    PcInput_SetKeyboardUiOverride(-1);
}

/* Remembers the cursor position in the menu's type, for those that keep one. */
void MenuSaveMemory(MENU *menu) {
    if (menu->menu != -1) {
        if (MenuInfo[menu->menu].memory_x != -1) {
            MenuInfo[menu->menu].memory_x = menu->x;
        }
        if (MenuInfo[menu->menu].memory_y != -1) {
            MenuInfo[menu->menu].memory_y = menu->y;
        }
    }
}

/* BackupMenu without the enter function of the menu returned to (and, if the level is 0
 * before the call, without doing anything). */
void BackupMenuNoFn(void) {
    MENU *menu;
    MENU *child;

    if (GameMenuLevel != 0) {
        child = &GameMenu[GameMenuLevel];
        if (MenuInfo[child->menu].exitfn != NULL) {
            MenuInfo[child->menu].exitfn(child);
        }
        MenuSaveMemory(child);
        GameMenuLevel--;
        child->menu = -1;
        child->dummy = 0;
        child->post = 0;
        child->pre = 1;
        menu = &GameMenu[GameMenuLevel];
        menu->pre = 1;
        menu->dummy = 1;
        menu->init = 0;
        menu->next_menu = 0;
        menu->menu_time = 0.0f;
        menu->sfx = MENUSFX_MENUBACK;
        if (GameMenuLevel == 0) {
            PcInput_SetKeyboardUiOverride(-1);
        }
        MenuAlpha = 0.0f;
        MenuA = 0;
    }
}

void MenuRepeat(int *key, int *out, float *time, unsigned char *count, float delay, float frametime) {
    if (*key != 0) {
        if (*time > 0.0f) {
            *time = *time - frametime;
            if (*time <= 0.0f) {
                *out = 1;
                *time = delay;
                (*count)++;
            }
        }
    } else {
        *time = 0.5f;
        *count = 0;
    }
}

void DrawMenuHeader(void) {
    if (MenuDisableHeaders == 0) {
        MenuSmartTextEx(MenuHeader, 0.0f, MENUTOPY, 1.0f, MENUTEXTSCALE, MENUTEXTSCALE, MENUTEXTSCALE, 0, header_r, header_g, header_b,
                        1.2f, 1, NULL, 0, MenuA);
    }
}

void MenuEnterSave(MENU *menu) {
    memcard_cardchanged = 0;
    Menu_InSaveFlow = 1;
    Menu_LastFlow = 2;
    if (SAVESLOTS <= 6) {
        menu->x_max = (short)SAVESLOTS - 1;
    } else {
        menu->x_max = (short)apisave_6c9604;
        if (apisave_6c9604 == SAVESLOTS || apisave_617170 < apisave_609eb8) {
            menu->x_max = menu->x_max - 1;
        }
    }
    menu->xscroll = 2;
    lastslot = 0;
    slideleft = 0;
    slideright = 0;
    NuStrCpy(MenuHeader, apitxt_SAVEGAME);
    header_r = MENUHEADERR;
    header_g = MENUHEADERG;
    header_b = MENUHEADERB;
    menu->y_max = 1;
    if (apisave_61716c != 2) {
        NewMenu(0x3ea, -1, -1);
        return;
    }
    if (apisave_34b72bc != 0) {
        NewMenu(0x3fb, -1, -1);
        return;
    }
    if (apisave_617174 == 0) {
        NewMenu(0x3ee, 1, -1);
        return;
    }
    if (saveload_savepresent == 0 && apisave_617170 < apisave_609eb4) {
        NewMenu(0x3eb, -1, -1);
        return;
    }
    if (Menu_InHeaderSave != 0) {
        apisave_6c9540 = -1;
        NewMenu(0x3f0, 1, -1);
    }
}

/* The save and load flow's state: set by the enter functions, read by the screens. */
int MenuLoadOccurred;

int MenuLoadStarted;

int Menu_Overwriteflag;

int MenuCardWarningState;

int MenuASCancelFinished;

int Menu_InLoadFlow;

/* Whether the slot about to be saved already holds a game. */
void MenuEnterSaveConfirm(MENU *menu) {
    int idx;

    if (Menu_InHeaderSave != 0) {
        idx = SAVESLOTS;
    } else {
        idx = apisave_6c9540;
    }
    Menu_Overwriteflag = saveload_slotused[idx] != 0;
}

void MenuEnterAutoSaveWarning(MENU *menu) {
    memcard_autosaveenabled = 1;
    memcard_autosavedisabled = 0;
}

void MenuEnterAutoSaveCancel(MENU *menu) {
    if (MenuASCancelFinished == 0) {
        memcard_autosaveenabled = 0;
        memcard_autosavedisabled = 0;
        menu->y_max = 0;
    }
}

void MenuEnterLoad(MENU *menu) {
    int slots;

    memcard_cardchanged = 0;
    slots = SAVESLOTS;
    if (SAVESLOTS > 6) {
        slots = apisave_6c9604;
    }
    menu->x_max = (short)(slots - 1);
    menu->xscroll = 2;
    menu->y_max = 1;
    lastslot = 0;
    slideleft = 0;
    slideright = 0;
    Menu_InLoadFlow = 1;
    Menu_LastFlow = 3;
    MenuLoadOccurred = 0;
    MenuLoadStarted = 0;
    if (apisave_34b72bc != 0) {
        NewMenu(0x3fb, -1, -1);
        return;
    }
    if (apisave_61716c != 2) {
        NewMenu(0x3ec, -1, -1);
        return;
    }
    if (saveload_savepresent == 0 || apisave_617174 == 0) {
        NewMenu(0x3ed, -1, -1);
    }
}

void MenuEnterHeaderSave(MENU *menu) {
    Menu_InHeaderSave = 1;
    BackupMenuNoFn();
    NewMenu(0x3e8, -1, -1);
}

void MenuEnterStartNewGame(MENU *menu) {
    memcard_autosaveenabled = 0;
    saveload_autosave = -1;
    BackupMenu();
}

void Draw_NOTENOUGHSPACE(void) {
    float scale = MENUTEXTSCALE;
    MenuSmartTextEx(apitxt_NOTENOUGHSPACE, 0.0f, 0.3f, 1.0f, scale, scale, scale, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, 1.5f, 2, NULL,
                    0, MenuA);
}

void Draw_NODATAAVAILABLE(void) {
    char txt[0x400];
    float scale = MENUTEXTSCALE;

    sprintf(txt, apitxt_NODATAAVAILABLE, apiGameName);
    MenuSmartTextEx(txt, 0.0f, -0.4f, 1.0f, scale, scale, scale, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, 1.5f, 3, NULL, 0, MenuA);
}

void Draw_SAVING(void) {
    float scale = MENUTEXTSCALE;
    MenuSmartTextEx(apitxt_GAMESAVING, 0.0f, -0.2f, 1.0f, scale, scale, scale, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, 1.5f, 2, NULL, 0,
                    MenuA);
}

void Draw_SAVED(void) {
    float scale = MENUTEXTSCALE;
    MenuText3DEx(apitxt_GAMESAVED, 0.0f, -0.2f, 1.0f, scale, scale, scale, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, MenuA);
}

void Draw_SAVEFAILED(void) {
    float scale = MENUTEXTSCALE;
    if (Menu_Overwriteflag != 0) {
        MenuSmartTextEx(apitxt_FAILEDTOOVERWRITE, 0.0f, 0.0f, 1.0f, scale, scale, scale, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, 1.5f, 2,
                        NULL, 0, MenuA);
    } else {
        MenuSmartTextEx(apitxt_FAILEDTOSAVE, 0.0f, 0.0f, 1.0f, scale, scale, scale, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, 1.5f, 2, NULL,
                        0, MenuA);
    }
}

void Draw_LOADING(void) {
    float scale = MENUTEXTSCALE;
    MenuSmartTextEx(apitxt_GAMELOADING, 0.0f, -0.4f, 1.0f, scale, scale, scale, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, 1.5f, 2, NULL, 0,
                    MenuA);
}

void Draw_LOADED(void) {
    float scale = MENUTEXTSCALE;
    MenuText3DEx(apitxt_GAMELOADED, 0.0f, -0.5f, 1.0f, scale, scale, scale, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, MenuA);
}

void Draw_LOADFAILED(void) {
    float scale = MENUTEXTSCALE;
    MenuSmartTextEx(apitxt_FAILEDTOLOAD, 0.0f, 0.0f, 1.0f, scale, scale, scale, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, 1.5f, 2, NULL, 0,
                    MenuA);
}

void MenuDrawInsertCard(MENU *menu) {
    char text[16];
}

void MenuDrawNotEnoughSpace(MENU *menu) {
    char text[16];

    Draw_NOTENOUGHSPACE();
}

static __inline void Draw_FORMATTING(void) {
    float scale = MENUTEXTSCALE;

    MenuText3DEx(apitxt_FORMATTING, 0.0f, 0.0f, 1.0f, scale, scale, scale, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, MenuA);
}

static __inline void Draw_FORMATFAILED(void) {
}

static int format_shown;

void MenuDrawFormatting(MENU *menu) {
    if (memcard_formatting == 0 && memcard_formatme == 0 && !(memcard_formatmessage_delay > 0.0f)) {
        if (memcard_formatfailed != 0) {
            if (format_shown == 0) {
                MenuAlpha = 0.0f;
                MenuA = 0;
                format_shown = 1;
            }
            Draw_FORMATFAILED();
        } else {
            if (format_shown == 0) {
                MenuAlpha = 0.0f;
                MenuA = 0;
                format_shown = 1;
            }
            Draw_FORMATTINGCOMPLETE();
        }
    } else {
        format_shown = 0;
        Draw_FORMATTING();
    }
}

static __inline void Draw_DELETING(void) {
    float scale = MENUTEXTSCALE;

    MenuText3DEx(apitxt_DELETING, 0.0f, 0.0f, 1.0f, scale, scale, scale, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, MenuA);
}

static int delete_shown;

void MenuDrawDeleting(MENU *menu) {
    NuStrCpy(MenuHeader, apitxt_DELETEGAME);
    header_r = MENUHEADERR;
    header_g = MENUHEADERG;
    header_b = MENUHEADERB;
    if (memcard_deleteneeded == 0 && memcard_deletestarted == 0 && !(memcard_deletemessage_delay > 0.0f)) {
        if (memcard_deletefailed != 0) {
            if (delete_shown == 0) {
                MenuAlpha = 0.0f;
                MenuA = 0;
                delete_shown = 1;
            }
        } else {
            if (delete_shown == 0) {
                MenuAlpha = 0.0f;
                MenuA = 0;
                delete_shown = 1;
            }
            Draw_DELETECOMPLETE();
        }
    } else {
        delete_shown = 0;
        Draw_DELETING();
    }
}

void MenuDrawFileCorrupt(MENU *menu) {
    char txt[0x400];

    sprintf(txt, apitxt_CORRUPTLOAD);
    if (MenuInfo[GameMenu[GameMenuLevel - 1].menu].id == 0x3f4) {
        MenuSmartTextEx(txt, 0.0f, 0.0f, 1.0f, MENUTEXTSCALE, MENUTEXTSCALE, MENUTEXTSCALE, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, 1.3f,
                        3, NULL, 0, MenuA);
    } else {
        MenuSmartTextEx(txt, 0.0f, 0.25f, 1.0f, MENUTEXTSCALE, MENUTEXTSCALE, MENUTEXTSCALE, 0, MENUNORMALR, MENUNORMALG, MENUNORMALB, 1.3f,
                        3, NULL, 0, MenuA);
    }
}

static int save_shown;

void MenuDrawSaving(MENU *menu) {
    NuStrCpy(MenuHeader, apitxt_SAVEGAME);
    header_r = MENUHEADERR;
    header_g = MENUHEADERG;
    header_b = MENUHEADERB;
    if (memcard_saveneeded == 0 && memcard_savestarted == 0 && !(memcard_savemessage_delay > 0.0f)) {
        if (memcard_savefailed != 0) {
            if (save_shown == 0) {
                MenuAlpha = 0.0f;
                MenuA = 0;
                save_shown = 1;
            }
            Draw_SAVEFAILED();
        } else {
            if (save_shown == 0) {
                MenuAlpha = 0.0f;
                MenuA = 0;
                save_shown = 1;
            }
            Draw_SAVED();
        }
    } else {
        save_shown = 0;
        Draw_SAVING();
    }
}

static int load_shown;

void MenuDrawLoading(MENU *menu) {
    NuStrCpy(MenuHeader, apitxt_LOADGAME);
    header_r = MENUHEADERR;
    header_g = MENUHEADERG;
    header_b = MENUHEADERB;
    if (memcard_loadneeded == 0 && memcard_loadstarted == 0 && !(memcard_loadmessage_delay > 0.0f)) {
        if (memcard_loadfailed != 0) {
            if (load_shown == 0) {
                MenuAlpha = 0.0f;
                MenuA = 0;
                load_shown = 1;
            }
            Draw_LOADFAILED();
        } else if (memcard_loadcorrupt != 0) {
            if (load_shown == 0) {
                MenuAlpha = 0.0f;
                MenuA = 0;
                load_shown = 1;
            }
            Draw_LOADCORRUPT();
        } else {
            if (load_shown == 0) {
                MenuAlpha = 0.0f;
                MenuA = 0;
                load_shown = 1;
            }
            Draw_LOADED();
        }
    } else {
        load_shown = 0;
        Draw_LOADING();
    }
}

void MenuUpdateSave(MENU *menu) {
    int slot;

    if (memcard_cardchanged != 0 || apisave_61716c != 2) {
        MenuEnterSave(menu);
    }
    slot = menu->x - menu->x_min;
    if (menu->SELECT != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
        if (menu->y == 0) {
            if (saveload_slotused[slot] == 0 && apisave_617170 < apisave_609eb8) {
                menu->sfx = MENUSFX_MENUNOENTRY;
                return;
            }
            apisave_6c9540 = slot;
            NewMenu(0x3f0, 1, -1);
            return;
        }
        if (menu->y == menu->y_max) {
            NewMenu(0x3f8, 1, -1);
        }
    } else if (menu->CANCEL != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
        NewMenu(0x3f8, 1, -1);
    }
}

void MenuUpdateDoNotRemoveCard(MENU *menu) {
    if (menu->menu_time > 2.0f && saveload_status == 1) {
        BackupMenu();
    }
}

void MenuUpdateInsertCard(MENU *menu) {
    if (menu->CANCEL != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
        BackupMenuNoFn();
        NewMenu(0x3f8, 1, -1);
    }
    if (menu->SELECT != 0 && menu->y == menu->y_max) {
        menu->sfx = MENUSFX_MENUSELECT;
        BackupMenuNoFn();
        NewMenu(0x3f8, 1, -1);
    }
}

void MenuUpdateNoMemoryCard(MENU *menu) {
    if (menu->SELECT != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
        if (menu->y == 0) {
            BackupMenu();
        } else {
            BackupMenuNoFn();
            NewMenu(0x3f9, 1, -1);
        }
    }
    if (menu->CANCEL != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
        BackupMenuNoFn();
        NewMenu(0x3f9, 1, -1);
    }
}

void MenuUpdateNotEnoughSpace(MENU *menu) {
    if (menu->CANCEL != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
        BackupMenuNoFn();
        NewMenu(0x3f8, 1, -1);
    }
}

void MenuUpdateNoData(MENU *menu) {
    if (menu->SELECT != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
        BackupMenuNoFn();
        BackupMenu();
    }
    if (menu->CANCEL != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
        BackupMenuNoFn();
        BackupMenu();
    }
}

void MenuUpdateFormatConfirm(MENU *menu) {
    if (menu->SELECT != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
        return;
    }
    if (menu->CANCEL != 0 && MenuInfo[GameMenu[GameMenuLevel - 1].menu].id != 0x3fa) {
        menu->sfx = MENUSFX_MENUSELECT;
        if (MenuInfo[GameMenu[GameMenuLevel - 1].menu].id == 0x3e8) {
            BackupMenuNoFn();
            NewMenu(0x3f8, 1, -1);
            return;
        }
        if (MenuInfo[GameMenu[GameMenuLevel - 1].menu].id == 0x3fa) {
            MenuCardWarningState = 3;
            memcard_cardchanged = 0;
            BackupMenuNoFn();
            return;
        }
        BackupMenuNoFn();
        NewMenu(0x3f9, 1, -1);
    }
}

void MenuUpdateFileCorrupt(MENU *menu) {
    if (menu->SELECT != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
    } else if (menu->CANCEL != 0 && MenuInfo[GameMenu[GameMenuLevel - 1].menu].id != 0x3fa) {
        menu->sfx = MENUSFX_MENUSELECT;
    } else {
        return;
    }
    if (MenuInfo[GameMenu[GameMenuLevel - 1].menu].id == 0x3e8) {
        BackupMenuNoFn();
        NewMenu(0x3f8, 1, -1);
        return;
    }
    if (MenuInfo[GameMenu[GameMenuLevel - 1].menu].id == 0x3fa) {
        MenuCardWarningState = 3;
        memcard_cardchanged = 0;
        BackupMenuNoFn();
        return;
    }
    BackupMenuNoFn();
    NewMenu(0x3f9, 1, -1);
}

void MenuUpdateFormatting(MENU *menu) {
    if (memcard_formatme != 0) {
        memcard_formatmessage_delay = 1.5f;
    }
    if (memcard_formatme != 0 || memcard_formatting != 0 || memcard_formatmessage_delay > 0.0f) {
        memcard_formatresult_delay = 1.5f;
        if (memcard_formatme != 0 && memcard_cardchanged != 0) {
            memcard_formatme = 0;
            memcard_formatfailed = 1;
        }
    }
    if (memcard_formatresult_delay <= 0.0f) {
        BackupMenu();
    }
}

void MenuUpdateDeleting(MENU *menu) {
    if (memcard_deleteneeded != 0 || memcard_deletemessage_delay > 0.0f) {
        memcard_deleteresult_delay = 1.5f;
        if (memcard_deleteneeded == 0 || memcard_cardchanged == 0) {
            return;
        }
        memcard_deleteneeded = 0;
        BackupMenuNoFn();
        MenuEnterLoad(&GameMenu[GameMenuLevel]);
    }
    if (memcard_deleteresult_delay <= 0.0f) {
        BackupMenu();
    }
}

void MenuUpdateSaveConfirm(MENU *menu) {
    if (menu->SELECT != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
        if (menu->y == 1) {
            BackupMenu();
            return;
        }
        memcard_saveneeded = 1;
        memcard_savestarted = 0;
        memcard_savefailed = 0;
        BackupMenuNoFn();
        NewMenu(0x3f1, 0, -1);
    } else if (menu->CANCEL != 0) {
        BackupMenu();
        menu->sfx = MENUSFX_MENUSELECT;
    }
}

void MenuUpdateAutoSaveCancel(MENU *menu) {
    if (!(memcard_saveresult_delay > 0.0f)) {
        if (MenuASCancelFinished != 0) {
            MenuResult = 1;
            MenuASCancelFinished = 0;
            BackupMenu();
            return;
        }
        if (memcard_savefailed != 0) {
            NewMenu(0x3e8, -1, -1);
            MenuASCancelFinished = 1;
        }
        if (menu->SELECT != 0 || menu->CANCEL != 0) {
            MenuASCancelFinished = 1;
        }
    }
}

void MenuUpdateLoadConfirm(MENU *menu) {
    if (menu->SELECT != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
        if (menu->y == 1) {
            BackupMenu();
            return;
        }
        MenuLoadStarted = 1;
        memcard_loadneeded = 1;
        memcard_loadstarted = 0;
        memcard_loadfailed = 0;
        memcard_loadcorrupt = 0;
        BackupMenuNoFn();
        NewMenu(0x3f6, 0, -1);
    } else if (menu->CANCEL != 0) {
        menu->sfx = MENUSFX_MENUSELECT;
        BackupMenu();
    }
}

void MenuUpdateSaveCancel(MENU *menu) {
    if (menu->SELECT != 0) {
        if (menu->y == 0) {
            BackupMenuNoFn();
            BackupMenu();
            menu->sfx = MENUSFX_MENUSELECT;
            return;
        }
        BackupMenu();
        menu->sfx = MENUSFX_MENUSELECT;
        return;
    }
    if (menu->CANCEL != 0) {
        BackupMenu();
        menu->sfx = MENUSFX_MENUSELECT;
    }
}

int MenuInMemoryCard(void) {
    if (GameMenuLevel != -1 && MenuInfo[GameMenu[GameMenuLevel].menu].id >= 1000 && MenuInfo[GameMenu[GameMenuLevel].menu].id < 0x401) {
        return 1;
    }
    return 0;
}

/* A menu entry's text, at the menu's current alpha. */
void DrawMenuEntry(MENU *menu, char *txt) {
    DrawMenuEntryEx(menu, txt, MenuA);
}

void MenuDrawNoMemoryCard(MENU *menu) {
    menu->draw_y = MENUBOTY - MENUDY;
    DrawMenuEntryEx(menu, apitxt_RETRY, MenuA);
    DrawMenuEntryEx(menu, apitxt_CANCEL, MenuA);
}

void MenuDrawNoData(MENU *menu) {
    Draw_NODATAAVAILABLE();
    menu->draw_y = MENUBOTY;
    DrawMenuEntryEx(menu, apitxt_CANCEL, MenuA);
}

void MenuDrawSaveConfirm(MENU *menu) {
    NuStrCpy(MenuHeader, apitxt_SAVEGAME);
    header_r = MENUHEADERR;
    header_g = MENUHEADERG;
    header_b = MENUHEADERB;
    if (Menu_Overwriteflag != 0) {
        MenuSmartTextEx(apitxt_CONFIRMOVERWRITE, 0.0f, -0.3f, 1.0f, MENUTEXTSCALE, MENUTEXTSCALE, MENUTEXTSCALE, 0, MENUNORMALR,
                        MENUNORMALG, MENUNORMALB, 1.2f, 2, NULL, 0, MenuA);
    } else {
        MenuSmartTextEx(apitxt_CONFIRMSAVE, 0.0f, -0.3f, 1.0f, MENUTEXTSCALE, MENUTEXTSCALE, MENUTEXTSCALE, 0, MENUNORMALR, MENUNORMALG,
                        MENUNORMALB, 1.2f, 2, NULL, 0, MenuA);
    }
    menu->draw_y = MENUBOTY - MENUDY;
    DrawMenuEntryEx(menu, apitxt_YES, MenuA);
    DrawMenuEntryEx(menu, apitxt_NO, MenuA);
}

void MenuDrawAutoSaveWarning(MENU *menu) {
    Draw_AUTOSAVEWARNING();
    menu->draw_y = MENUBOTY;
    DrawMenuEntryEx(menu, apitxt_OK, MenuA);
}

static int autosavecancel_shown;

void MenuDrawAutoSaveCancel(MENU *menu) {
    if (MenuASCancelFinished == 0) {
        if (memcard_saveresult_delay > 0.0f) {
            autosavecancel_shown = 0;
            Draw_SAVEFAILED();
            return;
        }
        if (autosavecancel_shown == 0) {
            MenuAlpha = 0.0f;
            MenuA = 0;
            autosavecancel_shown = 1;
        }
        menu->draw_y = MENUBOTY;
        DrawMenuEntryEx(menu, apitxt_OK, MenuA);
    }
}

void MenuDrawLoadConfirm(MENU *menu) {
    NuStrCpy(MenuHeader, apitxt_LOADGAME);
    header_r = MENUHEADERR;
    header_g = MENUHEADERG;
    header_b = MENUHEADERB;
    MenuText3DEx(apitxt_CONFIRMLOAD, 0.0f, -0.3f, 1.0f, MENUTEXTSCALE, MENUTEXTSCALE, MENUTEXTSCALE, 0, MENUNORMALR, MENUNORMALG,
                 MENUNORMALB, MenuA);
    menu->draw_y = MENUBOTY - MENUDY;
    DrawMenuEntryEx(menu, apitxt_YES, MenuA);
    DrawMenuEntryEx(menu, apitxt_NO, MenuA);
}
