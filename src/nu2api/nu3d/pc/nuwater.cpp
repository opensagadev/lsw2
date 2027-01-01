// from matohero src/nu2api/nu3d/pc/nulight.c
#include "common.h"

#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nu3d/d3dx9_api.h"
extern "C" {
#include "nu2api/nu3d/nulight.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvec4.h"
#include "nu2api/numath/nuvu0.h"

    extern int pc_render_flags;

    float NuRandFloatSeeded(int *seed);
}

/* A vertex of the water's geometry. */
typedef struct nuwatervtx_s {
    NUVEC pos;
    int unknown_0c[6];
} NUWATERVTX;

static IDirect3DVertexBuffer9 *nuwater_rt;

static NUVEC4 water_table[32];

void NuWaterTerminate(void) {
    NuError("Redundant function called");
}

extern "C" i32 g_unk03388074;
extern "C" i32 g_unk03388078;

extern "C" void Unk_0056f7e0(void) {
    g_unk03388074 = 0;
    g_unk03388078 = 0;
}

static int water_reset;

extern "C" void NuWaterReset(void) {
    water_reset = 1;
    g_unk03388078 = 0;
}

/* How far the waves move for each frame, and where they are. */
static float water_rate = 0.26666668f;

static float water_phase = 0.7f;

static NUMTL *water_mtl;

static int water_frame;

/* Makes the waves of water drawn with mtl, once a frame. */
extern "C" void FUN_0056f810(float a, float b, NUMTL *mtl) {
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

extern "C" void NuWaterReleaseForReset(void) {
    if (nuwater_rt != NULL) {
        nuwater_rt->Release();
        nuwater_rt = NULL;
    }
}

/* Gives the effect the waves, and a second stream with the number of each vertex's wave, made from
 * where the vertex is. */
extern "C" void FUN_0056fa10(NUMTL *mtl, NUGEOM *geom, ID3DXEffect *effect) {
    NUWATERVTX *vtxdata;
    float *wavedata;
    NUWATERVTX *vtx;
    float *wave;
    int i;
    int seed;

    effect->SetVectorArray("mtxWaterTable", (D3DXVECTOR4 *)water_table, 32);
    if (nuwater_rt == NULL) {
        d3dCreateVertexBuffer(0x17700, 0x208, 0, 0, (void **)&nuwater_rt);
    }
    d3dVBLock(geom->prim->vtxcount * sizeof(NUWATERVTX), geom->nverts * sizeof(NUWATERVTX), (void **)&vtxdata, 0,
              (IDirect3DVertexBuffer9 *)geom->vb[0]);
    d3dVBLock(0, 0, (void **)&wavedata, 0x2000, nuwater_rt);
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
    d3dVBUnlock((IDirect3DVertexBuffer9 *)geom->vb[0]);
    d3dVBUnlock(nuwater_rt);
    if (geom->tangent_type == 0x400 || geom->tangent_type == 0x480) {
        d3dSetStreamSource(2, nuwater_rt, 0, 4);
    } else {
        d3dSetStreamSource(1, nuwater_rt, 0, 4);
    }
}

void NuWaterRndrStreamCallback(NUMTL *mtl, RNDRSTREAM *stream, int unknown) {
    NuError("Redundant function called");
}

extern "C" void NuWaterSpeed(float speed) {
    water_rate = speed * 0.06666667f;
}

extern "C" void NuWaterOverride(void) {
    NuError("Redundant function called");
}

extern "C" void NuWaterInit(void) {
}

void NuWaterRender(void) {
}

extern "C" void Unk_0056fc10(void) {
    NuError("Redundant function called");
}

extern "C" void Unk_0056fc20(void) {
}

extern "C" void Unk_0056fc30(void) {
}

extern "C" void Unk_0056fc40(void) {
}
