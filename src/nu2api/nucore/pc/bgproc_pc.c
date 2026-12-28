// from matohero src/nu2api/nucore/pc/bgproc_pc.c
#include <windows.h>
#include <string.h>

#include "nu2api/nucore/bgproc.h"
#include "nu2api/gamelib/listman.h"

int multithreaded = 1;

static HANDLE bg_event;

static NULSTHDR *bg_list;

static CRITICAL_SECTION bg_cs;

static volatile BGPROCINFO *bg_active;

static int bg_init;

static HANDLE bg_thread;

static DWORD bg_threadid;

/* The request in work, else the first one waiting. */
BGPROCINFO *bgGetProcActive(void) {
    if (bg_active != NULL) {
        return (BGPROCINFO *)bg_active;
    }
    return (BGPROCINFO *)NuLstGetNext(bg_list, NULL);
}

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

static DWORD WINAPI bgThreadMain(void *arg) {
    WaitForSingleObject(bg_event, INFINITE);
    EnterCriticalSection(&bg_cs);
    bg_active = (BGPROCINFO *)NuLstGetNext(bg_list, NULL);
    LeaveCriticalSection(&bg_cs);
    for (;;) {
        do {
            bg_active->posted = 1;
            if (bg_active->DoFn != NULL) {
                (*bg_active->DoFn)((BGPROCINFO *)bg_active);
            }
            if (bg_active->AckFn != NULL) {
                (*bg_active->AckFn)((BGPROCINFO *)bg_active);
            }
            EnterCriticalSection(&bg_cs);
            NuLstFree((NULNKHDR *)bg_active);
            bg_active = (BGPROCINFO *)NuLstGetNext(bg_list, NULL);
            LeaveCriticalSection(&bg_cs);
        } while (bg_active != NULL);
        do {
            WaitForSingleObject(bg_event, INFINITE);
            EnterCriticalSection(&bg_cs);
            bg_active = (BGPROCINFO *)NuLstGetNext(bg_list, NULL);
            LeaveCriticalSection(&bg_cs);
        } while (bg_active == NULL);
    }
}

void bgProcInit(void) {
    if (!bg_init) {
        bg_init = 1;
        bg_list = NuLstCreate(16, sizeof(BGPROCINFO));
        InitializeCriticalSection(&bg_cs);

        bg_event = CreateEventA(NULL, FALSE, FALSE, "BGWorkToDo");
        bg_thread = CreateThread(NULL, 0x10000, bgThreadMain, NULL, 0, &bg_threadid);
    }
}

void NuFrameEndBgLoadPS(int min_delay) {
    if (bg_active != NULL || NuLstGetNext(bg_list, NULL) != NULL) {
        Sleep(1);
    }
}
