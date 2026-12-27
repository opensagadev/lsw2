// from matohero src/nu2api/nu3d/nuspline.c
#include "nu2api/nu3d/nuspline.h"

#include "nu2api/nucore/nustring.h"

NUGSPLINE *NuSplineFind(NUGSCN *scene, char *name) {
    NUGSPLINE *sp;
    int n;

    if (scene != NULL) {
        sp = scene->splines;
        for (n = 0; n < scene->numsplines; sp++, n++) {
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
