// from matohero src/nu2api/nu3d/nutimebar.c
#include "nu2api/nu3d/nutimebar.h"

#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/nuqfnt.h"

#include <string.h>

static NUTIMEBARSET *NuTimeBar_SetList[16];

static int NuTimeBar_Initialised;

static NUCOLOUR32 NuTimeBar_EngineColours[7] = {
    0x00007f7f, 0x7f00007f, 0x007f7f7f, 0x3f3f007f, 0x007f007f, 0x0000007f, 0x00000000,
};

static NUCOLOUR32 NuTimeBar_DefaultColours[16] = {
    0x00000040, 0x22222240, 0x00004440, 0x00008840, 0x44000040, 0x88000040, 0x44004440, 0x88008840,
    0x00440040, 0x00880040, 0x00444440, 0x00888840, 0x44440040, 0x88880040, 0x44444440, 0x88888840,
};

/* Drawn as upright bars, not as one lying one. */
static int g_unk0065aec8 = 1;

/* Frames the lying bar's scale spans. */
static int g_unk0065aecc = 2;

/* Whether the engine's set (handle -1) is drawn. */
int NuTimeBar_EngineEnabled;

/* Set to clear every slot's peak at the next render. */
int NuTimeBar_PeakReset;

/* Renders between clears of the bars' heights (tmppeak). */
int NuTimeBar_PeakResetTime = 30;

static void NuError(char *msg) {
}

/* Makes a set of maxslots slots, in buff or allocated, and gives it the first free
 * handle (slot index - 1, so the first set is -1). */
