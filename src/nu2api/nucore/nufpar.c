// from matohero src/nu2api/nucore/nufpar.c
#include "nu2api/nucore/nufpar.h"

#include <string.h>

void NuFParSuspend(NUFPAR *fp) {
    if (fp->fh > 0x400 && fp->fh < 0x800) {
        return;
    }
    NuFileClose(fp->fh);
    fp->fh = 0;
}

static __inline void NuFreeFPar(NUFPAR *fp) {
    fp->fbuff = NULL;
}

__inline void NuFParClose(NUFPAR *fp) {
    NuFreeFPar(fp);
}

void NuFParDestroy(NUFPAR *fp) {
    NUFILE fh = fp->fh;

    NuFParClose(fp);
    NuFileClose(fh);
}

NUFPAR *NuFParCreate(char *fname) {
    NUFILE fh;
    NUFPAR *fp;

    if (NuFileExists(fname)) {
        fh = NuFileOpen(fname, NUFILE_READ);
        if (fh != 0) {
            fp = NuFParOpen(fh);
            if (fp != NULL) {
                NuStrCpy(fp->fname, fname);
                return fp;
            }
            NuFileClose(fh);
        }
    }
    return NULL;
}
