// from matohero src/nu2api/nuwin32/pcapi.cpp
#include "common.h"
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/numath.h"
extern "C" {
#include "nu2api/nucore/nupad.h"
    extern "C" int NuPCReadPad(NUPAD *pad, int port);

    void PCFlagSetPair(void);

    void PCFlagClearPair(void);
}

/* A function called while a flag is on: a node of one of the two lists. */
struct PCHANDLER {
    PCHANDLER *next;
    PCHANDLER *prev;
    void (*fn)();
    int priority;
};

static void FUN_00597150(const char *format);

/* Printed a message in a debug build. */
static void FUN_00596fc0(const char *format, ...) {
}

/* Printed a message in a debug build. */
static void FUN_00596fd0(const char *format, ...) {
}

int pc_flag_0;

int pc_flag_1;

int pc_flag_pair_enabled;

/* The handlers of flag 1. */
PCHANDLER *pc_handlers_1;

int pc_flag_0_count;

int pc_flag_1_count;

int pc_in_handlers;

int pc_handlers_ready_1;

int pc_handlers_ready_0;

/* The handlers of flag 0. */
PCHANDLER *pc_handlers_0;

extern "C" int nuvideo_global_vbcnt;

extern "C" int FUN_00596c10(int unused);

extern "C" int FUN_00596c90(int unused);

extern "C" void NuPadSetMotors(NUPAD *pad, int motor1, int motor2) {
}

extern "C" void FUN_00596800(void) {
}

extern "C" void PCFlagSet(int which) {
    if (which == 1) {
        pc_flag_1 = 1;
    } else if (which == 0) {
        pc_flag_0 = 1;
    }
}

extern "C" void PCFlagClear(int which) {
    if (which == 1) {
        pc_flag_1 = 0;
    } else if (which == 0) {
        pc_flag_0 = 0;
    }
}

extern "C" int FUN_00596870(void) {
    return 0;
}

/* Puts a handler into the list of flag 0, which is in the order of their priorities. */
extern "C" void FUN_00596880(PCHANDLER *handler) {
    PCHANDLER *at;
    PCHANDLER *prev;

    PCFlagClear(0);
    at = pc_handlers_0;
    prev = NULL;
    while (at) {
        if (at->priority > handler->priority) {
            break;
        }
        prev = at;
        at = at->next;
    }
    if (prev) {
        handler->next = prev->next;
        handler->prev = prev;
        prev->next = handler;
        if (handler->next) {
            handler->next->prev = handler;
        }
    } else {
        if (pc_handlers_0) {
            pc_handlers_0->prev = handler;
        }
        handler->next = pc_handlers_0;
        handler->prev = NULL;
        pc_handlers_0 = handler;
    }
    PCFlagSet(0);
}

extern "C" void PCFlagCountDecrement(void) {
    if (--pc_flag_0_count == 0) {
        pc_flag_0 = 1;
    }
}

extern "C" void PCFlagCountIncrement(void) {
    if (pc_flag_0_count == 0) {
        pc_flag_0 = 0;
    }
    pc_flag_0_count++;
}

extern "C" void PCFlagThunkA(void) {
    PCFlagSetPair();
    PCFlagCountDecrement();
}

extern "C" void PCFlagThunkB(void) {
    PCFlagClearPair();
    PCFlagCountIncrement();
}

/* Takes a handler out of that list. */
extern "C" void FUN_005969b0(PCHANDLER *handler) {
    PCFlagClear(0);
    if (handler->prev) {
        handler->prev->next = handler->next;
    } else {
        pc_handlers_0 = handler->next;
    }
    if (handler->next) {
        handler->next->prev = handler->prev;
    }
    PCFlagSet(0);
}

/* Puts a handler into the list of flag 1, which is in the order of their priorities. */
extern "C" void FUN_00596a10(PCHANDLER *handler) {
    PCHANDLER *at;
    PCHANDLER *prev;

    PCFlagClear(1);
    at = pc_handlers_1;
    prev = NULL;
    while (at) {
        if (at->priority > handler->priority) {
            break;
        }
        prev = at;
        at = at->next;
    }
    if (prev) {
        handler->next = prev->next;
        handler->prev = prev;
        prev->next = handler;
        if (handler->next) {
            handler->next->prev = handler;
        }
    } else {
        if (pc_handlers_1) {
            pc_handlers_1->prev = handler;
        }
        handler->next = pc_handlers_1;
        handler->prev = NULL;
        pc_handlers_1 = handler;
    }
    PCFlagSet(1);
}

extern "C" void PCFlagSetPair(void) {
    if (pc_flag_pair_enabled) {
        if (--pc_flag_1_count == 0) {
            PCFlagSet(1);
        }
    }
}

