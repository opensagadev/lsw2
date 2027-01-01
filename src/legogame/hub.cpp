// from saga-pc src/legogame/hub.cpp
#include "legogame/hub.h"
#include "legoapi/cheats.h"
#include "legoapi/doors.h"
#include "legoapi/text.h"
#include "legogame/game.h"
#include "legogame/oldgame.h"
#include "legoapi/gamepads.h"
#include "legoapi/characters.h"
#include "legoapi/gamemessages.h"
#include "legoapi/levels.h"
#include "legoapi/screen.h"
#include "legoapi/timing.h"
#include "legoapi/obstacles.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/collection.h"
#include "legogame/gamecam.h"
#include "legogame/levels.h"
#include "legogame/missions.h"
#include "legogame/customise.h"
#include "legogame/gameai.h"
#include "legogame/game_obj.h"
#include "legogame/shop.h"
#include "legogame/hint.h"
#include "legoapi/gizmo.h"
#include "legoapi/gameanim.h"
#include "legogame/panel.h"
#include "legogame/players.h"
#include "nu2api/numath/vumtx.h"
#include <stdio.h>
#include <string.h>

extern "C" {
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "gameapi/gui/gamemenu/apitext.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nuvu0.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuspline.h"

    extern int GameMode;
    extern int grab_screen_image;
    extern float JoinInTime;
    extern AREA_SAVE g_unk03710c9c[]; /* Game.area_save */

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
    extern int g_unk037063ec;      /* the chosen row: free play once the area is complete */
    extern int g_unk037063f0;      /* the area that the minikit viewer shows */
    extern float g_unk037063e0[2]; /* how far each player holds the stick in the minikit viewer, and where */
    extern u16 g_unk037063f4[2];
    extern float g_unk037063fc;
    /* The time and the count of the repeats of each direction, by player. */
    extern float g_unk03706268[2];
    extern float g_unk03706278[2];
    extern float g_unk03706280[2];
    extern float g_unk037062a8[2];
    extern unsigned char g_unk03706264[2];
    extern unsigned char g_unk03706298[2];
    extern unsigned char g_unk037062a4[2];
    extern unsigned char g_unk037063c0[2];
    extern float Fade;
    extern float g_unk03706414;
    extern float g_unk037063cc;
    extern int g_unk037063d0; /* the area of the door */
    extern int g_unk03707444; /* the gold bricks of the episode */
    extern int g_unk0370744c; /* and how many there are */
    extern float PANEL_MINIKITY;
    extern float PANEL_MINIKITSCALE;
    extern float PANEL_MINIKITCOUNTSCALE;
    extern float PANEL_MINIKITCOUNTY;
    extern float PANEL_REDBRICKSCALE;
    extern float g_unk00641bbc; /* the height of the collection */
    extern float g_unk00641bc8;
    extern float g_unk00641bcc;
    void SetCollectionGrid(COLLECT *collect);
    void DrawCollection(COLLECT *collect, float x, float y, float size, APICHARACTERMODELLIST *list, float alpha, int not_loaded);
    char *GetCharacterName(int id, GAMEOBJECT *obj);

    extern OLDGAMESAVE Old_Game;
    extern COLLECT g_unk00641b98; /* the characters without the vehicles */
    extern COLLECT g_unk00641ba4; /* and the vehicles */
    extern float g_unk00641bd4;   /* the scale of their icons */
    extern int FreePlayCharacterCount;
    extern APICHARACTERMODELLIST FreePlayCharacters[0x31];
    extern int g_unk03707524;
    extern int g_unk03707760;
    extern int makeplayerlist_freeplay;
    extern int g_unk0066a33c;
    extern int g_unk0066b3c4;
    int GetMiniKitIDs(int all, i16 *ids, int *area, int *first, int *second);
    void MakeFreePlayModelList(int character_1, int character_2, int area, int level, int unknown);
    void NewGameMode(int mode);
    void MakeMapPacket(void);
    void MapResetPanel(void);
    void PushAway(NUVEC *position, float radius, NUVEC *minimum, NUVEC *maximum, GAMEOBJECT *object, GAMEOBJECT *excluded,
                  float speed_multiplier, int flags);
}

int GetMenuID(void);

/* Who is where in the rooms of the hub: the barman and the tables that the customers go to. */
typedef struct HUBROOMS {
    AIAREA *areas[3];               /* 0x00 */
    AIPATH *paths[3];               /* 0x0c */
    AILOCATOR *area_locators[3][4]; /* 0x18 */
    i16 area;                       /* 0x48, the room of the players, -1 before it is known */
    i16 door_state;                 /* 0x4a */
    i16 table_count;                /* 0x4c */
    i16 counter_count;              /* 0x4e */
    unsigned char unknown_50[4];
    GAMEOBJECT *barman;         /* 0x54 */
    GAMEOBJECT *customer;       /* 0x58, whom he serves */
    AIMESSAGE *area_message;    /* 0x5c */
    AIMESSAGE *serving_message; /* 0x60 */
    AILOCATOR *counter_a[4];    /* 0x64 */
    AILOCATOR *counter_b[4];    /* 0x74 */
    AILOCATOR *tables[8];       /* 0x84 */
    AILOCATOR *serve_player;    /* 0xa4 */
} HUBROOMS;

typedef char check_HUBROOMS_size[sizeof(HUBROOMS) == 0xa8 ? 1 : -1];

extern "C" {
    extern HUBROOMS g_unk03706440;
    extern u64 LevHSpecialExists;
    extern NUVEC *g_unk037079a0[8]; /* the position of each player at the start */
    extern float map_jabbaawake;
    extern float g_unk0066a894; /* how bright the time and the percentage in the room are */
    extern float g_unk0066a898;
    extern float g_unk0066a8a0;
    extern int g_unk0066a8c4;
    extern int hub_startoutsidebonusdoor_area;
    extern float g_unk036f60c8;
    extern float g_unk0064c984;
    extern float g_unk0064c988;
    extern float g_unk0064c92c;
    extern float g_unk0064c9c8;
    extern int shop_quit;
    extern int shop_save_done;
    extern int customise_quit;
    extern int customise_save_done;
    extern int customise_changed;
    extern GAMESAVE TempGame;
    extern GAMESAVE OldCustomiseGame; /* the game as it was before the customiser */
    extern int g_unk0066a258;
    extern int g_unk037063f8;
    extern int newgamecam;
    extern float newgamecamtime;
    extern int GOLDBRICKPOINTS;
    extern int SuperStoryEpisode;
    /* What CountOpenEpisodeAreas has counted. */
    extern int g_unk0370df80;
    extern int g_unk037075c4;
    extern int g_unk03706694;
    extern int g_unk03707984;
    extern int g_unk03707780;
    extern int g_unk03707a5c;
    extern int g_unk03707454;
    extern int EpRedBrickCount;
    extern int g_unk037079c0;
    void InitSuperStory(int episode);
    int GetVehicleIDs(i16 *ids, int *first, int *second);
    int LevBuildIt_CanStart(WORLDINFO *world, struct GIZBUILDIT *buildit);
    void UpdateCharacterLoad(void);
    void SetLevelSfxBits(WORLDINFO *world);
    void BuildIt_SetToEnd(struct GIZBUILDIT *buildit);
    struct GIZBUILDIT *BuildIt_Find(WORLDINFO *world, char *name);
}

extern int g_unk00641bec;
extern float ShopLockedScale;
extern i16 FreePlayPlayers[];
extern int g_unk0066b3c8;
extern int g_unk0066b3e4;
int FUN_00476c00(int level);

/* Where creature.cpp puts each icon of a collection. */
typedef struct ICONPOSITION_s {
    float x;
    float y;
} ICONPOSITION;

extern ICONPOSITION g_unk03724000[];

/* The modes of the menu that chooses the characters for free play. */
#define FREEPLAY_MENU_OPENING 0
#define FREEPLAY_MENU_CHOOSING 1
#define FREEPLAY_MENU_CANCELLED 2
#define FREEPLAY_MENU_CONFIRMED 3
#define FREEPLAY_MENU_STARTING 4

extern "C" {
    NUVEC g_unk0064c91c = {-1.0f, 0.65f, 3.25f};
    float stats_xscale = 1.0f;
    float g_unk0064c92c = 0.9f;
    float HubTrueJediLabelOffset = 0.235f;
    float HubTrueJediLabelScale = 0.45f;
    float HubTrueJediLabelWidth = 0.4f;
    int HubTrueJediLabelRed = 255;
    int HubTrueJediLabelGreen = 255;
    int HubTrueJediLabelBlue = 255;
    int HubTrueJediTypeAlpha = 96;
    float HubSelectMenuY = 0.125f;
    float HubBonusMenuY = 0.125f;
    float HubFreePlaySelectionWait = 0.75f;
    float HubFreePlayFinalSize = 0.35f;
    float HubFreePlayBigY = 0.35f;
    float HubFreePlayBigSize = 0.35f;
    float HubFreePlayNameY = 0.125f;
    float HubFreePlayCursorSize = 0.16f;
    /* Where the numbers of an area stand from left to right. */
    float g_unk0064c96c = 0.0f;
    float g_unk0064c970 = -0.3f;
    float g_unk0064c974 = 0.6f;
    float g_unk0064c978 = -0.6f;
    float g_unk0064c97c = 0.3f;
    float PANEL_REDBRICKSCALE = 0.4f;
    /* how near the shopkeeper a player sees his coins, squared */
    float g_unk0064c984 = 6.25f;
    /* how long he stands at a minikit before the viewer opens */
    float g_unk0064c988 = 2.0f;
    char *HubAreaNames[3] = {"MAINROOM", "JABBASROOM", "OUTSIDE"};
    int g_unk0064c998[3] = {9, 2, 9};
    float g_unk0064c9a4 = 5.0f;
    signed char g_unk0064c9a8[8] = {0, 1, 34, 4, 16}; /* the chain of obstacles that each model of the hub opens */
    float g_unk0064c9b0 = 0.01f;
    float g_unk0064c9b4 = 0.275f;
    float g_unk0064c9b8 = 0.3f;
    float g_unk0064c9bc = 0.5f;
    int g_unk0064c9c0 = 127;
    int g_unk0064c9c4 = 255;
    float g_unk0064c9c8 = -0.525f;
    float MAPEPISODETITLEY = -0.595f;
    float HubEpisodeTitleSize = 0.5f;
    float g_unk0064c9d4 = -0.745f;
    float HubEpisodeSubtitleSize = 0.6f;
    int HubEpisodeRed = 255;
    int HubEpisodeGreen = 191;
    int HubEpisodeBlue = 0;
}

static float freeplayduration;
static float bonusmodetime;
static float BigIconAlpha[2];
static float freeplaytime;
static APICHARACTERMODELLIST freeplay_list[129];
static int g_unk0066a644; /* the episode of the bonus menu */
static int freeplay_selected[2];
static int freeplaymode;
static int HubIconWibbleRate[4];
static int freeplay_i[2];
static int fpcount;
static int hub_freeplay_area;
static APICHARACTERMODELLIST fplist[129];
static float freeplay_time[2];
static int g_unk0066a884;
static float bonusmodeduration;
static u16 HubIconWibbleAngle[4];
static float HubIconWibbleTime[4];
static int HubDrawMiniKitCharacter;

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

static void Map_DrawMainBonusStats(float alpha) {
    int opacity = (int)(alpha * 128.0f);
    char text[64];
    SmartTextEx((unsigned char *)TTab[575], 0.0f, g_unk0064c9d4, 1.0f, HubEpisodeSubtitleSize, HubEpisodeSubtitleSize,
                HubEpisodeSubtitleSize, 0, HubEpisodeRed, HubEpisodeGreen, HubEpisodeBlue, 1.7f, 1, NULL, 0, opacity);
    if (Game.area_save[27].challenge_time != 0.0f) {
        SmartTextEx((unsigned char *)TTab[62], 0.0f, MAPEPISODETITLEY + 0.125f, 1.0f, HubEpisodeTitleSize, HubEpisodeTitleSize,
                    HubEpisodeTitleSize, 0, 191, 0, 127, 0.7f, 1, NULL, 0, opacity);
        Text_MakeTime(Game.area_save[27].challenge_time, 1, 1, 1, text);
        Text3DEx((unsigned char *)text, 0.0f, MAPEPISODETITLEY, 1.0f, HubEpisodeSubtitleSize, HubEpisodeSubtitleSize,
                 HubEpisodeSubtitleSize, 0, 255, 255, 255, (int)(alpha * 128.0f));
    }
}

void Map_InitSelectMode(void) {
    int area = LDataList[g_unk03706404].area_index;
    g_unk037063d8 = 0;
    g_unk037063ec = g_unk03710c9c[area].complete != 0;
}

static void Map_DrawSelectModeMenu(int selected, float alpha) {
    int area = LDataList[g_unk03706404].area_index;
    int complete = Game.area_save[area].complete;
    float y = HubSelectMenuY - -0.1f;
    int ids[3];
    int opacity[3];
    int index;
    int r;
    int g;
    int b;
    ids[0] = complete ? 831 : 823;
    opacity[0] = 128;
    opacity[1] = complete ? 128 : 32;
    ids[1] = 824;
    for (index = 0; index < 2; index++) {
        if (selected && g_unk037063ec == index) {
            if (menu_flash) {
                r = MENUFLASH0R;
                g = MENUFLASH0G;
                b = MENUFLASH0B;
            } else {
                r = MENUFLASH1R;
                g = MENUFLASH1G;
                b = MENUFLASH1B;
            }
        } else {
            r = MENUENTRYR;
            g = MENUENTRYG;
            b = MENUENTRYB;
        }
        SmartTextEx((unsigned char *)TTab[ids[index]], 0.0f, y, 1.0f, 0.7f, 0.7f, 0.7f, 0, r, g, b, 1.7f, 1, NULL, 0,
                    (int)(opacity[index] * alpha));
        y -= 0.2f;
    }
}

void Map_InitBonusMode(void) {
    int area = LDataList[g_unk03706404].area_index;
    g_unk0370642c = 0;
    g_unk0066a644 = AData[area].episode_index;
    g_unk0066a884 = 0;
}

static void Map_DrawBonusModeMenu(int selected, float alpha) {
    char text[3][128];
    int area;
    int vehicle_area;
    int name;
    int count;
    int opacity;
    int item_opacity;
    int index;
    int r;
    int g;
    int b;
    float y;
    NuStrCpy(text[0], TTab[g_unk0066a644 != -1 ? 66 : 575]);
    NuStrCpy(text[1], TTab[67]);
    NuStrCpy(text[2], TTab[68]);
    switch (g_unk0066a644) {
        case 0:
            area = 7;
            vehicle_area = 8;
            break;
        case 1:
            area = 16;
            vehicle_area = 17;
            break;
        case 2:
            area = 25;
            vehicle_area = 26;
            break;
        default:
            area = 27;
            vehicle_area = -1;
            break;
    }
    name = AData[area].name_id;
    if (name != -1 && TTab[name] != NULL) {
        NuStrCat(text[1], " (");
        NuStrCat(text[1], TTab[name]);
        NuStrCat(text[1], ")");
    }
    name = AData[vehicle_area].name_id;
    if (name != -1 && TTab[name] != NULL) {
        NuStrCat(text[2], " (");
        NuStrCat(text[2], TTab[name]);
        NuStrCat(text[2], ")");
    }
    count = g_unk0066a644 != -1 ? 3 : 1;
    opacity = (int)(alpha * 128.0f);
    y = HubBonusMenuY - (count - 1) * -0.1f;
    for (index = 0; index < count; index++) {
        if (selected && g_unk0370642c == index) {
            if (menu_flash) {
                r = MENUFLASH0R;
                g = MENUFLASH0G;
                b = MENUFLASH0B;
            } else {
                r = MENUFLASH1R;
                g = MENUFLASH1G;
                b = MENUFLASH1B;
            }
        } else {
            r = MENUENTRYR;
            g = MENUENTRYG;
            b = MENUENTRYB;
        }
        item_opacity = opacity;
        if (index == 2 && GetMiniKitIDs(0, NULL, NULL, NULL, NULL) < 1) {
            item_opacity = opacity / 4;
        }
        SmartTextEx((unsigned char *)text[index], 0.0f, y, 1.0f, 0.7f, 0.7f, 0.7f, 0, r, g, b, 1.7f, 1, NULL, 0, item_opacity);
        y -= 0.2f;
    }
}

