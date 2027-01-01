// from matohero src/nu2api/nu3d/nurndr_gen.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nudlist.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nucore/folded.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/numath.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/nuvu0.h"
#include "nu2api/nu3d/nurndrstencil.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/ai/aisys/aisys.h"
#include "nu2api/nu3d/nuhgobj.h"
#include "nu2api/numath/nuvec4.h"

int NuRndr_ShadowScene;

/* What NuTextureBlendEffect asks for. */
struct {
    int enabled;
    int arg0;
    int arg1;
    NUVEC4 param;
} g_unk03898720;

int g_unk0389873c;

int g_unk03898770;

float g_unk03898774;

static int g_unk008f88a0;

static int g_unk008f88a4;

static int g_unk008f88a8;

static int g_unk008f88ac;

NUCAMERAMOTIONBLURPARAMETERS NuRndr_cameraMotionBlur;

NUDOFPARAMETERS NuRndr_depthOfField;

float global_windscale = 1.0f;

float global_windspeed = 1.0f;

unsigned int global_frame_count;

/* Sine and cosine of an angle in radians through NuTrigTable (65536 units a turn). */
#define WIND_SIN(x) NuTrigTable[((int)((x) * 10430.378f) >> 1) & 0x7fff]
#define WIND_COS(x) NuTrigTable[((0x4000 - (int)((x) * -10430.378f)) >> 1) & 0x7fff]

extern NUVEC NuRndrDebBase;
extern NUVEC NuRndrDebRange;
extern NUVEC NuRndrDebRangeInv;

/* A corner of the debris box, scaled to range, in the world. */
#define DEB_BOX_AXIS(c, mx, my, mz, mt) (cam_mtx.mx * c.x * range.x + cam_mtx.my * c.y * range.y + cam_mtx.mz * c.z * range.z + cam_mtx.mt)
#define DEB_BOX_POINT(p, c)                                                                                                                \
    p.x = DEB_BOX_AXIS(c, _00, _10, _20, _30);                                                                                             \
    p.y = DEB_BOX_AXIS(c, _01, _11, _21, _31);                                                                                             \
    p.z = DEB_BOX_AXIS(c, _02, _12, _22, _32)

/*H nu2api/nu3d/nucamera.h*/
int NuCameraClipTestExtents(NUVEC *min, NUVEC *max, NUMTX *wm, float farclip, int clip_to_screen);

void NuRndrSetDebrisRange(NUVEC *base, NUVEC *range) {
    NuRndrDebBase = *base;
    NuRndrDebRange = *range;
    NuRndrDebRangeInv.x = 1.0f / NuRndrDebRange.x;
    NuRndrDebRangeInv.y = 1.0f / NuRndrDebRange.y;
    NuRndrDebRangeInv.z = 1.0f / NuRndrDebRange.z;
}

/* Centres the debris range, size across, on the part of space in front of the camera (which is
 * kept while NuRndrDebLock is set). */
void NuRndrSetDebBox(NUVEC *size) {
    static NUMTX cam_mtx;
    static NUVEC box[8] = {{-0.2f, -0.2f, -0.05f}, {0.2f, -0.2f, -0.05f}, {-0.2f, 0.2f, -0.05f}, {0.2f, 0.2f, -0.05f},
                           {-0.5f, -0.5f, 0.8f},   {0.5f, -0.5f, 0.8f},   {-0.5f, 0.5f, 0.8f},   {0.5f, 0.5f, 0.8f}};
    NUVEC pts[8];
    NUVEC range;
    NUVEC min;
    NUVEC max;
    NUVEC base;
    int i;

    if (g_unk0389873c == 0) {
        cam_mtx = global_camera.mtx;
    }
    range = *size;
    max.x = min.x = DEB_BOX_AXIS(box[0], _00, _10, _20, _30);
    max.y = min.y = DEB_BOX_AXIS(box[0], _01, _11, _21, _31);
    max.z = min.z = DEB_BOX_AXIS(box[0], _02, _12, _22, _32);
    for (i = 1; i < 8; i++) {
        DEB_BOX_POINT(pts[i], box[i]);
        if (pts[i].x < min.x) {
            min.x = pts[i].x;
        }
        if (pts[i].y < min.y) {
            min.y = pts[i].y;
        }
        if (pts[i].z < min.z) {
            min.z = pts[i].z;
        }
        if (pts[i].x > max.x) {
            max.x = pts[i].x;
        }
        if (pts[i].y > max.y) {
            max.y = pts[i].y;
        }
        if (pts[i].z > max.z) {
            max.z = pts[i].z;
        }
    }
    base.x = (max.x + min.x) * 0.5f - range.x * 0.5f;
    base.y = (max.y + min.y) * 0.5f - range.y * 0.5f;
    base.z = (max.z + min.z) * 0.5f - range.z * 0.5f;
    NuRndrSetDebrisRange(&base, &range);
}

