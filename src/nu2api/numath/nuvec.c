// from matohero src/nu2api/numath/nuvec.c
#include "nu2api/numath/nuvec.h"

#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/nuplane.h"

NUVEC nuvec_zero;

NUVEC nuvec_one = {1.0f, 1.0f, 1.0f};

NUVEC nuvec_minus_one = {-1.0f, -1.0f, -1.0f};

NUVEC nuvec_x = {1.0f, 0.0f, 0.0f};

NUVEC nuvec_y = {0.0f, 1.0f, 0.0f};
NUVEC nuvec_z = {0.0f, 0.0f, 1.0f};
NUVEC nuvec_half = {0.5f, 0.5f, 0.5f};

float NuVecMtxTransformH(NUVEC *v, NUVEC *v0, NUMTX *m0) {
    float w = NuFdiv(1.0f, ((m0->_23 * v0->z + m0->_13 * v0->y) + m0->_03 * v0->x) + m0->_33);
    float y = (((m0->_21 * v0->z + m0->_11 * v0->y) + m0->_01 * v0->x) + m0->_31) * w;
    float z = (((m0->_22 * v0->z + m0->_12 * v0->y) + m0->_02 * v0->x) + m0->_32) * w;

    v->x = (m0->_00 * v0->x + m0->_10 * v0->y + m0->_20 * v0->z + m0->_30) * w;
    v->y = y;
    v->z = z;
    return w;
}

void NuVecMtxRotate(NUVEC *v, NUVEC *v0, NUMTX *m0) {
    float y = m0->_01 * v0->x + m0->_11 * v0->y + m0->_21 * v0->z;
    float z = m0->_02 * v0->x + m0->_12 * v0->y + m0->_22 * v0->z;

    v->x = m0->_00 * v0->x + m0->_10 * v0->y + m0->_20 * v0->z;
    v->y = y;
    v->z = z;
}

void NuVecInvMtxTransform(NUVEC *v, NUVEC *v0, NUMTX *m0) {
    float x = v0->x - m0->_30;
    float y = v0->y - m0->_31;
    float z = v0->z - m0->_32;

    v->x = x * m0->_00 + y * m0->_01 + z * m0->_02;
    v->y = x * m0->_10 + y * m0->_11 + z * m0->_12;
    v->z = x * m0->_20 + y * m0->_21 + z * m0->_22;
}

void NuVecInvMtxRotate(NUVEC *v, NUVEC *v0, NUMTX *m0) {
    float y = m0->_10 * v0->x + m0->_11 * v0->y + v0->z * m0->_12;
    float z = m0->_20 * v0->x + m0->_21 * v0->y + v0->z * m0->_22;

    v->x = m0->_00 * v0->x + m0->_01 * v0->y + v0->z * m0->_02;
    v->y = y;
    v->z = z;
}

void NuVecRotateX(NUVEC *v, NUVEC *v0, NUANG a) {
    float c = NU_COS_LUT(a);
    float s = NU_SIN_LUT(a);
    float y = v0->y;
    float t;

    v->x = v0->x;
    v->y = y * c - v0->z * s;
    t = v0->z * c;
    v->z = y * s + t;
}

void NuVecRotateY(NUVEC *v, NUVEC *v0, NUANG a) {
    float c = NU_COS_LUT(a);
    float s = NU_SIN_LUT(a);
    float x = v0->x;

    v->x = x * c + v0->z * s;
    v->y = v0->y;
    v->z = v0->z * c - x * s;
}

void NuVecRotateZ(NUVEC *v, NUVEC *v0, NUANG a) {
    float c = NU_COS_LUT(a);
    float s = NU_SIN_LUT(a);
    float x = v0->x;
    float t;

    v->x = x * c - v0->y * s;
    t = v0->y * c;
    v->y = x * s + t;
    v->z = v0->z;
}

void NuVecRotateYValZ(NUVEC *out, float magnitude, NUANG angle) {
    float cosine = NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff];
    float sine = NuTrigTable[(angle >> 1) & 0x7fff];

    out->x = magnitude * sine;
    out->y = 0.0f;
    out->z = magnitude * cosine;
}

void NuVecNeg(NUVEC *out, NUVEC *vector) {
    out->x = -vector->x;
    out->y = -vector->y;
    out->z = -vector->z;
}

void NuVecAdd(NUVEC *v, NUVEC *v0, NUVEC *v1) {
    v->x = v0->x + v1->x;
    v->y = v0->y + v1->y;
    v->z = v0->z + v1->z;
}

__inline void NuVecSub(NUVEC *v, NUVEC *v0, NUVEC *v1) {
    v->x = v0->x - v1->x;
    v->y = v0->y - v1->y;
    v->z = v0->z - v1->z;
}

