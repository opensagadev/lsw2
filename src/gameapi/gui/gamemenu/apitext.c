// from matohero src/gameapi/gui/gamemenu/apitext.c
#include "gameapi/gui/gamemenu/apitext.h"

#include "nu2api/nu3d/numtl.h"
#include "nu2api/nucore/nulang.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nustring.h"

/* gameapi/gui/gamemenu/apitext.c: text for the menus (PS2 names). The PC build
 * has no LoadGameFont/UnloadGameFont, MessageBox or Debug_Print here. */

/* Not in this file: the button-icon string for "[L]"/"[R]", and apimenu.c's
 * flag that stops drawing. */
char *GetButtonIconString(int button, char *a, char *b);
extern int MenuStopDraw;
extern int menu_flash;

NUMTL *MessageMtl;

static int MessageMtlInit;

NUQFNT *NuQFntDuplicate(NUQFNT *font, int type, int plane, VARIPTR *buff, VARIPTR *buffend);

NUQFNT *QFont2D;

NUQFNT *QFont2DLower;

NUQFNT *QFont2DZ;

NUQFNT *QFont3D;

NUQFNT *QFont3DZ;

static int create_qfont2dlower;

static int create_qfont2dz;

static int create_qfont3d;

int create_qfont3dz;

NUQFNT *SmartTextFont;

static int font_loaded;

static int followon_line;

static int smarttext_fwn;

static float QFONTSCALEX = 1.0f;

static float QFONTSCALEY = 1.0f;

static float DEFAULTMAXSMARTFONTWIDTH = 1.5f;

static unsigned char text_preset_r[12] = {0x80, 0x80, 0x00, 0x00, 0x00, 0x80, 0x80, 0x80, 0x00, 0x00, 0x00, 0x00};

static unsigned char text_preset_g[12] = {0x80, 0x00, 0x80, 0x00, 0x80, 0x00, 0x80, 0x60, 0x00, 0x00, 0x00, 0x00};

