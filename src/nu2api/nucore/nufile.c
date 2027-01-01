// from matohero src/nu2api/nucore/nufile.c
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nuthread.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

NUFILE_DEVICE *default_device = &host_device;

/* Nothing in the game reads these. */
unsigned int g_unk0065d318 = 0x100ff;
unsigned int g_unk0065d31c = 0x100ff;
char *g_unk0065d320 = "PC";

int DontDoFileUpperCaseHack;

static NUDATHDR *curr_dat;

int NuFile_SwapEndianOnWrite;

static int file_criticalsection;

static FILEINFO file_info[33];

static int num_extensions;

static FILEEXTINFO extensions[64];

static int ext_init_needed = 1;

static BLKINFO nufile_blkinfo[1024];

int nufile_buffering_enabled;

int nufile_try_packed;

int nufileloadbuffer_error;

static int blkcnt = 1;
int g_unk0065d304 = 1;
int g_unk0065d308 = 16;
char *g_unk0065d30c = "ioprp300.img";

int nufile_lsn_allowed = 1;

int numdevices;

NUFILE_DEVICE devices[16];

NUMEMFILE memfiles[20];

NUDATFILE datfiles[20];

static int file_time_count;

static FILEBUFF file_buff[4];

int datsys_offset;

void NuFileUpCase(NUFILE_DEVICE *dev, char *name) {
    char sep;

    if (dev != NULL) {
        sep = dev->dirsep;
    } else {
        sep = '\\';
    }
    if (DontDoFileUpperCaseHack) {
        for (; *name != '\0'; name++) {
            if (*name == '\\' || *name == '/') {
                *name = sep;
            }
        }
    } else {
        for (; *name != '\0'; name++) {
            switch (*name) {
                case 'a':
                case 'b':
                case 'c':
                case 'd':
                case 'e':
                case 'f':
                case 'g':
                case 'h':
                case 'i':
                case 'j':
                case 'k':
                case 'l':
                case 'm':
                case 'n':
                case 'o':
                case 'p':
                case 'q':
                case 'r':
                case 's':
                case 't':
                case 'u':
                case 'v':
                case 'w':
                case 'x':
                case 'y':
                case 'z':
                    *name -= 0x20;
                    break;
                case '/':
                case '\\':
                    *name = sep;
                    break;
            }
        }
    }
}

void NuFileReldirFix(NUFILE_DEVICE *dev, char *name) {
    char *src;
    char *dst;

    src = dst = name;
    while (*src != '\0') {
        if (*src == dev->dirsep && src[1] == '.' && src[2] == '.' && src[3] == dev->dirsep) {
            dst = src;
            while (dst > name) {
                dst--;
                if (*dst == dev->dirsep) {
                    src += 3;
                    break;
                }
                if (*dst == ':') {
                    dst++;
                    src += 4;
                    break;
                }
            }
        }
        *dst = *src;
        dst++;
        src++;
    }
    *dst = '\0';
}

NUFILE_DEVICE *NuFileGetDeviceFromPath(char *path) {
    NUFILE_DEVICE *dev;
    int i;

    dev = NULL;
    for (i = 0; i < 8; i++) {
        if (path[i] == ':') {
            break;
        }
    }
    if (i < 8) {
        for (i = 0; i < numdevices; i++) {
            if (NuStrNICmp(path, devices[i].name, devices[i].matchlen) == 0) {
                dev = &devices[i];
                break;
            }
        }
    }
    return dev;
}

void NuFileGetCurrentDirectory(char *dir) {
    strcpy(dir, default_device->curdir);
}

void NuFileSetCurrentDirectory(char *dir) {
    char sep[2] = "\\";
    int len;

    if (*dir != '\0') {
        len = NuStrCpy(default_device->curdir, dir);
        if (len != 0 && dir[len - 1] != '\\' && dir[len - 1] != '/') {
            sep[0] = default_device->dirsep;
            NuStrCat(default_device->curdir, sep);
        }
    } else {
        default_device->curdir[0] = '\0';
    }
}

void NuFileGetCurrentPath(char *dir) {
    default_device->FormatName(default_device, dir, "", 0x7fff);
}

