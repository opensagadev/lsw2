// from matohero src/nu2api/nu3d/pc/nulight.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nulight.h"

#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nu3d/nurndr2d.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvec4.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvu0.h"

#include <string.h>

/* nuwin32/d3dCalls.h, which C can't take. */
void d3dCreateVertexBuffer(unsigned int length, unsigned int usage, unsigned int fvf, unsigned int pool, void **vb);
void d3dVBLock(unsigned int offset, unsigned int size, void **data, unsigned int flags, void *vb);
void d3dVBUnlock(void *vb);
void d3dSetStreamSource(unsigned int stream, void *vb, unsigned int offset, unsigned int stride);

/* An ID3DXEffect as C sees it, down to the call used here. */
typedef struct nuwatereffect_s {
    struct nuwatereffectvtbl_s {
        void *unknown_00[36];
        long(__stdcall *SetVectorArray)(struct nuwatereffect_s *self, char *name, NUVEC4 *vectors, unsigned int count);
    } *lpVtbl;
} NUWATEREFFECT;

/* A vertex of the water's geometry. */
typedef struct nuwatervtx_s {
    NUVEC pos;
    int unknown_0c[6];
} NUWATERVTX;

extern int pc_render_flags;

float NuRandFloatSeeded(int *seed);

typedef struct nulightcomvtbl_s {
    void *QueryInterface;
    void *AddRef;
    unsigned long(__stdcall *Release)(void *self);
} NULIGHTCOMVTBL;

typedef struct nulightcomobj_s {
    NULIGHTCOMVTBL *lpVtbl;
} NULIGHTCOMOBJ;

static NULIGHTCOMOBJ *nuwater_rt;

static NULIGHTSLOT lights[8];

int nulight_nfree = 8;

int nulight_free = -1;

int nulight_used = -1;
float g_unk006562d8 = 24.0f;
float g_unk006562dc = 24.0f;
int NuLgtSeed = 12345;

int g_unk03387e44;

int g_unk03387e48;

/* The waves: points on circles about the camera, x, y, 1 and the height before the camera. */
static NUVEC4 water_table[32];

NUMTL *NuLightAddMat;

NUMTL *NuLightAddMat2;

int NuLgtArcLaserCnt;

int NuLgtArcLaserOldCnt;

/* nurndr.c, nurndrstencil.cpp */
void PCFogSetMode(int enable, int mode);
void PCFogSetColour(unsigned int colour);
void PCFogSetRange(float start, float end);
void NuRndrFogDensity(float density);
void Unk_00580200(int unused);

static float NuLightsx;

static float NuLightsy;

/* The fog last asked for. */
static float fog_near;

static float fog_far;

static unsigned int fog_colour; /* as Direct3D has it */

static int fog_blur;

static int fog_haze;

static float fog_density = 0.015f;
float g_unk006562c4 = -1.180104e-38f;

void NuLightFogG(float fognear, float fogfar, unsigned int colour, int blur, int haze, int mode, float density) {
    fog_near = fognear;
    fog_far = fogfar;
    fog_blur = blur << 24;
    fog_haze = (unsigned int)haze >> 24;
    fog_colour = ((colour & 0xff) << 16) + ((colour >> 16) & 0xff) + (colour & 0xff000000) + (colour & 0xff00);
    if (fogfar != fognear && colour >> 24 != 0) {
        PCFogSetMode(1, mode);
        PCFogSetColour(fog_colour);
        PCFogSetRange(fog_near, fog_far);
        NuRndrFogDensity(density);
    } else {
        PCFogSetMode(0, 2);
    }
    Unk_00580200(haze);
}

void NuLightFog(float fognear, float fogfar, unsigned int colour, int blur, int haze) {
    fog_near = fognear;
    fog_far = fogfar;
    fog_blur = blur << 24;
    fog_haze = (unsigned int)haze >> 24;
    fog_colour = ((colour & 0xff) << 16) + ((colour >> 16) & 0xff) + (colour & 0xff000000) + (colour & 0xff00);
    if (fogfar != fognear && colour >> 24 > 2) {
        PCFogSetMode(1, 1);
        PCFogSetColour(fog_colour);
        PCFogSetRange(fog_near, fog_far);
        NuRndrFogDensity(fog_density);
    } else {
        PCFogSetMode(0, 2);
    }
}

void Unk_0056dcf0(void) {
}

void Unk_0056dd00(void) {
}

void Unk_0056dd10(void) {
}

void Unk_0056dd20(void) {
}

void Unk_0056dd30(void) {
}

void NuLightSpeedBlurScale(float x, float y) {
    NuLightsx = x;
    NuLightsy = y;
}

void Unk_0056dd60(void) {
    g_unk03387e48 = 0;
    g_unk03387e44 = 0;
}

static int NuLgtRand(void) {
    int next = (NuLgtSeed * 0x24cd + 1) & 0xffff;

    NuLgtSeed = next;
    return next;
}

void NuLgtSetArcMatEx(int type, NUMTL *material, float u0, float v0, float u1, float v1) {
    if (type >= 4) {
        return;
    }
    NuLgtArcMtl[type].Mtl = material;
    NuLgtArcMtl[type].U0 = u0;
    NuLgtArcMtl[type].V0 = v0;
    NuLgtArcMtl[type].U1 = u1;
    NuLgtArcMtl[type].V1 = v1;
}

