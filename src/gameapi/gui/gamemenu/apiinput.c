// from matohero src/gameapi/gui/gamemenu/apiinput.cpp
#include "gameapi/gui/gamemenu/nuconfig.h"

#include <stdio.h>
#include <string.h>

#include "gameapi/gui/gamemenu/apimenu.h"

#include "gameapi/gui/gamemenu/apilang.h"

/* The control tables the menus show and the text for a control's key (game code
 * between apimenu.c and edsubsys.cpp; no PS2 counterpart, so names are ours).
 */
extern char **TextInputKeyNames;

/* A joystick's state (dinput's DIJOYSTATE: six axes, two sliders, the hats, the
 * buttons) and the part of its capabilities the controls screen reads
 * (DIDEVCAPS::dwAxes). */
typedef struct PADSTATE_s {
    int axis[8];
    unsigned int pov[4];
    unsigned char buttons[32];
} PADSTATE;

typedef struct PADCAPS_s {
    int size;
    int flags;
    int type;
    unsigned int axes;
} PADCAPS;

/* The pad state and capabilities calls (folded: they return 0 on this
 * platform). */
#include "nu2api/nucore/folded.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/nulang.h"
PADSTATE *NuPCReadPadValues(int pad);
PADCAPS *NuPCReadPadCaps(int pad);
struct _DIMOUSESTATE *NuPCReadMouse(void);
void NudxInput_SetUsageFlags(int *used, int count);
void NuSetGameControls(NUCONFIGSETTINGS *table);
const unsigned char *PcInput_GetMouseSample(void);
int PcInput_GetKeyboardOverride(void);
int NuInputIsKeyboardKey(unsigned int key);
void api_pc_runconfigmenu(void);

/* The controls screen's state (names ours). */
NUCONFIGSETTINGS *PcCtlTable1;
NUCONFIGSETTINGS *PcCtlTable2;
char *PcCtlLabel;
char PcCtlBlank2[36] = "                                ";
static int PcCtlPlayer;
static int PcCtlWaiting;
int PcCtlRow[24];
int PcCtlMouseKeyA;
int PcCtlMouseKeyB;
const unsigned char *PcCtlMouse;
PADSTATE *PcCtlPad1;
PADSTATE *PcCtlPad2;
PADCAPS *PcCtlCaps1;
PADCAPS *PcCtlCaps2;
unsigned int PcCtlPadMask1;
unsigned int PcCtlPadMask2;
char *PcCtlOffText;
char *PcCtlOnText;
char **PcCtlPlayerNames;
char *PcCtlAntialiasText;
char *PcCtlEnterText;
char **PcCtlNames1;
char **PcCtlNames2;
char **PcCtlText2;
int PcMousePlayer = 0;
extern char *PcMouseKeyNamesFrench[];
char PcCtlName1[36];
char PcCtlNameBuf2[24][128];
char *PcCtlNamePtrs1[24];
char PcCtlNameBuf1[24][128];
char *PcCtlNamePtrs2[24];
int PcCtlReady;
static int PcCtlMousePlayerSaved = -1;
static int PcCtlOldRow;
static int PcCtlCount = 24;
static PADSTATE *PcCtlOldPad1;
static PADSTATE *PcCtlOldPad2;
unsigned int PcCtlNewMask1;
unsigned int PcCtlNewMask2;
extern int menu_6c9794;
extern int menu_3546c24;
extern int menu_6c9790;
extern int menu_6c978c;
extern unsigned char g_unk00669c70;
void ClearGamePadDB(void);
int NuKeyboard_db(int key);
int FUN_005aa140(void);
void FUN_005aa120(int value);

/* The video screen (pcstarwars.cpp fills in its texts). */
extern int nurndr_pixel_width;
extern int nurndr_pixel_height;
extern int nurndr_pixel_refresh;
extern int pc_mode_count;
extern int g_unk00684fd8;
extern int g_unk00684fdc;
extern int g_unk00684fe0;
extern char *(*menunames)[2];
extern char *(*g_unk0066a980)[2];
extern char *g_unk00651cd8[4];
extern char *g_unk03739a88;
extern char *g_unk03739d00;
extern char *g_unk03739d08;
extern char *g_unk03739d0c;
extern char *g_unk03739d10;
extern char **g_unk03739d1c;
extern char *g_unk03739d2c;
extern char *g_unk03739d30;
extern char *g_unk03739d3c;
extern char *g_unk03739d40;
int PcIsVistaOrLater(void);
void PCGetResolutionEx(int i, int *width, int *height, int *mode_format, int *format, int *refresh);
void PCSetVideoMode(int width, int height, int refresh, int windowed);
int *PCGetConfigTable(void);
int PCGetConfigValue(int index);
void PCSetConfigValue(int index, int value);
int PCGetHwFeature(int feature);
void Set_global_RenderSetting(int feature, int on);
void NuRndrFlush(void);
void FUN_005a7810(int index);
int FUN_005a7830(int index);
int FUN_0059ece0(void);
__declspec(dllimport) unsigned long __stdcall GetTickCount(void);
static int g_unk00651ca8[4] = {10, 11, 14, 15};
static int g_unk00651cb8[4] = {51, 50, 59, 54};
static int g_unk00651cc8[4] = {1, 0, 9, 4};
static int menu_saved_width = 640;
static int menu_saved_height = 480;
static int menu_saved_refresh = 60;
static int g_unk00684f88;
static int g_unk00684f90[16];
static int g_unk00684fe4;
static int g_unk00684ff4;
unsigned int g_unk03739d38;

/* A string copy as the original's inlined loop. */
static __inline void StrCopy(char *dst, char *src) {
    char c;

    do {
        c = *src++;
        *dst++ = c;
    } while (c != '\0');
}

