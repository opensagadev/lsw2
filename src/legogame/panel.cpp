// from saga-pc src/legogame/panel.cpp
extern "C" {
#include <stdio.h>
#include <string.h>
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "gameapi/gui/gamemenu/apitext.h"
#include "legoapi/gameobject.h"
#include "legoapi/utilities.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nucore/bgproc.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numath.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvu0.h"
}
#include "legoapi/areas.h"
#include "legoapi/characters.h"
#include "legoapi/gamepads.h"
#include "legoapi/levels.h"
#include "legoapi/gamemessages.h"
#include "legoapi/screen.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/world.h"
#include "legoapi/cheats.h"
#include "legoapi/minikits.h"
#include "legogame/game.h"
#include "legogame/gizmopickup.h"
#include "legogame/hub.h"
#include "legogame/gamecam.h"
#include "legogame/hint.h"
#include "legogame/missions.h"
#include "legogame/pcstarwars.h"
#include "legogame/panel.h"
#include "legogame/players.h"
#include "legogame/torpedo.h"
#include "legogame/speederchase.h"
#include "legogame/levels.h"
#include "legoapi/pushblocks.h"
#include "legoapi/obstacles.h"

extern NUVEC g_unk037130a0[];
extern NUVEC g_unk037130c0[];
extern NUGSCN *g_unk03713120[];
extern PLAYERCHARACTERCONFIG g_unk037135c0[];

extern "C" {
    extern NUGSCN *g_unk0066a3c4;
    extern unsigned char g_unk03735f0c;
    extern float Fade;
    extern int newgamecam;
    extern int AreaRedBrick;
    extern int DoubleScore;
    extern float DoubleScoreTime;
    extern float JoinInTime;
    extern float KITPOSY;
    extern float PANEL_REDBRICKSCALE;
    extern int GOLDBRICKPOINTS;
    extern float text3d_width;
    extern int SuperStoryEpisode;
    extern TIMER SuperStoryTimer;
    extern unsigned int SuperStoryScore;
    extern unsigned int BonusCoinTotal;
    extern int BonusScore[2];
    int MenuInCriticalMemoryCard(void);
    extern GAMECAMERA *g_unk0063c07c;
    extern float g_unk00641d1c;
    extern int g_unk0064f714;
    extern int g_unk0066a390;
    extern int g_unk0066a398;
    extern int g_unk0066ac58;
    extern int g_unk0066bed4;
    extern float g_unk036f60c8;
    extern TIMER g_unk036f6070;
    int bgGetProcActive(void);
    extern int g_unk03706518;
    extern int g_unk03707748;
    extern TIMER g_unk037078e0;
    extern unsigned int BonusCoinTarget;
    extern TIMER BonusTimer;
    extern int CUTSTOPGAME;
    extern int customise_quit;
    extern int shop_quit;
    extern volatile int waiting_for_level; // shared with the thread that loads levels; saga-pc declares it so
    extern float smarttextex_longestwidth;
    extern int Done_AnyToggle;
    extern int Done_AnyBuildIt;
    extern int Done_AnyForce;
    extern int Done_AnyVehicleTakeOver;
    extern int Done_AnyBeastTakeOver;
    extern int Done_ATATTakeOver;
    extern int Done_AnyGrabberTakeOver;
    extern int Done_AnyGetOut;
    extern int Done_AnyGrab;
    extern int Done_AnyDroidPanel;
    extern int Done_AnyBHDroidPanel;
    extern int Done_AnyStormTrooperPanel;
    extern int Done_AnyBountyHunterPanel;
    extern int Done_AnyZipUp;
    extern int Done_AnyTag;
    extern int Done_FirstTag;
    extern int Done_AnyPush;
    extern int Done_YodaTakeOver;
    extern int Done_AnyTowCable;
    extern int Done_AnyTeleport;
    extern int Done_AnyLever;
    extern int Done_AnyTorpedo;
    extern int Done_AnyBHHatThrow;
    extern int CanDrawZipUpSwirls;
    extern int dagobah_training;
    extern int g_unk0066a890;
    extern int g_unk037007e4;
    extern int g_unk037060b0; /* a player is at a storm trooper panel */
    extern int g_unk037060b4; /* a player is at a droid panel */
    extern int g_unk037060b8; /* a player is at a lever */
    extern int g_unk037060bc; /* a player is at a bounty hunter panel */
    extern int g_unk037063d4;
    extern int g_unk037063e8;
    extern int g_unk037063f0;
    extern int g_unk03706408;
    extern int g_unk03707768;

    int AvailableToPlayer(unsigned int flags, int variant, int unknown, int all);
    struct GIZBUILDIT *BuildIt_AnyReacting(WORLDINFO *world);
    struct TELEPORT_CONFIG *FindTeleport(GAMEOBJECT *object, float range);
    void Move_BEAST(GAMEOBJECT *object);
    float DoubleScoreAlpha(void);
    void DrawInDoubleScoreZone(float time);
    char *GetCharacterName(int id, GAMEOBJECT *object);
}

int GetMenuID(void);

float DIVPANEL3DX = 1222.0f;
float DIVPANEL3DY = 1145.0f;
float TAGNAMESCALE = 0.35f;
int TAGNAMER = 255;
int TAGNAMEG = 255;
int TAGNAMEB = 255;
float TAGNAMESPACE = 0.5f;
float TAGNAMESPACE_WS = 0.7f;
float TAGNAMEXOFFSET = 0.075f;
float TAGNAMEYOFFSET = -0.125f;
extern "C" {
    float g_unk0064d600 = 0.075f;
}
float DROPINX = 0.685f;
float DROPINALPHA = 0.25f;
float PANEL_COINX = 0.65f;
float PANEL_COINY = 0.045f;
float PANEL_SCOREX = 0.61f;
float PANEL_COINSCALE = 0.35f;
float PANEL_SCORESCALE = 0.375f;
float PANEL_HITPOINTSX = 0.65f;
float PANEL_HEARTY = -0.045f;
float HEARTSIZE = 0.195f;
float HEARTDX = 0.3f;
float HEARTDY = 0.14f;
float STATSPOSY = 0.745f;
float STATSPOS2Y = 1.255f;
float ICONSIZE = 0.16f;
float ICONX = 0.775f;
float g_unk0064d660 = 0.055f;
float REDBRICKPOSX = 0.0f;
float REDBRICKPOS2Y = 0.0f;
float REDBRICKPOSY = -0.5f;
float REDBRICKPOS2X = 1.25f;
float ICONZ = 1.0f;
float ICONFRAMEZ = 1.001f;
int drawplayericon_i_panel = -1;
int HubPromptOffColour[3] = {0xff, 0xff, 0xff};
int HubPromptOnColour[3] = {0xdf, 0xdf, 0xdf};
float HubPromptX = 0.67f;
float HubPromptSpacing = -0.07f;
float HubPromptLabelOffset = -0.04f;
float g_unk0064d69c = 0.61f;
float HubPromptMaxWidth = 0.275f;
float COINTOTAL_SCORESIZE = 0.5f;
float COINTOTAL_COINSIZE = 0.5f;
float COINTOTAL_COINDX = 0.05f;
float COINTOTAL_SCOREDY = -0.005f;
int cointotal_i_obj[2] = {0x1dd, 0x1dd};
float SUPERSTORYDY = -0.1f;
float DrawCoinTotalY = 2000000.0f;
int BUILDUPCOINCOUNT = 10;
float BUILDUPCOINDX = 0.035f;
float BUILDUPCOINSCALE = 0.1f;
float BUILDUPSCALE = 0.85f;
float BOSSHEARTY = 0.47f;
float BOSSHEARTSIZE = 0.2f;
float BOSSICONY = 0.6125f;
float BOSSICONSIZE = 0.16f;
float MELEEICONSCALE = 0.8f;
float MELEEICONY = 0.475f;
float MELEEICONDX = 0.15f;
float MELEEICONDY = -0.175f;
float g_unk0064d6f4 = 0.75f;
float g_unk0064d6f8 = 1.0f;
float g_unk0064d6fc = 1.0f;
float WS_SCRDIVX = 740.0f;
float WS_SCRDIVY = 387.5f;

int drawplayericon_find = 0;
int drawhitpoints_2rows = 0;
static signed char meleeTarg_maxCount[4];
static float meleeTarg_alpha[4];
static float meleeTarg_flashTime[4];
static signed char meleeTarg_localCount[4];
static float meleeTarg_scaleSize[4];

extern "C" void UpdateStats(void) {
    float target;
    int story;
    int target_coins;
    AREA_DATA *area;
    if (!(WORLD->current_level->flags & 0x42)) {
        return;
    }
    if (Fade == -0.1f && !CUTSTOPGAME && !newgamecam && (WORLD->area_index != 0x1c || g_unk03735f0c != 4)) {
        target = 1.0f;
    } else {
        target = 0.0f;
    }
    statstime = SeekLinearF(statstime, target, FRAMETIME);
    if (SuperStory) {
        miniscaletime = 0.0f;
        DrawMiniKitTime = 0.0f;
        MiniKitScale = 1.0f;
        DrawBuildUpTime = 0.0f;
        builduptime = 0.0f;
        BuildUpScale = 1.0f;
        redbrickslidetime = 0.0f;
        DrawRedBrickTime = 0.0f;
        RedBrickScale = 1.0f;
    } else {
        if (DrawMiniKitTime > 0.0f) {
            DrawMiniKitTime -= FRAMETIME;
        }
        if (Fade == -0.1f && !CUTSTOPGAME && (Paused || DrawMiniKitTime > 0.0f) && !screendump) {
            target = 1.0f;
        } else {
            target = 0.0f;
        }
        minikittime = SeekLinearF(minikittime, target, FRAMETIME);
        MiniKitScale = SeekLinearF(MiniKitScale, 1.0f, FRAMETIME * 5.0f);
        if (DrawRedBrickTime > 0.0f) {
            DrawRedBrickTime -= FRAMETIME;
        }
        if (Fade == -0.1f && !CUTSTOPGAME &&
            ((Paused && (AreaRedBrick || (WORLD->area_index != -1 && Game.area_save[WORLD->area_index].red_brick_collected))) ||
             DrawRedBrickTime > 0.0f) &&
            !screendump) {
            target = 1.0f;
        } else {
            target = 0.0f;
        }
        redbrickslidetime = SeekLinearF(redbrickslidetime, target, FRAMETIME);
        RedBrickScale = SeekLinearF(RedBrickScale, 1.0f, FRAMETIME * 5.0f);
        if (DrawBuildUpTime > 0.0f) {
            DrawBuildUpTime -= FRAMETIME;
        }
        if (Fade == -0.1f && !CUTSTOPGAME && (Paused || DrawBuildUpTime > 0.0f || BuildUpDone) && !screendump) {
            target = 1.0f;
        } else {
            target = 0.0f;
        }
        builduptime = SeekLinearF(builduptime, target, FRAMETIME);
        story = GAMEDEMO ? 0 : FreePlay;
        area = WORLD->area;
        if (area && !area->save->buildup_done[story]) {
            target_coins = area->buildup_target[story];
            if (target_coins > 0) {
                if (!BuildUpDone) {
                    BuildUpTotal = 0;
                    if (Player[0] && Player[0]->player.coin_packet) {
                        BuildUpTotal = Player[0]->player.coin_packet->coins;
                    }
                    if (Player[1] && Player[1]->player.coin_packet) {
                        BuildUpTotal += Player[1]->player.coin_packet->coins;
                    }
                    if (BuildUpTotal >= target_coins) {
                        BuildUpDone = 1;
                        BuildUpScale = 2.5f;
                        AddFancyMessage(TTab[77], 0.0f, -0.3f, 1.0f, 1.0f, 1, 0);
                        if (GAMEDEMO) {
                            int coins[2];
                            int i;
                            int player1 = Player[0] && Player[0]->player_controlled ? 1 : 0;
                            int player2 = Player[1] && Player[1]->player_controlled ? 1 : 0;
                            if (player1 && !player2) {
                                coins[0] = 5000;
                                coins[1] = 0;
                            } else {
                                coins[0] = 2500;
                                coins[1] = 2500;
                            }
                            for (i = 0; i < 2; i++) {
                                if (coins[i] > 0) {
                                    AddPickups(coins[i], 0, 0, &Player[i]->collision_position, NULL, 2.0f, i, 1.0f, 2000000.0f, NULL, 0, 1);
                                }
                            }
                        }
                    }
                }
                BuildUpScale = SeekLinearF(BuildUpScale, 1.0f, FRAMETIME * 3.0f);
            }
        }
    }
    if (SuperStory && (WORLD->current_level->flags & 0x200)) {
        DrawCoinTotalTime = 1.0f;
    }
    if (DrawCoinTotalTime > 0.0f) {
        DrawCoinTotalTime -= FRAMETIME;
    }
    if (Fade == -0.1f && !CUTSTOPGAME && (Paused || DrawCoinTotalTime > 0.0f) && !screendump) {
        target = 1.0f;
    } else {
        target = 0.0f;
    }
    cointotaltime = SeekLinearF(cointotaltime, target, FRAMETIME);
    CoinTotalScale = SeekLinearF(CoinTotalScale, 1.0f, FRAMETIME * 3.0f);
    if (WORLD->area_index == 0x1c) {
        if (Paused && !MenuInMemoryCard()) {
            target = 1.0f;
        } else {
            target = 0.0f;
        }
        goldbricktime = SeekLinearF(goldbricktime, target, FRAMETIME);
    } else {
        goldbricktime = 0.0f;
    }
}