static void AquireFileBuffer(FILEINFO *info) {
    int i;
    int n;
    int time;
    FILEBUFF *buff;

    n = 0;
    time = file_time_count;
    for (i = 0; i < 4; i++) {
        if (file_buff[i].time < time) {
            time = file_buff[i].time;
            n = i;
        }
    }
    buff = &file_buff[n];
    if (buff->info != NULL) {
        buff->info->buff = NULL;
    }
    buff->time = file_time_count++;
    buff->info = info;
    info->buff = buff;
    if (info->buff_length != 0) {
        NuPSFileLSeek(info->fh, -info->buff_length, 1);
        NuPSFileRead(info->fh, buff->data, info->buff_length);
    }
}

NUFILE NuMemFileOpen(void *start, int buffsize, NUFILEMODE mode) {
    int i;

    if (buffsize > 0 && (mode == NUFILE_READ || mode == NUFILE_WRITE)) {
        for (i = 0; i < 20; i++) {
            if (!memfiles[i].used) {
                memfiles[i].start = (char *)start;
                memfiles[i].end = (char *)start + buffsize - 1;
                memfiles[i].curr = memfiles[i].start;
                memfiles[i].mode = mode;
                memfiles[i].used = 1;
                return i + 0x400;
            }
        }
    }
    return 0;
}

void *NuMemFileAddr(NUFILE fh) {
    return memfiles[fh - 0x400].curr;
}

__inline int NuMemFileWrite(NUFILE fh, void *data, int size) {
    fh -= 0x400;
    if (memfiles[fh].end - memfiles[fh].curr + 1 < size) {
        size = (int)(memfiles[fh].end - memfiles[fh].curr + 1);
    }
    if (size != 0) {
        memcpy(memfiles[fh].curr, data, size);
        memfiles[fh].curr += size;
    }
    return size;
}

__inline int NuFileWrite(NUFILE fh, void *data, int size) {
    if (fh >= 0x1000) {
        return NuMcWrite(fh - 0x1000, data, size, 0);
    }
    if (fh >= 0x400) {
        return NuMemFileWrite(fh, data, size);
    }
    return NuPSFileWrite(fh - 1, data, size);
}

static __inline void NuFileEndianSwap32(void *data) {
    unsigned char *src;
    unsigned int swapped;
    unsigned char *dst;

    src = (unsigned char *)data;
    dst = (unsigned char *)&swapped;
    dst[0] = src[3];
    dst[1] = src[2];
    dst[2] = src[1];
    dst[3] = src[0];
    *(unsigned int *)data = swapped;
}

int NuFileWriteFloat(NUFILE fh, float data) {
    float tmp = data;

    if (NuFile_SwapEndianOnWrite) {
        NuFileEndianSwap32(&tmp);
    }
    return NuFileWrite(fh, &tmp, 4);
}

int NuFileWriteInt(NUFILE fh, int data) {
    int tmp = data;

    if (NuFile_SwapEndianOnWrite) {
        NuFileEndianSwap32(&tmp);
    }
    return NuFileWrite(fh, &tmp, 4);
}

int NuFileWriteChar(NUFILE fh, char data) {
    return NuFileWrite(fh, &data, 1);
}

int NuFileWriteString(NUFILE fh, char *str) {
    return NuFileWrite(fh, str, strlen(str));
}

__inline int NuDatFileSeek(NUFILE fh, int offset, int origin) {
    NUDATFILE *df = &datfiles[fh - 0x800];
    int pos;

    switch (origin) {
        case 1:
            pos = df->pos + offset;
            break;
        case 2:
            pos = df->len + df->start - offset;
            break;
        default:
            pos = df->start + offset;
            break;
    }
    df->ndh->pos = NuFileSeek(df->ndh->fh, pos, 0);
    df->pos = df->ndh->pos;
    return df->pos;
}

int NuDatFileFindTree(NUDATHDR *ndh, char *fname) {
    char *slash;
    int pix;
    char name[256];
    char *n;

    if (*fname == '@') {
        fname += 4;
    }
    NuStrCpy(name, fname);
    NuFileUpCase(NULL, name);
    pix = ndh->filetree[0].childix;
    n = name;
    slash = NuStrStr(n, "\\");
    if (slash != NULL) {
        *slash = '\0';
    }
    do {
        if (NuStrICmp(NUDFNODE_TXT(ndh, pix), n) == 0) {
            if (slash == NULL) {
                if (ndh->filetree[pix].childix > 0) {
                    return -1;
                }
                return -ndh->filetree[pix].childix;
            }
            pix = ndh->filetree[pix].childix;
            n = slash + 1;
            slash = NuStrStr(n, "\\");
            if (slash != NULL) {
                *slash = '\0';
            }
        } else {
            pix = ndh->filetree[pix].sibix;
        }
    } while (pix != 0);
    return -1;
}

