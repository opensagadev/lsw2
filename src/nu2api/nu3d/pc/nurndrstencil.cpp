// from matohero src/nu2api/nu3d/pc/nurndrstencil.cpp and src/nu2api/nu3d/pc/nurndritem.cpp
#include "common.h"
#include <math.h>
#include <string.h>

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

#define PC_CYL_QUAD(v0, v1)                                                                                                                \
    do {                                                                                                                                   \
        float e0;                                                                                                                          \
        float e1;                                                                                                                          \
        float e2;                                                                                                                          \
        int w = vc;                                                                                                                        \
        vc += 4;                                                                                                                           \
        vq[2].x = ext->x * 5.0f + (v0).x;                                                                                                  \
        e0 = ext->x * 5.0f;                                                                                                                \
        vq[2].y = ext->y * 5.0f + (v0).y;                                                                                                  \
        e1 = ext->y * 5.0f;                                                                                                                \
        pc_stencil_vertex_count = vc;                                                                                                      \
        vq[2].z = ext->z * 5.0f + (v0).z;                                                                                                  \
        e2 = ext->z * 5.0f;                                                                                                                \
        vq[3].x = e0 + (v1).x;                                                                                                             \
        vq[3].y = e1 + (v1).y;                                                                                                             \
        vq[3].z = e2 + (v1).z;                                                                                                             \
        pc_stencil_vertices[w].x = (v0).x;                                                                                                 \
        pc_stencil_vertices[w].y = (v0).y;                                                                                                 \
        pc_stencil_vertices[w].z = (v0).z;                                                                                                 \
        pc_stencil_vertices[w + 1].x = vq[2].x;                                                                                            \
        pc_stencil_vertices[w + 1].y = vq[2].y;                                                                                            \
        pc_stencil_vertices[w + 1].z = vq[2].z;                                                                                            \
        pc_stencil_vertices[w + 2].x = vq[3].x;                                                                                            \
        pc_stencil_vertices[w + 2].y = vq[3].y;                                                                                            \
        pc_stencil_vertices[w + 2].z = vq[3].z;                                                                                            \
        pc_stencil_vertices[w + 3].x = (v1).x;                                                                                             \
        pc_stencil_vertices[w + 3].y = (v1).y;                                                                                             \
        pc_stencil_vertices[w + 3].z = (v1).z;                                                                                             \
        pc_stencil_vertices[w].diffuse = 0xffffffff;                                                                                       \
        pc_stencil_vertices[w + 1].diffuse = 0xffffffff;                                                                                   \
        pc_stencil_vertices[w + 2].diffuse = 0xffffffff;                                                                                   \
        pc_stencil_vertices[w + 3].diffuse = 0xffffffff;                                                                                   \
    } while (0)

int pc_stencil_stat;

int pc_stencil_starts[250];

