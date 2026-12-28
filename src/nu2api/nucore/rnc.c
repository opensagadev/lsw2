// from matohero src/nu2api/nucore/rnc.c
#include "nu2api/nucore/nufile.h"

#define RNC_ID 0x02434E52

#define SWAP32(x) (((x) >> 24) | (((x) & 0xFF0000) >> 8) | (((x) & 0xFF00) << 8) | ((x) << 24))

#define REFILL()                                                                                                                           \
    BITBUF.l = *INPUT.bP++;                                                                                                                \
    BITBUF.l <<= 1;                                                                                                                        \
    BITBUF.l += EXT.l;                                                                                                                     \
    EXT.l = BITBUF.l >> 8;                                                                                                                 \
    EXT.l &= 1
#define CARRYBIT()                                                                                                                         \
    EXT.l = BITBUF.l >> 8;                                                                                                                 \
    EXT.l &= 1
#define NEXTBIT()                                                                                                                          \
    BITBUF.l += BITBUF.l;                                                                                                                  \
    CARRYBIT()
#define TESTBIT()                                                                                                                          \
    CARRYBIT();                                                                                                                            \
    BITBUF.l &= 0xFF;                                                                                                                      \
    if (BITBUF.l == 0) {                                                                                                                   \
        REFILL();                                                                                                                          \
    }
#define GETBIT()                                                                                                                           \
    BITBUF.l += BITBUF.l;                                                                                                                  \
    TESTBIT()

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

/* Expands the RNC image at paddr (its 18-byte header first) into waddr. A C rendering of
 * the 68000 unpacker: each REG is one of its registers. */
void NuPPUnpack(char *paddr, char *waddr) {
    REG TEMP;
    REG EXT;
    REG POSTOP;
    REG BITBUF;
    REG LEN;
    REG POS;
    REG XD0;
    REG XD1;
    REG XA0;
    REG XSP;
    REG INPUT;
    REG OUTPUT;
    unsigned char work[132];

    XA0.bP = (unsigned char *)paddr;
    OUTPUT.bP = (unsigned char *)waddr;
    XA0.bP += 4;

    XSP.bP = work + 128;
    XD0.l = XA0.bP[0];
    XD1.l = XA0.bP[1];
    TEMP.l = XA0.bP[2];
    EXT.l = XA0.bP[3];
    XD0.l <<= 24;
    XD1.l <<= 16;
    TEMP.l <<= 8;
    XD0.l |= XD1.l;
    XD0.l |= TEMP.l;
    XD0.l |= EXT.l;
    *XSP.lP = XD0.l;
    XSP.l -= 2;
    *XSP.hP = 0;
    INPUT.bP = XA0.bP + 14;
    EXT.l = 1;
    REFILL();
    BITBUF.l += BITBUF.l;
    for (;;) {
        NEXTBIT();
        if (!EXT.l) {
            TEMP.l = *INPUT.bP++;
            *OUTPUT.bP++ = TEMP.l;
            NEXTBIT();
            if (!EXT.l) {
                goto literal;
            }
        }
        BITBUF.l &= 0xFF;
        if (BITBUF.l == 0) {
            REFILL();
            if (!EXT.l) {
            literal:
                TEMP.l = *INPUT.bP++;
                *OUTPUT.bP++ = TEMP.l;
                continue;
            }
        }
        LEN.l = 2;
        POS.l = 0;
        GETBIT()
        BITBUF.l += BITBUF.l;
        if (!EXT.l) {
            TESTBIT()
            LEN.l <<= 1;
            LEN.l += EXT.l;
            GETBIT()
            if (EXT.l) {
                LEN.l--;
                GETBIT()
                LEN.l <<= 1;
                LEN.l += EXT.l;
                TEMP.l = LEN.l - 9;
                if (TEMP.l == 0) {
                    LEN.l = 3;
                    do {
                        GETBIT()
                        POS.l <<= 1;
                        POS.l += EXT.l;
                    } while ((int)--LEN.l >= 0);
                    POS.l += 2;
                    do {
                        TEMP.l = INPUT.bP[1];
                        OUTPUT.bP[0] = INPUT.bP[0];
                        OUTPUT.bP[1] = TEMP.l;
                        TEMP.l = INPUT.bP[3];
                        OUTPUT.bP[2] = INPUT.bP[2];
                        OUTPUT.bP[3] = TEMP.l;
                        INPUT.bP += 4;
                        POS.l--;
                        OUTPUT.bP += 4;
                    } while (POS.L >= 0);
                    continue;
                }
            }
        } else {
            TESTBIT()
            if (!EXT.l) {
                goto getoffs;
            }
            LEN.l = 3;
            GETBIT()
            if (EXT.l) {
                LEN.l = *INPUT.bP++;
                if (LEN.l == 0) {
                    GETBIT()
                    if (EXT.l) {
                        continue;
                    }
                    for (XD0.l = *XSP.hP++; XD0.l != 0; XD0.l--) {
                        XD1.l = *XSP.hP++;
                        *OUTPUT.bP++ = XD1.b;
                    }
                    return;
                }
                LEN.l += 8;
            }
        }
        GETBIT()
        if (EXT.l) {
            GETBIT()
            POS.l <<= 1;
            POS.l += EXT.l;
            GETBIT()
            if (EXT.l) {
                GETBIT()
                POS.l <<= 1;
                POS.l += EXT.l;
                POS.l |= 4;
                GETBIT()
                if (EXT.l) {
                    goto swap;
                }
            } else {
                if (POS.l != 0) {
                    goto swap;
                }
                POS.l = 1;
            }
            GETBIT()
            POS.l <<= 1;
            POS.l += EXT.l;
        swap:
            TEMP.l = (POS.l << 8) & 0xFF00;
            POS.l >>= 8;
            POS.l |= TEMP.l;
        }
    getoffs:
        TEMP.l = *INPUT.bP++;
        POS.l &= 0xFF00;
        POS.l |= TEMP.l;
        EXT.l = LEN.l & 1;
        POSTOP.bP = OUTPUT.bP - POS.l;
        POSTOP.bP--;
        LEN.l >>= 1;
        if (EXT.l) {
            TEMP.l = *POSTOP.bP++;
            *OUTPUT.bP++ = TEMP.l;
        }
        LEN.l--;
        if (POS.l != 0) {
            do {
                XD1.l = POSTOP.bP[0];
                TEMP.l = POSTOP.bP[1];
                OUTPUT.bP[1] = TEMP.l;
                OUTPUT.bP[0] = XD1.b;
                POSTOP.bP += 2;
                LEN.l--;
                OUTPUT.bP += 2;
            } while (LEN.L >= 0);
        } else {
            TEMP.l = *POSTOP.bP;
            POS.l &= 0xFFFFFF00;
            POS.l |= TEMP.l;
            do {
                OUTPUT.bP[0] = POS.l;
                OUTPUT.bP[1] = POS.l;
                LEN.l--;
                OUTPUT.bP += 2;
            } while (LEN.L >= 0);
        }
    }
}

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
