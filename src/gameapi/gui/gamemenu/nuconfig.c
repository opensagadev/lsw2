// from matohero src/gameapi/gui/gamemenu/nuconfig.c
#include "gameapi/gui/gamemenu/nuconfig.h"
#include "gameapi/gui/gamemenu/apilang.h"

#include "nu2api/nucore/folded.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nustring.h"
#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* nuconfig.txt's reader and writer (names ours). */
FILE *PCBuildUserFilePath(const char *name, const char *directory, int flags, const char *mode);
int *PCGetConfigTable(void);
void GetMasterConfigData(void);
void SetMasterConfigData(void);

void pc_saveconfig(void);

FILE *PCBuildUserFilePath(const char *name, const char *directory, int flags, const char *mode);
int *PCGetConfigTable(void);

char *NuConfigDeviceNames[6] = {"NUPAD1", "NUPAD2", "NUKEY1", "NUKEY2", "NUMOUSE1", "NUMOUSE2"};
char *NuConfigKeyNames[313] = {"",
                               "NUKEY_ESCAPE",
                               "NUKEY_1",
                               "NUKEY_2",
                               "NUKEY_3",
                               "NUKEY_4",
                               "NUKEY_5",
                               "NUKEY_6",
                               "NUKEY_7",
                               "NUKEY_8",
                               "NUKEY_9",
                               "NUKEY_0",
                               "NUKEY_MINUS",
                               "NUKEY_EQUALS",
                               "NUKEY_BACK",
                               "NUKEY_TAB",
                               "NUKEY_Q",
                               "NUKEY_W",
                               "NUKEY_E",
                               "NUKEY_R",
                               "NUKEY_T",
                               "NUKEY_Y",
                               "NUKEY_U",
                               "NUKEY_I",
                               "NUKEY_O",
                               "NUKEY_P",
                               "NUKEY_LBRACKET",
                               "NUKEY_RBRACKET",
                               "NUKEY_RETURN",
                               "NUKEY_LCONTROL",
                               "NUKEY_A",
                               "NUKEY_S",
                               "NUKEY_D",
                               "NUKEY_F",
                               "NUKEY_G",
                               "NUKEY_H",
                               "NUKEY_J",
                               "NUKEY_K",
                               "NUKEY_L",
                               "NUKEY_SEMICOLON",
                               "NUKEY_APOSTROPHE",
                               "NUKEY_GRAVE",
                               "NUKEY_LSHIFT",
                               "NUKEY_BACKSLASH",
                               "NUKEY_Z",
                               "NUKEY_X",
                               "NUKEY_C",
                               "NUKEY_V",
                               "NUKEY_B",
                               "NUKEY_N",
                               "NUKEY_M",
                               "NUKEY_COMMA",
                               "NUKEY_PERIOD",
                               "NUKEY_SLASH",
                               "NUKEY_RSHIFT",
                               "NUKEY_MULTIPLY",
                               "NUKEY_LMENU",
                               "NUKEY_SPACE",
                               "NUKEY_CAPITAL",
                               "NUKEY_F1",
                               "NUKEY_F2",
                               "NUKEY_F3",
                               "NUKEY_F4",
                               "NUKEY_F5",
                               "NUKEY_F6",
                               "NUKEY_F7",
                               "NUKEY_F8",
                               "NUKEY_F9",
                               "NUKEY_F10",
                               "NUKEY_NUMLOCK",
                               "NUKEY_SCROLL",
                               "NUKEY_NUMPAD7",
                               "NUKEY_NUMPAD8",
                               "NUKEY_NUMPAD9",
                               "NUKEY_SUBTRACT",
                               "NUKEY_NUMPAD4",
                               "NUKEY_NUMPAD5",
                               "NUKEY_NUMPAD6",
                               "NUKEY_ADD",
                               "NUKEY_NUMPAD1",
                               "NUKEY_NUMPAD2",
                               "NUKEY_NUMPAD3",
                               "NUKEY_NUMPAD0",
                               "NUKEY_DECIMAL",
                               "NUKEY_OEM_102",
                               "NUKEY_F11",
                               "NUKEY_F12",
                               "NUKEY_F13",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "NUKEY_F14",
                               "NUKEY_F15",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "NUKEY_KANA",
                               "",
                               "",
                               "NUKEY_ABNT_C1",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "NUKEY_CONVERT",
                               "",
                               "NUKEY_NOCONVERT",
                               "",
                               "NUKEY_YEN",
                               "NUKEY_ABNT_C2",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "NUKEY_NUMPADEQUALS",
                               "",
                               "",
                               "NUKEY_PREVTRACK",
                               "NUKEY_AT",
                               "NUKEY_COLON",
                               "NUKEY_UNDERLINE",
                               "NUKEY_KANJI",
                               "NUKEY_STOP",
                               "NUKEY_AX",
                               "NUKEY_UNLABELED",
                               "NUKEY_NEXTTRACK",
                               "",
                               "",
                               "",
                               "NUKEY_NUMPADENTER",
                               "NUKEY_RCONTROL",
                               "",
                               "",
                               "NUKEY_MUTE",
                               "NUKEY_CALCULATOR",
                               "NUKEY_PLAYPAUSE",
                               "",
                               "NUKEY_MEDIASTOP",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "NUKEY_VOLUMEDOWN",
                               "",
                               "NUKEY_VOLUMEUP",
                               "",
                               "NUKEY_WEBHOME",
                               "NUKEY_NUMPADCOMMA",
                               "",
                               "NUKEY_DIVIDE",
                               "",
                               "NUKEY_SYSRQ",
                               "NUKEY_RMENU",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "NUKEY_PAUSE",
                               "",
                               "NUKEY_HOME",
                               "NUKEY_UP",
                               "NUKEY_PRIOR",
                               "",
                               "NUKEY_LEFT",
                               "",
                               "NUKEY_RIGHT",
                               "",
                               "NUKEY_END",
                               "NUKEY_DOWN",
                               "NUKEY_NEXT",
                               "NUKEY_INSERT",
                               "NUKEY_DELETE",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "",
                               "NUKEY_LWIN",
                               "NUKEY_RWIN",
                               "NUKEY_APPS",
                               "NUKEY_POWER",
                               "NUKEY_SLEEP",
                               "",
                               "",
                               "",
                               "NUKEY_WAKE",
                               "",
                               "NUKEY_WEBSEARCH",
                               "NUKEY_WEBFAVORITES",
                               "NUKEY_WEBREFRESH",
                               "NUKEY_WEBSTOP",
                               "NUKEY_WEBFORWARD",
                               "NUKEY_WEBBACK",
                               "NUKEY_MYCOMPUTER",
                               "NUKEY_MAIL",
                               "NUKEY_MEDIASELECT",
                               "",
                               "",
                               "NUMOUSE_X",
                               "NUMOUSE_Y",
                               "NUMOUSE_Z",
                               "NUMOUSE_LEFT",
                               "NUMOUSE_RIGHT",
                               "NUMOUSE_MIDDLE",
                               "",
                               "NUSTICK1_AX1HIGH",
                               "NUSTICK1_AX1LOW",
                               "NUSTICK1_AY1HIGH",
                               "NUSTICK1_AY1LOW",
                               "NUSTICK1_AX2HIGH",
                               "NUSTICK1_AX2LOW",
                               "NUSTICK1_AY2HIGH",
                               "NUSTICK1_AY2LOW",
                               "NUSTICK1_HAT_UP",
                               "NUSTICK1_HAT_DOWN",
                               "NUSTICK1_HAT_LEFT",
                               "NUSTICK1_HAT_RIGHT",
                               "NUSTICK1_SLD1LOW",
                               "NUSTICK1_SLD1HIGH",
                               "NUSTICK1_SLD2LOW",
                               "NUSTICK1_SLD2HIGH",
                               "NUSTICK1_B1",
                               "NUSTICK1_B2",
                               "NUSTICK1_B3",
                               "NUSTICK1_B4",
                               "NUSTICK1_B5",
                               "NUSTICK1_B6",
                               "NUSTICK1_B7",
                               "NUSTICK1_B8",
                               "NUSTICK1_B9",
                               "NUSTICK1_B10",
                               "NUSTICK1_B11",
                               "NUSTICK1_B12",
                               "NUSTICK1_B13",
                               "NUSTICK1_B14",
                               "NUSTICK1_B15",
                               "NUSTICK1_B16",
                               "",
                               "NUSTICK2_AX1HIGH",
                               "NUSTICK2_AX1LOW",
                               "NUSTICK2_AY1HIGH",
                               "NUSTICK2_AY1LOW",
                               "NUSTICK2_AX2HIGH",
                               "NUSTICK2_AX2LOW",
                               "NUSTICK2_AY2HIGH",
                               "NUSTICK2_AY2LOW",
                               "NUSTICK2_HAT_UP",
                               "NUSTICK2_HAT_DOWN",
                               "NUSTICK2_HAT_LEFT",
                               "NUSTICK2_HAT_RIGHT",
                               "NUSTICK2_SLD1LOW",
                               "NUSTICK2_SLD1HIGH",
                               "NUSTICK2_SLD2LOW",
                               "NUSTICK2_SLD2HIGH",
                               "NUSTICK2_B1",
                               "NUSTICK2_B2",
                               "NUSTICK2_B3",
                               "NUSTICK2_B4",
                               "NUSTICK2_B5",
                               "NUSTICK2_B6",
                               "NUSTICK2_B7",
                               "NUSTICK2_B8",
                               "NUSTICK2_B9",
                               "NUSTICK2_B10",
                               "NUSTICK2_B11",
                               "NUSTICK2_B12",
                               "NUSTICK2_B13",
                               "NUSTICK2_B14",
                               "NUSTICK2_B15",
                               "NUSTICK2_B16",
                               ""};
