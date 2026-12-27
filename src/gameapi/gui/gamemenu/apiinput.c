// from matohero src/gameapi/gui/gamemenu/apimenu.c
#include "gameapi/gui/gamemenu/apimenu.h"

extern int menu_6c9794;
extern int menu_3546c24;
extern int menu_6c9790;
extern int menu_6c978c;

void MenuCallSystemOptions(int a) {
    menu_6c9794 = a;
    menu_3546c24 = 0;
    menu_6c9790 = menu_6c978c;
    NewMenu(0x3ff, 0, -1);
}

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

extern int *PcControlUsed;
extern int PcInputMap[6][24];

int NuInputPadBound(int dev) {
    int i;

    for (i = 0; i < 24; i++) {
        if (PcControlUsed[i] != 0 && PcInputMap[dev][i] > 0xf6) {
            return 1;
        }
    }
    return 0;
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
