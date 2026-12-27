// from matohero src/gameapi/gui/gamemenu/nuconfig.c
#include "gameapi/gui/gamemenu/nuconfig.h"

#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/folded.h"

void PCWriteNuConfig(void);

FILE *PCBuildUserFilePath(const char *name, const char *directory, int flags, const char *mode);
int *PCGetConfigTable(void);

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
