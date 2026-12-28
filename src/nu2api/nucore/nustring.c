// from matohero src/nu2api/nucore/nustring.c
#include "nu2api/nucore/nustring.h"

#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nufpar.h"

#include <stdarg.h>
#include <stdio.h>

int NuStrLenW(NUWCHAR *str) {
    int cnt = 0;

    while (*str != 0) {
        cnt++;
        str++;
    }
    return cnt;
}

unsigned char *NuUTF8CharFromUnicode(unsigned char *dst, unsigned short character) {
    if (character < 0x80) {
        *dst++ = (unsigned char)character;
    } else if (character < 0x800) {
        *dst++ = (unsigned char)((character >> 6) | 0xc0);
        *dst++ = (unsigned char)((character & 0x3f) | 0x80);
    } else {
        *dst++ = (unsigned char)((character >> 12) | 0xe0);
        *dst++ = (unsigned char)(((character >> 6) & 0x3f) | 0x80);
        *dst++ = (unsigned char)((character & 0x3f) | 0x80);
    }
    return dst;
}

void NuStrFixExtPlatform(char *dst, char *src, char *ext, int dst_size, char *platform_string) {
    char *p;
    char *sep;
    char *sep2;
    char unused[256]; /* gives the original's stack cookie; perhaps used by debug-only code */

    if (src == NULL || ext == NULL || dst == NULL) {
        return;
    }
    NuStrCpy(dst, src);
    p = NuStrRChr(dst, '.');
    sep = NuStrRChr(dst, '/');
    sep2 = NuStrRChr(dst, '\\');
    if (sep2 > sep) {
        sep = sep2;
    }
    if (sep >= p) {
        NuStrCat(dst, "_");
        if (platform_string != NULL) {
            NuStrCat(dst, platform_string);
        }

        NuStrCat(dst, ".");
        NuStrCat(dst, ext);
    } else {
        *p = '\0';
        NuStrCat(p, "_");
        if (platform_string != NULL) {
            NuStrCat(p, platform_string);
        }
        NuStrCat(p, ".");
        NuStrCat(p, ext);
    }
    if (NuStrLen(dst) == dst_size - 1) {
    }
}

int NuStrICmpWC(char *a, char *b, char *WCMatch) {
    char ua;
    char ub;
    int i;
    int LenA;
    int Delta;

    if (a == NULL) {
        return -1;
    }
    if (b == NULL) {
        return 1;
    }
    while (*a != '\0' && *a != '*') {
        ua = NuToUpper(*a);
        ub = NuToUpper(*b);
        if (ua > ub) {
            return 1;
        }
        if (ua < ub) {
            return -1;
        }
        a++;
        b++;
    }
    if (*a == '*') {
        a++;
        LenA = NuStrLen(a);
        Delta = NuStrLen(b) - LenA;
        if (Delta < 0) {
            return 1;
        }
        if (WCMatch != NULL) {
            for (i = 0; i < Delta; i++) {
                WCMatch[i] = b[i];
            }
            WCMatch[i] = '\0';
        }
        b += Delta;
    } else if (WCMatch != NULL) {
        *WCMatch = '\0';
    }
    while (*a != '\0') {
        ua = NuToUpper(*a);
        ub = NuToUpper(*b);
        if (ua > ub) {
            return 1;
        }
        if (ua < ub) {
            return -1;
        }
        a++;
        b++;
    }
    return 0;
}

void NuStrCat(char *str, char *ext) {
    while (*str != '\0') {
        str++;
    }
    if (ext != NULL) {
        do {
            *str = *ext;
            str++;
        } while (*ext++ != '\0');
    }
}

__inline int NuStrCpy(char *dst, char *src) {
    char *dst0 = dst;

    if (src != NULL) {
        while (*src != '\0') {
            *dst = *src;
            dst++;
            src++;
        }
    }
    *dst = '\0';
    return (int)(dst - dst0);
}

int NuStrNCpy(char *dst, char *src, int n) {
    int cnt = 0;

    if (src == NULL) {
        *dst = '\0';
        return 0;
    }
    do {
        n--;
        if (n <= 0) {
            *dst = '\0';
            cnt++;
            break;
        }
        *dst = *src;
        dst++;
        cnt++;
    } while (*src++ != '\0');
    return cnt - 1;
}

char *NuStrChr(char *src, char c) {
    while (*src != '\0') {
        if (*src == c) {
            return src;
        }
        src++;
    }
    return NULL;
}

__inline char *NuStrRChr(char *src, char c) {
    char *ptr = src;

    while (*ptr != '\0') {
        ptr++;
    }
    while (ptr >= src) {
        if (*ptr == c) {
            return ptr;
        }
        ptr--;
    }
    return NULL;
}

