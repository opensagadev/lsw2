// from matohero src/nu2api/numath/pc/nuvu0_pc.c
#include "nu2api/numath/nufloat.h"

#include <math.h>

float NuFsqrt(float f) {
    if (f < 0.0f) {
        return 0.0f;
    }
    return (float)sqrt((double)f);
}
