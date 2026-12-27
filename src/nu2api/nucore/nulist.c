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

typedef struct Unk_0058f4e0_s {
    i32 value; // 0x0
} Unk_0058f4e0_t;

i32 Unk_0058f4e0(Unk_0058f4e0_t *p) {
    return p->value;
}

NULISTLNK *NuListGetNext(NULISTHDR *hdr, NULISTLNK *lnk) {
    if (lnk != NULL) {
        return lnk->next;
    }
    return hdr->head;
}
