// from matohero src/gameapi/edtools/edfile.c
#include "gameapi/edtools/edfile.h"

#include <string.h>

#include "nu2api/nucore/nufilepak.h"

static int edfile_media;

static void *edfile_pakfile;

int edfile_handle = -1;

int edfile_write_flag;

int edfile_readwrongendianess;

int edfile_buffer_pointer;

int edfile_lock[2];

char edfile_buffer[4096];

static __inline void EdFileSwapEndianess16(void *pdata) {
    char *p = (char *)pdata;
    char t;

    t = p[0];
    p[0] = p[1];
    p[1] = t;
}

static __inline void EdFileSwapEndianess32(void *pdata) {
    char *p = (char *)pdata;
    char t;

    t = p[0];
    p[0] = p[3];
    p[3] = t;
    t = p[1];
    p[1] = p[2];
    p[2] = t;
}

void EdFileSetMedia(int media) {
    edfile_media = media;
}

void EdFileSetPakFile(void *pakfile) {
    edfile_pakfile = pakfile;
}

/* Refill the buffer from the open file. */
void EdFileFillBuffer(void) {
    if (edfile_handle != -1) {
        switch (edfile_media) {
            case 0:
                return;
            case 1:
                NuFileRead(edfile_handle, edfile_buffer, 4096);
                edfile_buffer_pointer = 0;
                break;
        }
    }
}

/* Open a file for reading (from the pak file if it has it) or writing; 1 on success. */
int EdFileOpen(char *name, NUFILEMODE mode) {
    int hndl;
    void *addr;
    int size;

    if (edfile_handle != -1) {
        return 0;
    }
    memset(edfile_buffer, 0, 4096);
    edfile_buffer_pointer = 0;
    edfile_lock[1] = 0;
    edfile_lock[0] = 0;
    edfile_handle = -1;
    edfile_write_flag = 0;
    switch (edfile_media) {
        case 0:
            return 0;
        case 1:
            switch (mode) {
                case NUFILE_READ:
                    if (edfile_pakfile != NULL) {
                        hndl = NuFilePakGetItem(edfile_pakfile, name);
                        if (hndl != 0) {
                            NuFilePakGetItemInfo(edfile_pakfile, hndl, &addr, &size);
                            edfile_handle = NuMemFileOpen(addr, size, NUFILE_READ);
                            if (edfile_handle > 0) {
                                EdFileFillBuffer();
                                return 1;
                            }
                            edfile_handle = -1;
                        }
                    }
                    edfile_handle = NuFileOpen(name, NUFILE_READ);
                    if (edfile_handle > 0) {
                        EdFileFillBuffer();
                        return 1;
                    }
                    edfile_handle = -1;
                    return 0;
                case NUFILE_WRITE:
                    edfile_write_flag = 1;
                    edfile_handle = NuFileOpen(name, NUFILE_WRITE);
                    if (edfile_handle > 0) {
                        return 1;
                    }
                    edfile_handle = -1;
                    break;
                default:
                    break;
            }
            break;
    }
    return 0;
}

/* Write out what is buffered. */
void EdFileFlushBuffer(void) {
    if (edfile_handle != -1 && edfile_buffer_pointer != 0) {
        switch (edfile_media) {
            case 0:
                return;
            case 1:
                NuFileWrite(edfile_handle, edfile_buffer, edfile_buffer_pointer);
                edfile_buffer_pointer = 0;
                break;
        }
    }
}

/* Flush and close the file; 1 if one was open. */
int EdFileClose(void) {
    edfile_pakfile = NULL;
    if (edfile_handle != -1) {
        if (edfile_write_flag) {
            EdFileFlushBuffer();
        }
        switch (edfile_media) {
            case 0:
                return 0;
            case 1:
                NuFileClose(edfile_handle);
                edfile_handle = -1;
                edfile_media = 0;
                return 1;
        }
    }
    return 0;
}

