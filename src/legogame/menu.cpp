// from saga-pc src/legogame/menu.cpp
extern "C" {
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "nu2api/gamelib/saveload.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
}

#include "legoapi/doors.h"
#include "legoapi/areas.h"
#include "legoapi/audio.h"
#include "legoapi/cheats.h"
#include "legoapi/characters.h"
#include "legoapi/gameobject.h"
#include "legoapi/gamepads.h"
#include "legoapi/levels.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/world.h"
#include "legogame/collection.h"
#include "legogame/game.h"
#include "legogame/oldgame.h"
#include "legogame/hub.h"
#include "legogame/missions.h"
#include "legogame/shop.h"
#include "legogame/status.h"

#include <stdio.h>
#include <string.h>

/* MENUFNINFO.id */
#define MENU_NEW_GAME 2
#define MENU_PAUSE_MAIN 3
#define MENU_OPTIONS 5
#define MENU_EXTRAS 6
#define MENU_CLUES 7
#define MENU_PAUSE_EXIT 8
#define MENU_DEMO_BLURB 10
#define MENU_CREDITS 16
#define MENU_STATUS 17
#define MENU_LOAD 1012
#define MENU_START_NEW_GAME 1021
#define MENU_SAVE 1000

/* The numbers of some levels and areas. */
#define HUB_LEVEL 0xb0
#define TITLES_LEVEL 0xb1
#define CREDITS_LEVEL 0xb2
#define BONUS_AREA 0x1b
#define HUB_AREA 0x1c

extern "C" {
    extern int MenuLoadOccurred;
    extern int startnewgame_initiated;
    extern int startnewgame;
    extern float MENUDY;
    extern int MenuA;
    extern float MenuAlpha;
    void MusicClearAll(void);
    extern int newgame_menudrawoff;
    extern int newgamecam;
    extern float newgamecamtime;
    extern int newgamefade;
    extern float newgamewait;
    extern float newgamealpha;
    extern CHARACTERDATA CDataList[];
    extern GAMESAVE AutoLoadGame;
    extern unsigned char PlayerActive[8];
    extern OLDGAMESAVE Old_Game;
    extern char *characterbuffer_ptr;
    extern int characterbuffer_end;
    extern int new_level_from_menu;
    extern u16 g_unk00641b96;
    extern int pcres;
    extern int NOMUSIC;

    void PlayFMV(int movie, char **a, int *b);
    void NudxInput_MenuInput(int on);
    void api_pc_runconfigmenu(void);
    void MenuCallSystemOptions(int a);
    extern float Fade;
    extern int grab_screen_image;
    extern int pause_rndr_on;
    extern float JoinInTime;
    extern unsigned char LevFlag[16];
    extern float CreditsTime;
    extern float CreditsAlpha;
    extern float CreditsFinishedTime;
    extern float CreditsEndTime;
    extern void *CreditList;
    extern int BonusWinFlag;
    extern int makeplayerlist_freeplay;
    extern int makefreeplaymodellist;
    extern int GameMode;
    extern int shop_quit;
    extern int shop_save_done;
    extern int customise_quit;
    extern int customise_save_done;
    extern int customise_changed;
    extern GAMESAVE TempGame;
    extern GAMESAVE OldCustomiseGame;
    extern unsigned char g_unk0066bcd8[8];
    extern int buttons_store[15];

    int Customise_UpdateMenu(MENU *menu);
    void Customise_MenuDrawPanel(void);
    void DrawCredits(void *list, float time);
    void SoundKillAll(void);
    void CompleteLevel(WORLDINFO *world);
    void loadsaveCallEachFrame(void);
    int NuKeyboard_db(int key);
    void InitPositions(WORLDINFO *world);
}

extern int new_screen_y;
extern int new_screen_x;

extern "C" {
    extern int g_unk03707748; /* set to stop a level that loads */
    extern int g_unk0370e068; /* the players leave the level */
    extern int hub_from_superstory;
    extern int hub_from_mission;
    extern int SuperStoryEpisode;
    extern int apisave_609eb8; /* what a new game needs on the disc, in blocks */
    extern int apisave_617170; /* and what is free */
    extern float g_unk0066a95c;
    extern int opts_sfx_i;
    extern OPTIONSSAVE g_unk03710b24; /* Game.options_save */
    extern int g_unk033ac2d8;
    void DrawGameState(float x, float y, int highlight, int slot);
    void DrawSaveSlots(MENU *menu, float y);
}

extern "C" {
    float g_unk0064c9e4 = 0.5f;
    float DEBUGMENUSCALE = 0.8f;
    float NEWGAMEMENUY = -0.5f;
    int g_unk0064c9f0[15] = {16, 32, 32, 64, 64, 64, 128, 128, 128, 128, 16, 16, 16, 16, 16};
    /* between the save games of a row */
    float g_unk0064ca2c = 0.5f;
    char *g_unk0064ca30 = "PickupCoinB";
    float opts_sfx_wait = 1.5f;
    int supportmenu[5] = {8, 12, 7, 9, 15};
    int enablemenu[5] = {4, 1, 5, 3, 16};
}

void DrawGameState(float x, float y, int highlight, int slot) {
    char text[256];
    char percent[32];
    float dy = MENUDY * 0.75f;
    float scale = MENUTEXTSCALE * 0.75f;
    unsigned char r;
    unsigned char g;
    int points;
    if (slot == -1) {
        NuStrCpy(text, TTab[743]);
    } else {
        sprintf(text, "%s %i", TTab[700], slot + 1);
    }
    if (highlight && menu_flash) {
        r = 0;
        g = 255;
    } else {
        r = 255;
        g = 0;
    }
    Text3DEx((unsigned char *)text, x, y - (dy * 1.5f), 1.0f, scale, scale, scale, 0, r, g, 255, MenuA);
    if (slot != -1 && !saveload_slotused[slot]) {
        if (apisave_617170 >= apisave_609eb8) {
            SmartTextEx((unsigned char *)TTab[753], x, dy * 0.5f + y, 1.0f, scale, scale, scale, 0, 0, 255, 0, 0.45f, 2, NULL, 0, MenuA);
            return;
        } else {
            SmartTextEx((unsigned char *)TTab[847], x, dy * 0.5f + y, 1.0f, scale, scale, scale, 0, 255, 0, 0, 0.45f, 2, NULL, 0, MenuA);
            return;
        }
    }
    points = slot == -1 ? Game.completion_points : saveload_slotcode[slot];
    sprintf(percent, "%.1f%%", (float)(points * 100) / COMPLETIONPOINTS);
    scale *= 1.5f;
    Text3DEx((unsigned char *)percent, x, dy * 0.5f + y, 1.0f, scale, scale, scale, 0, 255, 191, 0, MenuA);
}

static void DrawSaveSlotsImpl(MENU *menu, float y) {
    float dx = g_unk0064ca2c;
    float x = -g_unk0064ca2c;
    float dy = g_unk0066a95c;
    int i;
    y += 0.3f;
    for (i = 0; i < 6; i++) {
        if (i == 3) {
            x = -dx;
            y -= 0.35f;
        }
        DrawGameState(x, y, menu->y == menu->y_min && menu->x == i, i);
        x += dx;
        y += dy;
    }
}

void DrawSaveSlots(MENU *menu, float y) {
    DrawSaveSlotsImpl(menu, y);
}

void NewLevelFromMenu(int level) {
    if (g_unk0370e068 == 0) {
        g_unk03707748 = 1;
        g_unk0370e068 = 1;
    }
    Door_Reset();
    new_level_from_menu = 1;
    new_level = level;
    if (SuperStory != 0 && WORLD->area_index != HUB_AREA) {
        hub_from_superstory = SuperStoryEpisode;
    } else if (MissionMode != 0 && CurrentMission != NULL && level == HUB_LEVEL && WORLD->area_index != HUB_AREA) {
        hub_from_mission = CurrentMission->index;
    }
}

/* The music volume the options give: silent when music is off. */
static __inline void TitlesSetMusicVolume(OPTIONSSAVE *options) {
    float volume;
    if (options->music_enabled == 0) {
        volume = 0.0f;
    } else {
        volume = GameGetMusicVolume(&TempOptions);
    }
    SetMusicVolume(volume);
}

