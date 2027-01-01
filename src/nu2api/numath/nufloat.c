// from matohero src/nu2api/numath/nufloat.c
#include "nu2api/numath/nufloat.h"

static float fetol = 0.01f;
float g_unk0065da4c = 2.0f;
float g_unk0065da50 = 2.0f;
/* Nothing in the game reads these. */
float g_unk0065da54 = 2.0f;
float g_unk0065da58 = 2.0f;
int g_unk0065da5c[7] = {-1, -1, -1, 0, 0, 0, 0};
float g_unk0065da78 = 1.0f;
int g_unk0065da7c[4] = {0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff};

float NuFsign(float f) {
    if (*(unsigned int *)&f & 0x80000000) {
        return -1.0f;
    } else {
        return 1.0f;
    }
}

int NuEquiv(float f1, float f2) {
    float result = NuFabs(f1 - f2);
    return result < fetol;
}

void NuEquivTollerance(float f) {
    fetol = f;
}

float NuFloor(float f) {
    int fi;
    float t;

    fi = (int)f;
    t = (float)fi;
    if (t > f) {
        t -= 1.0f;
    }
    return t;
}

float NuFmod(float a, float b) {
    return a - (int)(a / b) * b;
}