extern "C" void PCStencilCylinder(NUCYLINDER *cylinder, NUMTX *mtx, NUVEC *ext) {
    int buf[0x80];
    NUVEC4 *vq = (NUVEC4 *)buf;
    NUVEC4 c;
    NUVEC a;
    NUVEC b;
    NUVEC d;
    NUVEC n;
    NUVEC o;
    float m;
    float la;
    float k;
    float s;
    float t0;
    float t1;
    float ux;
    float uy;
    float uz;
    int i;
    int vc;

    if (*(unsigned char *)&cylinder->centre.x & 1) {
        vq[4].x = cylinder->centre.x;
        vq[4].y = cylinder->centre.y;
        vq[4].z = cylinder->centre.z;
        vq[4].w = 1.0f;

        NuVec4MtxTransformH(&c, &vq[4], mtx);
        vq[0].x = cylinder->y_axis.x + cylinder->centre.x;
        vq[0].y = cylinder->y_axis.y + cylinder->centre.y;
        vq[0].w = 1.0f;
        vq[0].z = cylinder->y_axis.z + cylinder->centre.z;
        NuVec4MtxTransformH(&vq[0], &vq[0], mtx);
        a.x = vq[0].x - c.x;
        vq[1].w = 1.0f;
        a.y = vq[0].y - c.y;
        a.z = vq[0].z - c.z;
        vq[1].x = cylinder->x_axis.x + cylinder->centre.x;
        vq[1].y = cylinder->x_axis.y + cylinder->centre.y;
        vq[1].z = cylinder->x_axis.z + cylinder->centre.z;
        NuVec4MtxTransformH(&vq[1], &vq[1], mtx);
        b.x = vq[1].x - c.x;
        vq[2].w = 1.0f;
        b.y = vq[1].y - c.y;
        b.z = vq[1].z - c.z;
        vq[2].x = cylinder->z_axis.x + cylinder->centre.x;
        vq[2].y = cylinder->z_axis.y + cylinder->centre.y;
        vq[2].z = cylinder->z_axis.z + cylinder->centre.z;
        NuVec4MtxTransformH(&vq[2], &vq[2], mtx);
        d.x = vq[2].x - c.x;
        d.y = vq[2].y - c.y;
        d.z = vq[2].z - c.z;
        ux = a.x;
        uy = a.y;
        uz = a.z;
        NuVecCross(&n, &a, ext);
        m = n.x * n.x + n.y * n.y + n.z * n.z;
        if (m > 0.0f) {
            m = NuFsqrt(m);
            if (m != 0.0f) {
                m = 1.0f / m;
            } else {
                m = 0.0f;
            }
        }
        n.x = n.x * m;
        n.y = n.y * m;
        n.z = n.z * m;
        la = ux * ux + uy * uy + uz * uz;
        la = (la > 0.0f && (s = NuFsqrt(la)) != 0.0f) ? 1.0f / s : 0.0f;
        t0 = n.x * b.x + n.y * b.y + n.z * b.z;
        t1 = n.x * d.x + n.y * d.y + n.z * d.z;
        k = NuFsqrt(t0 * t0 + t1 * t1);
        vc = pc_stencil_vertex_count;

        for (i = 0; i < 10; i++) {
            NUVEC &p = *(NUVEC *)&vq[0];
            NUVEC &q = *(NUVEC *)&vq[1];

            pc_stencil_stat += 2;
            switch (i) {
                case 0:
                    p.x = n.x * k + ux;
                    p.y = n.y * k + uy;
                    p.z = n.z * k + uz;
                    q.x = n.x * k - ux;
                    q.y = n.y * k - uy;
                    q.z = n.z * k - uz;
                    break;
                case 1:
                    p.x = n.x * k - ux;
                    p.y = n.y * k - uy;
                    p.z = n.z * k - uz;
                    s = la * k;
                    q.x = (n.x * k * 0.707107 - ux) - s * ux * 0.707107;
                    q.y = (n.y * k * 0.707107 - uy) - s * uy * 0.707107;
                    q.z = (n.z * k * 0.707107 - uz) - s * uz * 0.707107;
                    break;
                case 2:
                    s = la * k;
                    p.x = (n.x * k * 0.707107 - ux) - s * ux * 0.707107;
                    p.y = (n.y * k * 0.707107 - uy) - s * uy * 0.707107;
                    p.z = (n.z * k * 0.707107 - uz) - s * uz * 0.707107;
                    q.x = -ux - k * ux;
                    q.y = -uy - k * uy;
                    q.z = -uz - k * uz;
                    break;
                case 3:
                    p.x = -ux - k * ux;
                    p.y = -uy - k * uy;
                    p.z = -uz - k * uz;
                    s = la * k;
                    q.x = (-ux - n.x * k * 0.707107) - s * ux * 0.707107;
                    q.y = (-uy - n.y * k * 0.707107) - s * uy * 0.707107;
                    q.z = (-uz - n.z * k * 0.707107) - s * uz * 0.707107;
                    break;
                case 4:
                    s = la * k;
                    p.x = (-ux - n.x * k * 0.707107) - s * ux * 0.707107;
                    p.y = (-uy - n.y * k * 0.707107) - s * uy * 0.707107;
                    p.z = (-uz - n.z * k * 0.707107) - s * uz * 0.707107;
                    q.x = -ux - n.x * k;
                    q.y = -uy - n.y * k;
                    q.z = -uz - n.z * k;
                    break;
                case 5:
                    p.x = -ux - n.x * k;
                    p.y = -uy - n.y * k;
                    p.z = -uz - n.z * k;
                    q.x = ux - n.x * k;
                    q.y = uy - n.y * k;
                    q.z = uz - n.z * k;
                    break;
                case 6:
                    p.x = ux - n.x * k;
                    p.y = uy - n.y * k;
                    p.z = uz - n.z * k;
                    q.x = la * k * ux * 0.707107 + (ux - n.x * k * 0.707107);
                    q.y = la * k * uy * 0.707107 + (uy - n.y * k * 0.707107);
                    s = n.z * k * 0.707107;
                    q.z = la * k * uz * 0.707107 + (uz - s);
                    break;
                case 7:
                    s = la * k;
                    p.x = s * ux * 0.707107 + (ux - n.x * k * 0.707107);
                    p.y = s * uy * 0.707107 + (uy - n.y * k * 0.707107);
                    p.z = s * uz * 0.707107 + (uz - n.z * k * 0.707107);
                    q.z = k + 1.0f;
                    q.x = q.z * ux;
                    q.y = q.z * uy;
                    q.z = q.z * uz;
                    break;
                case 8:
                    p.z = k + 1.0f;
                    p.x = p.z * ux;
                    p.y = p.z * uy;
                    p.z = p.z * uz;
                    q.x = la * k * ux * 0.707107 + (ux - n.x * k * -0.707107);
                    q.y = la * k * uy * 0.707107 + (uy - n.y * k * -0.707107);
                    s = k * n.z * -0.707107;
                    q.z = la * k * uz * 0.707107 + (uz - s);
                    break;
                case 9:
                    s = la * k;
                    p.x = s * ux * 0.707107 + (ux - n.x * k * -0.707107);
                    p.y = s * uy * 0.707107 + (uy - n.y * k * -0.707107);
                    p.z = s * uz * 0.707107 + (uz - n.z * k * -0.707107);
                    q.x = n.x * k + ux;
                    q.y = n.y * k + uy;
                    q.z = n.z * k + uz;
                    break;
            }
            p.x = c.x + p.x;
            p.y = c.y + p.y;
            p.z = c.z + p.z;
            q.x = q.x + c.x;
            q.y = q.y + c.y;
            q.z = q.z + c.z;
            PC_CYL_QUAD(p, q);
        }
    } else {
        vq[4].x = cylinder->centre.x;
        vq[4].y = cylinder->centre.y;
        vq[4].z = cylinder->centre.z;
        vq[4].w = 1.0f;
        NuVec4MtxTransformH(&c, &vq[4], mtx);
        vq[0].x = cylinder->y_axis.x + cylinder->centre.x;
        vq[0].y = cylinder->y_axis.y + cylinder->centre.y;
        vq[0].w = 1.0f;
        vq[0].z = cylinder->y_axis.z + cylinder->centre.z;
        NuVec4MtxTransformH(&vq[0], &vq[0], mtx);
        a.x = vq[0].x - c.x;
        vq[1].w = 1.0f;
        a.y = vq[0].y - c.y;
        a.z = vq[0].z - c.z;
        vq[1].x = cylinder->x_axis.x + cylinder->centre.x;
        vq[1].y = cylinder->x_axis.y + cylinder->centre.y;
        vq[1].z = cylinder->x_axis.z + cylinder->centre.z;
        NuVec4MtxTransformH(&vq[1], &vq[1], mtx);
        b.x = vq[1].x - c.x;
        vq[2].w = 1.0f;
        b.y = vq[1].y - c.y;
        b.z = vq[1].z - c.z;
        vq[2].x = cylinder->z_axis.x + cylinder->centre.x;
        vq[2].y = cylinder->z_axis.y + cylinder->centre.y;
        vq[2].z = cylinder->z_axis.z + cylinder->centre.z;
        NuVec4MtxTransformH(&vq[2], &vq[2], mtx);
        d.x = vq[2].x - c.x;
        d.y = vq[2].y - c.y;
        d.z = vq[2].z - c.z;
        ux = a.x;
        uy = a.y;
        uz = a.z;
        NuVecCross(&n, &a, ext);
        m = n.x * n.x + n.y * n.y + n.z * n.z;
        if (m > 0.0f) {
            m = NuFsqrt(m);
            if (m != 0.0f) {
                m = 1.0f / m;
            } else {
                m = 0.0f;
            }
        }
        n.x = n.x * m;
        n.y = n.y * m;
        n.z = n.z * m;
        la = ux * ux + uy * uy + uz * uz;
        if (la > 0.0f) {
            NuFsqrt(la);
        }
        t0 = n.y * b.y + n.x * b.x + n.z * b.z;
        t1 = n.x * d.x + n.y * d.y + n.z * d.z;
        k = NuFsqrt(t0 * t0 + t1 * t1);
        o.x = n.x * k;
        o.y = n.y * k;
        o.z = n.z * k;
        vc = pc_stencil_vertex_count;
        for (i = 0; i < 4; i++) {
            NUVEC &p = *(NUVEC *)&vq[0];
            NUVEC &q = *(NUVEC *)&vq[1];

            switch (i) {
                case 0:
                    p.x = o.x + ux;
                    p.y = o.y + uy;
                    p.z = o.z + uz;
                    q.x = o.x - ux;
                    q.y = o.y - uy;
                    q.z = o.z - uz;
                    break;
                case 1:
                    p.x = o.x - ux;
                    p.y = o.y - uy;
                    p.z = o.z - uz;
                    q.x = -ux - o.x;
                    q.y = -uy - o.y;
                    q.z = -uz - o.z;
                    break;
                case 2:
                    p.x = -ux - o.x;
                    p.y = -uy - o.y;
                    p.z = -uz - o.z;
                    q.x = ux - o.x;
                    q.y = uy - o.y;
                    q.z = uz - o.z;
                    break;
                case 3:
                    p.x = ux - o.x;
                    p.y = uy - o.y;
                    p.z = uz - o.z;
                    q.x = o.x + ux;
                    q.y = o.y + uy;
                    q.z = o.z + uz;
                    break;
            }
            p.x = c.x + p.x;
            p.y = c.y + p.y;
            p.z = c.z + p.z;
            q.x = q.x + c.x;
            q.y = q.y + c.y;
            q.z = q.z + c.z;
            PC_CYL_QUAD(p, q);
        }
    }
}

