// from matohero src/nu2api/nuwin32/d3dCalls.cpp
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/pcapi.h"
#include "nu2api/nuwin32/d3dCalls.h"
#include <math.h>
#include "nu2api/nuwin32/numouse.h"

extern "C" {
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
    DIMOUSESTATE *NuPCReadMouse(void);
    DIMOUSESTATE *NuPCLastMouse(void);
    void PCSetConfigValue(int index, int value);
}

/* The mouse as a pad's stick. */
DIMOUSESTATE g_unk036eadd8;
int g_unk036eade8;
DIMOUSESTATE g_unk036eadf0;
float g_unk036eae04;
float g_unk036eae08;
static const float g_unk0060acf4 = -4.0f;

/* The direction that the mouse last gave. */
void GetStickmouseuvxy(float *x, float *y) {
    *x = g_unk036eae04;
    *y = g_unk036eae08;
}

/* Reads the mouse: its state, its buttons as bits and its state before. */
int NuMouseRead(void) {
    DIMOUSESTATE *mouse;
    int i;

    mouse = NULL;
    mouse = NuPCReadMouse();
    if (mouse != NULL) {
        g_unk036eadd8 = *mouse;
        g_unk036eade8 = 0;
        for (i = 0; i < 4; i++) {
            if (g_unk036eadd8.rgbButtons[i] & 0x80) {
                g_unk036eade8 |= 1 << i;
            }
        }
        mouse = NuPCLastMouse();
        g_unk036eadf0 = *mouse;
        return 1;
    }
    return 0;
}

float NuMouseReadX(void) {
    NuMouseRead();
    return g_unk036eadd8.lX;
}

float NuMouseReadY(void) {
    NuMouseRead();
    return g_unk036eadd8.lY;
}

float NuMouseReadZ(void) {
    NuMouseRead();
    return g_unk036eadd8.lZ;
}

/* How far the mouse moved, at most 127 either way, times -4. */
float NuMouseReadXRel(void) {
    float delta;

    NuMouseRead();
    delta = g_unk036eadf0.lX - g_unk036eadd8.lX;
    if (abs(delta) >= 127.0f) {
        if (delta > 0.0f) {
            delta = 127.0f;
        } else {
            delta = -127.0f;
        }
    }
    return delta * g_unk0060acf4;
}

/* How far the mouse moved, at most 127 either way, times -4. */
float NuMouseReadYRel(void) {
    float delta;

    NuMouseRead();
    delta = g_unk036eadf0.lY - g_unk036eadd8.lY;
    if (abs(delta) >= 127.0f) {
        if (delta > 0.0f) {
            delta = 127.0f;
        } else {
            delta = -127.0f;
        }
    }
    return delta * g_unk0060acf4;
}

/* How far the mouse moved, at most 127 either way, times -4. */
float NuMouseReadZRel(void) {
    float delta;

    NuMouseRead();
    delta = g_unk036eadf0.lZ - g_unk036eadd8.lZ;
    if (abs(delta) >= 127.0f) {
        if (delta > 0.0f) {
            delta = 127.0f;
        } else {
            delta = -127.0f;
        }
    }
    return delta * g_unk0060acf4;
}

/* The mouse's buttons as bits. */
int NuMouseReadButtons(void) {
    NuMouseRead();
    return g_unk036eade8;
}

/* Whether the button of that bit is down. */
int NuMouseButton(int button) {
    NuMouseRead();
    switch (button) {
        case 1:
            return (g_unk036eadd8.rgbButtons[0] & 0x80) != 0;
        case 2:
            return (g_unk036eadd8.rgbButtons[1] & 0x80) != 0;
        case 4:
            return (g_unk036eadd8.rgbButtons[2] & 0x80) != 0;
        case 8:
            return (g_unk036eadd8.rgbButtons[3] & 0x80) != 0;
    }
    return 0;
}

int g_unk036eae10;

/* Sets how the mouse steers: turning (0) or sideways (1). */
void NuSetStickmousemode(int mode) {
    g_unk036eae10 = mode;
}

int NuGetStickmousemode(void) {
    return g_unk036eae10;
}

float g_unk0065e0b8 = 1.0f;
float g_unk0065e0bc = 20.0f;
float g_unk0065e0c0 = 25.0f;
int g_unk0065e0c4 = 60;
int g_unk0065e0c8 = 20;
int g_unk0065e0cc[12] = {2, 6, 10, 14, 18, 20, 26, 32, 40, 48, 58, 70};
int g_unk0065e0fc[12] = {120, 110, 100, 90, 80, 70, 60, 50, 40, 30, 20, 10};
u16 g_unk0065e12c[12] = {512, 460, 420, 380, 340, 300, 260, 220, 180, 140, 100, 60};
float g_unk0065e144[12] = {1.0f / 16.0f, 1.0f / 15.0f, 1.0f / 14.0f, 1.0f / 13.0f, 1.0f / 12.0f, 1.0f / 10.0f,
                           1.0f / 9.0f,  1.0f / 8.0f,  1.0f / 7.0f,  1.0f / 6.0f,  1.0f / 5.0f,  1.0f / 4.0f};
