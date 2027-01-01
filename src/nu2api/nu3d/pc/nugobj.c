// from matohero src/nu2api/nu3d/pc/nugobj.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/numtl.h"

/* The graphics object list: whether it is kept, its head and its length. */
int nugobj_list_enabled;

NUGOBJ *nugobj_list;

int g_unk033886cc;

int nugobj_count;

int PCReleaseComObject(void *object);

#include "nu2api/numath/numath.h"
#include "nu2api/nu3d/nurndr.h"

#include <string.h>

void *FUN_005a7020(void *vb, unsigned int flags);
void *FUN_005a63e0(void *vb, int offset, int size);
void *FUN_005a6390(void *vb);
void FUN_005a63c0(void *vb);

typedef struct PC_GOBJ_REGISTRY_AUX {
    struct PC_GOBJ_REGISTRY_AUX *next;
    int type;
    unsigned short index_count;
    unsigned short index_capacity;
    void *payload;
    unsigned char unknown_10[4];
    unsigned char unknown_14;
    unsigned char unknown_15[0x27];
    int first_vertex;
    unsigned char unknown_40[0x10];
} PC_GOBJ_REGISTRY_AUX;

typedef struct PC_GOBJ_NATIVE_RESOURCE {
    int target_count;
    NUVEC **targets;
    float *weights;
    NUVEC *vertices;
    void *resource;
} PC_GOBJ_NATIVE_RESOURCE;

typedef struct PC_GOBJ_SKIN_RECORD {
    struct PC_GOBJ_SKIN_RECORD *next;
    int unknown_04;
    int weight_count;
    int matrix_count;
    int *matrix_indices;
    float *weights;
} PC_GOBJ_SKIN_RECORD;

typedef struct PC_GOBJ_REGISTRY_CHILD {
    struct PC_GOBJ_REGISTRY_CHILD *next;
    int owns_vertices;
    int vertex_buffer_index;
    unsigned char unknown_0c[4];
    int vertex_count;
    unsigned char unknown_14[4];
    int base_vertex;
    void *locked_vertices;
    void *owned_buffer;
    unsigned char unknown_24[8];
    struct PC_GOBJ_REGISTRY_AUX *auxiliary;
    struct PC_GOBJ_SKIN_RECORD *skin;
    NUVEC4 *skin_weights;
    struct PC_GOBJ_NATIVE_RESOURCE *native_resource;
    unsigned char unknown_3c[0xc];
    struct PC_BUFFER_RESOURCE *vertex_buffer;
    unsigned char unknown_4c[0x1c];
    int vertex_type;
    unsigned int stream_format;
    unsigned char unknown_70[0x28];
} PC_GOBJ_REGISTRY_CHILD;

NUGOBJ *NuGobjCreate(void) {
    NUGOBJ *gobj = NuMemAllocFn(sizeof(NUGOBJ), ".\\pc\\nugobj.c", 150);
    NUGOBJ *head;

    memset(gobj, 0, sizeof(NUGOBJ));
    head = nugobj_list;
    if (head != NULL) {
        head->syslast = gobj;
    }
    gobj->sysnext = head;
    nugobj_count++;
    gobj->syslast = NULL;
    nugobj_list = gobj;
    return gobj;
}

void FUN_0057ae60(int value) {
    g_unk033886cc = value;
}

PC_GOBJ_REGISTRY_CHILD *FUN_0057ae70(void) {
    PC_GOBJ_REGISTRY_CHILD *geom = NuMemAllocFn(sizeof(PC_GOBJ_REGISTRY_CHILD), ".\\pc\\nugobj.c", 215);
    memset(geom, 0, sizeof(PC_GOBJ_REGISTRY_CHILD));
    return geom;
}

PC_GOBJ_REGISTRY_AUX *FUN_0057aea0(PC_GOBJ_REGISTRY_AUX *source, int vertex_count) {
    PC_GOBJ_REGISTRY_AUX *copy = NuMemAllocFn(sizeof(PC_GOBJ_REGISTRY_AUX), ".\\pc\\nugobj.c", 223);
    *copy = *source;
    if (copy->next != NULL) {
        copy->next = FUN_0057aea0(source->next, vertex_count);
    }
    if (copy->payload != NULL) {
        copy->payload = NuMemAllocFn(copy->index_capacity * 2, ".\\pc\\nugobj.c", 233);
        memcpy(copy->payload, source->payload, copy->index_capacity * 2);
    }
    source->payload = NULL;
    return copy;
}

