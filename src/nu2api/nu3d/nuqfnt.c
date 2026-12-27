// from saga-pc src/nu2api/nu3d_includes.cpp
#include "nu2api/nu3d/nuqfnt.h"

void NuQFntPushPrintMode(NUQFNT_PRINTMODE mode) {
    if (NuQFntModeStackIndex < 16) {
        NuQFntModeStack[NuQFntModeStackIndex++] = NuQFntMode;
    }
    NuQFntMode = mode;
}

void NuQFntPopPrintMode(void) {
    if (NuQFntModeStackIndex > 0) {
        NuQFntMode = NuQFntModeStack[--NuQFntModeStackIndex];
    }
}

void NuQFntSetICGap(NUQFNT *font, float ic_gap) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font != NULL) {
        ((VUFNT *)font)->icgap = ic_gap;
    }
}

#define NUQFNT_CS_HALF_HEIGHT 2
#define NUQFNT_CS_640X224 3
#define NUQFNT_CS_UNIT_Y_DOWN 4
extern int nuqfnt_cs_mode;

int NuQFntSetCoordinateSystem(int mode) {
    int previous = nuqfnt_cs_mode;
    nuqfnt_cs_mode = mode;
    switch (mode) {
        case NUQFNT_CS_HALF_HEIGHT:
            qfnt_rezscale_w = 1.0f;
            qfnt_rezscale_h = 0.5f;
            qfnt_offscale_x = 1.0f;
            qfnt_offscale_y = 1.0f;
            qfnt_len_scale = 1.0f;
            qfnt_height_scale = 1.0f;
            break;
        case NUQFNT_CS_640X224:
            qfnt_rezscale_w = 320.0f;
            qfnt_rezscale_h = -112.0f;
            qfnt_offscale_x = 320.0f;
            qfnt_offscale_y = 112.0f;
            qfnt_len_scale = 0.003125f;
            qfnt_height_scale = -0.008928572f;
            break;
        case NUQFNT_CS_UNIT_Y_DOWN:
            qfnt_rezscale_w = 1.0f;
            qfnt_rezscale_h = 1.0f;
            qfnt_offscale_x = 0.0f;
            qfnt_offscale_y = 0.0f;
            qfnt_len_scale = 1.0f;
            qfnt_height_scale = -1.0f;
            break;
        default:
            qfnt_rezscale_w = 0.0625f;
            qfnt_rezscale_h = 0.0625f;
            qfnt_offscale_x = 0.0f;
            qfnt_offscale_y = 0.0f;
            qfnt_len_scale = 16.0f;
            qfnt_height_scale = 16.0f;
            break;
    }
    return previous;
}

void NuQFntPushCoordinateSystem(int mode) {
    if (NuQFntCSModeStackIndex < 16) {
        NuQFntCSModeStack[NuQFntCSModeStackIndex++] = nuqfnt_cs_mode;
    }
    NuQFntSetCoordinateSystem(mode);
}

unsigned short UnicodeToIndexFast(VUCHARIDX *map, int count, unsigned short unicode) {
    int middle = count / 2;
    int low;
    int high;
    if (unicode > map[count - 1].unicode) {
        return 0xffff;
    }
    low = 0;
    high = count - 1;
    while (map[middle].unicode != unicode) {
        if (high == low + 1) {
            if (map[high].unicode == unicode) {
                return map[high].index;
            }
            if (map[low].unicode == unicode) {
                return map[low].index;
            }
            return 0xffff;
        }
        if (map[middle].unicode > unicode) {
            high = middle;
            middle = (low + high) >> 1;
        } else if (map[middle].unicode < unicode) {
            low = middle;
            middle = (low + high) >> 1;
        } else if (high == low) {
            return 0xffff;
        }
    }
    return map[middle].index;
}

NUWCHAR NuQFntEncodeUnicodeChar(NUQFNT *font, NUWCHAR character) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font == NULL) {
        return 0xffff;
    }
    return UnicodeToIndexFast(((VUFNT *)font)->index_table.w, ((VUFNT *)font)->unicodetablesize, character);
}

void NuQFntUTF8toQCode(NUQFNT *font, char *text, NUWCHAR *encoded) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font == NULL) {
        return;
    }
    while (*text != '\0') {
        unsigned short character;
        text = (char *)NuUnicodeCharFromUTF8(&character, (unsigned char *)text);
        *encoded = NuQFntEncodeUnicodeChar(font, character);
        if (*encoded == 0xffff) {
            *encoded = NuQFntEncodeUnicodeChar(font, '?');
        }
        ++encoded;
    }
    *encoded = 0;
}

