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

int NuFileCopy(char *destination, char *source);

void NuHtmlBitmap(char *filename, int width, int height, char *caption, char *source) {
    char tag[256];
    NuHtmlWrite("<P>");
    if (width != 0 && height != 0) {
        sprintf(tag, "<IMG ALIGN=\"left\" HEIGHT=\"%d\" WIDTH=\"%d\" SRC=\"%s\">", height, width, filename);
    } else {
        sprintf(tag, "<IMG ALIGN=\"left\" SRC=\"%s\">", filename);
    }
    NuHtmlWrite(tag);
    if (caption != NULL) {
        NuHtmlWrite(caption);
    }
    NuHtmlWrite("<BR CLEAR=\"all\"> <P>&nbsp;<P>");
    if (!(source != NULL && NuStrCmp(filename, source) != 0)) {
        return;
    }
    NuFileCopy(filename, source);
}

void NuHtmlTitle(char *title) {
    NuHtmlWrite("<HR><Center><B>");
    NuHtmlWrite(title);
    NuHtmlWrite("</B></Center><HR>");
    NuHtmlWrite("<P><P>");
}

void NuHtmlGraphArray(char **strings) {
    for (; *strings != NULL; ++strings) {
        NuHtmlWrite(*strings);
    }
}

extern float curx;
extern float cury;

void setpoint(float x) {
    curx = x;
    cury = 0.0f;
}