NUDATHDR *NuDatSet(NUDATHDR *dh) {
    NUDATHDR *old = curr_dat;

    curr_dat = dh;
    return old;
}

NUDATHDR *NuDatGet(void) {
    return curr_dat;
}

static void NuFileExtAdd(char *ext, char type, char platform) {
    FILEEXTINFO *di;
    char *c;
    int len;

    di = &extensions[num_extensions];
    len = NuStrLen(ext);
    di->len = len;
    c = di->extension;
    while (len != 0) {
        *c++ = ext[--len];
    }
    *c = '\0';
    di->type = type;
    di->platform = platform;
    num_extensions++;
}

/* Extensions per NUFILETYPE (anim, bsanim, character, scene, texture, cutscene, sfx,
 * soundstream) and platform; lookups convert to the platform-4 set. */
void NuFileExtInit(void) {
    if (ext_init_needed) {
        ext_init_needed = 0;
        memset(extensions, 0, sizeof(extensions));
        num_extensions = 0;

        NuFileExtAdd(".ca3", 0, 6);

        NuFileExtAdd(".cbs", 1, 6);

        NuFileExtAdd("_360.ghg", 2, 6);

        NuFileExtAdd("_360.gsc", 3, 6);

        NuFileExtAdd("_360.tex", 4, 6);

        NuFileExtAdd(".cc2", 5, 6);

        NuFileExtAdd(".wavx", 6, 6);

        NuFileExtAdd(".wavm", 7, 6);

        NuFileExtAdd(".an3", 0, 0);

        NuFileExtAdd(".bsa", 1, 0);

        NuFileExtAdd(".ghg", 2, 0);

        NuFileExtAdd(".gsc", 3, 0);

        NuFileExtAdd(".pnt", 4, 0);

        NuFileExtAdd(".cu2", 5, 0);

        NuFileExtAdd(".vag", 6, 0);

        NuFileExtAdd(".mib", 7, 0);

        NuFileExtAdd(".ca3", 0, 2);
        NuFileExtAdd(".cbs", 1, 2);

        NuFileExtAdd(".chg", 2, 2);

        NuFileExtAdd(".csc", 3, 2);

        NuFileExtAdd(".ctx", 4, 2);
        NuFileExtAdd(".cc2", 5, 2);

        NuFileExtAdd(".dsp", 6, 2);

        NuFileExtAdd(".gcm", 7, 2);

        NuFileExtAdd(".an3", 0, 1);
        NuFileExtAdd(".bsa", 1, 1);

        NuFileExtAdd(".hx2", 2, 1);

        NuFileExtAdd(".nx2", 3, 1);

        NuFileExtAdd(".dds", 4, 1);
        NuFileExtAdd(".cu2", 5, 1);
        NuFileExtAdd(".wavx", 6, 1);
        NuFileExtAdd(".wavm", 7, 1);

        NuFileExtAdd(".ca3", 0, 5);
        NuFileExtAdd(".cbs", 1, 5);

        NuFileExtAdd("_ps3.ghg", 2, 5);

        NuFileExtAdd("_ps3.gsc", 3, 5);

        NuFileExtAdd(".pnt", 4, 5);
        NuFileExtAdd(".cc2", 5, 5);
        NuFileExtAdd(".vag", 6, 5);
        NuFileExtAdd(".mib", 7, 5);

        NuFileExtAdd(".an3", 0, 4);
        NuFileExtAdd(".bsa", 1, 4);

        NuFileExtAdd(".hgp", 2, 4);

        NuFileExtAdd(".nup", 3, 4);
        NuFileExtAdd(".dds", 4, 4);
        NuFileExtAdd(".cu2", 5, 4);

        NuFileExtAdd(".wav", 6, 4);
        NuFileExtAdd(".mib", 7, 4);

        NuFileExtAdd(".an3", 0, 3);
        NuFileExtAdd(".bsa", 1, 3);

        NuFileExtAdd(".phg", 2, 3);

        NuFileExtAdd(".psc", 3, 3);
        NuFileExtAdd(".pnt", 4, 3);
        NuFileExtAdd(".cu2", 5, 3);
        NuFileExtAdd(".vag", 6, 3);

        NuFileExtAdd(".at3", 7, 3);
    }
}