/* The first mode from i on, upwards or downwards, that fits the shape of the screen: 4:3, 16:9 or 16:10. */
int FUN_0053dd40(int i, int shape, int up) {
    int width;
    int height;
    int mode_format;
    int format;
    int refresh;
    int start;

    start = i;
    if (PcIsVistaOrLater() == 0) {
        return i;
    }
    while (1) {
        PCGetResolutionEx(i, &width, &height, &mode_format, &format, &refresh);
        switch (shape) {
            case 0:
                if (width >= 800 && height >= 600) {
                    return i;
                }
                break;
            case 1:
                if (width >= 1280 && height >= 720) {
                    return i;
                }
                break;
            case 2:
                if (width >= 1152 && height >= 720) {
                    return i;
                }
                break;
        }
        if (up != 0) {
            if (i >= pc_mode_count - 1) {
                return start;
            }
            i++;
        } else {
            if (i <= 0) {
                return start;
            }
            i--;
        }
    }
}

/* Switches to mode `index`, or for -1 back to the one before. */
int FUN_0053de10(int index) {
    int width;
    int height;
    int mode_format;
    int format;
    int refresh;
    int shape;
    int *table;

    if (index != -1) {
        menu_saved_width = nurndr_pixel_width;
        menu_saved_height = nurndr_pixel_height;
        menu_saved_refresh = nurndr_pixel_refresh;
        g_unk00684ff4 = g_unk00684fd8;
        PCGetResolutionEx(index, &width, &height, &mode_format, &format, &refresh);
        shape = g_unk00684fdc;
        g_unk00684fd8 = shape;
        FUN_005a7810(g_unk00684fe0);
    } else {
        width = menu_saved_width;
        height = menu_saved_height;
        refresh = menu_saved_refresh;
        shape = g_unk00684ff4;
        g_unk00684fd8 = shape;
        g_unk00684fdc = shape;
        FUN_005a7810(PCGetConfigValue(9));
    }
    PCSetVideoMode(width, height, refresh, 0);
    g_unk00684fd8 = shape;
    menu_3546c24 = 0;
    table = PCGetConfigTable();
    table[0] = width;
    table[1] = height;
    NuRndrFlush();
    SetQFont2D();
    return index;
}

void MenuDrawPCVideo(MENU *menu) {
    char text[128];
    char option[256];
    int width;
    int height;
    int mode_format;
    int format;
    int refresh;
    int i;
    int n;

    switch (g_unk00684fdc) {
        case 1:
            sprintf(text, "%s 16:9", (*g_unk0066a980)[1]);
            break;
        case 2:
            sprintf(text, "%s 16:10", (*g_unk0066a980)[1]);
            break;
        default:
            sprintf(text, (*g_unk0066a980)[0]);
            break;
    }
    DrawMenuEntry(menu, text);
    menu_6c9790 = FUN_0053dd40(menu_6c9790, g_unk00684fdc, 1);
    PCGetResolutionEx(menu_6c9790, &width, &height, &mode_format, &format, &refresh);
    sprintf(text, "%d x %d", width, height);
    DrawMenuEntry(menu, text);
    menu->draw_y -= 0.025f;
    memset(g_unk00684f90, 0, sizeof(g_unk00684f90));
    if (FUN_0059ece0() != -1) {
        sprintf(text, "%s %s", g_unk03739d08, g_unk03739d30);
    } else {
        sprintf(text, "%s %s", g_unk03739d08, g_unk00651cd8[g_unk00684fe0]);
    }
    for (i = 1; i < 4; i++) {
        if (FUN_005a7830(i) == 1) {
            g_unk00684fe4 = 1;
        }
    }
    if (g_unk00684fe4 != 0) {
        DrawMenuEntry(menu, text);
    }
    n = 0;
    for (i = 0; i < 4; i++) {
        if (PCGetHwFeature(g_unk00651cb8[i]) != 0) {
            g_unk00684f90[n] = i;
            if ((*menunames)[i] != NULL) {
                StrCopy(option, (*menunames)[i]);
            }
            strcat(option, " ");
            if (PCGetHwFeature(g_unk00651cc8[i]) == 0) {
                strcat(option, g_unk03739a88);
            } else {
                strcat(option, g_unk03739d2c);
            }
            DrawMenuEntry(menu, option);
            n++;
        }
    }
    g_unk00684f88 = n;
    if (menu_6c9794 == 1) {
        DrawMenuEntry(menu, "Control Configuration");
    }
    if (menu_6c978c == menu_6c9790 && g_unk00684fd8 == g_unk00684fdc && menu_3546c24 == 0 && g_unk00684fe0 == PCGetConfigValue(9)) {
        DrawMenuEntry(menu, g_unk03739d00);
    } else {
        DrawMenuEntry(menu, g_unk03739d10);
    }
}

/* Whether to keep the mode: ten seconds to say yes. */
void MenuDrawPCVideoOK(MENU *menu) {
    char text[128];
    int seconds;

    seconds = 9 - (GetTickCount() - g_unk03739d38) / 1000;
    if (seconds < 0) {
        menu_3546c24 = 0;
        FUN_0053de10(-1);
        BackupMenu();
        BackupMenu();
    }
    sprintf(text, "%s %d", g_unk03739d40, seconds);
    DrawMenuEntry(menu, text);
    DrawMenuEntry(menu, g_unk03739d3c);
}

void MenuUpdatePCVideoOK(MENU *menu) {
    if (menu->SELECT != 0) {
        if (menu->y == 0) {
            FUN_0053de10(-1);
            BackupMenu();
            BackupMenu();
        } else {
            menu_6c978c = menu_6c9790;
            PCSetConfigValue(9, g_unk00684fe0);
            BackupMenu();
            BackupMenu();
        }
    }
}

