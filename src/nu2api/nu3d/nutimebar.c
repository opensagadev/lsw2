// from matohero src/nu2api/nu3d/nutimebar.c
#include "nu2api/nu3d/nutimebar.h"

#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/nuqfnt.h"

#include <string.h>

static NUTIMEBARSET *NuTimeBar_SetList[16];

static int NuTimeBar_Initialised;

static NUCOLOUR32 NuTimeBar_EngineColours[7] = {
    0x00007f7f, 0x7f00007f, 0x007f7f7f, 0x3f3f007f, 0x007f007f, 0x0000007f, 0x00000000,
};

static NUCOLOUR32 NuTimeBar_DefaultColours[16] = {
    0x00000040, 0x22222240, 0x00004440, 0x00008840, 0x44000040, 0x88000040, 0x44004440, 0x88008840,
    0x00440040, 0x00880040, 0x00444440, 0x00888840, 0x44440040, 0x88880040, 0x44444440, 0x88888840,
};

static void NuError(char *msg) {
}

/* Makes a set of maxslots slots, in buff or allocated, and gives it the first free
 * handle (slot index - 1, so the first set is -1). */
static int CreateTimeBar(VARIPTR *buff, VARIPTR buffend, NUCOLOUR32 *colours, int maxslots) {
    NUTIMEBARSET *tbset;
    int tbh;
    int i;

    if (buff != NULL) {
        tbset = (NUTIMEBARSET *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + sizeof(NUTIMEBARSET);
        memset(tbset, 0, sizeof(NUTIMEBARSET));
        tbset->time[0] = (unsigned int *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->time[1] = (unsigned int *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->start = (NUTIME *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(NUTIME);
        tbset->peak = (unsigned int *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->tmppeak = (unsigned int *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->colours = (NUCOLOUR32 *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->buf = (int *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->txt = (char **)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->bufferalloc = 1;
    } else {
        tbset = NuMemAllocFn(sizeof(NUTIMEBARSET), ".\\nutimebar.c", 196);
        memset(tbset, 0, sizeof(NUTIMEBARSET));
        tbset->time[0] = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 199);
        tbset->time[1] = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 200);
        tbset->start = NuMemAllocFn(maxslots * sizeof(NUTIME), ".\\nutimebar.c", 201);
        tbset->peak = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 202);
        tbset->tmppeak = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 203);
        tbset->colours = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 204);
        tbset->buf = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 205);
        tbset->txt = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 206);
        tbset->bufferalloc = 0;
    }
    memset(tbset->time[0], 0, maxslots * sizeof(unsigned int));
    memset(tbset->time[1], 0, maxslots * sizeof(unsigned int));
    memset(tbset->start, 0, maxslots * sizeof(unsigned int));
    memset(tbset->peak, 0, maxslots * sizeof(unsigned int));
    memset(tbset->tmppeak, 0, maxslots * sizeof(unsigned int));
    memset(tbset->colours, 0, maxslots * sizeof(unsigned int));
    memset(tbset->buf, 0, maxslots * sizeof(unsigned int));
    memset(tbset->txt, 0, maxslots * sizeof(unsigned int));
    for (i = 0; i < 16; i++) {
        if (NuTimeBar_SetList[i] == NULL) {
            NuTimeBar_SetList[i] = tbset;
            tbh = i - 1;
            goto found;
        }
    }
    tbh = 0;
    NuError("NuTimeBar : Too many time bar sets");
found:
    if (colours != NULL) {
        memcpy(tbset->colours, colours, maxslots * sizeof(unsigned int));
    } else if (tbh == -1) {
        memcpy(tbset->colours, NuTimeBar_EngineColours, maxslots * sizeof(unsigned int));
    } else {
        memcpy(tbset->colours, NuTimeBar_DefaultColours, maxslots * sizeof(unsigned int));
    }
    tbset->maxslots = maxslots;
    tbset->renderreset = tbh > 0;
    return tbh;
}

int TimeBarAddSet(NUTIMEBARSET *timebar) {
    int index;
    for (index = 0; index < 16; ++index) {
        if (NuTimeBar_SetList[index] == NULL) {
            NuTimeBar_SetList[index] = timebar;
            return index - 1;
        }
    }
    NuError(__FUNCTION__);
    return 0;
}

int NuTimeBarCreateSetEx(VARIPTR *buffer, VARIPTR unused_buffer, int *colours) {
    return CreateTimeBar(buffer, unused_buffer, colours, 16);
}

int NuTimeBarCreateSet(NUCOLOUR32 *colours) {
    VARIPTR end;

    end.voidptr = NULL;
    return CreateTimeBar(NULL, end, colours, 16);
}

/* Switches a slot (or with -1, 0 every slot of the engine's set) to its other time
 * buffer and clears it. */
void NuTimeBarSlotReset(int tbh, int slotix) {
    NUTIMEBARSET *tbset;
    int i;

    if (NuTimeBar_Initialised) {
        if (tbh == -1 && slotix == 0) {
            tbset = NuTimeBar_SetList[tbh + 1];
            for (i = 0; i < tbset->maxslots; i++) {
                tbset->buf[i] ^= 1;
                tbset->time[tbset->buf[i] == 0][i] = 0;
            }
        } else {
            tbset = NuTimeBar_SetList[tbh + 1];
            tbset->buf[slotix] ^= 1;
            tbset->time[tbset->buf[slotix] == 0][slotix] = 0;
        }
    }
}

void _NuTimeBarSlotBegin(int tbh, int slotix, char *txt) {
    NUTIMEBARSET *tbset;

    if (NuTimeBar_Initialised) {
        tbset = NuTimeBar_SetList[tbh + 1];
        NuTimeGet(&tbset->start[slotix]);
        tbset->txt[slotix] = txt;
    }
}

int _NuTimeBarSlotEnd(int tbh, int slotix) {
    NUTIMEBARSET *tbset;
    NUTIME time;
    NUTIME delta;

    if (!NuTimeBar_Initialised) {
        return 0;
    }
    tbset = NuTimeBar_SetList[tbh + 1];
    NuTimeGet(&time);
    NuTimeSub(&delta, &time, &tbset->start[slotix]);
    tbset->time[1 - tbset->buf[slotix]][slotix] += delta.low;
    return tbset->time[1 - tbset->buf[slotix]][slotix];
}

void NuTimeBarSlotSet(int set, int slot, int value) {
    NUTIMEBARSET *timebar;

    if (NuTimeBar_Initialised == 0) {
        return;
    }
    timebar = NuTimeBar_SetList[set + 1];
    timebar->time[1 - timebar->buf[slot]][slot] = value;
}

int NuTimeBarSlotLastValueMicroseconds(int set, int slot) {
    NUTIMEBARSET *timebar = NuTimeBar_SetList[set + 1];
    return timebar->time[timebar->buf[slot]][slot];
}

/* Makes the engine's set (handle -1, 7 slots) and the default one (handle 0). */
void NuTimeBarInit(void) {
    VARIPTR end;

    end.voidptr = NULL;
    memset(NuTimeBar_SetList, 0, sizeof(NuTimeBar_SetList));
    CreateTimeBar(NULL, end, NULL, 7);
    CreateTimeBar(NULL, end, NULL, 16);
    NuTimeBar_Initialised = 1;
}