void NuLgtArcLaserEx(int type, NUVEC *start, NUVEC *target, NUVEC *lasdir, float sizew, float sizel, float sizewob, float arcsize,
                     unsigned int col, int mtlidx) {
    unsigned int channel;
    unsigned int alpha;
    unsigned int red;
    int i;

    channel = (col >> 24) * 2;
    if (channel > 255) {
        channel = 255;
    }
    alpha = channel << 24;
    red = (col & 0xff) * 2;
    if (red > 255) {
        red = 255;
    }
    if (NuLgtArcLaserCnt >= 16) {
        return;
    }
    NuLgtArcLaserData[NuLgtArcLaserCnt].type = type;
    NuLgtArcLaserData[NuLgtArcLaserCnt].start = *start;
    NuLgtArcLaserData[NuLgtArcLaserCnt].target = *target;
    NuLgtArcLaserData[NuLgtArcLaserCnt].lasdir = *lasdir;
    NuLgtArcLaserData[NuLgtArcLaserCnt].sizew = sizew;
    NuLgtArcLaserData[NuLgtArcLaserCnt].sizel = sizel;
    NuLgtArcLaserData[NuLgtArcLaserCnt].sizewob = sizewob;
    NuLgtArcLaserData[NuLgtArcLaserCnt].arcsize = arcsize;
    NuLgtArcLaserData[NuLgtArcLaserCnt].col = (red << 16) | alpha | 0xffff;
    NuLgtArcLaserData[NuLgtArcLaserCnt].mtlidx = mtlidx;
    if ((NuLgtArcLaserFrame & 1) == 0 || NuLgtArcLaserData[NuLgtArcLaserCnt].seed == 0) {
        NuLgtArcLaserData[NuLgtArcLaserCnt].seed = NuLgtRand();
    }
    for (i = 0; i < 6; i++) {
        NuLgtRand();
    }
    NuLgtArcLaserCnt++;
}

/* Draws the arcing lasers added this frame (NuLgtArcLaser): each beam is cut into
 * segments bent along lasdir by a half sine, with random wobble, and drawn as triangle
 * pairs with NuLgtArcMtl[0]. */
