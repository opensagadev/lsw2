// from matohero src/nu2api/nu3d/pc/nuhgobj.c
#include "nu2api/nu3d/nuhgobj.h"

#include <string.h>
#include <windows.h>

#include "nu2api/nucore/nufile.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvu0.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nurndrstencil.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nu3d/nutexanim.h"

NUHGOBJ *NuGHGLoad(char *fname, VARIPTR *opbuff, VARIPTR end);

void d3dCreateIndexBuffer(int length, int usage, int format, int pool, void **ib, void *unknown);
void d3dCreateTextureFromMemory(void *data, int size, void **tex);

void PCFrameLock(void);
void PCFrameUnlock(void);

int num_hgobjs;

static void NuHGobjDestroyLoaded(NUHGOBJ *hgobj) {
    MEMORYSTATUS ms;
    int i;

    GlobalMemoryStatus(&ms);
    if (hgobj->texanims != NULL) {
        NuTexAnimRemoveList(hgobj->texanims);
    }
    GlobalMemoryStatus(&ms);
    GlobalMemoryStatus(&ms);
    if (hgobj->mtls != NULL) {
        for (i = 0; i < hgobj->nummtl; i++) {
            NuMtlDestroy(hgobj->mtls[i]);
        }
    }
    GlobalMemoryStatus(&ms);
    GlobalMemoryStatus(&ms);
    if (hgobj->texanims != NULL) {
        NuTexAnimRemoveList(hgobj->texanims);
    }
    GlobalMemoryStatus(&ms);
}

/* Releases a dynamically loaded object's texture animations, materials and textures. */
static void NuHGobjDestroyDynamic(NUHGOBJ *hgobj) {
    int i;

    if (hgobj->texanims != NULL) {
        NuTexAnimRemoveList(hgobj->texanims);
    }
    for (i = 0; i < hgobj->nummtl; i++) {
        NuMtlDestroy(hgobj->mtls[i]);
    }
    for (i = 0; i < hgobj->numtid; i++) {
        NuTexDestroy(hgobj->tids[i]);
    }
}

void NuHGobjDestroy(NUHGOBJ *hgobj) {
    int i;

    PCFrameLock();
    if (hgobj != NULL) {
        for (i = 0; i < hgobj->num_vertex_buffers; i++) {
            d3dRelease(&hgobj->vertex_buffers[i]);
        }
        for (i = 0; i < hgobj->num_d3d_textures; i++) {
            d3dRelease(&hgobj->d3d_textures[i]);
        }
        d3dRelease(&hgobj->index_buffer);
        switch (hgobj->loadtype) {
            case 1:
                NuHGobjDestroyDynamic(hgobj);
                break;
            default:
                NuHGobjDestroyLoaded(hgobj);
                break;
        }
        num_hgobjs--;
    }
    memset(hgobj, 0, sizeof(NUHGOBJ));
    PCFrameUnlock();
}

/* A point of interest's matrix in the object's space: its offset, times the matrix of
 * the joint it hangs from unless that is 0xff. */
void NuHGobjPOILocalMtxFromIX(NUHGOBJ *hgobj, unsigned char poi_ix, NUMTX *mtx_array, NUMTX *mtx) {
    NUPOINTOFINTEREST *poi;

    poi = &hgobj->points_of_interest[poi_ix];
    if (poi->parent_joint_ix == 0xff) {
        *mtx = poi->offset;
        return;
    }
    NuMtxMulVU0(mtx, &poi->offset, mtx_array + poi->parent_joint_ix);
}

int NuGHGCheckHeader(char *fname) {
    NUFILE fh;
    int ok;
    int version;

    ok = 0;
    fh = NuFileOpen(fname, NUFILE_READ);
    if (fh != 0) {
        if (NuFileOpenSize(fh) >= 8) {
            NuFileReadInt(fh);
            version = NuFileReadInt(fh);
            if (version >= 0x3032554e && version <= 0x3032554f) {
                ok = 1;
            }
        }
        NuFileClose(fh);
    }
    return ok;
}

/* A texture's entry in a .ghp's table (0x14 bytes; a negative id marks a cube texture,
 * which takes six entries). A texture runs to the next entry's offset. */
typedef struct nughgtexpc_s {
    int id;
    int unknown_04[3];
    int offset;
} NUGHGTEXPC;

/* A vertex or index buffer's entry (0xc bytes). */
typedef struct nughgbufpc_s {
    int size;
    int unknown_04;
    int offset; /* into the data */
} NUGHGBUFPC;

/* The methods of IDirect3DVertexBuffer9 and IDirect3DIndexBuffer9 used here. */
typedef struct nughgbufvtbl_s {
    void *unknown_00[0x2c / 4];
    long(__stdcall *Lock)(void *self, unsigned int offset, unsigned int size, void **data, unsigned int flags);
    long(__stdcall *Unlock)(void *self);
} NUGHGBUFVTBL;

typedef struct nughgbufobj_s {
    NUGHGBUFVTBL *lpVtbl;
} NUGHGBUFOBJ;

void NuGHGBindGobj(NUHGOBJ *hgobj, NUGOBJPC *gobj) {
    NUGEOMPC *geom;
    NUPRIMPC *prim;
    unsigned int i;

    for (; gobj != NULL; gobj = gobj->next) {
        for (geom = gobj->geoms; geom != NULL; geom = geom->next) {
            for (i = 0; i < geom->num_vbufs; i++) {
                if (geom->vbufs[i] != -1) {
                    geom->vbufs[i] = (int)hgobj->vertex_buffers[geom->vbufs[i]];
                }
            }
            geom->index_buffer = hgobj->index_buffer;
            for (prim = geom->prim; prim != NULL; prim = prim->next) {
            }
            if (geom->blend != NULL) {
                if (geom->blend->vbuf == -1) {
                    geom->blend->vbuf = 0;
                } else {
                    geom->blend->vbuf = (int)hgobj->vertex_buffers[geom->blend->vbuf];
                }
            }
        }
    }
}

typedef struct nucollisionhdr_s {
    int type;
    void *data;
} NUCOLLISIONHDR;

typedef struct nucollisiondata_s {
    unsigned int nitems;
    NUCOLLISIONHDR *hdrs;
} NUCOLLISIONDATA;

#define GHG_FIXUP(start, ptr, end, name) NuGHGFixup(start, ptr, end)

#define GHG_LOAD_SIZE(buf, end) ((end).intaddr)

/* Reads fname with its extension changed to .ghp, into the buffer at opbuff if there
 * is one. */
NUHGOBJ *NuGHGRead(char *fname, VARIPTR *opbuff, VARIPTR end) {
    char ghpname[500];
    NUHGOBJ *hgo;
    char *ext;

    strcpy(ghpname, fname);
    ext = NuStrRChr(ghpname, '.');
    if (ext != NULL) {
        *++ext = 'h';
        *++ext = 'g';
        ext[1] = 'p';
    }
    if (opbuff != NULL) {
        NuMemSetExternal(opbuff, &end);
    }
    if (NuGHGCheckHeader(ghpname)) {
        hgo = NuGHGLoad(ghpname, opbuff, end);
    } else {
        hgo = NULL;
    }
    if (opbuff != NULL) {
        NuMemSetExternal(NULL, NULL);
    }
    return hgo;
}