void MenuUpdateOptions(MENU *menu) {
    int sound;
    GameSetSoundVolume(&TempOptions);
    if (WORLD->level_idx == TITLES_LEVEL) {
        TitlesSetMusicVolume(&TempOptions);
    } else {
        GameSetMusicVolume(&TempOptions);
    }
    opts_sfx_wait -= FRAMETIME;
    if (opts_sfx_wait <= 0.0f) {
        opts_sfx_wait += 1.5f;
        opts_sfx_i++;
        if (opts_sfx_i == 1) {
            opts_sfx_i = 0;
        }
    }
    if (menu->CANCEL) {
        BackupMenu();
        menu->sfx = GetSfxId("MenuBack");
    } else if (menu->i == 0) {
        menu->j = TempOptions.master_volume;
        if (menu->LEFT && TempOptions.master_volume > 0) {
            TempOptions.master_volume--;
        } else if (menu->RIGHT && TempOptions.master_volume < 10) {
            TempOptions.master_volume++;
        }
    } else if (menu->i == 1) {
        if (menu->SELECT) {
            TempOptions.music_enabled = TempOptions.music_enabled == 0;
            menu->sfx = GetSfxId("MenuSelect");
        }
    } else if (menu->i == 2) {
        if (menu->SELECT) {
            sound = GetSfxId(memcmp(&TempOptions, &g_unk03710b24, sizeof(TempOptions)) != 0 ? (char *)"MenuSelect" : (char *)"MenuBack");
            g_unk03710b24 = TempOptions;
            g_unk033ac2d8 = (&TempOptions.rumble_1)[pause_i_pad] == 0;
            BackupMenu();
            SfxCheckMusicOnOff();
            menu->sfx = sound;
        }
    }
}

void MenuDrawOptions(MENU *menu) {
    char text[256];
    int changed;
    if (WORLD->level_idx == TITLES_LEVEL) {
        menu->draw_f = 0.9f;
        menu->draw_y = NEWGAMEMENUY - menu->draw_dy * 0.9f;
    } else {
        menu->draw_f = 1.0f;
    }
    sprintf(text, "%s: %i/%i", TTab[848], TempOptions.master_volume, 10);
    dme_sy = menu->draw_f;
    DrawMenuEntryEx(menu, text, MenuA);
    NuStrCpy(text, TTab[734]);
    NuStrCat(text, ": ");
    NuStrCat(text, TempOptions.music_enabled ? TTab[722] : TTab[723]);
    dme_sy = menu->draw_f;
    DrawMenuEntryEx(menu, text, MenuA);
    changed = memcmp(&TempOptions, &Game.options_save, sizeof(TempOptions)) != 0;
    if (menu->y != menu->draw_i && changed && menu_flash != 0) {
        text[0] = '\0';
    } else if (changed) {
        NuStrCpy(text, TTab[725]);
    } else {
        NuStrCpy(text, TTab[727]);
    }
    dme_sy = menu->draw_f;
    DrawMenuEntryEx(menu, text, MenuA);
}

void MenuExitOptions(MENU *menu) {
    RestoreOptions();
}

void MenuUpdateExtras(MENU *menu) {
    if (menu->SELECT) {
        int index = (menu->i + 25) % 26;
        if ((Game.extra_purchased_bits & (1 << index)) && (index != 0 || !Old_Game.missing) &&
            ((!BonusArea && WORLD->area_index != BONUS_AREA) ||
             (index != 12 && index != 15 && index != 18 && index != 21 && index != 24))) {
            if (index == 3) {
                if (ExtrasCheats[3].on == 0) {
                    ExtrasCheats[3].on = 1;
                } else if (ExtrasCheats[3].on == 1) {
                    if (Game.unknown_391) {
                        ExtrasCheats[3].on = 2;
                    } else {
                        ExtrasCheats[3].on = Game.unknown_392 ? 3 : 0;
                    }
                } else if (ExtrasCheats[3].on == 2) {
                    ExtrasCheats[3].on = Game.unknown_392 ? 3 : 0;
                } else {
                    ExtrasCheats[3].on = 0;
                }
            } else {
                ExtrasCheats[index].on = ExtrasCheats[index].on == 0;
            }
            PlaySfx("MenuSelect", NULL);
        } else {
            PlaySfx("MenuNoEntry", NULL);
        }
    } else if (menu->CANCEL) {
        BackupMenu();
        menu->sfx = GetSfxId("MenuBack");
    }
}

void MenuDrawExtras(MENU *menu) {
    char text[256];
    char number[64];
    int i;
    menu->draw_f = DEBUGMENUSCALE;
    menu->draw_y = -menu->y * MENUDY * DEBUGMENUSCALE;
    for (i = 0; i < 26; i++) {
        int index = (i + 25) % 26;
        float alpha;
        float distance;
        if (index >= 7 && !(Game.extra_purchased_bits & (1 << index)) && ExtrasCheats[index].area_index != -1 &&
            !Game.area_save[ExtrasCheats[index].area_index].red_brick_collected) {
            alpha = 0.5f;
            NuStrCpy(text, TTab[80]);
            sprintf(number, " %i: ", index - 6);
            NuStrCat(text, number);
            NuStrCat(text, TTab[58]);
        } else {
            if (Game.extra_purchased_bits & (1 << index)) {
                alpha = 1.0f;
                if (index == 0 && Old_Game.missing) {
                    NuStrCpy(number, TTab[663]);
                } else if (index == 3 && (Game.unknown_391 || Game.unknown_392)) {
                    if (ExtrasCheats[3].on == 0) {
                        NuStrCpy(number, TTab[723]);
                    } else {
                        number[0] = ExtrasCheats[3].on + '0';
                        number[1] = '\0';
                    }
                } else {
                    NuStrCpy(number, ExtrasCheats[index].on ? TTab[722] : TTab[723]);
                }
                if ((BonusArea || WORLD->area_index == BONUS_AREA) &&
                    (index == 12 || index == 15 || index == 18 || index == 21 || index == 24)) {
                    alpha = 0.5f;
                }
            } else {
                alpha = 0.5f;
                if (index == 0 && Old_Game.missing) {
                    NuStrCpy(number, TTab[663]);
                } else {
                    NuStrCpy(number, TTab[88]);
                }
            }
            sprintf(text, "%s: %s", TTab[ExtrasCheats[index].text_id], number);
        }
        dme_sy = menu->draw_f;
        if (index >= 7 || index == 0) {
            dme_rgb = 1;
        }
        if (index == 25 || index == 0) {
            dme_r = 0xbf;
            dme_g = 0;
            dme_b = 0x7f;
        } else {
            dme_r = 0xdf;
            dme_g = 0x3f;
            dme_b = 0;
        }
        distance = NuFabs(menu->draw_y);
        if (distance > 0.2f) {
            if (distance > 0.475f) {
                alpha = 0.0f;
            } else {
                alpha *= 1.0f - (distance - 0.2f) * (1.0f / 0.275f);
            }
        }
        DrawMenuEntryEx(menu, text, MenuA * alpha);
    }
}

void MenuUpdateClues(MENU *menu) {
    if (menu->CANCEL) {
        BackupMenu();
        menu->sfx = GetSfxId("MenuBack");
    }
}

extern "C" {
    /* The characters that a demo's score unlocks, and the scores. */
    extern i16 DemoCoinTriggerID[3];
    extern unsigned int DemoCoinTriggerTotal[3];
    extern int DemoCoinTrigger;
    extern char g_unk005e0f74[];
}

void MenuDrawClues(MENU *menu) {
    char text[20][64];
    char score[64];
    char found[20];
    int i;
    int count;
    float y;
    int red;
    int green;
    int blue;
    if (MenuStopDraw) {
        return;
    }
    for (count = 0; count < 3; count++) {
        if (DemoCoinTrigger > count) {
            int index;
            NuStrCpy(text[count], TTab[CDataList[DemoCoinTriggerID[count]].name_id]);
            NuStrCat(text[count], " ");
            NuStrCat(text[count], TTab[79]);
            index = CollectIndex(&MasterCollection, DemoCoinTriggerID[count]);
            if (index != -1 && MasterCollection.items[index].hint) {
                NuStrCat(text[count], ": ");
                NuStrCat(text[count], MasterCollection.items[index].hint);
            }
            found[count] = 1;
        } else {
            Text_MakeScore(DemoCoinTriggerTotal[count], score);
            sprintf(text[count], "%s %s: %s", TTab[90], TTab[CDataList[DemoCoinTriggerID[count]].name_id], score);
            found[count] = 0;
        }
    }
    y = -((count + 6 - 1) * (-0.0875f * 0.5f));
    for (i = 0; i < count; i++) {
        float alpha;
        float distance;
        if (found[i]) {
            red = 255;
            green = 223;
            blue = 0;
        } else {
            blue = green = red = 127;
        }
        alpha = 1.0f;
        distance = NuFabs(menu->draw_y);
        if (distance > 0.2f) {
            if (distance > 0.475f) {
                alpha = 0.0f;
            } else {
                alpha = 1.0f - (distance - 0.2f) * (1.0f / 0.275f);
            }
        }
        SmartTextEx((unsigned char *)text[i], 0.0f, y, 1.0f, 0.4f, 0.4f, 0.4f, 0, red, green, blue, 1.7f, 1, NULL, 0, MenuA * alpha);
        y -= 0.0875f;
    }
    for (i = 0; i < 6; i++) {
        if (i & 1) {
            green = 127;
            blue = 0;
        } else {
            green = 0;
            blue = 127;
        }
        SmartTextEx((unsigned char *)TTab[92 + i], 0.0f, y, 1.0f, 0.4f, 0.4f, 0.4f, 0, 191, green, blue, 1.7f, 1, NULL, 0, MenuA);
        y -= 0.0875f;
    }
}

