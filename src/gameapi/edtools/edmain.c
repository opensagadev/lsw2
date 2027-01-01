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
EDUIATTR ed_attr = {{0x80000000, 0x80ff0000}, {0x80808080, 0x80404040}};
int ed_main_menu_x = 220;
int ed_main_menu_y = 50;
int ed_main_menu_w = 180;
int ed_main_menu_h = 320;
float edmain_default_camera_speed = 1.0f;
int edmain_auto_speed = 1;

#include "nu2api/nucore/nupad.h"
extern int edpart_count;
extern EDUIMENU *edpart_active_menu;
void edpartDoInput(NUPAD *pad);
void edpartDetermineNearest(float ndist);

int edpartProc(float frametime, NUPAD *ctlpad) {
    edpart_count = edpart_count + 5;
    if (edpart_active_menu != NULL) {
        eduiMenuProcess(edpart_active_menu, frametime, ctlpad);
        return 0;
    }
    edpartDoInput(ctlpad);
    edpartDetermineNearest(1.0f);
    return (ctlpad->paddata_db >> 11) & 1;
}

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

extern i32 g_unk00684f80;

i32 Unk_0053dd00(void) {
    return g_unk00684f80;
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
