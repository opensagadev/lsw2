// from saga-pc src/legoapi/hint.cpp
#include "legogame/hint.h"

#include "legoapi/gamemessages.h"
#include "legoapi/levels.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/panel.h"

extern "C" {
#include "gameapi/gui/gamemenu/apitext.h"
#include "gameapi/gui/gamemenu/nuconfig.h"
#include "legoapi/utilities.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"

    extern float Fade;
    extern float KITPOSY;
    extern float smarttextex_longestwidth;
    extern int Done_AnyToggle;
    extern int Done_AnyBuildIt;
    extern int Done_AnyForce;
    extern int Done_AnyVehicleTakeOver;
    extern int Done_AnyBeastTakeOver;
    extern int Done_ATATTakeOver;
    extern int Done_AnyGrabberTakeOver;
    extern int Done_AnyGetOut;
    extern int Done_AnyGrab;
    extern int Done_AnyDroidPanel;
    extern int Done_AnyBHDroidPanel;
    extern int Done_AnyStormTrooperPanel;
    extern int Done_AnyBountyHunterPanel;
    extern int Done_AnyZipUp;
    extern int Done_AnyTag;
    extern int Done_FirstTag;
    extern int Done_AnyPush;
    extern int Done_YodaTakeOver;
    extern int Done_AnyTowCable;
    extern int Done_AnyTeleport;
    extern int Done_AnyLever;
    extern int Done_AnyTorpedo;
    extern int Done_AnyBHHatThrow;
}

