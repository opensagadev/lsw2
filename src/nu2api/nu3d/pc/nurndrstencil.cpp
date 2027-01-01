// from matohero src/nu2api/nu3d/pc/nurndrstencil.cpp and src/nu2api/nu3d/pc/nurndritem.cpp
#include "common.h"
#include <math.h>
#include <string.h>

#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nu3d/d3dx9_api.h"
extern "C" {
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvec4.h"
#include "nu2api/numath/nuvu0.h"
}
#include "nu2api/nu3d/nurndrstencil.h"
#include "nu2api/nu3d/nushader.h"
#include "nu2api/nucore/pcdisplay.h"

/* A vertex of a shadow volume. */
typedef struct pcstencilvtx_s {
    float x;
    float y;
    float z;
    unsigned int diffuse;
} PCSTENCILVTX;

typedef struct pcquadvtx_s {
    float x;
    float y;
    float z;
    float rhw;
    unsigned int diffuse;
    float u;
    float v;
} PCQUADVTX;

extern "C" int pc_hw_feature_8; /* pcapi.cpp */

extern "C" {
    extern unsigned int curlightcol;
    void PCSetVertexDeclaration(int type);
    void PCStencilQuadCreate(void);
    void NuDlistReleaseVertexBuffer(void);
    void NuDlistCreateVertexBuffer(void);
    void PCStencilDrawVolumes(void);
    void PCStencilDrawQuad(void);
    void PCStencilVolumePasses(void);
    void PCStencilBuild(unsigned int mask, unsigned int state);
    void PCSetWorldIdentity(void);
    void PCStencilCylinder(NUCYLINDER *cylinder, NUMTX *mtx, NUVEC *ext);
    void PCStencilEllipsoid(NUELLIPSOID *e, NUMTX *mtx, NUVEC *ext, float y, float y2);
    void PCStencilPols(NUMTX *mtx, NUVEC4 *norms, NUVEC4 *verts, NUVEC *ext);
    void PCStencilSetup(NUVEC *dir);
}

/* The screen quad's vertex buffer (4 vertices), the volumes' vertex and index buffers, and
 * whether the vertex buffer holds the volumes already (set after the first, small, upload). */
IDirect3DVertexBuffer9 *pc_stencil_quad_vb;

IDirect3DVertexBuffer9 *pc_stencil_vb;

void *pc_stencil_ib;

int pc_stencil_uploaded;

/* The number of vertices collected. */
int pc_stencil_vertex_count;

PCSTENCILVTX pc_stencil_vertices[14000];

/* The stencil test the screen quad is drawn with: the function, the pass operation and the
 * reference value. */
int pc_stencil_func = 2;

int pc_stencil_pass = 1;

int pc_stencil_ref = 0x60;

extern "C" {
    shadstoretype pc_shadstore[0x118];

    int pc_nshadstore;
}

unsigned int pc_stencil_nstarts;

NUVEC pc_stencil_ring[8];

float FUN_0057d180(float a, float b) {
    if (a != 0.0f && b != 0.0f) {
        return a / b;
    }
    return 0.0f;
}

int pc_stencil_stat;

int pc_stencil_starts[250];

