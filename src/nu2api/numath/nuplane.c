// from matohero src/nu2api/numath/nuplane.c
#include "nu2api/numath/nuplane.h"

#include "nu2api/numath/nuvec.h"
#include "nu2api/nucore/nutypes.h"

float NuPlnLine3(NUPLANE *p, NUVEC *p1, NUVEC *v1, NUVEC *iv) {
    NUVEC *pln;
    float dist;
    float dot;

    NuVecNorm(v1, v1);
    pln = (NUVEC *)p;
    dot = v1->x * pln->x + (v1->y * pln->y + v1->z * pln->z);
    dist = ((p->a * -p->d - p1->x) * pln->x + (p->b * -p->d - p1->y) * pln->y + (p->c * -p->d - p1->z) * pln->z) / dot;
    iv->x = dist * v1->x + p1->x;
    iv->y = dist * v1->y + p1->y;
    iv->z = dist * v1->z + p1->z;
    return dist;
}

/* The squared distance of a point to the segment from s to e, and the segment's nearest point. */
float NuLineToPointDistSqrEx(NUVEC *s, NUVEC *e, NUVEC *pnt, NUVEC *lp) {
    NUVEC v1;
    NUVEC v2;
    NUVEC nearp;
    NUVEC dp;
    float len;
    float d1;

    NuVecSub(&v1, e, s);
    len = NuVecMag(&v1);
    NuVecScale(&v1, &v1, 1.0f / len);
    NuVecSub(&v2, pnt, s);
    d1 = NuVecDot(&v1, &v2);
    if (d1 <= 0.0f) {
        nearp = *s;
    } else if (d1 >= len) {
        nearp = *e;
    } else {
        NuVecScale(&nearp, &v1, d1);
        NuVecAdd(&nearp, &nearp, s);
    }
    d1 = NuVecDistSqr(&nearp, pnt, &dp);
    if (lp != NULL) {
        *lp = nearp;
    }
    return d1;
}

float NuInfiniteLineToPointDistSqrEx(NUVEC *s, NUVEC *e, NUVEC *pnt, NUVEC *lp) {
    NUVEC v1;
    NUVEC v2;
    NUVEC nearp;
    NUVEC dp;
    float d1;

    NuVecSub(&v1, e, s);
    d1 = NuVecMag(&v1);
    NuVecScale(&v1, &v1, 1.0f / d1);
    NuVecSub(&v2, pnt, s);
    d1 = NuVecDot(&v1, &v2);
    NuVecScale(&nearp, &v1, d1);
    NuVecAdd(&nearp, &nearp, s);
    d1 = NuVecDistSqr(&nearp, pnt, &dp);
    if (lp != NULL) {
        *lp = nearp;
    }
    return d1;
}

float NuInfiniteLineToPointDistSqr(NUVEC *s, NUVEC *e, NUVEC *pnt) {
    return NuInfiniteLineToPointDistSqrEx(s, e, pnt, NULL);
}

int NuPointRelToBoundingBox(NUVEC *point, NUVEC *maximum, NUVEC *minimum) {
    int result = 0;
    if (point->x >= maximum->x) {
        result |= 1;
    } else if (point->x <= minimum->x) {
        result |= 8;
    }
    if (point->y >= maximum->y) {
        result |= 2;
    } else if (point->y <= minimum->y) {
        result |= 16;
    }
    if (point->z >= maximum->z) {
        result |= 4;
    } else if (point->z <= minimum->z) {
        result |= 32;
    }
    return result;
}

/* Where the line through point along direction crosses the plane x = *plane (0 without plane). */
void NuClipXPlane(NUVEC *out, NUVEC *point, NUVEC *direction, float *plane) {
    float delta;

    if (plane != NULL) {
        out->x = *plane;
    } else {
        out->x = 0.0f;
    }
    delta = out->x - point->x;
    out->y = direction->y / direction->x * delta + point->y;
    out->z = direction->z / direction->x * delta + point->z;
}

/* Where the line through point along direction crosses the plane y = *plane (0 without plane). */
void NuClipYPlane(NUVEC *out, NUVEC *point, NUVEC *direction, float *plane) {
    float delta;

    if (plane != NULL) {
        out->y = *plane;
    } else {
        out->y = 0.0f;
    }
    delta = out->y - point->y;
    out->x = direction->x / direction->y * delta + point->x;
    out->z = direction->z / direction->y * delta + point->z;
}

/* Where the line through point along direction crosses the plane z = *plane (0 without plane). */
void NuClipZPlane(NUVEC *out, NUVEC *point, NUVEC *direction, float *plane) {
    float delta;

    if (plane != NULL) {
        out->z = *plane;
    } else {
        out->z = 0.0f;
    }
    delta = out->z - point->z;
    out->x = direction->x / direction->z * delta + point->x;
    out->y = direction->y / direction->z * delta + point->y;
}