extern "C" void DrawPlayerIcon(int model, float x, float y, float z, float scale, int frame, float alpha, float frame_alpha,
                               int draw_model) {
    NUHSPECIAL special;
    int i_obj;
    i_obj = frame;
    do {
        if (drawplayericon_find) {
            NuSpecialFind(g_unk0066a3c4, &special, ObjectTable[i_obj].name, 1);
        } else {
            special = WORLD->level_objects[i_obj].special;
        }
        if (NuSpecialExistsFn(&special)) {
            DrawPanel3DObject(x, y, z + ICONFRAMEZ, scale, scale, scale, 0, 0, 0, &special, 0, frame_alpha);
        }
        i_obj++;
    } while (i_obj <= frame + 1);
    if (draw_model) {
        if (model == -1) {
            i_obj = 0x5b;
        } else if (model == -2) {
            i_obj = 0x1c3;
        } else if (model == 0x7c && (FreePlay || WORLD->level_idx == 0xb0)) {
            i_obj = 0x111;
        } else {
            i_obj = apicharsys->char_data[model].icon_model;
            if (g_unk037135c0[model].variant == 0xb && i_obj != 0x125) {
                i_obj++;
            }
        }
        if (i_obj != -1) {
            if (drawplayericon_find) {
                if (model != -1 && g_unk03713120[model]) {
                    NuSpecialFind(g_unk03713120[model], &special, ObjectTable[i_obj].name, 1);
                } else {
                    NuSpecialFind(g_unk0066a3c4, &special, ObjectTable[i_obj].name, 1);
                }
            } else {
                special = WORLD->level_objects[i_obj].special;
            }
            if (NuSpecialExistsFn(&special)) {
                DrawPanel3DObject(x, y, z + ICONZ, scale, scale, scale, 0, 0, 0, &special, 0, alpha);
            }
        }
    }
    drawplayericon_find = 0;
    drawplayericon_i_panel = -1;
}

static void GetHubPromptColour(int *r, int *g, int *b) {
    *r = menu_flash ? HubPromptOnColour[0] : HubPromptOffColour[0];
    *g = menu_flash ? HubPromptOnColour[1] : HubPromptOffColour[1];
    *b = menu_flash ? HubPromptOnColour[2] : HubPromptOffColour[2];
}

extern "C" void DrawPlayerIconPrompts(int active0, int select0, float alpha0, int other0, int back0, int alternate0, int active1,
                                      int select1, float alpha1, int other1, int back1, int alternate1) {
    char text[256];
    int player;
    int menu;
    int count;
    int align;
    int r;
    int g;
    int b;
    float x;
    float y;
    float spacing;
    float max_width;
    if (Fade == -0.1f) {
        int active[2] = {active0, active1};
        int select[2] = {select0, select1};
        int other[2] = {other0, other1};
        int back[2] = {back0, back1};
        int alternate[2] = {alternate0, alternate1};
        float alpha[2] = {alpha0, alpha1};

        menu = GetMenuID();
        max_width = menu == 10 ? g_unk00641d1c : HubPromptMaxWidth;
        spacing = HubPromptSpacing;
        for (player = 0; player < 2; ++player) {
            y = 0.6f;
            count = 0;
            if (select[player] != -1) {
                count++;
            }
            if (other[player] != -1) {
                count++;
            }
            if (back[player] != -1) {
                count++;
            }
            if (alternate[player] != -1) {
                count++;
            }
            if (count == 4) {
                y = spacing * 2.5f + 0.6f;
            } else if (count == 3) {
                y = spacing * 1.5f + 0.6f;
            } else if (count == 2) {
                y = spacing * 0.5f + 0.6f;
            }
            if (player == 0) {
                x = -HubPromptX;
                align = 2;
            } else {
                x = HubPromptX;
                align = 8;
            }
            if (active[player]) {
                y += spacing;
                if (select[player] != -1) {
                    y -= spacing;
                    if (menu == 10) {
                        GetHubPromptColour(&r, &g, &b);
                    } else {
                        r = 0;
                        g = menu_flash ? 0xbf : 0xff;
                        b = 0;
                    }
                    if (!g_unk0064f714) {
                        ExpandButtonString("[O]", text);
                    } else {
                        ExpandButtonString("[X]", text);
                    }
                    SmartText(text, x, y, 1.0f, 0.2f, 0.2f, 0.2f, align, 0xff, 0xff, 0xff, 0.6f, 2);
                    y -= HubPromptLabelOffset;
                    SmartTextEx((unsigned char *)TTab[select[player]], x, y, 1.0f, 0.4f, 0.25f, 0.4f, align, r, g, b, max_width, 1, NULL, 0,
                                (int)(alpha[player] * 128.0f));
                }
                if (alternate[player] != -1) {
                    y -= spacing;
                    GetHubPromptColour(&r, &g, &b);
                    if (!g_unk0064f714) {
                        ExpandButtonString("[T]", text);
                    } else {
                        ExpandButtonString("[O]", text);
                    }
                    SmartText(text, x, y, 1.0f, 0.2f, 0.2f, 0.2f, align, 0xff, 0xff, 0xff, 0.6f, 2);
                    y -= HubPromptLabelOffset;
                    SmartTextEx((unsigned char *)TTab[alternate[player]], x, y, 1.0f, 0.4f, 0.25f, 0.4f, align, r, g, b, max_width, 1, NULL,
                                0, 0x80);
                }
                if (other[player] != -1) {
                    y -= spacing;
                    if (menu == 10) {
                        GetHubPromptColour(&r, &g, &b);
                    } else {
                        r = menu_flash ? 0xc0 : 0xff;
                        g = menu_flash ? 0x8f : 0xbf;
                        b = 0;
                    }
                    ExpandButtonString("[S]", text);
                    SmartText(text, x, y, 1.0f, 0.2f, 0.2f, 0.2f, align, 0xff, 0xff, 0xff, 0.6f, 2);
                    y -= HubPromptLabelOffset;
                    SmartTextEx((unsigned char *)TTab[other[player]], x, y, 1.0f, 0.4f, 0.25f, 0.4f, align, r, g, b, max_width, 1, NULL, 0,
                                (int)(alpha[player] * 128.0f));
                }
                if (back[player] != -1) {
                    y -= spacing;
                    r = menu_flash ? 0xbf : 0xff;
                    if (!g_unk0064f714) {
                        ExpandButtonString("[X]", text);
                    } else {
                        ExpandButtonString("[T]", text);
                    }
                    SmartText(text, x, y, 1.0f, 0.2f, 0.2f, 0.2f, align, 0xff, 0xff, 0xff, 0.6f, 2);
                    y -= HubPromptLabelOffset;
                    SmartTextEx((unsigned char *)TTab[back[player]], x, y, 1.0f, 0.4f, 0.25f, 0.4f, align, r, 0, 0, max_width, 1, NULL, 0,
                                0x80);
                }
            }
            if (active[player]) {
                break;
            }
        }
    }
}

extern "C" void CoinTotal_Draw(unsigned int total, float y, float scale, int remember_x, float phase, int r, int g, int b) {
    char text[32];
    float size;
    float x;
    int i_obj;
    Text_MakeScore(total, text);
    size = COINTOTAL_SCORESIZE * scale;
    Text3DEx((unsigned char *)text, 0.0f, y, 1.0f, size, size, size, 0, r, g, b, (int)(phase * 128.0f));
    size = COINTOTAL_COINSIZE * NU_SIN_LUT_F(phase * 16384.0f) * scale;
    if (WORLD->level_objects[cointotal_i_obj[0]].active) {
        x = -(text3d_width * 0.5f) - COINTOTAL_COINDX * scale;
        if (remember_x) {
            cointotal_x[0] = x;
        }
        DrawPanel3DObject(x, y, 1.0f, size, size, size, 0, 0, 0, &WORLD->level_objects[cointotal_i_obj[0]].special, 0, 1.0f);
    }
    i_obj = cointotal_i_obj[1];
    if (WORLD->level_objects[i_obj].active) {
        x = COINTOTAL_COINDX * scale + text3d_width * 0.5f;
        if (remember_x) {
            cointotal_x[1] = x;
        } else {
            i_obj = 0x1dd;
        }
        DrawPanel3DObject(x, y, 1.0f, size, size, size, 0, 0, 0, &WORLD->level_objects[i_obj].special, 0, 1.0f);
    }
}

