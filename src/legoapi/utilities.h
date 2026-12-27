// from saga-pc src/legoapi/utilities.cpp
#ifndef UTILITIES_H
#define UTILITIES_H

#include "common.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/numath.h"

struct GameObject_s;

#ifdef __cplusplus
extern "C" {
#endif

    extern NUVEC v000;
    extern NUVEC v010;
    /* What FindAnglesZX and FindAnglesXY found. */
    extern u16 temp_xrot;
    extern u16 temp_yrot;
    extern u16 temp_zrot;
    extern int i_temp_xrot; /* the first angle of FindAnglesXY before it is cut to 16 bits */
    extern NUVEC v001;
    extern struct nunrand_s GAMERAND;

    int qrand(void);
    int RotDiff(u16 current, u16 target);
    u16 SeekRot(u16 current, u16 target, float rate);
    void FindAnglesXY(NUVEC *direction, u16 *x_rotation, u16 *y_rotation);
    void CalculateInterceptVector(NUVEC *origin, NUVEC *target, NUVEC *velocity, float speed, NUVEC *direction, NUVEC *intercept);
    void GetRotationAngles(NUVEC *direction, u16 *x_rotation, u16 *y_rotation);
    float SeekLinearF(float current, float target, float step);
    void VecRotateAxis(NUVEC *vector, u16 angle, NUVEC *axis);
    u16 TurnRot(u16 current, u16 target, int speed);
    void SeekVec(NUVEC *result, NUVEC *current, NUVEC *target, float rate);
    char *GetObjShadowName(char *shadow_name, char *name, char *suffix);
    void SetAnimFrame(NUHSPECIAL *special, float frame);
    float GameShadow(struct GameObject_s *object, NUVEC *position, float probe, int mask);
    void FindAnglesZX(NUVEC *normal, u16 *x_rotation, u16 *z_rotation);
    float SeekValF(float current, float target, float rate);

    int SphereSphereOverlapScaleY(NUVEC *position_a, float radius_a, float y_radius_a, NUVEC *position_b, float radius_b, float y_radius_b);
    int LineIntersectSphere(NUVEC *origin, NUVEC *direction, NUVEC *center, float radius_squared, float *distance_squared);
#ifdef __cplusplus
}
#endif

#endif