extern "C" void PCStencilCylinder(NUCYLINDER *cylinder, NUMTX *mtx, NUVEC *ext) {
    NUVEC4 pts[32];
    NUVEC4 c;
    NUVEC axis[8];
    NUVEC u;
    NUVEC n;
    float inv;
    float len;
    float t0;
    float t1;
    int i;

    if (*(unsigned char *)&cylinder->centre.x & 1) {
        pts[4].x = cylinder->centre.x;
        pts[4].y = cylinder->centre.y;
        pts[4].z = cylinder->centre.z;
        pts[4].w = 1.0f;
        NuVec4MtxTransformH(&c, &pts[4], mtx);
        pts[0].x = cylinder->y_axis.x + cylinder->centre.x;
        pts[0].y = cylinder->y_axis.y + cylinder->centre.y;
        pts[0].z = cylinder->y_axis.z + cylinder->centre.z;
        pts[0].w = 1.0f;
        NuVec4MtxTransformH(&pts[0], &pts[0], mtx);
        axis[0].x = pts[0].x - c.x;
        axis[0].y = pts[0].y - c.y;
        axis[0].z = pts[0].z - c.z;
        pts[1].x = cylinder->x_axis.x + cylinder->centre.x;
        pts[1].y = cylinder->x_axis.y + cylinder->centre.y;
        pts[1].z = cylinder->x_axis.z + cylinder->centre.z;
        pts[1].w = 1.0f;
        NuVec4MtxTransformH(&pts[1], &pts[1], mtx);
        axis[1].x = pts[1].x - c.x;
        axis[1].y = pts[1].y - c.y;
        axis[1].z = pts[1].z - c.z;
        pts[2].x = cylinder->z_axis.x + cylinder->centre.x;
        pts[2].y = cylinder->z_axis.y + cylinder->centre.y;
        pts[2].z = cylinder->z_axis.z + cylinder->centre.z;
        pts[2].w = 1.0f;
        NuVec4MtxTransformH(&pts[2], &pts[2], mtx);
        axis[2].x = pts[2].x - c.x;
        axis[2].y = pts[2].y - c.y;
        axis[2].z = pts[2].z - c.z;
        u.x = axis[0].x;
        u.y = axis[0].y;
        u.z = axis[0].z;
        NuVecCross(&n, &axis[0], ext);
        len = n.x * n.x + n.y * n.y + n.z * n.z;
        if (len > 0.0f) {
            len = NuFsqrt(len);
            len = len != 0.0f ? 1.0f / len : 0.0f;
        }
        n.x = n.x * len;
        n.y = n.y * len;
        n.z = n.z * len;
        inv = u.x * u.x + u.y * u.y + u.z * u.z;
        if (inv > 0.0f) {
            inv = NuFsqrt(inv);
            inv = inv != 0.0f ? 1.0f / inv : 0.0f;
        } else {
            inv = 0.0f;
        }
        t0 = n.x * axis[1].x + n.y * axis[1].y + n.z * axis[1].z;
        t1 = n.x * axis[2].x + n.y * axis[2].y + n.z * axis[2].z;
        len = NuFsqrt(t0 * t0 + t1 * t1);
        for (i = 0; i < 10; i++) {
            pc_stencil_stat += 2;
            switch (i) {
                case 0:
                    pts[0].x = n.x * len + u.x;
                    pts[0].y = n.y * len + u.y;
                    pts[0].z = n.z * len + u.z;
                    pts[1].x = n.x * len - u.x;
                    pts[1].y = n.y * len - u.y;
                    pts[1].z = n.z * len - u.z;
                    break;
                case 1:
                    pts[0].x = n.x * len - u.x;
                    pts[0].y = n.y * len - u.y;
                    pts[0].z = n.z * len - u.z;
                    pts[1].x = n.x * len * 0.707107 - u.x - (inv * len) * u.x * 0.707107;
                    pts[1].y = n.y * len * 0.707107 - u.y - (inv * len) * u.y * 0.707107;
                    pts[1].z = n.z * len * 0.707107 - u.z - (inv * len) * u.z * 0.707107;
                    break;
                case 2:
                    pts[0].x = n.x * len * 0.707107 - u.x - (inv * len) * u.x * 0.707107;
                    pts[0].y = n.y * len * 0.707107 - u.y - (inv * len) * u.y * 0.707107;
                    pts[0].z = n.z * len * 0.707107 - u.z - (inv * len) * u.z * 0.707107;
                    pts[1].x = -u.x - len * u.x;
                    pts[1].y = -u.y - len * u.y;
                    pts[1].z = -u.z - len * u.z;
                    break;
                case 3:
                    pts[0].x = -u.x - len * u.x;
                    pts[0].y = -u.y - len * u.y;
                    pts[0].z = -u.z - len * u.z;
                    pts[1].x = -u.x - n.x * len * 0.707107 - (inv * len) * u.x * 0.707107;
                    pts[1].y = -u.y - n.y * len * 0.707107 - (inv * len) * u.y * 0.707107;
                    pts[1].z = -u.z - n.z * len * 0.707107 - (inv * len) * u.z * 0.707107;
                    break;
                case 4:
                    pts[0].x = -u.x - n.x * len * 0.707107 - (inv * len) * u.x * 0.707107;
                    pts[0].y = -u.y - n.y * len * 0.707107 - (inv * len) * u.y * 0.707107;
                    pts[0].z = -u.z - n.z * len * 0.707107 - (inv * len) * u.z * 0.707107;
                    pts[1].x = -u.x - n.x * len;
                    pts[1].y = -u.y - n.y * len;
                    pts[1].z = -u.z - n.z * len;
                    break;
                case 5:
                    pts[0].x = -u.x - n.x * len;
                    pts[0].y = -u.y - n.y * len;
                    pts[0].z = -u.z - n.z * len;
                    pts[1].x = u.x - n.x * len;
                    pts[1].y = u.y - n.y * len;
                    pts[1].z = u.z - n.z * len;
                    break;
                case 6:
                    pts[0].x = u.x - n.x * len;
                    pts[0].y = u.y - n.y * len;
                    pts[0].z = u.z - n.z * len;
                    pts[1].x = u.x - n.x * len * 0.707107 + (inv * len) * u.x * 0.707107;
                    pts[1].y = u.y - n.y * len * 0.707107 + (inv * len) * u.y * 0.707107;
                    pts[1].z = u.z - n.z * len * 0.707107 + (inv * len) * u.z * 0.707107;
                    break;
                case 7:
                    pts[0].x = u.x - n.x * len * 0.707107 + (inv * len) * u.x * 0.707107;
                    pts[0].y = u.y - n.y * len * 0.707107 + (inv * len) * u.y * 0.707107;
                    pts[0].z = u.z - n.z * len * 0.707107 + (inv * len) * u.z * 0.707107;
                    pts[1].x = (len + 1.0f) * u.x;
                    pts[1].y = (len + 1.0f) * u.y;
                    pts[1].z = (len + 1.0f) * u.z;
                    break;
                case 8:
                    pts[0].x = (len + 1.0f) * u.x;
                    pts[0].y = (len + 1.0f) * u.y;
                    pts[0].z = (len + 1.0f) * u.z;
                    pts[1].x = u.x - n.x * len * -0.707107 + (inv * len) * u.x * 0.707107;
                    pts[1].y = u.y - n.y * len * -0.707107 + (inv * len) * u.y * 0.707107;
                    pts[1].z = u.z - n.z * len * -0.707107 + (inv * len) * u.z * 0.707107;
                    break;
                case 9:
                    pts[0].x = u.x - n.x * len * -0.707107 + (inv * len) * u.x * 0.707107;
                    pts[0].y = u.y - n.y * len * -0.707107 + (inv * len) * u.y * 0.707107;
                    pts[0].z = u.z - n.z * len * -0.707107 + (inv * len) * u.z * 0.707107;
                    pts[1].x = n.x * len + u.x;
                    pts[1].y = n.y * len + u.y;
                    pts[1].z = n.z * len + u.z;
                    break;
            }
            pts[0].x = pts[0].x + c.x;
            pts[0].y = pts[0].y + c.y;
            pts[0].z = pts[0].z + c.z;
            pts[1].x = pts[1].x + c.x;
            pts[1].y = pts[1].y + c.y;
            pts[1].z = pts[1].z + c.z;
            pts[2].x = pts[0].x + ext->x * 5.0f;
            pts[2].y = pts[0].y + ext->y * 5.0f;
            pts[2].z = pts[0].z + ext->z * 5.0f;
            pts[3].x = pts[1].x + ext->x * 5.0f;
            pts[3].y = pts[1].y + ext->y * 5.0f;
            pts[3].z = pts[1].z + ext->z * 5.0f;
            pc_stencil_vertices[pc_stencil_vertex_count].x = pts[0].x;
            pc_stencil_vertices[pc_stencil_vertex_count].y = pts[0].y;
            pc_stencil_vertices[pc_stencil_vertex_count].z = pts[0].z;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].x = pts[2].x;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].y = pts[2].y;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].z = pts[2].z;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].x = pts[3].x;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].y = pts[3].y;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].z = pts[3].z;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].x = pts[1].x;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].y = pts[1].y;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].z = pts[1].z;
            pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].diffuse = 0xffffffff;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].diffuse = 0xffffffff;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].diffuse = 0xffffffff;
            pc_stencil_vertex_count += 4;
        }
    } else {
        pts[4].x = cylinder->centre.x;
        pts[4].y = cylinder->centre.y;
        pts[4].z = cylinder->centre.z;
        pts[4].w = 1.0f;
        NuVec4MtxTransformH(&c, &pts[4], mtx);
        pts[0].x = cylinder->y_axis.x + cylinder->centre.x;
        pts[0].y = cylinder->y_axis.y + cylinder->centre.y;
        pts[0].z = cylinder->y_axis.z + cylinder->centre.z;
        pts[0].w = 1.0f;
        NuVec4MtxTransformH(&pts[0], &pts[0], mtx);
        axis[0].x = pts[0].x - c.x;
        axis[0].y = pts[0].y - c.y;
        axis[0].z = pts[0].z - c.z;
        pts[1].x = cylinder->x_axis.x + cylinder->centre.x;
        pts[1].y = cylinder->x_axis.y + cylinder->centre.y;
        pts[1].z = cylinder->x_axis.z + cylinder->centre.z;
        pts[1].w = 1.0f;
        NuVec4MtxTransformH(&pts[1], &pts[1], mtx);
        axis[1].x = pts[1].x - c.x;
        axis[1].y = pts[1].y - c.y;
        axis[1].z = pts[1].z - c.z;
        pts[2].x = cylinder->z_axis.x + cylinder->centre.x;
        pts[2].y = cylinder->z_axis.y + cylinder->centre.y;
        pts[2].z = cylinder->z_axis.z + cylinder->centre.z;
        pts[2].w = 1.0f;
        NuVec4MtxTransformH(&pts[2], &pts[2], mtx);
        axis[2].x = pts[2].x - c.x;
        axis[2].y = pts[2].y - c.y;
        axis[2].z = pts[2].z - c.z;
        u.x = axis[0].x;
        u.y = axis[0].y;
        u.z = axis[0].z;
        NuVecCross(&n, &axis[0], ext);
        len = n.x * n.x + n.y * n.y + n.z * n.z;
        if (len > 0.0f) {
            len = NuFsqrt(len);
            len = len != 0.0f ? 1.0f / len : 0.0f;
        }
        n.x = n.x * len;
        n.y = n.y * len;
        n.z = n.z * len;
        inv = u.x * u.x + u.y * u.y + u.z * u.z;
        if (inv > 0.0f) {
            inv = NuFsqrt(inv);
            inv = inv != 0.0f ? 1.0f / inv : 0.0f;
        } else {
            inv = 0.0f;
        }
        t0 = n.x * axis[1].x + n.y * axis[1].y + n.z * axis[1].z;
        t1 = n.x * axis[2].x + n.y * axis[2].y + n.z * axis[2].z;
        len = NuFsqrt(t0 * t0 + t1 * t1);
        n.x = n.x * len;
        n.y = n.y * len;
        n.z = n.z * len;
        for (i = 0; i < 4; i++) {
            switch (i) {
                case 0:
                    pts[0].x = n.x + u.x;
                    pts[0].y = n.y + u.y;
                    pts[0].z = n.z + u.z;
                    pts[1].x = n.x - u.x;
                    pts[1].y = n.y - u.y;
                    pts[1].z = n.z - u.z;
                    break;
                case 1:
                    pts[0].x = n.x - u.x;
                    pts[0].y = n.y - u.y;
                    pts[0].z = n.z - u.z;
                    pts[1].x = -u.x - n.x;
                    pts[1].y = -u.y - n.y;
                    pts[1].z = -u.z - n.z;
                    break;
                case 2:
                    pts[0].x = -u.x - n.x;
                    pts[0].y = -u.y - n.y;
                    pts[0].z = -u.z - n.z;
                    pts[1].x = u.x - n.x;
                    pts[1].y = u.y - n.y;
                    pts[1].z = u.z - n.z;
                    break;
                case 3:
                    pts[0].x = u.x - n.x;
                    pts[0].y = u.y - n.y;
                    pts[0].z = u.z - n.z;
                    pts[1].x = n.x + u.x;
                    pts[1].y = n.y + u.y;
                    pts[1].z = n.z + u.z;
                    break;
            }
            pts[0].x = pts[0].x + c.x;
            pts[0].y = pts[0].y + c.y;
            pts[0].z = pts[0].z + c.z;
            pts[1].x = pts[1].x + c.x;
            pts[1].y = pts[1].y + c.y;
            pts[1].z = pts[1].z + c.z;
            pts[2].x = pts[0].x + ext->x * 5.0f;
            pts[2].y = pts[0].y + ext->y * 5.0f;
            pts[2].z = pts[0].z + ext->z * 5.0f;
            pts[3].x = pts[1].x + ext->x * 5.0f;
            pts[3].y = pts[1].y + ext->y * 5.0f;
            pts[3].z = pts[1].z + ext->z * 5.0f;
            pc_stencil_vertices[pc_stencil_vertex_count].x = pts[0].x;
            pc_stencil_vertices[pc_stencil_vertex_count].y = pts[0].y;
            pc_stencil_vertices[pc_stencil_vertex_count].z = pts[0].z;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].x = pts[2].x;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].y = pts[2].y;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].z = pts[2].z;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].x = pts[3].x;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].y = pts[3].y;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].z = pts[3].z;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].x = pts[1].x;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].y = pts[1].y;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].z = pts[1].z;
            pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
            pc_stencil_vertices[pc_stencil_vertex_count + 1].diffuse = 0xffffffff;
            pc_stencil_vertices[pc_stencil_vertex_count + 2].diffuse = 0xffffffff;
            pc_stencil_vertices[pc_stencil_vertex_count + 3].diffuse = 0xffffffff;
            pc_stencil_vertex_count += 4;
        }
    }
}

