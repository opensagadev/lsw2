// from matohero src/nu2api/numath/nuplane.c
#include "nu2api/numath/nuplane.h"

#include "nu2api/numath/nuvec.h"
#include "nu2api/nucore/nutypes.h"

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
