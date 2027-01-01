// from matohero src/nu2api/nu3d/pc/nuhgobj.c
#include "nu2api/nu3d/nulightparam.h"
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
NUGEOM *FUN_0057af30(NUGEOM *src);
NUGOBJ *NuGobjCreate(void);
NUGEOM *FUN_0057b270(void *src);
void d3dCreateTextureFromMemory(void *data, int size, void **tex);

void PCFrameLock(void);
void PCFrameUnlock(void);

static int num_hgobjs;

void d3dCreateCubeTextureFromMemory(void *data, int size, void **tex);

int nughg_version = 0x3032554e; /* "NU20" */

NUHGOBJ *NuHGobjCreate(void) {
    NUHGOBJ *hgobj = NuMemAllocFn(sizeof(NUHGOBJ), ".\\pc\\nuhgobj.c", 163);
    memset(hgobj, 0, sizeof(NUHGOBJ));
    hgobj->tbrdist = 1.0f;
    hgobj->loadtype = 0;
    hgobj->d3d_textures = NULL;
    hgobj->vertex_buffers = NULL;
    num_hgobjs++;
    return hgobj;
}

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

void NuHGobjPOIMtx(NUHGOBJ *hgobj, unsigned char poi_ix, NUMTX *world_mtx, NUMTX *mtx_array, NUMTX *mtx) {
    NUPOINTOFINTEREST *poi = &hgobj->points_of_interest[hgobj->poi_ixs[poi_ix]];
    NuMtxMulVU0(mtx, &poi->offset, &mtx_array[poi->parent_joint_ix]);
    NuMtxMulVU0(mtx, mtx, world_mtx);
}

void NuHGobjPOIMtxFromIX(NUHGOBJ *hgobj, unsigned char poi_ix, NUMTX *world_mtx, NUMTX *mtx_array, NUMTX *mtx) {
    NUPOINTOFINTEREST *poi = &hgobj->points_of_interest[poi_ix];
    if (poi->parent_joint_ix == 0xff) {
        NuMtxMulVU0(mtx, &poi->offset, world_mtx);
        return;
    }
    NuMtxMulVU0(mtx, &poi->offset, &mtx_array[poi->parent_joint_ix]);
    NuMtxMulVU0(mtx, mtx, world_mtx);
}

NUPOINTOFINTEREST *NuHGobjGetPOI(NUHGOBJ *hgobj, unsigned char poi_ix) {
    if (poi_ix < hgobj->num_poi_ixs) {
        poi_ix = hgobj->poi_ixs[poi_ix];
        if (poi_ix != 0xff) {
            return &hgobj->points_of_interest[poi_ix];
        }
    }
    return NULL;
}

void NuHGobjJointMtx(NUHGOBJ *hgobj, unsigned char joint_ix, NUMTX *world_mtx, NUMTX *mtx_array, NUMTX *mtx) {
    NuMtxMulVU0(mtx, &mtx_array[hgobj->joint_ixs[joint_ix]], world_mtx);
}

NUGOBJ *NuGobjCopy(NUGOBJ *src) {
    NUGOBJ *gobj = NuGobjCreate();
    gobj->type = src->type;
    gobj->r = src->r;
    gobj->r2 = src->r2;
    gobj->min = src->min;
    gobj->max = src->max;
    gobj->cntr = src->cntr;
    gobj->cntr_r = src->cntr_r;
    gobj->cntr_r2 = src->cntr_r2;
    gobj->flags = src->flags;
    gobj->exdata.origin = src->exdata.origin;
    gobj->colourref_size = src->colourref_size;
    gobj->focolourref_size = src->focolourref_size;
    if (src->geom != NULL) {
        gobj->geom = FUN_0057af30(src->geom);
    }
    if (src->faceon_geom != NULL) {
        gobj->geom = FUN_0057b270(src->geom);
    }
    return gobj;
}

typedef struct nucollisionhdr_s {
    int type;
    void *data;
} NUCOLLISIONHDR;

typedef struct nucollisiondata_s {
    unsigned int nitems;
    NUCOLLISIONHDR *hdrs;
} NUCOLLISIONDATA;

/* The data of a collision item of type 1. */
typedef struct nucollisionshape_s {
    int unknown_00[5];
} NUCOLLISIONSHAPE;

#define COLL(hgobj) ((NUCOLLISIONDATA *)(hgobj)->collision_data)

/* A copy of an object loaded into memory of its own, each part allocated. The names (tids,
 * materials) go to the copy: the source loses them. */