float g_unk0065e174 = 12.0f;

/* Sets the mouse's sensitivity, 15 to 26, and keeps it in the settings. */
void NuMouseSetSense(int level) {
    int index;

    g_unk0065e0c8 = level;
    PCSetConfigValue(8, level);
    index = 11 - (level - 15);
    g_unk0065e0bc = g_unk0065e0cc[index];
    g_unk0065e0c4 = g_unk0065e0fc[index];
}

int NuMouseGetSense(void) {
    return g_unk0065e0c8;
}

extern "C" void NuMouseSetSense_c(int level) {
    NuMouseSetSense(level);
}

extern "C" int NuMouseGetSense_c(void) {
    return NuMouseGetSense();
}

int g_unk036eae14;
int g_unk036eae18;
float g_unk036eae20;
float g_unk036eae24;
int g_unk036eae28;
int g_unk036eae2c;

/* A stick's direction from the mouse, turning: the angle that the mouse moved to is followed, faster the farther off it
 * is. */
void FUN_005aa150(float *out_x, float *out_y) {
    float rate;
    NUVEC fwd;
    int deadzone;
    int slot;
    int unused_2; /* never used: the original's frame has room for it */
    NUVEC rot;
    int diff_angle;
    float speed;

    slot = NuMouseGetSense();
    slot = slot - 15;
    deadzone = g_unk0065e12c[slot];
    rate = g_unk0065e144[slot];
    if (out_x == NULL) {
        return;
    }
    if (out_y == NULL) {
        return;
    }
    g_unk036eae2c -= NuMouseReadYRel();
    g_unk036eae28 -= NuMouseReadXRel();
    if (abs(g_unk036eae2c) > deadzone || abs(g_unk036eae28) > deadzone) {
        g_unk036eae14 = NuAtan2D(-g_unk036eae28, -g_unk036eae2c);
        g_unk036eae14 &= 0xffff;
        g_unk036eae28 = g_unk036eae2c = 0;
    }
    diff_angle = g_unk036eae14 - g_unk036eae18;
    if (diff_angle < -32767) {
        diff_angle += 0x10000;
    }
    if (diff_angle > 0x8000) {
        diff_angle -= 0x10000;
    }
    if (abs(diff_angle) > 20000) {
        speed = abs(diff_angle);
    } else {
        speed = diff_angle;
        speed *= speed;
        speed *= rate;
        speed *= 0.0001f;
    }
    if (diff_angle >= 0) {
        g_unk036eae18 += (int)speed;
    } else {
        g_unk036eae18 -= (int)speed;
    }
    g_unk036eae18 &= 0xffff;
    fwd.x = 0.0f;
    fwd.y = 0.0f;
    fwd.z = 1.0f;
    NuVecRotateY(&rot, &fwd, g_unk036eae18);
    g_unk036eae24 = rot.x;
    g_unk036eae20 = rot.z;
    *out_x = rot.x;
    *out_y = rot.z;
    g_unk036eae04 = -rot.x;
    g_unk036eae08 = -rot.z;
}

/* Turns that direction to an angle. */
void SetMouseAngles(int angle) {
    NUVEC fwd;
    NUVEC rot;

    g_unk036eae14 = (-angle + 0x8000) & 0xffff;
    g_unk036eae18 = g_unk036eae14;
    fwd.x = 0.0f;
    fwd.y = 0.0f;
    fwd.z = 1.0f;
    NuVecRotateY(&rot, &fwd, g_unk036eae18);
    g_unk036eae04 = -rot.x;
    g_unk036eae08 = -rot.z;
}

float g_unk036eae00;
float g_unk036eae30;
float g_unk036eae34;
int g_unk036eae38;

/* A stick's direction from the mouse: the way it last moved, stretched from the circle to the square. */
void FUN_005aa3e0(float *out_x, float *out_y) {
    float r;
    float xabs;
    int unused; /* these three are never used: the original's frame has room for them */
    int unused_2;
    int now;
    float yabs;
    int unused_3;
    float x;
    float y;

    now = GetTickCount();
    if (now - g_unk036eae38 < g_unk0065e0c4) {
        if (out_x != NULL) {
            *out_x = -g_unk036eae34;
        }
        if (out_y != NULL) {
            *out_y = -g_unk036eae30;
        }
        return;
    }
    g_unk036eae38 = now;
    y = -NuMouseReadYRel();
    x = -NuMouseReadXRel();
    r = x * x + y * y;
    if (g_unk0065e0bc * g_unk0065e0bc < r) {
        g_unk0065e0b8 = x;
        g_unk036eae00 = y;
    }
    r = sqrtf(g_unk0065e0b8 * g_unk0065e0b8 + g_unk036eae00 * g_unk036eae00);
    g_unk036eae34 = g_unk0065e0b8 / r;
    g_unk036eae30 = g_unk036eae00 / r;
    g_unk036eae04 = g_unk036eae34;
    g_unk036eae08 = g_unk036eae30;
    xabs = abs(g_unk036eae34);
    yabs = abs(g_unk036eae30);
    if (xabs != 1.0f && yabs != 1.0f) {
        if (xabs > yabs) {
            yabs = (1.0f - xabs) * yabs + yabs;
            xabs = 1.0f;
        } else {
            xabs = (1.0f - yabs) * xabs + xabs;
            yabs = 1.0f;
        }
        if (g_unk036eae34 < 0.0f) {
            g_unk036eae34 = -xabs;
        } else {
            g_unk036eae34 = xabs;
        }
        if (g_unk036eae30 < 0.0f) {
            g_unk036eae30 = -yabs;
        } else {
            g_unk036eae30 = yabs;
        }
    }
    if (out_x != NULL) {
        *out_x = -g_unk036eae34;
    }
    if (out_y != NULL) {
        *out_y = -g_unk036eae30;
    }
}