/* The characters that go along in free play: the ones that the players have, in a random order after the two chosen ones. */
static void Map_MakeFreePlayList(int first_model, int second_model) {
    int area = LDataList[g_unk03706404].area_index;
    int index;
    int id;
    int first;
    int second;
    int count;
    APICHARACTERMODELLIST *character;
    APICHARACTERMODELLIST saved;
    fpcount = 0;
    MakeFreePlayModelList(first_model, second_model, area, -1, 1);
    if ((AData[area].flags & 5) == 5) {
        for (index = 0; index < FreePlayCharacterCount; index++) {
            id = FreePlayCharacters[index].model_id;
            if ((CDataList[id].model_flags & CHARACTER_MODEL_MINIKIT) && CollectIndex(&g_unk00641bb0, id) != -1 &&
                id != FreePlayPlayers[0] && id != FreePlayPlayers[1] && Collected(id)) {
                fplist[fpcount++] = FreePlayCharacters[index];
            }
        }
    } else {
        count = g_unk03707524 + g_unk03707760;
        character = FreePlayCharacters;
        for (index = 0; index < count; index++) {
            id = character[index + 2].model_id;
            if (id == -1) {
                break;
            }
            if (area != -1) {
                if (AData[area].flags & 1) {
                    if (!(CDataList[id].model_flags & CHARACTER_MODEL_VEHICLE)) {
                        continue;
                    }
                } else if (CDataList[id].model_flags & CHARACTER_MODEL_VEHICLE) {
                    continue;
                }
            }
            if (Collected(id)) {
                fplist[fpcount++] = character[index + 2];
            }
        }
    }
    fplist[fpcount].model_id = -1;
    if (fpcount > 3) {
        for (index = 0; index < 64; index++) {
            first = qrand() / (0xffff / (fpcount - 2) + 1);
            second = (first + qrand() / (0xffff / (fpcount - 3) + 1)) % (fpcount - 2);
            first += 2;
            second += 2;
            saved = fplist[first];
            fplist[first] = fplist[second];
            fplist[second] = saved;
        }
    }
}

static void UpdateIconWibble(void) {
    int index;
    for (index = 0; index < 4; index++) {
        HubIconWibbleTime[index] -= FRAMETIME;
        if (HubIconWibbleTime[index] <= 0.0f) {
            HubIconWibbleRate[index] = (int)((qrand() * (1.0f / 65535.0f)) * 262144.0f - 131072.0f);
            HubIconWibbleTime[index] = (qrand() * (1.0f / 65535.0f)) * 2.0f + 1.0f;
        }
        HubIconWibbleAngle[index] += (HubIconWibbleRate[index] * FRAMETIME);
    }
}

/* The collection that has the characters for an area. */
static inline COLLECT *FreePlayCollection(int area) {
    if (AData[area].flags & 1) {
        if (AData[area].flags & 4) {
            return &g_unk00641bb0;
        }
        return &g_unk00641ba4;
    }
    return &g_unk00641b98;
}

void Map_UpdateFreePlaySelect(void) {
    COLLECT *collect = FreePlayCollection(hub_freeplay_area);
    int count;
    int columns;
    int rows;
    int player;
    int other;
    int previous;
    int row;
    int column;
    int exit;
    int confirmed;
    int active;
    int held;
    int pressed;
    int up;
    int down;
    int left;
    int right;
    int up_held;
    int down_held;
    int left_held;
    int right_held;
    if (!Old_Game.missing && ExtrasCheats[0].on) {
        count = collect->extra_count;
        columns = collect->extra_columns;
    } else {
        count = collect->grid_count;
        columns = collect->columns;
    }
    if (freeplay_time[0] > 0.0f) {
        freeplay_time[0] -= FRAMETIME;
    }
    if (freeplay_time[1] > 0.0f) {
        freeplay_time[1] -= FRAMETIME;
    }
    UpdateIconWibble();
    switch (freeplaymode) {
        case FREEPLAY_MENU_OPENING:
            freeplaytime += FRAMETIME;
            if (freeplaytime >= freeplayduration) {
                freeplaymode = FREEPLAY_MENU_CHOOSING;
                freeplaytime = 0.0f;
                freeplayduration = 0.0f;
                for (player = 0; player < 2; player++) {
                    freeplay_i[player] = CollectIndex(collect, MapPacket.player_model[player]);
                    if (freeplay_i[player] == -1) {
                        freeplay_i[player] = player;
                        if (player == 1 && freeplay_i[0] == 1) {
                            freeplay_i[1] = 0;
                        }
                    }
                    freeplay_selected[player] = 0;
                }
            }
            break;
        case FREEPLAY_MENU_CHOOSING:
            rows = count / columns + 1;
            exit = 0;
            confirmed = 0;
            active = 0;
            for (player = 0; player < 2; player++) {
                other = (player - 1) & 1;
                if (MapPacket.active_player[player]) {
                    if (GamePad[player].bound_pad->paddata_db & GAMEPAD_MENUSELECT) {
                        switch (freeplay_selected[player]) {
                            case 1:
                                if (freeplay_time[player] <= 0.0f) {
                                    freeplay_selected[player] = 2;
                                    PlaySfx("MenuSelect", NULL);
                                }
                                break;
                            case 0:
                                if (freeplay_time[player] <= 0.0f && freeplay_selected[player] == 0) {
                                    int id = collect->items[freeplay_i[player]].id;
                                    if (Collected(id)) {
                                        freeplay_selected[player] = 1;
                                        freeplay_time[player] = HubFreePlaySelectionWait;
                                        PlaySfx("MenuSelect", NULL);
                                    } else {
                                        PlaySfx("MenuNoEntry", NULL);
                                    }
                                }
                                break;
                        }
                    } else if (GamePad[player].bound_pad->paddata_db & GAMEPAD_MENUCANCEL) {
                        switch (freeplay_selected[player]) {
                            case 2:
                                if (MapPacket.active_player[other] && freeplay_selected[other] < freeplay_selected[player]) {
                                    freeplay_selected[player] = 1;
                                    PlaySfx("MenuBack", NULL);
                                }
                                break;
                            case 1:
                                if (freeplay_time[player] <= 0.0f) {
                                    BigIconAlpha[player] = 0.0f;
                                    freeplay_selected[player] = 0;
                                    freeplay_time[player] = HubFreePlaySelectionWait;
                                    PlaySfx("MenuBack", NULL);
                                }
                                break;
                            case 0:
                                if (freeplay_time[player] <= 0.0f) {
                                    exit = 1;
                                }
                                break;
                        }
                    } else if (freeplay_selected[player] == 0) {
                        held = GamePad[player].buttons_held | GamePad[player].left_held;
                        pressed = GamePad[player].buttons_pressed | GamePad[player].left_pressed;
                        previous = freeplay_i[player];
                        up = pressed & PADBIT_UP;
                        up_held = held & PADBIT_UP;
                        down = pressed & PADBIT_DOWN;
                        down_held = held & PADBIT_DOWN;
                        left = pressed & PADBIT_LEFT;
                        left_held = held & PADBIT_LEFT;
                        right = pressed & PADBIT_RIGHT;
                        right_held = held & PADBIT_RIGHT;
                        if (up && down) {
                            up = down = 0;
                        }
                        if (left && right) {
                            left = right = 0;
                        }
                        if (up_held && down_held) {
                            up_held = down_held = 0;
                        }
                        if (left_held && right_held) {
                            left_held = right_held = 0;
                        }
                        MenuRepeat(&up_held, &up, &g_unk03706280[player], &g_unk037062a4[player], 0.1f, FRAMETIME);
                        MenuRepeat(&down_held, &down, &g_unk03706278[player], &g_unk037063c0[player], 0.1f, FRAMETIME);
                        MenuRepeat(&left_held, &left, &g_unk037062a8[player], &g_unk03706298[player], 0.1f, FRAMETIME);
                        MenuRepeat(&right_held, &right, &g_unk03706268[player], &g_unk03706264[player], 0.1f, FRAMETIME);
                        if (up) {
                            do {
                                freeplay_i[player] -= columns;
                                if (freeplay_i[player] < 0) {
                                    freeplay_i[player] += columns * rows;
                                    if (freeplay_i[player] >= count) {
                                        freeplay_i[player] -= columns;
                                    }
                                }
                                MapPacket.player_model[player] = collect->items[freeplay_i[player]].id;
                            } while (MapPacket.player_model[player] == MapPacket.player_model[other]);
                        } else if (down) {
                            do {
                                freeplay_i[player] += columns;
                                if (freeplay_i[player] >= count) {
                                    if (freeplay_i[player] < rows * columns) {
                                        freeplay_i[player] += columns;
                                    }
                                    freeplay_i[player] -= rows * columns;
                                }
                                MapPacket.player_model[player] = collect->items[freeplay_i[player]].id;
                            } while (MapPacket.player_model[player] == MapPacket.player_model[other]);
                        } else if (left) {
                            do {
                                row = freeplay_i[player] / columns;
                                column = freeplay_i[player] % columns;
                                column--;
                                if (column < 0) {
                                    column += columns;
                                }
                                freeplay_i[player] = row * columns + column;
                                while (freeplay_i[player] >= count) {
                                    freeplay_i[player]--;
                                }
                                MapPacket.player_model[player] = collect->items[freeplay_i[player]].id;
                            } while (MapPacket.player_model[player] == MapPacket.player_model[other]);
                        } else if (right) {
                            do {
                                row = freeplay_i[player] / columns;
                                column = freeplay_i[player] % columns;
                                column++;
                                if (column >= columns) {
                                    column -= columns;
                                }
                                freeplay_i[player] = row * columns + column;
                                if (freeplay_i[player] >= count) {
                                    freeplay_i[player] = row * columns;
                                }
                                MapPacket.player_model[player] = collect->items[freeplay_i[player]].id;
                            } while (MapPacket.player_model[player] == MapPacket.player_model[other]);
                        }
                        if (freeplay_i[player] != previous) {
                            PlaySfx("MenuMove", NULL);
                            BigIconAlpha[player] = 0.0f;
                        }
                    }
                    active++;
                    if (freeplay_selected[player] == 2) {
                        confirmed++;
                    }
                }
            }
            if (confirmed == active) {
                Map_MakeFreePlayList(MapPacket.player_model[0], MapPacket.player_model[1]);
                freeplaymode = FREEPLAY_MENU_CONFIRMED;
                freeplaytime = 0.0f;
                freeplayduration = 1.0f;
            } else if (exit) {
                freeplaymode = FREEPLAY_MENU_CANCELLED;
                freeplaytime = 0.0f;
                freeplayduration = 0.6f;
                fpcount = 0;
                PlaySfx("MenuBack", NULL);
            }
            break;
        case FREEPLAY_MENU_CONFIRMED:
            freeplaytime += FRAMETIME;
            if (freeplaytime >= freeplayduration) {
                freeplaymode = FREEPLAY_MENU_STARTING;
                freeplaytime = 0.0f;
                freeplayduration = 1.5f;
            }
            break;
        case FREEPLAY_MENU_STARTING:
            freeplaytime += FRAMETIME;
            if (freeplaytime >= freeplayduration) {
                makeplayerlist_freeplay = 1;
                new_level = g_unk03706404;
                NextArea_FreePlay = 1;
                FreePlay = 1;
                new_level = FUN_00476c00(new_level);
                g_unk0066a33c = 1;
                Fade = 1.0f;
                g_unk0066b3e4 = 1;
                g_unk0066b3c4 = 1;
                g_unk0066b3c8 = 1;
            }
            break;
        case FREEPLAY_MENU_CANCELLED:
            freeplaytime += FRAMETIME;
            if (freeplaytime >= freeplayduration) {
                WipeBackToMap();
            }
            break;
    }
    for (player = 0; player < 2; player++) {
        if (freeplaymode == FREEPLAY_MENU_CHOOSING) {
            BigIconAlpha[player] = SeekLinearF(BigIconAlpha[player], 1.0f, FRAMETIME * 2.0f);
        } else {
            BigIconAlpha[player] = 0.0f;
        }
    }
}

static void Map_DrawIconCursors(COLLECT *collect, int active_cursors, float alpha, float scale) {
    int player;
    int index;
    int id;
    float z;
    if (alpha <= 0.0f || scale < 0.0f) {
        return;
    }
    z = 0.0f;
    for (player = 1; player >= 0; player--) {
        int wibble = player << 1;
        id = *(i16 *)((char *)MapPacket.player_model + wibble);
        index = CollectIndex(collect, id);
        if (index != -1) {
            if (!Collected(id)) {
                id = -1;
            }
            int frame = player == 0 ? 455 : 453;
            if (active_cursors && MapPacket.active_player[player]) {
                float size;
                float time;
                z -= 0.0025f;
                size = HubFreePlayCursorSize;
                if (freeplay_time[player] > 0.0f) {
                    time = freeplay_time[player] / HubFreePlaySelectionWait;
                    if (!freeplay_selected[player]) {
                        time = 1.0f - time;
                    }
                    size = (1.0f - (NU_COS_LUT_F(time * 32768.0f) + 1.0f) * 0.5f) * HubFreePlayCursorSize;
                } else if (freeplay_selected[player]) {
                    size = 0.0f;
                }
                size *= scale;
                if (size > 0.0f) {
                    DrawPlayerIcon(id, (NuTrigTable[HubIconWibbleAngle[wibble] >> 1] * 0.01f) + g_unk03724000[index].x,
                                   (NuTrigTable[HubIconWibbleAngle[wibble + 1] >> 1] * 0.01f) + g_unk03724000[index].y, z, size, frame,
                                   alpha, alpha, 1);
                }
            } else {
                DrawPlayerIcon(id, g_unk03724000[index].x, g_unk03724000[index].y, 0.0f, ICONSIZE * g_unk00641bd4 * scale, frame, alpha,
                               alpha, 1);
            }
        }
    }
}

