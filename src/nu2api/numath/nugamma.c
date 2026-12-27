// from matohero src/nu2api/numath/nugamma.c
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"

/* Fills a 256-entry table with i^gamma scaled so 255 maps to 255 * brightness, clamped to
 * 255. */
void NuBuildGammaTable(float gamma, float brightness, unsigned char *table) {
    float scale;
    float v;
    int i;

    scale = brightness * 255.0f / NuPowFast(255.0f, gamma);
    for (i = 0; i < 256; i++) {
        v = NuPowFast((float)i, gamma) * scale;
        if (v > 255.0f) {
            v = 255.0f;
        }
        table[i] = (unsigned char)(int)v;
    }
}

NUVEC g_unk036f5fdc;

void Unk_005dc2a0(void) {
}

void Unk_005dc2b0(void) {
}

void FUN_005dc2c0(void) {
    g_unk036f5fdc.x = 0.0f;
    g_unk036f5fdc.y = -1.0f;
    g_unk036f5fdc.z = 0.0f;
}