float g_unk036eae3c;
float g_unk036eae40;
int g_unk036eae44;

/* The same sideways only. */
void FUN_005aa5e0(float *out_x, float *out_y) {
    int tick;
    float mx;
    int unused_2; /* never used: the original's frame has room for it */

    tick = GetTickCount();
    if (tick - g_unk036eae44 < 70) {
        if (out_x != NULL) {
            *out_x = -g_unk036eae40;
        }
        if (out_y != NULL) {
            *out_y = -g_unk036eae3c;
        }
        return;
    }
    g_unk036eae44 = tick;
    mx = -NuMouseReadXRel();
    g_unk036eae3c = 0.0f;
    g_unk036eae40 = mx / 32.0f;
    if (g_unk036eae40 < -1.0f) {
        g_unk036eae40 = -1.0f;
    }
    if (g_unk036eae40 > 1.0f) {
        g_unk036eae40 = 1.0f;
    }
    if (out_x != NULL) {
        *out_x = -g_unk036eae40;
    }
    if (out_y != NULL) {
        *out_y = -g_unk036eae3c;
    }
}

/* The direction in the way that is set. */
void NuStickMouse(float *out_x, float *out_y) {
    if (g_unk036eae10 == 0) {
        FUN_005aa150(out_x, out_y);
    } else if (g_unk036eae10 == 1) {
        FUN_005aa5e0(out_x, out_y);
    }
}

float g_unk036eadd4;
float g_unk036eadec;

/* The way that the mouse last moved, followed by at most 6000 (of 65536) a call. */
void FUN_005aa700(float *out_x, float *out_y) {
    float dx;
    float r;
    float xabs;
    int unused_1; /* these three are never used: the original's frame has room for them */
    int target;
    int unused_2;
    NUVEC rot;
    float yabs;
    NUVEC prev;
    int unused_3;
    float x;
    float y;
    float dy;
    int ang;

    y = -NuMouseReadYRel();
    x = -NuMouseReadXRel();
    r = x * x + y * y;
    if (g_unk0065e174 * g_unk0065e174 < r) {
        g_unk036eadec = x;
        g_unk036eadd4 = y;
    }
    r = sqrtf(g_unk036eadec * g_unk036eadec + g_unk036eadd4 * g_unk036eadd4);
    dx = g_unk036eadec / r;
    dy = g_unk036eadd4 / r;
    g_unk036eadec = dx;
    g_unk036eadd4 = dy;
    target = NuAtan2D(dx, dy);
    ang = NuAtan2D(g_unk0065e0b8, g_unk036eae00);
    ang = (ang - target + 0x8000) & 0xffff;
    prev.x = g_unk0065e0b8;
    prev.y = g_unk036eae00;
    prev.z = 0.0f;
    if (ang < 0x8000) {
        if (ang > 6000) {
            ang = -6000;
        } else {
            ang = -ang;
        }
        NuVecRotateZ(&rot, &prev, ang);
    } else {
        if (ang > 0xffff - 6000) {
            ang = 0xffff - ang;
        } else {
            ang = 6000;
        }
        NuVecRotateZ(&rot, &prev, ang);
    }
    dx = rot.x;
    dy = rot.y;
    r = sqrtf(dx * dx + dy * dy);
    dx = dx / r;
    dy = dy / r;
    g_unk0065e0b8 = dx;
    g_unk036eae00 = dy;
    xabs = abs(dx);
    yabs = abs(dy);
    if (xabs != 1.0f && yabs != 1.0f) {
        if (xabs > yabs) {
            yabs = (1.0f - xabs) * yabs + yabs;
            xabs = 1.0f;
        } else {
            xabs = (1.0f - yabs) * xabs + xabs;
            yabs = 1.0f;
        }
        if (dx < 0.0f) {
            dx = -xabs;
        } else {
            dx = xabs;
        }
        if (dy < 0.0f) {
            dy = -yabs;
        } else {
            dy = yabs;
        }
    }
    if (out_x != NULL) {
        *out_x = -dx;
    }
    if (out_y != NULL) {
        *out_y = -dy;
    }
}