extern "C" void PCStencilEllipsoid(NUELLIPSOID *e, NUMTX *mtx, NUVEC *ext, float y, float y2) {
    NUVEC4 pts[32];
    NUVEC4 c;
    NUVEC axis[8];

    int i;
    int j;

    pts[4].x = e->centre.x;
    pts[4].y = e->centre.y;
    pts[4].z = e->centre.z;
    pts[4].w = 1.0f;
    NuVec4MtxTransformH(&c, &pts[4], mtx);
    pts[0].x = e->x_axis.x + e->centre.x;
    pts[0].y = e->x_axis.y + e->centre.y;
    pts[0].z = e->x_axis.z + e->centre.z;
    pts[0].w = 1.0f;
    NuVec4MtxTransformH(&pts[0], &pts[0], mtx);
    axis[0].x = pts[0].x - c.x;
    axis[0].y = pts[0].y - c.y;
    axis[0].z = pts[0].z - c.z;
    pts[1].x = e->y_axis.x + e->centre.x;
    pts[1].y = e->y_axis.y + e->centre.y;
    pts[1].z = e->y_axis.z + e->centre.z;
    pts[1].w = 1.0f;
    NuVec4MtxTransformH(&pts[1], &pts[1], mtx);
    axis[1].x = pts[1].x - c.x;
    axis[1].y = pts[1].y - c.y;
    axis[1].z = pts[1].z - c.z;
    pts[2].x = e->z_axis.x + e->centre.x;
    pts[2].y = e->z_axis.y + e->centre.y;
    pts[2].z = e->z_axis.z + e->centre.z;
    pts[2].w = 1.0f;
    NuVec4MtxTransformH(&pts[2], &pts[2], mtx);
    axis[2].x = pts[2].x - c.x;
    axis[2].y = pts[2].y - c.y;
    axis[2].z = pts[2].z - c.z;
    axis[4].x = NuFsqrt(axis[0].x * axis[0].x + axis[0].y * axis[0].y + axis[0].z * axis[0].z);
    axis[4].x = axis[4].x != 0.0f ? 1.0f / axis[4].x : 0.0f;
    axis[4].y = NuFsqrt(axis[1].x * axis[1].x + axis[1].y * axis[1].y + axis[1].z * axis[1].z);
    axis[4].y = axis[4].y != 0.0f ? 1.0f / axis[4].y : 0.0f;
    axis[4].z = NuFsqrt(axis[2].x * axis[2].x + axis[2].y * axis[2].y + axis[2].z * axis[2].z);
    axis[4].z = axis[4].z != 0.0f ? 1.0f / axis[4].z : 0.0f;
    if (pc_stencil_nstarts < 250) {
        pc_stencil_starts[pc_stencil_nstarts] = pc_stencil_vertex_count;
        pc_stencil_nstarts++;
    }
    for (i = 0, j = 1; i < 8; i++, j++) {
        float pa;
        float pb;
        float pc;

        pc_stencil_stat += 2;
        pa = (axis[0].x * pc_stencil_ring[i].x + axis[0].y * pc_stencil_ring[i].y + axis[0].z * pc_stencil_ring[i].z) * axis[4].x;
        pb = (axis[1].x * pc_stencil_ring[i].x + axis[1].y * pc_stencil_ring[i].y + axis[1].z * pc_stencil_ring[i].z) * axis[4].y;
        pc = (axis[2].x * pc_stencil_ring[i].x + axis[2].y * pc_stencil_ring[i].y + axis[2].z * pc_stencil_ring[i].z) * axis[4].z;
        pts[0].x = pa * axis[0].x + pb * axis[1].x + pc * axis[2].x;
        pts[0].y = pa * axis[0].y + pb * axis[1].y + pc * axis[2].y;
        pts[0].z = pa * axis[0].z + pb * axis[1].z + pc * axis[2].z;
        pa = (axis[0].x * pc_stencil_ring[j & 7].x + axis[0].y * pc_stencil_ring[j & 7].y + axis[0].z * pc_stencil_ring[j & 7].z) *
             axis[4].x;
        pb = (axis[1].x * pc_stencil_ring[j & 7].x + axis[1].y * pc_stencil_ring[j & 7].y + axis[1].z * pc_stencil_ring[j & 7].z) *
             axis[4].y;
        pc = (axis[2].x * pc_stencil_ring[j & 7].x + axis[2].y * pc_stencil_ring[j & 7].y + axis[2].z * pc_stencil_ring[j & 7].z) *
             axis[4].z;
        pts[1].x = pa * axis[0].x + pb * axis[1].x + pc * axis[2].x;
        pts[1].y = pa * axis[0].y + pb * axis[1].y + pc * axis[2].y;
        pts[1].z = pa * axis[0].z + pb * axis[1].z + pc * axis[2].z;
        pts[0].x = pts[0].x + c.x;
        pts[0].y = pts[0].y + c.y;
        pts[0].z = pts[0].z + c.z;
        pts[1].x = pts[1].x + c.x;
        pts[1].y = pts[1].y + c.y;
        pts[1].z = pts[1].z + c.z;
        pts[2].x = pts[0].x + ext->x;
        pts[2].y = pts[0].y + ext->y;
        pts[2].z = pts[0].z + ext->z;
        pts[3].x = pts[1].x + ext->x;
        pts[3].y = pts[1].y + ext->y;
        pts[3].z = pts[1].z + ext->z;
        pc_stencil_vertices[pc_stencil_vertex_count].diffuse = curlightcol;
        pc_stencil_vertices[pc_stencil_vertex_count].x = pts[0].x;
        pc_stencil_vertices[pc_stencil_vertex_count].y = pts[0].y;
        pc_stencil_vertices[pc_stencil_vertex_count].z = pts[0].z;
        pc_stencil_vertex_count++;
        pc_stencil_vertices[pc_stencil_vertex_count].diffuse = curlightcol;
        pc_stencil_vertices[pc_stencil_vertex_count].x = pts[2].x;
        pc_stencil_vertices[pc_stencil_vertex_count].y = pts[2].y;
        pc_stencil_vertices[pc_stencil_vertex_count].z = pts[2].z;
        pc_stencil_vertex_count++;
        pc_stencil_vertices[pc_stencil_vertex_count].diffuse = curlightcol;
        pc_stencil_vertices[pc_stencil_vertex_count].x = pts[3].x;
        pc_stencil_vertices[pc_stencil_vertex_count].y = pts[3].y;
        pc_stencil_vertices[pc_stencil_vertex_count].z = pts[3].z;
        pc_stencil_vertex_count++;
        pc_stencil_vertices[pc_stencil_vertex_count].diffuse = curlightcol;
        pc_stencil_vertices[pc_stencil_vertex_count].x = pts[1].x;
        pc_stencil_vertices[pc_stencil_vertex_count].y = pts[1].y;
        pc_stencil_vertices[pc_stencil_vertex_count].z = pts[1].z;
        pc_stencil_vertex_count++;
    }
}

/* The angles of a direction: the heading about Y (written to the third argument) and the
 * pitch (written to the second). */
extern "C" void PCStencilDirAngles(NUVEC *dir, float *pitch, float *yaw) {
    *yaw = (float)NuAtan2D(dir->x, dir->z);
    *pitch = (float)NuAtan2D(-dir->y, NuFsqrt(dir->x * dir->x + dir->z * dir->z));
}

/* Rotates a vector by the angle about X, then about Y (angles in NUANG units). */
extern "C" void PCStencilRotate(NUVEC *v, float pitch, float yaw) {
    float sx = NU_SIN_LUT((int)pitch);
    float cx = NU_SIN_LUT((int)(pitch + 16384.0f));
    float sy = NU_SIN_LUT((int)yaw);
    float cy = NU_SIN_LUT((int)(yaw + 16384.0f));
    float t = cx * v->z + sx * v->y;

    v->y = cx * v->y - sx * v->z;
    v->z = t * cy - sy * v->x;
    v->x = t * sy + cy * v->x;
}

/* Turns the light direction into the extrusion vector (in place: (0, 0, its length), turned
 * back by the angles) and fills the ring of 8 unit vectors turned the same way. */
extern "C" void PCStencilSetup(NUVEC *dir) {
    float ang[3];
    int i;
    NUVEC *r;

    PCStencilDirAngles(dir, &ang[0], &ang[1]);
    if (ang[0] < 8192.0f) {
        ang[0] = 8192.0f;
    }
    dir->z = NuFsqrt(dir->z * dir->z + dir->y * dir->y + dir->x * dir->x);
    dir->x = 0.0f;
    dir->y = 0.0f;
    PCStencilRotate(dir, ang[0], ang[1]);
    r = pc_stencil_ring;
    i = 0;
    do {
        r->x = NU_COS_LUT(i / 8);
        r->y = -NU_SIN_LUT(i / 8);
        r->z = 0.0f;
        PCStencilRotate(r, ang[0], ang[1]);
        r++;
        i += 0x10000;
    } while ((INT_PTR)r < (INT_PTR)&pc_stencil_ring[8]);
}

