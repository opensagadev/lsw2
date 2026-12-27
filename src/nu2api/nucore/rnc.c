// from matohero src/nu2api/nucore/rnc.c
#include "nu2api/nucore/nufile.h"

#define RNC_ID 0x02434E52

#define SWAP32(x) (((x) >> 24) | (((x) & 0xFF0000) >> 8) | (((x) & 0xFF00) << 8) | ((x) << 24))

#define NEXTBIT()                                                                                                                          \
    BITBUF.l += BITBUF.l;                                                                                                                  \
    EXT.l = BITBUF.l >> 8;                                                                                                                 \
    EXT.l &= 1
#define REFILL()                                                                                                                           \
    BITBUF.l = *INPUT.bP++;                                                                                                                \
    BITBUF.l <<= 1;                                                                                                                        \
    BITBUF.l += EXT.l;                                                                                                                     \
    EXT.l = BITBUF.l >> 8;                                                                                                                 \
    EXT.l &= 1
#define GETBIT(refill)                                                                                                                     \
    NEXTBIT();                                                                                                                             \
    BITBUF.l &= 0xFF;                                                                                                                      \
    if (BITBUF.l == 0)                                                                                                                     \
    goto refill

typedef union REG {
    int L;
    unsigned char b;
    unsigned short h;
    unsigned int l;
    unsigned char *bP;
    unsigned short *hP;
    unsigned int *lP;
} REG;

typedef struct RNCHDR {
    unsigned int type_hdr;
    unsigned int ulen;
    unsigned int plen;
} RNCHDR;

/* Loads a file into mem, unpacking it if it carries an RNC header; returns
 * the unpacked size. */
int NuPPLoadBuffer(NUFILE fh, void *mem, int buffsize) {
    RNCHDR hdr;
    int rv;
    int errval;
    char *loadaddr;

    do {
        if (NuFileSeek(fh, 0, 0) < 0) {
            while (NuFileSeek(fh, 0, 0) < 0) {
            }
        }
        errval = NuFileRead(fh, &hdr, sizeof(hdr));
    } while (errval < 0);

    if (hdr.type_hdr == RNC_ID) {
        hdr.ulen = SWAP32(hdr.ulen);
        hdr.plen = SWAP32(hdr.plen) + 0x12;
        loadaddr = (char *)mem + hdr.ulen - hdr.plen + 0x100;
        do {
            if (NuFileSeek(fh, 4, 0) < 0) {
                while (NuFileSeek(fh, 4, 0) < 0) {
                }
            }
            errval = NuFileRead(fh, loadaddr, hdr.plen - 4);
        } while (errval < 0);
        NuPPUnpack(loadaddr - 4, (char *)mem);
        return hdr.ulen;
    }
    rv = NuFileOpenSize(fh);
    do {
        if (NuFileSeek(fh, 0, 0) < 0) {
            while (NuFileSeek(fh, 0, 0) < 0) {
            }
        }
        errval = NuFileRead(fh, mem, rv);
    } while (errval < 0);
    return rv;
}