__inline int NuStrLen(char *str) {
    int cnt = 0;

    while (*str != '\0') {
        cnt++;
        str++;
    }
    return cnt;
}

char *NuStrStr(char *str, char *sub) {
    char *str2;
    char *sub2;

    while (*str != '\0') {
        str2 = str;
        sub2 = sub;
        while (*sub2 != '\0' && *str2 != '\0' && *str2 == *sub2) {
            str2++;
            sub2++;
        }
        if (*sub2 == '\0') {
            return str;
        }
        str++;
    }
    return NULL;
}

char *NuStrIStr(char *str, char *sub) {
    char *str2;
    char *sub2;

    while (*str != '\0') {
        str2 = str;
        sub2 = sub;
        while (*sub2 != '\0' && *str2 != '\0' && NuToUpper(*str2) == NuToUpper(*sub2)) {
            str2++;
            sub2++;
        }
        if (*sub2 == '\0') {
            return str;
        }
        str++;
    }
    return NULL;
}

int NuStrCmp(char *a, char *b) {
    char ua;
    char ub;

    if (a == NULL) {
        return -1;
    }
    if (b == NULL) {
        return 1;
    }
    do {
        ua = *a;
        ub = *b;
        if (ua > ub) {
            return 1;
        }
        if (ua < ub) {
            return -1;
        }
        a++;
        b++;
    } while (ua != '\0' && ub != '\0');
    return 0;
}

int NuStrICmp(char *a, char *b) {
    char ua;
    char ub;

    if (a == NULL) {
        return -1;
    }
    if (b == NULL) {
        return 1;
    }
    do {
        ua = NuToUpper(*a);
        ub = NuToUpper(*b);
        if (ua > ub) {
            return 1;
        }
        if (ua < ub) {
            return -1;
        }
        a++;
        b++;
    } while (ua != '\0' && ub != '\0');
    return 0;
}

int NuStrNCmp(char *a, char *b, int n) {
    char ua;
    char ub;

    if (a == NULL) {
        return -1;
    }
    if (b == NULL) {
        return 1;
    }
    if (n == 0) {
        return 0;
    }
    if (n == -1) {
        n = NuStrLen(a);
    } else if (n == -2) {
        n = NuStrLen(b);
    }
    do {
        ua = *a;
        ub = *b;
        if (ua > ub) {
            return 1;
        }
        if (ua < ub) {
            return -1;
        }
        a++;
        b++;
        n--;
    } while (ua != '\0' && ub != '\0' && n != 0);
    return 0;
}

int NuStrNICmp(char *a, char *b, int n) {
    char ua;
    char ub;

    if (a == NULL) {
        return -1;
    }
    if (b == NULL) {
        return 1;
    }
    if (n == 0) {
        return 0;
    }
    if (n == -1) {
        n = NuStrLen(a);
    } else if (n == -2) {
        n = NuStrLen(b);
    }
    do {
        ua = NuToUpper(*a);
        ub = NuToUpper(*b);
        if (ua > ub) {
            return 1;
        }
        if (ua < ub) {
            return -1;
        }
        a++;
        b++;
        n--;
    } while (ua != '\0' && ub != '\0' && n != 0);
    return 0;
}

void NuStrUpr(char *a, char *b) {
    while (*b != '\0') {
        *a = NuToUpper(*b);
        a++;
        b++;
    }
    *a = *b;
}

void NuStrLwr(char *a, char *b) {
    while (*b != '\0') {
        *a = NuToLower(*b);
        a++;
        b++;
    }
    *a = *b;
}

int NuHexStringToI(char *a) {
    int rv = 0;
    int ua;

    while (*a != '\0') {
        rv <<= 4;
        ua = NuToUpper(*a);
        if (ua <= '9' && ua >= '0') {
            rv |= ua - '0';
        } else if (ua <= 'F' && ua >= 'A') {
            rv |= ua - 'A' + 10;
        } else {
            return 0;
        }
        a++;
    }
    return rv;
}

int NuIsAlNum(char a) {
    switch (a) {
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
        case 'A':
        case 'B':
        case 'C':
        case 'D':
        case 'E':
        case 'F':
        case 'G':
        case 'H':
        case 'I':
        case 'J':
        case 'K':
        case 'L':
        case 'M':
        case 'N':
        case 'O':
        case 'P':
        case 'Q':
        case 'R':
        case 'S':
        case 'T':
        case 'U':
        case 'V':
        case 'W':
        case 'X':
        case 'Y':
        case 'Z':
        case '_':
        case 'a':
        case 'b':
        case 'c':
        case 'd':
        case 'e':
        case 'f':
        case 'g':
        case 'h':
        case 'i':
        case 'j':
        case 'k':
        case 'l':
        case 'm':
        case 'n':
        case 'o':
        case 'p':
        case 'q':
        case 'r':
        case 's':
        case 't':
        case 'u':
        case 'v':
        case 'w':
        case 'x':
        case 'y':
        case 'z':
            return 1;
        default:
            return 0;
    }
}

