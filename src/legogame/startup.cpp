// from saga-pc src/legogame/startup.cpp
#include <stdio.h>
#include <string.h>

extern "C" {
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "gameapi/gui/gamemenu/apitext.h"
#include "legoapi/gamepads.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/oldgame.h"
#include "nu2api/gamelib/saveload.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nuapi.h"
#include "nu2api/nucore/nulang.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/nusound3/nusound.h"

    extern VARIPTR g_unk0066a3dc;
    extern VARIPTR g_unk0066a3e0;
    extern VARIPTR g_unk0066a3fc;
    extern signed char AutoLoadGame;
    extern OLDGAMESAVE Old_Game;
    extern float g_unk036f60b4;
    extern int PLAYERCOUNT;

    void ReadPads(void);
    void UpdateGameMenu(GAMEPAD *pad, int update_buttons);
    void LoadPerm1(void);
    void api_pc_initialise(char **names1, char **names2, char **padnames);
    void FUN_0059ba90(char *path);
    float NudxFw_ClockTickAndClampedFrameTime(float frame_time, float maximum);
    void StarWarsIntroText(int alpha);
    void StartUpSequence(void);
}

extern "C" int g_unk0066bed0;

float g_unk0064f584 = 6.0f; /* how long the legal text stays */
float g_unk0064f588 = 1.7f;
float g_unk0064f58c = 8.0f;
/* The scale and the height of the first text, for each language. */
float g_unk0064f590 = 0.79f;
float g_unk0064f594 = 0.175f;
float g_unk0064f598 = 0.575f;
float g_unk0064f59c = 0.13f;
float g_unk0064f5a0 = 0.5f;
float g_unk0064f5a4 = 0.115f;
float g_unk0064f5a8 = 0.61f;
float g_unk0064f5ac = 0.14f;
float g_unk0064f5b0 = 0.67f;
float g_unk0064f5b4 = 0.15f;
float g_unk0064f5b8 = 0.76f;
float g_unk0064f5bc = 0.17f;

int g_unk0066b928 = 0;

void StarWarsIntroText(int alpha) {
    NUWCHAR encoded[128];
    float scale;
    float y;

    if (TTab[52] == NULL) {
        return;
    }
    switch (g_unk0064f714) {
        case 4:
            y = g_unk0064f59c;
            scale = g_unk0064f598;
            break;
        case 2:
            y = g_unk0064f5a4;
            scale = g_unk0064f5a0;
            break;
        case 3:
            y = g_unk0064f5ac;
            scale = g_unk0064f5a8;
            break;
        case 8:
            y = g_unk0064f5b4;
            scale = g_unk0064f5b0;
            break;
        case 5:
            y = g_unk0064f5bc;
            scale = g_unk0064f5b8;
            break;
        default:
            y = g_unk0064f594;
            scale = g_unk0064f590;
            break;
    }
    SetQFont2D();
    NuQFntSetSpaceWidth(QFont2D, g_unk0064f58c);
    Text3DStringEncode((unsigned char *)TTab[52], encoded);
    NuQFntSetJustifiedTolerances(1.0f, 1.0f);
    NuQFntPrintJustifiedW((VUFNT *)QFont2D, encoded, -(g_unk0064f588 * 0.5f), y, 1.0f, scale, scale, g_unk0064f588, 1.0f,
                          (alpha << 24) | 0x7f5f00, NULL);
}

