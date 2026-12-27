// from saga-pc src/legogame/hub.cpp
#include "legogame/hub.h"
#include "legoapi/areas.h"
#include "legoapi/doors.h"
#include "legoapi/gamepads.h"
#include "legoapi/levels.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/missions.h"
#include "legogame/players.h"

extern "C" {
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "nu2api/nucore/nustring.h"

    extern float statstime;
    extern float cointotaltime;
    extern float goldbricktime;
    extern int GameMode;
    extern int grab_screen_image;
    extern float JoinInTime;
    extern AREA_SAVE g_unk03710c9c[]; /* Game.area_save */
    extern int g_unk0370e4e4;         /* the buttons that close a menu of the map */

    /* The panel of the map: -1 or 0 when nothing is shown. */
    extern int g_unk03706404; /* the level of the door that the panel is about */
    extern int g_unk03706408;
    extern float g_unk03706410;
    extern float g_unk03706418;
    extern int g_unk0370642c; /* the chosen row of the bonus menu */
    extern float g_unk03706430;
    extern int g_unk037063d4;
    extern int g_unk037063d8;
    extern float g_unk037063dc;
    extern int g_unk037063e8;
    extern int g_unk037063ec; /* the chosen row: free play once the area is complete */
    extern int g_unk037063f0; /* the area that the minikit viewer shows */
    extern float g_unk037063fc;
    void NewGameMode(int mode);
    void MakeMapPacket(void);
    void MapResetPanel(void);
}

static int g_unk0066a644; /* the episode of the bonus menu */
static int g_unk0066a884;

void MakeMapPacket(void) {
    int index;
    for (index = 0; index < 2; index++) {
        if (Player[index] != NULL) {
            MapPacket.player_model[index] = Player[index]->id;
            MapPacket.active_player[index] = Player[index]->player_controlled;
        } else {
            MapPacket.player_model[index] = -1;
            MapPacket.active_player[index] = 0;
        }
        MapPacket.customise_other_player[index] = 0;
        MapPacket.selected[index] = 0;
    }
}

/* Leaves a menu of the map: the players stand at the door again. */
void WipeBackToMap(void) {
    NewMenu(-1, -1, -1);
    JoinInTime = 0.0f;
    NuStrCpy(DoorExitName, last_door->name);
    StartDoorPositions();
    NewGameMode(GameMode);
    grab_screen_image = 1;
}

void Map_InitSelectMode(void) {
    int area = LDataList[g_unk03706404].area_index;
    g_unk037063d8 = 0;
    g_unk037063ec = g_unk03710c9c[area].complete != 0;
}

void Map_InitBonusMode(void) {
    int area = LDataList[g_unk03706404].area_index;
    g_unk0370642c = 0;
    g_unk0066a644 = AData[area].episode_index;
    g_unk0066a884 = 0;
}

void Map_UpdateKit(void) {
    int back;
    int index;
    if (g_unk037063f0 != -1) {
        back = 0;
        for (index = 0; index < 2 && back == 0; index++) {
            if (MapPacket.active_player[index] != 0 && (GamePad[index].buttons_pressed & g_unk0370e4e4)) {
                back = 1;
            }
        }
        if (back == 0) {
            return;
        }
    }
    PlaySfx("MenuBack", NULL);
    PlaySfx("ui_ZoomOut", NULL);
    MenuReset();
    g_unk037063f0 = -1;
    g_unk037063dc = 0.0f;
    g_unk03706410 = 0.0f;
}

void Map_ClearStats(void) {
    statstime = 0.0f;
    cointotaltime = 0.0f;
    goldbricktime = 0.0f;
}

void MapResetPanel(void) {
    g_unk037063d4 = -1;
    g_unk03706418 = 0.0f;
    g_unk03706408 = -1;
    g_unk03706430 = 0.0f;
    g_unk037063f0 = -1;
    g_unk037063dc = 0.0f;
    g_unk037063e8 = -1;
    g_unk037063fc = 0.0f;
}