float NuQFntHeight(NUQFNT *font) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font == NULL) {
        return 0.0f;
    }
    return *((VUFNT *)font)->scale_y * ((VUFNT *)font)->height * qfnt_height_scale;
}

float NuQFntBaseline(NUQFNT *font) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font == NULL) {
        return 0.0f;
    }
    return *((VUFNT *)font)->scale_y * ((VUFNT *)font)->baseline * qfnt_height_scale;
}

extern float qfnt_justify_squash;
extern float qfnt_justify_stretch;

void NuQFntSetJustifiedTolerances(float squash, float stretch) {
    qfnt_justify_squash = 1.0f > squash ? 1.0f : squash;
    qfnt_justify_stretch = 1.0f > stretch ? 1.0f : stretch;
}

void Unk_00571a10(void) {
}

void Unk_00571a20(void) {
}

u8 Unk_00571a30(void) {
    return 32;
}

u8 Unk_00571a40(void) {
    return 32;
}

void Unk_00571a50(void) {
}

void Unk_00571a60(void) {
}

void Unk_00571a70(void) {
}

i32 Unk_00571a80(void) {
    return 1;
}

i32 Unk_00571a90(void) {
    return 1;
}

i32 Unk_00571aa0(void) {
    return 1;
}

void Unk_00571ab0(void) {
}

void Unk_00571ac0(void) {
}

i32 Unk_00571ad0(void) {
    return 1;
}

void Unk_00571ae0(void) {
}

void Unk_00571af0(void) {
}

void Unk_00571b00(void) {
}

void Unk_00571b10(void) {
}

i32 Unk_00571b20(void) {
    return 1;
}

i32 Unk_00571b30(void) {
    return 1;
}

i32 Unk_00571b40(void) {
    return 1;
}

i32 Unk_00571b50(void) {
    return 1;
}

i32 Unk_00571b60(void) {
    return 1;
}

void Unk_00571b70(void) {
}

void Unk_00571b80(void) {
}

i32 Unk_00571b90(void) {
    return 0;
}

void Unk_00571ba0(void) {
}

void Unk_00571bb0(void) {
}

i32 Unk_00571bc0(void) {
    return 0;
}

void NuQFntPrintW(NUQFNT *font, NUWCHAR *text) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font != NULL) {
        NuQFntPrintCharW(font, text, NuQFntMode);
    }
}

#define NUQFNT_MODE_2D 0x2

void NuQFntPrint2dW(VUFNT *font, unsigned short *text) {
    NuQFntPushPrintMode(NUQFNT_MODE_2D);
    NuQFntPrintW(font, text);
    NuQFntPopPrintMode();
}

void NuQFntPrint2dU(VUFNT *font, char *text) {
    NuQFntPushPrintMode(NUQFNT_MODE_2D);
    NuQFntPrintU(font, text);
    NuQFntPopPrintMode();
}

#define NUQFNT_MODE_3D 0x4

void NuQFntPrint3DW(VUFNT *font, unsigned short *text) {
    NuQFntPushPrintMode(NUQFNT_MODE_3D);
    NuQFntPrintW(font, text);
    NuQFntPopPrintMode();
}

void NuQFntPrint3DU(VUFNT *font, char *text) {
    NuQFntPushPrintMode(NUQFNT_MODE_3D);
    NuQFntPrintU(font, text);
    NuQFntPopPrintMode();
}

typedef struct font_stream_anchor_s {
    unsigned char prefix[4];
    unsigned char stream_anchor;
} FONT_STREAM_ANCHOR;

float NuQFntPrintJustifiedRSW(void *stream, VUFNT *font, unsigned short *text, float x, float y, float z, float sx, float sy, float width,
                              float line_spacing, unsigned int colour, NUMTX *matrix);

float NuQFntPrintJustifiedW(VUFNT *font, unsigned short *text, float x, float y, float z, float sx, float sy, float width,
                            float line_spacing, unsigned int colour, NUMTX *matrix) {
    if (font == NULL) {
        font = system_qfont;
    }
    if (font == NULL) {
        return 0.0f;
    }
    return NuQFntPrintJustifiedRSW(&((FONT_STREAM_ANCHOR *)font->mtl)->stream_anchor, font, text, x, y, z, sx, sy, width, line_spacing,
                                   colour, matrix);
}