static void InitLegalScreen(NUGSCN **scene, NUHSPECIAL *special, NUMTX *matrix) {
    VARIPTR end = g_unk0066a3fc;
    VARIPTR buffer;
    char path[256]; /* unused, but the function has a stack cookie */

    buffer.voidptr = (char *)end.voidptr - 0x400000;
    switch (NuLanguageGet()) {
        case 2:
            *scene = NuGScnRead(&buffer, end, "stuff\\pc_legal_french.gsc");
            break;
        case 4:
            *scene = NuGScnRead(&buffer, end, "stuff\\pc_legal_german.gsc");
            break;
        case 3:
            *scene = NuGScnRead(&buffer, end, "stuff\\pc_legal_spanish.gsc");
            break;
        case 5:
            *scene = NuGScnRead(&buffer, end, "stuff\\pc_legal_italian.gsc");
            break;
        case 8:
            *scene = NuGScnRead(&buffer, end, "stuff\\pc_legal_danish.gsc");
            break;
        case 11:
            *scene = NuGScnRead(&buffer, end, "stuff\\pc_legal_polish.gsc");
            break;
        case 12:
            *scene = NuGScnRead(&buffer, end, "stuff\\pc_legal_russian.gsc");
            break;
        default:
            *scene = NuGScnRead(&buffer, end, "stuff\\pc_legal_english.gsc");
            break;
    }
    memset(special, 0, sizeof(NUHSPECIAL));
    if (*scene != NULL) {
        NuSpecialFind(*scene, special, "legal", 1);
        if (NuSpecialExistsFn(special) != 0) {
            *matrix = *NuSpecialGetDrawMtx(special);
        }
    }
}