extern "C" {
    int NuPCVertexSize(int vtxtype);
    void PCSetVertexDeclaration(int type);
    NUGLOBALRNDRSTATE *RndrStateGetSharedGlobalState(void);
    extern NUMTX nurndr_envrot;
    extern NUMTX g_unk0388af00;
    void NudxTx_GetTextureSurface(void *texture, int level, void **surface);
    IDirect3DSurface9 *PCGetBackBuffer(void);
    int NuRndrBeginScene(int hRT);
    void NuRndrEndScene(void);
}

#define GEOM_VTXTYPE(g) (((int *)(g))[0x1a])
#define GEOM_STRIDE(g) (((int *)(g))[0x22])

/* Adds the volume of a shadow mesh: each face turned from the light gets a cap and a quad
 * for each edge, stretched along ext. */
extern "C" void PCStencilPols(NUMTX *mtx, NUVEC4 *norms, NUVEC4 *verts, NUVEC *ext) {
    int buf[0x100];
    _VUMTX *m;
    _VUVEC *p;
    int nfaces;
    int nv;
    int count;
    NUVEC4 *vp;
    NUVEC4 *last;
    NUVEC4 dst;

    p = (_VUVEC *)(((INT_PTR)buf + 15) & ~15);
    m = (_VUMTX *)p;
    p += 4;
    NuCameraGetVPCSMtx();
    m->m = *mtx;
    nfaces = *(int *)&verts->w;
    for (; nfaces > 0; nfaces--) {
        p[0].v4 = *norms;
        p[0].w = 1.0f;
        NuVec4MtxRotateVU0(&p[0].v4, &p[0].v4, &m->m);
        if (!((p[0].x * ext->x) + p[0].y * ext->y + p[0].z * ext->z > 0.0f)) {
            NUVEC4 src;

            nv = *(int *)&norms->w;
            pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
            src = verts[0];
            src.w = 1.0f;
            NuVec4MtxTransformH(&dst, &src, &m->m);
            pc_stencil_vertices[pc_stencil_vertex_count].x = dst.x;
            pc_stencil_vertices[pc_stencil_vertex_count].y = dst.y;
            pc_stencil_vertices[pc_stencil_vertex_count].z = dst.z;
            pc_stencil_vertex_count++;
            pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
            src = verts[1];
            src.w = 1.0f;
            NuVec4MtxTransformH(&dst, &src, &m->m);
            pc_stencil_vertices[pc_stencil_vertex_count].x = dst.x;
            pc_stencil_vertices[pc_stencil_vertex_count].y = dst.y;
            pc_stencil_vertices[pc_stencil_vertex_count].z = dst.z;
            pc_stencil_vertex_count++;
            pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
            src = verts[2];
            src.w = 1.0f;
            NuVec4MtxTransformH(&dst, &src, &m->m);
            pc_stencil_vertices[pc_stencil_vertex_count].x = dst.x;
            pc_stencil_vertices[pc_stencil_vertex_count].y = dst.y;
            pc_stencil_vertices[pc_stencil_vertex_count].z = dst.z;
            pc_stencil_vertex_count++;
            if (nv == 4) {
                pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
                src = verts[3];
                src.w = 1.0f;
                NuVec4MtxTransformH(&dst, &src, &m->m);
                pc_stencil_vertices[pc_stencil_vertex_count].x = dst.x;
                pc_stencil_vertices[pc_stencil_vertex_count].y = dst.y;
                pc_stencil_vertices[pc_stencil_vertex_count].z = dst.z;
                pc_stencil_vertex_count++;
            } else {
                pc_stencil_vertices[pc_stencil_vertex_count].x = dst.x;
                pc_stencil_vertices[pc_stencil_vertex_count].y = dst.y;
                pc_stencil_vertices[pc_stencil_vertex_count].z = dst.z;
                pc_stencil_vertex_count++;
            }
            vp = verts;
            count = *(int *)&norms->w;
            if (count > 0) {
                do {
                    pc_stencil_stat += 6;
                    p[0].v4 = *vp;
                    p[0].w = 1.0f;
                    NuVec4MtxTransformH(&p[0].v4, &p[0].v4, &m->m);
                    if (count == 1) {
                        p[1].v4 = *verts;
                    } else {
                        p[1].v4 = vp[1];
                    }
                    p[1].w = 1.0f;
                    NuVec4MtxTransformH(&p[1].v4, &p[1].v4, &m->m);
                    p[2].x = p[0].x + ext->x;
                    p[2].w = 1.0f;
                    p[2].y = p[0].y + ext->y;
                    p[2].z = ext->z + p[0].z;
                    p[3].x = p[1].x + ext->x;
                    p[3].y = p[1].y + ext->y;
                    p[3].z = p[1].z + ext->z;
                    p[3].w = 1.0f;
                    pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
                    pc_stencil_vertices[pc_stencil_vertex_count].x = p[0].x;
                    pc_stencil_vertices[pc_stencil_vertex_count].y = p[0].y;
                    pc_stencil_vertices[pc_stencil_vertex_count].z = p[0].z;
                    pc_stencil_vertex_count++;
                    pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
                    pc_stencil_vertices[pc_stencil_vertex_count].x = p[2].x;
                    pc_stencil_vertices[pc_stencil_vertex_count].y = p[2].y;
                    pc_stencil_vertices[pc_stencil_vertex_count].z = p[2].z;
                    pc_stencil_vertex_count++;
                    pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
                    pc_stencil_vertices[pc_stencil_vertex_count].x = p[3].x;
                    pc_stencil_vertices[pc_stencil_vertex_count].y = p[3].y;
                    pc_stencil_vertices[pc_stencil_vertex_count].z = p[3].z;
                    pc_stencil_vertex_count++;
                    pc_stencil_vertices[pc_stencil_vertex_count].diffuse = 0xffffffff;
                    pc_stencil_vertices[pc_stencil_vertex_count].x = p[1].x;
                    pc_stencil_vertices[pc_stencil_vertex_count].y = p[1].y;
                    pc_stencil_vertices[pc_stencil_vertex_count].z = p[1].z;
                    pc_stencil_vertex_count++;
                    count--;
                    vp += 1;
                } while (count > 0);
            }
            last = &p[1].v4;
            p[8].v4 = *last;
        }
        verts += *(int *)&norms->w;
        norms += 1;
    }
}

typedef struct nurndrblend_s {
    int unknown_00;
    int unknown_04;
    float weight[1];
} NURNDRBLEND;

/* Adds a blend shape's offset for the vertex at byte offset off, scaled by its weight, to the
 * vertex's sum (a blend shape with no data or no weight adds nothing). */
#define BLEND_ADD(sum, items, idx, t, weights, off)                                                                                        \
    if ((items)[t] != 0) {                                                                                                                 \
        w = (weights)->weight[(idx)[t]];                                                                                                   \
        if (w != 0.0f) {                                                                                                                   \
            v = *(NUVEC *)((char *)(items)[t] + (off));                                                                                    \
            (sum).x = v.x * w + (sum).x;                                                                                                   \
            (sum).y = v.y * w + (sum).y;                                                                                                   \
            (sum).z = v.z * w + (sum).z;                                                                                                   \
        }                                                                                                                                  \
    }

extern "C" void PCStencilBuild(unsigned int mask, unsigned int state) {
    NUVEC ext;
    int i;
    float y;
    float y2;
    float d2;
    float fade;
    int last;
    int active;
    int type;
    int j;
    unsigned int id;
    shadstoretype *e;
    float far_;

    id = 0xffffffff;
    active = 0;
    pc_stencil_stat = 0;
    e = pc_shadstore;
    for (i = pc_nshadstore; i > 0; i--) {
        if (e->shadowid != id) {
            id = e->shadowid;
        }
        e++;
    }
    last = -1;
    type = 1;
    for (i = 0; i < pc_nshadstore; i++) {
        if (pc_shadstore[i].shadowid != last) {
            last = pc_shadstore[i].shadowid;
            if ((pc_shadstore[i].shade & mask) != state) {
                goto inactive;
            }
            far_ = pc_shadstore[i].fadefar;
            y = 1e7f;
            y2 = -1e7f;
            fade = pc_shadstore[i].fade;

            d2 = (pc_shadstore[i].mtx._30 - global_camera.mtx._30) * (pc_shadstore[i].mtx._30 - global_camera.mtx._30) +
                 (pc_shadstore[i].mtx._31 - global_camera.mtx._31) * (pc_shadstore[i].mtx._31 - global_camera.mtx._31) +
                 (pc_shadstore[i].mtx._32 - global_camera.mtx._32) * (pc_shadstore[i].mtx._32 - global_camera.mtx._32);
            if (d2 >= far_ * far_) {
            inactive:
                active = 0;
                continue;
            }
            active = 1;
            if (pc_shadstore[i].ldir.x >= 65536.0f) {
                ext.x = 0.0f;
                ext.y = -1.0f;
                ext.z = 0.0f;
                PCStencilSetup(&ext);
                ext.y = -4.0f;
                if (type != 5 && pc_shadstore[i].ldir.z == 0.0f) {
                    type = 5;
                }
                y = pc_shadstore[i].ldir.y;
                y2 = pc_shadstore[i].ldir.z;
            } else {
                ext.x = pc_shadstore[i].ldir.x;
                ext.y = pc_shadstore[i].ldir.y;
                ext.z = pc_shadstore[i].ldir.z;
                if (type != 1) {
                    type = 1;
                }
                PCStencilSetup(&ext);
                ext.x = ext.x * 4.0f;
                ext.y = ext.y * 4.0f;
                ext.z = ext.z * 4.0f;
            }
            if (fade * fade < d2) {
                NuFsqrt(d2);
            }
        } else {
            if (!active) {
                continue;
            }
        }
        if (pc_shadstore[i].cylinders != NULL) {
            for (j = 0; j < pc_shadstore[i].ncylinders; j++) {
                PCStencilCylinder(pc_shadstore[i].cylinders + j, &pc_shadstore[i].mtx, &ext);
            }
        }
        if (pc_shadstore[i].ellipsoids != NULL) {
            for (j = 0; j < pc_shadstore[i].nellipsoids; j++) {
                PCStencilEllipsoid(pc_shadstore[i].ellipsoids + j, &pc_shadstore[i].mtx, &ext, y, y2);
            }
        }
        if (pc_shadstore[i].shadow_meshes != NULL) {
            for (j = 0; j < pc_shadstore[i].nshadow_meshes; j++) {
                PCStencilPols(&pc_shadstore[i].mtx, pc_shadstore[i].shadow_meshes->normals, pc_shadstore[i].shadow_meshes->verts, &ext);
            }
        }
    }
}

