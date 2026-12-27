// from matohero src/nu2api/nu3d/pc/nurndrq.c
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuvport.h"

#include <string.h>

typedef struct nurndrqcmdmtx_s {
    NURNDRQCMD hdr;
    NUMTX mtx;
} NURNDRQCMDMTX;

/* The vertex buffer IDirect3DVertexBuffer9 methods used here. */
typedef struct nurndrqvbvtbl_s {
    void *QueryInterface;
    void *AddRef;
    unsigned long(__stdcall *Release)(void *self);
    void *unknown_0c[(0x2c - 0x0c) / 4];
    long(__stdcall *Lock)(void *self, unsigned int offset, unsigned int size, void **data, unsigned int flags);
    long(__stdcall *Unlock)(void *self);
} NURNDRQVBVTBL;

typedef struct nurndrqvbobj_s {
    NURNDRQVBVTBL *lpVtbl;
} NURNDRQVBOBJ;

extern int pc_app_active;
extern int pc_render_inactive;
void d3dSetStreamSource(int stream, void *vb, int offset, int stride);
void d3dDrawPrimitive(int type, int start, int count);
void d3dSetVertexShader(void *shader);
void d3dSetPixelShader(void *shader);
void d3dSetTexture(int stage, void *texture);
void d3dSetTextureStageState(int stage, int type, int value);
void PCSetVertexDeclaration(int type);

/* Whether a 3D primitive queued without a matrix needs an identity matrix first. */
int nurndrq_need_identity = 1;

/* Sizes, set before NuRndrQueueInit: screen-space and 3D vertices, command bytes. */
int nurndrq_max_vtx2d = 15000;

int nurndrq_max_vtx3d = 150000;

int nurndrq_cmd_size = 0x80000;

NURNDRQVB nurndrq_vb[2] = {
    {15000, 0x13, sizeof(NUVTX_TLTC1)},
    {150000, 0x14, sizeof(NUVTX_TLCTC1)},
};

/* The command queues: 3D and screen-space. */
NURNDRQCMD nurndrq_head3d;

NURNDRQCMD *nurndrq_tail3d;

NURNDRQCMD nurndrq_head2d;

NURNDRQCMD *nurndrq_tail2d;

/* The command arena. */
VARIPTR nurndrq_cmd_ptr;

VARIPTR *nurndrq_cmd_buff;

unsigned int nurndrq_cmd_mem;

unsigned int nurndrq_cmd_first;

unsigned int nurndrq_cmd_end;

/* Which of each pair of Direct3D vertex buffers this frame uses. */
int nurndrq_frame;

int nurndr_coord_mode[16];

int nurndr_coord_sp;

float nurndr_coord_scale_x;

float nurndr_coord_scale_y;

float nurndr_coord_offset_x;

float nurndr_coord_offset_y;

/* A screen-space vertex as NuRndrEnd2d copies it: whole words (float copies would go
 * through the FPU). */
typedef struct nurndrqvtx2dbits_s {
    int x;
    int y;
    int z;
    int rhw;
    int diffuse;
    int u;
    int v;
} NURNDRQVTX2DBITS;

/* Creates the Direct3D vertex buffers (dynamic, write-only) and empties the streams. */
void NuRndrQueueCreateBuffers(void) {
    d3dCreateVertexBuffer(nurndrq_vb[0].stride * nurndrq_vb[0].count, 0x208, 0, 0, &nurndrq_vb[0].vb[0]);
    d3dCreateVertexBuffer(nurndrq_vb[0].stride * nurndrq_vb[0].count, 0x208, 0, 0, &nurndrq_vb[0].vb[1]);
    d3dCreateVertexBuffer(nurndrq_vb[1].stride * nurndrq_vb[1].count, 0x208, 0, 0, &nurndrq_vb[1].vb[0]);
    d3dCreateVertexBuffer(nurndrq_vb[1].stride * nurndrq_vb[1].count, 0x208, 0, 0, &nurndrq_vb[1].vb[1]);
    nurndrq_vb[0].ptr = nurndrq_vb[0].base;
    nurndrq_vb[0].end = (unsigned char *)((NUVTX_TLTC1 *)nurndrq_vb[0].base + nurndrq_vb[0].count);
    nurndrq_vb[1].ptr = nurndrq_vb[1].base;
    nurndrq_vb[1].end = (unsigned char *)((NUVTX_TLCTC1 *)nurndrq_vb[1].base + nurndrq_vb[1].count);
}

