// from matohero src/gameapi/vfx/vfx_sys.c
#include "gameapi/vfx/vfx_sys.h"
#include "gameapi/gamelib/audio.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nucore/numemblk.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/gamelib/debris.h"
#include "gameapi/effects/objects/part.h"
#include "nu2api/numath/nuvu0.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/nucore/nufile.h"
#include <stdio.h>
#include <string.h>

extern int freedebkeyptr;
extern int maxdebkeys;
extern int freedebchkptr;
extern int debrischunks;

/* NuMtxCopy expanded in place (the original's debris and part arms copy element by element). */
#define MTX_COPY_INLINE(d, s)                                                                                                              \
    ((d)._00 = (s)._00, (d)._01 = (s)._01, (d)._02 = (s)._02, (d)._03 = (s)._03, (d)._10 = (s)._10, (d)._11 = (s)._11, (d)._12 = (s)._12,  \
     (d)._13 = (s)._13, (d)._20 = (s)._20, (d)._21 = (s)._21, (d)._22 = (s)._22, (d)._23 = (s)._23, (d)._30 = (s)._30, (d)._31 = (s)._31,  \
     (d)._32 = (s)._32, (d)._33 = (s)._33)