HINT HintData[64] = {
    {600, 0, 0, 0, 7.5f, 15.0f, 0.0f},    {601, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {602, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {603, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {604, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {605, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {606, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {607, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {608, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {609, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {610, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {611, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {612, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {613, 1, 0, 0, 10.0f, 3.0f, 0.0f},
    {614, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {615, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {616, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {617, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {618, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {619, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {620, 0, 0, 0, 0.0f, 0.0f, 0.0f},     {621, 1, 0, 0, 10.0f, 3.0f, 0.0f},
    {622, 1, 0, 0, 20.0f, 3.0f, 0.0f},    {623, 0, 0, 0, 7.5f, 0.0f, 0.0f},
    {624, 0, 0, 0, 7.5f, 0.0f, 0.0f},     {625, 0, 0, 0, 7.5f, 0.0f, 0.0f},
    {626, 0, 0, 0, 0.0f, 0.0f, 0.0f},     {627, 0, 0, 0, 0.0f, 0.0f, 0.0f},
    {628, 0, 0, 0, 0.0f, 0.0f, 0.0f},     {630, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {631, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {632, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {633, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {634, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {635, 0, 0, 100, 10.0f, 3.0f, 0.0f},  {636, 0, 0, 100, 10.0f, 3.0f, 0.0f},
    {637, 0, 0, 100, 10.0f, 3.0f, 0.0f},  {638, 0, 0, 100, 10.0f, 3.0f, 0.0f},
    {639, 0, 0, 100, 10.0f, 3.0f, 0.0f},  {640, 0, 0, 100, 10.0f, 3.0f, 0.0f},
    {641, 0, 0, 100, 10.0f, 3.0f, 0.0f},  {642, 0, 0, 100, 10.0f, 3.0f, 0.0f},
    {643, 0, 0, 1000, 10.0f, 3.0f, 0.0f}, {644, 0, 0, 0, 0.0f, 0.0f, 0.0f},
    {645, 0, 0, 0, 0.0f, 0.0f, 0.0f},     {646, 0, 0, 0, 0.0f, 0.0f, 0.0f},
    {647, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {648, 0, 0, 0, 10.0f, 4.0f, 0.0f},
    {649, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {650, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {651, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {652, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {653, 0, 0, 0, 5.0f, 10.0f, 0.0f},    {654, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {655, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {656, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {657, 0, 0, 0, 10.0f, 4.0f, 0.0f},    {658, 0, 0, 0, 10.0f, 4.0f, 0.0f},
    {659, 0, 0, 0, 10.0f, 4.0f, 0.0f},    {696, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {697, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {-1},
};
float HINTY = -0.7f;
float HINTMESSAGEX = 0.09f;
float HINTMESSAGESCALE = 0.5f;
float HINTICONSCALE = 0.5f;
unsigned char HintRGB[5][3] = {{255, 0, 0}, {0, 255, 0}, {0, 127, 255}, {127, 0, 255}, {255, 255, 0}};
int i_hintrgb = 2;
HINT *Hint;
float HintAlpha;

extern "C" HINT *FindHint(int id) {
    HINT *hint;

    for (hint = HintData; hint->id != -1; hint++) {
        if (hint->id == id) {
            return hint;
        }
    }
    return NULL;
}

extern "C" void ClearHintsAndDoneFlags(void) {
    int i;

    Done_AnyToggle = 0;
    Done_AnyBuildIt = 0;
    Done_AnyForce = 0;
    Done_AnyVehicleTakeOver = 0;
    Done_AnyBeastTakeOver = 0;
    Done_ATATTakeOver = 0;
    Done_AnyGrabberTakeOver = 0;
    Done_AnyGetOut = 0;
    Done_AnyGrab = 0;
    Done_AnyDroidPanel = 0;
    Done_AnyBHDroidPanel = 0;
    Done_AnyStormTrooperPanel = 0;
    Done_AnyBountyHunterPanel = 0;
    Done_AnyZipUp = 0;
    Done_AnyTag = 0;
    Done_FirstTag = 0;
    Done_AnyPush = 0;
    Done_YodaTakeOver = 0;
    Done_AnyTowCable = 0;
    Done_AnyTeleport = 0;
    Done_AnyLever = 0;
    Done_AnyTorpedo = 0;
    Done_AnyBHHatThrow = 0;
    for (i = 0; i < 64; i++) {
        HintData[i].flags &= ~2;
    }
}

extern "C" int CurrentHintId(void) {
    if (Hint != NULL) {
        return Hint->id;
    }
    return -1;
}

extern "C" float CurrentHintAlpha(void) {
    float alpha;
    float start;

    if (Hint == NULL) {
        return 0.0f;
    }
    alpha = 1.0f;
    if (Hint->duration > 0.0f) {
        start = Hint->duration - 0.5f;
        if (HintTime >= start) {
            alpha = 1.0f - (HintTime - start) / (Hint->duration - start);
            if (alpha <= 0.0f) {
                alpha = 0.0f;
            }
        }
    }
    return alpha * HintAlpha;
}

extern "C" void ResetHints(void) {
    HINT *hint;

    for (hint = HintData; hint->id != -1; hint++) {
        hint->wait = 0.0f;
    }
    i_hintrgb = 2;
    HintAlpha = 0.0f;
    HintTime = 0.0f;
    Hint = NULL;
}

extern "C" int HintAvailable(int id) {
    HINT *hint;
    int i;

    if (Hint != NULL && Hint->id == id) {
        return 0;
    }
    if (id >= 0 && id < 0x621 && TTab[id] != NULL) {
        hint = FindHint(id);
        if (hint != NULL) {
            i = hint - HintData;
            if (!(Game.hints_done[i / 32] & 1 << (i & 31)) && !(hint->wait > 0.0f)) {
                return 1;
            }
        }
    }
    return 0;
}

extern "C" int HintComplete(int id) {
    HINT *hint;
    int i;

    if (id >= 0 && id < 0x621 && TTab[id] != NULL) {
        hint = FindHint(id);
        if (hint != NULL) {
            i = hint - HintData;
            if (Game.hints_done[i / 32] & 1 << (i & 31)) {
                return 1;
            }
        }
    }
    return 0;
}

extern "C" void SetHintComplete(int id) {
    HINT *hint = FindHint(id);
    int i;

    if (hint != NULL) {
        i = hint - HintData;
        Game.hints_done[i / 32] |= 1 << (i & 31);
    }
}

extern "C" void SetHint(int id, int force) {
    HINT *hint;
    int i;
    int colour;

    if (Hint != NULL && Hint->id == id) {
        return;
    }
    if (id >= 0 && id < 0x621 && TTab[id] != NULL) {
        hint = FindHint(id);
        if (hint != NULL) {
            i = hint - HintData;
            if (force || (!(Game.hints_done[i / 32] & 1 << (i & 31)) && !(hint->wait > 0.0f))) {
                Hint = hint;
                HintTime = 0.0f;
                HintAlpha = 0.0f;
                if (!force && hint->flags & 1) {
                    Game.hints_done[i / 32] |= 1 << (i & 31);
                }
                do {
                    colour = qrand() / 16384;
                } while (colour == i_hintrgb);
                i_hintrgb = colour;
                Hint->wait = Hint->repeat_delay;
            }
        }
    } else {
        Hint = NULL;
    }
}

extern "C" void CancelHint(void) {
    float start;

    if (Hint != NULL) {
        if (Hint->duration != 0.0f) {
            start = Hint->duration - 0.5f;
            if (HintTime < start) {
                HintTime = start;
            }
        }
        Hint->wait = 0.0f;
    }
}

extern "C" void ExpandHintMessage(char *input, char *output) {
    char token[256];
    char expanded[64];
    char *character;
    int length;

    *output = '\0';
    while (*input != '\0') {
        if (*input == '[') {
            token[0] = *input;
            length = 1;
            while (input[length] != '\0' && input[length] != ']') {
                token[length] = input[length];
                length++;
            }
            if (input[length] != '\0') {
                token[length++] = ']';
                token[length] = '\0';
                length = NuStrLen(token);
                if (length > 0 && ExpandButtonString(token, expanded) != 0) {
                    for (character = expanded; *character != '\0'; character++) {
                        *output = *character;
                        output[1] = '\0';
                        output++;
                    }
                    NuStrCat(output, expanded);
                    input += length;
                    continue;
                }
            }
            *output = *input;
            output[1] = '\0';
            output++;
            input++;
        } else {
            *output = *input;
            output[1] = '\0';
            output++;
            input++;
        }
    }
    *output = '\0';
}

extern "C" void SpeederChase_DrawMeleeTargets(i16 *targets, unsigned char *defeated, int count) {
    float size;
    float dx;
    float alpha;
    float columns;
    float slide;
    float left;
    float right;
    int half;
    int i;

    if (Fade != -0.1f || count <= 0) {
        return;
    }
    alpha = statstime;
    size = BOSSICONSIZE;
    dx = MELEEICONDX;
    slide = SuperStory ? 1.0f : minikittime;
    half = (count + 1) / 2;
    columns = (float)half;
    slide = 1.0f - (NU_SIN_LUT_F(slide * 32768.0f + 16384.0f) + 1.0f) * 0.5f;
    if (count & 1) {
        left = -((MELEEICONDX * 0.5f + 0.4f - columns * 0.05f) * slide);
        right = (0.4f - MELEEICONDX * 0.5f - (columns - 1.0f) * 0.05f) * slide + MELEEICONDX;
    } else {
        slide = (0.4f - columns * 0.05f) * slide;
        left = MELEEICONDX * -0.5f - slide;
        right = MELEEICONDX * 0.5f + slide;
    }
    alpha *= 1.0f - CurrentHintAlpha();
    for (i = 0; i < count; i++) {
        float icon_alpha = (defeated[i] ? 0.25f : 1.0f) * alpha;
        if (i < half) {
            DrawPlayerIcon(targets[i], left, KITPOSY, 0.0f, size, 0x1c9, icon_alpha, icon_alpha, 1);
            left -= dx;
        } else {
            DrawPlayerIcon(targets[i], right, KITPOSY, 0.0f, size, 0x1c9, icon_alpha, icon_alpha, 1);
            right += dx;
        }
    }
}

extern "C" void DrawHint(int max_lines) {
    char text[1024];
    float alpha;
    float icon_x;
    NUVEC position;
    float phase;
    int align;
    int colour;
    int r;
    int g;
    int b;

    if (Hint == NULL || Fade != -0.1f) {
        return;
    }
    alpha = CurrentHintAlpha();
    if (!(alpha > 0.0f)) {
        return;
    }
    if (WORLD->current_level->flags & LEVEL_STATUS) {
        position.x = 0.0f;
        position.y = STATUSHINTY;
        align = 0;
    } else if (WORLD->level_idx == 0xb0 && ((Hint->id >= 0x272 && Hint->id <= 0x274) || (Hint->id >= 0x284 && Hint->id <= 0x286))) {
        position.x = 0.0f;
        position.y = HINTY;
        align = 0;
    } else {
        position.x = -ICONX;
        position.x += HINTMESSAGEX;
        position.y = HINTY;
        align = 2;
    }
    position.z = 1.0f;
    icon_x = -ICONX;
    if (TTab[Hint->id] != NULL) {
        ExpandHintMessage(TTab[Hint->id], text);
        phase = NuFmod(GlobalTimer.time_elapsed_mod_seconds, 0.5f) * 2.0f;
        phase = NU_SIN_LUT_F(phase * 65536.0f) * 0.5f;
        phase += 0.5f;
        if ((NewGoldBrickHint[0] != NULL && Hint->id == NewGoldBrickHint[0]->id) ||
            (NewGoldBrickHint[1] != NULL && Hint->id == NewGoldBrickHint[1]->id) ||
            (NewGoldBrickHint[2] != NULL && Hint->id == NewGoldBrickHint[2]->id)) {
            colour = 4;
        } else {
            colour = i_hintrgb;
        }
        r = (int)(((HintRGB[colour][0] + 255.0f) * 0.5f - HintRGB[colour][0]) * phase + HintRGB[colour][0]);
        g = (int)(((HintRGB[colour][1] + 255.0f) * 0.5f - HintRGB[colour][1]) * phase + HintRGB[colour][1]);
        b = (int)(((HintRGB[colour][2] + 255.0f) * 0.5f - HintRGB[colour][2]) * phase + HintRGB[colour][2]);
        if (max_lines == -1) {
            max_lines = 3;
        }
        if (align == 0) {
            SmartTextEx((unsigned char *)text, position.x, position.y, position.z, HINTMESSAGESCALE, HINTMESSAGESCALE, HINTMESSAGESCALE,
                        align, r, g, b, 1.4f, max_lines, NULL, 0, (int)(alpha * 128.0f));
            icon_x = -(smarttextex_longestwidth * 0.5f) - 0.075f;
        } else {
            SmartTextEx((unsigned char *)text, position.x, position.y, position.z, HINTMESSAGESCALE, HINTMESSAGESCALE, HINTMESSAGESCALE,
                        align, r, g, b, 2.0f - (position.x + 1.0f) - 0.15f, max_lines, NULL, 0, (int)(alpha * 128.0f));
        }
    }
    if (WORLD->level_objects[500].active) {
        icon_x = (icon_x - -1.1f) * NU_SIN_LUT_F(alpha * 16384.0f);
        icon_x += -1.1f;
        DrawPanel3DObjectNoAlpha(icon_x, position.y, position.z, HINTICONSCALE, HINTICONSCALE, HINTICONSCALE, 0,
                                 (int)(65536.0f * (NuFmod(GameTimer.time_elapsed, 2.5f) / 2.5f)), 0, &WORLD->level_objects[500].special, 2);
        if (align == 0) {
            DrawPanel3DObjectNoAlpha(-icon_x, position.y, position.z, HINTICONSCALE, HINTICONSCALE, HINTICONSCALE, 0,
                                     (int)(65536.0f * (NuFmod(GameTimer.time_elapsed, 2.5f) / 2.5f)), 0, &WORLD->level_objects[500].special,
                                     2);
        }
    }
}

extern "C" int ExpandButtonString(char *name, char *output) {
    if (NuStrICmp(name, "[TAG]") == 0 || NuStrICmp(name, "[TRIANGLE]") == 0 || NuStrICmp(name, "[T]") == 0) {
        NuStrCpy(output, GetButtonIconString(8, TTab[0x330], TTab[0x331]));
        return 1;
    } else if (NuStrICmp(name, "[ACTION]") == 0 || NuStrICmp(name, "[SQUARE]") == 0 || NuStrICmp(name, "[S]") == 0) {
        NuStrCpy(output, GetButtonIconString(11, TTab[0x330], TTab[0x331]));
        return 1;
    } else if (NuStrICmp(name, "[SPECIAL]") == 0 || NuStrICmp(name, "[CIRCLE]") == 0 || NuStrICmp(name, "[O]") == 0) {
        NuStrCpy(output, GetButtonIconString(9, TTab[0x330], TTab[0x331]));
        return 1;
    } else if (NuStrICmp(name, "[JUMP]") == 0 || NuStrICmp(name, "[CROSS]") == 0 || NuStrICmp(name, "[X]") == 0) {
        NuStrCpy(output, GetButtonIconString(10, TTab[0x330], TTab[0x331]));
        return 1;
    } else if (NuStrICmp(name, "[TOGGLELEFT]") == 0) {
        NuStrCpy(output, GetButtonIconString(16, TTab[0x330], TTab[0x331]));
        return 1;
    } else if (NuStrICmp(name, "[TOGGLERIGHT]") == 0) {
        NuStrCpy(output, GetButtonIconString(18, TTab[0x330], TTab[0x331]));
        return 1;
    }
    return 0;
}