extern "C" void Map_FixUpMiniKits(WORLDINFO *world, VARIPTR *buffer, VARIPTR *end) {
    char name[128];
    int i;
    int j;
    int direction;
    int id;
    int count;
    buffer->intaddr = (buffer->intaddr + 3) & ~3;
    world->minikit_stands = (MINIKITSTAND *)buffer->intaddr;
    buffer->intaddr = (buffer->intaddr + AREA_COUNT * sizeof(MINIKITSTAND) + 3) & ~3;
    world->minikits = (MINIKIT **)buffer->intaddr;
    memset(world->minikits, 0, AREA_COUNT * sizeof(MINIKIT *));
    buffer->intaddr += AREA_COUNT * sizeof(MINIKIT *);
    for (i = 0; i < AREA_COUNT; i++) {
        world->minikits[i] = NULL;
        if (AData[i].flags & 0x10) {
            count = 10;
        } else {
            count = 0;
        }
        id = AData[i].minikit_id;
        if (count > 0 && id != -1) {
            world->minikits[i] = (MINIKIT *)buffer->intaddr;
            buffer->intaddr += sizeof(MINIKIT);
            LoadMiniKit(world->minikits[i], i, buffer, end);
            if (world->minikits[i]->scene == NULL) {
                world->minikits[i] = NULL;
                buffer->intaddr -= sizeof(MINIKIT);
            } else {
                world->minikits[i]->pieces = (MINIKIT_PIECE *)buffer->intaddr;
                world->minikits[i]->piece_count = count;
                world->minikits[i]->area_index = i;
                memset(world->minikits[i]->pieces, 0, count * sizeof(MINIKIT_PIECE));
                buffer->intaddr += count * sizeof(MINIKIT_PIECE);
                for (j = 0; j < count; j++) {
                    for (direction = 0; direction <= 5; direction++) {
                        sprintf(name, "%s_%s_%i", CDataList[id].name, MiniKitDirectionNames[direction], j);
                        if (NuSpecialFind(world->minikits[i]->scene, &world->minikits[i]->pieces[j].special, name, 1)) {
                            world->minikits[i]->pieces[j].matrix = *NuSpecialGetInstanceMtx(&world->minikits[i]->pieces[j].special);
                            world->minikits[i]->pieces[j].direction = direction;
                            break;
                        }
                    }
                }
                sprintf(name, "%s_shadow", CDataList[id].name);
                NuSpecialFind(world->minikits[i]->scene, &world->minikits[i]->shadow, name, 1);
            }
        }
    }
}

void Map_InitMiniKits(void) {
    MINIKITSTAND *stand = WORLD->minikit_stands;
    int i;
    float height;
    NUVEC *points;
    NUVEC *point;
    if (stand != NULL) {
        for (i = 0; i < AREA_COUNT; i++, stand++) {
            stand->position.y = 2000000.0f;
            stand->scale = 0.0f;
            stand->target_scale = 0.0f;
            stand->rotation = qrand();
            if (AData[i].viewer_spline != NULL && AData[i].viewer_spline->len >= 4) {
                points = (NUVEC *)AData[i].viewer_spline->pts;
                point = &points[2];
                stand->position = *point;
                stand->rotation = NuAtan2D(points[3].x - point->x, points[3].z - point->z);
                height = GameShadow(NULL, &stand->position, 5.0f, -1);
                if (height != 2000000.0f) {
                    stand->position.y = height;
                }
                NuMtxSetTranslation(&stand->shadow, &stand->position);
                stand->phase_x = qrand();
                stand->phase_y = qrand();
                stand->phase_z = qrand();
                stand->phase_height = qrand();
                stand->rate_x = (int)(((qrand() * (1.0f / 65535.0f)) * 5461.0f) + 5461.0f);
                stand->rate_y = (int)(((qrand() * (1.0f / 65535.0f)) * 5461.0f) + 5461.0f);
                stand->rate_z = (int)(((qrand() * (1.0f / 65535.0f)) * 5461.0f) + 5461.0f);
                stand->rate_height = (int)(((qrand() * (1.0f / 65535.0f)) * 10922.0f) + 10922.0f);
                stand->push_x = 0.0f;
                stand->offset_x = 0.0f;
                stand->push_z = 0.0f;
                stand->offset_z = 0.0f;
            }
            stand->pitch = 0;
            stand->target_rotation = stand->rotation;
            stand->rotation_velocity = 0;
            stand->tilt = 0;
            stand->target_visible = 0;
            stand->visible = 0;
        }
    }
}

static int FUN_0047e080(int area) {
    MINIKITSTAND *stand;
    float bottom;
    float top;
    float radius;
    float y_scale;
    float scale;
    float x;
    float z;
    int id = AData[area].minikit_id;
    if (id == -1 || WORLD->minikit_stands == NULL) {
        return 0;
    }
    stand = &WORLD->minikit_stands[area];
    bottom = CDataList[id].bottom;
    top = CDataList[id].top;
    radius = CDataList[id].collision_radius;
    stand->radius = radius;
    y_scale = (top - bottom) / (radius * 2.0f);
    stand->y_scale = y_scale;
    x = stand->position.x + stand->offset_x;
    stand->centre.x = x;
    z = stand->position.z + stand->offset_z;
    stand->centre.z = z;
    stand->centre.y = (top + bottom) * 0.5f + stand->position.y;
    scale = stand->scale;
    stand->centre.y += (1.0f - (NU_COS_LUT_F(scale * 32768.0f) + 1.0f) * 0.5f) * 0.333f;
    stand->centre.y += scale * NU_SIN_LUT(stand->phase_height) * 0.025f;
    stand->centre.y = (stand->centre.y + AData[area].minikit_height);
    stand->minimum.x = (x - radius);
    stand->maximum.x = (x + radius);
    stand->minimum.y = stand->centre.y - y_scale * radius;
    stand->maximum.y = stand->centre.y + y_scale * radius;
    stand->minimum.z = (z - radius);
    stand->maximum.z = (z + radius);
    return 1;
}

void Map_UpdateMiniKits(void) {
    int count[AREA_COUNT];
    NUVEC target;
    MINIKITSTAND *stand;
    MINIKIT *kit;
    int i;
    int j;
    int viewer;
    int closest;
    float target_scale;
    int rate;
    int tilt;
    int visible;
    float distance;
    float closest_distance;
    float speed;
    float turn;
    u16 angle;
    u16 old_rotation;
    if (WORLD->minikits == NULL || WORLD->minikit_stands == NULL) {
        return;
    }
    viewer = GetMenuID() == 0xc;
    if (g_unk037063e0[0] > 0.0f && g_unk037063e0[1] > 0.0f) {
        speed = (g_unk037063e0[0] + g_unk037063e0[1]) * 0.5f;
        angle = (int)(RotDiff(g_unk037063f4[0], g_unk037063f4[1]) * 0.5f + g_unk037063f4[0] + GameCam->heading);
    } else if (g_unk037063e0[0] > 0.0f) {
        speed = g_unk037063e0[0];
        angle = GameCam->heading + g_unk037063f4[0];
    } else if (g_unk037063e0[1] > 0.0f) {
        speed = g_unk037063e0[1];
        angle = GameCam->heading + g_unk037063f4[1];
    } else {
        speed = 0.0f;
        angle = 0;
    }
    closest = -1;
    closest_distance = 25.0f;
    stand = WORLD->minikit_stands;
    for (i = 0; i < AREA_COUNT; i++, stand++) {
        kit = WORLD->minikits[i];
        if (kit == NULL) {
            continue;
        }
        count[i] = g_unk03710c9c[i].minikit_count;
        if (count[i] > kit->piece_count) {
            count[i] = kit->piece_count;
        }
        target_scale = stand->target_scale;
        if (stand->scale == target_scale) {
            if (i == g_unk037063f0 && count[i] == kit->piece_count && viewer) {
                stand->target_scale = 1.0f;
            } else {
                stand->target_scale = 0.0f;
            }
            target_scale = stand->target_scale;
        }
        stand->scale = SeekLinearF(stand->scale, target_scale, FRAMETIME * 0.6666667f);
        if (stand->scale > 0.0f) {
            PlaySfx("ui_hover_lp", &stand->position);
        }
        target.x = (0.0f - stand->offset_x) * 5.0f;
        target.z = (0.0f - stand->offset_z) * 5.0f;
        stand->push_x = SeekValF(stand->push_x, target.x, 10.0f);
        stand->push_z = SeekValF(stand->push_z, target.z, 10.0f);
        old_rotation = stand->rotation;
        stand->offset_x += stand->push_x * FRAMETIME;
        stand->offset_z += stand->push_z * FRAMETIME;
        if (i == g_unk037063f0) {
            if (speed > 0.0f) {
                stand->target_rotation = TurnRot(stand->target_rotation, angle + 0x8000, (int)(stand->scale * 32768.0f));
            }
            stand->target_visible = count[i];
            if (viewer && count[i] >= kit->piece_count &&
                ((MapPacket.active_player[0] && (GamePad[0].buttons_held & 0x20)) ||
                 (MapPacket.active_player[1] && (GamePad[1].buttons_held & 0x20)))) {
                stand->target_visible = 1;
            }
        } else {
            stand->target_visible = 0;
            if (count[i] == 0) {
                stand->visible = 0;
            } else if (g_unk037063f0 == -1) {
                distance = NuVecXZDistSqr(&stand->position, &GameCam->position, NULL);
                if (distance < closest_distance) {
                    closest_distance = distance;
                    closest = i;
                }
            }
        }
        stand->rotation = SeekRot(stand->rotation, stand->target_rotation, 3.0f);
        rate = (int)(RotDiff(old_rotation, stand->rotation) / FRAMETIME);
        if (rate < -65536) {
            rate = -65536;
        } else if (rate > 65536) {
            rate = 65536;
        }
        rate /= 8;
        if (rate < -4551) {
            rate = -4551;
        } else if (rate > 4551) {
            rate = 4551;
        }
        stand->rotation_velocity = SeekRot(stand->rotation_velocity, rate, 8.0f);
        tilt = 0;
        if (speed > 0.0f) {
            int turned = RotDiff(old_rotation, stand->rotation);
            turn = abs(turned) / FRAMETIME;
            if (turn < 32768.0f) {
                tilt = (int)((1.0f - turn * (1.0f / 32768.0f)) * 4551.0f);
            }
        }
        stand->tilt = SeekRot(stand->tilt, -tilt, 3.0f);
        visible = count[i];
        for (j = 0; j < kit->piece_count; j++) {
            kit->pieces[j].enabled = 0;
            if (NuSpecialExistsFn(&kit->pieces[j].special)) {
                NuSpecialSetVisibility(&kit->pieces[j].special, 0);
                if (j < visible) {
                    kit->pieces[j].enabled = 1;
                }
            }
        }
        stand->phase_x += stand->rate_x * FRAMETIME;
        if (stand->phase_x > 65536) {
            stand->phase_x -= 65536;
        }
        stand->phase_y += stand->rate_y * FRAMETIME;
        if (stand->phase_y > 65536) {
            stand->phase_y -= 65536;
        }
        stand->phase_z += stand->rate_z * FRAMETIME;
        if (stand->phase_z > 65536) {
            stand->phase_z -= 65536;
        }
        stand->phase_height += stand->rate_height * FRAMETIME;
        if (stand->phase_height > 65536) {
            stand->phase_height -= 65536;
        }
        FUN_0047e080(i);
    }
    if (closest != -1) {
        WORLD->minikit_stands[closest].target_visible = count[closest];
    }
    stand = WORLD->minikit_stands;
    for (i = 0; i < AREA_COUNT; i++, stand++) {
        if (WORLD->minikits[i] == NULL) {
            continue;
        }
        if (stand->visible != stand->target_visible &&
            (int)(GameTimer.time_elapsed / 0.15f) != (int)(GameTimer.last_time_elapsed / 0.15f)) {
            if (stand->visible < stand->target_visible) {
                stand->visible++;
            } else if (stand->visible > stand->target_visible) {
                stand->visible--;
            }
            if (i == g_unk037063f0) {
                PlaySfx("LegoForm", &stand->position);
            }
            NewRumbleAllPlayers(0.0f, 0.0f, 1);
        }
        if (count[i] > 0 && stand->visible > 0) {
            PushAway(&stand->centre, stand->radius, &stand->minimum, &stand->maximum, NULL, NULL, 2.5f, 5);
            AIAntinodeCreateSingleFrame(&stand->centre, stand->radius);
        }
    }
}

void Map_DrawMiniKits(WORLDINFO *world) {
    NUMTX piece;
    NUMTX matrix;
    MINIKITSTAND *stand;
    MINIKIT *kit;
    int i;
    int j;
    float scale;
    float lift;
    float height;
    u16 x_rotation;
    u16 y_rotation;
    u16 z_rotation;
    u16 rotation;
    if (world->minikits == NULL || world->minikit_stands == NULL) {
        return;
    }
    stand = world->minikit_stands;
    for (i = 0; i < AREA_COUNT; i++, stand++) {
        kit = world->minikits[i];
        if (kit == NULL || AData[i].minikit_id == -1) {
            continue;
        }
        scale = stand->scale;
        lift = (1.0f - (NU_COS_LUT_F(scale * 32768.0f) + 1.0f) * 0.5f) * 0.333f;
        x_rotation = (int)(NU_SIN_LUT(WORLD->minikit_stands[i].phase_x) * 910.0f);
        y_rotation = (int)(NU_SIN_LUT(WORLD->minikit_stands[i].phase_y) * 910.0f);
        z_rotation = (int)(NU_SIN_LUT(WORLD->minikit_stands[i].phase_z) * 910.0f);
        rotation = (int)((RotDiff(0, y_rotation) * scale) + stand->rotation);
        height = scale * NU_SIN_LUT(stand->phase_height) * 0.025f;
        VuMtxSetRotationX(&matrix, (int)((RotDiff(0, stand->tilt) + RotDiff(0, stand->pitch)) * scale));
        VuMtxRotateX(&matrix, (int)(RotDiff(0, x_rotation) * scale));
        VuMtxRotateZ(&matrix, (int)(RotDiff(0, z_rotation) * scale));
        VuMtxRotateY(&matrix, rotation);
        matrix._30 = stand->position.x + stand->offset_x;
        matrix._31 = stand->position.y + AData[i].minikit_height + height + lift;
        matrix._32 = stand->position.z + stand->offset_z;
        NuMtxPreRotateZ(&matrix, (int)(RotDiff(0, stand->rotation_velocity) * scale));
        for (j = 0; j < world->minikits[i]->piece_count; j++) {
            if (kit->pieces[j].enabled && NuSpecialExistsFn(&kit->pieces[j].special) && j < stand->visible) {
                piece = kit->pieces[j].matrix;
                NuMtxMulVU0(&piece, &piece, &matrix);
                NuSpecialDrawAt(&kit->pieces[j].special, &piece);
            }
        }
        if (NuSpecialExistsFn(&kit->shadow) && g_unk03710c9c[i].minikit_count >= 1) {
            piece = stand->shadow;
            NuMtxPreRotateY(&piece, rotation);
            piece._30 += stand->offset_x;
            piece._31 += 0.005f;
            piece._32 += stand->offset_z;
            NuSpecialDrawAtAlpha(&kit->shadow, &piece, 1.0f - (stand->scale * 0.5f));
        }
    }
}

void Map_LockUnlockDoors(void) {
    NUHSPECIAL *special;
    int i;
    int open;
    int closed;
    for (i = 0; i < AREA_COUNT; i++) {
        if (AData[i].door != NULL) {
            if (Game.area_save[i].unlocked) {
                if (AData[i].door->locked) {
                    Obstacle_SetToStart(AData[i].door);
                    Obstacle_Unlock(NULL, AData[i].door);
                }
                open = 1;
                closed = 0;
            } else {
                if (!AData[i].door->locked) {
                    Obstacle_SetToStart(AData[i].door);
                    Obstacle_Lock(NULL, AData[i].door);
                }
                open = 0;
                closed = 1;
            }
            if (NuSpecialExistsFn(&AData[i].open_light)) {
                NuSpecialSetVisibility(&AData[i].open_light, open);
            }
            if (NuSpecialExistsFn(&AData[i].closed_light)) {
                NuSpecialSetVisibility(&AData[i].closed_light, closed);
            }
        }
    }
    for (i = 0; i < 3; i++) {
        special = &LevHSpecial[8 + i * 2];
        if (EpisodeComplete(i, NULL)) {
            open = 1;
            closed = 0;
        } else {
            open = 0;
            closed = 1;
        }
        if (NuSpecialExistsFn(&special[0])) {
            NuSpecialSetVisibility(&special[0], open);
        }
        if (NuSpecialExistsFn(&special[1])) {
            NuSpecialSetVisibility(&special[1], closed);
        }
    }
    for (i = 0; i < AREA_COUNT; i++) {
        if (AData[i].minikit_door != NULL) {
            if (Game.area_save[i].minikit_count > 0) {
                if (AData[i].minikit_door->locked) {
                    Obstacle_SetToStart(AData[i].minikit_door);
                    Obstacle_Unlock(NULL, AData[i].minikit_door);
                }
            } else if (!AData[i].minikit_door->locked) {
                Obstacle_SetToStart(AData[i].minikit_door);
                Obstacle_Lock(NULL, AData[i].minikit_door);
            }
        }
    }
}