void NuLgtArcLaserDraw(int paused) {
    NUVEC4 *pnts;
    NUMTX *vpcsmtx;
    int n;
    float rhw;
    float lp;
    float lpmax;
    float step;
    float f;
    float rx;
    float ry;
    float wx;
    float wy;
    float wob;
    float us[4];
    float vs[4];
    NUVEC norm;
    NUVEC norm2;

    vs[0] = NuLgtArcMtl[0].V0;
    vs[1] = NuLgtArcMtl[0].V0;
    vs[2] = NuLgtArcMtl[0].V1;
    vs[3] = NuLgtArcMtl[0].V1;
    if (paused) {
        NuLgtArcLaserCnt = NuLgtArcLaserOldCnt;
    }
    if (NuLgtArcMtl[0].Mtl == NULL || NuLgtArcLaserCnt == 0) {
        NuLgtArcLaserOldCnt = 0;
        return;
    }
    pnts = NuScratchAlloc32(0xc0);
    vpcsmtx = NuCameraGetVPCSMtx();
    if (NuRndrBeginSceneEx(1, 2, 0)) {
        NuRndrPushCoordMode(0);
        FUN_0054f470(0, 5, NuLgtArcMtl[0].Mtl);
        for (n = 0; n < NuLgtArcLaserCnt; n++) {
            pnts[4].x = NuLgtArcLaserData[n].start.x;
            pnts[4].y = NuLgtArcLaserData[n].start.y;
            pnts[4].z = NuLgtArcLaserData[n].start.z;
            pnts[4].w = 1.0f;
            NuVec4MtxTransformH(&pnts[4], &pnts[4], vpcsmtx);
            pnts[5].x = NuLgtArcLaserData[n].target.x;
            pnts[5].y = NuLgtArcLaserData[n].target.y;
            pnts[5].z = NuLgtArcLaserData[n].target.z;
            pnts[5].w = 1.0f;
            NuVec4MtxTransformH(&pnts[5], &pnts[5], vpcsmtx);
            if (!(pnts[4].w >= 0.5f) && !(pnts[5].w >= 0.5f)) {
                continue;
            }
            if (pnts[4].w < 0.5f) {
                pnts[6].x =
                    (((NuLgtArcLaserData[n].start.x - NuLgtArcLaserData[n].target.x) * (pnts[5].w - 0.5f)) / (pnts[5].w - pnts[4].w)) +
                    NuLgtArcLaserData[n].target.x;
                pnts[6].y =
                    ((NuLgtArcLaserData[n].start.y - NuLgtArcLaserData[n].target.y) * (pnts[5].w - 0.5f) / (pnts[5].w - pnts[4].w)) +
                    NuLgtArcLaserData[n].target.y;
                pnts[6].z = (NuLgtArcLaserData[n].start.z - NuLgtArcLaserData[n].target.z) * (pnts[5].w - 0.5f) / (pnts[5].w - pnts[4].w) +
                            NuLgtArcLaserData[n].target.z;
                pnts[6].w = 1.0f;
            } else {
                pnts[6].x = NuLgtArcLaserData[n].start.x;
                pnts[6].y = NuLgtArcLaserData[n].start.y;
                pnts[6].z = NuLgtArcLaserData[n].start.z;
                pnts[6].w = 1.0f;
            }
            if (pnts[5].w < 0.5f) {
                pnts[7].x =
                    ((NuLgtArcLaserData[n].target.x - NuLgtArcLaserData[n].start.x) * (pnts[4].w - 0.5f) / (pnts[4].w - pnts[5].w)) +
                    NuLgtArcLaserData[n].start.x;
                pnts[7].y = (NuLgtArcLaserData[n].target.y - NuLgtArcLaserData[n].start.y) * (pnts[4].w - 0.5f) / (pnts[4].w - pnts[5].w) +
                            NuLgtArcLaserData[n].start.y;
                pnts[7].z = (NuLgtArcLaserData[n].target.z - NuLgtArcLaserData[n].start.z) * (pnts[4].w - 0.5f) / (pnts[4].w - pnts[5].w) +
                            NuLgtArcLaserData[n].start.z;
                pnts[7].w = 1.0f;
            } else {
                pnts[7].x = NuLgtArcLaserData[n].target.x;
                pnts[7].y = NuLgtArcLaserData[n].target.y;
                pnts[7].z = NuLgtArcLaserData[n].target.z;
                pnts[7].w = 1.0f;
            }
            NuVec4MtxTransformH(&pnts[4], &pnts[6], vpcsmtx);
            NuVec4ScaleXYZVU0(&pnts[4], &pnts[4], 1.0f / pnts[4].w);
            NuVec4MtxTransformH(&pnts[5], &pnts[7], vpcsmtx);
            NuVec4ScaleXYZVU0(&pnts[5], &pnts[5], 1.0f / pnts[5].w);
            norm.x = (pnts[5].y - pnts[4].y) * ((float)nurndr_pixel_width * (1.0f / 240.0f));
            norm.y = (pnts[4].x - pnts[5].x);
            norm.z = 0.0f;
            NuVecNorm(&norm, &norm);
            norm.x = norm.x * (((float)nurndr_pixel_width * (150.0f / 240.0f)) * NuLgtArcLaserData[n].sizew);
            norm.y = (norm.y * NuLgtArcLaserData[n].sizew) * 150.0f;
            pnts[7].x -= pnts[6].x;
            pnts[7].y -= pnts[6].y;
            pnts[7].z -= pnts[6].z;
            pnts[7].w -= pnts[6].w;
            step = NuFsqrt(pnts[7].x * pnts[7].x + pnts[7].y * pnts[7].y + (pnts[7].z * pnts[7].z));
            if (!(step > 0.0f)) {
                continue;
            }
            pnts[10].x = NuLgtArcLaserData[n].lasdir.x;
            pnts[10].y = NuLgtArcLaserData[n].lasdir.y;
            pnts[10].z = NuLgtArcLaserData[n].lasdir.z;
            f = pnts[10].x * pnts[10].x + pnts[10].y * pnts[10].y + pnts[10].z * pnts[10].z;
            if (f > 0.0f) {
                f = NuLgtArcLaserData[n].arcsize / NuFsqrt(f);
            }
            pnts[10].x *= f;
            pnts[10].y *= f;
            pnts[10].z *= f;
            NuLgtSeed = NuLgtArcLaserData[n].seed;
            step = NuLgtArcLaserData[n].sizel / step;
            if (step > 1.0f) {
                step = 1.0f;
            }
            us[2] = NuLgtArcMtl[0].U0;
            us[3] = NuLgtArcMtl[0].U1;
            pnts[4].x = pnts[6].x;
            pnts[4].y = pnts[6].y;
            pnts[4].z = pnts[6].z;
            pnts[4].w = 1.0f;
            NuVec4MtxTransformH(&pnts[4], &pnts[4], vpcsmtx);
            NuVec4ScaleXYZVU0(&pnts[4], &pnts[4], 1.0f / pnts[4].w);
            pnts[1].x = pnts[4].x;
            pnts[1].y = pnts[4].y;
            pnts[1].z = pnts[4].z;
            pnts[3].x = pnts[4].x;
            pnts[3].y = pnts[4].y;
            pnts[3].z = pnts[4].z;
            lpmax = 1.0f - (step * 1.5f);
            lp = 0.0f;
            do {
                if (lp + step >= 1.0f) {
                    pnts[5].x = pnts[7].x + pnts[6].x;
                    pnts[5].y = (pnts[6].y + pnts[7].y);
                    pnts[5].z = pnts[6].z + pnts[7].z;
                    us[2] = ((1.0f - lp) / step) * (NuLgtArcMtl[0].U0 - NuLgtArcMtl[0].U1) + NuLgtArcMtl[0].U1;
                } else {
                    pnts[5].x = (lp + step) * pnts[7].x + pnts[6].x + pnts[10].x * NU_SIN_LUT((int)((lp + step) * 32768.0f));
                    pnts[5].y = pnts[10].y * NU_SIN_LUT((int)((lp + step) * 32768.0f)) + (lp + step) * pnts[7].y + pnts[6].y;
                    pnts[5].z = (lp + step) * pnts[7].z + pnts[6].z + NU_SIN_LUT((int)((lp + step) * 32768.0f)) * pnts[10].z;
                }
                pnts[5].w = 1.0f;
                NuVec4MtxTransformH(&pnts[5], &pnts[5], vpcsmtx);
                rhw = 1.0f / pnts[5].w;
                NuVec4ScaleXYZVU0(&pnts[5], &pnts[5], rhw);
                if (lp < lpmax && NuLgtSeed != 0) {
                    NuLgtSeed = (NuLgtSeed * 0x24cd + 1) & 0xffff;
                    wob = (float)((NuLgtSeed & 0xff) - 0x80) * NuLgtArcLaserData[n].sizewob * rhw;
                    wx = wob * norm.x;
                    wy = wob * norm.y;
                } else {
                    wx = 0.0f;
                    wy = 0.0f;
                }
                norm2.x = rhw * norm.x;
                norm2.y = rhw * norm.y;
                pnts[0].x = rx = pnts[5].x - norm2.x + wx;
                pnts[0].y = ry = pnts[5].y - norm2.y + wy;
                pnts[0].z = pnts[5].z;
                pnts[2].z = pnts[5].z;
                pnts[2].x = (pnts[5].x + wx) + norm2.x;
                pnts[2].y = (pnts[5].y + wy) + norm2.y;
                if (!(rx < -50.0f && pnts[1].x < 50.0f) && !(rx > 700.0f && pnts[1].x > 700.0f) && !(ry < -50.0f && pnts[1].y < -50.0f) &&
                    !(ry > 530.0f && pnts[1].y > 530.0f)) {
                    NuRndrVtxCol2d(NuLgtArcLaserData[n].col);
                    NuRndrVtxUV2d(us[2], vs[0]);
                    NuRndrAddVtx2dZ(pnts[0].x, pnts[0].y, pnts[0].z);
                    NuRndrVtxCol2d(NuLgtArcLaserData[n].col);
                    NuRndrVtxUV2d(us[3], vs[1]);
                    NuRndrAddVtx2dZ(pnts[1].x, pnts[1].y, pnts[1].z);
                    NuRndrVtxCol2d(NuLgtArcLaserData[n].col);
                    NuRndrVtxUV2d(us[2], vs[2]);
                    NuRndrAddVtx2dZ(pnts[2].x, pnts[2].y, pnts[2].z);
                    NuRndrVtxCol2d(NuLgtArcLaserData[n].col);
                    NuRndrVtxUV2d(us[3], vs[1]);
                    NuRndrAddVtx2dZ(pnts[1].x, pnts[1].y, pnts[1].z);
                    NuRndrVtxCol2d(NuLgtArcLaserData[n].col);
                    NuRndrVtxUV2d(us[3], vs[3]);
                    NuRndrAddVtx2dZ(pnts[3].x, pnts[3].y, pnts[3].z);
                    NuRndrVtxCol2d(NuLgtArcLaserData[n].col);
                    NuRndrVtxUV2d(us[2], vs[2]);
                    NuRndrAddVtx2dZ(pnts[2].x, pnts[2].y, pnts[2].z);
                }
                pnts[1].x = pnts[0].x;
                pnts[1].y = pnts[0].y;
                pnts[1].z = pnts[0].z;
                pnts[3].x = pnts[2].x;
                pnts[3].y = pnts[2].y;
                pnts[3].z = pnts[2].z;
                lp = lp + step;
            } while (lp < 1.0f);
        }
        NuRndrEnd2d();
        NuRndrPopCoordMode();
        NuRndrEndSceneEx(0);
        NuLgtArcLaserOldCnt = NuLgtArcLaserCnt;
        NuLgtArcLaserCnt = 0;
        if (!paused) {
            NuLgtArcLaserFrame++;
        }
    }
    NuScratchRelease();
}