void NuVecScale(NUVEC *v, NUVEC *v0, float k) {
    v->x = v0->x * k;
    v->y = v0->y * k;
    v->z = v0->z * k;
}

void NuVecAddScale(NUVEC *v, NUVEC *v0, NUVEC *v1, float k) {
    v->x = v0->x + v1->x * k;
    v->y = v0->y + v1->y * k;
    v->z = v0->z + v1->z * k;
}

__inline void NuVecCross(NUVEC *v, NUVEC *v0, NUVEC *v1) {
    float y = (v0->z * v1->x) - (v0->x * v1->z);
    float z = (v0->x * v1->y) - (v0->y * v1->x);
    v->x = (v0->y * v1->z) - (v0->z * v1->y);
    v->y = y;
    v->z = z;
}

float NuVecDot(NUVEC *v0, NUVEC *v1) {
    return v0->x * v1->x + v0->y * v1->y + v0->z * v1->z;
}

void NuVecMax(NUVEC *v0, NUVEC *v1, NUVEC *v2) {
    if (v1->x > v2->x) {
        v0->x = v1->x;
    } else {
        v0->x = v2->x;
    }
    if (v1->y > v2->y) {
        v0->y = v1->y;
    } else {
        v0->y = v2->y;
    }
    if (v1->z > v2->z) {
        v0->z = v1->z;
    } else {
        v0->z = v2->z;
    }
}

void NuVecMin(NUVEC *v0, NUVEC *v1, NUVEC *v2) {
    if (v1->x < v2->x) {
        v0->x = v1->x;
    } else {
        v0->x = v2->x;
    }
    if (v1->y < v2->y) {
        v0->y = v1->y;
    } else {
        v0->y = v2->y;
    }
    if (v1->z < v2->z) {
        v0->z = v1->z;
    } else {
        v0->z = v2->z;
    }
}

__inline float NuVecMagSqr(NUVEC *v0) {
    return v0->x * v0->x + v0->y * v0->y + v0->z * v0->z;
}

float NuVecNorm(NUVEC *v, NUVEC *v0) {
    float len = NuFsqrt(NuVecMagSqr(v0));
    float leni;

    if (len > 0.0f) {
        leni = 1.0f / len;
    } else {
        leni = 0.0f;
    }

    v->x = leni * v0->x;
    v->y = leni * v0->y;
    v->z = leni * v0->z;
    return len;
}

/* The unit normal of the triangle p0, p1, p2. */
void NuVecSurfaceNormal(NUVEC *out, NUVEC *p0, NUVEC *p1, NUVEC *p2) {
    NUVEC edge0;
    NUVEC edge1;

    NuVecSub(&edge0, p0, p1);
    NuVecSub(&edge1, p0, p2);
    NuVecCross(out, &edge1, &edge0);
    NuVecNorm(out, out);
}

float NuVecDistSqr(NUVEC *v0, NUVEC *v1, NUVEC *d) {
    NUVEC dist;

    if (d != NULL) {
        NuVecSub(d, v0, v1);
        return NuVecMagSqr(d);
    }
    NuVecSub(&dist, v0, v1);
    return NuVecMagSqr(&dist);
}

float NuVecXZDistSqr(NUVEC *v0, NUVEC *v1, NUVEC *d) {
    NUVEC dist;

    if (d != NULL) {
        d->x = v0->x - v1->x;
        d->y = 0.0f;
        d->z = v0->z - v1->z;
        return d->x * d->x + d->z * d->z;
    }
    dist.x = v0->x - v1->x;
    dist.z = v0->z - v1->z;
    return dist.x * dist.x + dist.z * dist.z;
}

void NuVecLerp(NUVEC *vt, NUVEC *v1, NUVEC *v0, float t) {
    float it = 1.0f - t;

    vt->x = t * v1->x + it * v0->x;
    vt->y = it * v0->y + t * v1->y;
    vt->z = it * v0->z + t * v1->z;
}

/* Whether the line from start to end meets the box, grown by expansion on each side, that matrix
 * places. intersection, if there is one, gets the point where the line enters it, in the box's space
 * (zero if the line starts and ends inside). */