int NuFileInitEx(int deviceid, int rebootiop, int eject) {
    NuPSFileInitDevices(deviceid, rebootiop, eject);
    memset(memfiles, 0, sizeof(memfiles));
    memset(datfiles, 0, sizeof(datfiles));
    file_criticalsection = NuThreadCreateCriticalSection();
    NuFileExtInit();
    return deviceid;
}

int NuFileOpenSize(NUFILE fh) {
    if (fh >= 0x1000) {
        return NuMcOpenSize(fh - 0x1000);
    }
    if (fh >= 0x800) {
        return datfiles[fh - 0x800].len;
    }
    if (fh >= 0x400) {
        return (int)(memfiles[fh - 0x400].end - memfiles[fh - 0x400].start);
    }
    return file_info[fh - 1].file_length;
}

void NuMemFileClose(NUFILE fh) {
    if (fh >= 0x800) {
        datfiles[fh - 0x800].ndh->dfhandle = 0;
        datfiles[fh - 0x800].used = 0;
    } else {
        memfiles[fh - 0x400].used = 0;
    }
}

int NuMemFilePos(NUFILE fh) {
    NUDATFILE *info;

    if (fh >= 0x800) {
        info = &datfiles[fh - 0x800];
        return info->pos - info->start;
    }
    fh -= 0x400;
    return (int)(memfiles[fh].curr - memfiles[fh].start);
}

__inline int NuMemFileSeek(NUFILE fh, int offset, int origin) {
    if (fh >= 0x800) {
        return NuDatFileSeek(fh, offset, origin);
    }
    fh -= 0x400;
    switch (origin) {
        case 1:
            memfiles[fh].curr += offset;
            break;
        case 2:
            memfiles[fh].curr = memfiles[fh].end - offset;
            break;
        default:
            memfiles[fh].curr = memfiles[fh].start + offset;
            break;
    }
    return (int)(memfiles[fh].curr - memfiles[fh].start);
}

int NuFilePos(NUFILE fh) {
    FILEINFO *info;
    int rv;

    if (fh >= 0x1000) {
        return NuMcSeek(fh - 0x1000, 0, 2, 0);
    }
    if (fh >= 0x400) {
        return NuMemFilePos(fh);
    }
    fh--;
    info = &file_info[fh];
    if (info->use_buff) {
        return info->read_pos;
    }
    rv = NuPSFileLSeek(fh, 0, 1);
    while (rv < 0) {
        rv = NuPSFileLSeek(fh, 0, 1);
    }
    return rv;
}

__inline int NuFileSeek(NUFILE fh, int offset, int origin) {
    FILEINFO *info;

    if (fh >= 0x1000) {
        return NuMcSeek(fh - 0x1000, offset, origin, 0);
    }
    if (fh >= 0x400) {
        return NuMemFileSeek(fh, offset, origin);
    }
    fh--;
    info = &file_info[fh];
    if (info->use_buff) {
        switch (origin) {
            case 1:
                info->read_pos += offset;
                break;
            case 2:
                info->read_pos = info->file_length - offset;
                break;
            default:
                info->read_pos = offset;
                break;
        }
        return info->read_pos;
    }
    return NuPSFileLSeek(fh, offset, origin);
}

void NuFileEndBlkRead(NUFILE fh) {
    int pos;
    int cnt;

    cnt = blkcnt - 1;
    blkcnt = cnt;
    pos = NuFilePos(fh);
    if (pos != nufile_blkinfo[cnt].pos + nufile_blkinfo[cnt].hdr.size) {
        NuFileSeek(fh, nufile_blkinfo[cnt].pos + nufile_blkinfo[cnt].hdr.size, 0);
    }
}

int NuDatFileLoadBufferLSN(NUDATHDR *ndh, char *fname, void *mem, int buffsize) {
    int ix;
    int flen;
    int uplen;
    int ofs;
    int offset;

    if (nufile_lsn_allowed && ndh->start_lsn && buffsize >= 0x800 && ndh->dfhandle == 0) {
        ix = NuDatFileFindTree(ndh, fname);
        if (ix >= 0) {
            offset = ndh->finfo[ix].foffset;
            if (ndh->finfo[ix].ppack) {
                flen = ndh->finfo[ix].flen;
                uplen = ndh->finfo[ix].uplen;
                ofs = uplen - flen + 0x100;
                ofs += -(ofs + (int)mem) & 0x3f;
                if (((flen + 0x7ff) & ~0x7ff) + ofs > buffsize) {
                    return -1;
                }
                NuPPUnpack((char *)mem + ofs, (char *)mem);
                return uplen;
            }
            if (((ndh->finfo[ix].flen + 0x7ff) & ~0x7ff) > buffsize) {
                return -1;
            }
            return ndh->finfo[ix].flen;
        }
    }
    return 0;
}