float NuAToF(char *string) {
    float v = 0.0f;
    float sign = 1.0f;
    char c = *string++;

    if (c == '-') {
        sign = -1.0f;
        c = *string++;
    }
    while (c >= '0' && c <= '9') {
        v = v * 10.0f + (float)(c - '0');
        c = *string++;
    }
    if (c == '.') {
        c = *string++;
        while (c >= '0' && c <= '9') {
            sign *= 10.0f;
            v = v * 10.0f + (float)(c - '0');
            c = *string++;
        }
    }
    v /= sign;
    return v;
}

int NuAToI(char *string) {
    int v = 0;
    int sign = 0;
    char c = *string++;

    if (c == '-') {
        sign = -1;
        c = *string++;
    }
    while (c >= '0' && c <= '9') {
        v = v * 10 + c - '0';
        c = *string++;
    }
    if (sign != 0) {
        return v * sign;
    }
    return v;
}

__inline unsigned char NuToUpper(unsigned char c) {
    if (c >= 'a' && c <= 'z') {
        c -= 0x20;
    } else if (c >= 0xe0) {
        c -= 0x20;
    }
    return c;
}

__inline unsigned char NuToLower(unsigned char c) {
    if (c >= 'A' && c <= 'Z') {
        c += 0x20;
    } else if (c >= 0xc0 && c <= 0xdf) {
        c += 0x20;
    }
    return c;
}

void NuUnicodeToAscii(char *dest, NUWCHAR16 *src) {
    int cnt = 0;

    *dest = '\0';
    if (src == NULL) {
        return;
    }
    while (src[cnt] != 0) {
        if (src[cnt] & 0xff00) {
            switch (src[cnt]) {
                case 0x2018: /* left single quotation mark */
                    dest[cnt] = (char)0x91;
                    break;
                case 0x2019: /* right single quotation mark */
                    dest[cnt] = (char)0x92;
                    break;
                case 0x2013: /* en dash */
                    dest[cnt] = (char)0x96;
                    break;
                case 0x2026: /* ellipsis */
                    dest[cnt] = (char)0x85;
                    break;
                case 0x2122: /* trade mark */
                    dest[cnt] = (char)0x99;
                    break;
                default:
                    dest[cnt] = '?';
                    break;
            }
        } else {
            dest[cnt] = (char)src[cnt];
        }
        cnt++;
    }
    dest[cnt] = '\0';
}

NUWCHAR8 *NuUnicodeCharFromUTF8(NUWCHAR *unicode, NUWCHAR8 *utf8) {
    NUWCHAR c[3];

    c[0] = *utf8++;
    if (c[0] < 0x80) {
        *unicode = c[0];
    } else if ((c[0] & 0xe0) == 0xc0) {
        c[1] = *utf8++;
        *unicode = ((c[0] & 0x1f) << 6) | (c[1] & 0x3f);
    } else if ((c[0] & 0xf0) == 0xe0) {
        c[1] = *utf8++;
        c[2] = *utf8++;
        *unicode = (c[0] << 12) | ((c[1] & 0x3f) << 6) | (c[2] & 0x3f);
    }
    return utf8;
}

static __inline NUWCHAR NuToUpperUC(NUWCHAR c) {
    if (c >= 'a' && c <= 'z' || c >= 0xe0 && c <= 0xff) {
        c -= 0x20;
    }
    return c;
}

void NuStrUprUTF8(NUWCHAR8 *a, NUWCHAR8 *b) {
    NUWCHAR c;

    while (*b != 0) {
        b = NuUnicodeCharFromUTF8(&c, b);
        a = NuUTF8CharFromUnicode(a, NuToUpperUC(c));
    }
    *a = *b;
}

void NuStrFixExt(char *dst, char *src, char *ext, int dst_size) {
    char *p;
    char *sep;
    char *sep2;

    if (src == NULL || ext == NULL || dst == NULL) {
        return;
    }
    NuStrCpy(dst, src);
    p = NuStrRChr(dst, '.');
    sep = NuStrRChr(dst, '/');
    sep2 = NuStrRChr(dst, '\\');
    if (sep2 > sep) {
        sep = sep2;
    }
    if (sep >= p) {
        NuStrCat(dst, ".");
        NuStrCat(dst, ext);
    } else {
        *++p = ext[0];
        *++p = ext[1];
        *++p = ext[2];
        *++p = '\0';
    }
    if (NuStrLen(dst) == dst_size - 1) {
    }
}
