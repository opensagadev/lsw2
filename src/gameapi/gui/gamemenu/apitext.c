// from matohero src/gameapi/gui/gamemenu/apitext.c
#include "gameapi/gui/gamemenu/apitext.h"

#include "nu2api/nucore/nulang.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/numem.h"

NUQFNT *QFont2D;

NUQFNT *QFont2DLower;

NUQFNT *SmartTextFont;

int apitext_half_rgb = 1;

#define CURFONT() (SmartTextFont != NULL ? SmartTextFont : QFont2D)

#define IS_CONT(c) ((c) >= 0x80 && (c) <= 0xbf)

int TextStrLen(unsigned char *txtin) {
    int c;
    int i;

    i = 0;
    c = 0;
    while (txtin[i] != 0) {
        c++;
        i++;
        while (IS_CONT(txtin[i])) {
            i++;
        }
    }
    return c;
}

int TextFindStrPos(unsigned char *txtin, int pos) {
    int i;
    int c;

    i = 0;
    c = 0;
    if (pos == 0) {
        return 0;
    }
    while (txtin[i] != 0) {
        c++;
        i++;
        while (IS_CONT(txtin[i])) {
            i++;
        }
        if (pos == c) {
            break;
        }
    }
    return i;
}

#define MAKE_RGBA(r, g, b, a)                                                                                                              \
    (apitext_half_rgb != 0 ? (((((((b) & ~1) << 8) | (g)) & ~1) | (((a) << 8) << 9)) << 7) | ((r) >> 1)                                    \
                           : ((((((a) << 8) | (b)) << 8) | (g)) << 8) | (r))

void Text3DEx2(unsigned char *txtin, float x, float y, float z, float scalex, float scaley, float scalez, int align, unsigned char r,
               unsigned char g, unsigned char b, unsigned char a) {
    NUQFNT *oldFont;

    if (QFont2DLower != NULL) {
        oldFont = SmartTextFont;
        SmartTextFont = QFont2DLower;
        Text3DEx(txtin, x, y, z, scalex, scaley, scalez, align, r, g, b, a);
        SmartTextFont = oldFont;
    }
}

int FindNextBreak(unsigned char *txt, int start) {
    int len;
    int distance;
    int english;
    int ascii;
    unsigned char c;

    distance = 0;
    english = 0;
    if (NuLanguageGet() == 0) {
        english = 1;
    }
    len = NuStrLen((char *)txt);
    c = txt[start];
    while (IS_CONT(c)) {
        start--;
        c = txt[start];
    }
    c = txt[start];
    if ((c == ' ' && txt[start + 1] != '!' && txt[start + 1] != '?' && txt[start + 1] != ';' && txt[start + 1] != ':') ||
        (txt[start] == '.' && txt[start + 1] != '.') || txt[start] == '-' || c == ',') {
        return start;
    }
    ascii = c <= 0x7f;
    for (;;) {
        distance++;
        if (english && distance > 3 && !ascii) {
            break;
        }
        if (distance > 20) {
            break;
        }
        start++;
        if (start >= len) {
            return len;
        }
        c = txt[start];
        while (IS_CONT(c)) {
            start++;
            c = txt[start];
        }
        c = txt[start];
        if ((c == ' ' && txt[start + 1] != '!' && txt[start + 1] != '?' && txt[start + 1] != ';' && txt[start + 1] != ':') ||
            (txt[start] == '.' && txt[start + 1] != '.') || txt[start] == '-' || c == ',') {
            return start;
        }
        if (english && ((c <= 0x7f && !ascii) || (c >= 0x80 && ascii))) {
            break;
        }
    }
    if (txt[start] == '~') {
        if (start > 0 && txt[start - 1] == '~') {
            return start - 1;
        }
    } else if (start > 0 && txt[start - 1] == '~' && start > 1 && txt[start - 2] != '~') {
        start--;
    }
    return start;
}

void SmartTextEx2(unsigned char *txt, float x, float y, float z, float scalex, float scaley, float scalez, int align, unsigned char r,
                  unsigned char g, unsigned char b, float maxwidth, int maxlines, MESSAGEBOX *messagebox, int dummy, int alpha) {
    NUQFNT *oldFont;

    if (QFont2DLower != NULL) {
        oldFont = QFont2D;
        SmartTextFont = QFont2DLower;
        SmartTextEx(txt, x, y, z, scalex, scaley, scalez, align, r, g, b, maxwidth, maxlines, messagebox, dummy, alpha);
        SmartTextFont = oldFont;
    }
}

void SetQFont2D(void) {
    NuQFntSetCoordinateSystem(NUQFNT_CSMODE_NORMALISED);
    NuQFntSet(QFont2D);
    NuQFntSetSpaceWidth(QFont2D, 12.0f);
}

void Text3D(char *text, float x, float y, float z, float x_scale, float y_scale, float z_scale, unsigned int alignment, unsigned char red,
            unsigned char green, unsigned char blue) {
    Text3DEx(text, x, y, z, x_scale, y_scale, z_scale, alignment, red, green, blue, 128);
}

void SmartText(char *text, float x, float y, float z, float sx, float sy, float sz, int align, int red, int green, int blue,
               float max_width, int center) {
    SmartTextEx(text, x, y, z, sx, sy, sz, align, red, green, blue, max_width, center, NULL, 0, 128);
}
