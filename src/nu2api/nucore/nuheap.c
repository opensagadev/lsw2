// from matohero src/nu2api/nucore/nuheap.c
#include "nu2api/nucore/nuheap.h"

#include <stddef.h>

#define INUSE 0x80000000
#define OVERHEAD (sizeof(NUHEAPBLOCK) + sizeof(NUHEAPBLOCK *))

static __inline unsigned int GetSize(NUHEAPBLOCK *hb) {
    return hb->size & 0x7fffffff;
}

static __inline void SetUsed(NUHEAPBLOCK *hb) {
    hb->size |= INUSE;
}

static __inline void SetFree(NUHEAPBLOCK *hb) {
    hb->size &= 0x7fffffff;
}

/* Two statements: the original reloads hb->size for the mask instead of sharing the load GetSize(hb)
 * made (as `(hb->size & INUSE) | size` did). */
static __inline void SetSize(NUHEAPBLOCK *hb, unsigned int size) {
    hb->size &= INUSE;
    hb->size |= size;
}

static __inline void SetFooter(NUHEAPBLOCK *hb) {
    *(NUHEAPBLOCK **)((char *)hb + sizeof(NUHEAPBLOCK) + GetSize(hb)) = hb;
}

static __inline void RemoveFromFreeList(NUHEAPBLOCK *hb) {
    if (hb->prevfree != NULL) {
        hb->prevfree->nextfree = hb->nextfree;
    }
    if (hb->nextfree != NULL) {
        hb->nextfree->prevfree = hb->prevfree;
    }
}

static void SplitFreeBlock(NUHEAPBLOCK *block, unsigned int *size, NUHEAPBLOCK **used, NUHEAPBLOCK **remainder, unsigned int align) {
    unsigned int freesize;
    unsigned int original;
    unsigned int aligned;

    freesize = GetSize(block) - *size - OVERHEAD;
    *remainder = block;
    *used = (NUHEAPBLOCK *)((char *)block + freesize + OVERHEAD);
    if (align > 0) {
        original = (unsigned int)(*used + 1);
        aligned = (original + align - 1) & ~(align - 1);
        *used = (NUHEAPBLOCK *)((char *)*used + aligned - original);
        freesize += aligned - original;
        *size += original - aligned;
    }
    SetUsed(*used);
    SetSize(*used, *size);
    (*used)->nextfree = NULL;
    (*used)->prevfree = NULL;
    SetFooter(*used);
    SetFree(*remainder);
    SetSize(*remainder, freesize);
    (*remainder)->nextfree = NULL;
    (*remainder)->prevfree = NULL;
    SetFooter(*remainder);
}

void *NuHeapAllocAlignedNamed(NUHEAP heap, unsigned int size, unsigned int align, char *name) {
    NUHEAPBLOCK *list = (NUHEAPBLOCK *)((char *)((_NUHEAP *)heap)->buffer + sizeof(_NUHEAP));
    NUHEAPBLOCK *block;
    unsigned int reqsize;
    NUHEAPBLOCK *used;
    NUHEAPBLOCK *remainder;

    if (size == 0) {
        return NULL;
    }
    size += align;
    reqsize = size + OVERHEAD;
    for (block = list; block != NULL; block = block->nextfree) {
        if (GetSize(block) > reqsize) {
            break;
        }
    }
    if (block == NULL) {
        return NULL;
    }
    RemoveFromFreeList(block);
    SplitFreeBlock(block, &size, &used, &remainder, align);
    if (list->nextfree != NULL) {
        list->nextfree->prevfree = remainder;
    }
    remainder->nextfree = list->nextfree;
    remainder->prevfree = list;
    list->nextfree = remainder;
    ((_NUHEAP *)heap)->alloc_count++;
    ((_NUHEAP *)heap)->total_allocated += GetSize(used) + OVERHEAD;
    return used + 1;
}

void NuHeapFree(NUHEAP heap, void *mem) {
    NUHEAPBLOCK *list = (NUHEAPBLOCK *)((char *)((_NUHEAP *)heap)->buffer + sizeof(_NUHEAP));
    NUHEAPBLOCK *block;
    NUHEAPBLOCK *next;

    NUHEAPBLOCK *prev = NULL;

    if (mem == NULL) {
        return;
    }
    if ((char *)mem < (char *)((_NUHEAP *)heap)->buffer ||
        (char *)mem > (char *)((_NUHEAP *)heap)->buffer + ((_NUHEAP *)heap)->buffer_size) {
        return;
    }
    block = (NUHEAPBLOCK *)((char *)mem - sizeof(NUHEAPBLOCK));
    SetFree(block);
    ((_NUHEAP *)heap)->alloc_count--;
    ((_NUHEAP *)heap)->total_allocated -= GetSize(block);
    ((_NUHEAP *)heap)->total_allocated -= sizeof(NUHEAPBLOCK);
    ((_NUHEAP *)heap)->total_allocated -= sizeof(NUHEAPBLOCK *);
    if (list->nextfree != NULL) {
        list->nextfree->prevfree = block;
    }
    block->nextfree = list->nextfree;
    block->prevfree = list;
    list->nextfree = block;

    next = (NUHEAPBLOCK *)((char *)block + GetSize(block) + OVERHEAD);
    if (!(next->size & INUSE)) {
        RemoveFromFreeList(next);
        SetSize(block, GetSize(block) + GetSize(next) + OVERHEAD);
        SetFooter(block);
    }
    prev = *(NUHEAPBLOCK **)((char *)block - sizeof(NUHEAPBLOCK *));
    if (!(prev->size & INUSE)) {
        RemoveFromFreeList(block);
        SetSize(prev, GetSize(prev) + GetSize(block) + OVERHEAD);
        SetFooter(prev);
    }
}

void *NuHeapAllocAligned(NUHEAP heap, unsigned int size, unsigned int align) {
    return NuHeapAllocAlignedNamed(heap, size, align, NULL);
}