void setpcres(void) {
    if (nurndr_pixel_width == 640 && nurndr_pixel_height == 480) {
        pcres = 0;
    } else if (nurndr_pixel_width == 800 && nurndr_pixel_height == 600) {
        pcres = 1;
    } else if (nurndr_pixel_width == 1024 && nurndr_pixel_height == 768) {
        pcres = 2;
    } else if (nurndr_pixel_width == 1280 && nurndr_pixel_height == 1024) {
        pcres = 3;
    } else {
        pcres = 0;
    }
}

void MenuEnterNewGame(MENU *menu) {
    if (MenuLoadOccurred == 0 && startnewgame_initiated == 0 && startnewgame == 0) {
        saveload_autosave = -1;
    }
}

void MenuUpdateNewGame(MENU *menu) {
    int i;
    float volume;
    if (MenuLoadOccurred != 0) {
        MenuLoadOccurred = 0;
        new_level = HUB_LEVEL;
        UsePlayerList = 2;
        SetCollectionFromGameState();
        new_screen_x = Game.options_save.screen_x;
        new_screen_y = Game.options_save.screen_y;
        GameSetSoundVolume(&Game.options_save);
        TitlesSetMusicVolume(&Game.options_save);
        UpdateGameComplete();
        newgamealpha = 0.0f;
        return;
    }
    volume = Game.options_save.music_enabled == 0 ? 0.0f : GameGetMusicVolume(&TempOptions);
    if (newgamefade != 0) {
        if (newgamefade == 1) {
            if (newgamewait > 0.0f) {
                newgamewait -= FRAMETIME;
            } else {
                newgamealpha += FRAMETIME * 2.0f;
                if (newgamealpha > 1.0f) {
                    newgamealpha = 1.0f;
                    newgamefade = 0;
                }
            }
        } else if (newgamewait > 0.0f) {
            volume = 0.0f;
            newgamewait -= FRAMETIME;
            if (newgamewait <= 0.0f) {
                if (NOSOUND == 0) {
                    MusicClearAll();
                    SoundKillAll();
                }
                PlayFMV(0, &characterbuffer_ptr, &characterbuffer_end);
                ResetTimer(&GameTimer, 0.0f);
                menu->menu_time = 0.0f;
                newgamealpha = 0.0f;
                newgamefade = 1;
                newgamewait = 0.5f;
                if (NOSOUND == 0 && NOMUSIC == 0) {
                    PlayMusic(WORLD->current_level->music_index, 1);
                }
            }
        } else if (newgamefade == 2) {
            newgamealpha -= FRAMETIME * 2.0f;
            if (newgamealpha <= 0.0f) {
                newgamealpha = 0.0f;
                newgamewait = 0.1f;
            }
            volume *= newgamealpha;
        }
        SetMusicVolume(volume);
        return;
    }
    SetMusicVolume(volume);
    if (menu->menu_time >= 30.0f) {
        newgamefade = 2;
        return;
    }
    if (AutoLoadGame.header_00 == 0 && GameTimer.time_elapsed >= 3.4f) {
        Game = AutoLoadGame;
        AutoLoadGame.header_00 = 1;
        new_level = HUB_LEVEL;
        newgame_menudrawoff = 1;
        UsePlayerList = 2;
        if (PlayerActive[0] == 0 && PlayerActive[1] == 0) {
            if (GamePad[1].bound_pad->valid && !GamePad[0].bound_pad->valid) {
                PlayerActive[1] = 1;
            } else {
                PlayerActive[0] = 1;
            }
        }
        return;
    }
    if (GameTimer.time_elapsed < 4.0f) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (GamePad[i].input_ready == 0 || !GamePad[i].bound_pad->valid) {
            PlayerActive[i] = 0;
        } else if ((GamePad[i].buttons_held & 0xf8ff) || (GamePad[i].left_held & 0xf000)) {
            PlayerActive[i] = 1;
        }
    }
    startnewgame = 0;
    if (startnewgame_initiated != 0) {
        startnewgame = 1;
        startnewgame_initiated = 0;
    }
    if (menu->SELECT != 0 && startnewgame == 0) {
        menu->sfx = GetSfxId("MenuSelect");
        switch (menu->i) {
            case 0:
                NewMenu(MENU_START_NEW_GAME, -1, -1);
                startnewgame_initiated = 1;
                break;
            case 1:
                NewMenu(MENU_LOAD, -1, -1);
                break;
            case 2:
                NewMenu(MENU_OPTIONS, -1, -1);
                break;
            case 3:
                NudxInput_MenuInput(1);
                api_pc_runconfigmenu();
                NudxInput_MenuInput(-1);
                break;
            case 4:
                setpcres();
                MenuCallSystemOptions(0);
                break;
            case 5:
                NewMenu(26, -1, -1);
                break;
        }
    }
    if (startnewgame != 0) {
        startnewgame = 0;
        NewGame();
        new_level = HUB_LEVEL;
        UsePlayerList = 2;
        newgamecam = 1;
        newgamecamtime = 0.0f;
    }
}

void MenuDrawNewGame(MENU *menu) {
    int alpha = (int)(MenuA * newgamealpha);
    float fade;
    char text[32];
    if (AutoLoadGame.header_00 == 0 && GameTimer.time_elapsed <= 2.9f) {
        if (GameTimer.time_elapsed < 2.4f) {
            fade = 1.0f;
        } else {
            fade = NU_SIN_LUT((int)(((GameTimer.time_elapsed - 2.4f + (GameTimer.time_elapsed - 2.4f)) * 16384.0f) + 16384.0f));
        }
        if (NuFmod(GameTimer.time_elapsed, 0.3f) < 0.2f) {
            SmartTextEx((unsigned char *)TTab[774], 0.0f, -0.5f, 1.0f, 0.5f, 0.5f, 0.5f, 0, 0, 127, 255, 1.7f, 1, NULL, 0,
                        (int)(fade * 128.0f));
        }
        sprintf(text, "%.1f%%", (double)(AutoLoadGame.completion_points * 100) / COMPLETIONPOINTS);
        Text3DEx((unsigned char *)text, 0.0f, -0.65f, 1.0f, 0.7f, 0.7f, 0.7f, 0, 255, 191, 0, (int)(fade * 128.0f));
    }
    if (MenuLoadOccurred != 0 || newgame_menudrawoff != 0) {
        return;
    }
    if (GameTimer.time_elapsed < 3.5f) {
        fade = 0.0f;
    } else if (GameTimer.time_elapsed < 4.0f) {
        fade = NU_SIN_LUT((int)((GameTimer.time_elapsed - 3.5f) * 32768.0f));
    } else {
        fade = 1.0f;
    }
    menu->draw_y = NEWGAMEMENUY - menu->draw_dy;
    alpha = (int)(alpha * fade);
    DrawMenuEntryEx(menu, TTab[701], alpha);
    DrawMenuEntryEx(menu, TTab[757], alpha);
    DrawMenuEntryEx(menu, TTab[712], alpha);
    DrawMenuEntryEx(menu, TTab[911], alpha);
    DrawMenuEntryEx(menu, TTab[912], alpha);
    DrawMenuEntryEx(menu, TTab[910], alpha);
}

