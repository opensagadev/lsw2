// from matohero src/nu2api/nu3d/pc/nugobj.c
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/numtl.h"

/* The graphics object list: whether it is kept, its head and its length. */
int nugobj_list_enabled;

NUGOBJ *nugobj_list;

int nugobj_count;

int PCReleaseComObject(void *object);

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
    return 0;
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
    NUGOBJ *gobj;
    NUGOBJ *next;

    if (nugobj_list_enabled != 0 && nugobj_list != NULL) {
        do {
            next = nugobj_list->sysnext;
            NuGobjDestroy(nugobj_list);
            nugobj_list = next;
        } while (next != NULL);
    }
}

void FUN_0057b7a0(void) {
    if (nugobj_list_enabled) {
        NuGobjDestroyAll();
    }
    nugobj_list = NULL;
    nugobj_list_enabled = 1;
}
