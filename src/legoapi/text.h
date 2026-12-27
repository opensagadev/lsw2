// from saga-pc src/legoapi/lib/text.h
#pragma once

#ifdef __cplusplus
extern "C" {
#endif
#include "gameapi/gui/gamemenu/apimenu.h"
#ifdef __cplusplus
}

void LoadSingleTextFile(unsigned char *path, unsigned char **buffer);
#endif

#ifdef __cplusplus
extern "C" {
#endif
    /* The game's texts, by number. */
    extern char *TTab[];
    extern float STATSPOSY;

    extern int g_unk0064f714; /* the language */
    /* The languages to choose from: the number of each and its name's text, ends with -1. */
    extern signed char g_unk0064f718[][2];
    extern int g_unk036f6110; /* how many there are */

    void LoadFont(char *path, VARIPTR *buffer, VARIPTR *end);
    void InitTextStrings(void);
    void LoadTextStrings(void);
    void CountLanguages(void);
    void NewLanguage(int language);
    void InitLoadText(int restart);
    void DrawLoadText(int area, float dt, int full, float alpha);
    void Text_MakeScore(unsigned int score, char *text);
    void Text_MakeTime(float time, int hours, int minutes, int hundredths, char *text);
    void Text3D(char *text, float x, float y, float z, float x_scale, float y_scale, float z_scale, unsigned int alignment,
                unsigned char red, unsigned char green, unsigned char blue);
    void SmartText(char *text, float x, float y, float z, float x_scale, float y_scale, float z_scale, unsigned int alignment,
                   unsigned char red, unsigned char green, unsigned char blue, float width, int lines);
#ifdef __cplusplus
}
#endif