void NuRndrSphereTRS(NUVEC *translation, struct NUANGVEC *rotation, NUVEC *scale, int colour, int segments, NUMTL *material) {
    NUMTX matrix;
    if (rotation != NULL) {
        NuMtxSetRotateXYZ(&matrix, (NUANGVEC *)rotation);
    } else {
        matrix = numtx_identity;
    }
    if (translation != NULL) {
        NuMtxTranslate(&matrix, translation);
    }
    if (scale != NULL) {
        NuMtxPreScale(&matrix, scale);
    }
    NuRndrSphereMtx(&matrix, colour, segments, material);
}

void NuRndrAxisArrows(NUVEC *position, void *unused1, float length, NUMTL *material) {
    NUMTX matrix;
    NuMtxSetIdentity(&matrix);
    NuMtxTranslate(&matrix, position);
    NuRndrAxisArrowsMtx(&matrix, length, material);
}

void NuRndrSphere(NUVEC *pos, float radius, unsigned int col, float yscale) {
    int lp;
    int lp2;
    float tr;
    float tr2;
    float ty;
    float ty2;

    for (lp = 0; lp < 8; lp++) {
        if (lp < 4) {
            tr = radius * NU_SIN_LUT(lp * 0x1000);
        } else {
            tr = radius * NU_SIN_LUT((8 - lp) * 0x1000);
        }
        if (lp < 3) {
            ty = radius * NU_SIN_LUT((lp + 1) * 0x1000);
        } else {
            ty = radius * NU_SIN_LUT((7 - lp) * 0x1000);
        }
        tr2 = NuFsqrt(radius * radius - tr * tr) * yscale;
        ty2 = NuFsqrt(radius * radius - ty * ty) * yscale;
        if (lp > 4) {
            tr2 = -tr2;
        }
        if (lp > 3) {
            ty2 = -ty2;
        }
        tr2 += pos->y;
        ty2 += pos->y;
        for (lp2 = 0; lp2 < 0x10000; lp2 += 0x800) {
            NuRndrLine3dDbg(tr * NU_COS_LUT(lp2) + pos->x, tr2, tr * NU_SIN_LUT(lp2) + pos->z, ty * NU_COS_LUT(lp2) + pos->x, ty2,
                            ty * NU_SIN_LUT(lp2) + pos->z, col);
            NuRndrLine3dDbg(tr * NU_COS_LUT(lp2) + pos->x, tr2, tr * NU_SIN_LUT(lp2) + pos->z, tr * NU_COS_LUT(lp2 + 0x800) + pos->x, tr2,
                            tr * NU_SIN_LUT(lp2 + 0x800) + pos->z, col);
        }
    }
}