static unsigned char text_preset_b[12] = {0x80, 0x00, 0x00, 0x80, 0x80, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

int apitext_half_rgb = 1;

float smarttextex_longestwidth;

float text3d_height;

float text3d_width;

#define CURFONT() (SmartTextFont != NULL ? SmartTextFont : QFont2D)

#define IS_CONT(c) ((c) >= 0x80 && (c) <= 0xbf)

/* Packs a text colour; apitext_half_rgb halves its red, green and blue. */
#define SET_RGBA(colour, r, g, b, a)                                                                                                       \
    if (apitext_half_rgb != 0) {                                                                                                           \
        colour = ((((((a) << 8) | ((b) >> 1)) << 8) | ((g) >> 1)) << 8) | ((r) >> 1);                                                      \
    } else {                                                                                                                               \
        colour = ((((((a) << 8) | (b)) << 8) | (g)) << 8) | (r);                                                                           \
    }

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

void Text3DStringEncode(unsigned char *txtin, NUWCHAR *txtout) {
    NUWCHAR w;

    while (*txtin != 0) {
        txtin = NuUnicodeCharFromUTF8(&w, txtin);
        if (w == '~') {
            if (*txtin == 0) {
                break;
            }
            txtin = NuUnicodeCharFromUTF8(&w, txtin);
        } else {
            *txtout = NuQFntEncodeUnicodeChar(CURFONT(), w);
            if (*txtout == (NUWCHAR)-1) {
                NuUnicodeCharFromUTF8(&w, "\xe2\x96\xa1");
                *txtout = NuQFntEncodeUnicodeChar(CURFONT(), w);
                if (*txtout == (NUWCHAR)-1) {
                    if (menu_flash != 0) {
                        *txtout = NuQFntEncodeUnicodeChar(CURFONT(), '?');
                    } else {
                        *txtout = NuQFntEncodeUnicodeChar(CURFONT(), ' ');
                    }
                }
            }
            txtout++;
        }
    }
    *txtout = 0;
}

void TextDecode(unsigned char *txtin, unsigned char *txtout) {
    int j;
    char *s;
    unsigned char *p;

    j = 0;
    if (*txtin != 0) {
        p = txtin;
        do {
            if (*p == '[') {
                p++;
                if (*p == 'L') {
                    s = GetButtonIconString(0x10, "P1", "P2");
                    if (j < 0x200 - NuStrLen(s)) {
                        NuStrCpy(txtout + j, s);
                        j += NuStrLen(s);
                    }
                } else if (*p == 'R') {
                    s = GetButtonIconString(0x12, "P1", "P2");
                    if (j < 0x200 - NuStrLen(s)) {
                        NuStrCpy(txtout + j, s);
                        j += NuStrLen(s);
                    }
                }
            } else {
                if (*p == '_') {
                    txtout[j] = ' ';
                } else {
                    txtout[j] = *p;
                }
                j++;
                if (j >= 0x200) {
                    j = 0x1ff;
                }
            }
            p++;
        } while (*p != 0);
    }
    txtout[j] = 0;
}

void Text3DEx(unsigned char *txtin, float x, float y, float z, float scalex, float scaley, float scalez, int align, unsigned char r,
              unsigned char g, unsigned char b, unsigned char a) {
    unsigned char substr[8][512];
    int currentsubstr;
    unsigned int rgba[8];
    float width;
    int i;
    int j;
    NUWCHAR wtxt[512];
    unsigned char txt[512];
    float height;
    float halfheight;

    text3d_width = 0.0f;
    text3d_height = 0.0f;
    if (font_loaded == 0 || txtin == NULL || *txtin == 0 || MenuStopDraw != 0 || x < -2.0f || x > 2.0f || y < -2.0f || y > 2.0f) {
        return;
    }
    {
        if (smarttext_fwn != 0) {
            NuQFntPushPrintMode(3);
        } else {
            NuQFntPushPrintMode(2);
        }
        TextDecode(txtin, txt);
        if (followon_line == 0) {
            NuQFntSet(CURFONT());
        }
        Text3DStringEncode(txt, wtxt);
        NuQFntSetScale(CURFONT(), QFONTSCALEX * scalex, QFONTSCALEY * scaley);
        text3d_width = NuQFntPrintLenW(CURFONT(), wtxt);
        width = text3d_width;
        text3d_height = NuQFntHeight(CURFONT());
        height = text3d_height;
        halfheight = height * 0.5f;
        y = y - halfheight;
        if ((align & 4) != 0) {
            y = y - halfheight;
        } else if ((align & 1) != 0) {
            y = halfheight + y;
        }
        if ((align & 2) == 0) {
            if ((align & 8) != 0) {
                x = x - width;
            } else {
                x = x - width * 0.5f;
            }
        }
        j = 0;
        currentsubstr = 0;
        SET_RGBA(rgba[0], r, g, b, a);
        if (txt[0] != 0) {
            unsigned char *p = txt;
            do {
                if (*p == '~') {
                    p++;
                    substr[currentsubstr][j] = 0;
                    currentsubstr++;
                    if (currentsubstr < 8) {
                        j = 0;
                        if (*p == '~') {
                            SET_RGBA(rgba[currentsubstr], r, g, b, a);
                        } else {
                            int c = *p - '0';
                            if (r == 0 && g == 0 && b == 0) {
                                rgba[currentsubstr] = a << 24;
                            } else if (apitext_half_rgb != 0) {
                                rgba[currentsubstr] = ((((((a) << 8) | text_preset_b[c]) << 8) | text_preset_g[c]) << 8) | text_preset_r[c];
                            } else {
                                rgba[currentsubstr] = ((text_preset_r[c] * 2) & 0xff) | ((text_preset_g[c] * 512) & 0xff00) |
                                                      ((text_preset_b[c] * 131072) & 0xff0000) | (a << 24);
                            }
                        }
                    } else {
                        currentsubstr--;
                    }
                } else {
                    substr[currentsubstr][j++] = *p;
                    if (j >= 0x200) {
                        j = 0x1ff;
                    }
                }
                p++;
            } while (*p != 0);
        }
        substr[currentsubstr][j] = 0;
        for (i = 0; i <= currentsubstr; i++) {
            Text3DStringEncode(substr[i], wtxt);
            width = NuQFntPrintLenW(CURFONT(), wtxt);
            if (i != 0 || followon_line == 0) {
                NuQFntSetColour(CURFONT(), rgba[i]);
            }
            NuQFntMove(CURFONT(), x, y, z);
            NuQFntPrintW(CURFONT(), wtxt);
            x = x + width;
        }
        NuQFntPopPrintMode();
    }
}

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

int FindNearestBreak(unsigned char *txt, int start) {
    int after;
    int before;
    int distance;
    int len;
    int english;
    int ascii;
    unsigned char c;

    english = 0;
    if (NuLanguageGet() == 0) {
        english = 1;
    }
    c = txt[start];
    while (IS_CONT(c)) {
        start--;
        c = txt[start];
    }
    c = txt[start];
    if ((c == ' ' && txt[start + 1] != '!' && txt[start + 1] != '?' && txt[start + 1] != ';' && txt[start + 1] != ':') ||
        (txt[start] == '.' && txt[start + 1] != '.') || c == '-' || txt[start] == ',') {
        return start;
    }
    before = start;
    after = start;
    distance = 0;
    ascii = c <= 0x7f;
    len = NuStrLen((char *)txt);
    for (;;) {
        distance++;
        if ((english && distance > 3 && !ascii) || distance > 10) {
            break;
        }
        if (before < len - 1) {
            before++;
        }
        c = txt[before];
        while (IS_CONT(c)) {
            before++;
            c = txt[before];
        }
        if (after > 0) {
            after--;
        }
        c = txt[after];
        while (IS_CONT(c)) {
            after--;
            c = txt[after];
        }
        c = txt[before];
        if (c == ' ' && txt[before + 1] != '!' && txt[before + 1] != '?' && txt[before + 1] != ';' && txt[before + 1] != ':') {
            return before;
        }
        if ((txt[before] == '.' && txt[before + 1] != '.') || c == '-' || c == ',') {
            return before;
        }
        if (english && ((c <= 0x7f && !ascii) || (c >= 0x80 && ascii))) {
            if (txt[before] == '~') {
                if (before > 0 && txt[before - 1] == '~') {
                    before--;
                }
            } else if (before > 0 && txt[before - 1] == '~' && before > 1 && txt[before - 2] != '~') {
                before--;
            }
            return before;
        }
        c = txt[after];
        if (c == ' ' && txt[after + 1] != '!' && txt[after + 1] != '?' && txt[after + 1] != ';' && txt[after + 1] != ':') {
            return after;
        }
        if ((txt[after] == '.' && txt[after + 1] != '.') || c == '-' || c == ',') {
            return after;
        }
        if (english && ((c <= 0x7f && !ascii) || (c >= 0x80 && ascii))) {
            if (txt[after] == '~') {
                if (after > 0 && txt[after - 1] == '~') {
                    after--;
                }
            } else if (after > 0 && txt[after - 1] == '~' && after > 1 && txt[after - 2] != '~') {
                after--;
            }
            return after;
        }
    }
    if (txt[start] == '~') {
        if (start > 0 && txt[start - 1] == '~') {
            start--;
        }
    } else if (start > 0 && txt[start - 1] == '~' && start > 1 && txt[start - 2] != '~') {
        start--;
    }
    return start;
}

void MessageBoxInitMtl(void) {
    MessageMtl = NuMtlCreate(1);
    MessageMtl->attrib.zmode = 3;
    MessageMtl->attrib.filter = 1;
    MessageMtl->attrib.lighting = 2;
    MessageMtl->attrib.utc = 1;
    MessageMtl->attrib.vtc = 1;
    MessageMtl->attrib.colour = 1;
    MessageMtl->attrib.alpha = 1;
    NuMtlUpdate(MessageMtl);
    MessageMtlInit = 1;
}

void SmartTextEx(unsigned char *txt, float x, float y, float z, float scalex, float scaley, float scalez, int align, unsigned char r,
                 unsigned char g, unsigned char b, float maxwidth, int maxlines, MESSAGEBOX *messagebox, int dummy, int alpha) {
    float newscalex;
    float height;
    float width;
    int i;
    int splits;
    unsigned char array[8][512];
    unsigned char tstr[512];
    int len;
    int ulen;
    float newy;
    float longestwidth;
    int newlines;
    int longestline;
    NUWCHAR wtxt[512];
    int lbreak;
    int rbreak;
    int bitlen;
    int oversize;
    unsigned char c;
    int test_rbreak;

    longestline = -1;
    if (0 == font_loaded || txt == NULL || *txt == 0 || MenuStopDraw != 0) {
        return;
    }
    Text3DStringEncode(txt, wtxt);
    NuQFntSetScale(CURFONT(), QFONTSCALEX * scalex, QFONTSCALEY * scaley);
    width = NuQFntPrintLenW(CURFONT(), wtxt);
    height = NuQFntHeight(CURFONT());
    if (maxwidth <= 0.0f) {
        maxwidth = DEFAULTMAXSMARTFONTWIDTH;
    }
    newlines = 0;
    i = 0;
    c = txt[0];
    while (c != 0) {
        if (c == '\\') {
            i++;
            if (txt[i] == 'n') {
                newlines++;
            }
        }
        i++;
        while (IS_CONT(txt[i])) {
            i++;
        }
        c = txt[i];
    }
    splits = (int)(width / maxwidth);
    if (width / (float)(splits + 1) > 0.9f * maxwidth) {
        splits++;
    }
    oversize = 0;
    if (maxlines > 8) {
        maxlines = 8;
    }
    if (maxlines > 0) {
        if (splits + 1 > maxlines) {
            splits = maxlines - 1;
            oversize = 1;
        }
    }
    ulen = TextStrLen(txt);
    len = NuStrLen((char *)txt);
    longestwidth = 0.0f;
    if (newlines > 0) {
        for (i = 0, rbreak = 0; i <= newlines; i++) {
            if (i == 0) {
                lbreak = 0;
            } else {
                lbreak = rbreak + 3;
            }
            while (txt[lbreak] == ' ') {
                lbreak++;
            }
            rbreak = lbreak;
            while (rbreak < len && (txt[rbreak] != '\\' || txt[rbreak + 1] != 'n')) {
                rbreak++;
            }
            rbreak--;
            bitlen = rbreak - lbreak + 1;
            if (bitlen > 0x1ff) {
                bitlen = 0x1ff;
            }
            NuMemMove(array[i], txt + lbreak, bitlen);
            array[i][bitlen] = 0;
            Text3DStringEncode(array[i], wtxt);
            width = NuQFntPrintLenW(CURFONT(), wtxt);
            if (width > longestwidth) {
                longestwidth = width;
                longestline = i;
            }
        }
        splits = newlines;
    } else {
        if (splits > 0) {
            if ((align & 10) == 0 || oversize != 0) {
                for (i = 0; i <= splits; i++) {
                    if (i == 0) {
                        lbreak = 0;
                    } else {
                        lbreak = FindNearestBreak(txt, TextFindStrPos(txt, (ulen / (splits + 1)) * i));
                    }
                    if (i == splits) {
                        rbreak = len;
                    } else {
                        rbreak = FindNearestBreak(txt, TextFindStrPos(txt, (ulen / (splits + 1)) * (i + 1)));
                    }
                    if (txt[rbreak] != '-' && txt[rbreak] != '.' && txt[rbreak] != ',') {
                        rbreak--;
                    }
                    while (txt[rbreak] == ' ') {
                        rbreak--;
                    }
                    for (; txt[lbreak] == ' ' || txt[lbreak] == '-' || txt[lbreak] == '.' || txt[lbreak] == ','; lbreak++) {
                    }
                    bitlen = rbreak - lbreak + 1;
                    if (bitlen > 0x1ff) {
                        bitlen = 0x1ff;
                    }
                    NuMemMove(array[i], txt + lbreak, bitlen);
                    array[i][bitlen] = 0;
                    Text3DStringEncode(array[i], wtxt);
                    width = NuQFntPrintLenW(CURFONT(), wtxt);
                    if (width > longestwidth) {
                        longestwidth = width;
                        longestline = i;
                    }
                }
            } else {
                for (i = 0, rbreak = 0; i <= splits; i++) {
                    lbreak = i == 0 ? 0 : rbreak + 1;
                    while (txt[lbreak] == ' ') {
                        lbreak++;
                    }
                    test_rbreak = lbreak;
                    width = 0.0f;
                    if (i == splits) {
                        rbreak = len - 1;
                    } else {
                        while (width < maxwidth) {
                            rbreak = test_rbreak;
                            test_rbreak = rbreak + 1;
                            while (txt[test_rbreak] == ' ') {
                                test_rbreak++;
                            }
                            if (test_rbreak == len) {
                                rbreak = test_rbreak - 1;
                                break;
                            }
                            test_rbreak = FindNextBreak(txt, test_rbreak);
                            if (txt[test_rbreak] != '-' && txt[test_rbreak] != '.' && txt[test_rbreak] != ',') {
                                test_rbreak--;
                            }
                            while (txt[test_rbreak] == ' ') {
                                test_rbreak--;
                            }
                            bitlen = test_rbreak - lbreak + 1;
                            if (bitlen > 0x1ff) {
                                bitlen = 0x1ff;
                            }
                            NuMemMove(tstr, txt + lbreak, bitlen);
                            tstr[bitlen] = 0;
                            Text3DStringEncode(tstr, wtxt);
                            width = NuQFntPrintLenW(CURFONT(), wtxt);
                        }
                    }
                    bitlen = rbreak - lbreak + 1;
                    if (bitlen > 0x1ff) {
                        bitlen = 0x1ff;
                    }
                    NuMemMove(array[i], txt + lbreak, bitlen);
                    array[i][bitlen] = 0;
                    Text3DStringEncode(array[i], wtxt);
                    width = NuQFntPrintLenW(CURFONT(), wtxt);
                    if (width > longestwidth) {
                        longestwidth = width;
                        longestline = i;
                    }
                }
            }
        } else {
            longestwidth = width;
        }
    }
    if (0 == array[splits][0]) {
        splits--;
    }
    smarttextex_longestwidth = longestwidth;
    if (longestwidth > maxwidth) {
        smarttextex_longestwidth = maxwidth;
        newscalex = (maxwidth / longestwidth) * scalex;
    } else {
        newscalex = scalex;
    }
    if (messagebox != NULL) {
        NuQFntSetScale(CURFONT(), newscalex, scaley);
        if (longestline > -1) {
            Text3DStringEncode(array[longestline], wtxt);
            width = NuQFntPrintLenW(CURFONT(), wtxt);
        } else {
            width = longestwidth;
        }
        messagebox->pos.x = x;
        messagebox->pos.y = y;
        messagebox->width = width;
        messagebox->height = (float)(splits + 1) * height * -1.0f;
    }
    followon_line = 0;
    if (dummy == 0) {
        if (splits > 0) {
            for (i = 0; i <= splits; i++) {
                newy = align & 1   ? (float)i * height + y
                       : align & 4 ? (float)i * height + (y - (float)splits * height)
                                   : (float)i * height + (y - (float)splits * height * 0.5f);
                if (i != 0) {
                    followon_line = 1;
                }
                Text3DEx(array[i], x, newy, z, newscalex, scaley, scalez, align, r, g, b, alpha);
            }
        } else {
            Text3DEx(txt, x, y, z, newscalex, scaley, scalez, align, r, g, b, alpha);
        }
    }
    followon_line = 0;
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

void SmartTextSetFont(void *font) {
    SmartTextFont = font;
    font_loaded = 1;
}

NUQFNT *LoadGameFont(char *path, char *texture_path, VARIPTR *buff, VARIPTR *buffend, int plane) {
    QFont2D = NuQFntLoadPtr(path, texture_path, 4, plane, buff, buffend);
    if (create_qfont2dlower != 0) {
        QFont2DLower = NuQFntDuplicate(QFont2D, 4, plane - 1, buff, buffend);
    }
    if (create_qfont2dz != 0) {
        QFont2DZ = NuQFntDuplicate(QFont2D, 4, 0x40000, buff, buffend);
    }
    if (create_qfont3d != 0) {
        QFont3D = NuQFntDuplicate(QFont2D, 0x18, plane, buff, buffend);
    }
    if (create_qfont3dz != 0) {
        QFont3DZ = NuQFntDuplicate(QFont2D, 0x4c, plane, buff, buffend);
    }
    font_loaded = 1;
    return QFont2D;
}

void SetGameFont(void *font) {
    QFont2D = font;
    font_loaded = 1;
}

void SetQFont2D(void) {
    NuQFntSetCoordinateSystem(NUQFNT_CSMODE_NORMALISED);
    NuQFntSet(QFont2D);
    NuQFntSetSpaceWidth(QFont2D, 12.0f);
}

/* Narrows the 2D text for a 16:9 display. */
void SmartTextSetWidescreen(int mode) {
    switch (mode) {
        case 1:
            QFONTSCALEX = 0.75f;
            break;
        case 2:
            QFONTSCALEX = 0.77f;
            break;
        default:
            QFONTSCALEX = 1.0f;
            break;
    }
}

void Text3D(char *text, float x, float y, float z, float x_scale, float y_scale, float z_scale, unsigned int alignment, unsigned char red,
            unsigned char green, unsigned char blue) {
    Text3DEx(text, x, y, z, x_scale, y_scale, z_scale, alignment, red, green, blue, 128);
}

void SmartText(char *text, float x, float y, float z, float sx, float sy, float sz, int align, int red, int green, int blue,
               float max_width, int center) {
    SmartTextEx(text, x, y, z, sx, sy, sz, align, red, green, blue, max_width, center, NULL, 0, 128);
}

void SmartTextSetFWNMode(int mode) {
    smarttext_fwn = mode;
}