/* Draws an item with an effect that needs no extra passes: in a special mode if its
 * material's byte 0x9e is 0xff, one draw call a pass. */

void Unk_0057f250(void) {
}

extern "C" void PCRndrDrawItem(NURNDRITEM *item) {
    unsigned int passes;
    unsigned int i;
    int stencil;
    ID3DXEffect *effect;
    NUGEOMPRIM *prim;

    i = 0;
    if (item->unknown_20->vb[0] != 0) {
        d3dSetStreamSource(0, (void *)item->unknown_20->vb[0], item->unknown_20->prim->vtxcount * NuPCVertexSize(item->unknown_20->vtxtype),
                           NuPCVertexSize(item->unknown_20->vtxtype));
    } else {
        NuError("i don't have a vb");
    }
    if (item->unknown_20->ib != 0) {
        d3dSetIndices((void *)item->unknown_20->ib);
    }
    if ((item->type == 2 || item->type == 3) && item->unknown_34->unknown_1a8 == 0) {
        stencil = 1;
    } else if (item->type == 0 && item->unknown_20 != NULL && item->unknown_20->mtl->attrib.fill) {
        stencil = 1;
    } else {
        stencil = 0;
    }
    if (PCEffectBegin(item, NULL, NULL) != 2) {
        if (stencil) {
            d3dSetRenderState(0x34, 1);
            d3dSetRenderState(0x37, 3);
            d3dSetRenderState(0x38, 8);
            d3dSetRenderState(0x36, 1);
            d3dSetRenderState(0x39, 0);
        }
        effect = pc_effects[item->effect].effect;
        prim = item->unknown_20->prim;
        effect->Begin(&passes, 1);
        for (i = 0; i < passes; i++) {
            effect->BeginPass(i);
            if (prim->type == 3 && prim->unknown_08 == 0) {
                d3dDrawPrimitive(5, 0, item->unknown_20->nverts - 2);
            } else if (prim->type == 2 && prim->unknown_08 == 0) {
                d3dDrawPrimitive(4, 0, item->unknown_20->nverts / 3);
            } else if (prim->primtype == 4 || prim->primtype == 5) {
                d3dDrawIndexedPrimitive(prim->primtype, 0, prim->minindex, prim->numverts, prim->startindex, prim->primcount);
            } else {
                NuError("unknwon vertex type");
            }
            effect->EndPass();
        }
        effect->End();
        PCEffectEnd(item, NULL, effect);
        if (stencil) {
            d3dSetRenderState(0x34, 0);
        }
    }
}

extern "C" void PCRndrDrawItemSimple(NURNDRITEM *item) {
    unsigned int passes;
    unsigned int i;
    ID3DXEffect *effect;
    NUGEOMPRIM *prim;

    if (PCEffectBegin(item, NULL, NULL) != 2) {
        if (*((unsigned char *)item->unknown_20->mtl + 0x9e) == 0xff) {
            d3dSetRenderState(0x80, 3);
        }
        if (item->unknown_20->vb[0] != 0) {
            d3dSetStreamSource(0, (void *)item->unknown_20->vb[0],
                               item->unknown_20->prim->vtxcount * NuPCVertexSize(GEOM_VTXTYPE(item->unknown_20)),
                               NuPCVertexSize(GEOM_VTXTYPE(item->unknown_20)));
        }
        effect = pc_effects[item->effect].effect;
        prim = item->unknown_20->prim;
        effect->Begin(&passes, 1);
        for (i = 0; i < passes; i++) {
            effect->BeginPass(i);
            if (prim->primtype < 4) {
                NuError("unknwon vertex type");
            }
            d3dDrawPrimitive(prim->primtype, 0, prim->primcount);
            effect->EndPass();
        }
        effect->End();
        PCEffectEnd(item, NULL, NULL);
        if (*((unsigned char *)item->unknown_20->mtl + 0x9e) == 0xff) {
            d3dSetRenderState(0x80, 0);
        }
    }
}

/* One vertex of a face-on sprite (0x18 bytes; vertex type 0x51: position, colour, uv). */
typedef struct pcfaceonvert_s {
    NUVEC pos;
    unsigned int colour;
    float u;
    float v;
} PCFACEONVERT;

/* The sprites' vertices: six for each sprite of a geometry, drawn together. */
PCFACEONVERT pc_faceon_verts[6000];

/* Sets the effect's diffuse texture from a material's texture id (0: the white texture;
 * bit 15: one of the material's animated textures). */
#define SET_DIFFUSE_TEXTURE(fx, mtl)                                                                                                       \
    if ((mtl)->tid != 0) {                                                                                                                 \
        if ((mtl)->tid & (short)0x8000) {                                                                                                  \
            (fx)->SetTexture("textureDiffuse", (mtl)->anim_textures[(mtl)->tid & 0x7fff]);                                                 \
        } else {                                                                                                                           \
            (fx)->SetTexture("textureDiffuse", NuTexGetD3DTexture((mtl)->tid));                                                            \
        }                                                                                                                                  \
    } else {                                                                                                                               \
        (fx)->SetTexture("textureDiffuse", pc_white_texture);                                                                              \
    }

/* Appends a vertex of the sprite being built (its position, colour and uv). */
#define ADD_VERT(pos_, u_, v_)                                                                                                             \
    pc_faceon_verts[nverts].pos = (pos_);                                                                                                  \
    pc_faceon_verts[nverts].colour = sprite->colour;                                                                                       \
    pc_faceon_verts[nverts].u = (u_);                                                                                                      \
    pc_faceon_verts[nverts].v = (v_);                                                                                                      \
    nverts++;

/* Draws a list of face-on sprite geometries: each sprite is a quad of two triangles facing
 * the camera, sized by the geometry's mean scale. */
