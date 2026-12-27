#ifndef NUPTRBLOCK_H
#define NUPTRBLOCK_H

#include "nu2api/nucore/nufile.h"

void *NuPtrBlockRead(NUFILE fh);
void *NuPtrBlockFix(void *data);

#endif