void MenuCallSystemOptions(int a) {
    menu_6c9794 = a;
    menu_3546c24 = 0;
    menu_6c9790 = menu_6c978c;
    NewMenu(0x3ff, 0, -1);
}

/* Whether a key index is a keyboard key. */

i32 Unk_0053e350(void) {
    return g_unk00684fd8;
}

void MenuUpdatePCVideo(MENU *menu) {
    int first;
    int samples;

    first = 3;
    if (g_unk00684fe4 == 0) {
        first = 2;
    }
    if (menu->y == 1) {
        if (menu->LEFT != 0) {
            if (menu_6c9790 > 0) {
                menu_6c9790--;
            }
            menu_6c9790 = FUN_0053dd40(menu_6c9790, g_unk00684fdc, 0);
        }
        if (menu->RIGHT != 0) {
            if (menu_6c9790 < pc_mode_count - 1) {
                menu_6c9790++;
            }
            menu_6c9790 = FUN_0053dd40(menu_6c9790, g_unk00684fdc, 1);
        }
    }
    if (menu->CANCEL != 0) {
        BackupMenu();
        menu->sfx = GetSfxId("MenuBack");
    }
    if (menu->SELECT != 0) {
        if ((menu->y == g_unk00684f88 + first && menu_6c9794 == 0) || menu->y == g_unk00684f88 + first + 1) {
            if (menu_6c978c == menu_6c9790 && g_unk00684fd8 == g_unk00684fdc && g_unk00684fe0 == PCGetConfigValue(9)) {
                BackupMenu();
            } else {
                menu_3546c24 = 0;
                FUN_0053de10(menu_6c9790);
                g_unk03739d38 = GetTickCount();
                NewMenu(1024, 0, -1);
            }
        } else if (menu->y == g_unk00684f88 + first && menu_6c9794 != 0) {
            api_pc_runconfigmenu();
        } else if (g_unk00684fe4 != 0 && menu->y == 2) {
            samples = g_unk00684fe0;
            do {
                samples = (samples + 1) & 3;
            } while (FUN_005a7830(samples) != 1);
            g_unk00684fe0 = samples;
        } else if (menu->y == 0) {
            g_unk00684fdc++;
            if (g_unk00684fdc > 2) {
                g_unk00684fdc = 0;
            }
        } else if (menu->y != 1) {
            Set_global_RenderSetting(g_unk00651cc8[g_unk00684f90[menu->y - first]],
                                     (PCGetHwFeature(g_unk00651cc8[g_unk00684f90[menu->y - first]]) - 1) & 1);
            PCSetConfigValue(g_unk00651ca8[g_unk00684f90[menu->y - first]], PCGetHwFeature(g_unk00651cc8[g_unk00684f90[menu->y - first]]));
        }
    }
}

int NuInputIsKeyboardKey(unsigned int key) {
    if (key == 0xdd || key == 0xdb || key == 0xdc || key == 0x45 || key == 0x46 || key == 0xb7 || key == 0xc5 || key == 0x3a) {
        return 0;
    }
    if (key >= 2 && key <= 0x3a) {
        return 1;
    }
    if (key >= 0x45 && key <= 0x56) {
        return 1;
    }
    if (key >= 0x9c && key <= 0x9d) {
        return 1;
    }
    if (key >= 0xb3 && key <= 0xdd) {
        return 1;
    }
    return 0;
}

/* The name of a key index: the keyboard's, then the pad's and the mouse's. */
static char *NuInputKeyName(int key) {
    if (key == 0) {
        return PcNoKeyName;
    }
    if (key < 0xee) {
        if (key == 0x56) {
            key = 0x2b;
        }
        return TextInputKeyNames[key];
    }
    if (key < 0xf6) {
        return PcPadKeyNames[key - 0xf0];
    }
    if (key < 0x117) {
        return PcMouseKeyNames[key - 0xf7];
    }
    return PcMouseKeyNames[key - 0xf8];
}

/* Whether a mouse key of the given kind (1: 0xf6-0x117, else 0x117-0x138) is
 * bound to one of the controls in use for a player. */
int PcCtlMouseKeyUsed(int player, int which) {
    int result;
    int lo;
    int hi;
    int *used;
    int *cur;
    int n;
    int off;

    result = 0;
    if (which == 1) {
        lo = 0xf6;
        hi = 0x117;
    } else {
        lo = 0x117;
        hi = 0x138;
    }
    off = player == 1 ? 24 : 0;
    cur = &PcInputCur1.v[off];
    used = &PcControlUsed[off];
    for (n = 0; n < 24; n++) {
        if (*used != 0) {
            if (*cur > lo && *cur < hi) {
                result = 1;
            }
            used++;
            cur++;
        }
    }
    return result;
}

unsigned int PcPadMask(PADSTATE *state, PADCAPS *caps) {
    unsigned int mask;
    unsigned int axes;
    int i;

    mask = 0;
    if (state == NULL) {
        return -1;
    }
    if (caps == NULL) {
        return 0;
    }
    axes = caps->axes;
    if (axes >= 4) {
        if (state->axis[5] < 12000) {
            mask = 0x10;
        }
        if (state->axis[5] > 52000) {
            mask |= 0x20;
        }
        if (state->axis[2] < 12000) {
            mask |= 0x40;
        }
        if (state->axis[2] > 52000) {
            mask |= 0x80;
        }
    } else if (axes >= 2) {
        if (state->axis[1] < 12000) {
            mask = 4;
        }
        if (state->axis[1] > 52000) {
            mask |= 8;
        }
        if (state->axis[0] < 12000) {
            mask |= 1;
        }
        if (state->axis[0] > 52000) {
            mask |= 2;
        }
    }
    if (state->pov[0] == 0) {
        mask |= 0x400;
    }
    if (state->pov[0] == 18000) {
        mask |= 0x800;
    }
    if (state->pov[0] == 27000) {
        mask |= 0x100;
    }
    if (state->pov[0] == 9000) {
        mask |= 0x200;
    }
    if (axes >= 5) {
        if (state->axis[6] < 12000) {
            mask |= 0x1000;
        }
        if (state->axis[6] > 52000) {
            mask |= 0x2000;
        }
    }
    if (axes >= 6) {
        if (state->axis[7] < 12000) {
            mask |= 0x4000;
        }
        if (state->axis[7] > 52000) {
            mask |= 0x8000;
        }
    }
    for (i = 0; i < 16; i++) {
        if (state->buttons[i] > 0) {
            mask |= 1 << (i + 16);
        }
    }
    return mask;
}