NUHGOBJ *FUN_00574a80(NUHGOBJ *src) {
    NUHGOBJ *hgobj;
    NUSHADOWDATA *shadow;
    NUSHADOWDATA *src_shadow;
    NUTEXANIM *ta;
    NUTEXANIM *src_ta;
    int i;
    int j;
    int k;
    int n;
    int count;

    hgobj = NuHGobjCreate();
    *hgobj = *src;
    if (src->tids != NULL) {
        hgobj->tids = NuMemAllocFn(src->numtid * sizeof(i16), ".\\pc\\nuhgobj.c", 484);
        memcpy(hgobj->tids, src->tids, src->numtid * sizeof(i16));
        src->tids = NULL;
        src->numtid = 0;
    }
    if (src->string_table != NULL) {
        hgobj->string_table = NuMemAllocFn(hgobj->string_table_size, ".\\pc\\nuhgobj.c", 493);
        memcpy(hgobj->string_table, src->string_table, hgobj->string_table_size);
    }
    if (src->mtls != NULL) {
        hgobj->mtls = NuMemAllocFn(hgobj->nummtl * sizeof(NUMTL *), ".\\pc\\nuhgobj.c", 500);
        memcpy(hgobj->mtls, src->mtls, hgobj->nummtl * sizeof(NUMTL *));
        src->nummtl = 0;
        src->mtls = NULL;
    }
    if (src->joints != NULL) {
        hgobj->joints = NuMemAllocFn(hgobj->num_joints * sizeof(NUJOINTDATA), ".\\pc\\nuhgobj.c", 520);
        memcpy(hgobj->joints, src->joints, hgobj->num_joints * sizeof(NUJOINTDATA));
        hgobj->T = NuMemAllocFn(hgobj->num_joints * sizeof(NUMTX), ".\\pc\\nuhgobj.c", 522);
        memcpy(hgobj->T, src->T, hgobj->num_joints * sizeof(NUMTX));
        hgobj->INV_WT = NuMemAllocFn(hgobj->num_joints * sizeof(NUMTX), ".\\pc\\nuhgobj.c", 524);
        memcpy(hgobj->INV_WT, src->INV_WT, hgobj->num_joints * sizeof(NUMTX));
    }
    if (src->joint_ixs != NULL) {
        hgobj->joint_ixs = NuMemAllocFn(hgobj->num_joint_ixs, ".\\pc\\nuhgobj.c", 530);
        memcpy(hgobj->joint_ixs, src->joint_ixs, hgobj->num_joint_ixs);
    }
    if (src->layers != NULL) {
        hgobj->layers = NuMemAllocFn(hgobj->num_layers * sizeof(NULAYERDATA), ".\\pc\\nuhgobj.c", 536);
        memcpy(hgobj->layers, src->layers, hgobj->num_layers * sizeof(NULAYERDATA));
        for (i = 0; i < src->num_layers; i++) {
            if (src->layers[i].gobjs != NULL) {
                hgobj->layers[i].gobjs = NuMemAllocFn(hgobj->num_joints * sizeof(NUGOBJPC *), ".\\pc\\nuhgobj.c", 543);
                memcpy(hgobj->layers[i].gobjs, src->layers[i].gobjs, hgobj->num_joints * sizeof(NUGOBJPC *));
                for (j = 0; j < src->num_joints; j++) {
                    if (src->layers[i].gobjs[j] != NULL) {
                        hgobj->layers[i].gobjs[j] = (NUGOBJPC *)NuGobjCopy((NUGOBJ *)src->layers[i].gobjs[j]);
                    }
                }
            }
            if (src->layers[i].blend_gobjs != NULL) {
                hgobj->layers[i].blend_gobjs = NuMemAllocFn(hgobj->num_joints * sizeof(NUGOBJPC *), ".\\pc\\nuhgobj.c", 557);
                memcpy(hgobj->layers[i].blend_gobjs, src->layers[i].blend_gobjs, hgobj->num_joints * sizeof(NUGOBJPC *));
                for (j = 0; j < src->num_joints; j++) {
                    if (src->layers[i].blend_gobjs[j] != NULL) {
                        hgobj->layers[i].blend_gobjs[j] = (NUGOBJPC *)NuGobjCopy((NUGOBJ *)src->layers[i].blend_gobjs[j]);
                    }
                }
            }
            if (src->layers[i].skin_gobj != NULL) {
                hgobj->layers[i].skin_gobj = (NUGOBJPC *)NuGobjCopy((NUGOBJ *)src->layers[i].skin_gobj);
            }
            if (src->layers[i].blend_skin_gobj != NULL) {
                hgobj->layers[i].blend_skin_gobj = (NUGOBJPC *)NuGobjCopy((NUGOBJ *)src->layers[i].blend_skin_gobj);
            }
        }
    }
    if (src->points_of_interest != NULL) {
        hgobj->points_of_interest = NuMemAllocFn(hgobj->num_points_of_interest * sizeof(NUPOINTOFINTEREST), ".\\pc\\nuhgobj.c", 583);
        memcpy(hgobj->points_of_interest, src->points_of_interest, hgobj->num_points_of_interest * sizeof(NUPOINTOFINTEREST));
    }
    if (src->poi_ixs != NULL) {
        hgobj->poi_ixs = NuMemAllocFn(hgobj->num_poi_ixs, ".\\pc\\nuhgobj.c", 589);
        memcpy(hgobj->poi_ixs, src->poi_ixs, hgobj->num_poi_ixs);
    }
    if (src->shadow_data != NULL) {
        n = 1;
        for (src_shadow = src->shadow_data; src_shadow->joint != 0xff; src_shadow++) {
            n++;
        }
        hgobj->shadow_data = NuMemAllocFn(n * sizeof(NUSHADOWDATA), ".\\pc\\nuhgobj.c", 606);
        memcpy(hgobj->shadow_data, src->shadow_data, n * sizeof(NUSHADOWDATA));
        shadow = hgobj->shadow_data;
        for (src_shadow = src->shadow_data; src_shadow->joint != 0xff; src_shadow++, shadow++) {
            if (src_shadow->ellipsoids != NULL) {
                shadow->ellipsoids = NuMemAllocFn(src_shadow->nellipsoids * sizeof(NUELLIPSOID), ".\\pc\\nuhgobj.c", 615);
                memcpy(shadow->ellipsoids, src_shadow->ellipsoids, src_shadow->nellipsoids * sizeof(NUELLIPSOID));
            }
            if (src_shadow->cylinders != NULL) {
                shadow->cylinders = NuMemAllocFn(src_shadow->ncylinders * sizeof(NUCYLINDER), ".\\pc\\nuhgobj.c", 621);
                memcpy(shadow->cylinders, src_shadow->cylinders, src_shadow->ncylinders * sizeof(NUCYLINDER));
            }
            if (src_shadow->shadow_meshes != NULL) {
                shadow->shadow_meshes = NuMemAllocFn(src_shadow->nshadow_meshes * sizeof(NUSHADOWMESH), ".\\pc\\nuhgobj.c", 629);
                memcpy(shadow->shadow_meshes, src_shadow->shadow_meshes, src_shadow->nshadow_meshes * sizeof(NUSHADOWMESH));
                for (k = 0; k < src_shadow->nshadow_meshes; k++) {
                    n = *(int *)&src_shadow->shadow_meshes[k].verts->w;
                    shadow->shadow_meshes[k].verts = NuMemAllocFn(n * sizeof(NUVEC4), ".\\pc\\nuhgobj.c", 639);
                    memcpy(shadow->shadow_meshes[k].verts, src_shadow->shadow_meshes[k].verts, n * sizeof(NUVEC4));
                    count = 0;
                    for (j = 0; j < n; j++) {
                        count += *(int *)&src_shadow->shadow_meshes[k].normals[j].w;
                    }
                    shadow->shadow_meshes[k].normals = NuMemAllocFn(count * sizeof(NUVEC4), ".\\pc\\nuhgobj.c", 651);
                    memcpy(shadow->shadow_meshes[k].normals, src_shadow->shadow_meshes[k].normals, count * sizeof(NUVEC4));
                }
            }
        }
    }
    if (src->collision_data != NULL) {
        hgobj->collision_data = NuMemAllocFn(sizeof(NUCOLLISIONDATA), ".\\pc\\nuhgobj.c", 662);
        *(NUCOLLISIONDATA *)hgobj->collision_data = *(NUCOLLISIONDATA *)src->collision_data;
        COLL(hgobj)->hdrs = NuMemAllocFn(COLL(src)->nitems * sizeof(NUCOLLISIONHDR), ".\\pc\\nuhgobj.c", 666);
        memcpy(COLL(hgobj)->hdrs, COLL(src)->hdrs, COLL(src)->nitems * sizeof(NUCOLLISIONHDR));
        for (k = 0; k < COLL(src)->nitems; k++) {
            switch (COLL(src)->hdrs[k].type) {
                case 1:
                    COLL(hgobj)->hdrs[k].data = NuMemAllocFn(sizeof(NUCOLLISIONSHAPE), ".\\pc\\nuhgobj.c", 675);
                    *(NUCOLLISIONSHAPE *)COLL(hgobj)->hdrs[k].data = *(NUCOLLISIONSHAPE *)COLL(src)->hdrs[k].data;
                    break;
            }
        }
    }
    if (src->numtexanims != 0) {
        hgobj->texanims = NuMemAllocFn(src->numtexanims * sizeof(NUTEXANIM), ".\\pc\\nuhgobj.c", 690);
        memcpy(hgobj->texanims, src->texanims, src->numtexanims * sizeof(NUTEXANIM));
        hgobj->texanim_tids = NuMemAllocFn(src->numtexanims * sizeof(i16), ".\\pc\\nuhgobj.c", 693);
        memcpy(hgobj->texanim_tids, src->texanim_tids, src->numtexanims * sizeof(i16));
        for (i = 0; i < src->numtexanims; i++) {
            src_ta = &src->texanims[i];
            ta = &hgobj->texanims[i];
            ta->prev = NULL;
            ta->succ = NULL;
            ta->tids = NuMemAllocFn(ta->numtids * sizeof(i16), ".\\pc\\nuhgobj.c", 704);
            memcpy(ta->tids, src_ta->tids, ta->numtids * sizeof(i16));
            ta->scriptname = NuMemAllocFn(strlen(src_ta->scriptname) + 1, ".\\pc\\nuhgobj.c", 708);
            memcpy(ta->scriptname, src_ta->scriptname, strlen(src_ta->scriptname) + 1);
            ta->ntaname = NuMemAllocFn(strlen(src_ta->ntaname) + 1, ".\\pc\\nuhgobj.c", 710);
            memcpy(ta->ntaname, src_ta->ntaname, strlen(src_ta->ntaname) + 1);
            ta->env = NuTexAnimEnvCreate(NULL, src_ta->mtl, src_ta->tids, NuTexAnimProgFind(src_ta->scriptname));
        }
        for (i = 0; i < hgobj->numtexanims - 1; i++) {
            hgobj->texanims[i].succ = &hgobj->texanims[i + 1];
            hgobj->texanims[i + 1].prev = &hgobj->texanims[i];
        }
        NuTexAnimAddList(hgobj->texanims);
    }
    return hgobj;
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
            } else if (version < 0x3032554e) {
                NuError("GHG file is out of date - needs to be reconverted (FILE VER:%d SYS VER:%d) - '%s'", version, nughg_version, fname);
            } else {
                NuError("GHG loader is out of date - need newer 3d system (FILE VER:%d SYS VER:%d) - '%s'", version, nughg_version, fname);
            }
            NuError("Reading %s", fname);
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

