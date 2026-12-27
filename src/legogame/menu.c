// from saga-pc src/legogame/menu.cpp
#include "gameapi/gui/gamemenu/apimenu.h"

#include "nu2api/gamelib/saveload.h"
extern int MenuLoadOccurred;
extern int startnewgame_initiated;
extern int startnewgame;

void MenuEnterNewGame(MENU *menu) {
    if (MenuLoadOccurred == 0 && startnewgame_initiated == 0 && startnewgame == 0) {
        saveload_autosave = -1;
    }
}

void Text_MakeScore(unsigned int score, char *text);
void Text3D(char *text, float x, float y, float z, float x_scale, float y_scale, float z_scale, unsigned int alignment, unsigned char red,
            unsigned char green, unsigned char blue);
extern float STATSPOSY;

void MenuDrawBonusWin(MENU *unused0) {
    if (MenuStopDraw == 0) {
        int green;
        int red;
        char text[256];
        Text_MakeScore(1000000, text);
        red = 255;
        green = 191;
        if (menu_flash != 0) {
            red = 191;
            green = 143;
        }
        Text3D(text, 0.0f, STATSPOSY, 1.0f, 1.0f, 1.0f, 1.0f, 0, red, green, 0);
    }
}