int NuInputPadBound(int dev) {
    int i;

    for (i = 0; i < 24; i++) {
        if (PcControlUsed[i] != 0 && PcInputMap[dev][i] > 0xf6) {
            return 1;
        }
    }
    return 0;
}

/* Unbinds whichever other controls (of either table) are bound to the same key
 * as control `index`. */
int PcCtlClearDuplicates(int index) {
    int key;
    int i;
    key = (&PcInputCur1.v[0])[index];
    for (i = 0; i < 48; i++) {
        if (i < 24) {
            if (PcControlUsed[i] == 0) {
                continue;
            }
        } else {
            if (PcControlUsed[i - 24] == 0) {
                continue;
            }
        }
        if (index != i && (&PcInputCur1.v[0])[i] == key) {
            (&PcInputCur1.v[0])[i] = 0;
        }
    }
    return -1;
}

/* The bindings a player's device uses: its pad's when no key flag is set and the
 * pad has a control bound, else the keyboard's. */
NUCONFIGSETTINGS *PcCtlPickTable(int player, int flag0, int flag1) {
    int flag;

    flag = flag0;
    if (player != 0) {
        flag = flag1;
    }
    if (flag == 0 && NuInputPadBound(player) == 1) {
        return (NUCONFIGSETTINGS *)PcInputMap[player];
    }
    return (NUCONFIGSETTINGS *)PcInputMap[player + 2];
}

void PcCtlInitText(char **names1, char **names2, char **padnames) {
    int used[32];
    int i;
    int n;

    if (padnames != NULL) {
        if (padnames[0] != NULL) {
            StrCopy(PcCtlName1, padnames[0]);
        }
        if (padnames[1] != NULL) {
            StrCopy(PcCtlBlank1, padnames[1]);
        }
    }
    switch (NuLanguageGet()) {
        case 2:
            PcPadKeyNames = PcMouseKeyNamesFrench;
            break;
    }
    names1 = PcCtlNames1;
    names2 = PcCtlNames2;
    memset(used, 0, sizeof(used));
    if (names1 != NULL) {
        for (i = 0; i < 24; i++) {
            if (NuLanguageGet() == 8 && i == 9) {
                strcpy(PcCtlNameBuf1[9], "Special");
                PcCtlNamePtrs1[9] = PcCtlNameBuf1[9];
                used[9] = 1;
            } else if (NuLanguageGet() == 8 && i == 10) {
                strcpy(PcCtlNameBuf1[10], "Hop");
                PcCtlNamePtrs1[10] = PcCtlNameBuf1[10];
                used[10] = 1;
            } else if (names1[i] != NULL) {
                StrCopy(PcCtlNameBuf1[i], names1[i]);
                PcCtlNamePtrs1[i] = PcCtlNameBuf1[i];
                used[i] = 1;
            } else {
                strcpy(PcCtlNameBuf1[i], "xx");
                PcCtlNamePtrs1[i] = NULL;
                used[i] = 0;
            }
            if (names2 != NULL) {
                if (i == 2 || i == 3) {
                    strcpy(PcCtlNameBuf2[i], " ");
                    PcCtlNamePtrs2[i] = PcCtlNameBuf2[i];
                } else if (NuLanguageGet() == 8 && i == 9) {
                    strcpy(PcCtlNameBuf2[9], "Special");
                    PcCtlNamePtrs2[9] = PcCtlNameBuf2[9];
                } else if (NuLanguageGet() == 8 && i == 10) {
                    strcpy(PcCtlNameBuf2[10], "Hop");
                    PcCtlNamePtrs2[10] = PcCtlNameBuf2[10];
                } else if (names2[i] != NULL) {
                    StrCopy(PcCtlNameBuf2[i], names2[i]);
                    PcCtlNamePtrs2[i] = PcCtlNameBuf2[i];
                } else {
                    strcpy(PcCtlNameBuf2[i], "xx");
                    PcCtlNamePtrs2[i] = NULL;
                }
            }
        }
    }
    NudxInput_SetUsageFlags(used, 24);
    PcCtlText2 = names2 != NULL ? PcCtlNamePtrs2 : NULL;
    PcControlUsed = (int *)PcCtlNamePtrs1;
    n = 0;
    for (i = 0; i < 24; i++) {
        PcCtlRow[n] = i;
        if (PcControlUsed[i] != 0) {
            n++;
        } else if (names1 != NULL) {
            PcInputMap[5][i] = 0;
            PcInputMap[4][i] = 0;
            PcInputMap[3][i] = 0;
            PcInputMap[2][i] = 0;
            PcInputMap[1][i] = 0;
            PcInputMap[0][i] = 0;
            PcInputDefaults[5][i] = 0;
            PcInputDefaults[4][i] = 0;
            PcInputDefaults[3][i] = 0;
            PcInputDefaults[2][i] = 0;
            PcInputDefaults[1][i] = 0;
            PcInputDefaults[0][i] = 0;
        }
    }
    PcCtlCount = n;
    PcCtlReady = 1;
}