void NuLgtLaser(int type, float sizew, float sizel, float sizewab, NUVEC *start, NUVEC *dir, unsigned int col, float endw, float enddist) {
    int i;

    if (NuLgtLaserCnt >= 64) {
        return;
    }
    NuLgtLaserData[NuLgtLaserCnt].fade = 0;
    NuLgtLaserData[NuLgtLaserCnt].type = type;
    NuLgtLaserData[NuLgtLaserCnt].sizew = sizew;
    NuLgtLaserData[NuLgtLaserCnt].sizewab = sizewab;
    NuLgtLaserData[NuLgtLaserCnt].sizel = sizel;
    NuLgtLaserData[NuLgtLaserCnt].endw = endw / sizew;
    NuLgtLaserData[NuLgtLaserCnt].enddist = enddist;
    NuLgtLaserData[NuLgtLaserCnt].start = *start;
    NuLgtLaserData[NuLgtLaserCnt].end.x = dir->x + start->x;
    NuLgtLaserData[NuLgtLaserCnt].end.y = dir->y + start->y;
    NuLgtLaserData[NuLgtLaserCnt].end.z = dir->z + start->z;
    NuLgtLaserData[NuLgtLaserCnt].col = col;
    /* The arcing lasers' count, though this is a straight one. */
    if ((NuLgtArcLaserFrame & 1) == 0 || NuLgtLaserData[NuLgtArcLaserCnt].seed == 0) {
        NuLgtRand();
        NuLgtLaserData[NuLgtLaserCnt].seed = NuLgtSeed;
    }
    for (i = 0; i < 6; i++) {
        NuLgtRand();
    }
    NuLgtLaserCnt++;
}

