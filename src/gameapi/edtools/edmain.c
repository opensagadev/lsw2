// from matohero src/gameapi/edtools/edmain.c
#include "gameapi/edtools/edmain.h"

#include "gameapi/edtools/edui.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/numath/nuvec.h"
#include "gameapi/gamelib/edptl.h"

static EDREG *ed_curr;

static int ed_module_active;

static EDUIMENU *ed_main_menu;

static NUCAMERA *edinternalcam;

static NUCAMERA *edmaincam;

static float edmain_menu_scale = 1.0f;

void edmainSetCamera(NUMTX *mtx) {
    edmaincam->mtx = *mtx;
    NuCameraSet(edmaincam);
}

void edmainExtCamera(NUCAMERA *cam) {
    if (cam == NULL) {
        cam = edinternalcam;
    }
    edmaincam = cam;
}

static void edmainMainMenuRender(void) {
    if (ed_main_menu != NULL) {
        NuQFntPushPrintMode(2);
        NuQFntPushCoordinateSystem(1);
        NuQFntSet(system_qfont);
        NuQFntSetScale(system_qfont, edmain_menu_scale, edmain_menu_scale);
        eduiMenuRender(ed_main_menu);
        NuQFntPopCoordinateSystem();
        NuQFntPopPrintMode();
    }
}

void edmainRender(void) {
    if (ed_module_active && ed_curr != NULL) {
        if (ed_curr->Render != NULL) {
            ed_curr->Render();
        }
        return;
    }
    edmainMainMenuRender();
}
