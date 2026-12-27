// from matohero src/nu2api/gamelib/listman.c
#include "nu2api/gamelib/listman.h"

#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nuthread.h"

NULNKHDR *NuLstAllocTail(NULSTHDR *hdr) {
    NULNKHDR *rv;
    unsigned int threadid;

    if (hdr->free != NULL) {
        threadid = nu_current_thread_id;
        if (hdr->safe_thread != threadid) {
            (*NuThreadDisableThreadSwap)();
        }

        rv = hdr->free;
        hdr->free = hdr->free->succ;
        if (hdr->free == NULL) {
            hdr->free_tail = NULL;
        } else {
            hdr->free->prev = NULL;
        }

        rv->prev = hdr->tail;
        if (hdr->tail != NULL) {
            hdr->tail->succ = rv;
        } else {
            hdr->head = rv;
        }
        rv->succ = NULL;

        hdr->tail = rv;
        rv->used = 1;
        hdr->usedcnt++;

        if (hdr->safe_thread != threadid) {
            (*NuThreadEnableThreadSwap)();
        }
        return rv + 1;
    }

    return NULL;
}

void NuLstFree(NULNKHDR *lnk) {
    NULSTHDR *hdr;
    unsigned int threadid;

    lnk--;
    hdr = lnk->owner;

    threadid = nu_current_thread_id;
    if (hdr->safe_thread != threadid) {
        (*NuThreadDisableThreadSwap)();
    }

    if (lnk->succ != NULL) {
        lnk->succ->prev = lnk->prev;
    } else {
        hdr->tail = lnk->prev;
    }

    if (lnk->prev != NULL) {
        lnk->prev->succ = lnk->succ;
    } else {
        hdr->head = lnk->succ;
    }

    lnk->prev = hdr->free_tail;
    lnk->succ = NULL;
    if (hdr->free_tail != NULL) {
        hdr->free_tail->succ = lnk;
    } else {
        hdr->free_tail = hdr->free = lnk;
    }
    hdr->free_tail = lnk;

    hdr->usedcnt--;
    lnk->used = 0;

    if (hdr->safe_thread != threadid) {
        (*NuThreadEnableThreadSwap)();
    }
}

NULNKHDR *NuLstGetByIdx(NULSTHDR *hdr, int idx) {
    NULNKHDR *rv = (NULNKHDR *)((char *)(hdr + 1) + hdr->eltotsize * idx);

    if (rv->used) {
        return rv + 1;
    }
    return NULL;
}

NULNKHDR *NuLstGetNext(NULSTHDR *hdr, NULNKHDR *lnk) {
    if (lnk != NULL) {
        --lnk;
        if (lnk->succ != NULL) {
            return lnk->succ + 1;
        }
    } else if (hdr->head != NULL) {
        return hdr->head + 1;
    }
    return NULL;
}
