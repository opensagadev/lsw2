// from matohero src/nu2api/nu3d/pc/nurndr2d.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nurndr2d.h"

#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"

void NuRndrSolidTri(NUVEC *a, NUVEC *b, NUVEC *c, NUCOLOUR32 col) {
    NuRndrBegin3d(0, 5, NULL, NULL);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(a->x, a->y, a->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(b->x, b->y, b->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(c->x, c->y, c->z);
}

void NuRndrWireTri(NUVEC *a, NUVEC *b, NUVEC *c, NUCOLOUR32 col) {
    NuRndrBegin3d(3, 5, NULL, NULL);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(a->x, a->y, a->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(b->x, b->y, b->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(c->x, c->y, c->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(a->x, a->y, a->z);
}

void NuRndrLine2di(int x1, int y1, int x2, int y2, NUCOLOUR32 col, NUMTL *mtl) {
    float fx1;
    float fy1;
    float fx2;
    float fy2;

    fx1 = x1 * 0.0625f;
    fy1 = y1 * 0.0625f;
    fx2 = x2 * 0.0625f;
    fy2 = y2 * 0.0625f;
    FUN_0054f470(2, 7, mtl);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(0.0f, 0.0f);
    NuRndrAddVtx2d(fx1, fy1);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(1.0f, 1.0f);
    NuRndrAddVtx2d(fx2, fy2);
    NuRndrEnd2d();
}

int NuRndrLine2d(NUVTX_TLTC1 *vtx, NUMTL *mtl) {
    FUN_0054f470(2, 7, mtl);
    NuRndrVtxCol2d(vtx[0].diffuse);
    NuRndrVtxUV2d(vtx[0].tc[0], vtx[0].tc[1]);
    NuRndrAddVtx2d(vtx[0].pnt.x, vtx[0].pnt.y);
    NuRndrVtxCol2d(vtx[1].diffuse);
    NuRndrVtxUV2d(vtx[1].tc[0], vtx[1].tc[1]);
    NuRndrAddVtx2d(vtx[1].pnt.x, vtx[1].pnt.y);
    NuRndrEnd2d();
    return 1;
}

void NuRndrRect(float x, float y, float z, float w, float h, float u0, float v0, float u1, float v1, NUCOLOUR32 col, NUMTL *mtl) {
    FUN_0054f470(4, 7, mtl);
    NuRndrVtxUV2d(u0, v0);
    NuRndrVtxCol2d(col);
    NuRndrAddVtx2dZ(x, y, z);
    NuRndrVtxUV2d(u1, v1);
    NuRndrVtxCol2d(col);
    NuRndrAddVtx2dZ(x + w, y + h, z);
    NuRndrEnd2d();
}

void NuRndrRect2d(float x, float y, float z, float w, float h, NUCOLOUR32 col, NUMTL *mtl) {
    FUN_0054f470(4, 7, mtl);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(0.0f, 0.0f);
    NuRndrAddVtx2dZ(x, y, z);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(1.0f, 1.0f);
    NuRndrAddVtx2dZ(x + w, y + h, z);
    NuRndrEnd2d();
}

void NuRndrRect2di(int x, int y, int w, int h, NUCOLOUR32 col, NUMTL *mtl) {
    float fx;
    float fy;
    float fw;
    float fh;

    fx = x * 0.0625f;
    fy = y * 0.0625f;
    fw = w * 0.0625f;
    fh = h * 0.0625f;
    FUN_0054f470(4, 7, mtl);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(0.0f, 0.0f);
    NuRndrAddVtx2d(fx, fy);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(1.0f, 1.0f);
    NuRndrAddVtx2d(fx + fw, fy + fh);
    NuRndrEnd2d();
}

void NuRndrRectUV2d(float x, float y, float z, float w, float h, float u0, float v0, float u1, float v1, NUCOLOUR32 col, NUMTL *mtl) {
    FUN_0054f470(4, 7, mtl);
    NuRndrVtxUV2d(u0, v0);
    NuRndrVtxCol2d(col);
    NuRndrAddVtx2d(x, y);
    NuRndrVtxUV2d(u1, v1);
    NuRndrVtxCol2d(col);
    NuRndrAddVtx2d(x + w, y + h);
    NuRndrEnd2d();
}

void NuRndrRectUV2di(int x, int y, int w, int h, float u0, float v0, float u1, float v1, NUCOLOUR32 col, NUMTL *mtl) {
    float fx;
    float fy;
    float fw;
    float fh;

    fx = x * 0.0625f;
    fy = y * 0.0625f;
    fw = w * 0.0625f;
    fh = h * 0.0625f;
    FUN_0054f470(4, 7, mtl);
    NuRndrVtxUV2d(u0, v0);
    NuRndrVtxCol2d(col);
    NuRndrAddVtx2d(fx, fy);
    NuRndrVtxUV2d(u1, v1);
    NuRndrVtxCol2d(col);
    NuRndrAddVtx2d(fx + fw, fy + fh);
    NuRndrEnd2d();
}

int NuRndrLineStrip2d(NUVTX_TLTC1 *vtx, NUMTL *mtl, int cnt) {
    int i;

    FUN_0054f470(2, 7, mtl);
    for (i = 0; i < cnt; i++) {
        NuRndrVtxCol2d(0xffffffff);
        NuRndrVtxUV2d(0.0f, 0.0f);
        NuRndrAddVtx2d(vtx->pnt.x * 0.0625f, vtx->pnt.y * 0.0625f);
        vtx++;
    }
    NuRndrEnd2d();
    return 1;
}

void NuRndrLineRect2di(int x, int y, int w, int h, NUCOLOUR32 col, NUMTL *mtl) {
    float fx;
    float fy;
    float fw;
    float fh;

    fx = x * 0.0625f;
    fy = y * 0.0625f;
    fw = w * 0.0625f;
    fh = h * 0.0625f;
    FUN_0054f470(3, 7, mtl);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(0.0f, 0.0f);
    NuRndrAddVtx2d(fx, fy);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(1.0f, 0.0f);
    NuRndrAddVtx2d(fx + fw, fy);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(1.0f, 1.0f);
    NuRndrAddVtx2d(fx + fw, fy + fh);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(0.0f, 1.0f);
    NuRndrAddVtx2d(fx, fy + fh);
    NuRndrVtxCol2d(col);
    NuRndrVtxUV2d(0.0f, 0.0f);
    NuRndrAddVtx2d(fx, fy);
    NuRndrEnd2d();
}

void NuRndrGradRect2di(int x, int y, int w, int h, NUCOLOUR32 *col, NUMTL *mtl) {
    float fx;
    float fy;
    float fw;
    float fh;

    fx = x * 0.0625f;
    fy = y * 0.0625f;
    fw = w * 0.0625f;
    fh = h * 0.0625f;
    FUN_0054f470(1, 7, mtl);
    NuRndrVtxCol2d(col[0]);
    NuRndrVtxUV2d(0.0f, 0.0f);
    NuRndrAddVtx2d(fx, fy);
    NuRndrVtxCol2d(col[1]);
    NuRndrVtxUV2d(1.0f, 0.0f);
    NuRndrAddVtx2d(fx + fw, fy);
    NuRndrVtxCol2d(col[2]);
    NuRndrVtxUV2d(0.0f, 1.0f);
    NuRndrAddVtx2d(fx, fy + fh);
    NuRndrVtxCol2d(col[3]);
    NuRndrVtxUV2d(1.0f, 1.0f);
    NuRndrAddVtx2d(fx + fw, fy + fh);
    NuRndrEnd2d();
}

int NuRndrLine3d(NUVTX_TC1 *vtx, NUMTL *mtl, NUMTX *wm) {
    NuRndrBegin3d(2, 7, mtl, wm);
    NuRndrVtxCol3d(vtx[0].diffuse);
    NuRndrVtxUV3d(vtx[0].tc[0], vtx[0].tc[1]);
    NuRndrAddVtx3d(vtx[0].pnt.x, vtx[0].pnt.y, vtx[0].pnt.z);
    NuRndrVtxCol3d(vtx[1].diffuse);
    NuRndrVtxUV3d(vtx[1].tc[0], vtx[1].tc[1]);
    NuRndrAddVtx3d(vtx[1].pnt.x, vtx[1].pnt.y, vtx[1].pnt.z);
    return 1;
}

void NuRndr3dLine(float x0, float y0, float z0, float x1, float y1, float z1, unsigned int colour) {
    NuRndrBegin3d(2, 5, NULL, &numtx_identity);
    NuRndrVtxCol3d(colour);
    NuRndrVtxUV3d(0.0f, 0.0f);
    NuRndrAddVtx3d(x0, y0, z0);
    NuRndrVtxCol3d(colour);
    NuRndrVtxUV3d(1.0f, 1.0f);
    NuRndrAddVtx3d(x1, y1, z1);
}

void Unk_00550450(void) {
    NuError("NuRndrRectUV2dNoScale not supported");
}

void NuRndrRectUV2diZ(int x, int y, int w, int h, float u0, float v0, float u1, float v1, NUCOLOUR32 col, NUMTL *mtl, int z) {
    float fx;
    float fy;
    float fw;
    float fh;
    float fz;

    fx = x * 0.0625f;
    fy = y * 0.0625f;
    fw = w * 0.0625f;
    fh = h * 0.0625f;
    fz = z * (1.0f / 16777215.0f);
    FUN_0054f470(4, 7, mtl);
    NuRndrVtxUV2d(u0, v0);
    NuRndrVtxCol2d(col);
    NuRndrAddVtx2dZ(fx, fy, fz);
    NuRndrVtxUV2d(u1, v1);
    NuRndrVtxCol2d(col);
    NuRndrAddVtx2dZ(fx + fw, fy + fh, fz);
    NuRndrEnd2d();
}

void NuRndrLineStrip2di(int *pts, float *uvs, int cnt, NUCOLOUR32 col, NUMTL *mtl) {
    int i;
    int j;
    NUCOLOUR32 c;

    FUN_0054f470(2, 7, mtl);
    c = col;
    for (i = 0, j = 0; i < cnt; i++, j += 2) {
        NuRndrVtxCol2d(c);
        if (uvs != NULL) {
            NuRndrVtxUV2d(uvs[j], uvs[j + 1]);
        }
        NuRndrAddVtx2dZ(pts[j] * 0.0625f, pts[j + 1] * 0.0625f, 0.0f);
    }
    NuRndrEnd2d();
}

void NuRndrTriStrip2di(int *pts, float *uvs, int cnt, NUCOLOUR32 col, NUMTL *mtl) {
    int i;
    int j;
    NUCOLOUR32 c;

    FUN_0054f470(1, 7, mtl);
    c = col;
    for (i = 0, j = 0; i < cnt; i++, j += 2) {
        NuRndrVtxCol2d(c);
        if (uvs != NULL) {
            NuRndrVtxUV2d(uvs[j], uvs[j + 1]);
        }
        NuRndrAddVtx2dZ(pts[j] * 0.0625f, pts[j + 1] * 0.0625f, 0.0f);
    }
    NuRndrEnd2d();
}

void FUN_005506d0(void) {
}

void NuRndrGradRectUV2di(int x, int y, int w, int h, float u0, float v0, float u1, float v1, NUCOLOUR32 *col, NUMTL *mtl) {
    float fx;
    float fy;
    float fw;
    float fh;

    fx = x * 0.0625f;
    fy = y * 0.0625f;
    fw = w * 0.0625f;
    fh = h * 0.0625f;
    FUN_0054f470(1, 7, mtl);
    NuRndrVtxCol2d(col[0]);
    NuRndrVtxUV2d(u0, v0);
    NuRndrAddVtx2dZ(fx, fy, 0.0f);
    NuRndrVtxCol2d(col[1]);
    NuRndrVtxUV2d(u1, v0);
    NuRndrAddVtx2dZ(fx + fw, fy, 0.0f);
    NuRndrVtxCol2d(col[2]);
    NuRndrVtxUV2d(u0, v1);
    NuRndrAddVtx2dZ(fx, fy + fh, 0.0f);
    NuRndrVtxCol2d(col[3]);
    NuRndrVtxUV2d(u1, v1);
    NuRndrAddVtx2dZ(fx + fw, fy + fh, 0.0f);
    NuRndrEnd2d();
}

void NuRndrGradRect2diZ(int x, int y, int w, int h, NUCOLOUR32 *col, NUMTL *mtl, int z) {
    float fx;
    float fy;
    float fw;
    float fh;
    float fz;

    fx = x * 0.0625f;
    fy = y * 0.0625f;
    fw = w * 0.0625f;
    fh = h * 0.0625f;
    fz = z * (1.0f / 16777215.0f);
    FUN_0054f470(1, 7, mtl);
    NuRndrVtxCol2d(col[0]);
    NuRndrAddVtx2dZ(fx, fy, fz);
    NuRndrVtxCol2d(col[1]);
    NuRndrAddVtx2dZ(fx + fw, fy, fz);
    NuRndrVtxCol2d(col[2]);
    NuRndrAddVtx2dZ(fx, fy + fh, fz);
    NuRndrVtxCol2d(col[3]);
    NuRndrAddVtx2dZ(fx + fw, fy + fh, fz);
    NuRndrEnd2d();
}

#define SPHERE_SIN(a) NuTrigTable[((int)(a) >> 1) & 0x7fff]

void NuRndrSphereMtx(NUMTX *mtx, NUCOLOUR32 col, int segs, NUMTL *mtl) {
    float step;
    float a;
    float b;
    float sa;
    float ca;
    float sb;
    float cb;
    int i;
    int j;

    step = 65536.0f / segs;
    a = 0.0f;
    NuRndrBegin3d(3, 5, mtl, mtx);
    for (i = 0; i < segs / 2; i++) {
        sa = SPHERE_SIN(a);
        ca = SPHERE_SIN(a + 16384.0f);
        b = 0.0f;
        for (j = 0; j <= segs; j++) {
            sb = SPHERE_SIN(b);
            NuRndrVtxCol3d(col);
            cb = SPHERE_SIN(b + 16384.0f);
            NuRndrAddVtx3d(sb * sa, cb, sb * ca);
            b += step;
        }
        a += step;
    }
    a = step;
    for (i = 1; i < segs / 2; i++) {
        sb = SPHERE_SIN(a);
        cb = SPHERE_SIN(a + 16384.0f);
        b = 0.0f;
        NuRndrBegin3d(3, 5, mtl, mtx);
        for (j = 0; j <= segs; j++) {
            NuRndrVtxCol3d(col);
            NuRndrAddVtx3d(sb * SPHERE_SIN(b), cb, sb * SPHERE_SIN(b + 16384.0f));
            b += step;
        }
        a += step;
    }
}

void NuRndrBoundingBox(NUVEC *min, NUVEC *max, NUMTX *mtx, NUCOLOUR32 col) {
    NuRndrBegin3d(3, 5, NULL, mtx);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(min->x, min->y, min->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(min->x, max->y, min->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(max->x, max->y, min->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(max->x, min->y, min->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(min->x, min->y, min->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(min->x, min->y, max->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(min->x, max->y, max->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(max->x, max->y, max->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(max->x, min->y, max->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(min->x, min->y, max->z);
    NuRndrBegin3d(2, 5, NULL, mtx);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(min->x, max->y, min->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(min->x, max->y, max->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(max->x, max->y, min->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(max->x, max->y, max->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(max->x, min->y, min->z);
    NuRndrVtxCol3d(col);
    NuRndrAddVtx3d(max->x, min->y, max->z);
}

void NuRndrAxes(NUMTX *mtx, float size) {
    float l2;
    float w;

    l2 = size * 0.8f;
    w = size * 0.1f;
    NuRndrBegin3d(2, 5, NULL, mtx);
    NuRndrVtxCol3d(0xff0000ff);
    NuRndrAddVtx3d(0.0f, 0.0f, 0.0f);
    NuRndrVtxCol3d(0xff0000ff);
    NuRndrAddVtx3d(size, 0.0f, 0.0f);
    NuRndrVtxCol3d(0xff00ff00);
    NuRndrAddVtx3d(0.0f, 0.0f, 0.0f);
    NuRndrVtxCol3d(0xff00ff00);
    NuRndrAddVtx3d(0.0f, size, 0.0f);
    NuRndrVtxCol3d(0xffff0000);
    NuRndrAddVtx3d(0.0f, 0.0f, 0.0f);
    NuRndrVtxCol3d(0xffff0000);
    NuRndrAddVtx3d(0.0f, 0.0f, size);
    NuRndrBegin3d(3, 5, NULL, mtx);
    NuRndrVtxCol3d(0xff0000ff);
    NuRndrAddVtx3d(l2, -w, 0.0f);
    NuRndrVtxCol3d(0xff0000ff);
    NuRndrAddVtx3d(size, 0.0f, 0.0f);
    NuRndrVtxCol3d(0xff0000ff);
    NuRndrAddVtx3d(l2, w, 0.0f);
    NuRndrBegin3d(3, 5, NULL, mtx);
    NuRndrVtxCol3d(0xff00ff00);
    NuRndrAddVtx3d(0.0f, l2, w);
    NuRndrVtxCol3d(0xff00ff00);
    NuRndrAddVtx3d(0.0f, size, 0.0f);
    NuRndrVtxCol3d(0xff00ff00);
    NuRndrAddVtx3d(0.0f, l2, -w);
    NuRndrBegin3d(3, 5, NULL, mtx);
    NuRndrVtxCol3d(0xffff0000);
    NuRndrAddVtx3d(0.0f, w, l2);
    NuRndrVtxCol3d(0xffff0000);
    NuRndrAddVtx3d(0.0f, 0.0f, size);
    NuRndrVtxCol3d(0xffff0000);
    NuRndrAddVtx3d(0.0f, -w, l2);
}

void NuRndrAxisArrowsMtx(NUMTX *mtx, float size, NUMTL *mtl) {
    float l2;
    float w;

    l2 = size * 0.8f;
    w = size * 0.1f;
    NuRndrBegin3d(2, 5, mtl, mtx);
    NuRndrVtxCol3d(0xff0000ff);
    NuRndrAddVtx3d(0.0f, 0.0f, 0.0f);
    NuRndrVtxCol3d(0xff0000ff);
    NuRndrAddVtx3d(size, 0.0f, 0.0f);
    NuRndrVtxCol3d(0xff00ff00);
    NuRndrAddVtx3d(0.0f, 0.0f, 0.0f);
    NuRndrVtxCol3d(0xff00ff00);
    NuRndrAddVtx3d(0.0f, size, 0.0f);
    NuRndrVtxCol3d(0xffff0000);
    NuRndrAddVtx3d(0.0f, 0.0f, 0.0f);
    NuRndrVtxCol3d(0xffff0000);
    NuRndrAddVtx3d(0.0f, 0.0f, size);
    NuRndrBegin3d(3, 5, mtl, mtx);
    NuRndrVtxCol3d(0xff0000ff);
    NuRndrAddVtx3d(l2, -w, 0.0f);
    NuRndrVtxCol3d(0xff0000ff);
    NuRndrAddVtx3d(size, 0.0f, 0.0f);
    NuRndrVtxCol3d(0xff0000ff);
    NuRndrAddVtx3d(l2, w, 0.0f);
    NuRndrBegin3d(3, 5, mtl, mtx);
    NuRndrVtxCol3d(0xff00ff00);
    NuRndrAddVtx3d(0.0f, l2, w);
    NuRndrVtxCol3d(0xff00ff00);
    NuRndrAddVtx3d(0.0f, size, 0.0f);
    NuRndrVtxCol3d(0xff00ff00);
    NuRndrAddVtx3d(0.0f, l2, -w);
    NuRndrBegin3d(3, 5, mtl, mtx);
    NuRndrVtxCol3d(0xffff0000);
    NuRndrAddVtx3d(0.0f, w, l2);
    NuRndrVtxCol3d(0xffff0000);
    NuRndrAddVtx3d(0.0f, 0.0f, size);
    NuRndrVtxCol3d(0xffff0000);
    NuRndrAddVtx3d(0.0f, -w, l2);
}

int NuRndrStrip3d(NUVTX_TC1 *vtx, NUMTL *mtl, NUMTX *wm, int cnt) {
    int i;

    if (cnt) {
        NuRndrBegin3d(1, 7, mtl, wm);
        for (i = 0; i < cnt; i++) {
            NuRndrVtxCol3d(vtx[i].diffuse);
            NuRndrVtxUV3d(vtx[i].tc[0], vtx[i].tc[1]);
            NuRndrAddVtx3d(vtx[i].pnt.x, vtx[i].pnt.y, vtx[i].pnt.z);
        }
    }
    return 1;
}

int NuRndrTriStrip3dClip(NUVTX_TC1 *vtx, int cnt, NUMTX *wm, NUMTL *mtl) {
    return NuRndrStrip3d(vtx, mtl, wm, cnt);
}

int NuRndrTri3dClip(NUVTX_TC1 *vtx, int cnt, NUMTX *wm, NUMTL *mtl) {
    int i;

    if (cnt) {
        NuRndrBegin3d(0, 7, mtl, wm);
        for (i = 0; i < cnt; i++) {
            NuRndrVtxCol3d(vtx[i].diffuse);
            NuRndrVtxUV3d(vtx[i].tc[0], vtx[i].tc[1]);
            NuRndrAddVtx3d(vtx[i].pnt.x, vtx[i].pnt.y, vtx[i].pnt.z);
        }
    }
    return 1;
}