char *NuConfigControlNames[24] = {"LEFT_ANALOG_LEFT",   "LEFT_ANALOG_RIGHT", "LEFT_ANALOG_UP",    "LEFT_ANALOG_DOWN", "RIGHT_ANALOG_LEFT",
                                  "RIGHT_ANALOG_RIGHT", "RIGHT_ANALOG_UP",   "RIGHT_ANALOG_DOWN", "NUPAD_RUP",        "NUPAD_RRIGHT",
                                  "NUPAD_RDOWN",        "NUPAD_RLEFT",       "NUPAD_LLEFT",       "NUPAD_LRIGHT",     "NUPAD_LUP",
                                  "NUPAD_LDOWN",        "NUPAD_L1",          "NUPAD_L2",          "NUPAD_R1",         "NUPAD_R2",
                                  "NUPAD_START",        "NUPAD_SELECT",      "NUPAD_L3",          "NUPAD_R3"};
char *NuConfigSettingNames[19] = {"NU_PCRESW",
                                  "NU_PCRESH",
                                  "NU_PCREFRESH",
                                  "NU_PCPIXDEPTH",
                                  "NU_PCVOLUME",
                                  "NU_PCMUSICVOLUME",
                                  "NU_PCSOUNDVOLUME",
                                  "NU_PCMOUSEMODE",
                                  "NU_PCMOUSESENSE",
                                  "NU_PCANTIALIAS",
                                  "NU_PCEFFECT_BUMP",
                                  "NU_PCEFFECT_BLOOM",
                                  "NU_PCEFFECT_STENCILSHADOW",
                                  "NU_PCEFFECT_SIMPLEREFLECT",
                                  "NU_PCEFFECT_SUPERWATER",
                                  "NU_PCEFFECT_LEGO",
                                  "NU_PCMUSICONOFF",
                                  "NU_PCVIBRATION",
                                  "NU_PCWIDESCREEN"};