/* NuRndrSphere with step angle units between ring points. */
void NuRndrSphereEx(NUVEC *pos, float radius, unsigned int col, float yscale, int step) {
    int lp;
    int lp2;
    float tr;
    float tr2;
    float ty;
    float ty2;

    for (lp = 0; lp < 8; lp++) {
        if (lp < 4) {
            tr = radius * NU_SIN_LUT(lp * 0x1000);
        } else {
            tr = radius * NU_SIN_LUT((8 - lp) * 0x1000);
        }
        if (lp < 3) {
            ty = radius * NU_SIN_LUT((lp + 1) * 0x1000);
        } else {
            ty = radius * NU_SIN_LUT((7 - lp) * 0x1000);
        }
        tr2 = NuFsqrt(radius * radius - tr * tr) * yscale;
        ty2 = NuFsqrt(radius * radius - ty * ty) * yscale;
        if (lp > 4) {
            tr2 = -tr2;
        }
        if (lp > 3) {
            ty2 = -ty2;
        }
        tr2 += pos->y;
        ty2 += pos->y;
        for (lp2 = 0; lp2 < 0x10000; lp2 += step) {
            NuRndrLine3dDbg(tr * NU_COS_LUT(lp2) + pos->x, tr2, tr * NU_SIN_LUT(lp2) + pos->z, ty * NU_COS_LUT(lp2) + pos->x, ty2,
                            ty * NU_SIN_LUT(lp2) + pos->z, col);
            NuRndrLine3dDbg(tr * NU_COS_LUT(lp2) + pos->x, tr2, tr * NU_SIN_LUT(lp2) + pos->z, tr * NU_COS_LUT(lp2 + step) + pos->x, tr2,
                            tr * NU_SIN_LUT(lp2 + step) + pos->z, col);
        }
    }
}

int NuRndIsReflectionGobj(void) {
    return g_unk008f88a4;
}

int FUN_0054ea40(void) {
    return g_unk008f88ac;
}

void NuRndrStartReflectionRender(int reflection) {
    g_unk008f88a4 = 1;
    g_unk008f88ac = reflection;
}

void NuRndrEndReflectionRender(void) {
    g_unk008f88a4 = 0;
}

void NuRndrStartShadowReceiveRender(void) {
    g_unk008f88a8 = 1;
}

void NuRndrEndShadowReceiveRender(void) {
    g_unk008f88a8 = 0;
}

int NuRndIsShadowReceiveRenderGobj(void) {
    return g_unk008f88a8;
}

void NuRndrSetWind(float speed, float scale) {
    global_windspeed = speed;
    global_windscale = scale;
}

int NuRndrGlobalFrameCount(void) {
    return global_frame_count;
}

void NuRndrGlobalFrameCountPause(int pause) {
    g_unk008f88a0 = pause;
}

void NuRndrCalcRandEllipsePos(NUVEC4 *position, NUMTX *matrix, NUVEC *axes) {
    NUVEC random;
    float length;
    float scale;

    random.x = NuWindRand() - 32768.0f;
    random.y = NuWindRand() - 32768.0f;
    random.z = NuWindRand() - 32768.0f;
    length = random.x * random.x + random.y * random.y + random.z * random.z;
    scale = 1.0f / NuFsqrt(length);
    random.x *= scale;
    random.y *= scale;
    random.z *= scale;
    position->x = axes[1].x * random.x + axes[2].x * random.y + axes[3].x * random.z + axes[0].x;
    position->y = axes[1].y * random.x + axes[2].y * random.y + axes[3].y * random.z + axes[0].y;
    position->z = axes[1].z * random.x + axes[2].z * random.y + axes[3].z * random.z + axes[0].z;
    position->w = 1.0f;
    NuVec4MtxTransformH(position, position, matrix);
}

void NuRndrCalcRandCylinderPos(NUVEC4 *position, NUMTX *matrix, NUVEC *axes) {
    NUVEC random;
    float length;
    float scale;

    random.x = (NuWindRand() - 32768) * (1.0f / 32768.0f);
    random.y = NuWindRand() - 32768.0f;
    random.z = NuWindRand() - 32768.0f;
    length = random.y * random.y + random.z * random.z;
    scale = 1.0f / NuFsqrt(length);
    random.y *= scale;
    random.z *= scale;
    position->x = axes[1].x * random.x + axes[2].x * random.y + axes[3].x * random.z + axes[0].x;
    position->y = axes[1].y * random.x + axes[2].y * random.y + axes[3].y * random.z + axes[0].y;
    position->z = axes[1].z * random.x + axes[2].z * random.y + axes[3].z * random.z + axes[0].z;
    position->w = 1.0f;
    NuVec4MtxTransformH(position, position, matrix);
}