/* The bytes of a packed colour. */
static __inline int ColR(int c) {
    return c & 0xff;
}

static __inline int ColG(int c) {
    return (c >> 8) & 0xff;
}

static __inline int ColB(int c) {
    return (c >> 16) & 0xff;
}

static __inline int ColA(int c) {
    return (c >> 24) & 0xff;
}

/* Draws the lasers added this frame (NuLgtLaser) as strips of quads with
 * NuLgtArcMtl[0], each segment wobbled by the laser's seed. Paused, it redraws last
 * frame's. */
void NuLgtLaserDraw(int paused) {
    float wob;
    int cb[2];
    NUVEC4 *pnts;
    NUMTX vpcsmtx;
    float aspect;
    int n;
    int id;
    int keepseed;
    int r;
    int g;
    int b;
    int a;
    int cr[2];
    int cg[2];
    int ca[2];
    float us[4];
    float vs[4];
    float dx;
    float dy;
    float dz;
    float len;
    float veclen;
    float step;
    float rhw;
    float nrhw;
    float lp;
    float lpmax;
    float wx;
    float wy;
    NUVEC norm;
    NUVEC norm2;

    if (paused) {
        NuLgtLaserCnt = NuLgtLaserOldCnt;
    }
    if (NuLgtArcMtl[0].Mtl == NULL || 0 == NuLgtLaserCnt) {
        NuLgtLaserOldCnt = 0;
        return;
    }
    keepseed = NuLgtSeed;
    vs[0] = NuLgtArcMtl[0].V0;
    vs[1] = NuLgtArcMtl[0].V0;
    vs[2] = NuLgtArcMtl[0].V1;
    vs[3] = NuLgtArcMtl[0].V1;
    pnts = NuScratchAlloc32(0x80);
    NuCameraGetClipMtx(&vpcsmtx, NULL);
    aspect = (float)nurndr_pixel_width / nurndr_pixel_height;
    for (n = 0; n < NuLgtLaserCnt; n++) {
        pnts[4].x = NuLgtLaserData[n].start.x;
        pnts[4].y = NuLgtLaserData[n].start.y;
        pnts[4].z = NuLgtLaserData[n].start.z;
        pnts[4].w = 1.0f;
        NuVec4MtxTransformH(&pnts[4], &pnts[4], &vpcsmtx);
        pnts[5].x = NuLgtLaserData[n].end.x;
        pnts[5].y = NuLgtLaserData[n].end.y;
        pnts[5].z = NuLgtLaserData[n].end.z;
        pnts[5].w = 1.0f;
        NuVec4MtxTransformH(&pnts[5], &pnts[5], &vpcsmtx);
        if (!(pnts[4].w >= 0.5f) && !(pnts[5].w >= 0.5f)) {
            continue;
        }
        if (pnts[4].w < 0.5f) {
            if (NuLgtLaserData[n].fade == 0) {
                r = ColR(NuLgtLaserData[n].col);
                g = ColG(NuLgtLaserData[n].col);
                b = ColB(NuLgtLaserData[n].col);
                a = ColA(NuLgtLaserData[n].col);
            } else {
                int col = NuLgtLaserData[n].col;
                r = (int)((float)(col & 0xff) * (pnts[5].w - 0.5f) / (pnts[5].w - pnts[4].w));
                g = (int)((float)((col >> 8) & 0xff) * (pnts[5].w - 0.5f) / (pnts[5].w - pnts[4].w));
                b = (int)((float)((col >> 16) & 0xff) * (pnts[5].w - 0.5f) / (pnts[5].w - pnts[4].w));
                a = (int)((float)((col >> 24) & 0xff) * (pnts[5].w - 0.5f) / (pnts[5].w - pnts[4].w));
            }
            pnts[6].x = (NuLgtLaserData[n].start.x - NuLgtLaserData[n].end.x) * (pnts[5].w - 0.5f) / (pnts[5].w - pnts[4].w) +
                        NuLgtLaserData[n].end.x;
            pnts[6].y = (NuLgtLaserData[n].start.y - NuLgtLaserData[n].end.y) * (pnts[5].w - 0.5f) / (pnts[5].w - pnts[4].w) +
                        NuLgtLaserData[n].end.y;
            pnts[6].z = (NuLgtLaserData[n].start.z - NuLgtLaserData[n].end.z) * (pnts[5].w - 0.5f) / (pnts[5].w - pnts[4].w) +
                        NuLgtLaserData[n].end.z;
            pnts[6].w = 1.0f;
        } else {
            r = ColR(NuLgtLaserData[n].col);
            g = ColG(NuLgtLaserData[n].col);
            b = ColB(NuLgtLaserData[n].col);
            a = ColA(NuLgtLaserData[n].col);
            pnts[6].x = NuLgtLaserData[n].start.x;
            pnts[6].y = NuLgtLaserData[n].start.y;
            pnts[6].z = NuLgtLaserData[n].start.z;
            pnts[6].w = 1.0f;
        }
        dz = pnts[6].z - NuLgtLaserData[n].end.z;
        dy = pnts[6].y - NuLgtLaserData[n].end.y;
        dx = pnts[6].x - NuLgtLaserData[n].end.x;
        len = NuFsqrt((dy * dy) + (dx * dx) + (dz * dz));
        if (pnts[5].w < 0.5f) {
            pnts[7].x = (((NuLgtLaserData[n].end.x - NuLgtLaserData[n].start.x) * (pnts[4].w - 0.5f)) / (pnts[4].w - pnts[5].w)) +
                        NuLgtLaserData[n].start.x;
            pnts[7].y = (((NuLgtLaserData[n].end.y - NuLgtLaserData[n].start.y) * (pnts[4].w - 0.5f)) / (pnts[4].w - pnts[5].w)) +
                        NuLgtLaserData[n].start.y;
            pnts[7].z = (((NuLgtLaserData[n].end.z - NuLgtLaserData[n].start.z) * (pnts[4].w - 0.5f)) / (pnts[4].w - pnts[5].w)) +
                        NuLgtLaserData[n].start.z;
            pnts[7].w = 1.0f;
        } else {
            pnts[7].x = NuLgtLaserData[n].end.x;
            pnts[7].y = NuLgtLaserData[n].end.y;
            pnts[7].z = NuLgtLaserData[n].end.z;
            pnts[7].w = 1.0f;
        }
        NuVec4MtxTransformH(&pnts[4], &pnts[6], &vpcsmtx);
        rhw = 1.0f / pnts[4].w;
        NuVec4ScaleXYZVU0(&pnts[4], &pnts[4], rhw);
        NuVec4MtxTransformH(&pnts[5], &pnts[7], &vpcsmtx);
        NuVec4ScaleXYZVU0(&pnts[5], &pnts[5], 1.0f / pnts[5].w);
        if (pnts[4].x < -1.0f && pnts[5].x < -1.0f) {
            continue;
        }
        if (pnts[4].x > 1.0f && pnts[5].x > 1.0f) {
            continue;
        }
        if (pnts[4].y < -1.0f && pnts[5].y < -1.0f) {
            continue;
        }
        if (pnts[4].y > 1.0f && pnts[5].y > 1.0f) {
            continue;
        }
        norm.x = (pnts[5].y - pnts[4].y) * aspect;
        norm.y = (pnts[4].x - pnts[5].x);
        norm.z = 0.0f;
        NuVecNorm(&norm, &norm);
        norm.x = norm.x * NuLgtLaserData[n].sizew * aspect;
        norm.y = norm.y * NuLgtLaserData[n].sizew;
        pnts[7].x -= pnts[6].x;
        pnts[7].y -= pnts[6].y;
        pnts[7].z -= pnts[6].z;
        pnts[7].w -= pnts[6].w;

        veclen = NuFsqrt(((pnts[7].y * pnts[7].y) + (pnts[7].x * pnts[7].x)) + (pnts[7].z * pnts[7].z));
        if (!(veclen > 0.0f)) {
            continue;
        }
        step = NuLgtLaserData[n].sizel / veclen;
        NuLgtSeed = NuLgtLaserData[n].seed;
        if (step > 1.0f) {
            step = 1.0f;
        }
        us[0] = us[2] = NuLgtArcMtl[0].U0;
        us[1] = us[3] = NuLgtArcMtl[0].U1;
        pnts[4].x = pnts[6].x;
        pnts[4].y = pnts[6].y;
        pnts[4].z = pnts[6].z;
        pnts[4].w = 1.0f;
        NuVec4MtxTransformH(&pnts[4], &pnts[4], &vpcsmtx);
        rhw = 1.0f / pnts[4].w;
        NuVec4ScaleXYZVU0(&pnts[4], &pnts[4], rhw);
        if (len < NuLgtLaserData[n].enddist) {
            if (len < 0.0f) {
                rhw = rhw * NuLgtLaserData[n].endw;
            } else {
                rhw = (((rhw * NuLgtLaserData[n].endw) - rhw) * ((NuLgtLaserData[n].enddist - len) / NuLgtLaserData[n].enddist)) + rhw;
            }
        }
        norm2.x = norm.x * rhw;
        norm2.y = norm.y * rhw;
        pnts[1].z = pnts[4].z;
        pnts[3].z = pnts[4].z;
        pnts[1].x = pnts[4].x - norm2.x;
        pnts[1].y = pnts[4].y - norm2.y;
        pnts[3].x = pnts[4].x + norm2.x;
        pnts[3].y = pnts[4].y + norm2.y;
        cr[0] = cr[1] = r;
        cg[0] = cg[1] = g;
        cb[0] = cb[1] = b;
        ca[0] = ca[1] = a;
        len -= NuLgtLaserData[n].sizel;
        lp = 0.0f;
        lpmax = 1.0f - (step * 1.5f);
        while (lp < 1.0f) {
            if (lp + step >= 1.0f) {
                if (NuLgtLaserData[n].fade) {
                    ca[1] = 0;
                }
                pnts[5].x = pnts[7].x + pnts[6].x;
                pnts[5].y = pnts[6].y + pnts[7].y;
                pnts[5].z = pnts[7].z + pnts[6].z;
                us[0] = us[2] = ((1.0f - lp) / step * (NuLgtArcMtl[0].U0 - NuLgtArcMtl[0].U1)) + NuLgtArcMtl[0].U1;
            } else {
                if (NuLgtLaserData[n].fade) {
                    ca[1] = (int)((1.0f - lp - step) * a);
                }
                pnts[5].x = ((lp + step) * pnts[7].x) + pnts[6].x;
                pnts[5].y = ((lp + step) * pnts[7].y) + pnts[6].y;
                pnts[5].z = (pnts[7].z * (lp + step)) + pnts[6].z;
            }
            pnts[5].w = 1.0f;
            NuVec4MtxTransformH(&pnts[5], &pnts[5], &vpcsmtx);
            nrhw = 1.0f / pnts[5].w;
            NuVec4ScaleXYZVU0(&pnts[5], &pnts[5], nrhw);
            if (len < NuLgtLaserData[n].enddist) {
                if (!(len < 0.0f)) {
                    nrhw =
                        (((nrhw * NuLgtLaserData[n].endw) - nrhw) * ((NuLgtLaserData[n].enddist - len) / NuLgtLaserData[n].enddist)) + nrhw;
                } else {
                    nrhw = nrhw * NuLgtLaserData[n].endw;
                }
            }
            if (lp < lpmax && NuLgtLaserData[n].seed != 0) {
                NuLgtSeed = ((NuLgtSeed * 0x24cd) + 1) & 0xffff;
                wob = (float)((NuLgtSeed & 0xff) - 0x80) * NuLgtLaserData[n].sizewab * nrhw;
                wx = wob * norm.x;
                wy = wob * norm.y;
            } else {
                wx = 0.0f;
                wy = 0.0f;
            }
            norm2.x = norm.x * nrhw;
            norm2.y = norm.y * nrhw;
            pnts[0].z = pnts[5].z;
            pnts[2].z = pnts[5].z;
            pnts[0].x = pnts[5].x - norm2.x + wx;
            pnts[0].y = pnts[5].y - norm2.y + wy;
            pnts[2].x = wx + pnts[5].x + norm2.x;
            pnts[2].y = wy + pnts[5].y + norm2.y;
            NuRndrPushCoordMode(1);
            FUN_0054f470(1, 7, NuLgtArcMtl[0].Mtl);
            for (id = 0; 4 > id; id++) {
                NuRndrVtxCol2d((((((ca[1 - (id & 1)] << 8) | (cb[1 - (id & 1)] & 0xff)) << 8) | (cg[1 - (id & 1)] & 0xff)) << 8) |
                               (cr[1 - (id & 1)] & 0xff));
                NuRndrVtxUV2d(us[id], vs[id]);
                NuRndrAddVtx2dZ(pnts[id].x, pnts[id].y * -1.0f, pnts[id].z);
            }
            NuRndrEnd2d();
            NuRndrPopCoordMode();
            pnts[1].x = pnts[0].x;
            pnts[1].y = pnts[0].y;
            pnts[1].z = pnts[0].z;
            pnts[3].x = pnts[2].x;
            pnts[3].y = pnts[2].y;
            pnts[3].z = pnts[2].z;
            ca[0] = ca[1];
            lp = lp + step;
            len -= NuLgtLaserData[n].sizel;
        }
    }
    NuLgtSeed = keepseed;
    NuLgtLaserOldCnt = NuLgtLaserCnt;
    NuLgtLaserCnt = 0;
    NuScratchRelease();
}