void MenuUpdateTitles(MENU *menu) {
    if (menu->item_time >= 30.0f) {
        NuSoundKillAllAudio();
        PlayFMV(0, &characterbuffer_ptr, &characterbuffer_end);
        if (NOSOUND == 0 && NOMUSIC == 0) {
            PlayMusic(WORLD->current_level->music_index, 1);
        }
        menu->item_time = 0.0f;
        menu->menu_time = 0.0f;
        ResetTimer(&GameTimer, 0.0f);
    }
    if (!(GameTimer.time_elapsed < 3.0f)) {
        if (GAMEDEMO != 0) {
            if (menu->SELECT) {
                menu->sfx = GetSfxId("MenuSelect");
                switch (menu->i) {
                    case 0:
                        if (GAMEDEMO == 1) {
                            new_level = 19;
                            NextArea_FreePlay = 0;
                            FreePlay = 0;
                        } else {
                            new_level = 20;
                            NextArea_FreePlay = 1;
                            FreePlay = 1;
                            new_level_from_menu = 1;
                            CollectAllCharacters(0, MasterCollection.count);
                            ReCalculateCompletionPoints();
                        }
                        break;
                    case 1:
                        NudxInput_MenuInput(1);
                        api_pc_runconfigmenu();
                        NudxInput_MenuInput(-1);
                        break;
                    case 2:
                        NudxInput_MenuInput(1);
                        MenuCallSystemOptions(0);
                        NudxInput_MenuInput(-1);
                        break;
                    case 3:
                        NewMenu(26, -1, -1);
                        break;
                }
            }
        } else if (menu->START) {
            new_level = HUB_LEVEL;
            PlaySfx("MenuSelect", NULL);
        }
    }
}

void MenuDrawTitles(MENU *menu) {
    if (GAMEDEMO != 0) {
        float fade;
        int alpha;
        if (GameTimer.time_elapsed < 2.5f) {
            fade = 0.0f;
        } else if (GameTimer.time_elapsed < 3.0f) {
            fade = NU_SIN_LUT((int)((GameTimer.time_elapsed - 2.5f) * 32768.0f));
        } else {
            fade = 1.0f;
        }
        alpha = (int)(MenuAlpha * fade * 128.0f);
        menu->draw_y = -0.5f - menu->draw_dy;
        DrawMenuEntryEx(menu, GAMEDEMO == 1 ? TTab[833] : TTab[824], alpha);
        DrawMenuEntryEx(menu, TTab[911], alpha);
        DrawMenuEntryEx(menu, TTab[912], alpha);
        DrawMenuEntryEx(menu, TTab[910], alpha);
    } else if (GameTimer.time_elapsed >= 3.0f && GameTimer.time_elapsed_mod_seconds < 0.666f) {
        Text3D(TTab[746], 0.0f, -0.65f, 1.0f, MENUTEXTSCALE, MENUTEXTSCALE, MENUTEXTSCALE, 0, 255, 255, 255);
    }
}

void MenuUpdateDemoBlurb(MENU *menu) {
    if (menu->menu_time >= 10.0f || (GamePad[0].buttons_pressed & 0x8ff) || (GamePad[1].buttons_pressed & 0x8ff)) {
        NewGame();
        GAMEDEMO = 1;
        new_level = 19;
        NextArea_FreePlay = 0;
        FreePlay = 0;
    }
}

void MenuDrawDemoBlurb(MENU *menu) {
    float y[3] = {0.7f, -0.3f, -0.7f};
    int id[3] = {45, 47, 48};
    int colour[3][3] = {{0, 255, 0}, {0, 255, 0}, {0, 127, 255}};
    char text[256];
    char score[64];
    int i;

    float pulse = (NU_SIN_LUT((int)((NuFmod(GlobalTimer.time_elapsed_mod_seconds, 0.5f) * 2.0f) * 65536.0f)) * 0.5f) + 0.5f;
    for (i = 0; i < 3; i++) {
        int red;
        int green;
        int blue;
        float level;
        level = (float)colour[i][0];
        red = (int)(((level + 255.0f) * 0.5f - level) * pulse + level);
        level = (float)colour[i][1];
        green = (int)(((level + 255.0f) * 0.5f - level) * pulse + level);
        level = (float)colour[i][2];
        blue = (int)(((level + 255.0f) * 0.5f - level) * pulse + level);
        SmartTextEx((unsigned char *)TTab[id[i]], 0.0f, y[i], 1.0f, 0.5f, 0.5f, 0.5f, 0, red, green, blue, 1.7f, 3, NULL, 0, MenuA);
    }
    y[0] = 0.35000002f;
    for (i = 0; i < 3; i++) {
        Text_MakeScore(DemoCoinTriggerTotal[i], score);
        sprintf(text, TTab[46], TTab[CDataList[DemoCoinTriggerID[i]].name_id], score);
        SmartTextEx((unsigned char *)text, 0.0f, y[0], 1.0f, 0.5f, 0.5f, 0.5f, 0, 255, 255, 255, 1.7f, 1, NULL, 0, MenuA);
        y[0] -= 0.15f;
    }
}

extern struct HWND__ *pc_hwnd;

extern "C" {
    /* The size and the refresh rate of the screen, now and as the video menu wants them. */
    extern int oldwidth;
    extern int oldheight;
    extern int oldrate;
    extern int newwidth;
    extern int newheight;
    extern int newrate;
    extern int numrefresh;
    extern int refresh[];
    /* When the screen changed (getsysticks_c). */
    extern int pcmenutime;
    /* The features of the graphics menus: what each needs, what it switches, its texts off and on, and those shown. */
    extern char *(*menunames)[2];
    extern int gfxsettings[16];
    extern int skipgfx;

    int PCGetHwFeature(int feature);
    void Set_global_RenderSetting(int feature, int on);
    int PCDisplayGetField188(void);
    int PCGetRefreshRates(int width, int height, int *rates);
    int PCPickClosestValue(int unused, int *values, int count);
    void PCSetVideoMode(int width, int height, int refresh, int windowed);
    int NudxFw_IsFullscreen(void);
    int getsysticks_c(void);
    int getelapsedticks_c(int start);
    void pc_saveconfig(void);
    void pc_storescreendata(int width, int height, int refresh);
    __declspec(dllimport) int __stdcall SendMessageA(struct HWND__ *window, unsigned int message, unsigned int wparam, int lparam);
}

int Count_Global_RenderSettings(void) {
    int count = 0;
    if (PCGetHwFeature(4) == 1) {
        count++;
    }
    if (PCGetHwFeature(1) == 1) {
        count++;
    }
    if (PCGetHwFeature(7) == 1) {
        count++;
    }
    if (PCGetHwFeature(3) == 1) {
        count++;
    }
    if (PCGetHwFeature(15) == 1) {
        count++;
    }
    return count;
}

void MenuDrawPCVideo(MENU *menu) {
    oldwidth = nurndr_pixel_width;
    oldheight = nurndr_pixel_height;
    menu->draw_y = -0.5f - menu->draw_dy;
    if (oldwidth == 640) {
        DrawMenuEntry(menu, TTab[917]);
    } else {
        DrawMenuEntry(menu, TTab[913]);
    }
    if (oldwidth == 800) {
        DrawMenuEntry(menu, TTab[918]);
    } else {
        DrawMenuEntry(menu, TTab[914]);
    }
    if (oldwidth == 1024) {
        DrawMenuEntry(menu, TTab[919]);
    } else {
        DrawMenuEntry(menu, TTab[915]);
    }
    if (oldwidth == 1280) {
        DrawMenuEntry(menu, TTab[920]);
    } else {
        DrawMenuEntry(menu, TTab[916]);
    }
    if (Count_Global_RenderSettings()) {
        DrawMenuEntry(menu, "ADVANCED OPTIONS");
    }
    DrawMenuEntry(menu, TTab[727]);
}

