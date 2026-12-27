// from matohero src/nu2api/nucore/pc/bgproc_pc.c
#include <windows.h>
#include <string.h>

#include "nu2api/nucore/bgproc.h"
#include "nu2api/gamelib/listman.h"

int multithreaded = 1;

static HANDLE bg_event;

static NULSTHDR *bg_list;

static CRITICAL_SECTION bg_cs;

BGPROCINFO *bgPostRequest(bgprocdofn *dofn, bgprocackfn *ackfn, void *data, int datasize) {
    BGPROCINFO *i;

    EnterCriticalSection(&bg_cs);
    i = (BGPROCINFO *)NuLstAllocTail(bg_list);
    if (i != NULL) {
        i->DoFn = dofn;
        i->AckFn = ackfn;
        i->posted = 0;
        i->abort = 0;
        i->vars = NULL;
        i->var_cnt = 0;
        if (data != NULL && datasize != 0) {
            memcpy(i->wkspace, data, datasize);
        }
    }
    LeaveCriticalSection(&bg_cs);
    SetEvent(bg_event);
    return i;
}