PC_GOBJ_REGISTRY_CHILD *FUN_0057af30(PC_GOBJ_REGISTRY_CHILD *source) {
    int i;
    int offset;
    PC_GOBJ_REGISTRY_CHILD *copy = FUN_0057ae70();
    *copy = *source;
    if (source->next != NULL) {
        copy->next = FUN_0057af30(source->next);
    }
    if (copy->owns_vertices != 0) {
        source->owns_vertices = 0;
        source->vertex_buffer_index = -1;
    }
    if (copy->auxiliary != NULL) {
        copy->auxiliary = FUN_0057aea0(source->auxiliary, copy->vertex_count);
    }
    if (copy->skin != NULL) {
        copy->skin = NuMemAllocFn(source->vertex_count * sizeof(PC_GOBJ_SKIN_RECORD), ".\\pc\\nugobj.c", 301);
        memcpy(copy->skin, source->skin, source->vertex_count * sizeof(PC_GOBJ_SKIN_RECORD));
        for (i = 0; i < source->vertex_count; i++) {
            copy->skin[i].matrix_indices = NuMemAllocFn(source->skin[i].matrix_count * sizeof(int), ".\\pc\\nugobj.c", 305);
            memcpy(copy->skin[i].matrix_indices, source->skin[i].matrix_indices, source->skin[i].matrix_count * sizeof(int));
            copy->skin[i].weights = NuMemAllocFn(source->skin[i].weight_count * sizeof(float), ".\\pc\\nugobj.c", 308);
            memcpy(copy->skin[i].weights, source->skin[i].weights, source->skin[i].weight_count * sizeof(float));
            if (i < source->vertex_count - 1) {
                copy->skin[i].next = &copy->skin[i + 1];
            } else {
                copy->skin[i].next = NULL;
            }
        }
    }
    if (copy->skin_weights != NULL) {
        copy->skin_weights = NuMemAllocFn(copy->vertex_count * sizeof(NUVEC4), ".\\pc\\nugobj.c", 327);
        memcpy(copy->skin_weights, source->skin_weights, copy->vertex_count * sizeof(NUVEC4));
    }
    if (copy->native_resource != NULL) {
        copy->native_resource = NuMemAllocFn(sizeof(PC_GOBJ_NATIVE_RESOURCE), ".\\pc\\nugobj.c", 335);
        *copy->native_resource = *source->native_resource;
        copy->native_resource->weights = NuMemAllocFn(copy->native_resource->target_count * sizeof(float), ".\\pc\\nugobj.c", 338);
        memcpy(copy->native_resource->weights, source->native_resource->weights, copy->native_resource->target_count * sizeof(float));
        copy->native_resource->vertices =
            NuMemAllocFn(copy->native_resource->target_count * copy->vertex_count * sizeof(NUVEC), ".\\pc\\nugobj.c", 342);
        memcpy(copy->native_resource->vertices, source->native_resource->vertices,
               copy->native_resource->target_count * copy->vertex_count * sizeof(NUVEC));
        copy->native_resource->targets = NuMemAllocFn(copy->native_resource->target_count * sizeof(NUVEC *), ".\\pc\\nugobj.c", 345);
        offset = 0;
        for (i = 0; i < copy->native_resource->target_count; i++) {
            copy->native_resource->targets[i] = &copy->native_resource->vertices[offset];
            offset += copy->vertex_count;
        }
    }
    source->vertex_buffer = NULL;
    source->base_vertex = 0;
    source->locked_vertices = NULL;
    source->owned_buffer = NULL;
    return copy;
}