/* Append bytes to the buffer, flushing whenever it fills. */
void EdFileWrite(void *data, int size) {
    int chunk;

    while (size > 0) {
        chunk = 4096 - edfile_buffer_pointer;
        if (size < chunk) {
            chunk = size;
        }
        memcpy(&edfile_buffer[edfile_buffer_pointer], data, chunk);
        edfile_buffer_pointer += chunk;
        size -= chunk;
        data = (char *)data + chunk;
        if (edfile_buffer_pointer == 4096) {
            if (edfile_handle != -1) {
                switch (edfile_media) {
                    case 0:
                        continue;
                    case 1:
                        NuFileWrite(edfile_handle, edfile_buffer, edfile_buffer_pointer);
                        edfile_buffer_pointer = 0;
                        break;
                }
            }
        }
    }
}

/* Write a float, byte-swapped when the file has the other endianness. */
__inline void EdFileWriteFloat(float data) {
    float localdata;

    localdata = data;
    if (edfile_readwrongendianess) {
        EdFileSwapEndianess32(&localdata);
    }
    EdFileWrite(&localdata, 4);
}

void EdFileWriteInt(int data) {
    int localdata;

    localdata = data;
    if (edfile_readwrongendianess) {
        EdFileSwapEndianess32(&localdata);
    }
    EdFileWrite(&localdata, 4);
}

void EdFileWriteShort(short data) {
    short localdata;

    localdata = data;
    if (edfile_readwrongendianess) {
        EdFileSwapEndianess16(&localdata);
    }
    EdFileWrite(&localdata, 2);
}

void EdFileWriteChar(char data) {
    EdFileWrite(&data, 1);
}

/* Write x, y, z as floats. */
void EdFileWriteNuVec(NUVEC *data) {
    EdFileWriteFloat(data->x);
    EdFileWriteFloat(data->y);
    EdFileWriteFloat(data->z);
}

/* Read bytes from the buffer, refilling whenever it runs out. */
void EdFileRead(void *data, int size) {
    int chunk;

    while (size > 0) {
        chunk = 4096 - edfile_buffer_pointer;
        if (size < chunk) {
            chunk = size;
        }
        memcpy(data, &edfile_buffer[edfile_buffer_pointer], chunk);
        edfile_buffer_pointer += chunk;
        size -= chunk;
        data = (char *)data + chunk;
        if (edfile_buffer_pointer == 4096) {
            if (edfile_handle != -1) {
                switch (edfile_media) {
                    case 0:
                        continue;
                    case 1:
                        NuFileRead(edfile_handle, edfile_buffer, 4096);
                        edfile_buffer_pointer = 0;
                        break;
                }
            }
        }
    }
}

/* Read a float, byte-swapped when the file has the other endianness. */
float EdFileReadFloat(void) {
    float data;

    EdFileRead(&data, 4);
    if (edfile_readwrongendianess) {
        EdFileSwapEndianess32(&data);
    }
    return data;
}

int EdFileReadInt(void) {
    int data;

    EdFileRead(&data, 4);
    if (edfile_readwrongendianess) {
        EdFileSwapEndianess32(&data);
    }
    return data;
}

short EdFileReadShort(void) {
    short data;

    EdFileRead(&data, 2);
    if (edfile_readwrongendianess) {
        EdFileSwapEndianess16(&data);
    }
    return data;
}

char EdFileReadChar(void) {
    char data;

    EdFileRead(&data, 1);
    return data;
}

/* Copy a file to a backup name through the buffer; 1 on success. */
int EdFileBackup(char *fname, char *bname) {
    int read_handle;
    int write_handle;
    int filesize;

    filesize = NuFileSize(fname);
    if (filesize <= 0) {
        return 0;
    }
    write_handle = NuFileOpen(bname, NUFILE_WRITE);
    read_handle = NuFileOpen(fname, NUFILE_READ);
    if (read_handle > 0) {
        if (write_handle > 0) {
            do {
                NuFileRead(read_handle, edfile_buffer, filesize < 4096 ? filesize : 4096);
                NuFileWrite(write_handle, edfile_buffer, filesize < 4096 ? filesize : 4096);
                filesize -= 4096;
            } while (filesize > 0);
            NuFileClose(read_handle);
            NuFileClose(write_handle);
            return 1;
        }
        NuFileClose(read_handle);
    }
    if (write_handle > 0) {
        NuFileClose(write_handle);
    }
    return 0;
}