/* A line of the controls screen: DrawMenuEntryEx's text at an x offset from the
 * menu's, which leaves the menu's row and the overrides alone; the colour is
 * the entry colour (the flash colours for the selected row) or, when `entry` is
 * 0, the plain menu colour. */
void MenuDrawControlText(MENU *menu, char *txt, unsigned char alpha, float xoff, int entry) {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    float scale;
    float x;
    float y;

    alpha = alpha > 0x80 ? 0x80 : alpha;
    scale = (menu->scale == 0.0f ? MENUTEXTSCALE : menu->scale) * dme_sy;
    if (menu->backdropVec != NULL) {
        x = xoff + menu->draw_x;
        y = menu->draw_y;
        x = menu->backdropVec->x * menu->backdropScale + x;
        y = menu->backdropVec->y * menu->backdropScale + y;
        Text3DEx2((unsigned char *)txt, x, y, menu->draw_z, dme_sx * scale, scale, scale, 0, 0, 0, 0, alpha >> 2);
    }
    if ((unsigned int)menu->draw_i >= (unsigned int)menu->y_min && (unsigned int)menu->draw_i <= (unsigned int)menu->y_max) {
        if (menu->draw_i == menu->y) {
            if (menu_flash != 0) {
                r = MENUFLASH0R;
                g = MENUFLASH0G;
                b = MENUFLASH0B;
            } else {
                r = MENUFLASH1R;
                g = MENUFLASH1G;
                b = MENUFLASH1B;
            }
        } else {
            if (dme_rgb != 0) {
                r = dme_r;
                g = dme_g;
                b = dme_b;
            } else {
                r = MENUENTRYR;
                g = MENUENTRYG;
                b = MENUENTRYB;
            }
        }
        if (entry == 0) {
            r = MENUENTRYR;
            g = MENUENTRYG;
            b = MENUENTRYB;
            alpha = 0x20;
        }
        if (menu->backdropVec != NULL) {
            Text3DEx((unsigned char *)txt, xoff + menu->draw_x, menu->draw_y, menu->draw_z, dme_sx * scale, scale, scale, 0, r, g, b,
                     alpha);
        } else {
            MenuText3DEx((unsigned char *)txt, xoff + menu->draw_x, menu->draw_y, menu->draw_z, dme_sx * scale, scale, scale, 0, r, g, b,
                         alpha);
        }
    }
}

/* The controls screen: a column of keys for each player. */
void FUN_0053ef00(MENU *menu) {
    char slider[32];
    char text[256];
    int row;
    int i;
    char *name;

    row = menu->y;
    menu->y = 0;
    menu->scale = 0.4f;
    menu->dy = -0.09f;
    menu->draw_y = 0.51f;
    if (PcCtlPlayer == 0) {
        menu->y = 0;
    } else {
        menu->y = -1;
    }
    MenuDrawControlText(menu, g_unk03739d1c[1], 0xff, -0.6f, PcCtlPlayer == 0);
    if (PcCtlPlayer == 1) {
        menu->y = 0;
    } else {
        menu->y = -1;
    }
    MenuDrawControlText(menu, g_unk03739d1c[2], 0xff, 0.6f, PcCtlPlayer == 1);
    menu->y = -1;
    if (row < 11 || (row == 11 && PcMousePlayer == 0)) {
        MENUENTRYR += 0x80;
        MENUENTRYG += 0x40;
        MenuDrawControlText(menu, "< >", 0xff, 0.0f, 1);
        MENUENTRYR -= 0x80;
        MENUENTRYG -= 0x40;
    }
    menu->draw_y -= 0.09f;
    menu->y = row;
    for (i = 0; i < PcCtlCount; i++) {
        if (i > 1 && i < 4 && PcMousePlayer == 1) {
            name = PcCtlBlank2;
        } else if (PcCtlWaiting != 0 && PcCtlPlayer != 1 && i == menu->y) {
            name = ".........";
        } else {
            name = NuInputKeyName(PcCtlTable1->v[PcCtlRow[i]]);
        }
        MenuDrawControlText(menu, name, 0xff, -0.6f, PcCtlPlayer == 0);
        if (i > 1 && i < 4 && PcMousePlayer == 2) {
            name = PcCtlBlank2;
        } else if (PcCtlWaiting != 0 && PcCtlPlayer != 0 && i == menu->y) {
            name = ".........";
        } else {
            name = NuInputKeyName(PcCtlTable2->v[PcCtlRow[i]]);
        }
        MenuDrawControlText(menu, name, 0xff, 0.6f, PcCtlPlayer == 1);
        if (PcCtlPlayer == PcMousePlayer - 1 && PcCtlText2 != NULL) {
            DrawMenuEntry(menu, PcCtlText2[PcCtlRow[i]]);
        } else {
            DrawMenuEntry(menu, ((char **)PcControlUsed)[PcCtlRow[i]]);
        }
    }
    if (PcCtlText2 != NULL) {
        memset(slider, 'I', sizeof(slider));
        slider[FUN_005aa140() - 14] = '\0';
        if (PcMousePlayer == 1) {
            MenuDrawControlText(menu, slider, 0xff, -0.6f, PcCtlPlayer == 0);
        } else {
            MenuDrawControlText(menu, g_unk03739d1c[0], 0xff, -0.6f, PcCtlPlayer == 0);
        }
        if (PcMousePlayer == 2) {
            MenuDrawControlText(menu, slider, 0xff, 0.6f, PcCtlPlayer == 1);
        } else {
            MenuDrawControlText(menu, g_unk03739d1c[0], 0xff, 0.6f, PcCtlPlayer == 1);
        }
        if (PcMousePlayer == PcCtlPlayer + 1 && menu->y == 11) {
            NuStrCpy(text, "< ");
            NuStrCat(text, PcCtlLabel);
            NuStrCat(text, " >");
            DrawMenuEntry(menu, text);
        } else {
            DrawMenuEntry(menu, PcCtlLabel);
        }
    }
    DrawMenuEntry(menu, g_unk03739d10);
    if (PcCtlWaiting == 0 && menu->y != menu->y_max && (PcCtlPlayer + 1 != PcMousePlayer || menu->y < 2 || menu->y > 3)) {
        Text3DEx((unsigned char *)g_unk03739d0c, 0.0f, -0.75f, 1.0f, 0.4f, 0.4f, 0.4f, 0, 200, 0x40, 0x40, 0x80);
    }
    Text3DEx((unsigned char *)PcCtlBlank1, 0.0f, -0.85f, 1.0f, 0.4f, 0.4f, 0.4f, 0, 0x80, 0xbf, 0xff, 0x80);
}

