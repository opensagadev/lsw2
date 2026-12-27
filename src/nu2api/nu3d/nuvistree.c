// from saga-pc src/nu2api/nu3d_includes.cpp
#include "nu2api/nu3d/nucamera.h"

#define VISIBILITY_ALTERNATE_WIDTH zxs
extern int TreeInitialised;
void VisibilityZeroMatrix(NUMTX *matrix);
extern NUMTX VisibilityPrimaryPlaneMatrix;
extern NUMTX VisibilityAlternatePlaneMatrix;

void VisibilityTreeInitialise(void) {
    float near_distance = global_camera.nearclip;
    float near_squared;
    TreeInitialised = 1;
    near_squared = near_distance * near_distance;
    {
        float horizontal;
        float vertical;
        float squared;
        float inverse_horizontal;
        float inverse_vertical;
        horizontal = zx * near_distance;
        vertical = near_distance * zy;
        squared = horizontal * horizontal + near_squared;
        inverse_horizontal = 1.0f / NuFsqrt(squared);
        squared = vertical * vertical + near_squared;
        inverse_vertical = 1.0f / NuFsqrt(squared);
        VisibilityZeroMatrix(&VisibilityPrimaryPlaneMatrix);
        VisibilityPrimaryPlaneMatrix._00 = -near_distance * inverse_horizontal;
        VisibilityPrimaryPlaneMatrix._20 = -horizontal * inverse_horizontal;
        VisibilityPrimaryPlaneMatrix._01 = -VisibilityPrimaryPlaneMatrix._00;
        VisibilityPrimaryPlaneMatrix._21 = VisibilityPrimaryPlaneMatrix._20;
        VisibilityPrimaryPlaneMatrix._12 = near_distance * inverse_vertical;
        VisibilityPrimaryPlaneMatrix._22 = -vertical * inverse_vertical;
        VisibilityPrimaryPlaneMatrix._13 = -VisibilityPrimaryPlaneMatrix._12;
        VisibilityPrimaryPlaneMatrix._23 = VisibilityPrimaryPlaneMatrix._22;
    }
    {
        float horizontal;
        float vertical;
        float squared;
        float inverse_horizontal;
        float inverse_vertical;
        horizontal = VISIBILITY_ALTERNATE_WIDTH * near_distance;
        vertical = near_distance * zys;
        squared = horizontal * horizontal + near_squared;
        inverse_horizontal = 1.0f / NuFsqrt(squared);
        squared = vertical * vertical + near_squared;
        inverse_vertical = 1.0f / NuFsqrt(squared);
        VisibilityZeroMatrix(&VisibilityAlternatePlaneMatrix);
        VisibilityAlternatePlaneMatrix._00 = -near_distance * inverse_horizontal;
        VisibilityAlternatePlaneMatrix._20 = -horizontal * inverse_horizontal;
        VisibilityAlternatePlaneMatrix._01 = -VisibilityAlternatePlaneMatrix._00;
        VisibilityAlternatePlaneMatrix._21 = VisibilityAlternatePlaneMatrix._20;
        VisibilityAlternatePlaneMatrix._12 = near_distance * inverse_vertical;
        VisibilityAlternatePlaneMatrix._22 = -vertical * inverse_vertical;
        VisibilityAlternatePlaneMatrix._13 = -VisibilityAlternatePlaneMatrix._12;
        VisibilityAlternatePlaneMatrix._23 = VisibilityAlternatePlaneMatrix._22;
    }
}

int VisibilityFloor(float value) {
    int integer = (int)value;
    return (float)integer > value ? integer - 1 : integer;
}