static void Map_DrawMiniKitCount(float x, float y, int count, int total, float alpha) {
    char text[128];
    float opacity = alpha * 128.0f;
    int object = HubDrawMiniKitCharacter ? 497 : 496;
    int rotation;
    int tilt;
    float scale;
    HubDrawMiniKitCharacter = 0;
    if (total == 1) {
        NuStrCpy(text, count == 1 ? (char *)"$" : (char *)"X");
    } else {
        sprintf(text, "%i/%i", count, total);
    }
    Text3DEx((unsigned char *)text, x, y, 1.0f, PANEL_MINIKITCOUNTSCALE * stats_xscale, PANEL_MINIKITCOUNTSCALE, PANEL_MINIKITCOUNTSCALE, 0,
             255, 0, 127, (int)opacity);
    rotation = (int)((NuFmod(GlobalTimer.time_elapsed, 4.0f) * 0.25f) * 65536.0f);
    scale = NU_SIN_LUT((int)(alpha * 16384.0f)) * PANEL_MINIKITSCALE;
    tilt = (int)(NU_SIN_LUT(rotation * 2) * 1820.0f);
    DrawPanel3DObjectNoAlpha(x, y + PANEL_MINIKITY - PANEL_MINIKITCOUNTY, 1.0f, scale, scale, scale, tilt, rotation, 0,
                             &WORLD->level_objects[object].special, 2);
}

void Map_DrawImportantBrick(int object, float x, float y, float alpha, int count, int total) {
    char text[32];
    int rotation = (int)((NuFmod(GlobalTimer.time_elapsed, 4.0f) * 0.25f) * 65536.0f);
    float scale = NU_SIN_LUT((int)(alpha * 16384.0f)) * PANEL_REDBRICKSCALE;
    int tilt = (int)(NU_SIN_LUT(rotation * 2) * 1820.0f);
    DrawPanel3DObjectNoAlpha(x, y + PANEL_MINIKITY - PANEL_MINIKITCOUNTY, 1.0f, scale, scale, scale, tilt, rotation, 0,
                             &WORLD->level_objects[object].special, 2);
    if (count > -1 && total > -1) {
        if (total == 1) {
            NuStrCpy(text, count == 1 ? (char *)"$" : (char *)"X");
        } else {
            sprintf(text, "%i/%i", count, total);
        }
        Text3DEx((unsigned char *)text, x, y, 1.0f, PANEL_MINIKITCOUNTSCALE * stats_xscale, PANEL_MINIKITCOUNTSCALE,
                 PANEL_MINIKITCOUNTSCALE, 0, 255, 0, 127, (int)(alpha * 128.0f));
    }
}

/* What the players have done in an area. */
void Map_DrawAreaStats(float alpha, int area_index, int mode) {
    char text[128];
    AREA_DATA *area = &AData[area_index];
    float opacity = alpha * 128.0f;
    int title_opacity = (int)opacity;
    float scale;
    SmartTextEx((unsigned char *)TTab[area->name_id], 0.0f, g_unk0064c9d4, 1.0f, HubEpisodeSubtitleSize, HubEpisodeSubtitleSize,
                HubEpisodeSubtitleSize, 0, HubEpisodeRed, HubEpisodeGreen, HubEpisodeBlue, 1.7f, 1, NULL, 0, title_opacity);
    if (Game.area_save[area_index].complete && area_index != 27) {
        CountOpenEpisodeAreas(area->episode_index, area_index);
        DrawBuildUpBar(g_unk0064c970, (MAPEPISODETITLEY + PANEL_MINIKITY) - PANEL_MINIKITCOUNTY, 100, 100,
                       NU_SIN_LUT((int)(alpha * 16384.0f)), 1.0f);
        NuStrCpy(text, Game.area_save[area_index].buildup_done[0] ? (char *)"$" : (char *)"X");
        Text3DEx((unsigned char *)text, g_unk0064c970, MAPEPISODETITLEY, 1.0f, PANEL_MINIKITCOUNTSCALE, PANEL_MINIKITCOUNTSCALE,
                 PANEL_MINIKITCOUNTSCALE, 0, 255, 0, 127, (int)opacity);
        SmartTextEx((unsigned char *)TTab[823], g_unk0064c970, HubTrueJediLabelOffset + MAPEPISODETITLEY, 1.0f, HubTrueJediLabelScale,
                    HubTrueJediLabelScale, HubTrueJediLabelScale, 0, HubTrueJediLabelRed, HubTrueJediLabelGreen, HubTrueJediLabelBlue,
                    HubTrueJediLabelWidth, 1, NULL, 0, (int)(HubTrueJediTypeAlpha * alpha));
        DrawBuildUpBar(g_unk0064c97c, (MAPEPISODETITLEY + PANEL_MINIKITY) - PANEL_MINIKITCOUNTY, 100, 100,
                       NU_SIN_LUT((int)(alpha * 16384.0f)), 1.0f);
        NuStrCpy(text, Game.area_save[area_index].buildup_done[1] ? (char *)"$" : (char *)"X");
        Text3DEx((unsigned char *)text, g_unk0064c97c, MAPEPISODETITLEY, 1.0f, PANEL_MINIKITCOUNTSCALE, PANEL_MINIKITCOUNTSCALE,
                 PANEL_MINIKITCOUNTSCALE, 0, 255, 0, 127, (int)opacity);
        SmartTextEx((unsigned char *)TTab[824], g_unk0064c97c, HubTrueJediLabelOffset + MAPEPISODETITLEY, 1.0f, HubTrueJediLabelScale,
                    HubTrueJediLabelScale, HubTrueJediLabelScale, 0, HubTrueJediLabelRed, HubTrueJediLabelGreen, HubTrueJediLabelBlue,
                    HubTrueJediLabelWidth, 1, NULL, 0, (int)(HubTrueJediTypeAlpha * alpha));
        if (area->flags & 0x10) {
            Map_DrawMiniKitCount(g_unk0064c96c, MAPEPISODETITLEY, Game.area_save[area_index].minikit_count, 10, alpha);
        }
        Map_DrawImportantBrick(498, g_unk0064c974, MAPEPISODETITLEY, alpha, Game.area_save[area_index].red_brick_collected, 1);
        Map_DrawImportantBrick(499, g_unk0064c978, MAPEPISODETITLEY, alpha, g_unk03707444, g_unk0370744c);
    } else {
        if (area_index == 27) {
            NuStrCpy(text, TTab[575]);
        } else {
            sprintf(text, "%s %i", TTab[60], area->area_index + 1);
        }
        SmartTextEx((unsigned char *)text, 0.0f, MAPEPISODETITLEY, 1.0f, HubEpisodeTitleSize, HubEpisodeTitleSize, HubEpisodeTitleSize, 0,
                    HubEpisodeRed, HubEpisodeGreen, HubEpisodeBlue, 1.7f, 1, NULL, 0, title_opacity);
    }
}

void Map_DrawMiniKitPanel(float alpha, int area_index) {
    char text[128];
    AREA_DATA *area = &AData[area_index];
    float opacity = alpha * 128.0f;
    char *title;
    float size;
    int id;
    int name_id;
    if (Game.area_save[area_index].minikit_complete) {
        size = HubEpisodeTitleSize;
        id = area->minikit_id;
        if (id != -1) {
            name_id = CDataList[id].name_id;
            if (name_id != -1) {
                SmartTextEx((unsigned char *)TTab[name_id], 0.0f, MAPEPISODETITLEY, 1.0f, HubEpisodeSubtitleSize, HubEpisodeSubtitleSize,
                            HubEpisodeSubtitleSize, 0, HubEpisodeRed, HubEpisodeGreen, HubEpisodeBlue, 1.7f, 1, NULL, 0, (int)opacity);
            }
        }
        sprintf(text, "(%s)", TTab[area->name_id]);
        title = text;
    } else if (Game.area_save[area_index].minikit_count > 0) {
        size = HubEpisodeSubtitleSize;
        Map_DrawMiniKitCount(0.0f, MAPEPISODETITLEY, Game.area_save[area_index].minikit_count, 10, alpha);
        title = TTab[area->name_id];
    } else {
        return;
    }
    if (size > 0.0f && title != NULL) {
        SmartTextEx((unsigned char *)title, 0.0f, g_unk0064c9d4, 1.0f, size, size, size, 0, HubEpisodeRed, HubEpisodeGreen, HubEpisodeBlue,
                    1.7f, 1, NULL, 0, (int)opacity);
    }
}

void Map_UpdateKit(void) {
    int back;
    int index;
    if (g_unk037063f0 != -1) {
        back = 0;
        for (index = 0; index < 2 && back == 0; index++) {
            if (MapPacket.active_player[index] != 0 && (GamePad[index].buttons_pressed & GAMEPAD_MENUCANCEL)) {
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

void FUN_0047f770(void) {
    char name[32];
    int i;
    int j;
    memset(&g_unk03706440, 0, sizeof(g_unk03706440));
    for (i = 0; i < 3; i++) {
        g_unk03706440.areas[i] = AISysFindArea(WORLD->ai_sys, HubAreaNames[i]);
        g_unk03706440.paths[i] = AISysFindPath(WORLD->ai_sys, HubAreaNames[i]);
        for (j = 0; j < 4; j++) {
            sprintf(name, "%s_%d", HubAreaNames[i], j + 1);
            g_unk03706440.area_locators[i][j] = AIPathFindLocator(WORLD->ai_sys, name);
        }
    }
    g_unk03706440.area = -1;
    g_unk03706440.area_message = SetAIMessage(gizaimessagesys, "Area", 0.0f, NULL);
    g_unk03706440.serving_message = SetAIMessage(gizaimessagesys, "ServingCustomer", 0.0f, NULL);
    g_unk03706440.counter_count = 0;
    for (i = 0; i < 4; i++) {
        sprintf(name, "CounterA_%d", i);
        g_unk03706440.counter_a[i] = AIPathFindLocator(WORLD->ai_sys, name);
        sprintf(name, "CounterB_%d", i);
        AILOCATOR *b = AIPathFindLocator(WORLD->ai_sys, name);
        AILOCATOR *a = g_unk03706440.counter_a[i];
        g_unk03706440.counter_b[i] = b;
        if (a == NULL || b == NULL) {
            break;
        }
        g_unk03706440.counter_count++;
    }
    g_unk03706440.serve_player = AIPathFindLocator(WORLD->ai_sys, "ServePlayer");
    g_unk03706440.table_count = 0;
    for (i = 0; i < 8; i++) {
        g_unk03706440.tables[i] = NULL;
    }
}

static void MapMakeListCharactersAvailable(i16 *characters) {
    GAMEOBJECT *object;
    int i;
    for (i = 0; i < 240; i++) {
        characters[i] = apicharsys->playermodelids[i];
    }
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if (object->flags_1fc & APIOBJECT_FLAG_IN_USE) {
            characters[object->id] = -1;
        }
    }
    characters[16] = -1;
    characters[14] = -1;
    characters[178] = -1;
    characters[161] = -1;
}

static int FUN_0047fa80(i16 *characters) {
    int candidates[240];
    int count = 0;
    int i;
    for (i = 0; i < 240; i++) {
        if (characters[i] != -1) {
            candidates[count++] = i;
        }
    }
    if (count == 0) {
        if (apicharsys->playermodelids[164] != -1) {
            candidates[count++] = 164;
        }
        if (apicharsys->playermodelids[197] != -1) {
            candidates[count++] = 197;
        }
        if (count == 0) {
            return -1;
        }
    }
    return candidates[NuRandInt() % count];
}

int GetRandomMapType(void) {
    i16 characters[240];
    MapMakeListCharactersAvailable(characters);
    return FUN_0047fa80(characters);
}

void FUN_0047fb40(void) {
    i16 characters[240];
    char name[32];
    int area;
    int i;
    AIPATH *path;
    GAMEOBJECT *object;
    if (player == NULL) {
        return;
    }
    area = -1;
    for (i = 0; i < 3; i++) {
        if (CheckPosAIArea(g_unk03706440.areas[i], g_unk037079a0[player->player_index], 0.0f)) {
            area = i;
            break;
        }
    }
    if (area == -1 || area == g_unk03706440.area) {
        return;
    }
    g_unk03706440.area = area;
    path = g_unk03706440.paths[g_unk03706440.area];
    if (path != NULL && AISysSetLevelPath(WORLD->ai_sys, (char *)path)) {
        for (i = 0; i < 8; i++) {
            object = Player[i];
            if (object != NULL && (object->flags_1fc & APIOBJECT_FLAG_IN_USE)) {
                AISysCharacterSetPath(&object->ai_packet, WORLD->ai_sys->aipathsys->levelpath);
                AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)object, &object->ai_packet, 0xff, (signed char)object->ground_flags);
            }
        }
    }
    MapMakeListCharactersAvailable(characters);
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if ((object->flags_1fc & APIOBJECT_FLAG_IN_USE) && object->player_index == -1 && object->ai_packet.creatdataix == 0xff) {
            object->tag_object_callback = NULL;
            RemoveGameObject(object);
        }
    }
    g_unk03706440.door_state = 0;
    g_unk03706440.barman = NULL;
    g_unk03706440.customer = NULL;
    SetAIMessage(gizaimessagesys, "ServingCustomer", 0.0f, g_unk03706440.serving_message);
    if (g_unk03706440.area_message != NULL) {
        g_unk03706440.area_message->val = g_unk03706440.area;
    }
    g_unk03706440.table_count = 0;
    for (i = 0; i < 8; i++) {
        if (g_unk03706440.area != 0) {
            sprintf(name, "Table%d_%d", g_unk03706440.area, i);
        } else {
            sprintf(name, "Table_%d", i);
        }
        g_unk03706440.tables[i] = AIPathFindLocator(WORLD->ai_sys, name);
        if (g_unk03706440.tables[i] == NULL) {
            break;
        }
        g_unk03706440.table_count++;
    }
}

void Map_Reset(WORLDINFO *world) {
    OBSTACLE *obstacle;
    int i;
    int j;
    Customise_Reset();
    g_unk03706440.area = -1;
    obstacle = Obstacle_Find(world, "jukebox1");
    if (obstacle != NULL) {
        ObstacleChain_SetPhase(world, obstacle->chain, 0, 0);
    }
    for (i = 0; i < 32; i++) {
        j = i + 52;
        if (LevHSpecialExists & ((u64)1 << (j - 32))) {
            NuSpecialSetVisibility(&LevHSpecial[j - 32], 1);
        }
        if (LevHSpecialExists & ((u64)1 << j)) {
            NuSpecialSetVisibility(&LevHSpecial[j], 0);
        }
    }
    for (i = 0; i < 4; i++) {
        if ((Game.header_02 & (1 << i)) && LevGizObst[i] != NULL) {
            Obstacle_SetToEnd(LevGizObst[i]);
            LevGizObst[i]->unknown_8b_4 = 1;
        }
    }
    if (LevBuildIt[4] != NULL && (Game.unknown_38b & 0x10)) {
        BuildIt_SetToEnd(LevBuildIt[4]);
    }
    for (i = 0; i < 5; i++) {
        if (LevBuildIt[i] != NULL) {
            if (Game.unknown_38b & (1 << i)) {
                ObstacleChain_SetPhase(world, g_unk0064c9a8[i], 1, 0);
                for (j = 0; j < world->obstacle_count; j++) {
                    obstacle = world->obstacles[j];
                    if (obstacle->trigger_chains[0].chain == g_unk0064c9a8[i] && obstacle->trigger_chains[0].phase == 1) {
                        Obstacle_SetToEnd(obstacle);
                        break;
                    }
                }
            } else {
                ObstacleChain_SetPhase(world, g_unk0064c9a8[i], 0, 0);
            }
        }
    }
    map_jabbaawake = 0.0f;
    g_unk0066a894 = 0.0f;
    g_unk0066a898 = 0.0f;
    g_unk0066a8a0 = 0.0f;
}

