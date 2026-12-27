// from matohero src/nu2api/numath/nuvec4.c
#include "nu2api/numath/nuvec4.h"

void NuVec4Scale(NUVEC4 *v, NUVEC4 *v0, float k) {
    v->x = v0->x * k;
    v->y = v0->y * k;
    v->z = v0->z * k;
    v->w = v0->w * k;
}

void NuVec4MtxTransform(NUVEC4 *v, NUVEC *v0, NUMTX *m0) {
    float y = m0->_01 * v0->x + m0->_11 * v0->y + m0->_21 * v0->z + m0->_31;
    float z = m0->_02 * v0->x + m0->_12 * v0->y + m0->_22 * v0->z + m0->_32;
    float w = m0->_03 * v0->x + m0->_13 * v0->y + m0->_23 * v0->z + m0->_33;

    v->x = m0->_00 * v0->x + m0->_10 * v0->y + m0->_20 * v0->z + m0->_30;
    v->y = y;
    v->z = z;
    v->w = w;
}