void NuLgtSetArcMat(NUMTL *material, float u0, float v0, float u1, float v1) {
    NuLgtSetArcMatEx(0, material, u0, v0, u1, v1);
}

void NuLgtArcLaser(int type, NUVEC *start, NUVEC *target, NUVEC *lasdir, float sizew, float sizel, float sizewob, float arcsize,
                   unsigned int col) {
    NuLgtArcLaserEx(type, start, target, lasdir, sizew, sizel, sizewob, arcsize, col, 0);
}

void Unk_0056f7d0(void) {
    NuError("Redundant function called");
}

extern i32 g_unk03388074;
extern i32 g_unk03388078;

void Unk_0056f7e0(void) {
    g_unk03388074 = 0;
    g_unk03388078 = 0;
}

static int water_reset;

void NuWaterReset(void) {
    water_reset = 1;
    g_unk03388078 = 0;
}

/* How far the waves move for each frame, and where they are. */
static float water_rate = 0.26666668f;

static float water_phase = 0.7f;

static NUMTL *water_mtl;

static int water_frame;

/* Makes the waves of water drawn with mtl, once a frame. */
void FUN_0056f810(float a, float b, NUMTL *mtl) {
    NUMTX m;
    NUVEC scale = {0.5f, 0.5f, 0.5f};
    int seed;
    float size;
    int i;

    if (water_mtl == NULL) {
        water_mtl = mtl;
    }
    if (water_frame != pc_render_flags) {
        water_phase += water_rate * mtl->power;
    }
    if (water_mtl == mtl && water_frame == pc_render_flags) {
        return;
    }
    water_frame = pc_render_flags;
    water_mtl = mtl;
    NuMtxInvR(&m, &global_camera.mtx);
    NuMtxScale(&m, &scale);
    m._03 = m._13 = m._23 = 0.0f;
    seed = 0x11;
    size = a * mtl->unknown_6c;
    NuRandFloatSeeded(&seed);
    for (i = 0; i < 32; i++) {
        NUVEC p;
        NUVEC tp;

        p.x =
            NU_SIN_LUT_F(((NuRandFloatSeeded(&seed) * 0.4f + 0.8f) * water_phase + NuRandFloatSeeded(&seed) * 6.283f) * 10430.378f) * size;
        p.y = 0.0f;

        p.z =
            NU_SIN_LUT_F(((NuRandFloatSeeded(&seed) * 0.4f + 0.7f) * water_phase + NuRandFloatSeeded(&seed) * 6.283f) * 10430.378f) * size;
        NuVecMtxTransformH(&tp, &p, &m);
        water_table[i].x = tp.x;
        water_table[i].y = tp.y;
        water_table[i].z = 1.0f;
        water_table[i].w = p.x;
    }
}