int NuHGobjRndrRandShadowSurfacePoints(NUHGOBJ *hierarchy, NUMTX *world, NUMTX *joints, int count, NUVEC *positions, int exclusion_mask) {
    static int g_unk00653f18 = 1;
    int i;
    NUHGOBJ *object;
    int total;
    NUSHADOWDATA *group;
    short counts[256];
    int index;
    NUMTX combined;
    NUVEC4 point;

    object = hierarchy;
    if (g_unk00653f18 == 0) {
        return 0;
    }
    if (NuCameraClipTestExtents(&object->min, &object->max, world, 0.0f, 0) == 0) {
        return 0;
    }
    group = object->shadow_data;
    if (group != NULL && object->shadowoff == 0) {
        total = 0;

        for (; group->joint != 255; ++group) {
            for (i = 0; i < group->nellipsoids; ++i) {
                if ((*(int *)&group->ellipsoids[i].centre.y & 1) == 0) {
                    ++total;
                }
            }
            for (i = 0; i < group->ncylinders; ++i) {
                if ((*(int *)&group->cylinders[i].centre.y & 1) == 0) {
                    ++total;
                }
            }
        }
        if (total == 0) {
            return 1;
        }

        for (i = 0; i < total; ++i) {
            counts[i] = 0;
        }
        for (i = 0; i < count; ++i) {
            ++counts[(NuWindRand() >> 8) % total];
        }
        index = 0;

        for (group = object->shadow_data; group->joint != 255; ++group) {
            int matrix_ready;

            if (count == 0) {
                continue;
            }
            matrix_ready = 0;
            for (i = 0; i < group->nellipsoids; ++i) {
                int j;

                if (exclusion_mask != 0 && (*(int *)&group->ellipsoids[i].centre.y & exclusion_mask) != 0) {
                    continue;
                }
                if (counts[index] != 0) {
                    if (matrix_ready == 0) {
                        NuMtxMulVU0(&combined, &joints[group->joint], world);
                        matrix_ready = 1;
                    }
                    for (j = 0; j < counts[index]; ++j) {
                        NuRndrCalcRandEllipsePos(&point, &combined, &group->ellipsoids[i].centre);
                        --count;
                        positions[count] = *(NUVEC *)&point;
                    }
                }
                ++index;
            }
            for (i = 0; i < group->ncylinders; ++i) {
                int j;

                if (exclusion_mask != 0 && (*(int *)&group->ellipsoids[i].centre.y & exclusion_mask) != 0) {
                    continue;
                }
                if (counts[index] != 0) {
                    if (matrix_ready == 0) {
                        NuMtxMulVU0(&combined, &joints[group->joint], world);
                        matrix_ready = 1;
                    }
                    for (j = 0; j < counts[index]; ++j) {
                        NuRndrCalcRandCylinderPos(&point, &combined, &group->cylinders[i].centre);
                        --count;
                        positions[count] = *(NUVEC *)&point;
                    }
                }
                ++index;
            }
        }
    }
    return 1;
}

void NuRndrAnglesZX(NUVEC *direction, NUVEC *angles) {
    NUVEC rotated;
    angles->x = NuAtan2D(direction->z, direction->y);
    NuVecRotateX(&rotated, direction, -(int)angles->x);
    angles->z = -(float)NuAtan2D(rotated.x, rotated.y);
}

void NuDepthOfFieldEffect(float aperture, float focalLength, float planeInFocus) {
    NuRndr_depthOfField.hasDepthOfField = 1;
    NuRndr_depthOfField.aperture = aperture;
    NuRndr_depthOfField.focalLength = focalLength;
    NuRndr_depthOfField.focalPlane = planeInFocus;
}