void MenuUpdatePCVideo(MENU *menu) {
    if (menu->SELECT) {
        int changed = 0;
        oldwidth = nurndr_pixel_width;
        oldheight = nurndr_pixel_height;
        oldrate = PCDisplayGetField188();
        if (oldrate == 0) {
            numrefresh = PCGetRefreshRates(640, 480, refresh);
            oldrate = PCPickClosestValue(640, refresh, numrefresh);
        }
        switch (menu->i) {
            case 0:
                if (oldwidth != 640 || oldheight != 480) {
                    newwidth = 640;
                    newheight = 480;
                    numrefresh = PCGetRefreshRates(newwidth, newheight, refresh);
                    newrate = PCPickClosestValue(640, refresh, numrefresh);
                    changed = 1;
                }
                break;
            case 1:
                if (oldwidth != 800 || oldheight != 600) {
                    newwidth = 800;
                    newheight = 600;
                    numrefresh = PCGetRefreshRates(newwidth, newheight, refresh);
                    newrate = PCPickClosestValue(800, refresh, numrefresh);
                    changed = 1;
                }
                break;
            case 2:
                if (oldwidth != 1024 || oldheight != 768) {
                    newwidth = 1024;
                    newheight = 768;
                    numrefresh = PCGetRefreshRates(newwidth, newheight, refresh);
                    newrate = PCPickClosestValue(1024, refresh, numrefresh);
                    changed = 1;
                }
                break;
            case 3:
                if (oldwidth != 1280 || oldheight != 1024) {
                    newwidth = 1280;
                    newheight = 1024;
                    numrefresh = PCGetRefreshRates(newwidth, newheight, refresh);
                    newrate = PCPickClosestValue(1024, refresh, numrefresh);
                    changed = 1;
                }
                break;
        }
        if (changed) {
            if (NudxFw_IsFullscreen()) {
                PCSetVideoMode(newwidth, newheight, newrate, 0);
            }
            NewMenu(22, -1, -1);
            pcmenutime = getsysticks_c();
        }
        if (Count_Global_RenderSettings()) {
            if (menu->i == 4) {
                NewMenu(25, -1, -1);
                menu->sfx = GetSfxId("MenuBack");
            }
            if (menu->i == 5) {
                menu->sfx = GetSfxId("MenuBack");
                BackupMenu();
            }
        } else if (menu->i == 4) {
            menu->sfx = GetSfxId("MenuBack");
            BackupMenu();
        }
    }
}

void MenuDrawPCVideoOK(MENU *menu) {
    char text[64];
    int length;
    unsigned int seconds;
    NuStrCpy(text, TTab[1216]);
    NuStrCat(text, " 10");
    length = strlen(text);
    seconds = getelapsedticks_c(pcmenutime) / 1000;
    if (seconds < 10) {
        text[length - 2] = '9' - seconds;
        text[length - 1] = ' ';
    }
    menu->draw_y = -0.5f - menu->draw_dy;
    DrawMenuEntryEx(menu, text, MenuA);
    DrawMenuEntryEx(menu, TTab[1217], MenuA);
}

void MenuUpdatePCVideoOK(MENU *menu) {
    unsigned int ticks = getelapsedticks_c(pcmenutime);
    if (ticks > 10000) {
        if (NudxFw_IsFullscreen()) {
            PCSetVideoMode(oldwidth, oldheight, oldrate, 0);
        }
        grab_screen_image = 1;
        pause_rndr_on = 1;
        BackupMenu();
    } else if (menu->SELECT) {
        switch (menu->i) {
            case 0:
                PCSetVideoMode(oldwidth, oldheight, oldrate, 0);
                grab_screen_image = 1;
                pause_rndr_on = 1;
                BackupMenu();
                break;
            case 1:
                pc_storescreendata(newwidth, newheight, newrate);
                grab_screen_image = 1;
                pause_rndr_on = 1;
                BackupMenu();
                break;
        }
    }
}

void MenuDrawPCgfx(MENU *menu) {
    char text[256];
    int i;
    int count;
    menu->draw_y = -0.5f - menu->draw_dy;
    oldwidth = nurndr_pixel_width;
    oldheight = nurndr_pixel_height;
    if (pcres == 0) {
        if (oldwidth == 640) {
            DrawMenuEntry(menu, TTab[917]);
        } else {
            DrawMenuEntry(menu, TTab[913]);
        }
    } else if (pcres == 1) {
        if (oldwidth == 800) {
            DrawMenuEntry(menu, TTab[918]);
        } else {
            DrawMenuEntry(menu, TTab[914]);
        }
    } else if (pcres == 2) {
        if (oldwidth == 1024) {
            DrawMenuEntry(menu, TTab[919]);
        } else {
            DrawMenuEntry(menu, TTab[915]);
        }
    } else {
        if (oldwidth == 1280) {
            DrawMenuEntry(menu, TTab[920]);
        } else {
            DrawMenuEntry(menu, TTab[916]);
        }
    }
    count = 0;
    memset(gfxsettings, 0, sizeof(gfxsettings));
    for (i = 0; i < 5; i++) {
        if (PCGetHwFeature(supportmenu[i])) {
            gfxsettings[count] = i;
            if (PCGetHwFeature(enablemenu[i]) == 0) {
                DrawMenuEntryEx(menu, menunames[i][0], MenuA);
            } else {
                DrawMenuEntryEx(menu, menunames[i][1], MenuA);
            }
            count++;
        }
    }
    skipgfx = count;
    DrawMenuEntryEx(menu, TTab[727], MenuA);
}

#define APPLY_VIDEO_MODE()                                                                                                                 \
    if (NudxFw_IsFullscreen()) {                                                                                                           \
        PCSetVideoMode(newwidth, newheight, newrate, 0);                                                                                   \
    }                                                                                                                                      \
    NewMenu(22, -1, -1);                                                                                                                   \
    pcmenutime = getsysticks_c()

void MenuUpdatePCgfx(MENU *menu) {
    if (menu->i == 0) {
        if (menu->LEFT && pcres > 0) {
            pcres--;
        }
        if (menu->RIGHT && pcres < 3) {
            pcres++;
        }
    }
    if (menu->SELECT) {
        if (menu->i == 0) {
            oldwidth = nurndr_pixel_width;
            oldheight = nurndr_pixel_height;
            switch (pcres) {
                case 0:
                    if (oldwidth != 640 || oldheight != 480) {
                        newwidth = 640;
                        newheight = 480;
                        numrefresh = PCGetRefreshRates(newwidth, newheight, refresh);
                        newrate = PCPickClosestValue(640, refresh, numrefresh);
                        APPLY_VIDEO_MODE();
                    }
                    break;
                case 1:
                    if (oldwidth != 800 || oldheight != 600) {
                        newwidth = 800;
                        newheight = 600;
                        numrefresh = PCGetRefreshRates(newwidth, newheight, refresh);
                        newrate = PCPickClosestValue(800, refresh, numrefresh);
                        APPLY_VIDEO_MODE();
                    }
                    break;
                case 2:
                    if (oldwidth != 1024 || oldheight != 768) {
                        newwidth = 1024;
                        newheight = 768;
                        numrefresh = PCGetRefreshRates(newwidth, newheight, refresh);
                        newrate = PCPickClosestValue(1024, refresh, numrefresh);
                        APPLY_VIDEO_MODE();
                    }
                    break;
                case 3:
                    if (oldwidth != 1280 || oldheight != 1024) {
                        newwidth = 1280;
                        newheight = 1024;
                        numrefresh = PCGetRefreshRates(newwidth, newheight, refresh);
                        newrate = PCPickClosestValue(1024, refresh, numrefresh);
                        APPLY_VIDEO_MODE();
                    }
                    break;
                case 4:
                    setpcres();
                    NewMenu(23, -1, -1);
                    menu->sfx = GetSfxId("MenuBack");
                    break;
            }
        } else if (menu->i - 1 != skipgfx) {
            if (!PCGetHwFeature(enablemenu[gfxsettings[menu->i - 1]])) {
                Set_global_RenderSetting(enablemenu[gfxsettings[menu->i - 1]], 1);
            } else {
                Set_global_RenderSetting(enablemenu[gfxsettings[menu->i - 1]], 0);
            }
        } else {
            BackupMenu();
            menu->sfx = GetSfxId("MenuBack");
        }
    }
}

void MenuDrawPCgfx2(MENU *menu) {
    char text[256];
    int i;
    int count;
    menu->draw_y = -menu->draw_dy;
    count = 0;
    memset(gfxsettings, 0, sizeof(gfxsettings));
    for (i = 0; i < 5; i++) {
        if (PCGetHwFeature(supportmenu[i])) {
            gfxsettings[count] = i;
            if (PCGetHwFeature(enablemenu[i]) == 0) {
                DrawMenuEntryEx(menu, menunames[i][0], MenuA);
            } else {
                DrawMenuEntryEx(menu, menunames[i][1], MenuA);
            }
            count++;
        }
    }
    skipgfx = count;
    DrawMenuEntryEx(menu, TTab[727], MenuA);
}

