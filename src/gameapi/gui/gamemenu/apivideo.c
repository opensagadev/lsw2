// from matohero src/gameapi/gui/gamemenu/apiinput.cpp
#include <stdio.h>
#include <string.h>

#include "gameapi/gui/gamemenu/apimenu.h"

#include "gameapi/gui/gamemenu/apilang.h"

void api_pc_runconfigmenu(void);
extern int menu_6c9794;
extern int menu_3546c24;
extern int menu_6c9790;
extern int menu_6c978c;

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
extern char *g_unk03739a88;
extern char *g_unk03739d00;
extern char *g_unk03739d08;
extern char *g_unk03739d10;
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
char *g_unk00651cd8[4] = {"1x", "2x", "4x", "8x"};
int g_unk00651ce8 = 1;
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
