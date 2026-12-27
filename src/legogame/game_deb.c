// from saga-pc src/legogame/game_deb.cpp
#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/nuvu0.h"

void FindAnglesXY(NUVEC *direction, unsigned short *x_rotation, unsigned short *y_rotation);
extern unsigned short temp_zrot;
extern unsigned short temp_yrot;

void BuildRippleMtx(NUMTX *matrix, NUVEC *normal, NUVEC *position, unsigned short unused_x, unsigned short unused_y) {
    FindAnglesXY(normal, NULL, NULL);
    NuMtxSetRotationX(matrix, temp_zrot);
    NuMtxRotateY(matrix, temp_yrot);
    NuMtxTranslate(matrix, position);
}