void NuGHGCreateTextures(NUHGOBJ *hgobj, VARIPTR *pptr, VARIPTR *ptr, VARIPTR end) {
    int *hdr;
    NUGHGTEXPC *tex;
    char *data;
    int i;
    int j;

    hdr = pptr->s32;
    tex = (NUGHGTEXPC *)((char *)hdr + hdr[2]);
    data = (char *)hdr + hdr[3];
    hgobj->tids = NULL;
    hgobj->numtid = 0;
    hgobj->d3d_textures = (void **)tex;
    hgobj->num_d3d_textures = hdr[0];
    if (hdr[0] > 0) {
        for (i = 0; i < hdr[0] - 1; i++) {
            PCFrameLock();
            hgobj->d3d_textures[i] = NULL;
            if (tex[i].id < 0) {
                tex[i].id = -tex[i].id;
                d3dCreateCubeTextureFromMemory(data + tex[i].offset, tex[i + 1].offset - tex[i].offset, &hgobj->d3d_textures[i]);
                hgobj->d3d_textures[i + 1] = NULL;
                hgobj->d3d_textures[i + 2] = NULL;
                hgobj->d3d_textures[i + 3] = NULL;
                hgobj->d3d_textures[i + 4] = NULL;
                hgobj->d3d_textures[i + 5] = NULL;
                i += 5;
            } else {
                d3dCreateTextureFromMemory(data + tex[i].offset, tex[i + 1].offset - tex[i].offset, &hgobj->d3d_textures[i]);
            }
            PCFrameUnlock();
            Sleep(1);
        }
        PCFrameLock();
        hgobj->d3d_textures[i] = NULL;
        if (tex[i].id < 0) {
            tex[i].id = -tex[i].id;
            d3dCreateCubeTextureFromMemory(data + tex[i].offset, hdr[4] - tex[i].offset, &hgobj->d3d_textures[i]);
        } else {
            d3dCreateTextureFromMemory(data + tex[i].offset, hdr[4] - tex[i].offset, &hgobj->d3d_textures[i]);
        }
        PCFrameUnlock();
        Sleep(1);
    } else {
        hgobj->d3d_textures = NULL;
    }
    for (j = 0; j < hgobj->nummtl; j++) {
        if (hgobj->mtls[j]->tid == 0) {
            hgobj->mtls[j]->tid = 0;
            hgobj->mtls[j]->unknown_24 = 0;
            hgobj->mtls[j]->unknown_25 = 0;
        } else {
            hgobj->mtls[j]->tid = (hgobj->mtls[j]->tid - 1) | 0x8000;
        }
    }
    for (j = 0; j < hgobj->nummtl; j++) {
        hgobj->mtls[j]->anim_textures = hgobj->d3d_textures;
    }
    for (j = 0; j < hgobj->nummtl; j++) {
        if (hgobj->mtls[j]->next != NULL) {
            if (hgobj->mtls[j]->fxid != 0x98 && hgobj->mtls[j]->fxid != 0x95 && hgobj->mtls[j]->fxid != 0x87 &&
                hgobj->mtls[j]->fxid != 0x86 && hgobj->mtls[j]->fxid != 0x9b && hgobj->mtls[j]->fxid != 0x89 &&
                hgobj->mtls[j]->fxid != 0x99 && hgobj->mtls[j]->fxid != 0x9a && hgobj->mtls[j]->fxid != 0x9c) {
                hgobj->mtls[j]->fxid = hgobj->mtls[j]->next->fxid;
            }
        } else {
            hgobj->mtls[j]->next = NULL;
        }
    }
}

