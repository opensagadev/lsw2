// from saga-pc src/legoapi/text.cpp
#include <stdio.h>

#include "legoapi/text.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"

/* How numbers are written: 0 with commas, 1 with points, 2 with spaces. */
extern int g_unk0064f714;

void Text_InsertCommasIntoNumber(char *number, char *text, int length) {
    char separator = ',';
    int count;
    int output;
    int digit;

    if (g_unk0064f714 == 2) {
        separator = ' ';
    } else if (g_unk0064f714 != 1) {
        separator = '.';
    }
    if (length < 0) {
        count = NuStrLen(number);
    } else {
        count = length;
    }
    output = 0;
    for (digit = 0; digit < count; ++digit) {
        text[output++] = number[digit];
        if (count - digit - 1 != 0 && (count - digit - 1) % 3 == 0) {
            text[output++] = separator;
        }
    }
    text[output] = '\0';
}

void Text_MakeScore(unsigned int score, char *text) {
    char digits[64];
    char *end = &digits[63];
    char *first = end - 1;
    *end = '\0';
    *first = (char)('0' + score % 10);
    score /= 10;
    while (score != 0) {
        *--first = (char)('0' + score % 10);
        score /= 10;
    }

    Text_InsertCommasIntoNumber(first, text, end - first);
}

void Text_MakeTime(float time, int show_hours, int show_minutes, int show_hundredths, char *text) {
    int hours;
    int minutes;
    int seconds;
    int hundredths;

    if (time < 0.0f) {
        time = 0.0f;
    }
    if (show_hours != 0) {
        hours = (int)(time / 3600.0f);
        minutes = (int)NuFmod(time / 60.0f, 60.0f);
    } else {
        hours = 0;
        minutes = (int)(time / 60.0f);
    }
    if (show_hours != 0 || show_minutes != 0) {
        seconds = (int)NuFmod(time, 60.0f);
    } else {
        seconds = (int)time;
    }
    hundredths = (int)(NuFmod(time, 1.0f) * 100.0f);
    if (text == NULL) {
        return;
    }
    if (show_hours != 0) {
        if (show_hundredths != 0) {
            sprintf(text, "%i:%.2i:%.2i.%.2i", hours, minutes, seconds, hundredths);
        } else {
            sprintf(text, "%i:%.2i:%.2i", hours, minutes, seconds);
        }
    } else if (show_minutes != 0) {
        if (show_hundredths != 0) {
            sprintf(text, "%i:%.2i.%.2i", minutes, seconds, hundredths);
        } else {
            sprintf(text, "%i:%.2i", minutes, seconds);
        }
    } else if (show_hundredths != 0) {
        sprintf(text, "%i.%.2i", seconds, hundredths);
    } else {
        sprintf(text, "%i", seconds);
    }
}