PC_GOBJ_REGISTRY_CHILD *FUN_0057b240(void) {
    PC_GOBJ_REGISTRY_CHILD *geom = NuMemAllocFn(sizeof(PC_GOBJ_REGISTRY_CHILD), ".\\pc\\nugobj.c", 411);
    memset(geom, 0, sizeof(PC_GOBJ_REGISTRY_CHILD));
    return geom;
}

PC_GOBJ_REGISTRY_CHILD *FUN_0057b270(PC_GOBJ_REGISTRY_CHILD *source) {
    PC_GOBJ_REGISTRY_CHILD *geom = FUN_0057b240();
    PC_GOBJ_REGISTRY_CHILD *next = geom->next;
    memcpy(geom, source, 0x1c);
    geom->next = next;
    return geom;
}

void Unk_0057b2b0(void) {
    NuError("Unhandled geom type!");
}

void FUN_0057b2c0(PC_GOBJ_REGISTRY_CHILD *geom) {
    if (geom->owned_buffer != NULL) {
        NuMemFreeFn(geom->owned_buffer, ".\\pc\\nugobj.c", 645);
        geom->owned_buffer = NULL;
    }
}

void *FUN_0057b2f0(PC_GOBJ_REGISTRY_CHILD *geom, int use_copy, unsigned int flags) {
    NUVTX_TC1 *data;
    if (use_copy != 0 && geom->owned_buffer != NULL) {
        return geom->owned_buffer;
    }
    if (geom->vertex_buffer != NULL) {
        data = FUN_005a7020(geom->vertex_buffer, flags);
    } else {
        NuError("NuGeomUnlockVB : Failed to lock vertex buffer!");
    }
    geom->locked_vertices = data + geom->base_vertex;
    return geom->locked_vertices;
}

void *FUN_0057b340(PC_GOBJ_REGISTRY_AUX *prim) {
    return prim->payload;
}

void Unk_0057b350(void) {
    NuError("weird func");
}

void Unk_0057b360(void) {
    NuError("empty func");
}

void fun_00602ea0(struct PC_GOBJ_REGISTRY_CHILD *child, struct PC_GOBJ_REGISTRY_AUX *aux) {
    struct PC_GOBJ_REGISTRY_AUX *link;

    struct PC_GOBJ_REGISTRY_AUX *last = NULL;
    for (link = child->auxiliary; link != NULL; link = link->next) {
        last = link;
    }
    if (last != NULL) {
        last->next = aux;
    } else {
        child->auxiliary = aux;
    }
}

PC_GOBJ_REGISTRY_AUX *FUN_0057b3a0(int count, int type) {
    PC_GOBJ_REGISTRY_AUX *prim = NuMemAllocFn(sizeof(PC_GOBJ_REGISTRY_AUX), ".\\pc\\nugobj.c", 783);
    memset(prim, 0, sizeof(PC_GOBJ_REGISTRY_AUX));
    prim->type = type;
    prim->index_count = (unsigned short)count;
    prim->index_capacity = (unsigned short)count;
    prim->unknown_14 = 0xff;
    if (type > 2) {
        prim->payload = NuMemAllocFn(count * 2, ".\\pc\\nugobj.c", 806);
    }
    return prim;
}

void PcGobjRegistryAuxClearPayload(struct PC_GOBJ_REGISTRY_AUX *aux) {
    if (aux != NULL && aux->payload != NULL) {
        aux->payload = NULL;
    }
}

/* Size of a vertex of the given type (0 for a type this doesn't know). */
int NuPCVertexSize(int vtxtype) {
    switch (vtxtype) {
        case 0x53:
            return 0x1c;
        case 0x1000:
            return 4;
        case 0xdd:
            return 0x40;
        case 0x5d:
            return 0x38;
        case 0xd9:
            return 0x2c;
        case 0x59:
            return 0x24;
        case 0x11:
            return 0x10;
        case 1:
            return 0xc;
        case 3:
            return 0xa0;
        case 0x4b:
            return 0x24;
        case 0x40:
            return 8;
        case -1:
        case 0:
            return 0;
        case 0x51:
            return 0x18;
    }
    NuError("NuVtxStride: Unknown vertex type!");
    return 0;
}

