// from matohero src/nu2api/nuwin32/pcapi.cpp
#include "nu2api/nu3d/nulightparam.h"

/* Chains the particle sets' DMA tags: each points at the next, the last ends the chain. */
void LinkDmaParticalSets(int **table, int count) {
    int *tag;
    int i;
    tag = table[count - 1];
    *tag = (*tag & 0x8fffffff) + 0x60000000;
    for (i = count - 2; i >= 0; i--) {
        tag = table[i];
        *tag = (*tag & 0x8fffffff) + 0x20000000;
        tag[1] = (int)table[i + 1];
    }
}