extern "C" void DrawSuperStoryTime(float y, float time, float target, int target_above, int hours) {
    char text[256];
    char target_text[256];
    Text_MakeTime(time, hours, 1, 1, text);
    Text3DEx((unsigned char *)text, 0.0f, y, 1.0f, 0.5f, 0.5f, 0.5f, 0, 0xff, target <= 0.0f || time < target ? 0xbf : 0x1f, 0, 0x80);
    if (target > 0.0f) {
        Text_MakeTime(target, hours, 1, 1, text);
        NuStrCpy(target_text, "(");
        NuStrCat(target_text, text);
        NuStrCat(target_text, ")");
        Text3DEx((unsigned char *)target_text, 0.0f, (target_above ? SUPERSTORYDY : -SUPERSTORYDY) + y, 1.0f, 0.35f, 0.35f, 0.35f, 0, 0xff,
                 0xff, 0xff, 0x30);
    }
}

static void DrawCoinTotal(int source) {
    char text[256];
    char target_text[256];
    float y;
    unsigned int total;
    int r;
    int g;
    int b;
    if (Fade == -0.1f && (WORLD->current_level->flags & 0x42)) {
        y = (STATSPOSY - STATSPOS2Y) * NU_SIN_LUT_F((source == 2 ? statstime : cointotaltime) * 16384.0f) + STATSPOS2Y;
        y += COINTOTAL_SCOREDY;
        r = 0xff;
        g = 0xbf;
        b = 0;
        DrawCoinTotalY = y;
        if (source == 1) {
            DrawSuperStoryTime(-y, SuperStoryTimer.time_elapsed, Game.episode_save[SuperStoryEpisode].superstory_time_limit, 0, 1);
            total = SuperStoryScore;
            if (Game.episode_save[SuperStoryEpisode].superstory_score_target > 0) {
                Text_MakeScore(Game.episode_save[SuperStoryEpisode].superstory_score_target, target_text);
                NuStrCpy(text, "(");
                NuStrCat(text, target_text);
                NuStrCat(text, ")");
                Text3DEx((unsigned char *)text, 0.0f, SUPERSTORYDY + y, 1.0f, 0.35f, 0.35f, 0.35f, 0, 0xff, 0xff, 0xff, 0x30);
                if (SuperStoryScore > Game.episode_save[SuperStoryEpisode].superstory_score_target) {
                    r = 0x3f;
                    g = 0xff;
                    b = 0x1f;
                }
            }
        } else if (source == 2) {
            total = BonusCoinTotal;
        } else {
            total = Game.coins;
        }
        CoinTotal_Draw(total, y, CoinTotalScale, 1, 1.0f, r, g, b);
    }
}

extern "C" void DrawBuildUpBar(float x, float y, int count, int total, float scale, float scale2) {
    float progress = (float)(BUILDUPCOINCOUNT * count) / total;
    int full = (int)progress;
    int i_obj;
    int i;
    float dx;
    float left;
    float size;
    progress = NuFmod(progress, 1.0f);
    i_obj = 0x1d4 - (int)(GlobalTimer.time_elapsed_mod_seconds * 10.0f);
    dx = BUILDUPCOINDX * BUILDUPSCALE * scale2;
    left = x - ((BUILDUPCOINCOUNT - 1) * dx * 0.5f);
    for (i = 0; i < BUILDUPCOINCOUNT; i++) {
        if (count == total) {
            i_obj++;
            if (i_obj > 0x1d4) {
                i_obj = 0x1cb;
            }
        } else if (i < full) {
            i_obj = 0x1d4;
        } else if (i == full) {
            i_obj = (int)((progress * 9.0f) + 459.0f);
        } else {
            i_obj = 0x1cb;
        }
        size = BUILDUPCOINSCALE * BUILDUPSCALE * scale * scale2;
        DrawPanel3DObject(left, y, ((BUILDUPCOINCOUNT - i - 1) * 0.001f) + 1.0f, size, size, size, 0, 0, 0,
                          &WORLD->level_objects[i_obj].special, 0, 1.0f);
        left += dx;
    }
}

static __inline int DrawPanel3DObjectMtx(NUHSPECIAL *special, NUMTX *matrix, float alpha) {
    if (alpha <= 0.0f) {
        return 0;
    }
    if (special && NuSpecialExistsFn(special)) {
        NuMtxMulVU0(matrix, matrix, NuCameraGetMtx());
        return NuSpecialDrawAtAlpha(special, matrix, alpha);
    }
    return 0;
}

static void DrawHitPoints(GAMEOBJECT *object, float x, float y, float scale, float scale_factor, int align, float alpha, int pulse) {
    int two_rows = drawhitpoints_2rows != 0;
    int i_obj;
    int number;
    int full;
    int filling;
    int i;
    float dx;
    float first_x;
    float draw_alpha;
    float amount;
    float phase;
    NUVEC position;
    NUVEC size;
    NUVEC scaled;
    NUMTX matrix;
    drawhitpoints_2rows = 0;
    i_obj = object->player.takeover_source ? 0x1ef : 0x1ee;
    if (!WORLD->level_objects[i_obj].active) {
        return;
    }
    if (object->max_hitpoints > 0) {
        full = object->current_hp;
        number = object->max_hitpoints;
    } else {
        number = 1;
        full = 1;
    }
    if (two_rows && number < 2) {
        two_rows = 0;
    }
    if ((object->player_index == 0 || object->player_index == 1) && number > 1 && object->dead && object->invulnerable_timer > 0.0f &&
        object->invulnerable_timer < 1.0f) {
        filling = 1;
        full = (int)((1.0f - object->invulnerable_timer) * object->max_hitpoints);
    } else {
        filling = 0;
    }
    dx = HEARTDX * scale;
    if (align == 0) {
        if (two_rows) {
            x -= (number / 2 - 1) * dx * 0.5f;
        } else {
            x -= (number - 1) * dx * 0.5f;
        }
    } else if (align == 8) {
        dx = -dx;
    }
    position.y = PANEL3DMULY * y;
    scaled.z = scale;
    size.z = scale;
    first_x = x;
    for (i = 0; i < number; i++) {
        if (two_rows == 1 && i >= number / 2) {
            two_rows = 2;
            position.y -= HEARTDY * scale;
            x = first_x;
        }
        position.z = 1.001f;
        size.x = size.y = scale;
        if (i < full) {
            draw_alpha = 1.0f;
            if (pulse && !filling && full > 0 && i == full - 1) {
                // Filler: makes the function exact; nothing shows what the original had here
                if (i == 0) {
                    i = 0;
                }
                amount = i == 0 && full == 1 ? 0.5f : 0.2f;
                phase = NuFmod(GlobalTimer.time_elapsed, 0.5f) * 2.0f;
                amount = amount - phase * amount + 1.0f;
                size.x *= amount;
                size.y *= amount;
                position.z = 0.999f;
            }
        } else {
            draw_alpha = 0.5f;
        }
        if (scale_factor != 1.0f) {
            scaled.x = size.x * scale_factor;
            scaled.y = size.y * scale_factor;
            NuMtxSetScale(&matrix, &scaled);
        } else {
            NuMtxSetScale(&matrix, &size);
        }
        position.x = PANEL3DMULX * x;
        NuMtxTranslate(&matrix, &position);
        DrawPanel3DObjectMtx(&WORLD->level_objects[i_obj].special, &matrix, draw_alpha * alpha);
        x += dx;
    }
}

extern "C" void DrawBonusScore(float y, int active0, int active1, float alpha) {
    char text[32];
    sprintf(text, "%i", BonusScore[0]);
    Text3DEx((unsigned char *)text, -0.015f, y, 1.0f, 0.7f, 0.7f, 0.7f, 8, 0xff, 0xff, 0xff, (int)((active0 ? 0x80 : 0x20) * alpha));
    Text3DEx((unsigned char *)":", 0.0f, y, 1.0f, 0.7f, 0.7f, 0.7f, 0, 0xff, 0xbf, 0, (int)(alpha * 128.0f));
    sprintf(text, "%i", BonusScore[1]);
    Text3DEx((unsigned char *)text, 0.015f, y, 1.0f, 0.7f, 0.7f, 0.7f, 2, 0xff, 0xff, 0xff, (int)((active1 ? 0x80 : 0x20) * alpha));
}