extern "C" void PCRndrDrawItemFaceOn(NURNDRITEM *item) {
    NUFACEONGEOM *fgeom;
    ID3DXEffect *effect;
    NUMTL *mtl = NULL;
    NUMTX face;
    NUVEC pos;
    NUVEC rot;
    unsigned int passes;
    DWORD state;
    DWORD state_z;
    float magsqr;
    float magsqr2;
    float scale;
    int nverts;
    int n;
    NUFACEON *sprite;
    NUVEC t;
    float p0x;
    float p0y;
    float p0z;
    float p1x;
    float p1y;
    float p1z;
    float rx;
    float ry;
    float rz;
    float ux;
    float uy;
    float uz;
    float width;
    float height;

    nverts = 0;
    fgeom = (NUFACEONGEOM *)item->unknown_24;
    mtl = fgeom->mtl;
    magsqr = NuVecMagSqr((NUVEC *)((char *)item->unknown_1c + 0x10));
    magsqr2 = NuVecMagSqr((NUVEC *)item->unknown_1c);
    NUMTX mtx = *(NUMTX *)item->unknown_1c;
    mtx._30 = 0.0f;
    mtx._31 = 0.0f;
    mtx._32 = 0.0f;
    scale = (magsqr2 + magsqr) * 0.5f;
    scale = sqrtf(scale) * 0.5f;
    unsigned int pass;
    if (pc_effects[item->effect].effect != NULL) {
        PCSetVertexDeclaration(0x14);
        effect = pc_effects[item->effect].effect;
        pc_effects[item->effect].Begin(item, NULL);
        effect->Begin(&passes, 1);
        if (item->effect != 22 && mtl != NULL) {
            SET_DIFFUSE_TEXTURE(effect, mtl);
        }
        for (pass = 0; pass < passes; pass++) {
            effect->BeginPass(pass);
            if (fgeom != NULL) {
                do {
                    if (fgeom->mtl != mtl) {
                        NuTexSetMtl(fgeom->mtl);
                        NuMtlSetRenderStates(fgeom->mtl);
                        if (22 != item->effect) {
                            SET_DIFFUSE_TEXTURE(effect, ((NUFACEONGEOM *)item->unknown_24)->mtl);
                        }
                        effect->CommitChanges();
                        mtl = fgeom->mtl;
                    }
                    sprite = fgeom->faceons;
                    n = fgeom->nfaceons;
                    while (n > 0) {
                        width = scale * sprite->width;
                        height = scale * sprite->height;
                        NuVecMtxRotate(&rot, &sprite->pos, &mtx);
                        pos.x = rot.x + ((NUMTX *)item->unknown_1c)->_30;
                        pos.y = rot.y + ((NUMTX *)item->unknown_1c)->_31;
                        pos.z = rot.z + ((NUMTX *)item->unknown_1c)->_32;
                        NuMtxCalcCheapFaceOn(&face, &pos);
                        rx = face._00 * width;
                        ux = face._10 * height;
                        ry = face._01 * width;
                        uy = face._11 * height;
                        rz = face._02 * width;
                        uz = face._12 * height;
                        // The corners are built about the sprite's world position, face's translation row
                        t.x = p0x = face._30 - rx + ux;
                        t.y = p0y = face._31 - ry + uy;
                        t.z = p0z = face._32 - rz + uz;
                        ADD_VERT(t, 1.0f, 0.0f);
                        t.x = p1x = rx - ux + face._30;
                        t.y = p1y = ry - uy + face._31;
                        t.z = p1z = rz - uz + face._32;
                        ADD_VERT(t, 0.0f, 1.0f);
                        t.x = face._30 + ux + rx;
                        t.y = face._31 + uy + ry;
                        t.z = face._32 + uz + rz;
                        ADD_VERT(t, 0.0f, 0.0f);
                        t.x = p0x;
                        t.y = p0y;
                        t.z = p0z;
                        ADD_VERT(t, 1.0f, 0.0f);
                        t.x = face._30;
                        t.y = face._31;
                        t.z = face._32;
                        t.x -= ux + rx;
                        t.y -= uy + ry;
                        t.z -= uz + rz;
                        ADD_VERT(t, 1.0f, 1.0f);
                        t.x = p1x;
                        t.y = p1y;
                        t.z = p1z;
                        ADD_VERT(t, 0.0f, 1.0f);
                        sprite++;
                        n--;
                    }
                    NuMtlSetAlphaTest(mtl);
                    if (mtl->attrib.alpha == 10) {
                        if (1 == mtl->attrib.atst) {
                            d3dSetRenderState(15, 1);
                            d3dSetRenderState(25, 7);
                            d3dSetRenderState(24, 0x80);
                        }
                        d3dGetRenderState(14, &state);
                        d3dSetRenderState(14, 1);
                        d3dDrawPrimitiveUP(4, nverts / 3, pc_faceon_verts, NuPCVertexSize(0x51));
                        d3dSetRenderState(14, state);
                    } else {
                        d3dDrawPrimitiveUP(4, nverts / 3, pc_faceon_verts, NuPCVertexSize(0x51));
                        if (mtl->attrib.alpha != 0 && mtl->attrib.atst != 1) {
                            d3dGetRenderState(168, &state);
                            d3dGetRenderState(14, &state_z);
                            NuMtlSetAlphaFail(mtl);
                            d3dDrawPrimitiveUP(4, nverts / 3, pc_faceon_verts, NuPCVertexSize(0x51));
                            d3dSetRenderState(168, state);
                            d3dSetRenderState(14, state_z);
                        }
                    }
                    nverts = 0;
                    fgeom = fgeom->next;
                } while (NULL != fgeom);
            }
            effect->EndPass();
        }
        effect->End();
        PCEffectEnd(item, NULL, NULL);
    }
}

extern "C" void PCRndrDrawItemInstanced(NURNDRITEM *item) {
    float *alphas;
    unsigned int passes;
    int n;
    unsigned int i;
    PCEFFECT *fx;
    ID3DXEffect *effect;
    NUGEOMPRIM *prim;

    prim = item->unknown_20->prim;
    D3DXVECTOR4 v(0.0f, 0.0f, 0.0f, 1.0f);
    alphas = (float *)item->unknown_28;
    if (PCEffectBegin(item, NULL, NULL) != 2) {
        if (item->unknown_20->vb[0] != 0) {
            d3dSetStreamSource(0, (void *)item->unknown_20->vb[0],
                               item->unknown_20->prim->vtxcount * NuPCVertexSize(item->unknown_20->vtxtype),
                               NuPCVertexSize(item->unknown_20->vtxtype));
        } else {
            NuError("i don't have a vb");
        }
        if (item->unknown_20->ib != 0) {
            d3dSetIndices((void *)item->unknown_20->ib);
        } else {
            NuError("i don't have an ib");
        }
        if (item->unknown_20->nverts != 0) {
            effect = pc_effects[item->effect].effect;
            effect->Begin(&passes, 1);
            for (n = 0; n < item->unknown_30; n++) {
                fx = &pc_effects[item->effect];
                fx->effect->SetMatrix(fx->params[PCFX_MTXWORLD].handle, (D3DMATRIX *)&((NUMTX *)item->unknown_1c)[n]);
                if (alphas != NULL) {
                    v.w = alphas[n];
                }
                fx = &pc_effects[item->effect];
                fx->effect->SetVector(fx->params[PCFX_ALPHAANIMUV].handle, (float *)&v);
                for (i = 0; i < passes; i++) {
                    effect->BeginPass(i);
                    d3dDrawIndexedPrimitive(prim->primtype, 0, prim->minindex, prim->numverts, prim->startindex, prim->primcount);
                    effect->EndPass();
                }
            }
            effect->End();
            PCEffectEnd(item, NULL, NULL);
        }
    }
}

typedef struct nurndrmorph_s {
    int n;
    float blend[10]; /* 0x04 */
    int vb_a;        /* 0x2c the index of the first pose's buffer in the geometry's vbset */
    int vb_b;        /* 0x30 the second pose's */
    float unknown_34[18];
    float colour[10][4]; /* 0x7c */
    NUMTX *mtx[10];      /* 0x11c */
} NURNDRMORPH;

#define MORPH(item) ((NURNDRMORPH *)(item)->unknown_28)

/* Draws a morphing item: streams 0 to 3 from the geometry's vertex buffer set (the two
 * poses as streams 1 and 2), the blend factors, colours and matrices as the effect's
 * parameters, and one draw of the geometry for each pass. */
extern "C" void PCRndrDrawItemMorph(NURNDRITEM *item) {
    NUMTX mtx[10];
    unsigned int passes;
    unsigned int i;
    int n;
    int m;
    PCEFFECT *fx;
    ID3DXEffect *effect;
    NUGEOMPRIM *prim;
    NUGEOM *g;
    float *blend;
    float *colour;

    n = MORPH(item)->n;
    if (item->unknown_20->vbset->vb_24 != 0) {
        d3dSetStreamSource(0, (void *)item->unknown_20->vbset->vb_24,
                           item->unknown_20->prim->vtxcount * NuPCVertexSize(GEOM_VTXTYPE(item->unknown_20)),
                           NuPCVertexSize(GEOM_VTXTYPE(item->unknown_20)));
    } else {
        NuError("i don't have a vb");
    }
    g = item->unknown_20;
    d3dSetStreamSource(1, (void *)g->vbset->vb[MORPH(item)->vb_a], NuPCVertexSize(1) * g->prim->vtxcount, NuPCVertexSize(1));
    g = item->unknown_20;
    d3dSetStreamSource(2, (void *)g->vbset->vb[MORPH(item)->vb_b], NuPCVertexSize(1) * g->prim->vtxcount, NuPCVertexSize(1));
    g = item->unknown_20;
    d3dSetStreamSource(3, (void *)g->vbset->vb_28, NuPCVertexSize(0x1000) * g->prim->vtxcount, NuPCVertexSize(0x1000));
    if (item->unknown_20->ib != 0) {
        d3dSetIndices((void *)item->unknown_20->ib);
    } else {
        NuError("i don't have an ib");
    }
    if (PCEffectBegin(item, NULL, NULL) != 2) {
        effect = pc_effects[item->effect].effect;
        prim = item->unknown_20->prim;
        blend = MORPH(item)->blend;
        fx = &pc_effects[item->effect];
        if (fx->effect->SetFloatArray(fx->params[PCFX_MORPHBLENDFACTOR].handle, blend, n) != 0) {
            fx->effect->SetFloatArray(fx->params[PCFX_MORPHBLENDFACTOR].handle, blend, n);
        }
        fx = &pc_effects[item->effect];
        colour = (float *)MORPH(item)->colour;
        if (fx->effect->SetVectorArray(fx->params[PCFX_MORPHCOLOR].handle, colour, n) != 0) {
            fx->effect->SetVectorArray(fx->params[PCFX_MORPHCOLOR].handle, colour, n);
        }
        for (m = 0; m < n; m++) {
            mtx[m] = *MORPH(item)->mtx[m];
        }
        fx = &pc_effects[item->effect];
        if (fx->effect->SetMatrixArray(fx->params[PCFX_MORPHINSTANCEWORLDMTX].handle, (D3DMATRIX *)mtx, n) != 0) {
            fx->effect->SetMatrixArray(fx->params[PCFX_MORPHINSTANCEWORLDMTX].handle, (D3DMATRIX *)mtx, n);
        }
        effect->Begin(&passes, 1);
        for (i = 0; i < passes; i++) {
            effect->BeginPass(i);
            if (prim->type == 3 && prim->unknown_08 == 0) {
                d3dDrawPrimitive(5, 0, item->unknown_20->nverts - 2);
            } else if (prim->type == 2 && prim->unknown_08 == 0) {
                d3dDrawPrimitive(4, 0, item->unknown_20->nverts / 3);
            } else if (prim->primtype == 4 || prim->primtype == 5) {
                d3dDrawIndexedPrimitive(prim->primtype, 0, prim->minindex, prim->numverts, prim->startindex,
                                        NUGEOMVBSET_COUNT(item->unknown_20->vbset, n) - 2);
            } else {
                NuError("unknwon vertex type");
            }
            effect->EndPass();
        }
        effect->End();
        PCEffectEnd(item, NULL, effect);
    }
}

