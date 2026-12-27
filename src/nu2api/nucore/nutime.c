// from matohero src/nu2api/nucore/nutime.c
#include "nu2api/nucore/nutime.h"
#include "nu2api/nucore/nuapi.h"

int g_unk0065d59c = -1;

float NuTimeGetFrameTime(void) {
    return nuapi.last_frame_time;
}

void NuTimeGet(NUTIME *t) {
    NuTimeGetTicksPS(&t->low, (unsigned int *)&t->high);
}

void NuTimeSub(NUTIME *t, NUTIME *a, NUTIME *b) {
    if (a->low >= b->low) {
        t->low = a->low - b->low;
        t->high = a->high - b->high;
    } else {
        t->low = a->low - b->low + g_unk0065d59c + 1;
        t->high = a->high - b->high - 1;
    }
}