void MenuDrawPCgfx3(MENU *menu) {
    char text[256];
    int i;
    int count;
    menu->draw_y = -0.5f - menu->draw_dy;
    count = 0;
    memset(gfxsettings, 0, sizeof(gfxsettings));
    for (i = 0; i < 5; i++) {
        if (PCGetHwFeature(supportmenu[i])) {
            gfxsettings[count] = i;
            if (PCGetHwFeature(enablemenu[i]) == 0) {
                DrawMenuEntryEx(menu, menunames[i][0], MenuA);
            } else {
                DrawMenuEntryEx(menu, menunames[i][1], MenuA);
            }
            count++;
        }
    }
    skipgfx = count;
    DrawMenuEntryEx(menu, TTab[727], MenuA);
}

void MenuUpdatePCgfx3(MENU *menu) {
    if (menu->SELECT) {
        if (menu->i != skipgfx) {
            if (PCGetHwFeature(enablemenu[gfxsettings[menu->i]]) == 0) {
                Set_global_RenderSetting(enablemenu[gfxsettings[menu->i]], 1);
            } else {
                Set_global_RenderSetting(enablemenu[gfxsettings[menu->i]], 0);
            }
        } else {
            BackupMenu();
            menu->sfx = GetSfxId("MenuBack");
        }
    }
}

void MenuDrawPCExit(MENU *menu) {
    menu->draw_y = -0.5f - menu->draw_dy;
    DrawMenuEntryEx(menu, TTab[728], MenuA);
    DrawMenuEntryEx(menu, TTab[910], MenuA);
}

void MenuUpdatePCExit(MENU *menu) {
    if (menu->SELECT) {
        switch (menu->i) {
            case 0:
                BackupMenu();
                break;
            case 1:
                pc_saveconfig();
                SendMessageA(pc_hwnd, 0x10, 0, 0);
                break;
        }
    }
}

void MenuUpdatePauseMain(MENU *menu) {
    int both;
    int next;
    if (menu->SELECT) {
        both = Player[0] != NULL && Player[0]->player_controlled && Player[1] != NULL && Player[1]->player_controlled;
        menu->sfx = GetSfxId("MenuSelect");
        if (menu->i == 0) {
            ResumeGame(1);
            return;
        }
        if (menu->i == 1) {
            NewMenu(MENU_OPTIONS, -1, -1);
            return;
        }
        if (menu->i == 2) {
            NudxInput_MenuInput(1);
            api_pc_runconfigmenu();
            NudxInput_MenuInput(-1);
            return;
        }
        if (menu->i == 3) {
            MenuCallSystemOptions(0);
            return;
        }
        next = 4;
        if (!GAMEDEMO) {
            if (menu->i == next++) {
                if (SuperStory == 0 && MissionMode == 0) {
                    NewMenu(MENU_EXTRAS, -1, -1);
                } else {
                    menu->sfx = GetSfxId("MenuNoEntry");
                }
                return;
            }
        } else {
            if (menu->i == next++) {
                NewMenu(MENU_CLUES, -1, -1);
                return;
            }
        }
        if (both) {
            if (menu->i == next++) {
                int i;
                DropOut(pause_i_pad, 1, 0);
                for (i = 0; i < 8; i++) {
                    if (Player[i] != NULL) {
                        Player[i]->flags_ef0 &= ~0x40000;
                    }
                }
                return;
            }
        }
        if (menu->i == next) {
            NewMenu(MENU_PAUSE_EXIT, 1, -1);
        }
    }
}

void MenuDrawPauseMain(MENU *menu) {
    int both = Player[0] != NULL && Player[0]->player_controlled && Player[1] != NULL && Player[1]->player_controlled;
    dme_r = 191;
    dme_g = 143;
    dme_b = 0;
    DrawMenuEntryEx(menu, TTab[706], MenuA);
    DrawMenuEntryEx(menu, TTab[712], MenuA);
    DrawMenuEntryEx(menu, TTab[911], MenuA);
    DrawMenuEntryEx(menu, TTab[912], MenuA);
    if (GAMEDEMO) {
        DrawMenuEntryEx(menu, TTab[89], MenuA);
    } else if (SuperStory != 0 || MissionMode != 0) {
        DrawMenuEntryEx(menu, TTab[662], (int)(MenuA * 0.5f));
    } else {
        DrawMenuEntryEx(menu, TTab[662], MenuA);
    }
    if (both) {
        DrawMenuEntryEx(menu, TTab[819], MenuA);
    }
    DrawMenuEntryEx(menu, WORLD->area_index == HUB_AREA ? TTab[716] : GAMEDEMO ? TTab[857] : TTab[55], MenuA);
}

void MenuUpdatePauseRestart(MENU *menu) {
    if (menu->SELECT) {
        if (menu->i == 0) {
            Door_Reset();
            InitPositions(WORLD);
            NewGameMode(GameMode);
            reset_restart = 1;
            ResetBits |= 0xe1;
            menu->sfx = GetSfxId("MenuSelect");
            return;
        }
    } else if (!menu->CANCEL) {
        return;
    }
    BackupMenu();
    menu->sfx = GetSfxId("MenuBack");
}

void MenuDrawPauseRestart(MENU *menu) {
    char text[256];
    char *warning = NULL;
    if (GAMEDEMO) {
        NuStrCpy(text, TTab[858]);
        warning = TTab[790];
    } else {
        NuStrCpy(text, TTab[56]);
        if (WORLD->area_index != BONUS_AREA && (WORLD->area == NULL || !(WORLD->area->flags & 4))) {
            if (SuperStory) {
                warning = TTab[846];
            } else {
                warning = TTab[790];
            }
        }
    }
    if (menu->menu != -1 && MenuInfo[menu->menu].id != 1) {
        if (MenuInfo[menu->menu].id == 4) {
            NuStrCpy(text, TTab[708]);
            warning = NULL;
        } else if (Area == HUB_AREA) {
            NuStrCpy(text, TTab[711]);
            warning = TTab[344];
        }
    }
    SmartTextEx((unsigned char *)text, menu->draw_x, menu->draw_y - (MENUDY * 1.5f), 1.0f, MENUTEXTSCALE, MENUTEXTSCALE, MENUTEXTSCALE, 0,
                255, 191, 0, 1.7f, 1, NULL, 0, MenuA);
    if (warning != NULL && menu->i == menu->y_min) {
        float pulse =
            (NuTrigTable[(int)((NuFmod(GlobalTimer.time_elapsed_mod_seconds, 0.5f) * 2.0f) * 65536.0f) >> 1 & 0x7fff] * 0.5f) + 0.5f;
        SmartTextEx((unsigned char *)warning, menu->draw_x, (MENUDY * 1.5f) + menu->draw_y + MENUDY, 1.0f, MENUTEXTSCALE, MENUTEXTSCALE,
                    MENUTEXTSCALE, 0, (int)(((255 - 191) * pulse) + 191), (int)(((31 - 95) * pulse) + 95), (int)(((0 - 0) * pulse) + 0),
                    1.7f, 1, NULL, 0, MenuA);
    }
    DrawMenuEntryEx(menu, TTab[717], MenuA);
    DrawMenuEntryEx(menu, TTab[721], MenuA);
}

void MenuUpdatePauseExit(MENU *menu) {
    if (menu->SELECT) {
        if (menu->i == 0) {
            if (GAMEDEMO) {
                NewLevelFromMenu(TITLES_LEVEL);
            } else if (WORLD->area_index == HUB_AREA) {
                NewLevelFromMenu(TITLES_LEVEL);
            } else {
                NewLevelFromMenu(HUB_LEVEL);
            }
            menu->sfx = GetSfxId("MenuSelect");
            return;
        }
    } else if (!menu->CANCEL) {
        return;
    }
    BackupMenu();
    menu->sfx = GetSfxId("MenuBack");
}

void MenuDrawPauseExit(MENU *menu) {
    MenuDrawPauseRestart(menu);
}

void EndShopMenu(void) {
    LevLock[0] = 1;
    LevTime[0] = 0.6f;
    DrawCoinTotalTime = 2.0f;
    MenuSaveMemory(&GameMenu[GameMenuLevel]);
    MenuReset();
    JoinInTime = 0.0f;
    ReCalculateCompletionPoints();
}

void MenuUpdateShop(MENU *menu) {
    if (shop_save_done) {
        EndShopMenu();
        shop_save_done = 0;
        return;
    }
    if (UpdateShop(menu)) {
        PlaySfx("menuBack", NULL);
        SHOPACTIVE = 0;
        ShopNameAlpha = 0.0f;
        shop_quit = 1;
        if (map_forceshopsave || (TempGame.game_time = Game.game_time, memcmp(&TempGame, &Game, sizeof(GAMESAVE)) != 0)) {
            map_forceshopsave = 0;
            UpdateAchievements(0);
            Map_ClearStats();
            if (!TriggerAutoSave()) {
                shop_save_done = 1;
                NewMenu(MENU_SAVE, -1, -1);
                return;
            }
        }
        EndShopMenu();
    }
}

