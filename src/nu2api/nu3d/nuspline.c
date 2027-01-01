// from matohero src/nu2api/nu3d/nuspline.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nuspline.h"

#include <stdlib.h>

#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nuvec.h"

NUGSPLINE *NuSplineFind(NUGSCN *scene, char *name) {
    NUGSPLINE *sp;
    int n;

    if (scene != NULL) {
        sp = scene->splines;
        for (n = 0; n < scene->numsplines; sp++, n++) {
            NuError("Spline %d) <%s>", n, sp->name);
            if (NuStrICmp(name, sp->name) == 0) {
                return sp;
            }
        }
    }
    return NULL;
}

int NuSplineFindAllSub(NUGSCN *scene, char *name, NUGSPLINE **tab, int maxcount) {
    NUGSPLINE *sp;
    int n;
    int count;

    if (maxcount <= 0 || scene == NULL) {
        return 0;
    }
    count = 0;
    sp = scene->splines;
    for (n = 0; n < scene->numsplines; sp++, n++) {
        if (NuStrIStr(sp->name, name) != NULL) {
            tab[count++] = sp;
            if (count >= maxcount) {
                break;
            }
        }
    }
    return count;
}

int NuSplineFindAllBeg(NUGSCN *scene, char *name, NUGSPLINE **tab, int maxcount) {
    NUGSPLINE *sp;
    int n;
    int count;

    if (maxcount <= 0 || scene == NULL) {
        return 0;
    }
    count = 0;
    sp = scene->splines;
    for (n = 0; n < scene->numsplines; sp++, n++) {
        if (NuStrNICmp(name, sp->name, -1) == 0) {
            tab[count++] = sp;
            if (count >= maxcount) {
                break;
            }
        }
    }
    return count;
}

void NuSplineGetRandomPoint(NUGSPLINE *spline, NUVEC *point) {
    int index = rand() % spline->len;
    int next = (index + 1) % spline->len;
    NUVEC *start = &((NUVEC *)spline->pts)[index * spline->ptsize];
    NUVEC *end = &((NUVEC *)spline->pts)[next * spline->ptsize];
    float t = (rand() & 0x7fff) * (1.0f / 32768.0f);

    NuVecLerp(point, start, end, t);
}

void Unk_0055b9b0(void) {
}

void Unk_0055b9c0(void) {
}