void NuGHGCreateBuffers(NUHGOBJ *hgobj, VARIPTR *pptr, VARIPTR *ptr, VARIPTR end) {
    int *hdr;
    NUGHGBUFPC *vbdesc;
    NUGHGBUFPC *ibdesc;
    NUGHGBUFPC desc;
    char *ibdata;
    char *vbdata;
    void *vblock;
    void *iblock;
    int i;

    hdr = pptr->s32;
    vbdesc = (NUGHGBUFPC *)((char *)hdr + hdr[3]);
    ibdesc = (NUGHGBUFPC *)((char *)hdr + hdr[6]);
    vbdata = (char *)hdr + hdr[4];
    ibdata = (char *)hdr + hdr[7];
    hgobj->vertex_buffers = (void **)vbdesc;
    hgobj->num_vertex_buffers = hdr[0];
    for (i = 0; i < hdr[0]; i++) {
        PCFrameLock();
        if (vbdesc[i].size != 0) {
            desc = vbdesc[i];
            d3dCreateVertexBuffer(desc.size, 0, 0, 1, &hgobj->vertex_buffers[i]);
            ((NUGHGBUFOBJ *)hgobj->vertex_buffers[i])->lpVtbl->Lock(hgobj->vertex_buffers[i], 0, 0, &vblock, 0);
            memcpy(vblock, vbdata + desc.offset, desc.size);
            ((NUGHGBUFOBJ *)hgobj->vertex_buffers[i])->lpVtbl->Unlock(hgobj->vertex_buffers[i]);
        } else {
            NuError("Empty VB allocation");
        }
        PCFrameUnlock();
        Sleep(1);
    }
    for (i = 0; i < hdr[1]; i++) {
        PCFrameLock();
        if (0 != ibdesc[i].size) {
            desc = ibdesc[i];
            d3dCreateIndexBuffer(desc.size, 0, 0x65, 1, &hgobj->index_buffer, NULL); /* D3DFMT_INDEX16 */
            ((NUGHGBUFOBJ *)hgobj->index_buffer)->lpVtbl->Lock(hgobj->index_buffer, 0, 0, &iblock, 0);
            memcpy(iblock, ibdata + desc.offset, desc.size);
            ((NUGHGBUFOBJ *)hgobj->index_buffer)->lpVtbl->Unlock(hgobj->index_buffer);
        } else {
            NuError("Empty IB allocation");
        }
        PCFrameUnlock();
        Sleep(1);
    }
}