static int CreateTimeBar(VARIPTR *buff, VARIPTR buffend, NUCOLOUR32 *colours, int maxslots) {
    NUTIMEBARSET *tbset;
    int tbh;
    int i;

    if (buff != NULL) {
        tbset = (NUTIMEBARSET *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + sizeof(NUTIMEBARSET);
        memset(tbset, 0, sizeof(NUTIMEBARSET));
        tbset->time[0] = (unsigned int *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->time[1] = (unsigned int *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->start = (NUTIME *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(NUTIME);
        tbset->peak = (unsigned int *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->tmppeak = (unsigned int *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->colours = (NUCOLOUR32 *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->buf = (int *)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->txt = (char **)((buff->intaddr + 3) & ~3);
        buff->intaddr = ((buff->intaddr + 3) & ~3) + maxslots * sizeof(unsigned int);
        tbset->bufferalloc = 1;
    } else {
        tbset = NuMemAllocFn(sizeof(NUTIMEBARSET), ".\\nutimebar.c", 188);
        memset(tbset, 0, sizeof(NUTIMEBARSET));
        tbset->time[0] = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 191);
        tbset->time[1] = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 192);
        tbset->start = NuMemAllocFn(maxslots * sizeof(NUTIME), ".\\nutimebar.c", 193);
        tbset->peak = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 194);
        tbset->tmppeak = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 195);
        tbset->colours = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 196);
        tbset->buf = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 197);
        tbset->txt = NuMemAllocFn(maxslots * sizeof(unsigned int), ".\\nutimebar.c", 198);
        tbset->bufferalloc = 0;
    }
    memset(tbset->time[0], 0, maxslots * sizeof(unsigned int));
    memset(tbset->time[1], 0, maxslots * sizeof(unsigned int));
    memset(tbset->start, 0, maxslots * sizeof(unsigned int));
    memset(tbset->peak, 0, maxslots * sizeof(unsigned int));
    memset(tbset->tmppeak, 0, maxslots * sizeof(unsigned int));
    memset(tbset->colours, 0, maxslots * sizeof(unsigned int));
    memset(tbset->buf, 0, maxslots * sizeof(unsigned int));
    memset(tbset->txt, 0, maxslots * sizeof(unsigned int));
    for (i = 0; i < 16; i++) {
        if (NuTimeBar_SetList[i] == NULL) {
            NuTimeBar_SetList[i] = tbset;
            tbh = i - 1;
            goto found;
        }
    }
    tbh = 0;
    NuError("NuTimeBar : Too many time bar sets");
found:
    if (colours != NULL) {
        memcpy(tbset->colours, colours, maxslots * sizeof(unsigned int));
    } else if (tbh == -1) {
        memcpy(tbset->colours, NuTimeBar_EngineColours, maxslots * sizeof(unsigned int));
    } else {
        memcpy(tbset->colours, NuTimeBar_DefaultColours, maxslots * sizeof(unsigned int));
    }
    tbset->maxslots = maxslots;
    tbset->renderreset = tbh > 0;
    return tbh;
}

int TimeBarAddSet(NUTIMEBARSET *timebar) {
    int index;
    for (index = 0; index < 16; ++index) {
        if (NuTimeBar_SetList[index] == NULL) {
            NuTimeBar_SetList[index] = timebar;
            return index - 1;
        }
    }
    NuError(__FUNCTION__);
    return 0;
}

static void FUN_005726b0(int tbh) {
    NuTimeBar_SetList[tbh + 1] = NULL;
}

static NUTIMEBARSET *FUN_005726c0(int tbh) {
    return NuTimeBar_SetList[tbh + 1];
}

int NuTimeBarCreateSetEx(VARIPTR *buffer, VARIPTR unused_buffer, int *colours) {
    return CreateTimeBar(buffer, unused_buffer, colours, 16);
}

int NuTimeBarCreateSetEx2(VARIPTR *buffer, VARIPTR buffend, int renderreset) {
    int tbh = CreateTimeBar(buffer, buffend, NULL, 16);

    FUN_005726c0(tbh)->renderreset = renderreset;
    return tbh;
}

int NuTimeBarCreateSet(NUCOLOUR32 *colours) {
    VARIPTR end;

    end.voidptr = NULL;
    return CreateTimeBar(NULL, end, colours, 16);
}

void NuTimeBarDestroySet(int tbh) {
    NUTIMEBARSET *tbset;

    tbset = FUN_005726c0(tbh);
    if (tbset->bufferalloc) {
        NuMemFreeFn(tbset->time[0], ".\\nutimebar.c", 301);
        NuMemFreeFn(tbset->time[1], ".\\nutimebar.c", 302);
        NuMemFreeFn(tbset->start, ".\\nutimebar.c", 303);
        NuMemFreeFn(tbset->peak, ".\\nutimebar.c", 304);
        NuMemFreeFn(tbset->tmppeak, ".\\nutimebar.c", 305);
        NuMemFreeFn(tbset->colours, ".\\nutimebar.c", 306);
        NuMemFreeFn(tbset->buf, ".\\nutimebar.c", 307);
        NuMemFreeFn(tbset->txt, ".\\nutimebar.c", 308);
        NuMemFreeFn(tbset, ".\\nutimebar.c", 310);
    }
    FUN_005726b0(tbh);
}

/* Switches a slot (or with -1, 0 every slot of the engine's set) to its other time
 * buffer and clears it. */
void NuTimeBarSlotReset(int tbh, int slotix) {
    NUTIMEBARSET *tbset;
    int i;

    if (NuTimeBar_Initialised) {
        if (tbh == -1 && slotix == 0) {
            tbset = NuTimeBar_SetList[tbh + 1];
            for (i = 0; i < tbset->maxslots; i++) {
                tbset->buf[i] ^= 1;
                tbset->time[tbset->buf[i] == 0][i] = 0;
            }
        } else {
            tbset = NuTimeBar_SetList[tbh + 1];
            tbset->buf[slotix] ^= 1;
            tbset->time[tbset->buf[slotix] == 0][slotix] = 0;
        }
    }
}

void _NuTimeBarSlotBegin(int tbh, int slotix, char *txt) {
    NUTIMEBARSET *tbset;

    if (NuTimeBar_Initialised) {
        tbset = NuTimeBar_SetList[tbh + 1];
        NuTimeGet(&tbset->start[slotix]);
        tbset->txt[slotix] = txt;
    }
}

int _NuTimeBarSlotEnd(int tbh, int slotix) {
    NUTIMEBARSET *tbset;
    NUTIME time;
    NUTIME delta;

    if (!NuTimeBar_Initialised) {
        return 0;
    }
    tbset = NuTimeBar_SetList[tbh + 1];
    NuTimeGet(&time);
    NuTimeSub(&delta, &time, &tbset->start[slotix]);
    tbset->time[1 - tbset->buf[slotix]][slotix] += delta.low;
    return tbset->time[1 - tbset->buf[slotix]][slotix];
}

void NuTimeBarSlotSet(int set, int slot, int value) {
    NUTIMEBARSET *timebar;

    if (NuTimeBar_Initialised == 0) {
        return;
    }
    timebar = NuTimeBar_SetList[set + 1];
    timebar->time[1 - timebar->buf[slot]][slot] = value;
}

/* Times are in 1/16667 of a frame here. */
static float FUN_00572c80(unsigned int time) {
    return time * 0.00006f;
}

static float FUN_00572ca0(unsigned int time) {
    return time * 0.015734f;
}

int NuTimeBarSlotLastValue(int set, int slot) {
    NUTIMEBARSET *timebar = FUN_005726c0(set);
    float frames = FUN_00572c80(timebar->time[timebar->buf[slot]][slot]);

    return (int)(frames * 262.5f);
}

int NuTimeBarSlotLastValueMicroseconds(int set, int slot) {
    NUTIMEBARSET *timebar = NuTimeBar_SetList[set + 1];
    return timebar->time[timebar->buf[slot]][slot];
}

void NuTimeBarResetPeaks(void) {
    NuTimeBar_PeakReset = 1;
}

void NuTimeBarSetScaleY(float scale) {
}

/* Draws the engine's set as one bar, its slots one after another, on a scale of frames that
 * grows and shrinks with the first slot's time. */
static void FUN_00572d40(void) {
    static int over;
    static int under;
    NUTIMEBARSET *tbset;
    float frames;
    int width;
    int x;
    int x2;
    int i;

    tbset = NuTimeBar_SetList[0];
    frames = FUN_00572c80(tbset->time[tbset->buf[0]][0]);
    if (frames > g_unk0065aecc * 0.8f) {
        if (++over > 30) {
            g_unk0065aecc++;
        }
    } else {
        over = 0;
    }
    if (frames < (g_unk0065aecc - 1) * 0.8f) {
        if (++under > 30 && g_unk0065aecc > 2) {
            g_unk0065aecc--;
        }
    } else {
        under = 0;
    }
    tbset->time[tbset->buf[0]][0] -= tbset->time[tbset->buf[2]][2];
    tbset->time[tbset->buf[0]][0] -= tbset->time[tbset->buf[3]][3];
    tbset->time[tbset->buf[0]][0] -= tbset->time[tbset->buf[4]][4];
    tbset->time[tbset->buf[0]][0] -= tbset->time[tbset->buf[5]][5];
    NuRndrRect2di(240, 176, 0x2620, 0x80, 0x7f7f7f7f, NULL);
    width = 600 / g_unk0065aecc;
    x = 320;
    for (i = 0; i < tbset->maxslots; i++) {
        if (tbset->time[tbset->buf[i]][i] != 0) {
            frames = FUN_00572c80(tbset->time[tbset->buf[i]][i]);
            x2 = x - (int)(frames * width * -16.0f);
            NuRndrRect2di(x, 192, x2 - x, 32, tbset->colours[i], NULL);
            x = x2;
        }
    }
    for (i = 0; i <= g_unk0065aecc; i++) {
        NuRndrLine2di(320 + i * (width * 16), 160, 320 + i * (width * 16), 320, 127, NULL);
    }
}

/* Draws a set's slots as bars (the slot's highest time since the last peak reset) with
 * the time in digits stacked above each bar, its peak and its label below. Handle -1 is
 * drawn only when the engine's bars are enabled. */
void NuTimeBarSetRender(int tbh) {
    static int tmppeak_reset = 1;
    NUTIMEBARSET *tbset;
    int n;
    int x;
    int y;
    float top;
    float x1;
    float x2;
    float y2;
    float h;
    int time_v;
    unsigned int microsecs;

    if (tbh == -1) {
        if (!NuTimeBar_EngineEnabled) {
            return;
        }
        if (g_unk0065aec8 == 0) {
            FUN_00572d40();
            return;
        }
    }
    tbset = NuTimeBar_SetList[tbh + 1];
    h = 120.0f / PS2_VREZ_H;
    for (n = 0; n < tbset->maxslots; n++) {
        if (tbset->time[tbset->buf[n]][n] > tbset->peak[n]) {
            tbset->peak[n] = tbset->time[tbset->buf[n]][n];
        }
        if (tmppeak_reset == 0) {
            tbset->tmppeak[n] = 0;
        }
        if (tbset->time[tbset->buf[n]][n] > tbset->tmppeak[n]) {
            tbset->tmppeak[n] = tbset->time[tbset->buf[n]][n];
        }
        if (tbset->tmppeak[n] != 0) {
            x1 = (n + 1) * 0.075f;
            x2 = x1 + 0.025f;
            top = 0.05f;
            y2 = top + tbset->tmppeak[n] * h * 6e-5f;
            NuRndrRect2di((PS2_VREZ_W << 4) * x1, (PS2_VREZ_H << 4) * top, (PS2_VREZ_W << 4) * (x2 - x1), (PS2_VREZ_H << 4) * (y2 - top),
                          tbset->colours[n], NULL);
            NuQFntPushPrintMode(2);
            NuQFntPushCoordinateSystem(1);
            NuQFntSet(system_qfont);
            NuQFntSetColour(system_qfont, 0xe0e0e0e0);
            NuQFntSetScale(system_qfont, 1.0f, 1.0f);
            x = (int)(PS2_VREZ_W * 0.025f) * (n + 1) * 3 + PS2_VREZ_W * 0.0125f;
            NuQFntBaseline(system_qfont);
            if (tbset->tmppeak[n] != 0) {
                time_v = FUN_00572ca0(tbset->tmppeak[n]);
                if (time_v >= 10000) {
                    time_v = 9999;
                }
                y = (int)(PS2_VREZ_H * 0.05f) << 4;
                if (time_v >= 1000) {
                    y += (int)NuQFntHeight(system_qfont) * 5;
                } else {
                    y += (int)NuQFntHeight(system_qfont) * 4;
                }
                y -= (int)NuQFntHeight(system_qfont);

                NuQFntPrintEx(system_qfont, x << 4, y, 2, "%d", time_v % 10);
                time_v /= 10;
                y -= (int)NuQFntHeight(system_qfont);
                NuQFntPrintEx(system_qfont, x << 4, y, 2, "%d", time_v % 10);
                time_v /= 10;
                y -= (int)NuQFntHeight(system_qfont);
                NuQFntPrintEx(system_qfont, x << 4, y, 2, "%d", time_v % 10);
                time_v /= 10;
                y -= (int)NuQFntHeight(system_qfont);
                if (time_v != 0) {
                    NuQFntPrintEx(system_qfont, x << 4, y, 2, "%d", time_v % 10);
                }
            }
            if (tbset->peak[n] != 0) {
                x = (int)(PS2_VREZ_W * 0.025f) * (n + 1) * 3 + PS2_VREZ_W * 0.0125f;
                y = (PS2_VREZ_H << 4) - ((int)NuQFntHeight(system_qfont) << 1);
                y += (int)NuQFntBaseline(system_qfont);
                if (n % 2) {
                    y -= 320;
                }
                microsecs = tbset->peak[n];
                NuQFntPrintEx(system_qfont, x << 4, y, 2, "%d", (int)FUN_00572ca0(microsecs));
            }
            if (tbset->txt[n] != NULL) {
                x = (int)(PS2_VREZ_W * 0.025f) * (n + 1) * 3 + PS2_VREZ_W * 0.0125f;
                y = (PS2_VREZ_H << 4) - (int)NuQFntHeight(system_qfont);
                y += (int)NuQFntBaseline(system_qfont);
                if (n % 2) {
                    y -= 320;
                }
                NuQFntPrintEx(system_qfont, x << 4, y, 2, tbset->txt[n]);
            }
            NuQFntPopPrintMode();
            NuQFntPopCoordinateSystem();
        }
        if (tbset->renderreset) {
            NuTimeBarSlotReset(tbh, n);
        }
        if (NuTimeBar_PeakReset) {
            tbset->peak[n] = 0;
        }
    }
    NuTimeBar_PeakReset = 0;
    tmppeak_reset--;
    if (tmppeak_reset < 0) {
        tmppeak_reset = NuTimeBar_PeakResetTime;
    }
}

/* Draws a set's slots as lying bars, one below the other: the label, the bar with its time
 * and the peak at the right edge. Handle -1 is drawn only when the engine's bars are enabled. */
void NuTimeBarSetRenderHorizontal(int tbh) {
    static int tmppeak_reset = 1;
    NUTIMEBARSET *tbset;
    int n;
    int x;
    int y;
    int h;
    float label_width;
    float width;
    float x1;
    float x2;
    float y1;
    float y2;
    float scale;

    label_width = 0.0f;
    if (tbh == -1 && !NuTimeBar_EngineEnabled) {
        return;
    }
    NuQFntPushPrintMode(2);
    NuQFntPushCoordinateSystem(1);
    NuQFntSet(system_qfont);
    NuQFntSetColour(system_qfont, 0xe0e0e0e0);
    NuQFntSetScale(system_qfont, 0.85f, 0.85f);
    tbset = NuTimeBar_SetList[tbh + 1];
    scale = 120.0f / PS2_VREZ_H;
    for (n = 0; n < tbset->maxslots; n++) {
        if (tbset->txt[n] != NULL) {
            width = NuQFntPrintLenU(system_qfont, tbset->txt[n]);
            if (width > label_width) {
                label_width = width;
            }
        }
    }
    NuQFntPopPrintMode();
    NuQFntPopCoordinateSystem();
    label_width /= PS2_VREZ_W << 4;
    for (n = 0; n < tbset->maxslots; n++) {
        if (tbset->time[tbset->buf[n]][n] > tbset->peak[n]) {
            tbset->peak[n] = tbset->time[tbset->buf[n]][n];
        }
        if (tmppeak_reset == 0) {
            tbset->tmppeak[n] = 0;
        }
        if (tbset->time[tbset->buf[n]][n] > tbset->tmppeak[n]) {
            tbset->tmppeak[n] = tbset->time[tbset->buf[n]][n];
        }
        if (tbset->tmppeak[n] != 0) {
            x1 = label_width + 0.045f;
            y1 = (n + 1) * 0.05f + 0.15f;
            x2 = x1 + tbset->tmppeak[n] * scale * 6e-5f;
            y2 = y1 + 0.025f;
            x = (int)((PS2_VREZ_W << 4) * x1);
            y = (int)((PS2_VREZ_H << 4) * y1);
            h = (int)((PS2_VREZ_H << 4) * (y2 - y1));
            NuRndrRect2di(x, y, (int)((PS2_VREZ_W << 4) * (x2 - x1)), h, tbset->colours[n], NULL);
            NuQFntPushPrintMode(2);
            NuQFntPushCoordinateSystem(1);
            NuQFntSet(system_qfont);
            NuQFntSetColour(system_qfont, 0xe0e0e0e0);
            NuQFntSetScale(system_qfont, 0.85f, 0.85f);
            y = (int)((float)(y + h) - NuQFntHeight(system_qfont) * 0.25f);
            if (tbset->txt[n] != NULL) {
                NuQFntPrintEx(system_qfont, (int)((PS2_VREZ_W << 4) * 0.025f), y, 0, tbset->txt[n]);
            }
            if (tbset->tmppeak[n] != 0) {
                NuQFntPrintEx(system_qfont, x, y, 0, "%i", (int)FUN_00572ca0(tbset->tmppeak[n]));
            }
            if (tbset->peak[n] != 0) {
                NuQFntPrintEx(system_qfont, (int)((PS2_VREZ_W << 4) * 0.975f), y, 1, "%i", (int)FUN_00572ca0(tbset->peak[n]));
            }
            NuQFntPopPrintMode();
            NuQFntPopCoordinateSystem();
        }
        if (tbset->renderreset) {
            NuTimeBarSlotReset(tbh, n);
        }
        if (NuTimeBar_PeakReset) {
            tbset->peak[n] = 0;
        }
    }
    NuTimeBar_PeakReset = 0;
    tmppeak_reset--;
    if (tmppeak_reset < 0) {
        tmppeak_reset = NuTimeBar_PeakResetTime;
    }
}

void NuTimeBarEnable(int enable) {
    NuTimeBar_EngineEnabled = enable;
}

void NuTimeBarInitEx(VARIPTR *buffer, VARIPTR buffend) {
    memset(NuTimeBar_SetList, 0, sizeof(NuTimeBar_SetList));
    CreateTimeBar(buffer, buffend, NULL, 7);
    CreateTimeBar(buffer, buffend, NULL, 16);
    NuTimeBar_Initialised = 1;
}

/* Makes the engine's set (handle -1, 7 slots) and the default one (handle 0). */
void NuTimeBarInit(void) {
    VARIPTR end;

    end.voidptr = NULL;
    memset(NuTimeBar_SetList, 0, sizeof(NuTimeBar_SetList));
    CreateTimeBar(NULL, end, NULL, 7);
    CreateTimeBar(NULL, end, NULL, 16);
    NuTimeBar_Initialised = 1;
}

void Unk_005738c0(void) {
}
