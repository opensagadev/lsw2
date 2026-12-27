// from matohero src/nu2api/nu3d/nuhtml.c
#include "nu2api/nu3d/nuhtml.h"

#include "nu2api/nucore/nustring.h"

#include <stdarg.h>
#include <stdio.h>

char unknown[8] = "unknown";

NUFILE hfh;

static char buffer[4096];

static char *txt;

static char *flush;

__inline void NuHtmlFlush(int force) {
    if ((txt > flush) | force) {
        NuFileWriteString(hfh, buffer);
        txt = buffer;
        flush = buffer + 3072;
    }
}

void NuHtmlBegin(NUFILE fh) {
    hfh = fh;
    txt = buffer;
    flush = buffer + 3072;
}

void NuHtmlWrite(char *msg, ...) {
    va_list args;

    if (msg == NULL || *msg == '\0') {
        msg = unknown;
    }
    va_start(args, msg);
    vsprintf(txt, msg, args);
    txt += NuStrLen(txt);
    va_end(args);
    NuHtmlFlush(0);
}

void NuHtmlBanner(void) {
    NuHtmlWrite("<table   width=100%c height=20 bgcolor=#FF0000><tr><td><font face=arial size=+2></font></table>", '%');
}

void NuHtmlEnd(void) {
    NuHtmlFlush(1);
    hfh = 0;
}