void NuWaterReleaseForReset(void) {
    if (nuwater_rt != NULL) {
        nuwater_rt->lpVtbl->Release(nuwater_rt);
        nuwater_rt = NULL;
    }
}

/* Gives the effect the waves, and a second stream with the number of each vertex's wave, made from
 * where the vertex is. */
void FUN_0056fa10(NUMTL *mtl, NUGEOM *geom, NUWATEREFFECT *effect) {
    NUWATERVTX *vtxdata;
    float *wavedata;
    NUWATERVTX *vtx;
    float *wave;
    int i;
    int seed;

    effect->lpVtbl->SetVectorArray(effect, "mtxWaterTable", water_table, 32);
    if (nuwater_rt == NULL) {
        d3dCreateVertexBuffer(0x17700, 0x208, 0, 0, &nuwater_rt);
    }
    d3dVBLock(geom->prim->vtxcount * sizeof(NUWATERVTX), geom->nverts * sizeof(NUWATERVTX), &vtxdata, 0, (void *)geom->vb[0]);
    d3dVBLock(0, 0, &wavedata, 0x2000, nuwater_rt);
    wave = wavedata;
    vtx = vtxdata;
    for (i = 0; i < geom->nverts; i++) {
        NUVEC *pos = &vtx[i].pos;
        float x = pos->x;
        float z = pos->z;
        unsigned int ix = (unsigned int)x;
        unsigned int iz = (unsigned int)z;

        seed = ((iz << 2 ^ ix) << 3) ^ (iz * ix);
        wave[i] = (float)(((int)(NuRandFloatSeeded(&seed) * 1.5f + z) + (int)(NuRandFloatSeeded(&seed) * 1.5f + x)) & 0x1f);
    }
    d3dVBUnlock((void *)geom->vb[0]);
    d3dVBUnlock(nuwater_rt);
    if (geom->tangent_type == 0x400 || geom->tangent_type == 0x480) {
        d3dSetStreamSource(2, nuwater_rt, 0, 4);
    } else {
        d3dSetStreamSource(1, nuwater_rt, 0, 4);
    }
}

