// from saga-pc src/legoapi/grapples.cpp
#include "nu2api/nucore/nutypes.h"

void *GameBufferAlloc(VARIPTR *buffer, VARIPTR *end, unsigned int size);

void *Grapples_AllocateProgressData(VARIPTR *buffer, VARIPTR *end) {
    return GameBufferAlloc(buffer, end, 0x8);
}
