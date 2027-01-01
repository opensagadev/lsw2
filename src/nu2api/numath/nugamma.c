// from matohero src/nu2api/numath/nugamma.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/numath/nutrig.h"

void PCDeviceSetGammaRamp(const void *ramp);

/* Gives the screen a straight gamma ramp with that slope. */
void NuSetGamma(float slope) {
    unsigned short ramp[3][256];
    int i;
    int value;
    int high;

    for (i = 0; i < 256; i++) {
        value = i * slope * 255.0f;
        high = 0;
        if (value > 0x7fff) {
            value -= 0x7fff;
            high = 1;
            if (value > 0x7fff) {
                value = 0x7fff;
            }
        }
        high = -high << 15 | value;
        ramp[0][i] = high;
        ramp[1][i] = high;
        ramp[2][i] = high;
    }
    PCDeviceSetGammaRamp(ramp);
}

void NuGammaInit(void) {
}

/* Puts a colour through a gamma table and adds to it. Black gets the table's first value alone. */
void NuGammaCorrect(unsigned char *colour, unsigned char *table, int add) {
    int r;
    int g;
    int b;

    if (colour[0] == 0 && colour[1] == 0 && colour[2] == 0) {
        b = g = r = table[0];
    } else {
        r = table[colour[0]] + add;
        g = table[colour[1]] + add;
        b = table[colour[2]] + add;
    }
    if (r > 255) {
        r = 255;
    }
    if (g > 255) {
        g = 255;
    }
    if (b > 255) {
        b = 255;
    }
    if (r < 0) {
        r = 0;
    }
    if (g < 0) {
        g = 0;
    }
    if (b < 0) {
        b = 0;
    }
    colour[0] = r;
    colour[1] = g;
    colour[2] = b;
}

/* Fills a 256-entry table with i^gamma scaled so 255 maps to 255 * brightness, clamped to
 * 255. */
void NuGammaTableCreate(float gamma, float brightness, unsigned char *table) {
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

void Unk_005dc2a0(void) {
}

void Unk_005dc2b0(void) {
}
