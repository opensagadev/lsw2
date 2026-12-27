// from matohero src/nu2api/nucore/pc/nufile_pc.c
#include <stdio.h>
#include <windows.h>

#include "nu2api/nucore/nufile.h"

int DEV_FormatName(NUFILE_DEVICE *dev, char *fullname, char *fname, int buffsize);
int DEVHOST_Interrogate(NUFILE_DEVICE *dev);

NUFILE_DEVICE host_device = {
    0,
    0,
    0xe,
    0,
    '\\',
    0x400,
    -1,
    -1,
    -1,
    {0, 0, 0, 0},
    "",
    4,
    6,
    "",
    "Host pc filesystem",
    "",
    "",
    "",
    DEV_FormatName,
    DEVHOST_Interrogate,
};

static FILE *fhandles[32]; /* the loops run to 64: the original walks past it */

static CRITICAL_SECTION nufile_cs;

static int nufile_lock_initialised;

void NuFileInitLock(void) {
    if (!nufile_lock_initialised) {
        InitializeCriticalSection(&nufile_cs);
        nufile_lock_initialised = 1;
    }
}

int NuFileExists(char *fname) {
    return NuFileSize(fname) > 0;
}

int DEV_FormatName(NUFILE_DEVICE *dev, char *fullname, char *fname, int buffsize) {
    char buff[512];
    char *chr;

    if (NuStrNICmp(fname, dev->name, NuStrLen(dev->name)) == 0) {
        chr = fname + NuStrLen(dev->name);
        if (*chr == '\\' || *chr == '/') {
            NuStrCpy(buff, fname);
        } else {
            NuStrCpy(buff, dev->root);
            NuStrCat(buff, dev->curdir);
            NuStrCat(buff, chr);
        }
    } else {
        NuStrCpy(buff, dev->root);
        NuStrCat(buff, dev->curdir);
        NuStrCat(buff, fname);
    }
    NuFileUpCase(dev, buff + NuStrLen(dev->root));
    NuFileReldirFix(dev, buff);
    if (NuStrLen(buff) < buffsize) {
        NuStrCpy(fullname, buff);
        return 1;
    }
    return 0;
}

int DEVHOST_Interrogate(NUFILE_DEVICE *dev) {
    return dev->status = 1;
}

static __inline int GetFreeHandle(void) {
    int i;

    for (i = 0; i < 64; i++) {
        if (fhandles[i] == NULL) {
            return i;
        }
    }
    return -1;
}

int NuPSFileOpen(char *filename, int flag) {
    char *mode;
    int fd;

    switch (flag) {
        case 0:

            mode = "rb";
            break;
        case 1:

            mode = "wb+";
            break;
        case 2:

            mode = "ab+";
            break;
    }
    fd = GetFreeHandle();
    fhandles[fd] = fopen(filename, mode);
    if (fhandles[fd] == NULL) {
        return -1;
    }
    return fd;
}

int NuPSFileClose(int fd) {
    int rv = fclose(fhandles[fd]);

    fhandles[fd] = NULL;
    return rv;
}

int NuPSFileRead(int fd, void *buf, int nbyte) {
    return fread(buf, 1, nbyte, fhandles[fd]);
}

int NuPSFileWrite(int fd, void *buf, int nbyte) {
    return fwrite(buf, 1, nbyte, fhandles[fd]);
}

int NuPSFileLSeek(int fd, int offset, int where) {
    if (where == 0) {
        fseek(fhandles[fd], offset, SEEK_SET);
    } else if (where == 1) {
        fseek(fhandles[fd], offset, SEEK_CUR);
    } else {
        fseek(fhandles[fd], offset, SEEK_END);
    }
    return (int)ftell(fhandles[fd]);
}

int NuFileCreateDir(char *dir) {
    SECURITY_ATTRIBUTES sa;

    sa.bInheritHandle = TRUE;
    sa.nLength = sizeof(SECURITY_ATTRIBUTES);
    sa.lpSecurityDescriptor = NULL;
    return CreateDirectoryA(dir, &sa);
}