char NuConfigNewline[4] = "\r\n";
char *NuConfigUnboundName = "NUKEY_F8";

/* Reads one word of the file into buf: runs of letters, digits, punctuation, spaces and
 * tabs; -1 at the end of the file, else the word's length. */
static int NuConfigReadToken(char *buf, FILE *fp) {
    char c;
    int len;

    buf[0] = 0;
    while (fread(&c, 1, 1, fp) != 0) {
        if (c != ' ' && !isalnum(c) && !ispunct(c) && c != '\t') {
            return NuStrLen(buf);
        }
        len = NuStrLen(buf);
        buf[len] = c;
        buf[len + 1] = 0;
    }
    return -1;
}

static __inline char *NuConfigSkipBlanks(char *s) {
    while (*s != 0 && (*s == ' ' || *s == '\t')) {
        s++;
    }
    return s;
}

static __inline char *NuConfigSkipWord(char *s) {
    while (*s != 0 && *s != ' ' && *s != '\t') {
        s++;
    }
    return s;
}

/* The key named in the line's second word, stored for control `ctrl` (as the default if
 * defaults is 1); -1 if the name isn't a key. */
static int NuConfigParseKey(int ctrl, char *line, int defaults) {
    char tok[256];
    char *p;
    int i;
    int ret;

    ret = -1;
    line = NuConfigSkipBlanks(line);
    line = NuConfigSkipWord(line);
    line = NuConfigSkipBlanks(line);
    NuStrCpy(tok, line);
    p = tok;
    while (*p != 0 && *p != ' ' && *p != '\t') {
        p++;
    }
    *p = 0;
    for (i = 0; i < 0x139; i++) {
        if (NuStrLen(NuConfigKeyNames[i]) > 0 && NuStrICmp(tok, NuConfigKeyNames[i]) == 0) {
            if (defaults != 1) {
                PcInputMap[NuConfigDevice][ctrl] = i;
            } else {
                PcInputDefaults[NuConfigDevice][ctrl] = i;
            }
            ret = i;
            break;
        }
    }
    return ret;
}

