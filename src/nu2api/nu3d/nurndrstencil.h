#ifndef NURNDRSTENCIL_H
#define NURNDRSTENCIL_H

#include "nu2api/numath/numath.h"

typedef struct nuellipsoid_s {
    NUVEC centre;
    NUVEC y_axis;
    NUVEC x_axis;
    NUVEC z_axis;
} NUELLIPSOID;

typedef struct nucylinder_s {
    NUVEC centre;
    NUVEC y_axis;
    NUVEC4 x_axis;
    NUVEC4 z_axis;
    char pad[8];
} NUCYLINDER;

typedef struct nushadowmesh_s {
    NUVEC4 *normals;
    NUVEC4 *verts;
} NUSHADOWMESH;

typedef struct nushadowdata_s {
    NUELLIPSOID *ellipsoids;
    NUCYLINDER *cylinders;
    NUSHADOWMESH *shadow_meshes;
    unsigned char nellipsoids;
    unsigned char ncylinders;
    unsigned char nshadow_meshes;
    unsigned char joint;
} NUSHADOWDATA;

typedef struct shadstoretype_s {
    NUMTX mtx;
    NUELLIPSOID *ellipsoids;
    NUCYLINDER *cylinders;
    NUSHADOWMESH *shadow_meshes;
    NUVEC ldir;
    unsigned int shade;
    float fade;
    float fadefar;
    unsigned char nellipsoids;
    unsigned char ncylinders;
    unsigned char nshadow_meshes;
    unsigned char shadowid;
} shadstoretype;

/* A vertex of a shadow volume. */
typedef struct pcstencilvtx_s {
    float x;
    float y;
    float z;
    unsigned int diffuse;
} PCSTENCILVTX;

#ifdef __cplusplus
extern "C" {
#endif

    extern shadstoretype pc_shadstore[0x118];
    extern int pc_shadstore_enabled;
    extern int pc_shadstore_id;
    extern int pc_nshadstore;
    extern int pc_stencil_vertex_count;
    extern PCSTENCILVTX pc_stencil_vertices[14000];

    void PCStencilBuild(unsigned int mask, unsigned int state);
#ifdef __cplusplus
}
#endif

#endif