void Map_ClearStats(void) {
    statstime = 0.0f;
    cointotaltime = 0.0f;
    goldbricktime = 0.0f;
}

void Map_Draw(WORLDINFO *world) {
    char text[128];
    NUMTX matrix;
    NUVEC position;
    u16 yaw;
    float height;
    int alpha;
    Customise_Draw3D();
    DrawShop3D();
    Map_DrawMiniKits(world);
    if (QFont3DZ == NULL) {
        return;
    }
    yaw = (int)((NU_SIN_LUT((int)((NuFmod(GameTimer.time_elapsed, 5.0f) * 0.2f) * 65536.0f)) * 2730.0f) - 8192.0f);
    height = NU_SIN_LUT((int)((NuFmod(GameTimer.time_elapsed, 3.21f) * (1.0f / 3.21f)) * 65536.0f)) * g_unk0064c9b0;
    alpha = (int)((g_unk0066a894 * 15.0f) + 56.0f);
    sprintf(text, "%.1f%%", (float)(Game.completion_points * 100) / COMPLETIONPOINTS);
    VuMtxSetRotationY(&matrix, yaw);
    NuMtxTranslate(&matrix, &g_unk0064c91c);
    matrix._31 += height;
    NuQFntPushPrintMode(4);
    NuQFntSet((VUFNT *)QFont3DZ);
    NuQFntSetMtx(QFont3DZ, &matrix);
    NuQFntSetCoordinateSystem(4);
    NuQFntSetColour(QFont3DZ, (((((alpha << 8) | (g_unk0064c9c4 & 0xff)) << 8) | (g_unk0064c9c0 & 0xff)) << 8) | (g_unk0066a8c4 & 0xff));
    NuQFntSetScale(QFont3DZ, 0.00375f, 0.005f);
    NuQFntMove((VUFNT *)QFont3DZ, NuQFntPrintLenU((VUFNT *)QFont3DZ, text) * -0.5f, 0.0f, 0.0f);
    NuQFntPrintU((VUFNT *)QFont3DZ, text);
    NuQFntPopPrintMode();
    Text_MakeTime(Game.game_time, 1, 1, 1, text);
    VuMtxSetRotationY(&matrix, yaw);
    NuMtxTranslate(&matrix, &g_unk0064c91c);
    matrix._31 += height + 0.16f;
    NuQFntPushPrintMode(4);
    NuQFntSet((VUFNT *)QFont3DZ);
    NuQFntSetMtx(QFont3DZ, &matrix);
    NuQFntSetCoordinateSystem(4);
    NuQFntSetColour(QFont3DZ, (((((alpha << 8) | (g_unk0064c9c4 & 0xff)) << 8) | (g_unk0064c9c0 & 0xff)) << 8) | (g_unk0066a8c4 & 0xff));
    NuQFntSetScale(QFont3DZ, 0.00375f * 0.75f, 0.005f * 0.75f);
    NuQFntMove((VUFNT *)QFont3DZ, NuQFntPrintLenU((VUFNT *)QFont3DZ, text) * -0.5f, 0.0f, 0.0f);
    NuQFntPrintU((VUFNT *)QFont3DZ, text);
    NuQFntPopPrintMode();
    if (NuSpecialExistsFn(&LevHSpecial[15])) {
        position = *NuSpecialGetDrawPos(&LevHSpecial[15]);
        VuMtxSetRotationY(&matrix, yaw);
        NuMtxTranslate(&matrix, &position);
        NuSpecialDrawAtAlpha(&LevHSpecial[15], &matrix, (g_unk0066a894 * 0.2f) + 0.8f);
    }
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

/* The best times and the score of an episode's bonus levels. */
static void Map_DrawBonusStats(float alpha, int area, int episode, int mode) {
    char text[64];
    char score[64];
    float opacity;
    int title_opacity;
    int title;
    float x;
    float time;
    int count;
    if (episode == -1) {
        if (area == -1) {
            return;
        }
        episode = AData[area].episode_index;
        if (episode == -1) {
            return;
        }
    }
    title = episode == 0 ? 511 : episode == 1 ? 531 : 551;
    opacity = alpha * 128.0f;
    title_opacity = (int)opacity;
    SmartTextEx((unsigned char *)TTab[title], 0.0f, g_unk0064c9d4, 1.0f, HubEpisodeSubtitleSize, HubEpisodeSubtitleSize,
                HubEpisodeSubtitleSize, 0, HubEpisodeRed, HubEpisodeGreen, HubEpisodeBlue, 1.7f, 1, NULL, 0, title_opacity);
    time = 0.0f;
    x = 0.0f;
    switch (mode) {
        case 0:
            time = Game.episode_save[episode].superstory_time_limit;
            x = -0.4f;
            SmartTextEx((unsigned char *)TTab[63], 0.4f, MAPEPISODETITLEY + 0.125f, 1.0f, HubEpisodeTitleSize, HubEpisodeTitleSize,
                        HubEpisodeTitleSize, 0, 191, 0, 127, 0.7f, 1, NULL, 0, title_opacity);
            Text_MakeScore(Game.episode_save[episode].superstory_score_target, score);
            Text3DEx((unsigned char *)score, 0.4f, MAPEPISODETITLEY, 1.0f, HubEpisodeSubtitleSize, HubEpisodeSubtitleSize,
                     HubEpisodeSubtitleSize, 0, 255, 255, 255, (int)opacity);
            break;
        case 1:
            area = EDataList[episode].unknown_13;
            if (area == -1) {
                return;
            }
            time = Game.area_save[area].challenge_time;
            x = 0.0f;
            break;
        case 2:
            area = EDataList[episode].unknown_14;
            if (area == -1) {
                return;
            }
            time = Game.area_save[area].challenge_time;
            x = 0.0f;
            break;
    }
    if (time != 0.0f) {
        SmartTextEx((unsigned char *)TTab[62], x, MAPEPISODETITLEY + 0.125f, 1.0f, HubEpisodeTitleSize, HubEpisodeTitleSize,
                    HubEpisodeTitleSize, 0, 191, 0, 127, 0.7f, 1, NULL, 0, title_opacity);
        Text_MakeTime(time, 1, 1, 1, text);
        Text3DEx((unsigned char *)text, x, MAPEPISODETITLEY, 1.0f, HubEpisodeSubtitleSize, HubEpisodeSubtitleSize, HubEpisodeSubtitleSize,
                 0, 255, 255, 255, (int)opacity);
    }
    if (mode == -1) {
        count = 0;
        area = EDataList[episode].unknown_13;
        if (area != -1 && Game.area_save[area].challenge_time < AData[area].challenge_trial_time) {
            count++;
        }
        area = EDataList[episode].unknown_14;
        if (area != -1 && Game.area_save[area].challenge_time < AData[area].challenge_trial_time) {
            count++;
        }
        if (Game.episode_save[episode].superstory_complete) {
            count++;
        }
        Map_DrawImportantBrick(499, 0.0f, MAPEPISODETITLEY, alpha, count, 3);
    }
}

void Map_DrawSelectMode(void) {
    float alpha;
    float icon_alpha;
    if ((g_unk037063d8 == 2 || g_unk037063d8 == 1 || g_unk037063d8 == 3) && Fade > -0.1f) {
        return;
    }
    alpha = 1.0f;
    if (g_unk037063d8 == 2 || g_unk037063d8 == 1 || g_unk037063d8 == 3) {
        if (!(g_unk03706414 < 0.5f)) {
            return;
        }
        alpha = 1.0f - NU_SIN_LUT_F(g_unk03706414 / g_unk037063cc * 16384.0f);
        if (!(alpha > 0.0f)) {
            return;
        }
    }
    if (g_unk037063d0 == 27) {
        Map_DrawMainBonusStats(alpha);
    } else if (AData[g_unk037063d0].flags & 4) {
        Map_DrawBonusStats(alpha, -1, g_unk0066a644, -1);
    } else {
        Map_DrawAreaStats(alpha, g_unk037063d0, g_unk037063ec);
    }
    icon_alpha = (MapPacket.active_player[0] ? 1.0f : DROPINALPHA) * alpha;
    DrawPlayerIcon(MapPacket.player_model[0], -ICONX, STATSPOSY, 0.0f, ICONSIZE, 455, icon_alpha, icon_alpha, 1);
    icon_alpha = (MapPacket.active_player[1] ? 1.0f : DROPINALPHA) * alpha;
    DrawPlayerIcon(MapPacket.player_model[1], ICONX, STATSPOSY, 0.0f, ICONSIZE, 453, icon_alpha, icon_alpha, 1);
    if (MainRenderTime <= 0.0f) {
        Map_DrawSelectModeMenu(1, alpha);
    } else if (MainRenderTime < 1.0f) {
        Map_DrawSelectModeMenu(0, (1.0f - NU_COS_LUT_F((1.0f - MainRenderTime) * 16384.0f)) * alpha);
    }
    if (!(MainRenderTime > 0.0f) && g_unk037063d8 == 0 && alpha == 1.0f) {
        DrawPlayerIconPrompts(MapPacket.active_player[0], 726, 1.0f, -1, 727, -1, MapPacket.active_player[1], 726, 1.0f, -1, 727, -1);
    }
}

void Map_DrawBonusMode(void) {
    float alpha;
    float icon_alpha;
    if ((g_unk0066a884 == 1 || g_unk0066a884 == 2 || g_unk0066a884 == 3 || g_unk0066a884 == 4) && Fade > -0.1f) {
        return;
    }
    alpha = 1.0f;
    if (g_unk0066a884 == 1 || g_unk0066a884 == 2 || g_unk0066a884 == 3 || g_unk0066a884 == 4) {
        if (!(bonusmodetime < 0.5f)) {
            return;
        }
        alpha = 1.0f - NU_SIN_LUT_F(bonusmodetime / bonusmodeduration * 16384.0f);
        if (!(alpha > 0.0f)) {
            return;
        }
    }
    if (g_unk0066a644 != -1) {
        Map_DrawBonusStats(alpha, -1, g_unk0066a644, g_unk0370642c);
    } else {
        Map_DrawMainBonusStats(alpha);
    }
    icon_alpha = (MapPacket.active_player[0] ? 1.0f : DROPINALPHA) * alpha;
    DrawPlayerIcon(MapPacket.player_model[0], -ICONX, STATSPOSY, 0.0f, ICONSIZE, 455, icon_alpha, icon_alpha, 1);
    icon_alpha = (MapPacket.active_player[1] ? 1.0f : DROPINALPHA) * alpha;
    DrawPlayerIcon(MapPacket.player_model[1], ICONX, STATSPOSY, 0.0f, ICONSIZE, 453, icon_alpha, icon_alpha, 1);
    if (MainRenderTime <= 0.0f) {
        Map_DrawBonusModeMenu(1, alpha);
    } else if (MainRenderTime < 1.0f) {
        Map_DrawBonusModeMenu(0, (1.0f - NU_COS_LUT_F((1.0f - MainRenderTime) * 16384.0f)) * alpha);
    }
    if (!(MainRenderTime > 0.0f) && g_unk0066a884 == 0 && alpha == 1.0f) {
        DrawPlayerIconPrompts(MapPacket.active_player[0], 726, 1.0f, -1, 727, -1, MapPacket.active_player[1], 726, 1.0f, -1, 727, -1);
    }
}

void Map_InitFreePlaySelect(int area, int first_model, int second_model) {
    int index;
    COLLECT *collect = FreePlayCollection(area);
    SetCollectionGrid(collect);
    if (collect == &g_unk00641ba4) {
        if (first_model == -1) {
            first_model = g_unk00641ba4.items[0].id;
        }
        if (second_model == -1) {
            second_model = g_unk00641ba4.items[1].id;
        }
    } else if (collect == &g_unk00641bb0) {
        if (first_model == -1) {
            first_model = g_unk00641bb0.items[0].id;
        }
        if (second_model == -1) {
            second_model = g_unk00641bb0.items[1].id;
        }
    } else {
        first_model = second_model = -1;
    }
    Map_MakeFreePlayList(first_model, second_model);
    if (first_model != -1 && second_model != -1) {
        MapPacket.player_model[0] = first_model;
        MapPacket.player_model[1] = second_model;
    } else {
        MapPacket.player_model[0] = Player[0] != NULL ? Player[0]->id : -1;
        MapPacket.player_model[1] = Player[1] != NULL ? Player[1]->id : -1;
    }
    freeplaymode = FREEPLAY_MENU_OPENING;
    freeplaytime = 0.0f;
    freeplayduration = 1.0f;
    freeplay_selected[0] = 0;
    freeplay_selected[1] = 0;
    g_unk03706280[0] = 0.0f;
    g_unk03706278[0] = 0.0f;
    g_unk037062a8[0] = 0.0f;
    g_unk03706268[0] = 0.0f;
    g_unk03706280[1] = 0.0f;
    g_unk03706278[1] = 0.0f;
    g_unk037062a8[1] = 0.0f;
    g_unk03706268[1] = 0.0f;
    for (index = 0; index < 4; index++) {
        HubIconWibbleAngle[index] = qrand();
        HubIconWibbleTime[index] = 0.0f;
    }
    hub_freeplay_area = area;
}

void Map_DrawFreePlaySelect(void) {
    COLLECT *collect = FreePlayCollection(hub_freeplay_area);
    int select[2];
    int back[2];
    float alpha;
    float opacity;
    float progress;
    float name_alpha;
    float cursor_alpha;
    float size;
    float t;
    float dx;
    float dy;
    float x;
    float y;
    float draw_x;
    float draw_size;
    float draw_alpha;
    float source_x;
    float source_y;
    float source_size;
    float target_x;
    float target_y;
    float target_size;
    int player;
    int other;
    int index;
    int count;
    int id;
    int frame;
    if (Fade > -0.1f) {
        return;
    }
    if (freeplaymode == FREEPLAY_MENU_OPENING) {
        alpha = freeplaytime / (freeplayduration * 0.5f);
        if (alpha > 1.0f) {
            alpha = 1.0f;
        }
        alpha = 1.0f - alpha;
        if (alpha > 0.0f) {
            if (g_unk037063d0 == 27) {
                Map_DrawMainBonusStats(alpha);
                Map_DrawBonusModeMenu(0, alpha);
            } else if (AData[g_unk037063d0].flags & 4) {
                Map_DrawBonusStats(alpha, -1, g_unk0066a644, g_unk0370642c);
                Map_DrawBonusModeMenu(0, alpha);
            } else {
                Map_DrawAreaStats(alpha, g_unk037063d0, -1);
                Map_DrawSelectModeMenu(0, alpha);
            }
        }
    }
    if (freeplaymode != FREEPLAY_MENU_CONFIRMED && freeplaymode != FREEPLAY_MENU_STARTING) {
        if (freeplaymode == FREEPLAY_MENU_CANCELLED) {
            if (freeplaytime >= freeplayduration - 0.1f) {
                alpha = 0.0f;
            } else {
                alpha = 1.0f - freeplaytime / (freeplayduration - 0.1f);
            }
        } else {
            alpha = 1.0f;
        }
        id = FreePlayCharacters[0].model_id;
        opacity = (MapPacket.active_player[0] ? 1.0f : DROPINALPHA) * alpha;
        if (freeplay_time[0] > 0.0f) {
            progress = freeplay_time[0] / HubFreePlaySelectionWait;
            if (!freeplay_selected[0]) {
                progress = 1.0f - progress;
            }
            opacity *= progress;
        } else if (freeplay_selected[0]) {
            id = MapPacket.player_model[0];
        }
        if (opacity > 0.0f) {
            DrawPlayerIcon(id, -ICONX, STATSPOSY, 0.0f, ICONSIZE, 455, opacity, opacity, 1);
        }
        id = FreePlayCharacters[1].model_id;
        opacity = (MapPacket.active_player[1] ? 1.0f : DROPINALPHA) * alpha;
        if (freeplay_time[1] > 0.0f) {
            progress = freeplay_time[1] / HubFreePlaySelectionWait;
            if (!freeplay_selected[1]) {
                progress = 1.0f - progress;
            }
            opacity *= progress;
        } else if (freeplay_selected[1]) {
            id = MapPacket.player_model[1];
        }
        if (opacity > 0.0f) {
            DrawPlayerIcon(id, ICONX, STATSPOSY, 0.0f, ICONSIZE, 453, opacity, opacity, 1);
        }
        if (freeplaymode == FREEPLAY_MENU_CHOOSING) {
            for (player = 0; player < 2; player++) {
                other = (player - 1) & 1;
                if (MapPacket.active_player[player]) {
                    id = MapPacket.player_model[player];
                    if (!Collected(id)) {
                        id = -1;
                    }
                    opacity = MapPacket.active_player[player] ? 1.0f : DROPINALPHA;
                    if (freeplay_time[player] <= 0.0f) {
                        opacity *= BigIconAlpha[player];
                    }
                    if (player == 0) {
                        x = -0.4f;
                        target_x = -ICONX;
                        frame = 455;
                    } else {
                        x = 0.4f;
                        target_x = ICONX;
                        frame = 453;
                    }
                    if (!MapPacket.active_player[other]) {
                        x = 0.0f;
                    }
                    target_y = STATSPOSY;
                    target_size = ICONSIZE;
                    if (freeplay_time[player] > 0.0f) {
                        progress = freeplay_time[player] / HubFreePlaySelectionWait;
                        if (!freeplay_selected[player]) {
                            progress = 1.0f - progress;
                        }
                        t = 1.0f - (NU_COS_LUT_F((1.0f - progress) * 32768.0f) + 1.0f) * 0.5f;
                        name_alpha = progress;
                    } else {
                        t = 0.0f;
                        if (freeplay_selected[player]) {
                            opacity = 0.0f;
                            name_alpha = 0.0f;
                        } else {
                            name_alpha = 1.0f;
                        }
                    }
                    if (opacity > 0.0f) {
                        DrawPlayerIcon(id, (target_x - x) * t + x, (target_y - HubFreePlayBigY) * t + HubFreePlayBigY, 0.0f,
                                       (target_size - HubFreePlayBigSize) * t + HubFreePlayBigSize, frame, opacity, opacity, 1);
                    }
                    if (id != -1 && name_alpha > 0.0f) {
                        SmartTextEx((unsigned char *)GetCharacterName(id, NULL), x, HubFreePlayNameY, 1.0f, 0.45f, 0.45f, 0.45f, 1, 255,
                                    191, 0, 0.75f, 2, NULL, 0, (int)(name_alpha * opacity * 128.0f));
                    }
                }
            }
        }
    }
    if (freeplaymode == FREEPLAY_MENU_OPENING) {
        freeplay_list[0].model_id = MapPacket.player_model[0];
        freeplay_list[1].model_id = MapPacket.player_model[1];
        freeplay_list[2].model_id = -1;
        float height = NuFabs(g_unk00641bbc);
        y = -((1.0f - height) + 1.0f);
        DrawCollection(collect, 0.0f, (g_unk00641bbc - y) * NU_SIN_LUT_F(freeplaytime / freeplayduration * 16384.0f) + y, g_unk00641bd4,
                       freeplay_list, 1.0f, 1);
        Map_DrawIconCursors(collect, 1, 1.0f, 1.0f);
    } else if (freeplaymode == FREEPLAY_MENU_CHOOSING) {
        freeplay_list[0].model_id = MapPacket.player_model[0];
        freeplay_list[1].model_id = MapPacket.player_model[1];
        freeplay_list[2].model_id = -1;
        DrawCollection(collect, 0.0f, g_unk00641bbc, g_unk00641bd4, freeplay_list, 1.0f, 1);
        Map_DrawIconCursors(collect, 1, 1.0f, 1.0f);
        for (player = 0; player < 2; player++) {
            other = (player - 1) & 1;
            select[player] = -1;
            back[player] = -1;
            switch (freeplay_selected[player]) {
                case 0:
                    if (freeplay_time[player] <= 0.0f) {
                        select[player] = 726;
                        back[player] = 709;
                    }
                    break;
                case 1:
                    if (freeplay_time[player] <= 0.0f) {
                        select[player] = 717;
                        back[player] = 721;
                    }
                    break;
                case 2:
                    if (MapPacket.active_player[other] && freeplay_selected[other] < freeplay_selected[player]) {
                        back[player] = 728;
                    }
                    break;
            }
        }
        DrawPlayerIconPrompts(MapPacket.active_player[0], select[0], 1.0f, -1, back[0], -1, MapPacket.active_player[1], select[1], 1.0f, -1,
                              back[1], -1);
    } else if (freeplaymode == FREEPLAY_MENU_CONFIRMED || freeplaymode == FREEPLAY_MENU_STARTING) {
        freeplay_list[0].model_id = MapPacket.player_model[0];
        freeplay_list[1].model_id = MapPacket.player_model[1];
        count = 2;
        for (index = 0; index < fpcount; index++) {
            freeplay_list[count++] = fplist[index];
        }
        freeplay_list[count++].model_id = -1;
        progress = freeplaytime / freeplayduration;
        if (freeplaymode == FREEPLAY_MENU_CONFIRMED) {
            if (freeplaytime < 0.8f) {
                opacity = 1.0f - freeplaytime / 0.8f;
            } else {
                opacity = 0.0f;
            }
            DrawCollection(collect, 0.0f, g_unk00641bbc, g_unk00641bd4, freeplay_list, opacity, 1);
        }
        size = HubFreePlayFinalSize;
        count--;
        if (count > 8) {
            size = HubFreePlayFinalSize - (count - 8) * 0.02f;
        }
        if (size < 0.1f) {
            size = 0.1f;
        }
        t = size / ICONSIZE;
        dx = g_unk00641bc8 * t;
        dy = g_unk00641bcc * t * 0.4375f;
        x = -((count - 1) * dx * 0.25f);
        for (index = 0; index < count; index++, x += dx * 0.5f) {
            id = freeplay_list[index].model_id;
            y = index & 1 ? dy : -dy;
            if (freeplaymode == FREEPLAY_MENU_CONFIRMED) {
                if (index == 0) {
                    source_x = -ICONX;
                    source_y = STATSPOSY;
                    source_size = ICONSIZE;
                    opacity = MapPacket.active_player[0] ? 1.0f : 0.25f;
                    frame = 455;
                } else if (index == 1) {
                    source_x = ICONX;
                    source_y = STATSPOSY;
                    source_size = ICONSIZE;
                    opacity = MapPacket.active_player[1] ? 1.0f : 0.25f;
                    frame = 453;
                } else {
                    other = CollectIndex(collect, id);
                    if (other == -1) {
                        continue;
                    }
                    source_x = g_unk03724000[other].x;
                    source_y = g_unk03724000[other].y;
                    source_size = g_unk00641bd4 * ICONSIZE;
                    opacity = 1.0f;
                    frame = 457;
                }
                t = 1.0f - (NU_COS_LUT_F(progress * 32768.0f) + 1.0f) * 0.5f;
                draw_x = (x - source_x) * t + source_x;
                y = (y - source_y) * t + source_y;
                draw_size = (size - source_size) * t + source_size;
                draw_alpha = (1.0f - opacity) * t + opacity;
            } else {
                frame = index == 0 ? 455 : index == 1 ? 453 : 457;
                draw_x = (1.0f - NU_COS_LUT_F(progress * 16384.0f)) * 2.0f + x;
                draw_size = size;
                draw_alpha = 1.0f;
            }
            DrawPlayerIcon(id, draw_x, y, 0.0f, draw_size, frame, draw_alpha, draw_alpha, 1);
        }
    } else if (freeplaymode == FREEPLAY_MENU_CANCELLED) {
        freeplay_list[0].model_id = MapPacket.player_model[0];
        freeplay_list[1].model_id = MapPacket.player_model[1];
        count = 2;
        for (index = 0; index < fpcount; index++) {
            freeplay_list[count++] = fplist[index];
        }
        freeplay_list[count].model_id = -1;
        if (freeplaytime >= freeplayduration - 0.1f) {
            alpha = cursor_alpha = 0.0f;
        } else {
            alpha = cursor_alpha = 1.0f - freeplaytime / (freeplayduration - 0.1f);
        }
        DrawCollection(collect, 0.0f, g_unk00641bbc, g_unk00641bd4, freeplay_list, alpha, 1);
        Map_DrawIconCursors(collect, 1, 1.0f, cursor_alpha);
    }
}

void FUN_00481850(void) {
    AILOCATOR *locator;
    if (g_unk00641bec != -1) {
        SetLevelSfxBits(WORLD);
        g_unk00641bec = -1;
    }
    if (g_unk03706440.area == -1) {
        FUN_0047fb40();
    }
    if (g_unk03706440.area == 0) {
        if (g_unk03706440.barman == NULL && apicharsys->playermodelids[16] != -1) {
            locator = AIPathFindLocator(WORLD->ai_sys, "Barman_Origin");
            if (locator != NULL) {
                g_unk03706440.barman =
                    AddDynamicCreature(16, &locator->pos, locator->roty, "barman", &locator->pathinfo, NULL, 1, NULL, NULL, 0, 0);
            }
        }
        if (g_unk03706440.serving_message == NULL || g_unk03706440.serving_message->val == 0.0f) {
            g_unk03706440.customer = NULL;
        }
    }
}

void Map_Init(WORLDINFO *world) {
    char name[64];
    int i;
    AREA_DATA *area = AData;
    for (i = 0; i < AREA_COUNT; i++, area++) {
        if (area->door_name != NULL) {
            area->door = Obstacle_Find(world, area->door_name);
            area->minikit_door = Obstacle_Find(world, area->minikit_door_name);
        }
        if (area->light_name != NULL) {
            memset(&area->open_light, 0, sizeof(NUHSPECIAL));
            NuStrCpy(name, area->light_name);
            NuStrCat(name, "_off");
            NuSpecialFind(world->current_gscn, &area->open_light, name, 1);
            memset(&area->closed_light, 0, sizeof(NUHSPECIAL));
            NuStrCpy(name, area->light_name);
            NuStrCat(name, "_on");
            NuSpecialFind(world->current_gscn, &area->closed_light, name, 1);
        }
        area->viewer_spline = NuSplineFind(world->current_gscn, area->viewer_spline_name);
    }
    LevGizObst[0] = Obstacle_Find(WORLD, "gate_e4");
    LevGizObst[1] = Obstacle_Find(WORLD, "gate_e5");
    LevGizObst[2] = Obstacle_Find(WORLD, "gate_e6");
    LevGizObst[3] = Obstacle_Find(WORLD, "bounty");
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "lock_4_off", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "lock_4_on", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "lock_5_off", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "lock_5_on", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[4], "lock_6_off", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[5], "lock_6_on", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[6], "lock_b_off", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[7], "lock_b_on", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[8], "lock_4_7_off", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[9], "lock_4_7_on", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[10], "lock_5_7_off", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[11], "lock_5_7_on", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[12], "lock_6_7_off", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[13], "lock_6_7_on", 1);
    if (NuSpecialFind(world->current_gscn, &LevHSpecial[15], "holo", 1)) {
        NuSpecialSetVisibility(&LevHSpecial[15], 0);
    }
    NuSpecialFindMulti(world->current_gscn, &LevHSpecial[20], "ps2_only_", 32, 0);
    NuSpecialFindMulti(world->current_gscn, &LevHSpecial[52], "psp_only_", 32, 0);
    LevBuildIt[0] = BuildIt_Find(world, "e4bonus");
    LevBuildIt[1] = BuildIt_Find(world, "e5bonus");
    LevBuildIt[2] = BuildIt_Find(world, "e6bonus");
    LevBuildIt[3] = BuildIt_Find(world, "bonus");
    LevBuildIt[4] = BuildIt_Find(world, "pop");
    if (LevBuildIt[0] == NULL || LevBuildIt[1] == NULL || LevBuildIt[2] == NULL || LevBuildIt[3] == NULL || LevBuildIt[4] == NULL) {
        memset(LevBuildIt, 0, 5 * sizeof(LevBuildIt[0]));
    }
    g_unk037063d4 = -1;
    g_unk03706418 = 0.0f;
    g_unk03706408 = -1;
    g_unk03706430 = 0.0f;
    g_unk037063f0 = -1;
    g_unk037063dc = 0.0f;
    g_unk037063e8 = -1;
    g_unk037063fc = 0.0f;
    InitShop(world);
    Map_LockUnlockDoors();
    Map_InitMiniKits();
    LevTime[0] = LevTime[1] = 3.0f;
    g_unk0066a894 = 0.0f;
    g_unk0066a898 = 0.0f;
    Customise_Init();
    FUN_0047f770();
    hub_startoutsidebonusdoor_area = -1;
    CutScenePlayer = NULL;
}

