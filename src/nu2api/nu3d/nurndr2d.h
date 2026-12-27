// from matohero src/nu2api/nu3d/nurndr.h
#pragma once
#include "nu2api/nu3d/nurndr.h"

#define NURNDR_D3DCOLOUR(c) ((((c) & 0xff) << 16) + (((c) >> 16) & 0xff) + ((c) & 0xff00) + ((c) & 0xff000000))

static void FUN_0054f470(int primtype, int format, NUMTL *mtl) {
    NuRndrBegin2d(primtype, format, mtl);
}

static void NuRndrVtxUV2d(float u, float v) {
    NUVTX_TLTC1 *vtx;

    vtx = (NUVTX_TLTC1 *)nurndrq_vb[0].ptr;
    vtx->tc[0] = u;
    vtx->tc[1] = v;
}

static void NuRndrVtxUV3d(float u, float v) {
    NUVTX_TLCTC1 *vtx;

    vtx = (NUVTX_TLCTC1 *)nurndrq_vb[1].ptr;
    vtx->tc[0] = u;
    vtx->tc[1] = v;
}

static void NuRndrVtxCol2d(NUCOLOUR32 col) {
    ((NUVTX_TLTC1 *)nurndrq_vb[0].ptr)->diffuse = NURNDR_D3DCOLOUR(col);
}

static void NuRndrVtxCol3d(NUCOLOUR32 col) {
    ((NUVTX_TLCTC1 *)nurndrq_vb[1].ptr)->diffuse = NURNDR_D3DCOLOUR(col);
}

static void NuRndrAddVtx2d(float x, float y) {
    NUVTX_TLTC1 *v;

    v = (NUVTX_TLTC1 *)nurndrq_vb[0].ptr;
    if ((unsigned char *)(v + nurndrq_vb[0].start) >= nurndrq_vb[0].end) {
        return;
    }
    v->pnt.x = nurndr_coord_scale_x * x + nurndr_coord_offset_x;
    v->pnt.y = nurndr_coord_scale_y * y + nurndr_coord_offset_y;
    v->pnt.z = 0.01f;
    v->rhw = 1.0f;
    v++;
    if (((NURNDRQCMDPRIM *)nurndrq_tail2d)->primtype == 4 && (((NURNDRQCMDPRIM *)nurndrq_tail2d)->nverts & 1)) {
        if ((unsigned char *)(v + (nurndrq_vb[0].start + 4)) >= nurndrq_vb[0].end) {
            ((NURNDRQCMDPRIM *)nurndrq_tail2d)->nverts -= 2;
            v -= 6;
        }
        v += 4;
    }
    nurndrq_vb[0].ptr = (unsigned char *)v;
    ((NURNDRQCMDPRIM *)nurndrq_tail2d)->nverts++;
}

static void NuRndrAddVtx2dZ(float x, float y, float z) {
    NUVTX_TLTC1 *v;

    v = (NUVTX_TLTC1 *)nurndrq_vb[0].ptr;
    if ((unsigned char *)(v + nurndrq_vb[0].start) >= nurndrq_vb[0].end) {
        return;
    }
    v->pnt.x = nurndr_coord_scale_x * x + nurndr_coord_offset_x;
    v->pnt.y = nurndr_coord_scale_y * y + nurndr_coord_offset_y;
    v->pnt.z = z;
    v->rhw = 1.0f;
    v++;
    if (((NURNDRQCMDPRIM *)nurndrq_tail2d)->primtype == 4 && (((NURNDRQCMDPRIM *)nurndrq_tail2d)->nverts & 1)) {
        if ((unsigned char *)(v + (nurndrq_vb[0].start + 4)) >= nurndrq_vb[0].end) {
            ((NURNDRQCMDPRIM *)nurndrq_tail2d)->nverts -= 2;
            v -= 6;
        }
        v += 4;
    }
    nurndrq_vb[0].ptr = (unsigned char *)v;
    ((NURNDRQCMDPRIM *)nurndrq_tail2d)->nverts++;
}

static void NuRndrAddVtx3d(float x, float y, float z) {
    NUVTX_TLCTC1 *v;

    v = (NUVTX_TLCTC1 *)nurndrq_vb[1].ptr;
    if ((unsigned char *)(v + nurndrq_vb[1].start) >= nurndrq_vb[1].end) {
        return;
    }
    v->pnt.x = x;
    v->pnt.y = y;
    v->pnt.z = z;
    v++;
    nurndrq_vb[1].ptr = (unsigned char *)v;
    ((NURNDRQCMDPRIM *)nurndrq_tail3d)->nverts++;
}

static void NuRndrPushCoordMode(int mode) {
    if (nurndr_coord_sp < 15) {
        nurndr_coord_sp++;
        NuRndrSetCoordMode(mode);
    }
}

static void NuRndrPopCoordMode(void) {
    if (nurndr_coord_sp > 0) {
        nurndr_coord_sp--;
        NuRndrSetCoordMode(nurndr_coord_mode[nurndr_coord_sp]);
    }
}
