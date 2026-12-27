// from matohero src/nu2api/nucore/nuapi.c
#include "nu2api/nucore/nuapi.h"
#include "nu2api/nu3d/nulight.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nuportal.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nutexanim.h"
#include "nu2api/nu3d/nutimebar.h"
#include "nu2api/nucore/bgproc.h"

#include <string.h>

void PCFrameLock(void);
void PCFrameUnlock(void);

NUAPI nuapi;
float g_unk03898cf0;
int g_unk0065d598 = 20;
static NUPCTIMER frame_timer;
static void (*nuapi_endframe_callbackfn)(void);

void NuAPIInit(void) {
    memset(&nuapi, 0, sizeof(NUAPI));
    nuapi.native_FPS = 60.0f;
    nuapi.video_mode = 2;
    nuapi.video_swap_mode = NUVIDEO_SWAPMODE_ROLLING;
}

void NuFrameBegin(void) {
    nuapi.nuframe_begin_cnt++;
    NuPortalInit();
    NuWaterReset();
    PCFrameLock();
}

float NuFrameEnd(void) {
    nuapi.nuframe_begin_cnt--;
    nuapi.frame_count++;
    NuMtlAnimate(nuapi.last_frame_time);
    NuTexAnimProcess(nuapi.last_frame_time);
    nuapi.last_frame_time = FUN_00590460(&frame_timer);
    FUN_00590440(&frame_timer);
    if (nuapi.last_frame_time > 0.06666667f) {
        nuapi.last_frame_time = 0.06666667f;
    }
    NuTimeBarSetRender(-1);
    NuRndrSwapScreenEx(1, nuapi_endframe_callbackfn);
    g_unk03898cf0 += nuapi.last_frame_time;
    PCFrameUnlock();
    NuFrameEndBgLoadPS(g_unk0065d598);
    NuTimeGet(&nuapi.after_vsync);
    return nuapi.last_frame_time;
}

void NuRegisterEndFrameCallBackFn(void (*fn)()) {
    nuapi_endframe_callbackfn = fn;
}

int FUN_0058f620(void) {
    return nuapi.video_mode;
}

NUVIDEO_SWAPMODE FUN_0058f630(void) {
    return nuapi.video_swap_mode;
}