int NuDatFileRead(NUFILE fh, void *data, int size) {
    int bytes;
    NUDATFILE *info;

    NuThreadCriticalSectionBegin(file_criticalsection);
    info = &datfiles[fh - 0x800];
    if (info->pos != info->ndh->pos) {
        NuFileSeek(info->ndh->fh, info->pos, 0);
    }
    bytes = info->len + info->start - info->pos;
    if (size >= (0 > bytes ? 0 : bytes)) {
        if (bytes < 0) {
            goto none;
        }
        size = bytes;
    }
    if (size != 0) {
        bytes = NuFileRead(info->ndh->fh, data, size);
        if (bytes >= 0) {
            info->pos += bytes;
        }
        NuThreadCriticalSectionEnd(file_criticalsection);
        return bytes;
    }
none:
    NuThreadCriticalSectionEnd(file_criticalsection);
    return 0;
}

NUFILE NuDatFileOpen(NUDATHDR *ndh, char *fname, NUFILEMODE mode) {
    int n;
    int ix;
    int f;
    NUFILE fh;

    if (mode == NUFILE_READ && ndh->dfhandle == 0) {
        NuThreadCriticalSectionBegin(file_criticalsection);
        f = -1;
        for (n = 0; n < 20; n++) {
            if (!datfiles[n].used) {
                datfiles[n].used = 1;
                f = n;
                break;
            }
        }
        NuThreadCriticalSectionEnd(file_criticalsection);
        if (f != -1) {
            if ((ix = NuDatFileFindTree(ndh, fname)) >= 0) {
                datfiles[f].ndh = ndh;
                datfiles[f].pos = datfiles[f].start = ndh->finfo[ix].foffset;
                datfiles[f].len = ndh->finfo[ix].flen;
                if (datfiles[f].len == 0) {
                    datfiles[f].used = 0;
                    return 0;
                }
                datfiles[f].uplen = ndh->finfo[ix].uplen;
                datfiles[f].ppack = ndh->finfo[ix].ppack;
                while (NuFileSeek(ndh->fh, ndh->finfo[ix].foffset, 0) < 0) {
                }
                ndh->pos = datfiles[f].pos;
                fh = f + 0x800;
                ndh->dfhandle = fh;
                return fh;
            }
            datfiles[f].used = 0;
        } else {
            datfiles[f].used = 0;
        }
    }
    return 0;
}

NUFILE NuFileOpen(char *file, NUFILEMODE mode) {
    int rv;
    NUFILE_DEVICE *device;
    int fp;
    char lfile[256];
    int len;
    int c2;
    int c3;

    device = NuFileGetDeviceFromPath(file);
    if (device == NULL) {
        if (curr_dat != NULL && mode != NUFILE_WRITE && mode != NUFILE_APPEND) {
            return NuDatFileOpen(curr_dat, file, mode);
        }
        device = default_device;
    }
    device->FormatName(device, lfile, file, 256);
    if (device->id == 2) {
        strcat(lfile, ";1");
    }
    if (device->id == 1) {
        c2 = lfile[2] - '0';
        c3 = lfile[3] - '0';
        rv = NuMcOpen(c2, c3, lfile + device->namelen, mode, 0);
        if (rv < 0) {
            return 0;
        }
        return rv + 0x1000;
    }
    fp = NuPSFileOpen(lfile, mode);
    if (fp < 0) {
        return 0;
    }
    memset(&file_info[fp], 0, sizeof(FILEINFO));
    file_info[fp].fh = fp;
    file_info[fp].open_mode = mode;

    if (mode != NUFILE_WRITE) {
        if (fp <= 0x10) {
            while ((len = NuFileSeek(fp + 1, 0, 2)) < 0) {
            }
            file_info[fp].file_length = len;
            while (NuFileSeek(fp + 1, 0, 0) < 0) {
            }
            if (mode == 3) {
                goto done;
            }
        }
    } else {
        file_info[fp].file_length = 0;
    }
    if (mode == NUFILE_READ) {
        file_info[fp].use_buff = nufile_buffering_enabled;
    }
done:
    return fp + 1;
}