extern "C" void PCFlagClearPair(void) {
    if (pc_flag_pair_enabled) {
        if (pc_flag_1_count == 0) {
            PCFlagClear(1);
        }
        pc_flag_1_count++;
    }
}

/* Takes a handler out of that list. */
extern "C" void FUN_00596b30(PCHANDLER *handler) {
    PCFlagClear(1);
    if (handler->prev) {
        handler->prev->next = handler->next;
    } else {
        pc_handlers_1 = handler->next;
    }
    if (handler->next) {
        handler->next->prev = handler->prev;
    }
    PCFlagSet(1);
}

extern "C" void FUN_00596b90(void) {
}

/* Empties both lists and turns the flags on. */
extern "C" void FUN_00596ba0(void) {
    pc_handlers_0 = NULL;
    PCFlagSet(0);
    pc_handlers_ready_0 = 1;
    pc_handlers_1 = NULL;
    PCFlagSet(1);
    pc_flag_pair_enabled = 1;
    pc_handlers_ready_1 = 1;
}

extern "C" void FUN_00596bf0(void) {
    if (!pc_flag_1) {
        return;
    }
    FUN_00596c10(0);
}

/* Counts a vertical blank and calls the handlers of flag 1. */
extern "C" int FUN_00596c10(int unused) {
    PCHANDLER *at;

    pc_in_handlers = 1;
    nuvideo_global_vbcnt++;
    if (pc_flag_1) {
        at = pc_handlers_1;
        while (at) {
            at->fn();
            at = at->next;
        }
    }
    pc_in_handlers = 0;
    FUN_00596800();
    return 1;
}

extern "C" void FUN_00596c70(void) {
    if (!pc_flag_0) {
        return;
    }
    FUN_00596c90(0);
}

/* Calls the handlers of flag 0. */
extern "C" int FUN_00596c90(int unused) {
    PCHANDLER *at;

    pc_in_handlers = 1;
    at = pc_handlers_0;
    while (at) {
        at->fn();
        at = at->next;
    }
    pc_in_handlers = 0;
    return 1;
}

extern "C" void FUN_00596cd0(void) {
}

extern "C" void FUN_00596ce0(void) {
}

static unsigned char pc_scratchpad[0x4000];

unsigned int pc_scratch_top = (unsigned int)pc_scratchpad;

extern "C" void FUN_00596cf0(void) {
    pc_scratch_top = (unsigned int)pc_scratchpad;
}

extern "C" void *NuScratchAlloc32(int size) {
    unsigned int previous;
    unsigned int block;
    previous = pc_scratch_top;
    block = (pc_scratch_top + 3) & ~3;
    pc_scratch_top = ((size + 3) & ~3) + block;
    *(unsigned int *)pc_scratch_top = previous;
    pc_scratch_top += 4;
    return (void *)block;
}

extern "C" void *NuScratchAlloc64(int size) {
    unsigned int previous;
    unsigned int block;
    previous = pc_scratch_top;
    block = (pc_scratch_top + 7) & ~7;
    pc_scratch_top = ((size + 3) & ~3) + block;
    *(unsigned int *)pc_scratch_top = previous;
    pc_scratch_top += 4;
    return (void *)block;
}

extern "C" void *NuScratchAlloc128(int size) {
    unsigned int previous;
    unsigned int block;
    previous = pc_scratch_top;
    block = (pc_scratch_top + 15) & ~15;
    pc_scratch_top = ((size + 3) & ~3) + block;
    *(unsigned int *)pc_scratch_top = previous;
    pc_scratch_top += 4;
    return (void *)block;
}

extern "C" void NuScratchRelease(void) {
    pc_scratch_top = ((unsigned int *)pc_scratch_top)[-1];
}

extern "C" void FUN_00596e10(void) {
}

extern "C" void FUN_00596e20(void) {
}

extern "C" void FUN_00596e30(void) {
}

extern "C" void FUN_00596e40(void) {
}

extern "C" void FUN_00596e50(void) {
}

extern "C" int FUN_00596e60(void) {
    return -1;
}

extern "C" int FUN_00596e70(void) {
    return 1;
}

extern "C" int NuPs2ReadPad(NUPAD *pad) {
    return NuPCReadPad(pad, -1);
}

extern "C" void FUN_00596ea0(void) {
}

extern "C" void FUN_00596eb0(void) {
}

extern "C" void FUN_00596ec0(void) {
}

extern "C" void FUN_00596ed0(void) {
}

extern "C" void FUN_00596ee0(void) {
}

extern "C" int FUN_00596ef0(void) {
    return 0;
}

extern "C" void FUN_00596f00(void) {
}

extern "C" void FUN_00596f10(void) {
}

extern "C" int FUN_00596f20(void) {
    return 0;
}