/* Makes the screen-sized quad (the back buffer's size, in the screen's pre-transformed
 * coordinates, black with alpha 0x4b). */

extern "C" void Unk_00580200(int unused) {
}

void Unk_00580210(void) {
}

extern "C" void PCStencilQuadCreate(void) {
    PCQUADVTX *v;

    if (pc_stencil_quad_vb != NULL) {
        pc_stencil_quad_vb->Release();
        pc_stencil_quad_vb = NULL;
    }
    d3dCreateVertexBuffer(0x70, 0, 0, 1, (void **)&pc_stencil_quad_vb);
    if (pc_stencil_quad_vb->Lock(0, 0, (void **)&v, 0) >= 0) {
        v[0].x = 0.0f;
        v[0].y = 0.0f;
        v[0].z = 0.5f;
        v[1].x = (float)pc_display.pp.BackBufferWidth;
        v[1].y = 0.0f;
        v[1].z = 0.5f;
        v[2].x = (float)pc_display.pp.BackBufferWidth;
        v[2].y = (float)pc_display.pp.BackBufferHeight;
        v[2].z = 0.5f;
        v[3].x = 0.0f;
        v[3].y = (float)pc_display.pp.BackBufferHeight;
        v[3].z = 0.5f;
        v[3].diffuse = 0x3c000000;
        v[2].diffuse = 0x3c000000;
        v[1].diffuse = 0x3c000000;
        v[0].diffuse = 0x3c000000;
        v[3].rhw = 1.0f;
        v[2].rhw = 1.0f;
        v[1].rhw = 1.0f;
        v[0].rhw = 1.0f;
        pc_stencil_quad_vb->Unlock();
    }
}

/* Builds and draws the stencil shadows at the end of the scene, if the device does them and
 * any casters were queued (flags 0x80 = state 0), then empties the queue. */
extern "C" void NuRndrStencilShadows(void) {
    if (pc_hw_feature_8 != 0 && pc_nshadstore != 0) {
        d3dSetVertexShader(NULL);
        d3dSetPixelShader(NULL);
        d3dSetRenderState(0xf, 0);
        d3dSetRenderState(0x17, 4);
        d3dSetTexture(0, NULL);
        PCSetWorldIdentity();
        PCStencilBuild(0x80, 0);
        PCStencilVolumePasses();
        PCStencilDrawQuad();
        d3dSetRenderState(7, 1);
        d3dSetRenderState(0x34, 0);
        d3dSetRenderState(0xe, 1);
        d3dSetRenderState(0x1b, 0);
        d3dSetRenderState(0x16, 3);
        pc_stencil_vertex_count = 0;
        pc_nshadstore = 0;
        return;
    }
    pc_nshadstore = 0;
}

extern "C" void NuDlistReleaseVertexBuffer(void) {
    d3dRelease((IUnknown **)&pc_stencil_vb);
}

extern "C" void NuDlistCreateVertexBuffer(void) {
    d3dRelease((IUnknown **)&pc_stencil_vb);
    d3dCreateVertexBuffer(0x40000, 0x208, 0, 0, (void **)&pc_stencil_vb);
    PCStencilQuadCreate();
}

extern "C" void PCStencilBuffersCreate(void) {
    u16 *indices;
    int base;
    int n;

    if (pc_stencil_vb != NULL) {
        pc_stencil_vb->Release();
        pc_stencil_vb = NULL;
    }
    if (pc_stencil_ib != NULL) {
        ((IDirect3DVertexBuffer9 *)pc_stencil_ib)->Release();
        pc_stencil_ib = NULL;
    }
    d3dRelease((IUnknown **)&pc_stencil_vb);
    d3dCreateVertexBuffer(0x40000, 0x208, 0, 0, (void **)&pc_stencil_vb);
    PCStencilQuadCreate();
    d3dCreateIndexBuffer(0xc000, 0, 0x65, 1, &pc_stencil_ib, NULL);
    if (((IDirect3DVertexBuffer9 *)pc_stencil_ib)->Lock(0, 0, (void **)&indices, 0) >= 0) {
        base = 0;
        for (n = 0x1000; n > 0; n--) {
            *indices++ = base;
            *indices++ = base + 1;
            *indices++ = base + 2;
            *indices++ = base;
            *indices++ = base + 2;
            *indices++ = base + 3;
            base += 4;
        }
        ((IDirect3DVertexBuffer9 *)pc_stencil_ib)->Unlock();
    }
}

extern "C" {
    NUMTX nurndr_envrot = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};

    NUMTX nurndr_envrot_t;

    float nurndr_envrot_turns;

    float nurndr_envrot_last;

    unsigned int nurndr_envrot_flags;

    extern NUMTX g_unk0388af00;
}

/* Copies collected vertices, from start on, into the vertex buffer. */
static void FUN_00580220(int start, int nverts) {
    int size;
    void *data;

    data = NULL;
    if (pc_stencil_vb != NULL && nverts != 0) {
        size = nverts * sizeof(PCSTENCILVTX);
        d3dVBLock(0, size, &data, 0x2000, pc_stencil_vb);
        if (data != NULL) {
            memcpy(data, &pc_stencil_vertices[start], size);
            d3dVBUnlock(pc_stencil_vb);
        }
    }
}

/* Draws the collected quads, a chunk of up to 0x1000 at a time (uploading each into the
 * vertex buffer unless it was uploaded already). */
extern "C" void PCStencilDrawVolumes(void) {
    int quads;
    int chunk;
    int start;
    int multi;

    quads = pc_stencil_vertex_count / 4;
    multi = quads > 0x1000;
    start = 0;
    while (quads > 0) {
        chunk = quads;
        if (chunk >= 0x1000) {
            chunk = 0x1000;
        }
        if (multi != 0 || pc_stencil_uploaded == 0) {
            FUN_00580220(start * 4, chunk * 4);
            if (multi == 0) {
                pc_stencil_uploaded = 1;
            }
        }
        if (pc_stencil_vb != NULL && pc_stencil_ib != NULL) {
            d3dSetStreamSource(0, pc_stencil_vb, 0, 0x10);
            d3dSetIndices(pc_stencil_ib);
            d3dDrawIndexedPrimitive(4, 0, 0, chunk * 6, 0, chunk * 6 / 3);
        }
        quads -= chunk;
        start += chunk;
    }
}

/* Draws the screen quad with the stencil test, to darken the shadowed parts. */
extern "C" void PCStencilDrawQuad(void) {
    d3dSetVertexShader(NULL);
    d3dSetPixelShader(NULL);
    d3dSetRenderState(0x1b, 1);
    d3dSetRenderState(0xe, 0);
    d3dSetRenderState(0x89, 0);
    d3dSetRenderState(0x1d, 0);
    d3dSetTexture(0, NULL);
    d3dSetTextureStageState(0, 1, 2);
    d3dSetTextureStageState(0, 2, 0);
    d3dSetTextureStageState(0, 4, 2);
    d3dSetTextureStageState(0, 5, 0);
    d3dSetTextureStageState(1, 1, 1);
    d3dSetTextureStageState(1, 4, 1);
    d3dSetRenderState(0x38, pc_stencil_func);
    d3dSetRenderState(0x37, pc_stencil_pass);
    d3dSetRenderState(0x39, pc_stencil_ref);
    d3dSetRenderState(7, 0);
    d3dSetRenderState(0x16, 1);
    d3dSetRenderState(0xab, 1);
    d3dSetRenderState(0x13, 5);
    d3dSetRenderState(0x14, 6);
    PCSetVertexDeclaration(0x13);
    d3dSetStreamSource(0, pc_stencil_quad_vb, 0, 0x1c);
    d3dDrawPrimitive(6, 0, 2);
}

/* Draws the volumes into the stencil buffer in two passes: one counting up where a front
 * face is behind the scene's depth, one counting down for the back faces. */
