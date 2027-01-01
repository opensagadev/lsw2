// from matohero src/nu2api/numath/nurand.c
#include "nu2api/numath/nurand.h"

#include "nu2api/nucore/nutypes.h"

#define IA 16807
#define IM 2147483647
#define IQ 127773
#define IR 2836
#define MASK 123459876

unsigned int fseed;

int NuWindQS = 4965;

static NURAND global_rand = {1};

/* Nothing in the game reads these: a vector of ones and an identity matrix. */
float g_unk0065da94[4] = {1.0f, 1.0f, 1.0f, 1.0f};
float g_unk0065daa4[16] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};

void NuRandSeed(unsigned int seed) {
    fseed = seed;
}

__inline float NuRandFloatSeeded(unsigned int *seed) {
    union {
        unsigned int i;
        float f;
    } value;

    *seed = *seed * 0x19660d + 0x3c6ef35f;
    value.i = *seed & 0x7fffff | 0x3f800000;
    return value.f - 1.0f;
}

float NuRandFloat(void) {
    return NuRandFloatSeeded(&fseed);
}

__inline unsigned int NuRandIntSeeded(unsigned int *seed) {
    *seed = *seed * 0x19660d + 0x3c6ef35f;
    return *seed;
}

unsigned int NuRandInt(void) {
    return NuRandIntSeeded(&fseed);
}

int NuWindRand(void) {
    NuWindQS = (NuWindQS * 9421 + 1) & 0xffff;
    return NuWindQS;
}

void NuRandSetSeed(NURAND *nrand, int seed) {
    if (nrand == NULL) {
        nrand = &global_rand;
    }
    nrand->idum = seed;
}

int NuRand(NURAND *nrand) {
    int k;

    if (nrand != NULL) {
        if (nrand->idum == 0) {
            nrand->idum = 1;
        }
    } else {
        nrand = &global_rand;
    }

    nrand->idum ^= MASK;
    k = nrand->idum / IQ;
    nrand->idum = IA * (nrand->idum - k * IQ) - IR * k;
    if (nrand->idum < 0) {
        nrand->idum += IM;
    }
    nrand->idum ^= MASK;
    return nrand->idum;
}

float NuFloatRand(NURAND *nrand) {
    return NuRand(nrand) / 2147483648.0f;
}
