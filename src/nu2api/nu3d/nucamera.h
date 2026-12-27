#ifndef NUCAMERA_H
#define NUCAMERA_H

#include "nu2api/numath/numath.h"
#include "nu2api/numath/nuvu0.h"

typedef struct nucamera_s {
    NUMTX mtx;
    float fov;
    float aspect;
    float nearclip;
    float farclip;
    float cnearclip; /* overrides nearclip for the clip matrices when non-zero */
    float cfarclip;  /* likewise farclip */
    float portalnearclip;
    NUVEC scale;
} NUCAMERA;

typedef enum nucamfxmode_s { NUCAMFX_NONE = 0, NUCAMFX_REFLECT = 1, NUCAMFX_REFRACT = 2 } NUCAMFX;

typedef struct nureflect_s {
    float distortion;
    NUMTX mtx;
    NUMTX uvmtx;
} NUREFLECT;

/* World-space clip planes, one per column (built by NuCameraBuildClipPlanes). */
typedef struct nuclipplanes_s {
    _VUMTX FrustrumPlanes;
    _VUMTX ScissorPlanes;
    _VUMTX NearFarPlanes;
    _VUVEC NearPlane;
    _VUMTX AbsFrustrumPlanes;
    _VUMTX AbsScissorPlanes;
} NUCLIPPLANES;

/* A camera's own clip matrix (NuCameraCalcClipMtx). */
typedef struct nucamclip_s {
    NUMTX clip;
    NUMTX proj;
    int flags; /* 1: proj is set */
    float farclip;
    float nearclip;
    float xscale;
    float yscale;
} NUCAMCLIP;

/* Outcodes of a point against the frustum (or the scissor region) in view space. */
#define NUCAMERA_OUT_LEFT 0x01
#define NUCAMERA_OUT_RIGHT 0x02
#define NUCAMERA_OUT_BOTTOM 0x04
#define NUCAMERA_OUT_TOP 0x08
#define NUCAMERA_OUT_FAR 0x10
#define NUCAMERA_OUT_NEAR 0x20

extern NUCAMFX camfx;

extern NUVEC cam_axes;
extern NUMTX vmtx;          /* view */
extern NUMTX pmtx;          /* projection */
extern NUMTX cmtx;          /* clipping */
extern NUMTX smtx;          /* scaling */
extern NUMTX vpmtx;         /* view * projection */
extern NUMTX vpc_sci_mtx;   /* view * projection * clipping, scissor */
extern NUMTX vpc_vport_mtx; /* view * projection * clipping, viewport */
extern NUMTX pc_vport_mtx;
extern NUMTX vpsmtx;
extern NUMTX psmtx;
extern NUMTX clip_planes;
extern float nucamera_farclip_hack;
extern int prev_lock;
extern int num_cameras_allocated;
extern NUCAMERA global_camera;
extern NUCAMERA *pNuCam;
float NuCameraFocalLenToFOV(float focal_length);
extern NUREFLECT global_reflect;
extern float zx;
extern float zy;
extern float zxs;
extern float zys;
extern NUCLIPPLANES ClipPlanes;
extern NUCAMERA cam_copy;
extern NUCAMERA locked_camera;

NUCAMERA *NuCameraCreate(void);
void NuCameraDestroy(NUCAMERA *camera);
void NuCameraSetVPortClipMtx(NUMTX *vcmtx, NUMTX *vmtx, NUCAMERA *cam, int fast);
void NuCameraSetScissorClipMtx(NUMTX *vcmtx, NUMTX *vmtx, NUCAMERA *cam, int fast);
void NuCameraBuildClipPlanes(void);

void NuCameraSetProjectionMtx(NUMTX *mtx, float fFOV, float fAspect, float fNearPlane, float fFarPlane);
void NuCameraSet(NUCAMERA *camera);
void NuCameraSetEx(NUCAMERA *camera, int fast);
void NuCameraGet(NUCAMERA *camera);
NUCAMERA *NuCameraGetCam(void);
NUMTX *NuCameraGetMtx(void);
NUMTX *NuCameraGetViewMtx(void);
NUMTX *NuCameraGetProjectionMtx(void);
NUMTX *NuCameraGetVPCSMtx(void);
NUMTX *NuCameraGetVPCMtx(void);
NUMTX *NuCameraGetVPMtx(void);
void NuCameraGetClipMtx(NUMTX *vport, NUMTX *sci);
void NuCameraRayCast(NUVEC *p, float x, float y);
void NuCameraTransformScreenClip(NUVEC *dest, NUVEC *src, int n, NUMTX *w);
void NuCameraTransformScreen(NUVEC *dest, NUVEC *src, int n, NUMTX *w);

typedef struct nucamstate_s {
    NUCAMERA camera;
    NUMTX vmtx;
    NUMTX pmtx;
    NUMTX smtx;
    NUMTX vpmtx;
    NUMTX vpc_sci_mtx;
    NUMTX vpc_vport_mtx;
    NUMTX pc_vport_mtx;
    NUMTX vpsmtx;
    NUMTX psmtx;
    NUCAMFX camfx;
    float zx;
    float zy;
    float zxs;
    float zys;
    NUCLIPPLANES planes;
} NUCAMSTATE;

extern NUCAMSTATE cam_states[16];
extern int cam_state_count;
int NuCameraClipTestExtentsGeneric(NUVEC *min, NUVEC *max, NUMTX *wm, float farclip, int flags, float *min_z);
int NuCameraClipTestExtents(NUVEC *min, NUVEC *max, NUMTX *wm, float farclip, int clip_to_screen);
void NuCameraRestoreState(int handle);
NUMTX *FUN_005556e0(void);
NUMTX *NuCameraGetClippingMtx(void);
int NuCameraClipTestExtentsDefault(NUVEC *min, NUVEC *max);
void NuVecMtxTransformBlock(NUVEC *out, NUVEC *vectors, NUMTX *mtx, int count);
int NuCameraClipTestSphere(NUVEC *pnt, float radius, NUMTX *wm);
float NuCameraDistSqr(NUVEC *p);
int NuCameraClipTestExtentsAxisAligned(NUVEC4 *Pos, NUVEC4 *Extents, float FarClip);
void NuCameraUnlock(void);
void NuMtxCalcCheapFaceOn(NUMTX *mtx, NUVEC *pos);
void NuMtxCalcDebrisFaceOn(NUMTX *mtx);
void NuCameraRelock(void);
int NuCameraClipTestPoints(NUVEC *points, int count, NUMTX *world_matrix);
void NuCameraLookAt(NUMTX *camera, NUVEC *target);
void NuCameraSet2(NUMTX *mtx, float fov, float aspect, float nearclip, float farclip, float portalnearclip);
void NuCameraGet2(NUMTX *mtx, float *fov, float *aspect, float *nearclip, float *farclip, float *portalnearclip);
void NuCameraInitPushPopStack(void);
void NuCameraPush(void);
void NuCameraPop(void);
NUMTX *NuCameraGetCamMtx(NUMTX *mtx);
NUMTX *NuCameraGetProjMtx(NUMTX *mtx);
void NuMtxCalcFaceY(NUMTX *m, NUVEC *v);
void NuMtxCalcFaceOn(NUMTX *m, NUVEC *v);

#endif
