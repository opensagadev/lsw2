// from matohero src/nu2api/nucore/rnc.c
#include "nu2api/nucore/nufile.h"

#define RNC_ID 0x02434E52

#define SWAP32(x) (((x) >> 24) | (((x) & 0xFF0000) >> 8) | (((x) & 0xFF00) << 8) | ((x) << 24))

#define NUPP_GET_BIT()                                                                                                                     \
    bits.l += bits.l;                                                                                                                      \
    bit.l = bits.l >> 8;                                                                                                                   \
    bit.l &= 1;                                                                                                                            \
    bits.l &= 0xff;                                                                                                                        \
    if (bits.l == 0) {                                                                                                                     \
        bits.l = *src.bP;                                                                                                                  \
        src.bP++;                                                                                                                          \
        bits.l += bits.l;                                                                                                                  \
        bits.l += bit.l;                                                                                                                   \
        bit.l = bits.l >> 8;                                                                                                               \
        bit.l &= 1;                                                                                                                        \
    }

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
    REG bit;
    REG temp;
    REG second;
    int more_bits;
    int long_offset;
    REG bits;
    REG length;
    REG distance;
    REG count;
    REG copy;
    REG stack_top;
    REG src;
    REG dst;
    unsigned char stack[132];

    src.bP = (unsigned char *)paddr + 0x12;
    // The packer's saved-byte stack holds the output size and an empty byte count.
    stack_top.l = (unsigned int)&stack[128];
    *stack_top.lP = src.bP[-0xe] << 24 | src.bP[-0xd] << 16 | src.bP[-0xc] << 8 | src.bP[-0xb];
    stack_top.l -= 2;
    *stack_top.hP = 0;
    dst.bP = (unsigned char *)waddr;
    // Skip the lock and key flags at the head of the bit stream.
    bits.l = *src.bP;
    src.bP++;
    bits.l = bits.l * 2 + 1;
    bits.l += bits.l;
    for (;;) {
        // Literal bytes are the common case, so the empty-buffer test only follows a set bit.
        for (;;) {
            bits.l += bits.l;
            bit.l = bits.l >> 8;
            bit.l &= 1;
            if (bit.l == 0) {
                temp.l = *src.bP;
                src.bP++;
                *dst.bP = temp.b;
                dst.bP++;
                bits.l += bits.l;
                bit.l = bits.l >> 8;
                bit.l &= 1;
            }
            if (bit.l != 0) {
                bits.l &= 0xff;
                if (bits.l != 0) {
                    break;
                }
                bits.l = *src.bP;
                src.bP++;
                bits.l += bits.l;
                bits.l += bit.l;
                bit.l = bits.l >> 8;
                bit.l &= 1;
                if (bit.l != 0) {
                    break;
                }
            }
            temp.l = *src.bP;
            src.bP++;
            *dst.bP = temp.b;
            dst.bP++;
        }
        length.l = 2;
        distance.l = 0;
        long_offset = 1;
        NUPP_GET_BIT();
        if (bit.l == 0) {
            NUPP_GET_BIT();
            length.l = length.l * 2 + bit.l;
            NUPP_GET_BIT();
            if (bit.l != 0) {
                length.l--;
                NUPP_GET_BIT();
                length.l = length.l * 2 + bit.l;
                temp.l = length.l - 9;
                if (temp.l == 0) {
                    // Literal run of 12..72 bytes copied in groups of four.
                    length.l = 3;
                    do {
                        NUPP_GET_BIT();
                        distance.l = distance.l * 2 + bit.l;
                        length.l--;
                    } while ((int)length.l >= 0);
                    distance.l += 2;
                    do {
                        temp.l = src.bP[0];
                        second.l = src.bP[1];
                        dst.bP[0] = temp.b;
                        dst.bP[1] = second.b;
                        temp.l = src.bP[2];
                        second.l = src.bP[3];
                        dst.bP[2] = temp.b;
                        dst.bP[3] = second.b;
                        src.bP += 4;
                        distance.l--;
                        dst.bP += 4;
                    } while ((int)distance.l >= 0);
                    continue;
                }
            }
        } else {
            NUPP_GET_BIT();
            if (bit.l == 0) {
                long_offset = 0;
            } else {
                length.l = 3;
                NUPP_GET_BIT();
                if (bit.l != 0) {
                    length.l = *src.bP;
                    src.bP++;
                    if (length.l == 0) {
                        NUPP_GET_BIT();
                        if (bit.l != 0) {
                            continue;
                        }
                        count.l = *stack_top.hP;
                        stack_top.l += 2;
                        for (; count.l != 0; count.l--) {
                            temp.l = *stack_top.hP;
                            stack_top.l += 2;
                            *dst.bP = temp.b;
                            dst.bP++;
                        }
                        return;
                    }
                    length.l += 8;
                }
            }
        }
        if (long_offset) {
            NUPP_GET_BIT();
        }
        if (long_offset && bit.l != 0) {
            NUPP_GET_BIT();
            distance.l = distance.l * 2 + bit.l;
            NUPP_GET_BIT();
            if (bit.l != 0) {
                NUPP_GET_BIT();
                distance.l = distance.l * 2 + bit.l;
                distance.l |= 4;
                NUPP_GET_BIT();
                if (bit.l != 0) {
                    more_bits = 0;
                } else {
                    more_bits = 1;
                }
            } else if (distance.l != 0) {
                more_bits = 0;
            } else {
                distance.l = 1;
                more_bits = 1;
            }
            if (more_bits) {
                NUPP_GET_BIT();
                distance.l = distance.l * 2 + bit.l;
            }
            temp.l = distance.l << 8;
            temp.l &= 0xff00;
            distance.l >>= 8;
            distance.l |= temp.l;
        }
        temp.l = distance.l & 0xff00;
        distance.l = *src.bP;
        distance.l |= temp.l;
        copy.l = dst.l - distance.l;
        src.bP++;
        copy.l--;
        bit.l = length.l & 1;
        length.l >>= 1;
        if (bit.l != 0) {
            temp.l = *copy.bP;
            copy.bP++;
            *dst.bP = temp.b;
            dst.bP++;
        }
        length.l--;
        if (distance.l != 0) {
            do {
                temp.l = copy.bP[0];
                second.l = copy.bP[1];
                dst.bP[1] = second.b;
                dst.bP[0] = temp.b;
                copy.bP += 2;
                length.l--;
                dst.bP += 2;
            } while ((int)length.l >= 0);
        }
        if (distance.l == 0) {
            // A zero offset repeats the previous byte.
            second.l = *copy.bP;
            distance.l &= 0xff00;
            do {
                temp.l = second.l;
                temp.l |= distance.l;
                dst.bP[0] = temp.b;
                length.l--;
                dst.bP[1] = temp.b;
                dst.bP += 2;
            } while ((int)length.l >= 0);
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