void NuGHGFixupGobj(VARIPTR start, NUGOBJPC *gobj, NUHGOBJ *hgo) {
    NUGOBJPC *g;
    NUGEOMPC *geom;
    NUPRIMPC *prim;
    NUPRIMPC *p;
    NUBLENDGEOMPC *blend;
    NUFACEONGEOMPC *fg;
    int i;
    int *offp;

    g = gobj;
    if (g == NULL) {
        return;
    }
    do {
        if (g->geoms != NULL) {
            g->geoms = (NUGEOMPC *)((char *)g->geoms + start.intaddr);
            geom = g->geoms;
            if (geom != NULL) {
                do {
                    geom->mtl = hgo->mtls[geom->mtl_id];
                    prim = (NUPRIMPC *)((char *)geom + 0x98);
                    if (geom->prim != NULL) {
                        geom->prim = prim;
                        prim = (NUPRIMPC *)((char *)prim + 0x50);
                        p = geom->prim;
                        p->flag = 1;
                        while (p->next != NULL) {
                            p->next = prim;
                            prim = (NUPRIMPC *)((char *)prim + 0x50);
                            p->next->flag = 1;
                            p = p->next;
                        }
                    }
                    if (geom->blend != NULL) {
                        blend = (NUBLENDGEOMPC *)((char *)geom->blend + (int)geom + 0x38);
                        geom->blend = blend;
                        blend->unknown_08 = blend->unknown_08 != NULL ? (int *)((char *)blend->unknown_08 + (int)blend + 8) : NULL;
                        geom->blend->unknown_0c =
                            geom->blend->unknown_0c != NULL ? (int *)((char *)geom->blend->unknown_0c + (int)geom->blend + 0xc) : NULL;
                        geom->blend->offsets =
                            geom->blend->offsets != NULL ? (int *)((char *)geom->blend->offsets + (int)geom->blend + 4) : NULL;
                        for (i = 0; i < geom->blend->count; i++) {
                            offp = &geom->blend->offsets[i];
                            if (geom->blend->offsets[i] != 0) {
                                *offp = geom->blend->offsets[i] + (int)geom->blend->offsets + i * 4;
                            }
                        }
                    }
                    if (geom->next == NULL) {
                        break;
                    }
                    geom->next = (NUGEOMPC *)((char *)geom->next + start.intaddr);
                    geom = geom->next;
                } while (geom != NULL);
            }
        }
        if (g->faceongeoms != NULL) {
            g->faceongeoms = (NUFACEONGEOMPC *)((char *)g->faceongeoms + start.intaddr);
            fg = g->faceongeoms;
            if (fg != NULL) {
                do {
                    fg->mtl = hgo->mtls[fg->mtl_id];
                    fg->data = fg->data + start.intaddr;
                    if (fg->next == NULL) {
                        break;
                    }
                    fg->next = (NUFACEONGEOMPC *)((char *)fg->next + start.intaddr);
                    fg = fg->next;
                } while (fg != NULL);
            }
        }
        if (g->next == NULL) {
            return;
        }
        g->next = (NUGOBJPC *)((char *)g->next + start.intaddr);
        g = g->next;
    } while (g != NULL);
}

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