void NuFileClose(NUFILE fh) {
    FILEINFO *info;
    int r;

    if (fh >= 0x1000) {
        NuMcClose(fh - 0x1000, 0);
        return;
    }
    if (fh >= 0x400) {
        NuMemFileClose(fh);
        return;
    }
    fh--;
    r = NuPSFileClose(fh);
    while (r < 0) {
        r = NuPSFileClose(fh);
    }
    info = &file_info[fh];
    if (info->buff != NULL) {
        info->buff->info = NULL;
    }
    memset(info, 0, sizeof(FILEINFO));
}

int NuMemFileRead(NUFILE fh, void *data, int size) {
    int left;

    if (fh >= 0x800) {
        return NuDatFileRead(fh, data, size);
    }
    fh -= 0x400;
    left = (int)(memfiles[fh].end - memfiles[fh].curr + 1);
    if (left < size) {
        size = left;
    }
    if (size != 0) {
        memcpy(data, memfiles[fh].curr, size);
        memfiles[fh].curr += size;
    }
    return size;
}

int NuFileSize(char *fname) {
    NUFILE fh;
    int rv;
    int be;
    int ix;

    be = nufile_buffering_enabled;
    nufile_buffering_enabled = 0;
    if (curr_dat != NULL) {
        ix = NuDatFileFindTree(curr_dat, fname);
        if (ix != 0) {
            return curr_dat->finfo[ix].uplen;
        }
    }
    rv = -1;
    if (fname != NULL && *fname != '\0') {
        fh = NuFileOpen(fname, NUFILE_READ);
        if (fh != 0) {
            while (NuFileSeek(fh, 0, 2) < 0) {
            }
            rv = NuFilePos(fh);
            NuFileClose(fh);
        }
    }
    nufile_buffering_enabled = be;
    return rv;
}

int NuFileRead(NUFILE fh, void *data, int size) {
    char *datac;
    int bytes;
    FILEINFO *info;
    int blocksize;

    if (fh >= 0x1000) {
        return NuMcRead(fh - 0x1000, data, size, 0);
    }
    if (fh >= 0x400) {
        return NuMemFileRead(fh, data, size);
    }
    fh--;
    info = &file_info[fh];
    if (info->use_buff) {
        if (info->buff == NULL) {
            AquireFileBuffer(info);
        }
        bytes = 0;
        datac = (char *)data;
        while (size > 0) {
            if (info->read_pos >= info->file_length) {
                return bytes;
            }
            if (info->read_pos < info->buff_start || info->read_pos >= info->buff_start + info->buff_length) {
                if (info->read_pos != info->file_pos) {
                    NuPSFileLSeek(info->fh, info->read_pos, 0);
                    info->file_pos = info->read_pos;
                }
                blocksize = NuPSFileRead(info->fh, info->buff->data, 0x400);
                info->buff_start = info->file_pos;
                info->buff_length = blocksize;
                info->file_pos += blocksize;
            }
            blocksize = (info->buff_length - info->read_pos + info->buff_start) < size
                            ? (info->buff_length - info->read_pos + info->buff_start)
                            : size;
            if (blocksize != 0) {
                memcpy(datac, info->buff->data + info->read_pos - info->buff_start, blocksize);
            }
            datac += blocksize;
            bytes += blocksize;
            size -= blocksize;
            info->read_pos += blocksize;
        }
        return bytes;
    }
    return NuPSFileRead(fh, data, size);
}

float NuFileReadFloat(NUFILE fh) {
    float data;

    NuFileRead(fh, &data, 4);
    return data;
}

int NuFileReadInt(NUFILE fh) {
    int data;

    NuFileRead(fh, &data, 4);
    return data;
}

short NuFileReadShort(NUFILE fh) {
    short data;

    NuFileRead(fh, &data, 2);
    return data;
}

char NuFileReadChar(NUFILE fh) {
    char data = 0;

    NuFileRead(fh, &data, 1);
    return data;
}

NUWCHAR NuFileReadWChar(NUFILE fh) {
    NUWCHAR data = 0;

    NuFileRead(fh, &data, 2);
    return data;
}

int NuFileBeginBlkRead(NUFILE fh, int blk) {
    int i;
    int pos;

    i = blkcnt++;
    pos = NuFilePos(fh);
    if (i > 1 && pos >= nufile_blkinfo[i - 1].pos + nufile_blkinfo[i - 1].hdr.size) {
        blkcnt--;
        return 0;
    }
    nufile_blkinfo[i].pos = NuFilePos(fh);
    NuFileRead(fh, &nufile_blkinfo[i].hdr, sizeof(NUIFFHDR));
    if (nufile_blkinfo[i].hdr.size < 0) {
        nufile_blkinfo[i].hdr.size = -nufile_blkinfo[i].hdr.size;
    }
    return nufile_blkinfo[i].hdr.blk;
}

