#ifndef NUMOUSE_H
#define NUMOUSE_H

#ifdef __cplusplus
int NuGetStickmousemode(void);
void NuMouseSetSense(int sense);
void NuStickMouse(float *x, float *y);

extern "C" {
#endif
    int NuMouseGetSense_c(void);
    void NuMouseSetSense_c(int sense);
#ifdef __cplusplus
}
#endif

#endif