/* Binds a key to a row of the controls screen, for a player. */
void PcCtlBind(int player, int row, int key) {
    int index;

    index = PcCtlRow[row] + player * 24;
    (&PcInputCur1.v[0])[index] = key;
    PcCtlClearDuplicates(index);
    NuSetGameControls(&PcInputCur1);
    PcCtlWaiting = 0;
}

/* Reads the two pads' states for the controls screen. */
void PcCtlReadPads(void) {
    PcCtlPad1 = NuPCReadPadValues(0);
    PcCtlPad2 = NuPCReadPadValues(1);
    PcCtlPadMask1 = PcPadMask(PcCtlPad1, PcCtlCaps1);
    PcCtlPadMask2 = PcPadMask(PcCtlPad2, PcCtlCaps2);
}

void api_pc_initialise(char **names1, char **names2, char **padnames) {
    PcCtlInitText(names1, names2, padnames);
}

/* Opens the controls screen on the control tables of the devices in use. */
void api_pc_runconfigmenu(void) {
    NUCONFIGSETTINGS *table;

    PcCtlPlayer = 0;
    PcCtlWaiting = 0;
    PcCtlCaps1 = NuPCReadPadCaps(0);
    PcCtlCaps2 = NuPCReadPadCaps(1);
    PcInputSrc1 = PcCtlPickTable(0, PCGetKeyFlag(0), PCGetKeyFlag(1));
    table = PcCtlPickTable(1, PCGetKeyFlag(0), PCGetKeyFlag(1));
    PcInputCur1 = *PcInputSrc1;
    PcInputSrc2 = table;
    PcInputCur2 = *table;
    PcCtlTable1 = &PcInputCur1;
    PcCtlTable2 = &PcInputCur2;
    sprintf(PcCtlBlank2, "(%s)", PcCtlLabel);
    NewMenu(0x3fe, 0, -1);
}

/* The text for a control's key: the first table's if only one player is wanted
 * (b is NULL), the second's if neither is, else "<key> (1)/ <key> (2)". */
char *GetButtonIconString(int button, char *a, char *b) {
    NUCONFIGSETTINGS *table;

    PcInputSrc1 = PcCtlPickTable(0, PCGetKeyFlag(0), PCGetKeyFlag(1));
    table = PcCtlPickTable(1, PCGetKeyFlag(0), PCGetKeyFlag(1));
    PcInputCur1 = *PcInputSrc1;
    PcInputSrc2 = table;
    PcInputCur2 = *table;
    if (a != NULL) {
        if (b != NULL) {
            strcpy(PcButtonText, NuInputKeyName(PcInputCur1.v[button]));
            strcat(PcButtonText, " (");
            strcat(PcButtonText, "1");
            strcat(PcButtonText, ")/ ");
            strcat(PcButtonText, NuInputKeyName(PcInputCur2.v[button]));
            strcat(PcButtonText, " (");
            strcat(PcButtonText, "2");
            strcat(PcButtonText, ")");
            return PcButtonText;
        }
        strcpy(PcButtonText, NuInputKeyName(PcInputCur1.v[button]));
        return PcButtonText;
    }
    strcpy(PcButtonText, NuInputKeyName(PcInputCur2.v[button]));
    return PcButtonText;
}

int PcPadFirstInput(PADSTATE *state, PADCAPS *caps, unsigned int ignore) {
    unsigned int axes;
    int i;

    if (state == NULL) {
        return -1;
    }
    if (caps == NULL) {
        return -1;
    }
    axes = caps->axes;
    if (axes >= 4) {
        if (state->axis[5] < 12000 && (ignore & 0x10) == 0) {
            return 4;
        }
        if (state->axis[5] > 52000 && (ignore & 0x20) == 0) {
            return 5;
        }
        if (state->axis[2] < 12000 && (ignore & 0x40) == 0) {
            return 6;
        }
        if (state->axis[2] > 52000 && (ignore & 0x80) == 0) {
            return 7;
        }
    }
    if (axes >= 2) {
        if (state->axis[1] < 12000 && (ignore & 4) == 0) {
            return 2;
        }
        if (state->axis[1] > 52000 && (ignore & 8) == 0) {
            return 3;
        }
        if (state->axis[0] < 12000 && (ignore & 1) == 0) {
            return 0;
        }
        if (state->axis[0] > 52000 && (ignore & 2) == 0) {
            return 1;
        }
    }
    if (state->pov[0] == 0) {
        return 10;
    }
    if (state->pov[0] == 18000) {
        return 11;
    }
    if (state->pov[0] == 27000) {
        return 8;
    }
    if (state->pov[0] == 9000) {
        return 9;
    }
    if (axes >= 5) {
        if (state->axis[6] < 12000 && (ignore & 0x1000) == 0) {
            return 12;
        }
        if (state->axis[6] > 52000 && (ignore & 0x2000) == 0) {
            return 13;
        }
    }
    if (axes >= 6) {
        if (state->axis[7] < 12000 && (ignore & 0x4000) == 0) {
            return 14;
        }
        if (state->axis[7] > 52000 && (ignore & 0x8000) == 0) {
            return 15;
        }
    }
    for (i = 0; i < 16; i++) {
        if (state->buttons[i] > 0) {
            return i + 16;
        }
    }
    return -1;
}

