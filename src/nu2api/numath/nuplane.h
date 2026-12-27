#ifndef NUPLANE_H
#define NUPLANE_H

#include "nu2api/numath/numath.h"

float NuPlnLine3(NUPLANE *p, NUVEC *p1, NUVEC *v1, NUVEC *iv);
float NuInfiniteLineToPointDistSqrEx(NUVEC *s, NUVEC *e, NUVEC *pnt, NUVEC *lp);
float NuInfiniteLineToPointDistSqr(NUVEC *s, NUVEC *e, NUVEC *pnt);

void NuClipXPlane(NUVEC *out, NUVEC *point, NUVEC *direction, float *plane);
void NuClipYPlane(NUVEC *out, NUVEC *point, NUVEC *direction, float *plane);
void NuClipZPlane(NUVEC *out, NUVEC *point, NUVEC *direction, float *plane);

#endif