/* What belongs to the players: their icons, names, hearts and coins, then the bars and the bricks of the area. */
extern "C" void DrawPlayerHud(int paused) {
    char text[256];
    char score_text[256];
    float y;
    float x;
    float name_y;
    float name_x;
    float score_x;
    float alpha;
    float base_alpha;
    float score_scale;
    float coin_y;
    float multiplier_x;
    float size;
    int raised;
    int draw_alpha;
    int align;
    int frame;
    int visible;
    int model;
    int player;
    int multiplier;
    int story;
    int target_coins;
    int i_obj;
    int r;
    int g;
    int angle;
    GAMEOBJECT *object;
    PLAYER_COIN_PACKET *packet;
    if (Fade == -0.1f && (WORLD->current_level->flags & 0x2) && !(WORLD->current_level->flags & 0x40)) {
        y = (STATSPOSY - STATSPOS2Y) * NU_SIN_LUT_F(statstime * 16384.0f) + STATSPOS2Y;
        raised = WORLD->area_index == 0x1c || WORLD->area_index == 0x1b || SuperStory || MissionMode ? 1 : 0;
        GetMenuID();
        for (player = 0; player < 2; player++) {
            object = Player[player];
            if (!object) {
                continue;
            }
            base_alpha = paused && player != pause_i_pad && object->player_controlled ? 0.5f : 1.0f;
            if (player == 0) {
                align = 2;
                x = -ICONX;
                frame = 0x1c7;
            } else {
                align = 8;
                x = ICONX;
                frame = 0x1c5;
            }
            alpha = (object->player_controlled ? 1.0f : DROPINALPHA) * base_alpha;
            draw_alpha = (int)(alpha * 128.0f);
            drawplayericon_i_panel = player;
            visible = object->player.hud_icon_timer <= 0.0f ||
                              (object->player.hud_icon_timer < 2.0f && NuFmod(object->player.hud_icon_timer, 0.4f) < 0.2f)
                          ? 1
                          : 0;
            if (object->player.takeover_source) {
                model = object->player.takeover_source->id;
            } else {
                model = object->id;
            }
            DrawPlayerIcon(model, x, y, 0.0f, ICONSIZE, frame, alpha, alpha, visible);
            name_x = player == 0 ? -(TAGNAMEXOFFSET + ICONX) : TAGNAMEXOFFSET + ICONX;
            if (object->player_controlled && object->character_data->name_id != -1 &&
                (paused || (object->player.hud_icon_timer > 0.0f && object->player.hud_icon_timer < 2.0f &&
                            NuFmod(object->player.hud_icon_timer, 0.4f) < 0.2f))) {
                int name_alpha;
                name_y = TAGNAMEYOFFSET + y;
                name_alpha = (int)(base_alpha * 128.0f);
                switch (Game.options_save.option_000a) {
                    default:
                        SmartTextEx((unsigned char *)GetCharacterName(-1, object), name_x, name_y, 1.0f, TAGNAMESCALE, TAGNAMESCALE,
                                    TAGNAMESCALE, align | 1, TAGNAMER, TAGNAMEG, TAGNAMEB, TAGNAMESPACE, 2, NULL, 0, name_alpha);
                        break;
                    case 2:
                        SmartTextEx((unsigned char *)GetCharacterName(-1, object), name_x, name_y, 1.0f, TAGNAMESCALE, TAGNAMESCALE,
                                    TAGNAMESCALE, align | 1, TAGNAMER, TAGNAMEG, TAGNAMEB, TAGNAMESPACE_WS * 2.0f, 2, NULL, 0, name_alpha);
                        break;
                    case 1:
                        SmartTextEx((unsigned char *)GetCharacterName(-1, object), name_x, name_y, 1.0f, TAGNAMESCALE, TAGNAMESCALE,
                                    TAGNAMESCALE, align | 1, TAGNAMER, TAGNAMEG, TAGNAMEB, TAGNAMESPACE_WS, 2, NULL, 0, name_alpha);
                        break;
                }
            }
            if (!paused && Fade == -0.1f && object->player_controlled) {
                multiplier = 1;
                if (DoubleScore & (1 << player)) {
                    multiplier = 2;
                }
                if (!BonusArea && WORLD->area_index != 0x1b) {
                    if (ExtrasCheats[12].on) {
                        multiplier *= 2;
                    }
                    if (ExtrasCheats[15].on) {
                        multiplier *= 4;
                    }
                    if (ExtrasCheats[18].on) {
                        multiplier *= 6;
                    }
                    if (ExtrasCheats[21].on) {
                        multiplier *= 8;
                    }
                    if (ExtrasCheats[24].on) {
                        multiplier *= 10;
                    }
                }
                if (multiplier > 1) {
                    sprintf(text, "x%i", multiplier);
                    multiplier_x = player == 0 ? -ICONX : ICONX;
                    Text3DEx((unsigned char *)text, multiplier_x, y - 0.275f, 1.0f, 0.3f, 0.35f, 0.35f, 1, 0xff,
                             DoubleScore & (1 << player) ? 0xff : 0, 0xff, (int)(DoubleScoreAlpha() * 128.0f));
                }
            }
            if (object->player_controlled) {
                if (player == 0) {
                    x = -PANEL_HITPOINTSX;
                } else {
                    x = PANEL_HITPOINTSX;
                }
                name_y = raised ? y : PANEL_HEARTY + y;
                DrawHitPoints(object, x, name_y, HEARTSIZE, 1.0f, align, alpha, 1);
            } else if (!paused && !CUTSTOPGAME) {
                char *prompt;
                angle = (int)((NuFmod(JoinInTime, 1.0f) > 0.333f ? DROPINALPHA : 0.0f) * 128.0f);
                if (player == 0) {
                    x = -DROPINX;
                    prompt = " F1 ";
                } else {
                    x = DROPINX;
                    prompt = " F2 ";
                }
                name_y = raised ? y : PANEL_HEARTY + y;
                SmartTextEx((unsigned char *)prompt, x, name_y, 1.0f, 0.3125f, 0.3125f, 0.3125f, align, 0xff, 0xff, 0xff, 0.375f, 1, NULL,
                            0, angle);
            }
            if (object->player.coin_packet && !raised) {
                Text_MakeScore(object->player.coin_packet->coins, score_text);
                if (player == 0) {
                    score_x = -PANEL_SCOREX;
                    x = -PANEL_COINX;
                } else {
                    score_x = PANEL_SCOREX;
                    x = PANEL_COINX;
                }
                score_scale = size = PANEL_SCORESCALE * object->player.coin_packet->scale;
                coin_y = PANEL_COINY + y;
                r = 0xff;
                g = 0xbf;
                if (BonusArea && object->player.coin_packet->coins >= 900000) {
                    float phase = NuFmod(GlobalTimer.time_elapsed_mod_seconds, 0.25f) * 4.0f;
                    size *= NU_SIN_LUT_F(phase * 65536.0f) * 0.125f + 1.0f;
                    if (menu_flash) {
                        r = 0xbf;
                        g = 0x8f;
                    }
                }
                Text3DEx((unsigned char *)score_text, score_x, coin_y, 1.0f, score_scale, size, score_scale, align, r, g, 0, draw_alpha);
                packet = object->player.coin_packet;
                i_obj = packet->i_obj;
                if (i_obj >= 0x1d9 && i_obj <= 0x1dc) {
                    i_obj -= 4;
                } else if (i_obj >= 0x1e1 && i_obj <= 0x1e4) {
                    i_obj -= 4;
                } else if (i_obj >= 0x1e9 && i_obj <= 0x1ec) {
                    i_obj -= 4;
                } else if (i_obj >= 0x1f5 && i_obj <= 0x1f8) {
                    i_obj += 4;
                }
                if (WORLD->level_objects[i_obj].active) {
                    score_scale = PANEL_COINSCALE * packet->scale;
                    DrawPanel3DObject(x, coin_y, 1.0f, score_scale, score_scale, score_scale, 0, 0, 0, &WORLD->level_objects[i_obj].special,
                                      0, alpha);
                }
            }
        }
        if (WORLD->area) {
            story = GAMEDEMO ? 0 : FreePlay;
            if (!SuperStory && !WORLD->area->save->buildup_done[story] && !MissionMode) {
                target_coins = WORLD->area->buildup_target[story];
                if (target_coins > 0) {
                    y = (STATSPOSY - STATSPOS2Y) * NU_SIN_LUT_F(builduptime * 16384.0f) + STATSPOS2Y;
                    coin_y = PANEL_COINY + y;
                    DrawBuildUpBar(0.0f, coin_y, BuildUpDone ? target_coins : BuildUpTotal, target_coins, 1.0f, BuildUpScale);
                }
            }
        }
        if (DoubleScoreTime > 0.0f && !MissionMode) {
            DrawInDoubleScoreZone(DoubleScoreTime);
        }
        if (WORLD->area && (WORLD->area->flags & 0x10) && !MenuInMemoryCard() && !SuperStory && !MissionMode) {
            DrawMiniKitCount(minikittime, MiniKitScale, drawn_minipieces, 10);
        }
        if (WORLD->area && WORLD->area->cheat_index != -1 && !MenuInMemoryCard() && !SuperStory && WORLD->level_objects[0x1f2].active &&
            !MissionMode && (AreaRedBrick == 2 || Game.area_save[WORLD->area_index].red_brick_collected) && redbrickslidetime > 0.0f) {
            float sine = NU_SIN_LUT_F(redbrickslidetime * 16384.0f);
            float brick_x = (REDBRICKPOSX - REDBRICKPOS2X) * sine + REDBRICKPOS2X;
            y = ((WORLD->area->flags & 0x10 ? REDBRICKPOSY : (KITPOSY + REDBRICKPOSY) * 0.5f) - REDBRICKPOS2Y) * sine + REDBRICKPOS2Y;
            angle = (int)((NuFmod(GlobalTimer.time_elapsed, 4.0f) * 0.25f) * 65536.0f + 5461.0f);
            float brick_size = PANEL_REDBRICKSCALE * RedBrickScale;
            DrawPanel3DObjectNoAlpha(brick_x, y, 1.0f, brick_size, brick_size, brick_size, (int)(NU_SIN_LUT(angle * 2) * 1820.0f), angle, 0,
                                     &WORLD->level_objects[0x1f2].special, 2);
        }
        if (BonusArea && WORLD->area_index != 0x1b) {
            DrawBonusScore(y, Player[0] && Player[0]->player_controlled ? 1 : 0, Player[1] && Player[1]->player_controlled ? 1 : 0, 1.0f);
        }
        if (WORLD->area_index == 0x1c && goldbricktime > 0.0f) {
            Map_DrawImportantBrick(0x1f3, 0.0f, (-STATSPOSY - -STATSPOS2Y) * NU_SIN_LUT_F(goldbricktime * 16384.0f) - STATSPOS2Y, 1.0f,
                                   Game.gold_bricks, GOLDBRICKPOINTS);
        }
    }
}

extern "C" void ResetPanelPositions(void) {
    statstime = 0.0f;
    miniscaletime = 0.0f;
    DrawMiniKitTime = 0.0f;
    MiniKitScale = 1.0f;
    redbrickslidetime = 0.0f;
    DrawRedBrickTime = 0.0f;
    RedBrickScale = 1.0f;
    DrawBuildUpTime = 0.0f;
    builduptime = 0.0f;
    BuildUpScale = 1.0f;
    DrawCoinTotalTime = 0.0f;
    cointotaltime = 0.0f;
    CoinTotalScale = 1.0f;
    goldbricktime = 0.0f;
}

extern "C" void DrawBossHitPoints(GAMEOBJECT *object) {
    float alpha;
    if (Fade == -0.1f) {
        alpha = statstime;
        DrawPlayerIcon(object->id, 0.0f, BOSSICONY, 0.0f, BOSSICONSIZE, 0x1c9, alpha, alpha, 1);
        DrawHitPoints(object, 0.0f, BOSSHEARTY, BOSSHEARTSIZE, 1.0f, 0, alpha, 1);
    }
    drawhitpoints_2rows = 0;
}

extern "C" void DrawMeleeTargetsRows(i16 *models, int unused, float *alphas, int count) {
    int number[3];
    int row;
    int i;
    int j;
    float size;
    float dx;
    float dy;
    float x;
    float y;
    if (Fade == -0.1f && count > 0) {
        memset(number, 0, sizeof(number));
        row = 0;
        for (j = 0; j < count; j++) {
            if (models[j] == -1) {
                row++;
            } else {
                number[row]++;
            }
        }
        row = 0;
        size = BOSSICONSIZE * MELEEICONSCALE;
        dx = MELEEICONDX * MELEEICONSCALE;
        dy = MELEEICONDY * MELEEICONSCALE;
        x = -((number[0] - 1) * dx * 0.5f);
        y = MELEEICONY - dy;
        for (i = 0; i < count; i++) {
            if (models[i] == -1) {
                i++;
                row++;
                y += dy;
                x = -(number[row] * dx * 0.5f);
                if (!((number[row] - number[row - 1] % 2 + row) & 1)) {
                    x += dx * 0.5f;
                }
            }
            DrawPlayerIcon(models[i], x, y, 0.0f, size, 0x1c9, alphas[i], alphas[i], 1);
            x += dx;
        }
    }
}

