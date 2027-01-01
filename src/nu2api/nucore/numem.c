// from matohero src/nu2api/nucore/numem.c
#include "nu2api/nucore/numem.h"

#include <stdlib.h>
#include <string.h>

typedef union {
    char *s8;
    int *i32;
    int intval;
    void *vptr;
    MEMBLK_HEAD *head;
    MEMBLK_TAIL *tail;
} MEMPTR;

static char blk_hdr[13] = "MEMBLKHEADER";

static char blk_end[13] = "MEMBLKTAIL01";

/* Nothing in the game reads these. */
int g_unk0065d348[2] = {1, 1};
int g_unk0065d350[4] = {0, 1, 2, 3};

static MEMEXTERNAL memext;

static MEMBLK_HEAD *alloc_list;

static int totalloc;

static MEMDISCARDABLE *discardbuff;

static int alloccnt;

static MEMEXTERNAL *memexternal;

NUHEAP NuMem_Heap;

int highallocaddr;

static int peakallocaddr;

int NuFileCopyEx(char *destination, char *source, void *buffer, int capacity);

int NuFileCopy(char *destination, char *source) {
    char buffer[1024];

    return NuFileCopyEx(destination, source, buffer, sizeof(buffer));
}

void NuMemSetExternal(VARIPTR *ptr, VARIPTR *end) {
    if (ptr != NULL) {
        memext.ptr = ptr;
        memexternal = &memext;
        if (end != NULL) {
            memext.end = *end;
        }
    } else {
        memexternal = NULL;
    }
}

void *NuMemAllocFn(int size, char *file, int line) {
    MEMPTR rv;
    int endaddr;
    void *ptr;
    MEMBLK_TAIL *tail;

    if (memexternal != NULL) {
        memexternal->ptr->intaddr = (memexternal->ptr->intaddr + 0xf) & ~0xf;
        if (memexternal->end.intaddr - memexternal->ptr->intaddr >= size) {
            ptr = memexternal->ptr->voidptr;
            memexternal->ptr->intaddr += size;
            return ptr;
        }
        return NULL;
    }

    if (discardbuff != NULL) {
        size = (size + 0xf) & ~0xf;
        if (size < discardbuff->bufffree) {
            ptr = discardbuff->freeptr;
            discardbuff->freeptr += size;
            discardbuff->bufffree -= size;
            return ptr;
        }
        return NULL;
    }

    if (NuMem_Heap != NULL) {
        rv.vptr = NuHeapAllocAligned(NuMem_Heap, size + strlen(file) + 0x2d, 4);
    } else {
        rv.vptr = malloc(size + strlen(file) + 0x2d);
        if (rv.vptr != NULL) {
            memset(rv.vptr, 0, size + strlen(file) + 0x2d);
        }
    }

    if (rv.vptr != NULL) {
        memset(rv.vptr, 0, size + strlen(file) + 0x2d);
        totalloc += size;
        rv.head->size = size;
        tail = (MEMBLK_TAIL *)(rv.s8 + sizeof(MEMBLK_HEAD) + size);
        memcpy(rv.head->mark, blk_hdr, 12);
        memcpy(tail->mark, blk_end, 12);
        strcpy((char *)(tail + 1), file);
        rv.head->cnt = alloccnt++;
        rv.head->line = line;
        rv.head->succ = alloc_list;
        if (alloc_list != NULL) {
            alloc_list->prev = rv.head;
        }
        rv.head->prev = NULL;
        alloc_list = rv.head;
        rv.s8 += sizeof(MEMBLK_HEAD);
    }

    endaddr = rv.intval + size;
    if (endaddr > highallocaddr) {
        highallocaddr = endaddr;
    }
    if (endaddr > peakallocaddr) {
        peakallocaddr = endaddr;
    }
    return rv.vptr;
}

/* Walks the allocated blocks; a debug build listed them. */
void FUN_0058de10(int unused) {
    MEMBLK_HEAD *head;

    for (head = alloc_list; head != NULL; head = head->succ) {
    }
}

void NuMemFreeFn(void *addr, char *file, int line) {
    MEMPTR head;

    if (addr != NULL) {
        head.vptr = addr;
        head.head--;
        if (head.head->succ != NULL) {
            head.head->succ->prev = head.head->prev;
        }
        if (head.head->prev != NULL) {
            head.head->prev->succ = head.head->succ;
        } else {
            alloc_list = head.head->succ;
        }
        head.head->succ = NULL;
        head.head->prev = NULL;
        totalloc -= head.head->size;
        if (NuMem_Heap != NULL) {
            NuHeapFree(NuMem_Heap, head.vptr);
        } else {
            free(head.vptr);
        }
    }
}

void NuMemMove(void *dest, void *src, int size) {
    char *d;
    char *s;

    d = (char *)dest;
    s = (char *)src;
    if (d < s) {
        while (size != 0) {
            *d = *s;
            d++;
            s++;
            size--;
        }
    } else {
        d += size;
        s += size;
        while (size != 0) {
            d--;
            s--;
            *d = *s;
            size--;
        }
    }
}

void NuMemSet128(void *dest, unsigned char value, int count) {
    memset(dest, value, count * 16);
}