extern "C" void dummyFunc(void) {
}

extern "C" void FUN_00596f40(void) {
}

extern "C" void FUN_00596f50(void) {
}

unsigned int pc_dmatag_start;

struct PC_QWORD {
    unsigned int w[4];
};

/* Nothing in the game reads these; the last is a table of colours. */
int g_unk0065db14 = 8;
int g_unk0065db18 = 16;
float g_unk0065db1c = 2.0f;
float g_unk0065db20 = 10.0f;
float g_unk0065db24 = 10.0f;
float g_unk0065db28 = 0.05f;
unsigned int g_unk0065db2c[18] = {0,          0x88000000, 0x88444444, 0x88008800, 0x8800ff00, 0x88000088,
                                  0x880000ff, 0x88008888, 0x8800ffff, 0x88880000, 0x88ff0000, 0xff888800,
                                  0xffffff00, 0xff880088, 0xffff00ff, 0xff888888, 0xffffffff, 0xffffffff};

PC_QWORD pc_dmatag_template = {{0x60000000, 0, 0, 0}};

/* Closes the open DMA tag: its quadword count. */
extern "C" VARIPTR vpDmaTag_End(VARIPTR ptr) {
    int qwc;

    if (pc_dmatag_start == 0) {
        FUN_00596fc0("Attempted to DmaTag_End without Begin or Add");
    }
    qwc = (int)(((ptr.intaddr - pc_dmatag_start) >> 4) - 1);
    if (qwc > 0xffff) {
        FUN_00596fd0("Warning - dma packet exceeds 1MB");
    }
    *(u16 *)pc_dmatag_start = qwc;
    pc_dmatag_start = 0;
    return ptr;
}

/* Opens a DMA tag at ptr with d0 and d1 in its upper words. */
extern "C" VARIPTR vpDmaTag_EndEx(VARIPTR ptr, unsigned int d0, unsigned int d1) {
    pc_dmatag_start = ptr.intaddr;
    pc_dmatag_template.w[2] = d0;
    pc_dmatag_template.w[3] = d1;
    *(PC_QWORD *)ptr.u32 = pc_dmatag_template;
    ptr.intaddr += 16;
    return ptr;
}

extern "C" void FUN_00597040(void) {
}

int g_unk036985fc;

extern "C" int FUN_00597050(void) {
    return g_unk036985fc;
}

extern "C" void FUN_00597060(void) {
}

extern "C" int FUN_00597070(void) {
    return 0;
}

int g_unk0369c6a0;

extern "C" void FUN_00597080(void) {
    g_unk0369c6a0 = 1;
}

NUMTX g_unk0369c620;

/* Moves a point by the matrix above. */
extern "C" void FUN_00597090(NUVEC *v, NUVEC *v0) {
    v->x = g_unk0369c620._00 * v0->x + g_unk0369c620._10 * v0->y + g_unk0369c620._20 * v0->z + g_unk0369c620._30;
    v->y = g_unk0369c620._01 * v0->x + g_unk0369c620._11 * v0->y + g_unk0369c620._21 * v0->z + g_unk0369c620._31;
    v->z = g_unk0369c620._02 * v0->x + g_unk0369c620._12 * v0->y + g_unk0369c620._22 * v0->z + g_unk0369c620._32;
}

extern "C" void *FUN_00597130(void) {
    FUN_00597150("renderpsdma does not work, returning NULL");
    return NULL;
}

/* Printed a message in a debug build. */
static void FUN_00597150(const char *format) {
}

extern "C" int FUN_00597160(void) {
    return 0;
}

extern "C" void FUN_00597170(void) {
}

extern "C" void FUN_00597180(void) {
}

/* A stick axis (0-255) with a dead zone around the centre, scaled to -127..127. */
extern "C" int NuPs2ApplyDeadZone(int v, int deadrng) {
    v -= 0x80;
    if (v > deadrng) {
        return (v - deadrng) * 0x7f / (0x7f - deadrng);
    }
    if (v < -deadrng) {
        return (v + deadrng) * 0x7f / (0x7f - deadrng);
    }
    return 0;
}

extern "C" int FUN_005971e0(void) {
    return 1;
}

extern "C" int FUN_005971f0(void) {
    return 1;
}

extern "C" void FUN_00597200(void) {
}

extern "C" void FUN_00597210(void) {
}

extern "C" void FUN_00597220(void) {
}

extern "C" int FUN_00597230(void) {
    return 0;
}

extern "C" int FUN_00597240(void) {
    return 0;
}

extern "C" int FUN_00597250(void) {
    return 0;
}

extern "C" int FUN_00597260(void) {
    return 0;
}

extern "C" int FUN_00597270(void) {
    return 0;
}

extern "C" void FUN_00597280(void) {
}
