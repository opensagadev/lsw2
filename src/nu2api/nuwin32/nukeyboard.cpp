#include "common.h"
#include <string.h>
#include "nu2api/nu3d/nulightparam.h"

char *NuReadPCKeys(void);

unsigned char xkeys[0x100];

unsigned char currentkey;

unsigned char xkeys2[0x100];

unsigned char xkeys_db[0x100];

unsigned char lastkey;

/* Reads the keyboard: the keys held, those that went down since the last read, and the key
 * held now and last. */
extern "C" void NuKeyboardRead(void) {
    char *keys = NULL;
    unsigned char *prev;
    unsigned char *cur;
    unsigned char *pressed;
    int i;

    keys = NuReadPCKeys();
    if (keys != NULL) {
        memcpy(xkeys, keys, sizeof(xkeys));
        currentkey = 0;
        cur = xkeys;
        prev = xkeys2;
        pressed = xkeys_db;
        for (i = 0; i < 0x100; i++) {
            *pressed = *cur & (*cur ^ *prev);
            *prev = *cur;
            if (*cur != 0) {
                currentkey = i;
                lastkey = i;
            }
            cur++;
            prev++;
            pressed++;
        }
    }
}

extern "C" int NuKeyboard(int key) {
    NuKeyboardRead();
    return xkeys[key];
}

extern "C" int NuKeyboard_db(int key) {
    NuKeyboardRead();
    return xkeys_db[key];
}

extern "C" int NuKey_last(void) {
    NuKeyboardRead();
    return lastkey;
}

extern "C" int PcInput_GetKeyboardOverride(void) {
    NuKeyboardRead();
    return currentkey;
}

int g_unk0369c9d0;

int g_unk0369c9cc;

int g_unk0369c9c8;

/* The key held (but for the shift keys), the same only when it has just changed, and
 * whether a shift key is held. */
extern "C" void FUN_005973e0(int *key, int *key_db, int *shift) {
    int i;

    g_unk0369c9cc = g_unk0369c9d0;
    NuKeyboardRead();
    if (xkeys[g_unk0369c9d0] == 0) {
        g_unk0369c9d0 = 0;
    }
    for (i = 0; i < 0x100; i++) {
        if (i != 0x2a && i != 0x36 && xkeys[i] != 0 && i != g_unk0369c9cc) {
            g_unk0369c9d0 = i;
            break;
        }
    }
    if (g_unk0369c9cc == g_unk0369c9d0) {
        g_unk0369c9c8 = 0;
    } else {
        g_unk0369c9c8 = g_unk0369c9d0;
    }
    if (shift != NULL) {
        *shift = xkeys[0x2a] || xkeys[0x36];
    }
    if (key != NULL) {
        *key = g_unk0369c9d0;
    }
    if (key_db != NULL) {
        *key_db = g_unk0369c9c8;
    }
}