/* Releases the Direct3D vertex buffers. */
void NuRndrQueueReleaseBuffers(void) {
    if (nurndrq_vb[0].vb[0] != NULL) {
        ((NURNDRQVBOBJ *)nurndrq_vb[0].vb[0])->lpVtbl->Release(nurndrq_vb[0].vb[0]);
        nurndrq_vb[0].vb[0] = NULL;
    }
    if (nurndrq_vb[0].vb[1] != NULL) {
        ((NURNDRQVBOBJ *)nurndrq_vb[0].vb[1])->lpVtbl->Release(nurndrq_vb[0].vb[1]);
        nurndrq_vb[0].vb[1] = NULL;
    }
    if (nurndrq_vb[1].vb[0] != NULL) {
        ((NURNDRQVBOBJ *)nurndrq_vb[1].vb[0])->lpVtbl->Release(nurndrq_vb[1].vb[0]);
        nurndrq_vb[1].vb[0] = NULL;
    }
    if (nurndrq_vb[1].vb[1] != NULL) {
        ((NURNDRQVBOBJ *)nurndrq_vb[1].vb[1])->lpVtbl->Release(nurndrq_vb[1].vb[1]);
        nurndrq_vb[1].vb[1] = NULL;
    }
}

__inline void NuRndrSetCoordMode(int mode) {
    NUVIEWPORT *vp;

    vp = NuVpGetCurrentViewport();
    nurndr_coord_mode[nurndr_coord_sp] = mode;
    switch (mode) {
        case 0:
            nurndr_coord_scale_x = vp->width / (PS2_VREZ_W * 16.0f);
            nurndr_coord_scale_y = vp->height / (PS2_VREZ_H * 16.0f);
            nurndr_coord_offset_x = vp->x * 0.0625f;
            nurndr_coord_offset_y = vp->y * 0.0625f;
            break;
        case 1:
            nurndr_coord_scale_x = vp->width * 0.03125f;
            nurndr_coord_scale_y = vp->height * 0.03125f;
            nurndr_coord_offset_x = vp->x * 0.0625f + nurndr_coord_scale_x;
            nurndr_coord_offset_y = vp->y * 0.0625f + nurndr_coord_scale_y;
            break;
        case 2:
            nurndr_coord_scale_x = vp->width * 0.0625f;
            nurndr_coord_scale_y = vp->height * 0.0625f;
            nurndr_coord_offset_x = vp->x * 0.0625f;
            nurndr_coord_offset_y = vp->y * 0.0625f;
            break;
    }
}

/* Starts a frame: switches to the other Direct3D buffers and empties the streams and
 * queues. */
void NuRndrQueueReset(void) {
    if (nurndrq_tail3d != NULL) {
        nurndrq_frame = 1 - nurndrq_frame;
        nurndrq_vb[0].ptr = nurndrq_vb[0].base;
        nurndrq_vb[0].end = (unsigned char *)((NUVTX_TLTC1 *)nurndrq_vb[0].base + nurndrq_vb[0].count);
        nurndrq_vb[1].ptr = nurndrq_vb[1].base;
        nurndrq_vb[1].end = (unsigned char *)((NUVTX_TLCTC1 *)nurndrq_vb[1].base + nurndrq_vb[1].count);
        nurndrq_cmd_buff->intaddr = nurndrq_cmd_first;
        nurndrq_tail2d = &nurndrq_head2d;
        nurndrq_tail3d = &nurndrq_head3d;
        nurndrq_vb[1].start = 0;
        nurndrq_vb[0].start = 0;
        nurndrq_need_identity = 1;
    }
}

/* Sets up the coordinate mode stack, the vertex streams and the command arena from buff. */
void NuRndrQueueInit(VARIPTR *buff, VARIPTR buffend) {
    nurndr_coord_sp = 0;
    NuRndrSetCoordMode(1);
    nurndrq_vb[0].count = nurndrq_max_vtx2d;
    nurndrq_vb[1].count = nurndrq_max_vtx3d;
    nurndrq_vb[0].base = (unsigned char *)((buff->intaddr + 3) & ~3);
    buff->intaddr = (buff->intaddr + 3) & ~3;
    buff->intaddr += nurndrq_vb[0].stride * nurndrq_max_vtx2d;
    nurndrq_vb[1].base = (unsigned char *)((buff->intaddr + 3) & ~3);
    buff->intaddr = (buff->intaddr + 3) & ~3;
    buff->intaddr += nurndrq_vb[1].stride * nurndrq_max_vtx3d;
    nurndrq_frame = 0;
    nurndrq_cmd_mem = (buff->intaddr + 3) & ~3;
    buff->intaddr = (buff->intaddr + 3) & ~3;
    buff->intaddr += nurndrq_cmd_size;
    nurndrq_vb[1].start = 0;
    nurndrq_vb[0].start = 0;
    nurndrq_cmd_buff = &nurndrq_cmd_ptr;
    nurndrq_cmd_first = nurndrq_cmd_mem;
    nurndrq_cmd_end = nurndrq_cmd_mem + nurndrq_cmd_size;
    nurndrq_cmd_ptr.intaddr = nurndrq_cmd_mem;
    nurndrq_tail2d = &nurndrq_head2d;
    nurndrq_tail3d = &nurndrq_head3d;
    nurndrq_need_identity = 1;
}