void FUN_0054f0c0(float nearplane, float farplane) {
    float focal;

    NuRndr_depthOfField.hasDepthOfField = 1;
    NuRndr_depthOfField.aperture = 1.0f;
    focal = nearplane + (farplane - nearplane) * (nearplane / (nearplane + farplane));
    NuRndr_depthOfField.focalLength = farplane * focal / ((farplane - focal) + farplane);
    NuRndr_depthOfField.focalPlane = focal;
}

void FUN_0054f110(float nearplane, float farplane, float aperture) {
    float focal;

    NuRndr_depthOfField.hasDepthOfField = 1;
    NuRndr_depthOfField.aperture = aperture;
    focal = nearplane + (farplane - nearplane) * (nearplane / (nearplane + farplane));
    NuRndr_depthOfField.focalLength = farplane * focal / ((farplane - focal) + farplane);
    NuRndr_depthOfField.focalPlane = focal;
}

void NuTextureBlendEffect(int arg0, int arg1, NUVEC4 *parameters) {
    g_unk03898720.enabled = 1;
    g_unk03898720.arg0 = arg0;
    g_unk03898720.arg1 = arg1;
    g_unk03898720.param = *parameters;
}

void NuCameraMotionBlurEffect(NUMTX *viewProj, NUMTX *preViewProj, float timeElapsed, float shutterSpeed, float threshold) {
    NuRndr_cameraMotionBlur.applyMotion = 1;
    NuRndr_cameraMotionBlur.viewProj = *viewProj;
    NuRndr_cameraMotionBlur.preViewProj = *preViewProj;
    NuRndr_cameraMotionBlur.timeElapsed = timeElapsed;
    NuRndr_cameraMotionBlur.shutterSpeed = shutterSpeed;
    NuRndr_cameraMotionBlur.threshold = threshold;
}

void NuBackbufferCopy(int texture_id) {
    g_unk03898770 = texture_id;
}

void NuDynamicLightingRenderShadows(void) {
    NuRndr_ShadowScene = 1;
}

void NuRndrSetSamplerBiasOffset(float offset) {
    g_unk03898774 = offset;
}

/* The wind's sideways push on an object: a sum of three waves per axis over the frame
 * count, phase-shifted by a random offset seeded with the object's wind speed. */
static void WindDirection(float *sx, float *sz, int wind_scale, int wind_speed) {
    unsigned int frame;
    float theta;
    float t1;
    float t2;
    float s1;
    float s2;
    float windscale;
    float windspeed;
    float offset;
    unsigned int seed;

    windscale = wind_scale * global_windscale * (1.0f / 65535.0f);
    windspeed = wind_speed * global_windspeed * (1.0f / 65535.0f);
    seed = wind_speed;
    offset = NuRandFloatSeeded(&seed) * 6.284f;
    frame = global_frame_count;
    theta = frame * windspeed + offset;
    t1 = WIND_COS(2.3f * theta) * 0.5f;
    t2 = WIND_COS(4.4f * theta) * 0.25f;
    s1 = WIND_SIN(theta * 2.1f) * 0.5f;
    s2 = WIND_SIN(4.2f * theta) * 0.25f;
    *sx = (WIND_SIN(theta) + s1 + s2) * windscale;
    *sz = (WIND_COS(theta * 1.1f) + t1 + t2) * windscale;
}

/* A special's draw matrix bent by the wind: its y axis leans along the x and z axes. */
void WindShear(NUMTX *windmtx, NUMTX *instmtx, int wind_scale, int wind_speed) {
    float sx;
    float sz;

    WindDirection(&sx, &sz, wind_scale, wind_speed);
    *windmtx = *instmtx;
    windmtx->_10 = instmtx->_10 + sx * instmtx->_00 + sz * instmtx->_20;
    windmtx->_11 = instmtx->_11 + sx * instmtx->_01 + sz * instmtx->_21;
    windmtx->_12 = instmtx->_12 + sx * instmtx->_02 + sz * instmtx->_22;
    windmtx->_13 = instmtx->_13 + sx * instmtx->_03 + sz * instmtx->_23;
}

void Unk_0054f440(void) {
}

void Unk_0054f450(void) {
}

void Unk_0054f460(void) {
}
