// from matohero src/nu2api/nu3d/pc/nurndrstencil.cpp
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nurndrstencil.h"

#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvec4.h"
#include "nu2api/numath/nuvu0.h"

#include <math.h>
#include <string.h>

extern unsigned int curlightcol;

/* Whether NuHGobjRndrMtxDwa queues shadow casters here. */
int pc_shadstore_enabled = 1;

int pc_shadstore_id;

int pc_nshadstore;

/* The number of vertices collected. */
int pc_stencil_vertex_count;

unsigned int pc_stencil_nstarts;

PCSTENCILVTX pc_stencil_vertices[14000];

shadstoretype pc_shadstore[0x118];

NUVEC pc_stencil_ring[8];

int pc_stencil_stat;

int pc_stencil_starts[250];

void PCStencilCylinder(NUCYLINDER *cylinder, NUMTX *mtx, NUVEC *ext) {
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

void PCStencilEllipsoid(NUELLIPSOID *e, NUMTX *mtx, NUVEC *ext, float y, float y2) {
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
void PCStencilDirAngles(NUVEC *dir, float *pitch, float *yaw) {
    *yaw = (float)NuAtan2D(dir->x, dir->z);
    *pitch = (float)NuAtan2D(-dir->y, NuFsqrt(dir->x * dir->x + dir->z * dir->z));
}

/* Rotates a vector by the angle about X, then about Y (angles in NUANG units). */
void PCStencilRotate(NUVEC *v, float pitch, float yaw) {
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
void PCStencilSetup(NUVEC *dir) {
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
    } while ((int)r < (int)&pc_stencil_ring[8]);
}

/* Adds the volume of a shadow mesh: each face turned from the light gets a cap and a quad
 * for each edge, stretched along ext. */
void PCStencilPols(NUMTX *mtx, NUVEC4 *norms, NUVEC4 *verts, NUVEC *ext) {
    int buf[0x100];
    _VUMTX *m;
    _VUVEC *p;
    int nfaces;
    int nv;
    int count;
    NUVEC4 *vp;
    NUVEC4 *last;
    NUVEC4 dst;

    p = (_VUVEC *)(((int)buf + 15) & ~15);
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

void PCStencilBuild(unsigned int mask, unsigned int state) {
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
