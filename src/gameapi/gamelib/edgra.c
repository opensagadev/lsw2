// from matohero src/gameapi/gamelib/edgra.c
#include "gameapi/gamelib/edgra.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/gamelib/nuobject.h"
#include "nu2api/nucore/nupad.h"
#include "nu2api/gamelib/nuwind.h"
#include "nu2api/numath/nurand.h"
#include <stdio.h>
#include <string.h>
#include "gameapi/edtools/edcam.h"
#include "gameapi/edtools/edfile.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "gameapi/edtools/edui.h"
#include "gameapi/gamelib/edptl.h"

static int superscale = 1;
