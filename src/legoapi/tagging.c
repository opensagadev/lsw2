// from saga-pc src/legoapi/tagging.cpp
#include "nu2api/numath/numath.h"

typedef struct gameobject_s GAMEOBJECT;

typedef struct tag_transfer_s {
    GAMEOBJECT *source;
    NUVEC previous[3];
    float height_fraction[3];
    float elapsed;
} TAG_TRANSFER;

extern TAG_TRANSFER TagTransfers[2];

void Tag_ResetTransfers(void) {
    TagTransfers[0].elapsed = 0.5f;
    TagTransfers[1].elapsed = 0.5f;
}
