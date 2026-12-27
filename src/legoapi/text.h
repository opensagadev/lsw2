// from saga-pc src/legoapi/lib/text.h
#pragma once

#ifdef __cplusplus
extern "C" {
#endif
#include "gameapi/gui/gamemenu/apimenu.h"
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
    /* The game's texts, by number. */
    extern char *TTab[];
    extern float STATSPOSY;

    void Text_MakeScore(unsigned int score, char *text);
    void Text_MakeTime(float time, int hours, int minutes, int hundredths, char *text);
    void Text3D(char *text, float x, float y, float z, float x_scale, float y_scale, float z_scale, unsigned int alignment,
                unsigned char red, unsigned char green, unsigned char blue);
    void SmartText(char *text, float x, float y, float z, float x_scale, float y_scale, float z_scale, unsigned int alignment,
                   unsigned char red, unsigned char green, unsigned char blue, float width, int lines);
#ifdef __cplusplus
}
#endif
