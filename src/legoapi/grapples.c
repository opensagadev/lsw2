// from saga-pc src/legoapi/grapples.cpp
#include "nu2api/nucore/nutypes.h"

void *GizmoBufferAlloc(VARIPTR *buffer, VARIPTR *end, unsigned int size);

void *Grapples_AllocateProgressData(VARIPTR *buffer, VARIPTR *end) {
    return GizmoBufferAlloc(buffer, end, 0x8);
}
