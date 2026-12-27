// from matohero src/nu2api/nucore/nulist.c
#include "nu2api/nucore/nulist.h"

#include "nu2api/nucore/nutypes.h"

void NuListAppend(NULISTHDR *hdr, NULISTLNK *newlnk) {
    newlnk->next = NULL;
    newlnk->prev = hdr->tail;
    if (hdr->tail != NULL) {
        hdr->tail->next = newlnk;
    }
    hdr->tail = newlnk;
    if (hdr->head == NULL) {
        hdr->head = newlnk;
    }
}

void NuListInsert(NULISTHDR *hdr, NULISTLNK *newlnk) {
    newlnk->next = hdr->head;
    newlnk->prev = NULL;
    if (hdr->head != NULL) {
        hdr->head->prev = newlnk;
    }
    hdr->head = newlnk;
    if (hdr->tail == NULL) {
        hdr->tail = newlnk;
    }
}

void NuListRemove(NULISTHDR *hdr, NULISTLNK *lnk) {
    if (lnk->next != NULL) {
        lnk->next->prev = lnk->prev;
    } else {
        hdr->tail = lnk->prev;
    }
    if (lnk->prev != NULL) {
        lnk->prev->next = lnk->next;
    } else {
        hdr->head = lnk->next;
    }
}

NULISTLNK *NuListGetNext(NULISTHDR *hdr, NULISTLNK *lnk) {
    if (lnk != NULL) {
        return lnk->next;
    }
    return hdr->head;
}