int BoundingBoxToLine(NUVEC *minimum, NUVEC *maximum, NUMTX *matrix, NUVEC *start, NUVEC *end, float expansion, NUVEC *intersection) {
    NUVEC a;
    NUVEC b;
    NUVEC direction;
    NUVEC hit;
    NUVEC lo;
    NUVEC hi;
    int ca;
    int cb;

    lo.x = minimum->x - expansion;
    lo.y = minimum->y - expansion;
    lo.z = minimum->z - expansion;
    hi.x = maximum->x + expansion;
    hi.y = maximum->y + expansion;
    hi.z = maximum->z + expansion;
    NuVecInvMtxTransform(&a, start, matrix);
    ca = NuPointRelToBoundingBox(&a, &hi, &lo);
    if (!ca && !intersection) {
        return 1;
    }
    NuVecInvMtxTransform(&b, end, matrix);
    cb = NuPointRelToBoundingBox(&b, &hi, &lo);
    if (!cb && !intersection) {
        return 1;
    }
    if (!ca && !cb) {
        if (intersection) {
            intersection->z = intersection->y = intersection->x = 0.0f;
        }
        return 1;
    }
    if (ca & cb) {
        return 0;
    }
    NuVecSub(&direction, &b, &a);
    NuVecNorm(&direction, &direction);
    if (ca & 1) {
        NuClipXPlane(&hit, &a, &direction, &hi.x);
        if (hit.y < hi.y && hit.y > lo.y && hit.z < hi.z && hit.z > lo.z) {
            if (intersection) {
                *intersection = hit;
            }
            return 1;
        }
    } else if (ca & 8) {
        NuClipXPlane(&hit, &a, &direction, &lo.x);
        if (hit.y < hi.y && hit.y > lo.y && hit.z < hi.z && hit.z > lo.z) {
            if (intersection) {
                *intersection = hit;
            }
            return 1;
        }
    }
    if (ca & 2) {
        NuClipYPlane(&hit, &a, &direction, &hi.y);
        if (hit.x < hi.x && hit.x > lo.x && hit.z < hi.z && hit.z > lo.z) {
            if (intersection) {
                *intersection = hit;
            }
            return 1;
        }
    } else if (ca & 16) {
        NuClipYPlane(&hit, &a, &direction, &lo.y);
        if (hit.x < hi.x && hit.x > lo.x && hit.z < hi.z && hit.z > lo.z) {
            if (intersection) {
                *intersection = hit;
            }
            return 1;
        }
    }
    if (ca & 4) {
        NuClipZPlane(&hit, &a, &direction, &hi.z);
        if (hit.x < hi.x && hit.x > lo.x && hit.y < hi.y && hit.y > lo.y) {
            if (intersection) {
                *intersection = hit;
            }
            return 1;
        }
    } else if (ca & 32) {
        NuClipZPlane(&hit, &a, &direction, &lo.z);
        if (hit.x < hi.x && hit.x > lo.x && hit.y < hi.y && hit.y > lo.y) {
            if (intersection) {
                *intersection = hit;
            }
            return 1;
        }
    }
    return 0;
}

__inline float NuVecMag(NUVEC *v0) {
    return NuFsqrt(NuVecMagSqr(v0));
}

float NuVecDist(NUVEC *v0, NUVEC *v1, NUVEC *d) {
    NUVEC dist;

    if (d != NULL) {
        NuVecSub(d, v0, v1);
        return (NuVecMag(d));
    } else {
        NuVecSub(&dist, v0, v1);
        return (NuVecMag(&dist));
    }
}

float NuVecXZDist(NUVEC *v0, NUVEC *v1, NUVEC *d) {
    float x;
    float z;

    if (d != NULL) {
        d->x = v0->x - v1->x;
        d->y = 0.0f;
        d->z = v0->z - v1->z;
        return (NuFsqrt(d->x * d->x + d->z * d->z));
    } else {
        x = v0->x - v1->x;
        z = v0->z - v1->z;
    }
    return (NuFsqrt(x * x + z * z));
}

int NuLineLineIntersect(NUVEC *p0, NUVEC *v0, NUVEC *p1, NUVEC *v1, float *s, float *t) {
    NUVEC cross;
    float len;
    float inv_len;
    NUMTX m;

    NuVecCross(&cross, v0, v1);
    len = NuVecMag(&cross);
    if (len == 0.0f) {
        inv_len = 0.0f;
    } else {
        inv_len = 1.0f / len;
    }
    inv_len *= inv_len;

    m._00 = p1->x - p0->x;
    m._01 = p1->y - p0->y;
    m._02 = p1->z - p0->z;
    m._10 = v1->x;
    m._11 = v1->y;
    m._12 = v1->z;
    m._20 = cross.x;
    m._21 = cross.y;
    m._22 = cross.z;
    *s = NuMtxDet3(&m) * inv_len;

    m._10 = v0->x;
    m._11 = v0->y;
    m._12 = v0->z;
    *t = NuMtxDet3(&m) * inv_len;

    if (inv_len != 0.0f) {
        return 1;
    }
    return 0;
}
