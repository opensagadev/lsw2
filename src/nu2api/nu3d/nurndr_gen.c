// from matohero src/nu2api/nu3d/nurndr_gen.c
#include "nu2api/nu3d/nurndr.h"

#include "nu2api/nucore/folded.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nutrig.h"

int NuRndr_ShadowScene;

NUCAMERAMOTIONBLURPARAMETERS NuRndr_cameraMotionBlur;

NUDOFPARAMETERS NuRndr_depthOfField;

float global_windscale = 1.0f;

float global_windspeed = 1.0f;

unsigned int global_frame_count;

/* Sine and cosine of an angle in radians through NuTrigTable (65536 units a turn). */
#define WIND_SIN(x) NuTrigTable[((int)((x) * 10430.378f) >> 1) & 0x7fff]
#define WIND_COS(x) NuTrigTable[((0x4000 - (int)((x) * -10430.378f)) >> 1) & 0x7fff]

#include "nu2api/numath/numath.h"
extern NUVEC NuRndrDebBase;
extern NUVEC NuRndrDebRange;
extern NUVEC NuRndrDebRangeInv;

void NuRndrSetDebrisRange(NUVEC *base, NUVEC *range) {
    NuRndrDebBase = *base;
    NuRndrDebRange = *range;
    NuRndrDebRangeInv.x = 1.0f / NuRndrDebRange.x;
    NuRndrDebRangeInv.y = 1.0f / NuRndrDebRange.y;
    NuRndrDebRangeInv.z = 1.0f / NuRndrDebRange.z;
}

#include "nu2api/numath/numtx.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/nu3d/nugscn.h"

void NuRndrSphereTRS(NUVEC *translation, struct NUANGVEC *rotation, NUVEC *scale, int colour, int segments, NUMTL *material) {
    NUMTX matrix;
    if (rotation != NULL) {
        NuMtxSetRotateXYZ(&matrix, rotation);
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

#include "nu2api/numath/nuvec.h"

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

void NuCameraMotionBlurEffect(NUMTX *viewProj, NUMTX *preViewProj, float timeElapsed, float shutterSpeed, float threshold) {
    NuRndr_cameraMotionBlur.applyMotion = 1;
    NuRndr_cameraMotionBlur.viewProj = *viewProj;
    NuRndr_cameraMotionBlur.preViewProj = *preViewProj;
    NuRndr_cameraMotionBlur.timeElapsed = timeElapsed;
    NuRndr_cameraMotionBlur.shutterSpeed = shutterSpeed;
    NuRndr_cameraMotionBlur.threshold = threshold;
}

void NuDynamicLightingRenderShadows(void) {
    NuRndr_ShadowScene = 1;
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