/* Whether a read of the file is still going on; never on the PC. */
static __inline int NuFileStatus(NUFILE fh) {
    int v;

    v = 0;
    if (fh < 0x400) {
        return v;
    }
    return 0;
}

int NuDatFileLoadBuffer(NUDATHDR *ndh, char *fname, void *mem, int buffsize) {
    char *loadaddr;
    int size;
    int psize;
    int rv;
    NUFILE fh;

    if (nufile_lsn_allowed && ndh->start_lsn) {
        rv = NuDatFileLoadBufferLSN(ndh, fname, mem, buffsize);
        if (rv >= 0) {
            return rv;
        }
    }
    fh = NuDatFileOpen(ndh, fname, NUFILE_READ);
    if (fh != 0) {
        if (ndh->openmode == NUFILE_READ_NOWAIT) {
            while (NuFileStatus(ndh->fh) != 0) {
            }
        }
        if (datfiles[fh - 0x800].ppack) {
            size = datfiles[fh - 0x800].uplen;
            psize = datfiles[fh - 0x800].len;
            loadaddr = (char *)mem + size - psize + 0x100;
            if (size + 0x100 <= buffsize && size != 0) {
                while (NuDatFileRead(fh, loadaddr, psize) < 0) {
                    while (NuDatFileSeek(fh, 0, 0) < 0) {
                    }
                }
                if (ndh->openmode == NUFILE_READ_NOWAIT) {
                    while (NuFileStatus(ndh->fh) != 0) {
                    }
                }
                NuFileClose(fh);
                NuPPUnpack(loadaddr, (char *)mem);
                return size;
            }
        } else {
            size = datfiles[fh - 0x800].len;
            if (size <= buffsize && size != 0) {
                while (NuDatFileRead(fh, mem, size) < 0) {
                    while (NuDatFileSeek(fh, 0, 0) < 0) {
                    }
                }
                if (ndh->openmode == NUFILE_READ_NOWAIT) {
                    while (NuFileStatus(ndh->fh) != 0) {
                    }
                }
                NuFileClose(fh);
                return size;
            }
        }
        NuFileClose(fh);
    }
    return 0;
}

NUDATHDR *NuDatOpenEx(char *fname, VARIPTR *buff, int *req, short openmode) {
    NUDATHDR *ndh;
    NUFILE fh;
    int prehdr[2];
    VARIPTR hdr;
    int n;
    int size;
    int be;
    char lfile[256];
    int namesize;

    be = nufile_buffering_enabled;
    fh = NuFileOpen(fname, openmode);
    if (fh != 0) {
        if (datsys_offset) {
            NuFileSeek(fh, datsys_offset, 0);
        }
        while (NuFileRead(fh, prehdr, 8) < 0) {
            while (NuFileSeek(fh, datsys_offset, 0) < 0) {
            }
        }
        prehdr[0] += datsys_offset;
        while (NuFileSeek(fh, prehdr[0], 0) < 0) {
        }
        default_device->FormatName(default_device, lfile, fname, 256);
        namesize = (NuStrLen(lfile) + 0x10) & ~0xf;
        size = prehdr[1] + namesize + sizeof(NUDATHDR);
        if (buff != NULL) {
            ndh = (NUDATHDR *)buff->voidptr;
            buff->intaddr = (unsigned int)ndh + size;
            if (req != NULL) {
                *req = size;
            }
            ndh->intalloc = 0;
        } else {
            ndh = (NUDATHDR *)NuMemAllocFn(size, ".\\nufile.c", 3836);
            ndh->intalloc = 1;
        }
        hdr.intaddr = (unsigned int)(ndh + 1) + namesize;
        ndh->name = (char *)(ndh + 1);
        NuStrCpy(ndh->name, lfile);
        while (NuFileRead(fh, hdr.voidptr, prehdr[1]) < 0) {
            while (NuFileSeek(fh, prehdr[0], 0) < 0) {
            }
        }
        ndh->ver = hdr.s32[0];
        ndh->nfiles = hdr.s32[1];
        hdr.s32 += 2;
        ndh->finfo = (NUDATFINFO *)hdr.voidptr;
        hdr.intaddr += ndh->nfiles * sizeof(NUDATFINFO);
        ndh->treecnt = *hdr.s32++;
        ndh->filetree = (NUDFNODE *)hdr.voidptr;
        hdr.intaddr += ndh->treecnt * sizeof(NUDFNODE);
        ndh->leafnamesize = *hdr.s32++;
        ndh->leafnames = hdr.s8;
        for (n = 0; n < ndh->treecnt; n++) {
            NUDFNODE_FIX(ndh, n, hdr.s8);
        }
        ndh->filetree[0].txt = 0;
        ndh->dfhandle = 0;
        ndh->fh = fh;
        ndh->openmode = openmode;
        ndh->pos = 0;
        NUDAT_LOADED(ndh);
        if (datsys_offset) {
            for (n = 0; n < ndh->nfiles; n++) {
                ndh->finfo[n].foffset += datsys_offset;
            }
        }
        if (nufile_lsn_allowed) {
            if (default_device->id == 2) {
                strcpy(lfile, "\\");
                strcat(lfile, default_device->curdir);
                strcat(lfile, fname);
                strcat(lfile, ";1");
                ndh->start_lsn = 0;
            } else {
                ndh->start_lsn = 0;
            }
        } else {
            ndh->start_lsn = 0;
        }
        nufile_buffering_enabled = be;
        return ndh;
    }
    nufile_buffering_enabled = be;
    return NULL;
}

