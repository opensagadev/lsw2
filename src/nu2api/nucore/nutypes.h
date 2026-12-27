#ifndef NUTYPES_H
#define NUTYPES_H

#include "common.h"

#include <stddef.h>

typedef union variptr_u {
    void *voidptr;
    unsigned char *u8;
    char *s8;
    u16 *u16;
    i16 *s16;
    unsigned int *u32;
    int *s32;
    float *f32;
    struct numtx_s *mtx44;
    struct numtl_s *mtl;
    struct nudisplaylistitem_s *item;
    unsigned int intaddr;
} VARIPTR;

#endif