/* Restores the default bindings. */
void ConfigRestoreDefaults(void) {
    NuMemMove(PcInputMap, PcInputDefaults, 0x180);
}

/* The index of the first character of s that is in set, or -1. */
int NuConfigFindChar(char *s, char *set) {
    char one[2];
    int len;
    int i;

    one[1] = 0;
    len = NuStrLen(s);
    for (i = 0; i < len; i++) {
        one[0] = s[i];
        if (NuStrStr(set, one) != 0) {
            return i;
        }
    }
    return -1;
}

/* Reads setting `idx`'s number from the line into the table. */
static void NuConfigParseSetting(char *line, int *table, int idx) {
    char buf[256];
    int pos;
    int val;

    if (table != 0) {
        pos = NuConfigFindChar(line, "-0123456789");
        if (pos >= 0) {
            NuStrCpy(buf, line);
            sscanf(buf + pos, "%d", &val);
            if (idx == 3) {
                menu_6c978c = (val >> 16) & 0x7fff;
                val &= 0xffff;
            }
            table[idx] = val;
        }
    }
}

int NuConfigParseSettingLine(char *line, int *table) {
    int i;

    NuStrUpr(line, line);
    for (i = 0; i < 19; i++) {
        if (NuStrStr(line, NuConfigSettingNames[i]) != 0) {
            NuConfigParseSetting(line, table, i);
        }
    }
    return 0;
}

/* One line of the bindings: which device, then which controls it names (bit 0 if a key
 * from the first set is named, bit 1 for the second). */
static unsigned int NuConfigParseLine(char *line, int defaults) {
    unsigned int r;
    int i;
    int key;

    r = 0;
    NuStrUpr(line, line);
    if (NuStrStr(line, NuConfigDeviceNames[0]) != 0) {
        NuConfigDevice = 0;
    } else if (NuStrStr(line, NuConfigDeviceNames[1]) != 0) {
        NuConfigDevice = 1;
    } else if (NuStrStr(line, NuConfigDeviceNames[2]) != 0) {
        NuConfigDevice = 2;
    } else if (NuStrStr(line, NuConfigDeviceNames[3]) != 0) {
        NuConfigDevice = 3;
    } else if (NuStrStr(line, NuConfigDeviceNames[4]) != 0) {
        NuConfigDevice = 4;
    } else if (NuStrStr(line, NuConfigDeviceNames[5]) != 0) {
        NuConfigDevice = 5;
    }
    for (i = 0; i < 0x18; i++) {
        if (NuStrStr(line, NuConfigControlNames[i]) != 0) {
            key = NuConfigParseKey(i, line, defaults);
            if (key > 0x117) {
                r |= 2;
            } else if (key > 0xf6) {
                r |= 1;
            }
        }
    }
    return r;
}

/* Reads the settings from the game folder's nuconfig.txt. */
int ConfigReadGameTable(int *table) {
    char buf[256];
    RECT rect;
    FILE *fp;
    int r;

    buf[0] = 0;
    fp = PCBuildUserFilePath("nuconfig.txt", "", 0, "rb");
    if (fp == NULL) {
        return -1;
    }
    r = NuConfigReadToken(buf, fp);
    while (r != -1) {
        if (r != 0) {
            NuConfigParseSettingLine(buf, table);
        }
        r = NuConfigReadToken(buf, fp);
    }
    fclose(fp);
    if (table != NULL) {
        if (GetWindowRect(GetDesktopWindow(), &rect) > 0) {
            table[0] = rect.right - rect.left;
            table[1] = rect.bottom - rect.top;
        }
        if (table[18] < 0 || table[18] > 2) {
            table[18] = 0;
        }
        NuConfigSettings = *(NUCONFIGOPTIONS *)table;
    }
    GetMasterConfigData();
    return 0;
}