void Unk_0056fbb0(void) {
    NuError("Redundant function called");
}

void NuWaterSpeed(float speed) {
    water_rate = speed * 0.06666667f;
}

void Unk_0056fbe0(void) {
    NuError("Redundant function called");
}

void NuWaterInit(void) {
}

void NuLightMatInit(void) {
    NuLightAddMat = NuMtlCreate(1);
    NuLightAddMat->diffuse.r = 1.0f;
    NuLightAddMat->diffuse.g = 1.0f;
    NuLightAddMat->diffuse.b = 1.0f;
    NuLightAddMat->attrib.cull = 2;
    NuLightAddMat->attrib.zmode = 1;
    NuLightAddMat->alpha = 0.999f;
    NuLightAddMat->attrib.alpha = 1;
    NuLightAddMat->attrib.afail = 1;
    NuLightAddMat->attrib.utc = 1;
    NuLightAddMat->attrib.vtc = 1;
    NuLightAddMat->attrib.lighting = 2;
    NuLightAddMat->tid = 0;
    NuLightAddMat->sort_pri = 0x100;
    NuMtlUpdate(NuLightAddMat);
    NuLightAddMat2 = NuMtlCreate(1);
    NuLightAddMat2->diffuse.r = 1.0f;
    NuLightAddMat2->diffuse.g = 1.0f;
    NuLightAddMat2->diffuse.b = 1.0f;
    NuLightAddMat2->attrib.cull = 2;
    NuLightAddMat2->attrib.zmode = 1;
    NuLightAddMat2->alpha = 0.999f;
    NuLightAddMat2->attrib.alpha = 2;
    NuLightAddMat2->attrib.afail = 1;
    NuLightAddMat2->attrib.utc = 1;
    NuLightAddMat2->attrib.vtc = 1;
    NuLightAddMat2->attrib.lighting = 2;
    NuLightAddMat2->tid = 0;
    NuLightAddMat2->sort_pri = 0x100;
    NuMtlUpdate(NuLightAddMat2);
}

/* Links the eight light slots into the free list. */
void NuLightInit(void) {
    int i;

    g_unk03387e48 = 0;
    nulight_nfree = 8;
    memset(lights, 0, sizeof(lights));
    for (i = 0; i < 8; i++) {
        lights[i].last = i - 1;
        lights[i].next = i + 1;
    }
    lights[7].next = -1;
    nulight_free = 0;
    nulight_used = -1;
    g_unk03387e44 = 1;
    NuLgtArcLaserCnt = 0;
    NuLgtArcLaserOldCnt = 0;
}

void Unk_0056fc00(void) {
}

void Unk_0056fc10(void) {
    NuError("Redundant function called");
}

void Unk_0056fc20(void) {
}

void Unk_0056fc30(void) {
}

void Unk_0056fc40(void) {
}