extern "C" void PCStencilVolumePasses(void) {
    PCSetVertexDeclaration(0x15);
    d3dSetRenderState(0xe, 0);
    d3dSetRenderState(0x1b, 1);
    d3dSetRenderState(0x13, 1);
    d3dSetRenderState(0x14, 2);
    d3dSetRenderState(7, 1);
    d3dSetRenderState(0x36, 1);
    d3dSetRenderState(0x34, 1);
    d3dSetRenderState(0x38, 8);
    d3dSetRenderState(0x37, 4);
    d3dSetRenderState(0x39, 1);
    d3dSetRenderState(0x16, 3);
    pc_stencil_uploaded = 0;
    PCStencilDrawVolumes();
    d3dSetRenderState(0x16, 2);
    d3dSetRenderState(0x37, 5);
    PCStencilDrawVolumes();
}

extern "C" void FUN_005808e0(void) {
    PCStencilQuadCreate();
    PCStencilBuffersCreate();
}

/* The bloom's render targets, each half the size of the last. */
extern "C" int pc_bloom_rt[5] = {-1, -1, -1, -1, -1};

/* The blur's taps, down and across: a weight and an offset in pixels. */
extern "C" float pc_bloom_offsets_v[4][3] = {
    {1.0f / 6.0f, 0.0f, -1.5f}, {1.0f / 3.0f, 0.0f, -0.5f}, {1.0f / 3.0f, 0.0f, 0.5f}, {1.0f / 6.0f, 0.0f, 1.5f}};

extern "C" float pc_bloom_offsets_h[4][3] = {
    {1.0f / 6.0f, -1.5f, 0.0f}, {1.0f / 3.0f, -0.5f, 0.0f}, {1.0f / 3.0f, 0.5f, 0.0f}, {1.0f / 6.0f, 1.5f, 0.0f}};

extern "C" float pc_bloom_scale[2] = {1.0f, 1.0f}; /* down and across */

extern "C" void *pc_bloom_vertex_declaration;
void *pc_bloom_vertex_declaration;

/* A vertex of the bloom's screen quad, with a texture coordinate for each tap of the blur. */
typedef struct pcbloomvert_s {
    float x;
    float y;
    float z;
    unsigned int colour;
    float uv[4][2];
} PCBLOOMVERT;

/* Makes the bloom's render targets (the first 512 pixels square) and its quad's vertex declaration. */
void FUN_005808f0(VARIPTR *buff, VARIPTR buffend) {
    NUTEX tex;
    int i;

    for (i = 0; i < 5; i++) {
        tex.type = NUTEX_RTT24;
        tex.width = (int)(512.0f / (float)(1 << i));
        tex.height = tex.width;
        tex.mmcnt = 1;
        pc_bloom_rt[i] = NuTexCreate(&tex);
    }
    D3DVERTEXELEMENT9 decl[] = {
        {0, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0},
        {0, 12, D3DDECLTYPE_D3DCOLOR, 0, D3DDECLUSAGE_COLOR, 0},
        {0, 16, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0},
        {0, 24, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 1},
        {0, 32, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 2},
        {0, 40, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 3},
        D3DDECL_END(),
    };
    d3dCreateVertexDeclaration(decl, &pc_bloom_vertex_declaration);
}

extern "C" void FUN_00580a40(void) {
}

/* Draws the bloom: the frame is copied to the first target and each following one is the
 * last blurred at half the size. threshold is the high-pass threshold of the first. */
extern "C" void PCRndrBloom(float threshold) {
    unsigned int passes = 1;
    IDirect3DSurface9 *source = NULL;
    ID3DXEffect *effect;
    PCBLOOMVERT verts[4];
    float gaussian0[4];
    float gaussian1[4];
    float hipass[4];
    float weights[4];
    float gaussian0b[4];
    float gaussian1b[4];
    float hipassb[4];
    float ox;
    float oy;
    float fx;
    float fy;
    float f;
    double u;
    double v;
    unsigned int pass;
    int corner;
    int n;
    int i;
    int k;

    effect = pc_effects[91].effect;
    d3dSetVertexDeclaration(pc_bloom_vertex_declaration);
    effect->SetTechnique("TECHNIQUE_CHEAP_BLOOM");
    gaussian0b[0] = gaussian0b[1] = gaussian0b[2] = gaussian0b[3] = 1.0f / 6.0f;
    gaussian1b[0] = gaussian1b[1] = gaussian1b[2] = gaussian1b[3] = 1.0f / 3.0f;
    hipassb[0] = hipassb[1] = hipassb[2] = 0.0f;
    hipassb[3] = 1.0f;
    pc_effects[91].SetVector(PCFX_GAUSSIAN0, gaussian0b);
    pc_effects[91].SetVector(PCFX_GAUSSIAN1, gaussian1b);
    pc_effects[91].SetVector(PCFX_HIPASS, hipassb);
    d3dSetRenderState(0x89, 0);
    d3dSetRenderState(8, 3);
    d3dSetRenderState(15, 0);
    d3dSetRenderState(7, 0);
    d3dSetRenderState(0x34, 0);
    d3dSetRenderState(0x1c, 0);
    d3dSetRenderState(0x1b, 0);
    d3dSetRenderState(0x16, 1);
    d3dSetRenderState(14, 0);
    NudxTx_GetTextureSurface(NuTexGetD3DTexture(pc_bloom_rt[0]), 0, (void **)&source);
    d3dStretchRect(pc_display.GetBackBuffer(), NULL, source, NULL, 2);
    weights[0] = 1.0f;
    weights[1] = 1.2f;
    weights[2] = 1.3f;
    weights[3] = 1.4f;
    for (i = 0; i < 4; i++) {
        effect->SetTexture("textureDiffuse", NuTexGetD3DTexture(pc_bloom_rt[i]));
        if (i == 0) {
            hipass[0] = hipass[1] = hipass[2] = threshold;
            hipass[3] = 0.0f;
        }
        if (i == 1) {
            if (threshold > 0.0f && threshold < 1.0f) {
                f = 1.0f / (1.0f - threshold);
            }
            hipass[0] = hipass[1] = hipass[2] = 0.0f;
        } else {
            f = 1.0f;
        }
        gaussian0[0] = gaussian0[1] = gaussian0[2] = gaussian0[3] = (1.0f / 6.0f) * (f * weights[i]);
        gaussian1[0] = gaussian1[1] = gaussian1[2] = gaussian1[3] = (f * weights[i]) * (1.0f / 3.0f);
        pc_effects[91].SetVector(PCFX_GAUSSIAN0, gaussian0);
        pc_effects[91].SetVector(PCFX_GAUSSIAN1, gaussian1);
        pc_effects[91].SetVector(PCFX_HIPASS, hipass);
        verts[0].x = -1.0f;
        verts[0].y = 1.0f;
        verts[0].z = 1.0f;
        verts[1].x = 1.0f;
        verts[1].y = 1.0f;
        verts[1].z = 1.0f;
        verts[2].x = -1.0f;
        verts[2].y = -1.0f;
        verts[2].z = 1.0f;
        verts[3].x = 1.0f;
        verts[3].y = -1.0f;
        verts[3].z = 1.0f;
        if (i == 0) {
            n = 1;
        } else {
            n = 2 << (i - 1);
        }
        fx = 1.0f / (512.0f / (float)n);
        if (i == 0) {
            n = 1;
        } else {
            n = 2 << (i - 1);
        }
        fx *= pc_bloom_scale[1];
        fx += fx;
        fy = (1.0f / (512.0f / (float)n)) * pc_bloom_scale[0];
        fy += fy;
        for (k = 0, corner = 0; k < 4; k++, corner++) {
            if (i < 4) {
                if (i % 2 == 0) {
                    ox = fx * pc_bloom_offsets_h[k][1];
                    oy = fy * pc_bloom_offsets_h[k][2];
                } else {
                    ox = fx * pc_bloom_offsets_v[k][1];
                    oy = fy * pc_bloom_offsets_v[k][2];
                }
            }
            u = ox;
            verts[0].uv[k][0] = u;
            v = oy;
            verts[0].uv[k][1] = v;
            verts[1].uv[k][0] = ox + 1.0f;
            verts[1].uv[k][1] = v;
            verts[2].uv[k][0] = u;
            verts[2].uv[k][1] = oy + 1.0f;
            verts[3].uv[k][0] = ox + 1.0f;
            verts[3].uv[k][1] = oy + 1.0f;
            verts[corner].colour = 0xff000000;
        }
        NuRndrBeginScene(pc_bloom_rt[i + 1]);
        d3dClear(0, NULL, 1, 0xff000000, 1.0f, 0);
        if (effect->Begin(&passes, 1) == 0) {
            pass = 0;
            while (pass < passes) {
                effect->BeginPass(pass);
                d3dDrawPrimitiveUP(5, 2, verts, 0x30);
                effect->EndPass();
                pass++;
            }
            effect->End();
        }
        NuRndrEndScene();
    }
    source->Release();
    d3dSetRenderTarget(0, PCGetBackBuffer());
}
