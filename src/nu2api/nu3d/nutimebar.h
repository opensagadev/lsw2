#ifndef NUTIMEBAR_H
#define NUTIMEBAR_H

#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nucore/nutime.h"

typedef struct nutimebarset_s {
    int bufferalloc;
    int maxslots;
    unsigned int *time[2];
    NUTIME *start;
    unsigned int *peak;
    unsigned int *tmppeak;
    NUCOLOUR32 *colours;
    int *buf;
    char **txt;
    int renderreset;
} NUTIMEBARSET;

int NuTimeBarCreateSet(NUCOLOUR32 *colours);
void NuTimeBarSlotReset(int tbh, int slotix);
void _NuTimeBarSlotBegin(int tbh, int slotix, char *txt);
int _NuTimeBarSlotEnd(int tbh, int slotix);
void NuTimeBarSetRender(int tbh);
void NuTimeBarInit(void);

#endif