void MenuDrawShop(MENU *menu) {
    float alpha;
    if (MenuStopDraw || shop_quit) {
        return;
    }
    alpha = MapPacket.active_player[0] ? 1.0f : DROPINALPHA;
    DrawPlayerIcon(MapPacket.player_model[0], -ICONX, STATSPOSY, 0.0f, ICONSIZE, 455, alpha, alpha, 1);
    alpha = MapPacket.active_player[1] ? 1.0f : DROPINALPHA;
    DrawPlayerIcon(MapPacket.player_model[1], ICONX, STATSPOSY, 0.0f, ICONSIZE, 453, alpha, alpha, 1);
    DrawShopPrompts();
}

void MenuUpdateKit(MENU *menu) {
    Map_UpdateKit();
}

void MenuDrawKit(MENU *menu) {
    float alpha;
    if (MenuStopDraw) {
        return;
    }
    alpha = MapPacket.active_player[0] ? 1.0f : DROPINALPHA;
    DrawPlayerIcon(MapPacket.player_model[0], -ICONX, STATSPOSY, 0.0f, ICONSIZE, 455, alpha, alpha, 1);
    alpha = MapPacket.active_player[1] ? 1.0f : DROPINALPHA;
    DrawPlayerIcon(MapPacket.player_model[1], ICONX, STATSPOSY, 0.0f, ICONSIZE, 453, alpha, alpha, 1);
    DrawPlayerIconPrompts(MapPacket.active_player[0], -1, 1.0f, -1, 709, -1, MapPacket.active_player[1], -1, 1.0f, -1, 709, -1);
}

void EndCustomiseMenu(void) {
    LevLock[1] = 1;
    LevTime[1] = 0.6f;
    MenuSaveMemory(&GameMenu[GameMenuLevel]);
    MenuReset();
    JoinInTime = 0.0f;
    if (GAMEDEMO) {
        new_level = 20;
        NextArea_FreePlay = 1;
        FreePlay = 1;
        makeplayerlist_freeplay = 1;
        makefreeplaymodellist = 1;
        GAMEDEMO = 2;
    }
}

void MenuUpdateCustomise(MENU *menu) {
    int end;
    if (customise_save_done) {
        EndCustomiseMenu();
        customise_save_done = 0;
        return;
    }
    end = Customise_UpdateMenu(menu);
    if (memcmp(Game.customiser, OldCustomiseGame.customiser, sizeof(Game.customiser)) ||
        memcmp(Game.weirdo_names, OldCustomiseGame.weirdo_names, sizeof(Game.weirdo_names))) {
        customise_changed = 1;
    } else if (Game.weirdo_named[0] != OldCustomiseGame.weirdo_named[0] || Game.weirdo_named[1] != OldCustomiseGame.weirdo_named[1]) {
        customise_changed = 1;
    } else {
        customise_changed = 0;
    }
    if (end) {
        PlaySfx("menuBack", NULL);
        customise_quit = 1;
        if (!GAMEDEMO && customise_changed) {
            Map_ClearStats();
            if (!TriggerAutoSave()) {
                customise_save_done = 1;
                NewMenu(MENU_SAVE, -1, -1);
                return;
            }
        }
        EndCustomiseMenu();
    }
}

void MenuDrawCustomise(MENU *menu) {
    if (!MenuStopDraw && !customise_quit) {
        Customise_MenuDrawPanel();
    }
}

void MenuInitSelectMode(MENU *menu) {
    Map_InitSelectMode();
}

void MenuUpdateSelectMode(MENU *menu) {
    Map_UpdateSelectMode();
}

void MenuDrawSelectMode(MENU *menu) {
    if (!MenuStopDraw) {
        Map_DrawSelectMode();
    }
}

void MenuInitBonusMode(MENU *menu) {
    Map_InitBonusMode();
}

void MenuUpdateBonusMode(MENU *menu) {
    Map_UpdateBonusMode();
}

void MenuDrawBonusMode(MENU *menu) {
    if (!MenuStopDraw) {
        Map_DrawBonusMode();
    }
}

void MenuUpdateFreePlay(MENU *menu) {
    Map_UpdateFreePlaySelect();
}

void MenuInitFreePlay(MENU *menu) {
}

void MenuDrawFreePlay(MENU *menu) {
    if (!MenuStopDraw) {
        Map_DrawFreePlaySelect();
    }
}

void MenuUpdateCredits(MENU *menu) {
    float volume = GameSetMusicVolume(&Game.options_save);
    float last = CreditsTime;
    float fade;
    if (LevFlag[0]) {
        SetMusicVolume(0.0f);
        CreditsTime += FRAMETIME;
        switch (LevFlag[0]) {
            case 1:
                if (last < 0.1f && CreditsTime >= 0.1f) {
                    MusicClearAll();
                    SoundKillAll();
                }
                if (CreditsTime >= 1.0f) {
                    LevFlag[0] = 2;
                    PlaySfx("StatusAward", NULL);
                    fade = 1.0f;
                } else {
                    fade = CreditsTime;
                }
                break;
            case 2:
                if (CreditsTime >= 3.0f) {
                    LevFlag[0] = 3;
                    CreditsTime = 0.0f;
                }
                fade = 1.0f;
                break;
            default:
                if (CreditsTime >= 1.1f) {
                    new_level = HUB_LEVEL;
                    SetMusicVolume(volume);
                }
                fade = 1.0f - CreditsTime;
                if (fade < 0.0f) {
                    fade = 0.0f;
                }
                break;
        }
        CreditsAlpha = NU_SIN_LUT((int)(fade * 16384.0f));
        return;
    }
    if (Fade == -0.1f) {
        CreditsTime += FRAMETIME;
    }
    if (CreditsFinishedTime > 0.0f) {
        CreditsFinishedTime += FRAMETIME;
        if (CreditsFinishedTime >= 1.1f) {
            LevFlag[0] = 1;
            CreditsAlpha = 0.0f;
            CreditsTime = 0.0f;
        } else if (CreditsAlpha > 0.0f) {
            CreditsAlpha -= FRAMETIME;
            if (CreditsAlpha < 0.0f) {
                CreditsAlpha = 0.0f;
            }
        }
    } else if ((menu->bits_db & 0x850) || CreditsTime >= CreditsEndTime) {
        CreditsFinishedTime = 0.001f;
    }
    SetMusicVolume(CreditsAlpha * volume);
}

void MenuDrawCredits(MENU *menu) {
    DrawCredits(CreditList, CreditsTime);
}

void MenuUpdateStatusScreen(MENU *menu) {
    UpdateStatusPacket();
}

void MenuDrawStatusScreen(MENU *menu) {
    if (!MenuStopDraw) {
        DrawStatusPacket();
    }
}

void MenuDrawBonusWin(MENU *menu) {
    char text[256];
    if (!MenuStopDraw) {
        int red;
        int green;
        Text_MakeScore(1000000, text);
        red = 255;
        green = 191;
        if (menu_flash) {
            red = 191;
            green = 143;
        }
        Text3D(text, 0.0f, STATSPOSY, 1.0f, 1.0f, 1.0f, 1.0f, 0, red, green, 0);
    }
}

void MenuUpdateBonusComplete(MENU *menu) {
    if (menu->menu_time >= 5.0f) {
        CompleteLevel(WORLD);
    } else if (menu->menu_time >= 1.5f && BonusWinFlag == 0) {
        PlaySfx("Victory", NULL);
        BonusWinFlag = 1;
    }
}

void MenuDrawBonusComplete(MENU *menu) {
    if (!MenuStopDraw) {
        int red = 255;
        int green = 191;
        if (menu_flash) {
            red = 191;
            green = 143;
        }
        SmartText(TTab[98], 0.0f, STATSPOSY, 1.0f, 1.0f, 1.0f, 1.0f, 0, red, green, 0, 1.7f, 1);
    }
}

int GetMenuID(void) {
    if (GameMenu[GameMenuLevel].menu == -1) {
        return -1;
    }
    return MenuInfo[GameMenu[GameMenuLevel].menu].id;
}

