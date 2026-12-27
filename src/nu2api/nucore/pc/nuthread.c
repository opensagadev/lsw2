// from matohero src/nu2api/nucore/pc/nuthread.c
#include <windows.h>

#include "nu2api/nucore/nuthread.h"

void PCFlagThunkA(void);
void PCFlagThunkB(void);

nuthreaddisableswapfn *NuThreadDisableThreadSwap = PCFlagThunkB;

nuthreaddisableswapfn *NuThreadEnableThreadSwap = PCFlagThunkA;

unsigned int nu_current_thread_id;

/* Critical sections: a fixed table of Win32 CRITICAL_SECTIONs, handed out in order with
 * IDs from 1 (indexed as `[id - 1]`). Never destroyed. */

static CRITICAL_SECTION criticalsections[8];

static volatile int numcriticalsections;

int NuThreadCreateCriticalSection(void) {
    if (numcriticalsections <= 8) {
        numcriticalsections++;
        InitializeCriticalSection(&criticalsections[numcriticalsections - 1]);
        return numcriticalsections;
    }
    return 0;
}

void NuThreadCriticalSectionBegin(int SectionID) {
    if (SectionID > 0 && SectionID <= 8) {
        EnterCriticalSection(&criticalsections[SectionID - 1]);
    }
}

void NuThreadCriticalSectionEnd(int SectionID) {
    if (SectionID > 0 && SectionID <= 8) {
        LeaveCriticalSection(&criticalsections[SectionID - 1]);
    }
}