extern "C" void PCStencilEllipsoid(NUELLIPSOID *e, NUMTX *mtx, NUVEC *ext, float y, float y2) {
    NUVEC4 c4;
    NUVEC4 ax4;
    NUVEC4 ay4;
    NUVEC4 az4;
    NUVEC4 c;
    NUVEC4 a;
    NUVEC4 b;
    NUVEC4 d;
    float la;
    float lb;
    float lc;
    unsigned int col;
    int i;
    int k;
    float *p;

    c4.x = e->centre.x;
    c4.y = e->centre.y;
    c4.z = e->centre.z;
    c4.w = 1.0f;
    NuVec4MtxTransformH(&c, &c4, mtx);
    ax4.x = e->x_axis.x + e->centre.x;
    ax4.y = e->x_axis.y + e->centre.y;
    ax4.w = 1.0f;
    ax4.z = e->x_axis.z + e->centre.z;
    NuVec4MtxTransformH(&ax4, &ax4, mtx);
    a.x = ax4.x - c.x;
    a.y = ax4.y - c.y;
    a.z = ax4.z - c.z;

    ay4.x = e->y_axis.x + e->centre.x;
    ay4.y = e->y_axis.y + e->centre.y;
    ay4.z = e->y_axis.z + e->centre.z;
    ay4.w = 1.0f;
    NuVec4MtxTransformH(&ay4, &ay4, mtx);
    b.x = ay4.x - c.x;
    b.y = ay4.y - c.y;
    b.z = ay4.z - c.z;
    az4.x = e->z_axis.x + e->centre.x;
    az4.y = e->z_axis.y + e->centre.y;
    az4.z = e->z_axis.z + e->centre.z;
    az4.w = 1.0f;
    NuVec4MtxTransformH(&az4, &az4, mtx);
    d.x = az4.x - c.x;
    d.y = az4.y - c.y;
    d.z = az4.z - c.z;
    la = NuFsqrt(a.x * a.x + a.y * a.y + a.z * a.z);
    la = la != 0.0f ? 1.0f / la : 0.0f;
    lb = NuFsqrt(b.x * b.x + b.y * b.y + b.z * b.z);
    lb = lb != 0.0f ? 1.0f / lb : 0.0f;
    lc = NuFsqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    lc = lc != 0.0f ? 1.0f / lc : 0.0f;
    if (pc_stencil_nstarts < 250) {
        pc_stencil_starts[pc_stencil_nstarts] = pc_stencil_vertex_count;
        pc_stencil_nstarts++;
    }
    col = curlightcol;
    p = &pc_stencil_ring[0].y;
    for (i = 1, k = 8; k != 0; k--, i++, p += 3) {
        float pa;
        float pb;
        float pc;
        float qa;
        float qb;
        float qc;
        float px;
        float py;

        NUVEC4 t[4];
        int n = i & 7;

        pc_stencil_stat += 2;
        pa = ((a.z * p[1] + a.x * p[-1]) + a.y * p[0]) * la;
        pb = ((b.z * p[1] + b.x * p[-1]) + b.y * p[0]) * lb;
        pc = ((d.z * p[1] + d.x * p[-1]) + d.y * p[0]) * lc;
        t[0].x = pa * a.x + pb * b.x + d.x * pc;
        t[0].y = pa * a.y + pb * b.y + d.y * pc;
        t[0].z = pa * a.z + pb * b.z + pc * d.z;
        qa = ((a.z * pc_stencil_ring[n].z + a.x * pc_stencil_ring[n].x) + a.y * pc_stencil_ring[n].y) * la;
        qb = ((b.z * pc_stencil_ring[n].z + b.x * pc_stencil_ring[n].x) + b.y * pc_stencil_ring[n].y) * lb;
        qc = ((d.z * pc_stencil_ring[n].z + d.x * pc_stencil_ring[n].x) + d.y * pc_stencil_ring[n].y) * lc;
        t[1].x = qa * a.x + qb * b.x + d.x * qc;
        t[1].y = qa * a.y + qb * b.y + d.y * qc;
        t[1].z = qa * a.z + qb * b.z + qc * d.z;
        px = c.x + t[0].x;
        py = c.y + t[0].y;
        t[0].z = c.z + t[0].z;
        t[1].x = t[1].x + c.x;
        t[1].y = t[1].y + c.y;
        t[1].z = t[1].z + c.z;
        t[2].x = px + ext->x;
        t[2].y = py + ext->y;
        t[2].z = t[0].z + ext->z;
        t[3].x = t[1].x + ext->x;
        t[3].y = t[1].y + ext->y;
        t[3].z = t[1].z + ext->z;
        pc_stencil_vertices[pc_stencil_vertex_count].diffuse = col;
        pc_stencil_vertices[pc_stencil_vertex_count].x = px;
        pc_stencil_vertices[pc_stencil_vertex_count].y = py;
        pc_stencil_vertices[pc_stencil_vertex_count].z = t[0].z;
        pc_stencil_vertex_count++;
        pc_stencil_vertices[pc_stencil_vertex_count].diffuse = col;
        pc_stencil_vertices[pc_stencil_vertex_count].x = t[2].x;
        pc_stencil_vertices[pc_stencil_vertex_count].y = t[2].y;
        pc_stencil_vertices[pc_stencil_vertex_count].z = t[2].z;
        pc_stencil_vertex_count++;
        pc_stencil_vertices[pc_stencil_vertex_count].diffuse = col;
        pc_stencil_vertices[pc_stencil_vertex_count].x = t[3].x;
        pc_stencil_vertices[pc_stencil_vertex_count].y = t[3].y;
        pc_stencil_vertices[pc_stencil_vertex_count].z = t[3].z;
        pc_stencil_vertex_count++;
        pc_stencil_vertices[pc_stencil_vertex_count].diffuse = col;
        pc_stencil_vertices[pc_stencil_vertex_count].x = t[1].x;
        pc_stencil_vertices[pc_stencil_vertex_count].y = t[1].y;
        pc_stencil_vertices[pc_stencil_vertex_count].z = t[1].z;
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
    NUVEC4 *vp;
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
        if (!(p[0].x * ext->x + p[0].y * ext->y + p[0].z * ext->z > 0.0f)) {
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
            }
            pc_stencil_vertices[pc_stencil_vertex_count].x = dst.x;
            pc_stencil_vertices[pc_stencil_vertex_count].y = dst.y;
            pc_stencil_vertices[pc_stencil_vertex_count].z = dst.z;
            pc_stencil_vertex_count++;
            vp = verts;
            for (nv = *(int *)&norms->w; nv > 0; nv--) {
                pc_stencil_stat += 6;
                p[0].v4 = *vp;
                p[0].w = 1.0f;
                NuVec4MtxTransformH(&p[0].v4, &p[0].v4, &m->m);
                p[1].v4 = nv == 1 ? *verts : vp[1];
                p[1].w = 1.0f;
                NuVec4MtxTransformH(&p[1].v4, &p[1].v4, &m->m);
                p[2].x = p[0].x + ext->x;
                p[2].w = 1.0f;
                p[3].w = 1.0f;
                p[2].y = p[0].y + ext->y;
                p[2].z = ext->z + p[0].z;
                p[3].x = p[1].x + ext->x;
                p[3].y = p[1].y + ext->y;
                p[3].z = p[1].z + ext->z;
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
                vp++;
            }
            p[8].v4 = p[1].v4;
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
            fade = pc_shadstore[i].fade;
            far_ = pc_shadstore[i].fadefar;
            y = 1e7f;
            y2 = -1e7f;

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

extern "C" float FUN_0057f220(float f) {
    return sqrtf(f);
}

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
    NUMTL *mtl;
    NUMTX face;
    NUVEC rot;
    NUVEC pos;
    unsigned int passes;
    DWORD state_alpha;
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
    float uvx;
    float uy;
    float uz;
    float ux;
    float vx;

    nverts = 0;
    fgeom = (NUFACEONGEOM *)item->unknown_24;
    mtl = fgeom->mtl;
    magsqr = NuVecMagSqr((NUVEC *)((char *)item->unknown_1c + 0x10));
    magsqr2 = NuVecMagSqr((NUVEC *)item->unknown_1c);
    NUMTX mtx = *(NUMTX *)item->unknown_1c;
    mtx._30 = 0.0f;
    mtx._31 = 0.0f;
    mtx._32 = 0.0f;
    scale = (float)(sqrt((magsqr2 + magsqr) * 0.5f)) * 0.5f;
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
                        ux = scale * sprite->width;
                        vx = scale * sprite->height;
                        NuVecMtxRotate(&rot, &sprite->pos, &mtx);
                        pos.x = rot.x + ((NUMTX *)item->unknown_1c)->_30;
                        pos.y = rot.y + ((NUMTX *)item->unknown_1c)->_31;
                        pos.z = rot.z + ((NUMTX *)item->unknown_1c)->_32;
                        NuMtxCalcCheapFaceOn(&face, &pos);
                        rx = face._00 * ux;
                        uvx = face._10 * vx;
                        ry = face._01 * ux;
                        uy = face._11 * vx;
                        rz = face._02 * ux;
                        uz = face._12 * vx;
                        t.x = p0x = (face._30 - rx) + uvx;
                        t.y = p0y = (face._31 - ry) + uy;
                        t.z = p0z = (face._32 - rz) + uz;
                        ADD_VERT(t, 1.0f, 0.0f);
                        t.x = p1x = (rx - uvx) + face._30;
                        t.y = p1y = (ry - uy) + face._31;
                        t.z = p1z = (rz - uz) + face._32;
                        ADD_VERT(t, 0.0f, 1.0f);
                        t.x = (face._30 + uvx) + rx;
                        t.y = (face._31 + uy) + ry;
                        t.z = (face._32 + uz) + rz;
                        ADD_VERT(t, 0.0f, 0.0f);
                        t.x = p0x;
                        t.y = p0y;
                        t.z = p0z;
                        ADD_VERT(t, 1.0f, 0.0f);
                        t.x = face._30 - (uvx + rx);
                        t.y = face._31 - (uy + ry);
                        t.z = face._32 - (uz + rz);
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
                        d3dGetRenderState(14, &state_z);
                        d3dSetRenderState(14, 1);
                        d3dDrawPrimitiveUP(4, nverts / 3, pc_faceon_verts, NuPCVertexSize(0x51));
                        d3dSetRenderState(14, state_z);
                    } else {
                        d3dDrawPrimitiveUP(4, nverts / 3, pc_faceon_verts, NuPCVertexSize(0x51));
                        if (mtl->attrib.alpha != 0 && mtl->attrib.atst != 1) {
                            d3dGetRenderState(168, &state_alpha);
                            d3dGetRenderState(14, &state_z);
                            NuMtlSetAlphaFail(mtl);
                            d3dDrawPrimitiveUP(4, nverts / 3, pc_faceon_verts, NuPCVertexSize(0x51));
                            d3dSetRenderState(168, state_alpha);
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
    float v[4];
    float *alphas;
    unsigned int passes;
    int n;
    unsigned int i;
    PCEFFECT *fx;
    ID3DXEffect *effect;
    NUGEOMPRIM *prim;

    prim = item->unknown_20->prim;
    v[0] = 0.0f;
    v[1] = 0.0f;
    v[2] = 0.0f;
    v[3] = 1.0f;
    alphas = (float *)item->unknown_28;
    if (PCEffectBegin(item, NULL, NULL) != 2) {
        if (item->unknown_20->vb[0] != 0) {
            d3dSetStreamSource(0, (void *)item->unknown_20->vb[0],
                               item->unknown_20->prim->vtxcount * NuPCVertexSize(item->unknown_20->vtxtype),
                               NuPCVertexSize(item->unknown_20->vtxtype));
        }
        if (item->unknown_20->ib != 0) {
            d3dSetIndices((void *)item->unknown_20->ib);
        }
        if (item->unknown_20->nverts != 0) {
            effect = pc_effects[item->effect].effect;
            effect->Begin(&passes, 1);
            for (n = 0; n < item->unknown_30; n++) {
                fx = &pc_effects[item->effect];
                fx->effect->SetMatrix(fx->params[PCFX_MTXWORLD].handle, (D3DMATRIX *)&((NUMTX *)item->unknown_1c)[n]);
                if (alphas != NULL) {
                    v[3] = alphas[n];
                }
                fx = &pc_effects[item->effect];
                fx->effect->SetVector(fx->params[PCFX_ALPHAANIMUV].handle, v);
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
    }
    g = item->unknown_20;
    d3dSetStreamSource(1, (void *)g->vbset->vb[MORPH(item)->vb_a], NuPCVertexSize(1) * g->prim->vtxcount, NuPCVertexSize(1));
    g = item->unknown_20;
    d3dSetStreamSource(2, (void *)g->vbset->vb[MORPH(item)->vb_b], NuPCVertexSize(1) * g->prim->vtxcount, NuPCVertexSize(1));
    g = item->unknown_20;
    d3dSetStreamSource(3, (void *)g->vbset->vb_28, NuPCVertexSize(0x1000) * g->prim->vtxcount, NuPCVertexSize(0x1000));
    if (item->unknown_20->ib != 0) {
        d3dSetIndices((void *)item->unknown_20->ib);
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

/* Copies collected vertices into the vertex buffer. */
static void FUN_00580220(PCSTENCILVTX *vtx, int nverts) {
    int size;
    void *data;

    data = NULL;
    if (pc_stencil_vb != NULL && nverts != 0) {
        size = nverts * sizeof(PCSTENCILVTX);
        d3dVBLock(0, size, &data, 0x2000, pc_stencil_vb);
        if (data != NULL) {
            memcpy(data, vtx, size);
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
    int nverts;

    quads = pc_stencil_vertex_count / 4;
    multi = quads > 0x1000;
    start = 0;
    for (; quads > 0; quads -= chunk, start += chunk) {
        chunk = quads;
        if (chunk >= 0x1000) {
            chunk = 0x1000;
        }
        if (multi != 0 || pc_stencil_uploaded == 0) {
            nverts = chunk * 4;
            FUN_00580220(&pc_stencil_vertices[start * 4], nverts);
            if (multi == 0) {
                pc_stencil_uploaded = 1;
            }
        }
        if (pc_stencil_vb != NULL && pc_stencil_ib != NULL) {
            d3dSetStreamSource(0, pc_stencil_vb, 0, 0x10);
            d3dSetIndices(pc_stencil_ib);
            d3dDrawIndexedPrimitive(4, 0, 0, chunk * 6, 0, chunk * 6 / 3);
        }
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
    unsigned int pass;
    int n;
    int i;
    int k;

    effect = pc_effects[8].effect;
    d3dSetVertexDeclaration(pc_bloom_vertex_declaration);
    effect->SetTechnique("TECHNIQUE_CHEAP_BLOOM");
    gaussian0b[0] = gaussian0b[1] = gaussian0b[2] = gaussian0b[3] = 1.0f / 6.0f;
    gaussian1b[0] = gaussian1b[1] = gaussian1b[2] = gaussian1b[3] = 1.0f / 3.0f;
    hipassb[0] = hipassb[1] = hipassb[2] = 0.0f;
    hipassb[3] = 1.0f;
    pc_effects[8].SetVector(PCFX_GAUSSIAN0, gaussian0b);
    pc_effects[8].SetVector(PCFX_GAUSSIAN1, gaussian1b);
    pc_effects[8].SetVector(PCFX_HIPASS, hipassb);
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
            f = 1.0f;
        } else if (i == 1) {
            if (threshold > 0.0f && threshold < 1.0f) {
                f = 1.0f / (1.0f - threshold);
            }
            hipass[0] = hipass[1] = hipass[2] = 0.0f;
        } else {
            f = 1.0f;
        }
        gaussian0[0] = gaussian0[1] = gaussian0[2] = gaussian0[3] = (1.0f / 6.0f) * (f * weights[i]);
        gaussian1[0] = gaussian1[1] = gaussian1[2] = gaussian1[3] = (f * weights[i]) * (1.0f / 3.0f);
        pc_effects[8].SetVector(PCFX_GAUSSIAN0, gaussian0);
        pc_effects[8].SetVector(PCFX_GAUSSIAN1, gaussian1);
        pc_effects[8].SetVector(PCFX_HIPASS, hipass);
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
        k = 0;
        while (k < 4) {
            if (i < 4) {
                if (i % 2 == 0) {
                    ox = fx * pc_bloom_offsets_h[k][1];
                    oy = fy * pc_bloom_offsets_h[k][2];
                } else {
                    ox = fx * pc_bloom_offsets_v[k][1];
                    oy = fy * pc_bloom_offsets_v[k][2];
                }
            }
            verts[0].uv[k][0] = ox;
            verts[0].uv[k][1] = oy;
            verts[1].uv[k][0] = verts[3].uv[k][0] = ox + 1.0f;
            verts[1].uv[k][1] = oy;
            verts[2].uv[k][0] = ox;
            verts[2].uv[k][1] = 1.0f + oy;
            verts[3].uv[k][1] = 1.0f + oy;
            verts[k].colour = 0xff000000;
            k++;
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
