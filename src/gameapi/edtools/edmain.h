#ifndef EDMAIN_H
#define EDMAIN_H

#include "nu2api/numath/numath.h"
#include "nu2api/nu3d/nucamera.h"

#include "nu2api/nucore/nupad.h"

/* gameapi/edtools/edmain.c: the editor shell (the EDREG registration type is in edui.h). */
void edmainSetCamera(NUMTX *mtx);
NUCAMERA *edmainGetCamera(void);
void edmainExtCamera(NUCAMERA *cam);
void edmainClose(void);
int edmainProcess(float frametime, NUPAD *ctlpad);
void edmainRender(void);

#endif