void NuGobjSetRenderPlane(NUGOBJ *gobj, int renderplane) {
    NUGEOM *geom;
    for (geom = gobj->geom; geom != NULL; geom = geom->next) {
        NUMTL *mtl = geom->mtl;
        NuMtlRemove(mtl);
        NuMtlSetRenderPlane(mtl, renderplane);
    }
}

void NuGobjSetDestAlphTest(NUGOBJ *gobj, int date, int datm) {
    NUGEOM *geom;
    for (geom = gobj->geom; geom != NULL; geom = geom->next) {
        NUMTL *mtl = geom->mtl;
        mtl->attrib.date = date;
        mtl->attrib.datm = datm;
        NuMtlUpdate(mtl);
    }
}

/* Frees a geometry's per-stream buffer, detaches its primitives' data and releases the
 * Direct3D object of its vertex buffer set. */
void NuPCGeomRelease(void *geom_) {
    NUGEOM *geom = (NUGEOM *)geom_;
    NUGEOMPRIM *prim;
    NUGEOMPRIM *next;

    prim = geom->prim;
    if (geom->unknown_20 != 0) {
        NuMemFreeFn((void *)geom->unknown_20, ".\\pc\\nugobj.c", 0x285);
        geom->unknown_20 = 0;
    }
    while (prim != NULL) {
        next = prim->next;
        if (prim->unknown_0c != 0) {
            prim->unknown_0c = 0;
        }
        prim = next;
    }
    if (geom->vbset != NULL && geom->vbset->vb[3] != 0) {
        PCReleaseComObject((void *)geom->vbset->vb[3]);
    }
}

void *FUN_0057b600(PC_GOBJ_REGISTRY_CHILD *geom, int use_copy) {
    void *vb;
    int size;
    int offset;
    int length;
    if (use_copy != 0 && geom->owned_buffer != NULL) {
        return geom->owned_buffer;
    }
    vb = geom->vertex_buffer;
    if (vb != NULL) {
        size = NuPCVertexSize(geom->vertex_type);
        offset = geom->base_vertex * size;
        length = geom->vertex_count * size;
        geom->locked_vertices = FUN_005a63e0(vb, offset, length);
        return geom->locked_vertices;
    }
    return NULL;
}

void FUN_0057b650(PC_GOBJ_REGISTRY_CHILD *geom, int use_copy) {
    if (use_copy != 0 && geom->owned_buffer != NULL) {
        if (geom->locked_vertices == NULL) {
            geom->locked_vertices = FUN_005a6390(geom->vertex_buffer);
        }
        memcpy(geom->locked_vertices, geom->owned_buffer, NuPCVertexSize(geom->vertex_type) * geom->vertex_count);
    }
    if (geom->locked_vertices != NULL) {
        FUN_005a63c0(geom->vertex_buffer);
    }
    geom->locked_vertices = NULL;
}

/* Releases a graphics object's geometry and takes it off the list. */
__inline void NuGobjDestroy(NUGOBJ *gobj) {
    NUGEOM *geom;
    NUGEOM *next;
    NUFACEONGEOM *faceon;

    geom = gobj->geom;
    faceon = (NUFACEONGEOM *)gobj->faceon_geom;
    while (geom != NULL) {
        next = geom->next;
        NuPCGeomRelease(geom);
        geom = next;
    }
    for (; faceon != NULL; faceon = faceon->next) {
    }
    if (gobj->syslast != NULL) {
        gobj->syslast->sysnext = gobj->sysnext;
    }
    if (gobj->sysnext != NULL) {
        gobj->sysnext->syslast = gobj->syslast;
    }
    nugobj_count--;
}

/* Releases every graphics object on the list. */
void NuGobjDestroyAll(void) {
    NUGOBJ *next;

    if (nugobj_list_enabled) {
        while (nugobj_list != NULL) {
            next = nugobj_list->sysnext;
            NuGobjDestroy(nugobj_list);
            nugobj_list = next;
        }
    }
}

void FUN_0057b7a0(void) {
    if (nugobj_list_enabled) {
        NuGobjDestroyAll();
    }
    nugobj_list = NULL;
    nugobj_list_enabled = 1;
}

void Unk_0057b7d0(void) {
}