extern "C" void DrawMeleeTargetsNumber(i16 *models, char *counts, int number, char reset) {
    char text[4];
    float size;
    float dx;
    float dy;
    float text_dy;
    float x;
    float y;
    float colour;
    float target;
    float alpha;
    int r;
    int g;
    int i;
    if (number > 0 && number <= 4) {
        if (reset) {
            memset(meleeTarg_localCount, 0, sizeof(meleeTarg_localCount));
            memset(meleeTarg_flashTime, 0, sizeof(meleeTarg_flashTime));
            memset(meleeTarg_scaleSize, 0, sizeof(meleeTarg_scaleSize));
            memset(meleeTarg_alpha, 0, sizeof(meleeTarg_alpha));
            // NOLINTNEXTLINE(clang-diagnostic-fortify-source): the game clears 16 bytes of this array of 4
            memset(meleeTarg_maxCount, 0, 16);
            for (i = 0; i < number; i++) {
                meleeTarg_maxCount[i] = meleeTarg_localCount[i] = counts[i];
                meleeTarg_scaleSize[i] = 0.5f;
                meleeTarg_alpha[i] = 1.0f;
            }
        } else if (Fade == -0.1f) {
            size = BOSSICONSIZE * MELEEICONSCALE;
            dx = MELEEICONDX * MELEEICONSCALE * 2.0f;
            dy = MELEEICONDY * MELEEICONSCALE;
            text_dy = dy * 1.01f;
            x = -((number - 1) * dx * 0.5f);
            y = 0.55f - dy * 0.6f;
            for (i = 0; i < number; i++) {
                sprintf(text, "%i", meleeTarg_localCount[i]);
                if ((unsigned char)counts[i] != meleeTarg_localCount[i] && meleeTarg_flashTime[i] == 0.0f) {
                    meleeTarg_flashTime[i] = 0.01f;
                }
                if (meleeTarg_flashTime[i] != 0.0f) {
                    meleeTarg_flashTime[i] += FRAMETIME;
                    if (meleeTarg_flashTime[i] < 0.375f) {
                        colour = meleeTarg_flashTime[i] * (1.0f / 0.375f);
                        colour *= 255.0f;
                        g = (int)colour;
                        r = (int)(255.0f - colour);
                        meleeTarg_scaleSize[i] = SeekLinearF(meleeTarg_scaleSize[i], 0.0f, 0.1f);
                    } else if (meleeTarg_flashTime[i] < 0.625f) {
                        g = 0xff;
                        r = 0;
                        meleeTarg_localCount[i] = counts[i];
                    } else if (meleeTarg_flashTime[i] < 1.0f) {
                        colour = (meleeTarg_flashTime[i] - 0.5f) * 2.0f;
                        colour *= 255.0f;
                        g = (int)(255.0f - colour);
                        r = (int)colour;
                        meleeTarg_scaleSize[i] = SeekLinearF(meleeTarg_scaleSize[i], 0.5f, 0.1f);
                    } else {
                        g = 0;
                        r = 0xff;
                        meleeTarg_flashTime[i] = 0.0f;
                        meleeTarg_scaleSize[i] = SeekLinearF(meleeTarg_scaleSize[i], 0.5f, 0.1f);
                    }
                } else {
                    g = 0;
                    r = 0xff;
                }
                if (meleeTarg_localCount[i] > 0) {
                    Text3D(text, x, y + text_dy, 0.0f, meleeTarg_scaleSize[i], meleeTarg_scaleSize[i], meleeTarg_scaleSize[i], 0, r, g, 0);
                }
                target = (float)meleeTarg_localCount[i] / meleeTarg_maxCount[i] * 2.0f;
                alpha = SeekLinearF(meleeTarg_alpha[i], target, 0.005f);
                meleeTarg_alpha[i] = alpha;
                DrawPlayerIcon(models[i], x, y, 0.0f, size, 0x1c9, alpha, alpha, 1);
                x += dx;
            }
        }
    }
}

extern "C" void InitPanel(int mode) {
    float width;
    float height;
    float ratio;
    switch (mode) {
        case 1:
            width = WS_SCRDIVX;
            height = WS_SCRDIVY;
            break;
        case 2:
            width = 700.0f;
            height = 410.0f;
            break;
        default:
            width = 640.0f;
            height = 448.0f;
            break;
    }
    ratio = 640.0f / width;
    PANEL3DMULX = 640.0f / (ratio * DIVPANEL3DX);
    ratio = 224.0f / height;
    PANEL3DMULY = 224.0f / (ratio * DIVPANEL3DY);
}

#define HINT_DONE(hint) (Game.hints_done[((hint) - HintData) / 32] & 1u << (((hint) - HintData) & 31))
#define SET_HINT_DONE(hint) (Game.hints_done[((hint) - HintData) / 32] |= 1u << (((hint) - HintData) & 31))

