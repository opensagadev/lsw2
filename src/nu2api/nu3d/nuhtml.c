// from matohero src/nu2api/nu3d/nuhtml.c
#include "nu2api/nu3d/nulightparam.h"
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

void NuHtmlHeading1(char *msg, ...) {
    va_list args;

    if (msg == NULL || *msg == '\0') {
        msg = unknown;
    }

    NuHtmlWrite("<table width=100%c bgcolor=#CFCFE5><tr><td><font face=arial size=+3> ", '%');
    va_start(args, msg);
    vsprintf(txt, msg, args);
    txt += NuStrLen(txt);
    va_end(args);

    NuHtmlWrite("</font></table>\n");
}

void NuHtmlHeading2(char *msg, ...) {
    va_list args;

    if (msg == NULL || *msg == '\0') {
        msg = unknown;
    }

    NuHtmlWrite("<table width=100%c bgcolor=#DFDFE5><tr><td><font face=arial size=+2> ", '%');
    va_start(args, msg);
    vsprintf(txt, msg, args);
    txt += NuStrLen(txt);
    va_end(args);

    NuHtmlWrite("</font></table>\n");
}

void NuHtmlHeading3(char *msg, ...) {
    va_list args;

    if (msg == NULL || *msg == '\0') {
        msg = unknown;
    }

    NuHtmlWrite("<table width=100%c bgcolor=#FFDFE5><tr><td><font face=arial size=+0> ", '%');
    va_start(args, msg);
    vsprintf(txt, msg, args);
    txt += NuStrLen(txt);
    va_end(args);

    NuHtmlWrite("</font></table>\n");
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

static char *FUN_00581610(char **strings, int ix) {
    if (strings == NULL) {
        return " ";
    }
    if (strings[ix] == NULL) {
        return " ";
    }
    return strings[ix];
}

/* A table of count bars lying under each other, max wide at most, each with its label. */
void NuHtmlVBarGraph(char *title, int width, int height, int *values, int count, int max, char **labels, int *colours, int ncolours) {
    char msg[256];
    float scale;
    int rowheight;
    int colour_ix;
    int colour;
    int step;
    int size;
    int value;
    int i;

    sprintf(msg,
            "<TABLE bgColor=white height=16 width=%d cellSpacing=0 cellPadding=\"1\" "
            "border=1><TR><TD><Center>%s</Center></TD></TR></TABLE>\r\n",
            width, title);
    NuHtmlWrite(msg);
    sprintf(msg, "<TABLE bgColor=white height=%d width=%d cellSpacing=0 cellPadding=0 border=1><tr><TD VAlign=top>\r\n", height, width);
    NuHtmlWrite(msg);
    rowheight = height / (count + 1);
    sprintf(msg, "<TABLE height=%d width=\"100%%%%\" cellSpacing=1 cellPadding=0 border=0 >\r\n", rowheight);
    NuHtmlWrite(msg);
    scale = 88.0f / max;
    sprintf(msg, "<TD width=\"%d%%%%\" bgColor=gray Align=right><DIV style=\"FONT-SIZE: 10pt; WIDTH: 10pt;\">%d</DIV></TD>\r\n", 12, 0);
    NuHtmlWrite(msg);
    step = max / 4;
    value = step;
    for (i = 0; i < 4; i++) {
        sprintf(msg, "<TD width=\"%d%%%%\" bgColor=gray Align=right><DIV style=\"FONT-SIZE: 10pt; WIDTH: 10pt;\">%d</DIV></TD>\r\n", 22,
                value);
        NuHtmlWrite(msg);
        value += step;
    }
    sprintf(msg, "</TD></tr></TABLE>\r\n\r\n");
    NuHtmlWrite(msg);
    colour_ix = 0;
    for (i = 0; i < count; i++) {
        size = (int)(values[i] * scale);
        if (size > 88) {
            size = 88;
        }
        if (colours != NULL && ncolours != 0) {
            colour = colours[colour_ix];
            if (++colour_ix >= ncolours) {
                colour_ix = 0;
            }
        } else {
            colour = 0;
        }
        sprintf(msg, "<TABLE height=%d width=\"100%%%%\" cellSpacing=1 cellPadding=0 border=0><TR>\r\n", rowheight);
        NuHtmlWrite(msg);
        sprintf(msg, "<TD align=right width=\"%d%%%%\" bgColor=lightgrey><DIV style=\"FONT-SIZE: 10pt\">%s</TD>\r\n", 12,
                FUN_00581610(labels, i));
        NuHtmlWrite(msg);
        sprintf(msg, "<TD width=\"%d%%%%\" bgColor=%06X></TD>\r\n", size, colour);
        NuHtmlWrite(msg);
        sprintf(msg, "<TD width=50 bgColor=white></TD></TR></TABLE>\r\n");
        NuHtmlWrite(msg);
    }
    sprintf(msg, "</TD></tr></TABLE>\r\n\r\n", 10, 0);
    NuHtmlWrite(msg);
}

/* Nothing in the game reads these. */
char *g_unk0065c84c[3] = {"<TR><TD></TD></TR><CENTER>\r\n", "\r\n", NULL};

/* The same with upright bars. */
void NuHtmlHBarGraph(char *title, int width, int height, int *values, int count, int max, char **labels, int *colours, int ncolours) {
    char msg[256];
    float scale;
    int colwidth;
    int colour_ix;
    int colour;
    int size;
    int value;
    int i;

    colwidth = (int)((float)(width - 50) / count);
    sprintf(msg,
            "<TABLE bgColor=white height=16 width=%d cellSpacing=0 cellPadding=\"1\" "
            "border=1><TR><TD><Center>%s</Center></TD></TR></TABLE>\r\n",
            width + 5, title);
    NuHtmlWrite(msg);
    sprintf(msg, "<TABLE bgColor=white height=%d width=%d cellSpacing=0 cellPadding=\"1\" border=1 VAlign=bottom><TR><TD>\r\n", height,
            width);
    NuHtmlWrite(msg);
    sprintf(msg, "<TABLE height=\"100%%%%\" width=%d cellSpacing=1 cellPadding=0 border=0 Align=left>\r\n", 50);
    NuHtmlWrite(msg);
    scale = 80.0f / max;
    value = max;
    for (i = 0; i < 4; i++) {
        sprintf(msg, "<TR><TD valign=top align=right Height=\"%d%%%%\" bgColor=gray><DIV style=\"FONT-SIZE: 10pt\">%d</TD></TR>\r\n", 20,
                value);
        NuHtmlWrite(msg);
        value -= max / 4;
    }
    sprintf(msg, "<TR><TD valign=top align=right Height=\"%d%%%%\" bgColor=gray><DIV style=\"FONT-SIZE: 10pt\">%d</TD></TR>\r\n", 20, 0);
    NuHtmlWrite(msg);
    NuHtmlWrite("</CENTER></TABLE>\r\n");
    colour_ix = 0;
    for (i = 0; i < count; i++) {
        if (colours != NULL && ncolours != 0) {
            colour = colours[colour_ix];
            if (++colour_ix >= ncolours) {
                colour_ix = 0;
            }
        } else {
            colour = 0;
        }
        size = (int)(values[i] * scale);
        if (size > 80) {
            size = 80;
        }
        sprintf(msg, "<TABLE height=\"100%%%%\" width=%d cellSpacing=1 cellPadding=0 border=0 Align=left><TR><TD></TD></TR>\r\n", colwidth);
        NuHtmlWrite(msg);
        sprintf(msg, "<TR><TD Height=\"%d%%%%\" bgColor=%06X></TD></TR>\r\n", size, colour);
        NuHtmlWrite(msg);
        sprintf(msg,
                "<TR><TD Height=\"%d%%%%\" bgColor=lightgrey><DIV style=\"FONT-SIZE: 10pt; WIDTH: 10pt; WRITING-MODE: "
                "tb-rl\">%s</DIV></TD></TR></TABLE>\r\n",
                20, FUN_00581610(labels, i));
        NuHtmlWrite(msg);
    }
    NuHtmlWrite("</TABLE></TD></tr></TABLE>\r\n");
}

static float curx;
static float cury;

/* The step of the line being drawn and where it goes, and the points left. */
float g_unk033aba2c;

float g_unk033aba38;

int g_unk03778d20;

void setpoint(float x) {
    curx = x;
    cury = 0.0f;
}

void setnextpoint(float x, float count) {
    g_unk033aba38 = x;
    g_unk033aba2c = (x - curx) / count;
    g_unk03778d20 = (int)count;
}

/* The next point's x and the width to the one after; -1 at the end of the line. */
int getnextdatapoint(float *x, int *width) {
    float start;

    *x = curx;
    start = curx;
    g_unk03778d20--;
    cury += 1.0f;
    curx += g_unk033aba2c;
    *width = (int)curx - (int)start;
    if (g_unk03778d20 != 0) {
        return 0;
    }
    curx = g_unk033aba38;
    return -1;
}

/* A line through the values, drawn downwards, 16 rows from each to the next. */
void NuHtmlHLineGraph(char *title, int width, int height, int *values, int count, int max, char **labels) {
    char msg[256];
    float scale;
    float x;
    int left;
    int percent;
    int quarter;
    float eighty;
    int step;
    int value;
    int next;
    int i;
    int j;

    sprintf(msg,
            "<TABLE bgColor=white height=16 width=%d cellSpacing=0 cellPadding=\"1\" "
            "border=1><TR><TD><Center>%s</Center></TD></TR></TABLE>\r\n",
            width, title);
    NuHtmlWrite(msg);
    sprintf(msg, "<TABLE bgColor=white height=%d width=%d cellSpacing=0 cellPadding=0 border=1><tr><TD VAlign=top>\r\n", height, width);
    NuHtmlWrite(msg);
    sprintf(msg, "<TABLE height=10 width=\"100%%%%\" cellSpacing=0 cellPadding=0 border=0 >\r\n", height / (count + 8));
    NuHtmlWrite(msg);
    x = width;
    eighty = (x * 0.88f);
    quarter = (int)(eighty * 0.25f);
    left = (int)(x * 0.12);
    eighty = quarter * (1.0f / 600.0f);
    percent = (int)(eighty * 100.0f);
    scale = (float)(quarter * 4);
    scale /= max;
    sprintf(msg, "<TD width=\"%d%%%%\" bgColor=gray Align=right><DIV style=\"FONT-SIZE: 10pt; WIDTH: 10pt;\">%d</DIV></TD>\r\n", 12, 0);
    NuHtmlWrite(msg);
    setpoint(values[0] * scale);
    setnextpoint(values[0] * scale, 8.0f);
    next = 1;
    step = max / 4;
    value = step;
    for (i = 0; i < 4; i++) {
        sprintf(msg, "<TD width=\"%d%%%%\" bgColor=gray Align=right><DIV style=\"FONT-SIZE: 10pt; WIDTH: 10pt;\">%d</DIV></TD>\r\n",
                percent, value);
        NuHtmlWrite(msg);
        value += step;
    }
    sprintf(msg, "</TD></tr></TABLE>");
    NuHtmlWrite(msg);
    for (i = 0; i < count; i++) {
        sprintf(msg,
                "<TABLE  BORDER=0 CELLPADDING=0 CELLSPACING=0><TD width=\"12%%%%\" height=30 bgColor=lightgrey> <DIV style=\"FONT-SIZE: "
                "10pt\">%s</TD>\r\n",
                FUN_00581610(labels, i));
        NuHtmlWrite(msg);
        sprintf(msg, "<TD width=\"88%%%%\" bgColor=green>\r\n");
        NuHtmlWrite(msg);
        for (j = 0; j < 16; j++) {
            float value;
            int delta;
            int start;
            int rest;

            if (getnextdatapoint(&value, &delta) != 0) {
                setnextpoint(values[next++] * scale, 17.0f);
                getnextdatapoint(&value, &delta);
                if (i + 1 == count) {
                    g_unk033aba2c = 0.0f;
                }
            }
            if (delta < 0) {
                value += delta;
                delta = -delta;
            } else if (delta < 1) {
                delta = 1;
            }
            start = (int)value;
            rest = width - start - delta - left - 4;
            sprintf(msg,
                    "  <TABLE width=\"100%%%%\" BORDER=0 CELLPADDING=0 CELLSPACING=0> <TD width=%d height=2 bgColor=white></TD> <TD "
                    "width=%d bgColor=black> </TD> <TD width=%d  bgColor=white> </TD></TABLE>\r\n",
                    start, delta, rest);
            NuHtmlWrite(msg);
        }
        sprintf(msg, "<TR></TD> </TD></TABLE> \r\n\r\n");
        NuHtmlWrite(msg);
    }
    sprintf(msg, "</TABLE>", 10, 0);
    NuHtmlWrite(msg);
}