/* The key (or mouse/pad input) the player pressed on the controls screen, as
 * the number the bindings hold (-1 if none). */
int PcCtlPollKey(void) {
    int key;
    int flags;
    int player;
    int f0;
    int f1;
    const unsigned char *mouse;
    int sum;

    key = -1;
    if (PcInput_GetKeyboardOverride() != 0) {
        int k = PcInput_GetKeyboardOverride();
        if (NuInputIsKeyboardKey(k) == 1) {
            key = k;
        }
        return key;
    }
    if (PcCtlMouseKeyA != -1) {
        f1 = PCGetKeyFlag(1);
        f0 = PCGetKeyFlag(0);
        flags = 0;
        if (f0 != 0) {
            flags = 1;
        }
        if (f1 != 0) {
            flags += 2;
        }
        player = PcCtlPlayer;
        if ((flags & NuInputPadBound(player)) == 0) {
            if (PcCtlMouseKeyUsed(player, 2) == 0 && PcCtlMouseKeyUsed(player ^ 1, 1) == 0) {
                key = PcCtlMouseKeyA + 0xf7;
            }
            return key;
        }
    }
    if (PcCtlMouseKeyB != -1) {
        f1 = PCGetKeyFlag(1);
        f0 = PCGetKeyFlag(0);
        flags = 0;
        if (f0 != 0) {
            flags = 1;
        }
        if (f1 != 0) {
            flags += 2;
        }
        player = PcCtlPlayer;
        if ((flags & NuInputPadBound(player)) == 0) {
            if (PcCtlMouseKeyUsed(player, 1) == 0 && PcCtlMouseKeyUsed(player ^ 1, 2) == 0) {
                key = PcCtlMouseKeyB + 0x118;
            }
            return key;
        }
    }
    mouse = PcCtlMouse;
    sum = mouse[0xc] + mouse[0xd] + mouse[0xe];
    if (sum != 0 && PcMousePlayer == PcCtlPlayer + 1) {
        if (mouse[0xc] != 0) {
            key = 0xf3;
        } else {
            key = mouse[0xd] != 0 ? 0xf4 : 0xf5;
        }
    }
    return key;
}

