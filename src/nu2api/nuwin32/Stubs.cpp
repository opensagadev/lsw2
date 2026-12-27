// from matohero src/nu2api/nuwin32/pcapi.cpp
#include "common.h"
#include "nu2api/nucore/nutypes.h"
extern "C" {
#include "nu2api/nucore/nupad.h"
    extern "C" int NuPCReadPad(NUPAD *pad, int port);

    void PCFlagSetPair(void);

    void PCFlagClearPair(void);
}

/* Printed a message in a debug build. */
static void FUN_00596fc0(const char *format, ...) {
}

/* Printed a message in a debug build. */
static void FUN_00596fd0(const char *format, ...) {
}

int pc_flag_0;

int pc_flag_1;

int pc_flag_pair_enabled;

int pc_flag_0_count;

int pc_flag_1_count;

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

static unsigned char pc_scratchpad[0x4000];

unsigned int pc_scratch_top = (unsigned int)pc_scratchpad;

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

extern "C" void NuScratchRelease(void) {
    pc_scratch_top = ((unsigned int *)pc_scratch_top)[-1];
}

extern "C" int NuPs2ReadPad(NUPAD *pad) {
    return NuPCReadPad(pad, -1);
}

unsigned int pc_dmatag_start;

struct PC_QWORD {
    unsigned int w[4];
};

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