NUDATHDR *NuDatOpen(char *fname, VARIPTR *buff, int *req) {
    return NuDatOpenEx(fname, buff, req, 0);
}

void *NuFileLoad(char *fname) {
    NUFILE fh;
    int size;
    void *mem;
    int be;

    be = nufile_buffering_enabled;
    mem = NULL;
    nufile_buffering_enabled = 0;
    fh = NuFileOpen(fname, NUFILE_READ);
    if (fh != 0) {
        size = NuFileOpenSize(fh);
        if (size > 0) {
            mem = NuMemAllocFn(size, ".\\nufile.c", 2077);
            if (mem != NULL) {
                NuFileRead(fh, mem, size);
            }
        }
        NuFileClose(fh);
    }
    nufile_buffering_enabled = be;
    return mem;
}

int NuFileLoadBuffer(char *fname, void *mem, int buffsize) {
    NUFILE fh;
    int size;

    size = 0;
    nufileloadbuffer_error = 0;
    if (curr_dat != NULL) {
        size = NuDatFileLoadBuffer(curr_dat, fname, mem, buffsize);
        nufileloadbuffer_error = 100;
    }
    if (size == 0) {
        nufileloadbuffer_error = 1;
        if (NuFileExists(fname)) {
            nufileloadbuffer_error = 2;
            fh = NuFileOpen(fname, NUFILE_READ);
            if (fh != 0) {
                if (nufile_try_packed) {
                    nufileloadbuffer_error = 4;
                    size = NuPPLoadBuffer(fh, mem, buffsize);
                } else {
                    nufileloadbuffer_error = 5;
                    size = NuFileOpenSize(fh);
                    if (size > buffsize || size == 0) {
                        nufileloadbuffer_error = 8;
                        size = 0;
                    } else {
                        nufileloadbuffer_error = 6;
                        while (NuFileRead(fh, mem, size) < 0) {
                            nufileloadbuffer_error = 7;
                            while (NuFileSeek(fh, 0, 0) < 0) {
                            }
                        }
                    }
                }
                NuFileClose(fh);
            }
        }
    }
    return size;
}

int NuFileLoadBufferVP(char *fname, VARIPTR *ptr, VARIPTR *end) {
    int size;

    size = NuFileLoadBuffer(fname, ptr->voidptr, (int)(end->intaddr - ptr->intaddr));
    ptr->intaddr += size;
    return size;
}

int NuFileCopyEx(char *destination, char *source, void *buffer, int capacity) {
    int remaining;
    int copied;
    int count;
    NUFILE input;
    NUFILE output;

    copied = 0;
    input = NuFileOpen(source, NUFILE_READ);
    output = NuFileOpen(destination, NUFILE_WRITE);
    if (input != 0 && output != 0) {
        remaining = NuFileOpenSize(input);
        while (remaining != 0) {
            count = NuFileRead(input, buffer, remaining < capacity ? remaining : capacity);
            NuFileWrite(output, buffer, count);
            copied += count;
            remaining -= count;
        }
    }
    if (input != 0) {
        NuFileClose(input);
    }
    if (output != 0) {
        NuFileClose(output);
    }
    return copied;
}