#define GHG_FIXUP(start, ptr, end, name) NuGHGFixup(start, ptr, end)

#define GHG_LOAD_SIZE(buf, end) ((end).intaddr)

void NuGHGBindLayers(NUHGOBJ *hgobj) {
    int i;
    int j;
    NULAYERDATA *layer;

    layer = hgobj->layers;
    for (i = 0; i < hgobj->num_layers; i++) {
        if (layer->gobjs != NULL) {
            for (j = 0; j < hgobj->num_joints; j++) {
                if (layer->gobjs[j] != NULL) {
                    NuGHGBindGobj(hgobj, layer->gobjs[j]);
                }
            }
        }
        if (layer->skin_gobj != NULL) {
            NuGHGBindGobj(hgobj, layer->skin_gobj);
        }
        if (layer->blend_gobjs != NULL) {
            for (j = 0; j < hgobj->num_joints; j++) {
                if (layer->blend_gobjs[j] != NULL) {
                    NuGHGBindGobj(hgobj, layer->blend_gobjs[j]);
                }
            }
        }
        if (layer->blend_skin_gobj != NULL) {
            NuGHGBindGobj(hgobj, layer->blend_skin_gobj);
        }
        layer++;
    }
}

/* Fixes a loaded .ghp up into an object: allocates it from *ptr, relocates the file's
 * offsets, makes its materials, joints, layers, texture animations, shadow records and
 * buffers. */