HINT HintData[64] = {
    {600, 0, 0, 0, 7.5f, 15.0f, 0.0f},    {601, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {602, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {603, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {604, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {605, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {606, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {607, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {608, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {609, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {610, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {611, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {612, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {613, 1, 0, 0, 10.0f, 3.0f, 0.0f},
    {614, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {615, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {616, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {617, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {618, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {619, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {620, 0, 0, 0, 0.0f, 0.0f, 0.0f},     {621, 1, 0, 0, 10.0f, 3.0f, 0.0f},
    {622, 1, 0, 0, 20.0f, 3.0f, 0.0f},    {623, 0, 0, 0, 7.5f, 0.0f, 0.0f},
    {624, 0, 0, 0, 7.5f, 0.0f, 0.0f},     {625, 0, 0, 0, 7.5f, 0.0f, 0.0f},
    {626, 0, 0, 0, 0.0f, 0.0f, 0.0f},     {627, 0, 0, 0, 0.0f, 0.0f, 0.0f},
    {628, 0, 0, 0, 0.0f, 0.0f, 0.0f},     {630, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {631, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {632, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {633, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {634, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {635, 0, 0, 100, 10.0f, 3.0f, 0.0f},  {636, 0, 0, 100, 10.0f, 3.0f, 0.0f},
    {637, 0, 0, 100, 10.0f, 3.0f, 0.0f},  {638, 0, 0, 100, 10.0f, 3.0f, 0.0f},
    {639, 0, 0, 100, 10.0f, 3.0f, 0.0f},  {640, 0, 0, 100, 10.0f, 3.0f, 0.0f},
    {641, 0, 0, 100, 10.0f, 3.0f, 0.0f},  {642, 0, 0, 100, 10.0f, 3.0f, 0.0f},
    {643, 0, 0, 1000, 10.0f, 3.0f, 0.0f}, {644, 0, 0, 0, 0.0f, 0.0f, 0.0f},
    {645, 0, 0, 0, 0.0f, 0.0f, 0.0f},     {646, 0, 0, 0, 0.0f, 0.0f, 0.0f},
    {647, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {648, 0, 0, 0, 10.0f, 4.0f, 0.0f},
    {649, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {650, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {651, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {652, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {653, 0, 0, 0, 5.0f, 10.0f, 0.0f},    {654, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {655, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {656, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {657, 0, 0, 0, 10.0f, 4.0f, 0.0f},    {658, 0, 0, 0, 10.0f, 4.0f, 0.0f},
    {659, 0, 0, 0, 10.0f, 4.0f, 0.0f},    {696, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {697, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {-1},
};
float HINTY = -0.7f;
float HINTMESSAGEX = 0.09f;
float HINTMESSAGESCALE = 0.5f;
float HINTICONSCALE = 0.5f;
unsigned char HintRGB[5][3] = {{255, 0, 0}, {0, 255, 0}, {0, 127, 255}, {127, 0, 255}, {255, 255, 0}};
int i_hintrgb = 2;
int g_unk0064dc2c = 2;
HINT *Hint;
static HINT *g_unk0066ac8c;
static HINT *g_unk0066ac90;
static HINT *g_unk0066ac94;
static HINT *g_unk0066ac98;
static HINT *g_unk0066ac9c;
static HINT *g_unk0066aca0;
static HINT *g_unk0066aca4;
static HINT *g_unk0066aca8;
static HINT *g_unk0066acac;
static HINT *g_unk0066acb0;
static HINT *g_unk0066acb4;
static HINT *g_unk0066acb8;
static HINT *g_unk0066acbc;
static HINT *g_unk0066acc0;
static HINT *g_unk0066acc4;
static HINT *g_unk0066acc8;
static HINT *g_unk0066accc;
static HINT *g_unk0066acd0;
static HINT *g_unk0066acd4;
static HINT *g_unk0066acd8;
static HINT *g_unk0066acdc;
static HINT *g_unk0066ace0;
static HINT *g_unk0066acf0;
static HINT *g_unk0066acf4;
static HINT *g_unk0066acf8;
static HINT *g_unk0066acfc;
float HintAlpha;

extern "C" HINT *FindHint(int id) {
    HINT *hint;

    for (hint = HintData; hint->id != -1; hint++) {
        if (hint->id == id) {
            return hint;
        }
    }
    return NULL;
}

extern "C" void ClearHintsAndDoneFlags(void) {
    int i;

    Done_AnyToggle = 0;
    Done_AnyBuildIt = 0;
    Done_AnyForce = 0;
    Done_AnyVehicleTakeOver = 0;
    Done_AnyBeastTakeOver = 0;
    Done_ATATTakeOver = 0;
    Done_AnyGrabberTakeOver = 0;
    Done_AnyGetOut = 0;
    Done_AnyGrab = 0;
    Done_AnyDroidPanel = 0;
    Done_AnyBHDroidPanel = 0;
    Done_AnyStormTrooperPanel = 0;
    Done_AnyBountyHunterPanel = 0;
    Done_AnyZipUp = 0;
    Done_AnyTag = 0;
    Done_FirstTag = 0;
    Done_AnyPush = 0;
    Done_YodaTakeOver = 0;
    Done_AnyTowCable = 0;
    Done_AnyTeleport = 0;
    Done_AnyLever = 0;
    Done_AnyTorpedo = 0;
    Done_AnyBHHatThrow = 0;
    for (i = 0; i < 64; i++) {
        HintData[i].flags &= ~2;
    }
}

extern "C" int CurrentHintId(void) {
    if (Hint != NULL) {
        return Hint->id;
    }
    return -1;
}

extern "C" float CurrentHintAlpha(void) {
    float alpha;
    float start;

    if (Hint == NULL) {
        return 0.0f;
    }
    alpha = 1.0f;
    if (Hint->duration > 0.0f) {
        start = Hint->duration - 0.5f;
        if (HintTime >= start) {
            alpha = 1.0f - (HintTime - start) / (Hint->duration - start);
            if (alpha <= 0.0f) {
                alpha = 0.0f;
            }
        }
    }
    return alpha * HintAlpha;
}

extern "C" void ResetHints(void) {
    HINT *hint;

    for (hint = HintData; hint->id != -1; hint++) {
        hint->wait = 0.0f;
    }
    i_hintrgb = 2;
    HintAlpha = 0.0f;
    HintTime = 0.0f;
    Hint = NULL;
}

extern "C" int HintAvailable(int id) {
    HINT *hint;
    int i;

    if (Hint != NULL && Hint->id == id) {
        return 0;
    }
    if (id >= 0 && id < 0x621 && TTab[id] != NULL) {
        hint = FindHint(id);
        if (hint != NULL) {
            i = hint - HintData;
            if (!(Game.hints_done[i / 32] & 1 << (i & 31)) && !(hint->wait > 0.0f)) {
                return 1;
            }
        }
    }
    return 0;
}

extern "C" int HintComplete(int id) {
    HINT *hint;
    int i;

    if (id >= 0 && id < 0x621 && TTab[id] != NULL) {
        hint = FindHint(id);
        if (hint != NULL) {
            i = hint - HintData;
            if (Game.hints_done[i / 32] & 1 << (i & 31)) {
                return 1;
            }
        }
    }
    return 0;
}

extern "C" void SetHintComplete(int id) {
    HINT *hint = FindHint(id);
    int i;

    if (hint != NULL) {
        i = hint - HintData;
        Game.hints_done[i / 32] |= 1 << (i & 31);
    }
}

extern "C" void SetHint(int id, int force) {
    HINT *hint;
    int i;
    int colour;

    if (Hint != NULL && Hint->id == id) {
        return;
    }
    if (id >= 0 && id < 0x621 && TTab[id] != NULL) {
        hint = FindHint(id);
        if (hint != NULL) {
            i = hint - HintData;
            if (force || (!(Game.hints_done[i / 32] & 1 << (i & 31)) && !(hint->wait > 0.0f))) {
                Hint = hint;
                HintTime = 0.0f;
                HintAlpha = 0.0f;
                if (!force && hint->flags & 1) {
                    Game.hints_done[i / 32] |= 1 << (i & 31);
                }
                do {
                    colour = qrand() / 16384;
                } while (colour == i_hintrgb);
                i_hintrgb = colour;
                Hint->wait = Hint->repeat_delay;
            }
        }
    } else {
        Hint = NULL;
    }
}

extern "C" void CancelHint(void) {
    float start;

    if (Hint != NULL) {
        if (Hint->duration != 0.0f) {
            start = Hint->duration - 0.5f;
            if (HintTime < start) {
                HintTime = start;
            }
        }
        Hint->wait = 0.0f;
    }
}

extern "C" void UpdateHints(void) {
    HINT *hint;
    GAMEOBJECT *object;
    int mission;
    int vehicle;
    int beast;
    int grabber;
    int found;
    int i;
    int count;
    int characters;

    if (g_unk0066acc8 == NULL || g_unk0066accc == NULL) {
        Done_AnyTag = 0;
    }
    if (g_unk0066acc8 == NULL) {
        Done_FirstTag = 0;
    }
    if (g_unk0066accc == NULL) {
        Done_AnyTag = 0;
    }
    if (CUTSTOPGAME == 0 && MiniCutCam != 1 && MiniCutCam != 2 && MiniCutCam != 3 && SuperStory == 0 && BonusArea == 0 && WORLD != NULL &&
        WORLD->area_index != 27 && WORLD->area != NULL && !(WORLD->area->flags & 4) &&
        (WORLD->level_idx != 0xb0 || (g_unk037063d4 == -1 && g_unk03706408 == -1 && g_unk037063f0 == -1 && g_unk037063e8 == -1)) &&
        GetMenuID() == -1 && Fade == -0.1f) {
        mission = 0;
        if (Hint == NULL && MissionMode != 0 && (g_unk0066acb0 != NULL || (g_unk0066acb0 = FindHint(697)) != NULL) &&
            !HINT_DONE(g_unk0066acb0)) {
            if (Done_AnyBHDroidPanel != 0) {
                SET_HINT_DONE(g_unk0066acb0);
            } else if (g_unk037060b4 != 0) {
                SetHint(g_unk0066acb0->id, 0);
            }
        }
        if (MissionMode != 0) {
            mission++;
        }
        if (Hint == NULL && mission == 0 && WORLD->level_idx == 0xb0) {
            g_unk0064dc2c = 2;
            if ((NewGoldBrickHint[2] != NULL || (NewGoldBrickHint[2] = FindHint(659)) != NULL) && g_unk0066a890 != 0) {
                SetHint(NewGoldBrickHint[2]->id, 0);
                g_unk0066a890 = 0;
            }
        }
        if (Hint == NULL && WORLD->level_idx == 0x8c && (g_unk0066acfc != NULL || (g_unk0066acfc = FindHint(647)) != NULL) &&
            !HINT_DONE(g_unk0066acfc)) {
            if (g_unk037007e4 != 0) {
                SET_HINT_DONE(g_unk0066acfc);
            } else if (SpeedersDroppedBack()) {
                SetHint(g_unk0066acfc->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (g_unk0066ac94 != NULL || (g_unk0066ac94 = FindHint(601)) != NULL) &&
            !HINT_DONE(g_unk0066ac94)) {
            if (Done_AnyForce != 0) {
                SET_HINT_DONE(g_unk0066ac94);
            } else {
                found = 0;
                i = 0;
                while (!found && i < 2) {
                    if (Player[i] != NULL && Player[i]->player_controlled && Player[i]->player.glow_alpha > 0.0f &&
                        Player[i]->player.glow_object != NULL && Player[i]->player.glow_kind == 0) {
                        found = 1;
                    } else {
                        i++;
                    }
                }
                if (found) {
                    SetHint(g_unk0066ac94->id, 0);
                }
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (g_unk0066ac90 != NULL || (g_unk0066ac90 = FindHint(604)) != NULL) &&
            !HINT_DONE(g_unk0066ac90)) {
            if (Done_AnyBuildIt != 0) {
                SET_HINT_DONE(g_unk0066ac90);
            } else if (BuildIt_AnyReacting(WORLD) != NULL) {
                SetHint(g_unk0066ac90->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && dagobah_training != 0 && (g_unk0066acd4 != NULL || (g_unk0066acd4 = FindHint(652)) != NULL) &&
            !HINT_DONE(g_unk0066acd4)) {
            if (Done_YodaTakeOver != 0) {
                SET_HINT_DONE(g_unk0066acd4);
            } else {
                SetHint(g_unk0066acd4->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0) {
            if (g_unk0066ac98 == NULL) {
                g_unk0066ac98 = FindHint(605);
            }
            if (g_unk0066ac9c == NULL) {
                g_unk0066ac9c = FindHint(611);
            }
            if (g_unk0066aca0 == NULL) {
                g_unk0066aca0 = FindHint(650);
            }
            vehicle = g_unk0066ac98 != NULL && !HINT_DONE(g_unk0066ac98);
            beast = g_unk0066ac9c != NULL && !HINT_DONE(g_unk0066ac9c);
            grabber = g_unk0066aca0 != NULL && !HINT_DONE(g_unk0066aca0);
            if (vehicle || beast || grabber) {
                if (vehicle && Done_AnyVehicleTakeOver != 0) {
                    SET_HINT_DONE(g_unk0066ac98);
                } else if (beast && Done_AnyBeastTakeOver != 0) {
                    SET_HINT_DONE(g_unk0066ac9c);
                } else if (grabber && Done_AnyGrabberTakeOver != 0) {
                    SET_HINT_DONE(g_unk0066aca0);
                } else {
                    found = 0;
                    object = Obj;
                    for (int i = 0; found == 0 && i < HIGHGAMEOBJECT; i++, object++) {
                        if (object->flags_1fc_bit_0 && object->character && !object->dead &&
                            (object->id != 42 || WORLD->level_idx != 0x8c) && (object->player.flags_e24 & 0x40)) {
                            if (object->id == 130 || object->id == 159) {
                                if (grabber) {
                                    found = 3;
                                }
                            } else if (object->character_data->move_fn == Move_BEAST) {
                                if (beast) {
                                    found = 2;
                                }
                            } else if (vehicle) {
                                found = 1;
                            }
                        }
                    }
                    if (found == 1) {
                        SetHint(g_unk0066ac98->id, 0);
                    } else if (found == 2) {
                        SetHint(g_unk0066ac9c->id, 0);
                    } else if (found == 3) {
                        SetHint(g_unk0066aca0->id, 0);
                    }
                }
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (WORLD->level_idx != 0x8c || players_cannot_exit_speeder == 0) &&
            (g_unk0066aca4 != NULL || (g_unk0066aca4 = FindHint(606)) != NULL) && !HINT_DONE(g_unk0066aca4)) {
            if (Done_AnyGetOut != 0) {
                SET_HINT_DONE(g_unk0066aca4);
            } else {
                // Exact, but this spelling is a guess: the first player by index here, and a local for the second one below.
                int i = 0;
                if ((Player[i] != NULL && Player[i]->player_controlled && Player[i]->player.takeover_source != NULL &&
                     Player[i]->id != 153) ||
                    (Player[1] != NULL && Player[1]->player_controlled && Player[1]->player.takeover_source != NULL &&
                     Player[1]->id != 153)) {
                    SetHint(g_unk0066aca4->id, 0);
                }
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && WORLD->level_idx != 0x24 && WORLD->level_idx != 0x29 &&
            (g_unk0066aca8 != NULL || (g_unk0066aca8 = FindHint(651)) != NULL) && !HINT_DONE(g_unk0066aca8)) {
            if (Done_AnyGrab != 0) {
                SET_HINT_DONE(g_unk0066aca8);
            } else {
                GAMEOBJECT *second = Player[1];
                if ((Player[0] != NULL && Player[0]->player_controlled && (Player[0]->id == 130 || Player[0]->id == 159)) ||
                    (second != NULL && second->player_controlled && (second->id == 130 || second->id == 159))) {
                    SetHint(g_unk0066aca8->id, 0);
                }
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && Done_FirstTag != 0 &&
            (g_unk0066acac != NULL || (g_unk0066acac = FindHint(607)) != NULL) && !HINT_DONE(g_unk0066acac)) {
            if (Done_AnyDroidPanel != 0) {
                SET_HINT_DONE(g_unk0066acac);
            } else if (g_unk037060b4 != 0) {
                SetHint(g_unk0066acac->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0) {
            if (g_unk0066acb4 == NULL) {
                g_unk0066acb4 = FindHint(608);
            }
            if (g_unk0066acb8 == NULL) {
                g_unk0066acb8 = FindHint(617);
            }
            if (AvailableToPlayer(0, 0, 5, 0)) {
                if (g_unk0066acb4 != NULL && !HINT_DONE(g_unk0066acb4)) {
                    if (Done_AnyStormTrooperPanel != 0) {
                        SET_HINT_DONE(g_unk0066acb4);
                        if (g_unk0066acb8 != NULL) {
                            SET_HINT_DONE(g_unk0066acb8);
                        }
                    } else if (g_unk037060b0 != 0) {
                        SetHint(g_unk0066acb4->id, 0);
                    }
                }
            } else if (g_unk0066acb8 != NULL && !HINT_DONE(g_unk0066acb8) && g_unk037060b0 != 0) {
                SetHint(g_unk0066acb8->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0) {
            if (g_unk0066acbc == NULL) {
                g_unk0066acbc = FindHint(609);
            }
            if (g_unk0066acc0 == NULL) {
                g_unk0066acc0 = FindHint(618);
            }
            if (AvailableToPlayer(0x1000000, -1, 6, 0)) {
                if (g_unk0066acbc != NULL && !HINT_DONE(g_unk0066acbc)) {
                    if (Done_AnyBountyHunterPanel != 0) {
                        SET_HINT_DONE(g_unk0066acbc);
                        if (g_unk0066acc0 != NULL) {
                            SET_HINT_DONE(g_unk0066acc0);
                        }
                    } else if (g_unk037060bc != 0) {
                        SetHint(g_unk0066acbc->id, 0);
                    }
                }
            } else if (g_unk0066acc0 != NULL && !HINT_DONE(g_unk0066acc0) && g_unk037060bc != 0) {
                SetHint(g_unk0066acc0->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && WORLD->level_idx == 0x7e && Game.area_save[18].complete == 0 && LevGizObst[5] != NULL &&
            LevForceObj[5] != NULL && Obstacle_Finished(LevGizObst[5]) && !(LevForceObj[5]->flags & 0x101) &&
            ((player != NULL && NuVecDistSqr(&player->collision_position, &LevForceObj[5]->position, NULL) < 25.0f) ||
             (player2 != NULL && NuVecDistSqr(&player2->collision_position, &LevForceObj[5]->position, NULL) < 25.0f)) &&
            (g_unk0066acf4 != NULL || (g_unk0066acf4 = FindHint(643)) != NULL)) {
            SetHint(g_unk0066acf4->id, 0);
        }
        if (Hint == NULL && mission == 0 && WORLD->area_index == 18 && FreePlay == 0 &&
            ((player != NULL && player->helmet == 6) || (player2 != NULL && player2->helmet == 6)) &&
            (g_unk0066acf8 != NULL || (g_unk0066acf8 = FindHint(696)) != NULL) && !HINT_DONE(g_unk0066acf8)) {
            if (Done_AnyBHHatThrow != 0) {
                SET_HINT_DONE(g_unk0066acf8);
            } else {
                SetHint(g_unk0066acf8->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (g_unk0066acc4 != NULL || (g_unk0066acc4 = FindHint(610)) != NULL) &&
            !HINT_DONE(g_unk0066acc4)) {
            if (Done_AnyZipUp != 0) {
                SET_HINT_DONE(g_unk0066acc4);
            } else if (CanDrawZipUpSwirls == 2) {
                SetHint(g_unk0066acc4->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (g_unk0066acd0 != NULL || (g_unk0066acd0 = FindHint(615)) != NULL) &&
            !HINT_DONE(g_unk0066acd0)) {
            if (Done_AnyPush != 0) {
                SET_HINT_DONE(g_unk0066acd0);
            } else {
                found = 0;
                for (i = 0; !found && i < 2; i++) {
                    if (Player[i] != NULL && Player[i]->player_controlled && Player[i]->character_model->action_animations[84] != NULL &&
                        NearestPushBlock(WORLD, &Player[i]->collision_position, 2.0f) != NULL) {
                        found = 1;
                    }
                }
                if (found) {
                    SetHint(g_unk0066acd0->id, 0);
                }
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea != 0 && (g_unk0066acf0 != NULL || (g_unk0066acf0 = FindHint(649)) != NULL) &&
            !HINT_DONE(g_unk0066acf0)) {
            if (Done_AnyTorpedo != 0) {
                SET_HINT_DONE(g_unk0066acf0);
            } else if ((Player[0] != NULL && Player[0]->player.torpedo != NULL && Player[0]->player.torpedo->count > 0) ||
                       (Player[1] != NULL && Player[1]->player.torpedo != NULL && Player[1]->player.torpedo->count > 0)) {
                SetHint(g_unk0066acf0->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea != 0 && (g_unk0066acd8 != NULL || (g_unk0066acd8 = FindHint(654)) != NULL) &&
            !HINT_DONE(g_unk0066acd8)) {
            if (Done_AnyTowCable != 0) {
                SET_HINT_DONE(g_unk0066acd8);
            } else {
                found = 0;
                for (int i = 0; !found && i < 2; i++) {
                    if (Player[i] != NULL && Player[i]->player_controlled && !Player[i]->dead && (Player[i]->player.flags_e24 & 0x4000)) {
                        found = 1;
                    }
                }
                if (found) {
                    SetHint(g_unk0066acd8->id, 0);
                }
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (g_unk0066acdc != NULL || (g_unk0066acdc = FindHint(616)) != NULL) &&
            !HINT_DONE(g_unk0066acdc)) {
            if (Done_AnyTeleport != 0) {
                SET_HINT_DONE(g_unk0066acdc);
            } else if (WORLD->teleport_count > 0) {
                if (AvailableToPlayer(0x40000, -1, -1, 0) &&
                    ((Player[0] != NULL && ((Player[0]->player.flags_e24 & 0x8000) || FindTeleport(Player[0], 1.5625f) != NULL)) ||
                     (Player[1] != NULL && ((Player[1]->player.flags_e24 & 0x8000) || FindTeleport(Player[1], 1.5625f) != NULL)))) {
                    SetHint(g_unk0066acdc->id, 0);
                }
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (g_unk0066ace0 != NULL || (g_unk0066ace0 = FindHint(656)) != NULL) &&
            !HINT_DONE(g_unk0066ace0)) {
            if (Done_AnyLever != 0) {
                SET_HINT_DONE(g_unk0066ace0);
            } else if (g_unk037060b8 != 0) {
                SetHint(g_unk0066ace0->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && WORLD->area_index != 28 && (WORLD->area_index != 0 || g_unk03707768 != 0) &&
            !(player != NULL && player->player_controlled && player->player.takeover_source != NULL) &&
            !(player2 != NULL && player2->player_controlled && player2->player.takeover_source != NULL)) {
            characters = 0;
            count = 0;
            for (i = 0; i < 8; i++) {
                if (Player[i] != NULL) {
                    count++;
                    if (Player[i]->character && Player[i]->player_controlled) {
                        characters++;
                    }
                }
            }
            if (count != 2 || characters != count) {
                if ((g_unk0066acc8 != NULL || (g_unk0066acc8 = FindHint(602)) != NULL) && !HINT_DONE(g_unk0066acc8)) {
                    if (Done_AnyTag != 0) {
                        SET_HINT_DONE(g_unk0066acc8);
                        Done_AnyTag = 0;
                    } else if ((player != NULL && player->player.takeover_source == NULL) ||
                               (player2 != NULL && player2->player.takeover_source == NULL)) {
                        SetHint(g_unk0066acc8->id, 0);
                    }
                }
                if (Hint == NULL && (g_unk0066accc != NULL || (g_unk0066accc = FindHint(603)) != NULL) && !HINT_DONE(g_unk0066accc) &&
                    (g_unk0066acc8 == NULL || HINT_DONE(g_unk0066acc8))) {
                    if (Done_AnyTag != 0) {
                        SET_HINT_DONE(g_unk0066accc);
                    } else if ((player != NULL && player->player.takeover_source == NULL) ||
                               (player2 != NULL && player2->player.takeover_source == NULL)) {
                        SetHint(g_unk0066accc->id, 0);
                    }
                }
            }
        }
        if (Hint == NULL && mission == 0 && FreePlay != 0 &&
            !(player != NULL && player->player_controlled && player->player.takeover_source != NULL) &&
            !(player2 != NULL && player2->player_controlled && player2->player.takeover_source != NULL) &&
            (g_unk0066ac8c != NULL || (g_unk0066ac8c = FindHint(600)) != NULL) && !HINT_DONE(g_unk0066ac8c)) {
            if (Done_AnyToggle != 0) {
                SET_HINT_DONE(g_unk0066ac8c);
            } else {
                SetHint(g_unk0066ac8c->id, 0);
            }
        }
    }
    UpdateMiniHint();
    for (hint = HintData; hint->id != -1; hint++) {
        if (Hint != hint && hint->wait > 0.0f) {
            hint->wait -= FRAMETIME;
        }
    }
    HintAlpha = SeekLinearF(HintAlpha, minikittime > 0.0f ? 0.0f : 1.0f, FRAMETIME * 3.0f);
    if (Hint != NULL) {
        HintTime += FRAMETIME;
        if (Hint->duration > 0.0f && HintTime >= Hint->duration) {
            Hint = NULL;
        }
    }
}

extern "C" void ExpandHintMessage(char *input, char *output) {
    char token[256];
    char expanded[64];
    char *character;
    int length;

    *output = '\0';
    while (*input != '\0') {
        if (*input == '[') {
            token[0] = *input;
            length = 1;
            while (input[length] != '\0' && input[length] != ']') {
                token[length] = input[length];
                length++;
            }
            if (input[length] != '\0') {
                token[length++] = ']';
                token[length] = '\0';
                length = NuStrLen(token);
                if (length > 0 && ExpandButtonString(token, expanded) != 0) {
                    for (character = expanded; *character != '\0'; character++) {
                        *output = *character;
                        output[1] = '\0';
                        output++;
                    }
                    NuStrCat(output, expanded);
                    input += length;
                    continue;
                }
            }
            *output = *input;
            output[1] = '\0';
            output++;
            input++;
        } else {
            *output = *input;
            output[1] = '\0';
            output++;
            input++;
        }
    }
    *output = '\0';
}

extern "C" void SpeederChase_DrawMeleeTargets(i16 *targets, unsigned char *defeated, int count) {
    float size;
    float dx;
    float alpha;
    float columns;
    float slide;
    float left;
    float right;
    int half;
    int i;

    if (Fade != -0.1f || count <= 0) {
        return;
    }
    alpha = statstime;
    size = BOSSICONSIZE;
    dx = MELEEICONDX;
    slide = SuperStory ? 1.0f : minikittime;
    half = (count + 1) / 2;
    columns = (float)half;
    slide = 1.0f - (NU_SIN_LUT_F(slide * 32768.0f + 16384.0f) + 1.0f) * 0.5f;
    if (count & 1) {
        left = -((MELEEICONDX * 0.5f + 0.4f - columns * 0.05f) * slide);
        right = (0.4f - MELEEICONDX * 0.5f - (columns - 1.0f) * 0.05f) * slide + MELEEICONDX;
    } else {
        slide = (0.4f - columns * 0.05f) * slide;
        left = MELEEICONDX * -0.5f - slide;
        right = MELEEICONDX * 0.5f + slide;
    }
    alpha *= 1.0f - CurrentHintAlpha();
    for (i = 0; i < count; i++) {
        float icon_alpha = (defeated[i] ? 0.25f : 1.0f) * alpha;
        if (i < half) {
            DrawPlayerIcon(targets[i], left, KITPOSY, 0.0f, size, 0x1c9, icon_alpha, icon_alpha, 1);
            left -= dx;
        } else {
            DrawPlayerIcon(targets[i], right, KITPOSY, 0.0f, size, 0x1c9, icon_alpha, icon_alpha, 1);
            right += dx;
        }
    }
}

extern "C" void DrawHint(int max_lines) {
    char text[1024];
    float alpha;
    float icon_x;
    NUVEC position;
    float phase;
    int align;
    int colour;
    int r;
    int g;
    int b;

    if (Hint == NULL || Fade != -0.1f) {
        return;
    }
    alpha = CurrentHintAlpha();
    if (!(alpha > 0.0f)) {
        return;
    }
    if (WORLD->current_level->flags & LEVEL_STATUS) {
        position.x = 0.0f;
        position.y = STATUSHINTY;
        align = 0;
    } else if (WORLD->level_idx == 0xb0 && ((Hint->id >= 0x272 && Hint->id <= 0x274) || (Hint->id >= 0x284 && Hint->id <= 0x286))) {
        position.x = 0.0f;
        position.y = HINTY;
        align = 0;
    } else {
        position.x = -ICONX;
        position.x += HINTMESSAGEX;
        position.y = HINTY;
        align = 2;
    }
    position.z = 1.0f;
    icon_x = -ICONX;
    if (TTab[Hint->id] != NULL) {
        ExpandHintMessage(TTab[Hint->id], text);
        phase = NuFmod(GlobalTimer.time_elapsed_mod_seconds, 0.5f) * 2.0f;
        phase = NU_SIN_LUT_F(phase * 65536.0f) * 0.5f;
        phase += 0.5f;
        if ((NewGoldBrickHint[0] != NULL && Hint->id == NewGoldBrickHint[0]->id) ||
            (NewGoldBrickHint[1] != NULL && Hint->id == NewGoldBrickHint[1]->id) ||
            (NewGoldBrickHint[2] != NULL && Hint->id == NewGoldBrickHint[2]->id)) {
            colour = 4;
        } else {
            colour = i_hintrgb;
        }
        r = (int)(((HintRGB[colour][0] + 255.0f) * 0.5f - HintRGB[colour][0]) * phase + HintRGB[colour][0]);
        g = (int)(((HintRGB[colour][1] + 255.0f) * 0.5f - HintRGB[colour][1]) * phase + HintRGB[colour][1]);
        b = (int)(((HintRGB[colour][2] + 255.0f) * 0.5f - HintRGB[colour][2]) * phase + HintRGB[colour][2]);
        if (max_lines == -1) {
            max_lines = 3;
        }
        if (align == 0) {
            SmartTextEx((unsigned char *)text, position.x, position.y, position.z, HINTMESSAGESCALE, HINTMESSAGESCALE, HINTMESSAGESCALE,
                        align, r, g, b, 1.4f, max_lines, NULL, 0, (int)(alpha * 128.0f));
            icon_x = -(smarttextex_longestwidth * 0.5f) - 0.075f;
        } else {
            SmartTextEx((unsigned char *)text, position.x, position.y, position.z, HINTMESSAGESCALE, HINTMESSAGESCALE, HINTMESSAGESCALE,
                        align, r, g, b, 2.0f - (position.x + 1.0f) - 0.15f, max_lines, NULL, 0, (int)(alpha * 128.0f));
        }
    }
    if (WORLD->level_objects[500].active) {
        icon_x = (icon_x - -1.1f) * NU_SIN_LUT_F(alpha * 16384.0f);
        icon_x += -1.1f;
        DrawPanel3DObjectNoAlpha(icon_x, position.y, position.z, HINTICONSCALE, HINTICONSCALE, HINTICONSCALE, 0,
                                 (int)(65536.0f * (NuFmod(GameTimer.time_elapsed, 2.5f) / 2.5f)), 0, &WORLD->level_objects[500].special, 2);
        if (align == 0) {
            DrawPanel3DObjectNoAlpha(-icon_x, position.y, position.z, HINTICONSCALE, HINTICONSCALE, HINTICONSCALE, 0,
                                     (int)(65536.0f * (NuFmod(GameTimer.time_elapsed, 2.5f) / 2.5f)), 0, &WORLD->level_objects[500].special,
                                     2);
        }
    }
}

extern "C" void DrawPanel(void) {
    char score[128];
    char text[512];
    GAMEOBJECT *target;
    int menu;
    int paused;
    int pad;
    int level;
    unsigned char r;
    unsigned char g;
    float pulse;
    float y;
    float time;
    float distance;
    float distance2;
    menu = GetMenuID();
    SetQFont2D();
    if (g_unk0066ac58 && WORLD->level_objects[6].active) {
        DrawPanel3DObject(NU_SIN_LUT_F(65536.0f * (NuFmod(g_unk036f6070.time_elapsed, 1.1f) / 1.1f)) * 0.01f,
                          NU_COS_LUT_F(65536.0f * (NuFmod(g_unk036f6070.time_elapsed, 0.77f) / 0.77f)) * 0.01f - 0.05f, 1.0f, g_unk0064d600,
                          g_unk0064d600, g_unk0064d600, 0, 0, 0, &WORLD->level_objects[6].special, 0, 1.0f);
    }
    g_unk0066ac58 = 0;
    if (!CUTSTOPGAME) {
        TransformGameMessages();
    }
    if (WORLD->level_idx == 0xb0) {
        NuCameraTransformScreenClip(&g_unk037130a0[0], &g_unk037130c0[0], 1, NULL);
        NuCameraTransformScreenClip(&g_unk037130a0[1], &g_unk037130c0[1], 1, NULL);
    }
    paused = g_unk03706518;
    if (!screendump) {
        paused = Paused;
    }
    if (g_unk0066a390 && !paused && (WORLD->current_level->flags & 2)) {
        return;
    }
    level = waiting_for_level;
    if (level != -1 && g_unk0066a398 && bgGetProcActive()) {
        if (g_unk03707748) {
            sprintf(score, "Aborting ''%s''", LDataList[level].name);
            r = 0xff;
            g = 0;
        } else {
            sprintf(score, "Loading ''%s''", LDataList[level].name);
            r = 0;
            g = 0xff;
        }
        Text3D(score, NU_SIN_LUT_F(65536.0f * (NuFmod(g_unk037078e0.time_elapsed, 0.479f) / 0.479f)) * 0.035f,
               NU_SIN_LUT_F(65536.0f * (NuFmod(g_unk037078e0.time_elapsed, 0.43f) / 0.43f)) * 0.035f - (STATSPOSY + g_unk0064d660), 1.0f,
               0.3f, 0.3f, 0.3f, 0, r, g, 0);
    }
    if (level == -1 || !gone_through_door_to_new_level) {
        pad = -1;
        pulse = NU_SIN_LUT_F(g_unk036f60c8 * 65536.0f) * 0.25f;
        if (Player[0] && Player[0]->player_controlled && NoPad(0, 1) && (!WORLD->current_level || !(WORLD->current_level->flags & 0x20)) &&
            !MenuInCriticalMemoryCard()) {
            pad = 0;
            SmartTextEx((unsigned char *)TTab[750], 0.0f, 0.5f, 1.0f, 0.4f, 0.4f, 0.4f, 0, 0x3f, 0x7f, 0xff, 1.5f, 4, NULL, 0,
                        (int)((pulse + 0.75f) * 128.0f));
        }
        if (Player[1] && Player[1]->player_controlled && NoPad(1, 1) && (!WORLD->current_level || !(WORLD->current_level->flags & 0x20)) &&
            !MenuInCriticalMemoryCard()) {
            pad = 1;
            SmartTextEx((unsigned char *)TTab[818], 0.0f, -0.5f, 1.0f, 0.4f, 0.4f, 0.4f, 0, 0, 0xff, 0, 1.5f, 4, NULL, 0,
                        (int)((0.75f - pulse) * 128.0f));
        }
        if (pad == -1) {
            if (!editor_active) {
                DrawMenu(paused);
            }
            if (WORLD->level_idx == 0xb3 || (WORLD->current_level->flags & 0x40)) {
                goto messages;
            }
            if (BonusWinner != -1) {
                goto end;
            }
            if (menu != 13 && menu != 14 && menu != 15 && !CUTSTOPGAME) {
                if (menu == 10) {
                    if (customise_quit) {
                        DrawPlayerHud(paused);
                    }
                } else if (menu == 11) {
                    if (shop_quit) {
                        DrawPlayerHud(paused);
                    }
                } else if (menu != 12 && menu != 9) {
                    DrawPlayerHud(paused);
                }
                if (WORLD->area_index == 0x1c) {
                    DrawCoinTotal(0);
                } else if (SuperStory && (WORLD->current_level->flags & 0x200)) {
                    DrawCoinTotal(1);
                } else if (BonusArea) {
                    if (WORLD->area_index == 0x1b) {
                        DrawCoinTotal(2);
                        if (DrawCoinTotalY != 2000000.0f) {
                            Text_MakeScore(BonusCoinTarget, score);
                            NuStrCpy(text, "(");
                            NuStrCat(text, score);
                            NuStrCat(text, ")");
                            Text3DEx((unsigned char *)text, 0.0f, SUPERSTORYDY + DrawCoinTotalY, 1.0f, 0.35f, 0.35f, 0.35f, 0, 0xff, 0xff,
                                     0xff, 0x30);
                        }
                    }
                    if (Fade == -0.1f && (WORLD->current_level->flags & 2)) {
                        DrawSuperStoryTime(-((STATSPOSY - STATSPOS2Y) * NU_SIN_LUT_F(statstime * 16384.0f) + STATSPOS2Y),
                                           BonusTimer.time_elapsed, Game.area_save[WORLD->area_index].challenge_time, 0, 1);
                    }
                } else if (MissionMode) {
                    y = (STATSPOSY - STATSPOS2Y) * NU_SIN_LUT_F(statstime * 16384.0f);
                    y += STATSPOS2Y;
                    time = Mission[CurrentMission->index].time - MissionTimer.time_elapsed;
                    if (time < 0.0f) {
                        time = 0.0f;
                    }
                    Text_MakeTime(time, 0, 1, 1, text);
                    Text3D(text, 0.0f, y, 1.0f, 0.6f, 0.6f, 0.6f, 0, 0xff, 0xbf, 0);
                    if (!paused) {
                        target = FindMissionTarget(NULL);
                        if (target && player) {
                            pulse = NU_SIN_LUT_F(65536.0f * (NuFmod(GameTimer.time_elapsed_mod_seconds, 0.5f) / 0.5f)) * 0.2f + 0.8f;
                            distance = NuVecDistSqr(&player->collision_position, &target->collision_position, NULL);
                            if (player2) {
                                distance2 = NuVecDistSqr(&player2->collision_position, &target->collision_position, NULL);
                                if (distance2 < distance) {
                                    distance = distance2;
                                }
                            }
                            distance = NuFsqrt(distance);
                            if (distance > 10.0f) {
                                distance = 10.0f;
                            }
                            pulse = (1.0f - distance * 0.1f) * pulse;
                            DrawPlayerIcon(Mission[CurrentMission->index].find_character, 0.0f, 0.055f - y, 0.0f, 0.25f, 0x1c9, pulse,
                                           pulse, 1);
                        }
                    }
                }
            }
        }
        if (menu != 13 && menu != 14 && menu != 15) {
            if (g_unk0066bed4) {
                sprintf(text, "fps: %d", (int)(1.0f / FRAMETIME));
                Text3D(text, 0.85f, -0.85f, 1.0f, 0.4f, 0.4f, 0.4f, 0xc, 0xff, 0xff, 0xff);
            }
            if (!CUTSTOPGAME && (WORLD->current_level->flags & 2)) {
                DebrisDraw(paused, 4);
                if (pad == -1 && WORLD->current_level->draw_panel) {
                    WORLD->current_level->draw_panel(WORLD);
                }
                if (!paused) {
                    DrawHint(-1);
                messages:
                    DrawGameMessages();
                }
            }
        }
    }
end:
    if (g_unk0063c07c) {
        pNuCam->mtx = g_unk0063c07c->render_mtx;
    }
    NuCameraSet(pNuCam);
}