int ConfigReadUserTable(char *file, int *table) {
    char buf[256];
    FILE *fp;
    int r;

    fp = PCBuildUserFilePath(file, "", 1, "rb");
    if (fp == NULL) {
        return -1;
    }
    r = NuConfigReadToken(buf, fp);
    while (r != -1) {
        if (r != 0) {
            NuConfigParseSettingLine(buf, table);
        }
        r = NuConfigReadToken(buf, fp);
    }
    fclose(fp);
    if (table != NULL) {
        if (table[18] < 0 || table[18] > 2) {
            table[18] = 0;
        }
        NuConfigSettings = *(NUCONFIGOPTIONS *)table;
    }
    GetMasterConfigData();
    return 0;
}

int ConfigReadUserSettings(char *file) {
    char buf[256];
    FILE *fp;
    int r;

    fp = PCBuildUserFilePath(file, "", 1, "rb");
    if (fp == NULL) {
        return -1;
    }
    r = NuConfigReadToken(buf, fp);
    while (r != -1) {
        if (r != 0) {
            NuConfigParseLine(buf, 0);
        }
        r = NuConfigReadToken(buf, fp);
    }
    fclose(fp);
    return 1;
}

int ConfigReadGameSettings(void) {
    char buf[256];
    FILE *fp;
    int r;

    fp = PCBuildUserFilePath("nuconfig.txt", "", 0, "rb");
    if (fp == NULL) {
        return -1;
    }
    r = NuConfigReadToken(buf, fp);
    while (r != -1) {
        if (r != 0) {
            NuConfigParseLine(buf, 1);
        }
        r = NuConfigReadToken(buf, fp);
    }
    fclose(fp);
    return 1;
}

/* Writes the bindings and settings to a file in the user folder. */
int NuConfigWrite(char *file, int *table) {
    FILE *fp;
    int dev;
    int i;
    int j;
    char num[16];
    char *s;
    fp = PCBuildUserFilePath(file, "", 1, "wb");
    for (dev = 0; dev < 6; dev++) {
        fwrite(NuConfigNewline, 2, 1, fp);
        fwrite(NuConfigNewline, 2, 1, fp);
        if (dev == 0) {
            fwrite(NuConfigDeviceNames[0], strlen(NuConfigDeviceNames[0]), 1, fp);
        } else if (dev == 1) {
            fwrite(NuConfigDeviceNames[1], strlen(NuConfigDeviceNames[1]), 1, fp);
        } else if (dev == 2) {
            fwrite(NuConfigDeviceNames[2], strlen(NuConfigDeviceNames[2]), 1, fp);
        } else if (dev == 3) {
            fwrite(NuConfigDeviceNames[3], strlen(NuConfigDeviceNames[3]), 1, fp);
        } else if (dev == 4) {
            fwrite(NuConfigDeviceNames[4], strlen(NuConfigDeviceNames[4]), 1, fp);
        } else {
            fwrite(NuConfigDeviceNames[5], strlen(NuConfigDeviceNames[5]), 1, fp);
        }
        fwrite(NuConfigNewline, 2, 1, fp);
        fwrite(NuConfigNewline, 2, 1, fp);
        for (i = 0; i < 24; i++) {
            fwrite(NuConfigControlNames[i], strlen(NuConfigControlNames[i]), 1, fp);
            fwrite("\t\t", 2, 1, fp);
            if (PcInputMap[dev][i] == -1) {
                fwrite(NuConfigUnboundName, strlen(NuConfigUnboundName), 1, fp);
            } else {
                fwrite(NuConfigKeyNames[PcInputMap[dev][i]], strlen(NuConfigKeyNames[PcInputMap[dev][i]]), 1, fp);
            }
            fwrite(NuConfigNewline, 2, 1, fp);
        }
    }
    fwrite(NuConfigNewline, 2, 1, fp);
    fwrite(NuConfigNewline, 2, 1, fp);
    table[3] |= menu_6c978c << 16;
    for (j = 0; j < 19; j++) {
        s = NuConfigSettingNames[j];
        fwrite(s, strlen(s), 1, fp);
        fwrite("\t\t", 2, 1, fp);
        sprintf(num, "%d", table[j]);
        fwrite(num, strlen(num), 1, fp);
        fwrite(NuConfigNewline, 2, 1, fp);
    }
    fclose(fp);
    return 1;
}

/* Writes nuconfig.txt from the current settings. */
static void NuConfigWriteFile(void) {
    char olddir[512];

    NuFileGetCurrentDirectory(olddir);
    NuFileSetCurrentDirectory("");
    SetMasterConfigData();
    NuConfigWrite("nuconfig.txt", PCGetConfigTable());
    NuFileSetCurrentDirectory(olddir);
}

void pc_saveconfig(void) {
    NuConfigWriteFile();
}
