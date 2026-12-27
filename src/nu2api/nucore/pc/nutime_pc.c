// from matohero src/nu2api/nucore/pc/nutime_pc.c
#include <windows.h>

#include "nu2api/nucore/nutime.h"

/* The performance counter's frequency, the same in ticks per microsecond, and its value
 * at the start. */
static LARGE_INTEGER pc_frequency;
static LARGE_INTEGER pc_frequency_us;
static LARGE_INTEGER pc_base;

void NuTimeGetTicksPS(unsigned int *low, unsigned int *high) {
    LARGE_INTEGER now;
    __int64 ticks;

    QueryPerformanceCounter(&now);
    if (now.QuadPart > pc_base.QuadPart) {
        now.QuadPart -= pc_base.QuadPart;
    } else {
        now.QuadPart += 0x7fffffffffffffffi64 - pc_base.QuadPart;
    }
    ticks = now.QuadPart / pc_frequency_us.QuadPart;
    *low = (unsigned int)ticks;
    *high = (unsigned int)(ticks >> 32);
}

void NuTimeInitPS(void) {
    QueryPerformanceFrequency(&pc_frequency);
    pc_frequency_us.QuadPart = pc_frequency.QuadPart / 1000000;
    QueryPerformanceCounter(&pc_base);
}

void FUN_00590440(NUPCTIMER *timer) {
    QueryPerformanceFrequency((LARGE_INTEGER *)&timer->frequency);
    QueryPerformanceCounter((LARGE_INTEGER *)&timer->start);
}

float FUN_00590460(NUPCTIMER *timer) {
    LARGE_INTEGER now;

    QueryPerformanceCounter(&now);
    return (float)(now.QuadPart - timer->start) / (float)timer->frequency;
}