/* The language to choose, the legal text and the first text, until the game starts. */
void StartUpSequence(void) {
    WORLDINFO *world;
    float fade = 0.0f;
    NUGSCN *scene = NULL;
    int choose_language = g_unk0066bed0 != 0;
    NUHSPECIAL special = {NULL, NULL, NULL};
    float time;
    float last_time;
    float end;
    float y;
    int phase;
    int i;
    int j;
    NUMTX matrix;
    OLDGAMESAVE saves[6];
    char name[2048];
    FILE *file;

    if (g_unk0064f714 == 0) {
        LoadFont("stuff\\text\\starwars_font_j", &g_unk0066a3dc, &g_unk0066a3e0);
    } else {
        LoadFont("stuff\\text\\starwars_font", &g_unk0066a3dc, &g_unk0066a3e0);
    }
    pNuCam->mtx = numtx_identity;
    NuCameraSet(pNuCam);
    PLAYERCOUNT = 0;
    world = WORLD;
    WORLD = NULL;
    FRAMETIME = g_unk036f60b4;
    phase = 0;
    time = 0.0f;
    do {
        NuFrameBegin();
        NuCameraSet(pNuCam);
        ReadPads();
        UpdateGameMenu(GamePad, 0);
        switch (phase) {
            case 0:
                if (GAMEDEMO == 0) {
                    if (choose_language != 0) {
                        phase = 1;
                        fade = 0.0f;
                        time = 0.0f;
                        break;
                    } else {
                        LoadTextStrings();
                        phase = 2;
                    }
                } else {
                    LoadTextStrings();
                    phase = 3;
                    InitLegalScreen(&scene, &special, &matrix);
                }
                time = 0.0f;
                break;
            case 2:
                if (saveload_status == 1 && GameMenuLevel == 0) {
                    phase = 3;
                    time = 0.0f;
                    InitLegalScreen(&scene, &special, &matrix);
                }
                break;
            case 3:
                last_time = time;
                time += FRAMETIME;
                if (time < 0.5f) {
                    fade = time * 2.0f;
                    break;
                }
                end = g_unk0064f584 - 0.5f;
                if (time < end) {
                    if (last_time < 0.6f && time >= 0.6f) {
                        LoadPerm1();
                        time = g_unk0064f584 - 0.6f - 3.0f;
                        if (time < 0.6f) {
                            time = 0.6f;
                        }
                    }
                    fade = 1.0f;
                } else if (time < g_unk0064f584) {
                    fade = 1.0f - (time - end) * 2.0f;
                } else if (time < g_unk0064f584 + 0.1f) {
                    fade = 0.0f;
                } else {
                    if (scene != NULL) {
                        NuGScnRemove(scene);
                    }
                    time = 0.0f;
                    if (GAMEDEMO == 0) {
                        phase = 4;
                    } else {
                        phase = 5;
                        AutoLoadGame = 1;
                    }
                }
                break;
            case 4: {
                char default_path[] = "C:\\\\Program Files\\\\Giant\\\\LEGO Star Wars Game";
                char path[2048];

                FUN_0059ba90(path);
                for (i = 0; i < 2; ++i) {
                    char *folder;

                    if (i == 0) {
                        folder = default_path;
                    } else {
                        folder = path;
                    }
                    for (j = 0; j < 6; ++j) {
                        sprintf(name, "%s\\\\lsw_%d\\\\lsw.bin", folder, j);
                        file = fopen(name, "r");
                        if (file != NULL) {
                            fread(&saves[j], 1, sizeof(OLDGAMESAVE), file);
                            fclose(file);
                            saves[j].missing = 0;
                        } else {
                            saves[j].missing = 1;
                        }
                    }
                    for (j = 0; j < 6; ++j) {
                        if (saves[j].missing == 0) {
                            // The same counter as the loop over the folders, so one save that is found ends that loop.
                            for (i = 0; i < 5; ++i) {
                                Old_Game.purchased[i] |= saves[j].purchased[i];
                            }
                            for (i = 0; i < 22; ++i) {
                                if (saves[j].characters[i].unknown_0 != 0) {
                                    Old_Game.characters[i].unknown_0 = 1;
                                }
                            }
                            Old_Game.missing = 0;
                        }
                    }
                }
                phase = 5;
                time = 0.0f;
                AutoLoadGame = 1;
                break;
            }
            case 5:
                time += FRAMETIME;
                if (time >= 2.5f) {
                    phase = 6;
                }
                MenuReset();
                break;
        }
        FRAMETIME = NudxFw_ClockTickAndClampedFrameTime(g_unk036f60b4, g_unk036f60b4 * 5.0f);
        UpdateTimer(&GlobalTimer);
        menu_flash = NuFmod(GlobalTimer.time_elapsed_mod_seconds, 0.2f) < 0.1f;
        if (NOSOUND == 0) {
            NuSoundUpdate();
        }
        if (g_unk0066b928 == 0 && NuRndrBeginScene(1) != 0) {
            NuRndrClear(0xb00, 0, 1.0f);
            SetQFont2D();
            switch (phase) {
                case 1:
                    if (fade > 0.0f) {
                        y = -((g_unk036f6110 - 1) * MENUDY * 0.5f);
                        for (i = 0; i < g_unk036f6110; ++i) {
                            int r;
                            int g;
                            int b;

                            if (i == 0) {
                                if (menu_flash != 0) {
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
                            Text3DEx((unsigned char *)TTab[g_unk0064f718[i][1]], 0.0f, y, 1.0f, MENUTEXTSCALE, MENUTEXTSCALE, MENUTEXTSCALE,
                                     0, r, g, b, (int)(fade * 128.0f));
                            y += MENUDY;
                        }
                    }
                    break;
                case 3:
                    if (scene != NULL && NuSpecialExistsFn(&special) != 0 && fade > 0.0f) {
                        NuSpecialDrawAtAlpha(&special, &matrix, fade);
                    }
                    break;
                case 2:
                    DrawMenu(0);
                    break;
                case 5:
                case 6:
                    fade = time * 2.0f;
                    if (fade > 1.0f) {
                        fade = 1.0f;
                    }
                    StarWarsIntroText((int)(fade * 128.0f));
                    break;
            }
            NuRndrEndScene();
        }
        FRAMETIME = NuFrameEnd();
    } while (phase != 6);
    WORLD = world;
    char *padnames[32];
    char *names[24] = {"Move Left",
                       "Move Right",
                       "Move Up",
                       "Move Down",
                       NULL,
                       NULL,
                       NULL,
                       NULL,
                       "Tag",
                       "Special",
                       "Jump",
                       "Action",
                       NULL,
                       NULL,
                       NULL,
                       NULL,
                       "Character toggle up",
                       "Character toggle down",
                       NULL,
                       NULL,
                       "Start/pause",
                       NULL,
                       NULL,
                       NULL};

    padnames[0] = TTab[1250];
    padnames[1] = TTab[928];
    padnames[2] = NULL;
    api_pc_initialise(names, names, padnames);
}
