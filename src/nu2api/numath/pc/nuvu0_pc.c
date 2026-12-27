// from matohero src/nu2api/numath/pc/nuvu0_pc.c
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec4.h"
#include "nu2api/numath/nuvu0.h"

void NuVec4MtxRotateVU0(NUVEC4 *v, NUVEC4 *v0, NUMTX *m0) {
    float y = m0->_01 * v0->x + m0->_11 * v0->y + m0->_21 * v0->z;
    float z = m0->_02 * v0->x + m0->_12 * v0->y + m0->_22 * v0->z;

    v->x = m0->_00 * v0->x + m0->_10 * v0->y + m0->_20 * v0->z;
    v->y = y;
    v->z = z;
    v->w = v0->w;
}

void NuVecMtxTransform(NUVEC *v, NUVEC *v0, NUMTX *m0) {
    float y = m0->_01 * v0->x + m0->_11 * v0->y + m0->_21 * v0->z + m0->_31;
    float z = m0->_02 * v0->x + m0->_12 * v0->y + m0->_22 * v0->z + m0->_32;

    v->x = m0->_00 * v0->x + m0->_10 * v0->y + m0->_20 * v0->z + m0->_30;
    v->y = y;
    v->z = z;
}