NUHGOBJ *NuGHGFixup(VARIPTR start, VARIPTR *ptr, VARIPTR end) {
    NUHGOBJ *hgo;
    NUSHADOWDATA *shad;
    NUSHADOWMESH *smesh;
    int i;
    int base;
    int *f;
    int j;
    int *table;
    NUMTL *mtl;
    NUMTL *saved_next;
    NULAYERDATA *layer;
    NUCOLLISIONDATA *coll;
    NUCOLLISIONHDR *chdr;
    unsigned int u;
    NUTEXANIM *ta;
    int nshadow;
    VARIPTR tex;
    VARIPTR buf;
    NUGOBJPC **gobjs;
    NUTEXANIMPROG *prog;

    f = start.s32;
    base = start.intaddr;
    if (f[4 / 4] < nughg_version) {
        NuError("GHG file is out of date - needs to be reconverted (FILE VER:%d SYS VER:%d)", f[4 / 4], nughg_version);
    } else if (f[4 / 4] > nughg_version + 1) {
        NuError("GHG loader is out of date - need newer 3d system (FILE VER:%d SYS VER:%d)", f[4 / 4], nughg_version);
    }
    hgo = (NUHGOBJ *)((ptr->intaddr + 0xf) & ~0xf);
    ptr->intaddr = (unsigned int)hgo + sizeof(NUHGOBJ);
    memset(hgo, 0, sizeof(NUHGOBJ));
    hgo->loadtype = 1;
    if (f[0x14 / 4] != 0) {
        hgo->mtls = (NUMTL **)ptr->intaddr;
        ptr->intaddr += f[0x10 / 4] * 4;
        hgo->nummtl = f[0x10 / 4];
        table = (int *)(f[0x14 / 4] + base);
        for (i = 0; i < hgo->nummtl; i++) {
            hgo->mtls[i] = (NUMTL *)(table[i] + base);
            saved_next = hgo->mtls[i]->next;
            NuMtlAdd(hgo->mtls[i]);
            hgo->mtls[i]->next = saved_next;
            if (hgo->mtls[i]->fxid == 0x82) {
                hgo->mtls[i]->attrib.alpha = 0;
                hgo->mtls[i]->attrib.lighting = 2;
            } else if (hgo->mtls[i]->fxid == 0x81) {
                hgo->mtls[i]->attrib.alpha = 0;
            }
        }
        for (i = 0; i < hgo->nummtl; i++) {
            mtl = hgo->mtls[i];
            u = (unsigned int)mtl->next;
            if (u == 0xffffffff) {
                mtl->next = NULL;
            } else if (u != 0 && u < 0x10000) {
                mtl->next = hgo->mtls[u - 1];
            }
        }
    }
    ptr->intaddr = (ptr->intaddr + 0xf) & ~0xf;
    hgo->tbrdist = *(float *)&f[0x84 / 4];
    hgo->string_table = (char *)(f[0x30 / 4] + base);
    hgo->string_table_size = f[0x34 / 4];
    hgo->num_joints = (unsigned char)f[0x18 / 4];
    hgo->joints = (NUJOINTDATA *)(f[0x1c / 4] + base);
    hgo->T = (NUMTX *)(f[0x20 / 4] + base);
    hgo->INV_WT = (NUMTX *)(f[0x24 / 4] + base);
    hgo->num_joint_ixs = (unsigned char)f[0x28 / 4];
    hgo->joint_ixs = (unsigned char *)(f[0x2c / 4] + base);
    for (i = 0; i < hgo->num_joints; i++) {
        if (*(int *)((char *)hgo->joints + i * 0x60 + 0x4c) != 0) {
            *(int *)((char *)hgo->joints + i * 0x60 + 0x4c) += base;
        }
    }
    if (f[0x38 / 4] != 0) {
        hgo->num_poi_ixs = (unsigned char)f[0x38 / 4];
        hgo->poi_ixs = (unsigned char *)(f[0x3c / 4] + base);
    }
    if (f[0x40 / 4] != 0) {
        hgo->num_points_of_interest = (unsigned char)f[0x40 / 4];
        hgo->points_of_interest = (NUPOINTOFINTEREST *)(f[0x44 / 4] + base);
        for (i = 0; i < hgo->num_points_of_interest; i++) {
            if (hgo->points_of_interest[i].name != NULL) {
                hgo->points_of_interest[i].name += base;
            }
        }
    }
    layer = (NULAYERDATA *)(f[0x4c / 4] + base);
    hgo->layers = (NULAYERDATA *)(f[0x4c / 4] + base);
    hgo->num_layers = (unsigned char)f[0x48 / 4];
    for (i = 0; i < hgo->num_layers; i++) {
        if (layer->name != NULL) {
            layer->name += base;
        }
        if (layer->gobjs != NULL) {
            gobjs = (NUGOBJPC **)((int)layer->gobjs + base);
            layer->gobjs = gobjs;
            for (j = 0; j < hgo->num_joints; j++) {
                if (gobjs[j] != NULL) {
                    gobjs[j] = (NUGOBJPC *)((int)gobjs[j] + base);
                    NuGHGFixupGobj(start, gobjs[j], hgo);
                }
            }
        }
        if (layer->skin_gobj != NULL) {
            layer->skin_gobj = (NUGOBJPC *)((int)layer->skin_gobj + base);
            NuGHGFixupGobj(start, layer->skin_gobj, hgo);
        }
        if (layer->blend_gobjs != NULL) {
            gobjs = (NUGOBJPC **)((int)layer->blend_gobjs + base);
            layer->blend_gobjs = gobjs;
            for (j = 0; j < hgo->num_joints; j++) {
                if (gobjs[j] != NULL) {
                    gobjs[j] = (NUGOBJPC *)((int)gobjs[j] + base);
                    NuGHGFixupGobj(start, gobjs[j], hgo);
                }
            }
        }
        if (layer->blend_skin_gobj != NULL) {
            layer->blend_skin_gobj = (NUGOBJPC *)((int)layer->blend_skin_gobj + base);
            NuGHGFixupGobj(start, layer->blend_skin_gobj, hgo);
        }
        layer++;
    }
    *(int *)&hgo->sphere_radius = f[0x54 / 4];
    *(int *)&hgo->sphere_yoff = f[0x58 / 4];
    hgo->min = *(NUVEC *)&f[0x5c / 4];
    hgo->max = *(NUVEC *)&f[0x68 / 4];
    *(int *)&hgo->cylinder_yoff = f[0x74 / 4];
    *(int *)&hgo->cylinder_height = f[0x78 / 4];
    *(int *)&hgo->cylinder_radius = f[0x7c / 4];
    hgo->collision_data = NULL;
    if (f[0x80 / 4] != 0) {
        coll = (NUCOLLISIONDATA *)(f[0x80 / 4] + base);
        hgo->collision_data = coll;
        coll->hdrs = (NUCOLLISIONHDR *)((int)coll->hdrs + base);
        for (u = 0; u < coll->nitems; u++) {
            chdr = &coll->hdrs[u];
            chdr->data = (void *)((int)chdr->data + base);
        }
    }
    hgo->numtexanims = f[0x88 / 4];
    if (hgo->numtexanims != 0) {
        hgo->texanims = (NUTEXANIM *)(f[0x8c / 4] + base);
        for (i = 0; i < hgo->numtexanims; i++) {
            ta = &hgo->texanims[i];
            ta->prev = NULL;
            ta->succ = NULL;
            ta->tids = (short *)((int)ta->tids + base);
            for (j = 0; j < ta->numtids; j++) {
                ta->tids[j] |= 0x8000;
            }
            ta->mtl = hgo->mtls[(int)ta->mtl];
            ta->scriptname += base;
            ta->ntaname += base;
            prog = NuTexAnimProgFind(ta->scriptname);
            ptr->intaddr = (ptr->intaddr + 0xf) & ~0xf;
            ta->env = NuTexAnimEnvCreate(ptr, ta->mtl, ta->tids, prog);
        }
        for (i = 0; i < hgo->numtexanims - 1; i++) {
            hgo->texanims[i].succ = &hgo->texanims[i + 1];
            hgo->texanims[i + 1].prev = &hgo->texanims[i];
        }
        NuTexAnimAddList(hgo->texanims);
    }
    hgo->shadow_data = NULL;
    hgo->nshadow_data_pc = 0;
    if (f[0x50 / 4] != 0) {
        shad = hgo->shadow_data = (NUSHADOWDATA *)(f[0x50 / 4] + base);
        nshadow = 0;
        while ((signed char)shad->joint != -1) {
            nshadow++;
            if (shad->nellipsoids != 0) {
                shad->ellipsoids = (NUELLIPSOID *)((int)shad->ellipsoids + base);
            }
            if (shad->ncylinders != 0) {
                shad->cylinders = (NUCYLINDER *)((int)shad->cylinders + base);
            }
            if (shad->nshadow_meshes != 0) {
                shad->shadow_meshes = (NUSHADOWMESH *)((int)shad->shadow_meshes + base);
                smesh = shad->shadow_meshes;
                for (j = 0; j < shad->nshadow_meshes; j++) {
                    smesh->verts = (NUVEC4 *)((int)smesh->verts + base);
                    smesh->normals = (NUVEC4 *)((int)smesh->normals + base);
                    smesh++;
                }
            }
            shad++;
        }
        hgo->nshadow_data_pc = nshadow;
    }
    tex.s32 = (int *)(*(int *)(f[0xc / 4] + base) + base);
    buf.s32 = (int *)(*(int *)(f[0xc / 4] + base + 4) + base);
    NuGHGCreateTextures(hgo, &tex, ptr, end);
    NuGHGCreateBuffers(hgo, &buf, ptr, end);
    NuGHGBindLayers(hgo);
    if (f[4 / 4] >= nughg_version + 1 && f[0x90 / 4] != 0) {
        hgo->display_scene_pc = (void *)(base + f[0x90 / 4]);
        FixDisplayScene((NUDISPLAYSCENE *)hgo->display_scene_pc, hgo->mtls, NULL, NULL);
    }
    ptr->intaddr = (ptr->intaddr + 0xf) & ~0xf;
    return hgo;
}

NUHGOBJ *NuGHGLoad(char *fname, VARIPTR *opbuff, VARIPTR end) {
    NUHGOBJ *hgo = NULL;
    VARIPTR ptr;
    VARIPTR start;

    ptr.intaddr = (opbuff->intaddr + 3) & ~3;
    if (NuFileLoadBuffer(fname, ptr.voidptr, end.intaddr) > 0) {
        start = ptr;
        ptr.intaddr += *start.s32;
        hgo = NuGHGFixup(start, &ptr, end);
        *opbuff = ptr;
        if (ptr.intaddr > end.intaddr) {
            NuError("NuGHGReadEx - buffer overflow by %d bytes", ptr.intaddr - end.intaddr);
        }
    }
    return hgo;
}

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

void Unk_00576300(void) {
}

void Unk_00576310(void) {
}

void Unk_00576320(void) {
}