static void FUN_00487580(void) {
    int menu_id = GameMenu[GameMenuLevel].menu == -1 ? -1 : MenuInfo[GameMenu[GameMenuLevel].menu].id;
    int key;
    int i;
    if (Paused == 0 && (menu_id == -1 || (GAMEDEMO && menu_id == MENU_DEMO_BLURB))) {
        key = 0;
        if (NuKeyboard_db(0x3f)) {
            key = 1;
        }
        if (NuKeyboard_db(0x40)) {
            key = 2;
        }
        if (NuKeyboard_db(0x41)) {
            key = 3;
        }
        if (NuKeyboard_db(0x42)) {
            key = 4;
        }
        if (menu_id == MENU_DEMO_BLURB && key == 3) {
            NewLevelFromMenu(TITLES_LEVEL);
            return;
        }
        if (GamePad[0].buttons_pressed == 0 && key == 0) {
            return;
        }
        if (GamePad[0].buttons_pressed) {
            for (i = 14; i > 0; i--) {
                buttons_store[i] = buttons_store[i - 1];
            }
            buttons_store[0] = GamePad[0].buttons_pressed;
        }
        if (GAMEDEMO && WORLD->area_index == 2) {
            if (key == 1) {
                if (WORLD->level_idx != 21) {
                    NewLevelFromMenu(21);
                }
            } else if (key == 2) {
                if (WORLD->level_idx != 24) {
                    NewLevelFromMenu(24);
                }
            } else if (key == 3) {
                if (WORLD->level_idx != HUB_LEVEL) {
                    NewLevelFromMenu(HUB_LEVEL);
                }
            }
        }
    } else {
        memset(buttons_store, 0, sizeof(buttons_store));
    }
}

void MenuEnterOptions(MENU *menu) {
    if (GameMenuLevel > 1) {
        int level = GameMenuLevel - 1;
        if (GameMenu[level].menu != -1 &&
            (MenuInfo[GameMenu[level].menu].id == MENU_PAUSE_MAIN || MenuInfo[GameMenu[level].menu].id == MENU_NEW_GAME)) {
            TempOptions = Game.options_save;
        }
    }
}

extern "C" void UpdateGameMenu(GAMEPAD *pad, int update_buttons) {
    int gone_through_door;
    int menu_id = GetMenuID();
    int both_pads;
    int player0;
    int player1;
    int menu_before;
    MENU *menu;
    gone_through_door = gone_through_door_to_new_level;
    if (update_buttons && WORLD != NULL) {
        FUN_00487580();
    }
    menu = &GameMenu[GameMenuLevel];
    menu_before = menu->menu;
    both_pads = 0;
    if (Paused != 0 && pause_i_pad != -1) {
        pad = &GamePad[pause_i_pad];
    } else if (WORLD == NULL) {
        both_pads = 1;
    } else if ((menu_id != -1 && (WORLD->level_idx == TITLES_LEVEL || (menu_id != MENU_STATUS && (WORLD->current_level->flags & 0x40) &&
                                                                       g_unk0066bcd8[0] && g_unk0066bcd8[1]))) ||
               (menu_id == MENU_CREDITS && PlayerActive[0] && PlayerActive[1]) ||
               (Player[0] != NULL && Player[0]->player_controlled && Player[1] != NULL && Player[1]->player_controlled)) {
        both_pads = 1;
    } else if (pad == &GamePad[0]) {
        if (WORLD->current_level->flags & 0x40) {
            player0 = g_unk0066bcd8[0];
            player1 = g_unk0066bcd8[1];
        } else if (WORLD->level_idx == CREDITS_LEVEL) {
            player0 = PlayerActive[0];
            player1 = PlayerActive[1];
        } else if (Player[0] != NULL && Player[1] != NULL) {
            player0 = Player[0]->player_controlled;
            player1 = Player[1]->player_controlled;
        } else {
            player0 = player1 = 0;
        }
        if (player0 == 0 && player1 != 0) {
            pad = &GamePad[1];
        }
    }
    if (!editor_active) {
        loadsaveCallEachFrame();
    }
    if (!(Fade > -0.1f) && !editor_active && new_mode == -1 && new_level == -1) {
        unsigned int held;
        unsigned int pressed;
        unsigned int left_held;
        unsigned int left_pressed;
        int x;
        int y;
        int result;
        if (menu_id == MENU_NEW_GAME && GameTimer.time_elapsed < 4.0f) {
            left_held = left_pressed = held = pressed = 0;
        } else if (both_pads) {
            held = GamePad[0].buttons_held | GamePad[1].buttons_held;
            pressed = GamePad[0].buttons_pressed | GamePad[1].buttons_pressed;
            left_held = GamePad[0].left_held | GamePad[1].left_held;
            left_pressed = GamePad[0].left_pressed | GamePad[1].left_pressed;
        } else {
            held = pad->buttons_held;
            pressed = pad->buttons_pressed;
            left_held = pad->left_held;
            left_pressed = pad->left_pressed;
        }
        x = menu->i;
        y = menu->j;
        result = UpdateMenu(held, pressed, left_held, left_pressed, FRAMETIME, GAMEPAD_MENUSELECT, GAMEPAD_MENUCANCEL, PADBIT_START,
                            PADBIT_SELECT);
        if (menu->sfx == -1 && menu->i != -1 && menu->j != -1 && x != -1 && y != -1 && (menu->i != x || menu->j != y) &&
            GetMenuID() == menu_id) {
            PlaySfx("MenuMove", NULL);
        }
        if (result == 1 && Paused != 0) {
            ResumeGame(1);
        }
    }
    if (menu_before != -1 && new_level != -1 && (gone_through_door_to_new_level == 0 || gone_through_door != 0)) {
        reset_area = 1;
    }
}

extern "C" {
    MENUFNINFO g_unk0064ca60[27] = {
        {0, NULL, MenuDrawTitles, MenuUpdateTitles, NULL, -1, -1},
        {1, NULL, MenuDrawDemoBlurb, MenuUpdateDemoBlurb, NULL, -1, -1},
        {2, MenuEnterNewGame, MenuDrawNewGame, MenuUpdateNewGame, NULL, -1, -1},
        {3, NULL, MenuDrawPauseMain, MenuUpdatePauseMain, NULL, -1, -1},
        {4, NULL, MenuDrawPauseRestart, MenuUpdatePauseRestart, NULL, -1, -1},
        {5, MenuEnterOptions, MenuDrawOptions, MenuUpdateOptions, MenuExitOptions},
        {6, NULL, MenuDrawExtras, MenuUpdateExtras},
        {7, NULL, MenuDrawClues, MenuUpdateClues},
        {8, NULL, MenuDrawPauseExit, MenuUpdatePauseExit, NULL, -1, -1},
        {9, MenuInitMissions, MenuDrawMissions, MenuUpdateMissions, NULL, -1, -1},
        {10, NULL, MenuDrawCustomise, MenuUpdateCustomise, NULL, -1, -1},
        {11, NULL, MenuDrawShop, MenuUpdateShop, NULL, -1, -1},
        {12, NULL, MenuDrawKit, MenuUpdateKit, NULL, -1, -1},
        {13, MenuInitSelectMode, MenuDrawSelectMode, MenuUpdateSelectMode, NULL, -1, -1},
        {14, MenuInitBonusMode, MenuDrawBonusMode, MenuUpdateBonusMode, NULL, -1, -1},
        {15, MenuInitFreePlay, MenuDrawFreePlay, MenuUpdateFreePlay, NULL, -1, -1},
        {16, NULL, MenuDrawCredits, MenuUpdateCredits, NULL, -1, -1},
        {17, NULL, MenuDrawStatusScreen, MenuUpdateStatusScreen, NULL, -1, -1},
        {18, NULL, MenuDrawBonusWin, MenuUpdateBonusComplete, NULL, -1, -1},
        {19, NULL, MenuDrawBonusComplete, MenuUpdateBonusComplete, NULL, -1, -1},
        {20, NULL, MenuDrawEndMission, MenuUpdateBonusComplete, NULL, -1, -1},
        {21, NULL, MenuDrawPCVideo, MenuUpdatePCVideo, NULL, -1, -1},
        {22, NULL, MenuDrawPCVideoOK, MenuUpdatePCVideoOK, NULL, -1, -1},
        {23, NULL, MenuDrawPCgfx, MenuUpdatePCgfx, NULL, -1, -1},
        {24, NULL, MenuDrawPCgfx2, MenuUpdatePCgfx3, NULL, -1, -1},
        {25, NULL, MenuDrawPCgfx3, MenuUpdatePCgfx3, NULL, -1, -1},
        {26, NULL, MenuDrawPCExit, MenuUpdatePCExit, NULL, -1, -1},
    };
}
