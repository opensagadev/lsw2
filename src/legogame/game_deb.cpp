// from saga-pc src/legogame/game_deb.cpp
extern "C" {
#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/nuvu0.h"

    void FindAnglesXY(NUVEC *direction, u16 *x_rotation, u16 *y_rotation);
    extern u16 temp_zrot;
    extern u16 temp_yrot;

    void BuildRippleMtx(NUMTX *matrix, NUVEC *normal, NUVEC *position, u16 unused_x, u16 unused_y) {
        FindAnglesXY(normal, NULL, NULL);
        NuMtxSetRotationX(matrix, temp_zrot);
        NuMtxRotateY(matrix, temp_yrot);
        NuMtxTranslate(matrix, position);
    }
}