/* The controls screen: another player's column, a new key for a row, the mouse for a player, or the default keys. */
void FUN_0053fa90(MENU *menu) {
    int last;
    int value;
    int key;
    int key1;
    unsigned int new2;
    unsigned int new1;
    PADCAPS *caps2;
    int key2;

    last = menu->y_max - 1;
    if (PcCtlMousePlayerSaved == -1) {
        PcCtlMousePlayerSaved = PcMousePlayer;
    }
    PcCtlMouse = (const unsigned char *)NuPCReadMouse();
    PcCtlOldPad1 = PcCtlPad1;
    PcCtlOldPad2 = PcCtlPad2;
    PcCtlPad1 = NuPCReadPadValues(0);
    PcCtlPad2 = NuPCReadPadValues(1);
    PcCtlCaps1 = NuPCReadPadCaps(0);
    PcCtlCaps2 = caps2 = NuPCReadPadCaps(1);
    PcCtlNewMask1 = new1 = PcPadMask(PcCtlPad1, PcCtlCaps1);
    PcCtlNewMask2 = new2 = PcPadMask(PcCtlPad2, caps2);
    // Exact, but this spelling is a guess: which of the new values have a local
    PcCtlMouseKeyA = PcPadFirstInput(PcCtlPad1, PcCtlCaps1, PcCtlPadMask1 & new1);
    key1 = PcCtlMouseKeyA;
    key2 = PcPadFirstInput(PcCtlPad2, caps2, PcCtlPadMask2 & new2);
    if ((1 << PcCtlMouseKeyA & PcCtlPadMask1 & new1 & 0xf0ff) != 0) {
        key1 = -1;
    }
    PcCtlMouseKeyA = key1;
    if ((1 << key2 & PcCtlPadMask2 & new2 & 0xf0ff) != 0) {
        key2 = -1;
    }
    PcCtlMouseKeyB = key2;
    if ((menu->RIGHT != 0 || menu->LEFT != 0) && PcCtlWaiting == 0) {
        if (menu->y == last && PcMousePlayer == PcCtlPlayer + 1) {
            value = FUN_005aa140();
            if (menu->RIGHT != 0 && value < 25) {
                value++;
            } else if (menu->LEFT != 0 && value > 15) {
                value--;
            }
            FUN_005aa120(value);
        } else {
            PcCtlPlayer = (PcCtlPlayer - 1) & 1;
        }
    }
    if (menu->CANCEL != 0 && PcCtlWaiting == 0) {
        g_unk00669c70 = 0;
        PcMousePlayer = PcCtlMousePlayerSaved;
        BackupMenu();
        menu->sfx = GetSfxId("MenuBack");
    }
    if (menu->SELECT != 0) {
        if (menu->y < last) {
            if (PcCtlPlayer + 1 != PcMousePlayer || menu->y < 2 || menu->y > 3) {
                if (PcCtlWaiting == 0) {
                    PcCtlWaiting = 1;
                    PcCtlOldRow = menu->y;
                }
            }
        } else if (menu->y == last && PcCtlText2 != NULL) {
            if (PcMousePlayer == PcCtlPlayer + 1) {
                PcMousePlayer = 0;
                if (PcCtlPlayer == 0) {
                    PcCtlBind(0, 0, 0x1e);
                    PcCtlBind(0, 1, 0x20);
                    PcCtlBind(0, 2, 0x11);
                    PcCtlBind(0, 3, 0x1f);
                    PcCtlBind(0, 4, 0x25);
                    PcCtlBind(0, 5, 0x24);
                    PcCtlBind(0, 6, 0x16);
                    PcCtlBind(0, 7, 0x23);
                    PcCtlBind(0, 8, 0x39);
                    PcCtlBind(0, 9, 0x1d);
                    PcCtlBind(0, 10, 0x1c);
                } else {
                    PcCtlBind(1, 0, 0xcb);
                    PcCtlBind(1, 1, 0xcd);
                    PcCtlBind(1, 2, 0xc8);
                    PcCtlBind(1, 3, 0xd0);
                    PcCtlBind(1, 4, 0x51);
                    PcCtlBind(1, 5, 0x50);
                    PcCtlBind(1, 6, 0x4c);
                    PcCtlBind(1, 7, 0x4f);
                    PcCtlBind(1, 8, 0x52);
                    PcCtlBind(1, 9, 0x9d);
                    PcCtlBind(1, 10, 0x9c);
                }
            } else {
                if (PcMousePlayer == 1) {
                    PcCtlBind(0, 0, 0x1e);
                    PcCtlBind(0, 1, 0x20);
                    PcCtlBind(0, 2, 0x11);
                    PcCtlBind(0, 3, 0x1f);
                    PcCtlBind(0, 4, 0x25);
                    PcCtlBind(0, 5, 0x24);
                    PcCtlBind(0, 6, 0x16);
                    PcCtlBind(0, 7, 0x23);
                    PcCtlBind(0, 8, 0x39);
                    PcCtlBind(0, 9, 0x1d);
                    PcCtlBind(0, 10, 0x1c);
                } else if (PcMousePlayer == 2) {
                    PcCtlBind(1, 0, 0xcb);
                    PcCtlBind(1, 1, 0xcd);
                    PcCtlBind(1, 2, 0xc8);
                    PcCtlBind(1, 3, 0xd0);
                    PcCtlBind(1, 4, 0x51);
                    PcCtlBind(1, 5, 0x50);
                    PcCtlBind(1, 6, 0x4c);
                    PcCtlBind(1, 7, 0x4f);
                    PcCtlBind(1, 8, 0x52);
                    PcCtlBind(1, 9, 0x9d);
                    PcCtlBind(1, 10, 0x9c);
                }
                PcMousePlayer = PcCtlPlayer + 1;
                if (PcCtlPlayer == 0) {
                    PcCtlBind(0, 0, 0x20);
                    PcCtlBind(0, 1, 0x1e);
                    PcCtlBind(0, 2, 0x25);
                    PcCtlBind(0, 3, 0x24);
                    PcCtlBind(0, 4, 0x11);
                    PcCtlBind(0, 5, 0x1f);
                    PcCtlBind(0, 7, 0xf3);
                    PcCtlBind(0, 6, 0xf4);
                    PcCtlBind(0, 8, 0x39);
                    PcCtlBind(0, 9, 0x1d);
                    PcCtlBind(0, 10, 0x1c);
                } else {
                    PcCtlBind(1, 1, 0xcb);
                    PcCtlBind(1, 0, 0xcd);
                    PcCtlBind(1, 2, 0x51);
                    PcCtlBind(1, 3, 0x50);
                    PcCtlBind(1, 4, 0xc8);
                    PcCtlBind(1, 5, 0xd0);
                    PcCtlBind(1, 7, 0xf3);
                    PcCtlBind(1, 6, 0xf4);
                    PcCtlBind(1, 8, 0x52);
                    PcCtlBind(1, 9, 0x9d);
                    PcCtlBind(1, 10, 0x9c);
                }
            }
            PCSetConfigValue(7, PcMousePlayer);
        } else {
            PcCtlMousePlayerSaved = PcMousePlayer;
            *PcInputSrc1 = PcInputCur1;
            *PcInputSrc2 = PcInputCur2;
            BackupMenu();
        }
    }
    if (PcCtlWaiting != 0) {
        menu->y = PcCtlOldRow;
        menu->itemwait_time = 0.0f;
    }
    if (PcCtlWaiting == 1) {
        g_unk00669c70 = 1;
        if (PcInput_GetKeyboardOverride() == 0 && PcCtlPollKey() == -1) {
            PcCtlWaiting = 2;
        }
    }
    if (PcCtlWaiting == 2) {
        key = PcCtlPollKey();
        if (key != -1) {
            PcCtlBind(PcCtlPlayer, menu->y, key);
            g_unk00669c70 = 0;
            ClearGamePadDB();
        }
    }
    if (NuKeyboard_db(0x3b) != 0) {
        PcInputCur1 = *PcInputSrc1;
        PcInputCur2 = *PcInputSrc2;
        PcMousePlayer = 0;
    }
    if (NuKeyboard_db(0x3d) != 0) {
        if (PcCtlPlayer == 0) {
            if (PCGetKeyFlag(0) == 0) {
                PcInputCur1 = *(NUCONFIGSETTINGS *)PcInputDefaults[0];
            } else {
                PcInputCur1 = *(NUCONFIGSETTINGS *)PcInputDefaults[2];
            }
        }
        if (PcCtlPlayer == 1) {
            if (PCGetKeyFlag(1) == 0) {
                PcInputCur2 = *(NUCONFIGSETTINGS *)PcInputDefaults[1];
            } else {
                PcInputCur2 = *(NUCONFIGSETTINGS *)PcInputDefaults[3];
            }
        }
        if (PcMousePlayer == PcCtlPlayer + 1) {
            PcMousePlayer = 0;
        }
    }
}
