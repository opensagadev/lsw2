// from matohero src/nu2api/nucore/nuptrblock.c
#include "nu2api/nucore/nuptrblock.h"

#include "nu2api/nucore/nutypes.h"

void *NuPtrBlockRead(NUFILE fh) {
    VARIPTR buff;
    VARIPTR start;
    int i;
    int npointers;
    unsigned int *ptr;

    buff.voidptr = NuMemFileAddr(fh);
    start.intaddr = buff.intaddr + 4;
    buff.intaddr += *buff.u32;
    npointers = *buff.s32++;
    for (i = 0; i < npointers; i++) {
        ptr = (unsigned int *)(buff.intaddr + *buff.u32);
        *ptr += (unsigned int)ptr;
        buff.u32++;
    }
    return start.voidptr;
}

void *NuPtrBlockFix(void *data) {
    VARIPTR buff;
    VARIPTR start;
    int i;
    int npointers;
    unsigned int *ptr;

    buff.voidptr = data;
    start.intaddr = buff.intaddr + 4;
    buff.intaddr += *buff.u32;
    npointers = *buff.s32++;
    for (i = 0; i < npointers; i++) {
        ptr = (unsigned int *)(buff.intaddr + *buff.u32);
        if (*ptr != 0) {
            *ptr += (unsigned int)ptr;
        }
        buff.u32++;
    }
    return start.voidptr;
}