void Map_Update(WORLDINFO *world) {
    GAMEOBJECT *object;
    GAMEOBJECT *keeper;
    NUGSPLINE *spline;
    NUVEC *points;
    NUVEC normal;
    AREA_DATA *adata;
    NUHSPECIAL *hs;
    int menu;
    int inside;
    int found;
    int area;
    int open;
    int closed;
    int i;
    int j;
    float target;
    float length;
    float distance;
    float side;
    float scale;
    float dx;
    float dz;
    menu = GetMenuID();
    if (MenuInMemoryCard()) {
        statstime = 0.0f;
        cointotaltime = 0.0f;
        goldbricktime = 0.0f;
        g_unk0066a8a0 = 1.0f;
    } else if (menu == 10 || menu == 11 || menu == 12) {
        g_unk0066a8a0 = 1.0f;
    }
    HubTrueJediTypeAlpha = (int)(NU_SIN_LUT((int)((NuFmod(g_unk036f60c8, 0.5f) * 2.0f) * 65536.0f)) * 16.0f + 80.0f);
    if (menu == 9) {
        map_jabbaawake = 1.0f;
    } else if (map_jabbaawake > 0.0f) {
        map_jabbaawake -= FRAMETIME * 0.333f;
        if (map_jabbaawake < 0.0f) {
            map_jabbaawake = 0.0f;
        }
    }
    g_unk0066a894 = SeekLinearF(g_unk0066a894, g_unk0066a898, FRAMETIME * 20.0f);
    if (g_unk0066a894 == g_unk0066a898) {
        g_unk0066a898 = (qrand() * (1.0f / 65535.0f)) * 2.0f - 1.0f;
    }
    if (g_unk0066a8a0 > 0.0f) {
        g_unk0066a8a0 -= FRAMETIME;
    }
    UpdateCharacterLoad();
    inside = 0;
    if (SHOPACTIVE) {
        DrawCoinTotalTime = 1.0f;
    } else if (GetMenuID() != 10) {
        keeper = FindGameObject(16, 0, 0, 1, 0);
        for (i = 0; i < 2; i++) {
            if (Player[i] != NULL && Player[i]->player_controlled) {
                if (keeper != NULL && NuVecDistSqr(&Player[i]->collision_position, &keeper->collision_position, NULL) < g_unk0064c984) {
                    DrawCoinTotalTime = 1.0f;
                }
                if (Player[i]->ground_flags && Player[i]->player.character_context == -1 && Player[i]->floor_surface == 14) {
                    inside = 1;
                    if (g_unk03706440.serve_player != NULL) {
                        g_unk03706440.serve_player->pos.x = Player[i]->collision_position.x;
                    }
                }
            }
        }
    }
    if (LevLock[0]) {
        if (!inside) {
            LevLock[0] = 0;
        }
    } else if (LevTime[0] > 0.0f) {
        if (!MenuInMemoryCard()) {
            LevTime[0] -= FRAMETIME;
        }
    } else if (GetMenuID() == -1 && inside) {
        TempGame = Game;
        SHOPACTIVE = 1;
        MakeMapPacket();
        CancelHint();
        NewMenu(11, -1, -1);
        ShopNameAlpha = shop_quit = shop_save_done = 0;
        ShopLockedScale = 1.0f;
    }
    inside = 0;
    for (i = 0; i < 2; i++) {
        object = Player[i];
        if (object != NULL && object->player_controlled && object->ground_flags && object->player.character_context == -1 &&
            object->floor_surface == 15) {
            inside = 1;
        }
    }
    if (LevLock[1]) {
        if (!inside) {
            LevLock[1] = 0;
        }
    } else if (LevTime[1] > 0.0f) {
        if (!MenuInMemoryCard()) {
            LevTime[1] -= FRAMETIME;
        }
    } else if (GetMenuID() == -1 && inside) {
        OldCustomiseGame = Game;
        MakeMapPacket();
        NewMenu(10, -1, -1);
        CancelHint();
        customise_save_done = 0;
        customise_quit = 0;
        customise_changed = 0;
    }
    Customise_Update();
    inside = 0;
    for (i = 0; i < 2; i++) {
        object = Player[i];
        if (object != NULL && object->player_controlled && object->ground_flags && object->player.character_context == -1 &&
            object->floor_surface == 20) {
            inside = 1;
        }
    }
    if (LevLock[3]) {
        if (!inside) {
            LevLock[3] = 0;
        }
    } else if (LevTime[3] > 0.0f) {
        if (!MenuInMemoryCard()) {
            LevTime[3] -= FRAMETIME;
        }
    } else if (GetMenuID() == -1 && inside) {
        MakeMapPacket();
        NewMenu(9, -1, -1);
        CancelHint();
    }
    if (Fade != -0.1f) {
        g_unk037063d4 = -1;
        g_unk03706418 = 0.0f;
    } else {
        found = -1;
        if (g_unk03706408 == -1 || !(g_unk03706430 > 0.0f)) {
            for (i = 0; found == -1 && i < 5; i++) {
                if (i == 4) {
                    for (j = 0; found == -1 && j < 8; j++) {
                        object = Player[j];
                        if (object != NULL && object->player_controlled &&
                            NuVecXZDistSqr(&object->position, &g_unk0064c91c, NULL) < 0.75f * 0.75f) {
                            found = 4;
                        }
                    }
                } else {
                    if ((i != 3 && CountOpenEpisodeAreas(i, -1) > 0 && (area = EDataList[i].areas[12]) != -1 &&
                         ((NUGSPLINE **)&world->player_starts)[area] != NULL) ||
                        (i == 3 && GotAllBountyHunters() && ((NUGSPLINE **)&world->player_starts)[(area = 11)] != NULL)) {
                        spline = ((NUGSPLINE **)&world->player_starts)[area];
                        points = (NUVEC *)spline->pts;
                        normal.x = points[1].z - points[0].z;
                        normal.z = -(points[1].x - points[0].x);
                        normal.x *= 0.5f;
                        normal.z *= 0.5f;
                        length = normal.x * normal.x + normal.z * normal.z;
                        scale = 1.0f / NuFsqrt(length);
                        normal.x *= scale;
                        normal.z *= scale;
                        for (j = 0; j < 8; j++) {
                            object = Player[j];
                            if (object != NULL && object->player_controlled) {
                                NUVEC delta;
                                delta.x = object->position.x - points[0].x;
                                delta.z = object->position.z - points[0].z;
                                distance = delta.x * normal.x + delta.z * normal.z;
                                side = NuFabs(distance);
                                if (side < 0.75f) {
                                    dx = object->position.x - (points[1].x + points[0].x) * 0.5f;
                                    dz = object->position.z - (points[0].z + points[1].z) * 0.5f;
                                    if (dx * dx + dz * dz <= length) {
                                        found = i;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
                if (found != -1) {
                    found = i;
                    break;
                }
            }
        }
        if (g_unk03706418 == 0.0f) {
            g_unk037063d4 = found;
        }
        target = g_unk037063d4 != -1 && g_unk037063d4 == found ? 1.0f : 0.0f;
        g_unk03706418 = SeekLinearF(g_unk03706418, target, FRAMETIME * 2.0f);
    }
    for (i = 0, adata = AData; i < AREA_COUNT; i++, adata++) {
        if (adata->door != NULL && adata->door->anim_state != 0 && adata->door->anim_state != 3) {
            break;
        }
    }
    if (i >= AREA_COUNT) {
        for (i = 0, adata = AData; i < AREA_COUNT; i++, adata++) {
            if (adata->door != NULL) {
                if (i == 27) {
                    if (Game.unknown_38b & 8) {
                        adata->door->locked = 0;
                    }
                } else if (adata->flags & 4) {
                    j = adata->episode_index;
                    if (j != -1 && EpisodeComplete(j, NULL) && (Game.unknown_38b & (1 << j))) {
                        adata->door->locked = 0;
                    }
                } else if (Game.area_save[i].unlocked) {
                    adata->door->locked = 0;
                }
            }
        }
    } else {
        for (j = 0, adata = AData; j < AREA_COUNT; j++, adata++) {
            if (j != i && adata->door != NULL) {
                Obstacle_PlayBackwards(NULL, adata->door);
                adata->door->locked = 1;
            }
        }
    }
    if (Fade == -0.1f && GetMenuID() == -1) {
        found = -1;
        for (i = 0; found == -1 && i < AREA_COUNT; i++) {
            if (AData[i].door != NULL && AData[i].door->anim_state != 0) {
                found = i;
                break;
            }
        }
        if (g_unk03706430 == 0.0f) {
            g_unk03706408 = found;
            g_unk037063d0 = found;
        }
        target = g_unk03706408 != -1 && g_unk03706408 == found ? 1.0f : 0.0f;
        g_unk03706430 = SeekLinearF(g_unk03706430, target, FRAMETIME * 2.0f);
    } else {
        g_unk037063d4 = -1;
        g_unk03706418 = 0.0f;
        g_unk03706408 = -1;
        g_unk03706430 = 0.0f;
        g_unk037063f0 = -1;
        g_unk037063dc = 0.0f;
        g_unk037063e8 = -1;
        g_unk037063fc = 0.0f;
    }
    for (i = 0; i < 4; i++) {
        hs = &LevHSpecial[i * 2 + 1];
        open = LevGizObst[i] == NULL ? 1 : GameAnimSet_GetAnimPos(LevGizObst[i]->anim_set, 1) >= 1.0f;
        if (open) {
            closed = 0;
            Game.header_02 |= 1 << i;
        } else {
            open = 0;
            closed = 1;
        }
        if (NuSpecialExistsFn(hs - 1)) {
            NuSpecialSetVisibility(hs - 1, open);
        }
        if (NuSpecialExistsFn(hs)) {
            NuSpecialSetVisibility(hs, closed);
        }
    }
    for (i = 0, adata = AData; i < AREA_COUNT; i++, adata++) {
        if (adata->minikit_door != NULL && adata->minikit_door->anim_state != 0) {
            break;
        }
    }
    if (i < AREA_COUNT) {
        for (j = 0, adata = AData; j < AREA_COUNT; j++, adata++) {
            if (j != i && adata->minikit_door != NULL) {
                Obstacle_PlayBackwards(NULL, adata->minikit_door);
                adata->minikit_door->locked = 1;
            }
        }

    } else {
        for (int i = 0; i < AREA_COUNT; i++) {
            if (AData[i].minikit_door != NULL && Game.area_save[i].minikit_count >= 1) {
                AData[i].minikit_door->locked = 0;
            }
        }
    }
    if (Fade != -0.1f) {
        g_unk037063f0 = -1;
        g_unk037063dc = 0.0f;
        g_unk03706410 = 0.0f;
    } else {
        found = -1;
        for (i = 0; found == -1 && i < AREA_COUNT; i++) {
            if (AData[i].minikit_door != NULL && AData[i].minikit_door->anim_state != 0) {
                break;
            }
        }
        if (i < AREA_COUNT && ((Player[0] != NULL && Player[0]->player_controlled && Player[0]->player.pad->input_magnitude == 0.0f) ||
                               (Player[1] != NULL && Player[1]->player_controlled && Player[1]->player.pad->input_magnitude == 0.0f))) {
            found = i;
        }
        if (g_unk037063dc == 0.0f) {
            if (g_unk037063f0 != found) {
                g_unk03706410 = 0.0f;
            }
            g_unk037063f0 = found;
        }
        if (g_unk037063f0 != -1 && g_unk037063f0 == found) {
            target = 1.0f;
            g_unk03706410 += FRAMETIME;
        } else {
            target = 0.0f;
        }
        if (GetMenuID() == 12) {
            target = 0.0f;
        }
        g_unk037063dc = SeekLinearF(g_unk037063dc, target, FRAMETIME * 2.0f);
        if (g_unk03706410 >= g_unk0064c988) {
            MakeMapPacket();
            CancelHint();
            NewMenu(12, -1, -1);
            PlaySfx("ui_ZoomIn", NULL);
        }
    }
    Map_UpdateMiniKits();
    if (Fade != -0.1f) {
        g_unk037063e8 = -1;
        g_unk037063fc = 0.0f;
    } else if (LevBuildIt[0] != NULL) {
        found = -1;
        if ((g_unk03706408 == -1 || !(g_unk03706430 > 0.0f)) && (g_unk037063d4 == -1 || !(g_unk03706418 > 0.0f))) {
            i = 0;
            while (found == -1 && i < 7) {
                if (LevBuildIt[i] != NULL && LevBuildIt[i]->reacting && !LevBuildIt[i]->being_built) {
                    found = i;
                } else {
                    i++;
                }
            }
            if (i < 7) {
                found = i;
            }
        }
        if (g_unk037063fc == 0.0f) {
            g_unk037063e8 = found;
        }
        target = g_unk037063e8 != -1 && g_unk037063e8 == found ? 1.0f : 0.0f;
        g_unk037063fc = SeekLinearF(g_unk037063fc, target, FRAMETIME * 2.0f);
    }
    FUN_00481850();
    if (g_unk037063d4 != -1 || g_unk03706408 != -1 || g_unk037063f0 != -1 || g_unk037063e8 != -1) {
        CancelHint();
    } else {
        menu = GetMenuID();
        if (menu != -1 && menu != 11) {
            CancelHint();
        }
    }
}

void Map_Panel(WORLDINFO *world) {
    char text[256];
    EPISODE_DATA *episode;
    HINT *hint;
    int open_areas;
    int story;
    int story_total;
    int free_play;
    int free_play_total;
    int minikits;
    int minikit_total;
    int red_bricks;
    int red_brick_total;
    int gold_bricks;
    int needed;
    int opacity;
    int i;
    float alpha;
    if (newgamecam && !(newgamecamtime < 2.0f)) {
        if (newgamecamtime < 2.5f) {
            alpha = (newgamecamtime - 2.0f) * 2.0f;
        } else if (newgamecamtime < 7.5f) {
            alpha = 1.0f;
        } else if (newgamecamtime < 8.0f) {
            alpha = 1.0f - (newgamecamtime - 7.5f) * 2.0f;
        } else {
            alpha = 0.0f;
        }
        if (alpha > 0.0f) {
            SmartTextEx((unsigned char *)TTab[55], 0.0f, (MAPEPISODETITLEY + g_unk0064c9d4) * 0.5f, 1.0f, 0.8f, 0.8f, 0.8f, 0,
                        HubEpisodeRed, HubEpisodeGreen, HubEpisodeBlue, 1.7f, 1, NULL, 0, (int)(alpha * 128.0f));
        }
    }
    DrawShopPanel();
    Customise_DrawNames();
    if (g_unk037063d4 != -1 && g_unk03706418 > 0.0f) {
        if (g_unk037063d4 == 4) {
            open_areas = 0;
            minikits = 0;
            minikit_total = 0;
            story = 0;
            story_total = 0;
            free_play = 0;
            free_play_total = 0;
            red_bricks = 0;
            red_brick_total = 0;
            for (i = 0; i < 3; i++) {
                CountOpenEpisodeAreas(i, -1);
                open_areas += g_unk0370df80;
                minikits += g_unk037075c4;
                minikit_total += g_unk03706694;
                story += g_unk03707984;
                story_total += g_unk03707780;
                free_play += g_unk03707a5c;
                free_play_total += g_unk03707454;
                red_bricks += EpRedBrickCount;
                red_brick_total += g_unk037079c0;
            }
            if (open_areas > 0) {
                stats_xscale = g_unk0064c92c;
                DrawBuildUpBar(g_unk0064c970, (PANEL_MINIKITY + g_unk0064c9d4) - PANEL_MINIKITCOUNTY, 100, 100,
                               NU_SIN_LUT((int)(g_unk03706418 * 16384.0f)), 1.0f);
                sprintf(text, "%i/%i", story, story_total);
                Text3DEx((unsigned char *)text, g_unk0064c970, g_unk0064c9d4, 1.0f, PANEL_MINIKITCOUNTSCALE * stats_xscale,
                         PANEL_MINIKITCOUNTSCALE, PANEL_MINIKITCOUNTSCALE, 0, 255, 0, 127, (int)(g_unk03706418 * 128.0f));
                SmartTextEx((unsigned char *)TTab[823], g_unk0064c970, HubTrueJediLabelOffset + g_unk0064c9d4, 1.0f, HubTrueJediLabelScale,
                            HubTrueJediLabelScale, HubTrueJediLabelScale, 0, HubTrueJediLabelRed, HubTrueJediLabelGreen,
                            HubTrueJediLabelBlue, HubTrueJediLabelWidth, 1, NULL, 0, (int)(HubTrueJediTypeAlpha * g_unk03706418));
                DrawBuildUpBar(g_unk0064c97c, (PANEL_MINIKITY + g_unk0064c9d4) - PANEL_MINIKITCOUNTY, 100, 100,
                               NU_SIN_LUT((int)(g_unk03706418 * 16384.0f)), 1.0f);
                sprintf(text, "%i/%i", free_play, free_play_total);
                Text3DEx((unsigned char *)text, g_unk0064c97c, g_unk0064c9d4, 1.0f, PANEL_MINIKITCOUNTSCALE * stats_xscale,
                         PANEL_MINIKITCOUNTSCALE, PANEL_MINIKITCOUNTSCALE, 0, 255, 0, 127, (int)(g_unk03706418 * 128.0f));
                SmartTextEx((unsigned char *)TTab[824], g_unk0064c97c, HubTrueJediLabelOffset + g_unk0064c9d4, 1.0f, HubTrueJediLabelScale,
                            HubTrueJediLabelScale, HubTrueJediLabelScale, 0, HubTrueJediLabelRed, HubTrueJediLabelGreen,
                            HubTrueJediLabelBlue, HubTrueJediLabelWidth, 1, NULL, 0, (int)(HubTrueJediTypeAlpha * g_unk03706418));
                Map_DrawMiniKitCount(g_unk0064c96c, g_unk0064c9d4, minikits, minikit_total, g_unk03706418);
                Map_DrawImportantBrick(498, g_unk0064c974, g_unk0064c9d4, g_unk03706418, red_bricks, red_brick_total);
                Map_DrawImportantBrick(499, g_unk0064c978, g_unk0064c9d4, g_unk03706418, Game.gold_bricks, GOLDBRICKPOINTS);
                stats_xscale = 1.0f;
            }
        } else if (g_unk037063d4 == 3) {
            Map_DrawImportantBrick(499, 0.0f, g_unk0064c9d4, g_unk03706418, CountMissionsComplete(), 10);
        } else {
            episode = &EDataList[g_unk037063d4];
            opacity = (int)(g_unk03706418 * 128.0f);
            CountOpenEpisodeAreas(g_unk037063d4, -1);
            if (g_unk0370df80 == 0) {
                SmartTextEx((unsigned char *)TTab[episode->name_id], 0.0f, MAPEPISODETITLEY, 1.0f, HubEpisodeTitleSize, HubEpisodeTitleSize,
                            HubEpisodeTitleSize, 0, HubEpisodeRed, HubEpisodeGreen, HubEpisodeBlue, 1.7f, 1, NULL, 0, opacity);
            } else {
                DrawBuildUpBar(g_unk0064c970, (PANEL_MINIKITY + MAPEPISODETITLEY) - PANEL_MINIKITCOUNTY, 100, 100,
                               NU_SIN_LUT((int)(g_unk03706418 * 16384.0f)), 1.0f);
                sprintf(text, "%i/%i", g_unk03707984, g_unk03707780);
                Text3DEx((unsigned char *)text, g_unk0064c970, MAPEPISODETITLEY, 1.0f, PANEL_MINIKITCOUNTSCALE, PANEL_MINIKITCOUNTSCALE,
                         PANEL_MINIKITCOUNTSCALE, 0, 255, 0, 127, (int)(g_unk03706418 * 128.0f));
                SmartTextEx((unsigned char *)TTab[823], g_unk0064c970, HubTrueJediLabelOffset + MAPEPISODETITLEY, 1.0f,
                            HubTrueJediLabelScale, HubTrueJediLabelScale, HubTrueJediLabelScale, 0, HubTrueJediLabelRed,
                            HubTrueJediLabelGreen, HubTrueJediLabelBlue, HubTrueJediLabelWidth, 1, NULL, 0,
                            (int)(HubTrueJediTypeAlpha * g_unk03706418));
                DrawBuildUpBar(g_unk0064c97c, (PANEL_MINIKITY + MAPEPISODETITLEY) - PANEL_MINIKITCOUNTY, 100, 100,
                               NU_SIN_LUT((int)(g_unk03706418 * 16384.0f)), 1.0f);
                sprintf(text, "%i/%i", g_unk03707a5c, g_unk03707454);
                Text3DEx((unsigned char *)text, g_unk0064c97c, MAPEPISODETITLEY, 1.0f, PANEL_MINIKITCOUNTSCALE, PANEL_MINIKITCOUNTSCALE,
                         PANEL_MINIKITCOUNTSCALE, 0, 255, 0, 127, (int)(g_unk03706418 * 128.0f));
                SmartTextEx((unsigned char *)TTab[824], g_unk0064c97c, HubTrueJediLabelOffset + MAPEPISODETITLEY, 1.0f,
                            HubTrueJediLabelScale, HubTrueJediLabelScale, HubTrueJediLabelScale, 0, HubTrueJediLabelRed,
                            HubTrueJediLabelGreen, HubTrueJediLabelBlue, HubTrueJediLabelWidth, 1, NULL, 0,
                            (int)(HubTrueJediTypeAlpha * g_unk03706418));
                Map_DrawMiniKitCount(g_unk0064c96c, MAPEPISODETITLEY, g_unk037075c4, g_unk03706694, g_unk03706418);
                Map_DrawImportantBrick(498, g_unk0064c974, MAPEPISODETITLEY, g_unk03706418, EpRedBrickCount, g_unk037079c0);
                gold_bricks = g_unk03707444;
                if (Game.episode_save[g_unk037063d4].superstory_complete) {
                    gold_bricks++;
                }
                Map_DrawImportantBrick(499, g_unk0064c978, MAPEPISODETITLEY, g_unk03706418, gold_bricks, g_unk0370744c + 1);
            }
            SmartTextEx((unsigned char *)TTab[episode->text_id], 0.0f, g_unk0064c9d4, 1.0f, HubEpisodeSubtitleSize, HubEpisodeSubtitleSize,
                        HubEpisodeSubtitleSize, 0, HubEpisodeRed, HubEpisodeGreen, HubEpisodeBlue, 1.7f, 1, NULL, 0, opacity);
        }
    }
    if (g_unk03706408 != -1 && g_unk03706430 > 0.0f) {
        if (g_unk03706408 == 27) {
            Map_DrawMainBonusStats(g_unk03706430);
        } else if (AData[g_unk03706408].flags & 4) {
            Map_DrawBonusStats(g_unk03706430, g_unk03706408, -1, -1);
        } else {
            Map_DrawAreaStats(g_unk03706430, g_unk03706408, -1);
        }
    }
    if (g_unk037063f0 != -1 && g_unk037063dc > 0.0f) {
        Map_DrawMiniKitPanel(g_unk037063dc, g_unk037063f0);
    }
    if (g_unk037063e8 != -1 && g_unk037063fc > 0.0f) {
        gold_bricks = Game.gold_bricks;
        needed = LevBuildIt[g_unk037063e8]->piece_count;
        if (gold_bricks > needed) {
            gold_bricks = needed;
        }
        Map_DrawImportantBrick(499, 0.0f, g_unk0064c9c8, g_unk037063fc, gold_bricks, needed);
        if (gold_bricks < LevBuildIt[g_unk037063e8]->piece_count) {
            i = 626;
        } else if (!LevBuildIt_CanStart(world, LevBuildIt[g_unk037063e8])) {
            i = g_unk037063e8 == 3 ? 646 : 644;
        } else {
            i = 628;
        }
        hint = FindHint(i);
        if (hint != NULL) {
            Hint = hint;
            HintAlpha = g_unk037063fc;
            DrawHint(2);
            HintAlpha = 0.0f;
            Hint = NULL;
        }
    }
}

void Map_UpdateSelectMode(void) {
    i16 ids[240];
    int area;
    int first;
    int second;
    int up;
    int down;
    int select;
    int back;
    int row;
    int i;
    if (Fade > -0.1f || MainRenderTime > 0.0f) {
        return;
    }
    area = LDataList[g_unk03706404].area_index;
    switch (g_unk037063d8) {
        case 0:
            back = 0;
            down = 0;
            up = 0;
            select = 0;
            for (i = 0; i < 2 && !select && !back; i++) {
                if (MapPacket.active_player[i]) {
                    if (GamePad[i].buttons_pressed & GAMEPAD_MENUSELECT) {
                        select = 1;
                    } else if (GamePad[i].buttons_pressed & GAMEPAD_MENUCANCEL) {
                        back = 1;
                    } else if ((GamePad[i].left_pressed & PADBIT_UP) || (GamePad[i].buttons_pressed & PADBIT_UP)) {
                        up = 1;
                    } else if ((GamePad[i].left_pressed & PADBIT_DOWN) || (GamePad[i].buttons_pressed & PADBIT_DOWN)) {
                        down = 1;
                    }
                }
            }
            if (select) {
                PlaySfx("MenuSelect", NULL);
                switch (g_unk037063ec) {
                    case 0:
                        g_unk037063d8 = 2;
                        g_unk03706414 = 0.0f;
                        g_unk037063cc = 0.6f;
                        return;
                    case 1:
                        if (AData[area].flags & 1) {
                            if (GetVehicleIDs(ids, &first, &second) == 1) {
                                g_unk03706414 = 0.0f;
                                g_unk037063d8 = 1;
                                g_unk0066a258 = 1;
                                g_unk037063cc = 0.6f;
                                MapPacket.player_model[0] = MapPacket.player_model[1] = ids[0];
                                return;
                            } else {
                                g_unk037063f8 = 0;
                                Map_InitFreePlaySelect(area, first, second);
                                NewMenu(15, -1, -1);
                            }
                        } else {
                            g_unk037063f8 = 0;
                            Map_InitFreePlaySelect(area, -1, -1);
                            NewMenu(15, -1, -1);
                        }
                        break;
                }
            } else if (back) {
                PlaySfx("MenuBack", NULL);
                g_unk037063d8 = 3;
                g_unk03706414 = 0.0f;
                g_unk037063cc = 0.6f;
                return;
            } else {
                row = g_unk037063ec;
                if (up) {
                    if (g_unk037063ec > 0) {
                        g_unk037063ec--;
                    }
                } else if (down) {
                    if (Game.area_save[area].complete && g_unk037063ec < 1) {
                        g_unk037063ec++;
                    }
                }
                if (g_unk037063ec != row) {
                    PlaySfx("MenuMove", NULL);
                }
            }
            break;
        case 1:
            g_unk03706414 += FRAMETIME;
            if (g_unk03706414 >= g_unk037063cc) {
                MakeFreePlayModelList(MapPacket.player_model[0], MapPacket.player_model[1], area, -1, 1);
                makeplayerlist_freeplay = 2;
                NextArea_FreePlay = 1;
                FreePlay = 1;
                new_level = FUN_00476c00(g_unk03706404);
                g_unk0066a33c = 1;
                g_unk0066b3e4 = 1;
                g_unk0066b3c4 = 1;
                g_unk0066b3c8 = 1;
                Fade = 1.0f;
            }
            break;
        case 2:
            g_unk03706414 += FRAMETIME;
            if (g_unk03706414 >= g_unk037063cc && new_level == -1) {
                NextArea_FreePlay = 0;
                FreePlay = 0;
                new_level = g_unk03706404;
                g_unk0066a33c = 1;
                g_unk0066b3e4 = 1;
                g_unk0066b3c4 = 1;
                g_unk0066b3c8 = 1;
                Fade = 1.0f;
            }
            break;
        case 3:
            g_unk03706414 += FRAMETIME;
            if (g_unk03706414 >= g_unk037063cc) {
                WipeBackToMap();
            }
            break;
    }
}

void Map_UpdateBonusMode(void) {
    int area;
    int first;
    int second;
    int up;
    int down;
    int select;
    int back;
    i16 id;
    int count;
    int i;
    if (Fade > -0.1f || MainRenderTime > 0.0f) {
        return;
    }
    switch (g_unk0066a884) {
        case 0:
            up = 0;
            back = 0;
            down = 0;
            select = 0;
            for (i = 0; i < 2 && !select && !back; i++) {
                if (MapPacket.active_player[i]) {
                    if (GamePad[i].buttons_pressed & GAMEPAD_MENUSELECT) {
                        select = 1;
                    } else if (GamePad[i].buttons_pressed & GAMEPAD_MENUCANCEL) {
                        back = 1;
                    } else if ((GamePad[i].left_pressed & PADBIT_UP) || (GamePad[i].buttons_pressed & PADBIT_UP)) {
                        up = 1;
                    } else if ((GamePad[i].left_pressed & PADBIT_DOWN) || (GamePad[i].buttons_pressed & PADBIT_DOWN)) {
                        down = 1;
                    }
                }
            }
            if (select) {
                PlaySfx("MenuSelect", NULL);
                SuperStoryEpisode = g_unk0066a644;
                switch (g_unk0370642c) {
                    case 0:
                        if (SuperStoryEpisode != -1) {
                            g_unk03706404 = AData[EDataList[SuperStoryEpisode].areas[0]].levels[0];
                            g_unk0066a884 = 1;
                            bonusmodetime = 0.0f;
                            bonusmodeduration = 0.6f;
                        } else {
                            g_unk037063f8 = 1;
                            Map_InitFreePlaySelect(LDataList[g_unk03706404].area_index, -1, -1);
                            NewMenu(15, -1, -1);
                        }
                        break;
                    case 1:
                        if (SuperStoryEpisode == 0) {
                            g_unk03706404 = 60;
                        } else if (SuperStoryEpisode == 1) {
                            g_unk03706404 = 119;
                        } else if (SuperStoryEpisode == 2) {
                            g_unk03706404 = 170;
                        }
                        g_unk037063f8 = 1;
                        Map_InitFreePlaySelect(LDataList[g_unk03706404].area_index, -1, -1);
                        NewMenu(15, -1, -1);
                        break;
                    case 2:
                        count = GetMiniKitIDs(0, NULL, &area, &first, &second);
                        if (count > 1) {
                            if (SuperStoryEpisode == 0) {
                                g_unk03706404 = 62;
                            } else if (SuperStoryEpisode == 1) {
                                g_unk03706404 = 121;
                            } else if (SuperStoryEpisode == 2) {
                                g_unk03706404 = 172;
                            }
                            g_unk037063f8 = 1;
                            Map_InitFreePlaySelect(LDataList[g_unk03706404].area_index, first, second);
                            NewMenu(15, -1, -1);
                        } else if (count == 1 && area != -1 && AData[area].minikit_id != -1) {
                            id = AData[area].minikit_id;
                            if (SuperStoryEpisode == 0) {
                                g_unk03706404 = 62;
                            } else if (SuperStoryEpisode == 1) {
                                g_unk03706404 = 121;
                            } else if (SuperStoryEpisode == 2) {
                                g_unk03706404 = 172;
                            }
                            g_unk0066a884 = 2;
                            MapPacket.player_model[0] = MapPacket.player_model[1] = id;
                            g_unk0066a258 = 1;
                            bonusmodetime = 0.0f;
                            bonusmodeduration = 0.6f;
                        } else {
                            PlaySfx("MenuNoEntry", NULL);
                        }
                        break;
                }
            } else if (back) {
                PlaySfx("MenuBack", NULL);
                g_unk0066a884 = 4;
                bonusmodetime = 0.0f;
                bonusmodeduration = 0.6f;
            } else if (g_unk0066a644 != -1) {
                if (up) {
                    if (g_unk0370642c > 0) {
                        PlaySfx("MenuMove", NULL);
                        g_unk0370642c--;
                    }
                } else if (down) {
                    if (g_unk0370642c < 1 || (g_unk0370642c == 1 && GetMiniKitIDs(0, NULL, NULL, NULL, NULL) >= 1)) {
                        PlaySfx("MenuMove", NULL);
                        g_unk0370642c++;
                    }
                }
            }
            break;
        case 1:
            bonusmodetime += FRAMETIME;
            if (bonusmodetime >= bonusmodeduration) {
                InitSuperStory(SuperStoryEpisode);
                new_level = g_unk03706404;
                g_unk0066a33c = 1;
                Fade = 1.0f;
                g_unk0066b3e4 = 1;
                g_unk0066b3c4 = 1;
                g_unk0066b3c8 = 1;
            }
            break;
        case 2:
        case 3:
            bonusmodetime += FRAMETIME;
            if (bonusmodetime >= bonusmodeduration) {
                MakeFreePlayModelList(MapPacket.player_model[0], MapPacket.player_model[1], LDataList[g_unk03706404].area_index, -1, 1);
                makeplayerlist_freeplay = 2;
                NextArea_FreePlay = 1;
                FreePlay = 1;
                new_level = g_unk03706404;
                g_unk0066a33c = 1;
                g_unk0066b3e4 = 1;
                g_unk0066b3c4 = 1;
                g_unk0066b3c8 = 1;
                Fade = 1.0f;
            }
            break;
        case 4:
            bonusmodetime += FRAMETIME;
            if (bonusmodetime >= bonusmodeduration) {
                WipeBackToMap();
            }
            break;
    }
}
