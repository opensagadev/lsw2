// from saga-pc src/legoapi/gamepads.cpp
#include "legogame/levels.h"

#include "legoapi/gamepads.h"
#include "legogame/game.h"
#include "legogame/missions.h"

#include <string.h>

extern "C" {
#include "legoapi/utilities.h"

    extern float FRAMETIME;

    void NuSoundStopRumble(void);
    extern int g_unk006439cc;
}

int GetMenuID(void);

extern "C" {
    extern GAMEOBJECT *player;

    extern int newgamecam;
    extern unsigned char g_unk03735f0c;
    extern int PLAYERCOUNT;
    extern int new_level;
    extern float Fade;
    extern int memcard_autosaveenabled;
    extern int memcard_autosavedisabled;
    extern int apisave_6c956c;
    extern float apisave_6c9570;
    extern float apisave_6c9574;
    extern int g_unk036f60d0;
    extern int pause_i_pad;
    extern int GameMenuLevel;
    void PauseGame(int index);
    int PlayersDropInOut(void);
    int NuPCReadPad(NUPAD *pad, int unknown);
}

GAMEPAD GamePad[64];
static NUPAD *g_unk00669c68; /* the pad that was read last */
static int g_unk00669c6c;    /* the pads are read in any state of the game */
unsigned char g_unk00669c70;
float g_unk0370fd00[2];
u16 g_unk0370fd08[2];
float g_unk0370fd10[2];
u16 g_unk0370e4e8[2];

void ClearGamePadDB(void) {
    GamePad[0].bound_pad->paddata_db = 0;
    GamePad[1].bound_pad->paddata_db = 0;
}

extern "C" void InitPads(void) {
    memset(GamePad, 0, sizeof(GamePad));
}

extern "C" int NoPad(int index, int ready) {
    int menu;
    if ((ready != 0 && !GamePad[index].input_ready) || GamePad[index].bound_pad->valid) {
        return 0;
    }
    menu = GetMenuID();
    if (menu == 2 || menu == 0x10) {
        return 0;
    }
    return 1;
}

extern "C" int ReadPad(int port) {
    GAMEPAD *gamepad = &GamePad[port];
    NUPAD *pad = gamepad->bound_pad;
    int mode;
    float x;
    float y;
    if (newgamecam != 0) {
        mode = 1;
    } else if (WORLD != NULL && WORLD->area_index == 0x1c && g_unk03735f0c == 4) {
        mode = 1;
    } else if (g_unk00669c6c != 0 || WORLD == NULL || WORLD->level_idx == 0xb1 || WORLD->level_idx == 0xb3 ||
               (WORLD->current_level != NULL && (WORLD->current_level->flags & LEVEL_STATUS) != 0) || WORLD->level_idx == 0xb2) {
        mode = 2;
    } else {
        mode = 1;
        if (port < PLAYERCOUNT && Player[port] != NULL) {
            mode = 2;
            if (!(Player[port]->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                mode = 3;
            }
        }
    }
    gamepad->left_held = 0;
    gamepad->left_pressed = 0;
    gamepad->right_held = 0;
    gamepad->right_pressed = 0;
    gamepad->buttons_held = 0;
    gamepad->buttons_pressed = 0;
    if (pad == NULL || NuPCReadPad(pad, 0) == 0) {
        if (mode != 1) {
            mode = 0;
        }
    } else if (mode != 1) {
        if (mode == 3) {
            gamepad->buttons_pressed |= pad->paddata_db & PADBIT_START;
        } else {
            gamepad->left_held = 0;
            x = pad->l_alg_x - 127.5f;
            if (x < -85.0f) {
                gamepad->left_held = PADBIT_LEFT;
            } else if (x > 85.0f) {
                gamepad->left_held = PADBIT_RIGHT;
            }
            y = pad->l_alg_y - 127.5f;
            if (y < -85.0f) {
                gamepad->left_held |= PADBIT_UP;
            } else if (y > 85.0f) {
                gamepad->left_held |= PADBIT_DOWN;
            }
            gamepad->left_pressed = (gamepad->left_previous ^ gamepad->left_held) & gamepad->left_held;
            gamepad->left_previous = gamepad->left_held;
            gamepad->right_held = 0;
            x = pad->r_alg_x - 127.5f;
            if (x < -85.0f) {
                gamepad->right_held = PADBIT_LEFT;
            } else if (x > 85.0f) {
                gamepad->right_held = PADBIT_RIGHT;
            }
            y = pad->r_alg_y - 127.5f;
            if (y < -85.0f) {
                gamepad->right_held |= PADBIT_UP;
            } else if (y > 85.0f) {
                gamepad->right_held |= PADBIT_DOWN;
            }
            gamepad->right_pressed = (gamepad->right_previous ^ gamepad->right_held) & gamepad->right_held;
            gamepad->right_previous = gamepad->right_held;
            gamepad->input_ready = 1;
            gamepad->buttons_held = pad->paddata;
            gamepad->buttons_pressed = pad->paddata_db;
            g_unk00669c68 = gamepad->bound_pad;
        }
    }
    return mode;
}

extern "C" void ReadPads(void) {
    int port;
    for (port = 0; port < 2; port++) {
        ReadPad(port);
    }
    g_unk00669c6c = 0;
}

extern "C" void StopPadMotors(void) {
    NuSoundStopRumble();
}

/* Pauses the game when the pad of a player is gone. */
static void FUN_00467e50(int index) {
    if (Paused == 0 && NoPad(index, 1) != 0 && g_unk006439cc == -1 && new_level == -1 && Fade == -0.1f && editor_active == 0 &&
        newgamecam == 0 && MiniCutCam == 0 && (WORLD->area_index != 0x1c || g_unk03735f0c != 4) &&
        (WORLD->area == NULL || (WORLD->area->flags & 2) == 0) &&
        (WORLD->current_level == NULL || (WORLD->current_level->flags & 0x20) == 0) && GetMenuID() == -1 &&
        (CUTSTOPGAME == 0 || CutSkippable(CutStopInfo) != 0) && CutSceneWaiting == 0) {
        PauseGame(index);
    }
}

extern "C" void DoInput(void) {
    int mode[2];
    int changed;
    int i;
    NUPAD *pad;
    GAMEOBJECT *object;
    if (memcard_autosaveenabled != 0 && memcard_autosavedisabled != 0 && (WORLD->area == NULL || (WORLD->area->flags & 2) == 0) &&
        g_unk006439cc == -1 && new_level == -1 && Fade == -0.1f && editor_active == 0 && newgamecam == 0 &&
        (WORLD->area_index != 0x1c || g_unk03735f0c != 4) && (CUTSTOPGAME == 0 || CutSkippable(CutStopInfo) != 0) && MiniCutCam == 0 &&
        CutSceneWaiting == 0) {
        if (GameMenu[GameMenuLevel].menu != -1 && MenuInMemoryCard() == 0) {
            NewMenu(0x3f3, 0, -1);
        } else if (Paused == 0) {
            for (i = 0; i < 2; i++) {
                if (Player[i] != NULL && (Player[i]->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                    PauseGame(i);
                    break;
                }
            }
        }
    }
    for (i = 0; i < 2; i++) {
        mode[i] = ReadPad(i);
    }
    changed = PlayersDropInOut();
    for (i = 0; i < 2; i++) {
        object = Player[i];
        pad = GamePad[i].bound_pad;
        if (newgamecam != 0 || (WORLD != NULL && WORLD->area_index == 0x1c && g_unk03735f0c == 4)) {
            continue;
        }
        if (mode[i] == 0 || mode[i] == 1) {
            if (object != NULL && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && MiniCutCam == 0) {
                FUN_00467e50(i);
            }
        } else if (changed == 0) {
            if (object != NULL && (!(object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) || object->player.character_context == 0x24)) {
                continue;
            }
            if ((pad->paddata_db & PADBIT_START) && object != NULL && g_unk006439cc == -1 && new_level == -1 && Fade == -0.1f &&
                editor_active == 0 && GameTimer.time_elapsed > 0.0f && WORLD->level_idx != 0xb1) {
                if (Paused == 0 && GameMenu[GameMenuLevel].menu == -1 && CutSceneWaiting == 0 &&
                    (CUTSTOPGAME == 0 || CutSkippable(CutStopInfo) != 0) && MiniCutCam == 0 && apisave_6c956c == 0 &&
                    !(apisave_6c9574 > 0.0f) && !(apisave_6c9570 > 0.0f) && g_unk036f60d0 > 0) {
                    PauseGame(i);
                    changed = 1;
                } else if (Paused != 0 && (pause_i_pad == -1 || i == pause_i_pad) && g_unk00669c70 == 0) {
                    ResumeGame(1);
                    RestoreOptions();
                }
            }
        }
    }
}

extern "C" float PadRotate(GAMEOBJECT *object) {
    GAMEPAD *pad;
    int index;
    int current_delta;
    int previous_delta;
    float turn;
    if (object == Player[0]) {
        index = 0;
    } else if (object == Player[1]) {
        index = 1;
    } else {
        return 0.0f;
    }
    pad = object->player.pad;
    if (pad->input_magnitude != 0.0f && g_unk0370fd10[index] != 0.0f && g_unk0370fd00[index] != 0.0f) {
        current_delta = RotDiff(g_unk0370e4e8[index], pad->input_angle);
        previous_delta = RotDiff(g_unk0370fd08[index], g_unk0370e4e8[index]);
        if ((current_delta < 0 && previous_delta < 0 && current_delta > -0x2000 && previous_delta > -0x2000) ||
            (current_delta > 0 && previous_delta > 0 && current_delta < 0x2000 && previous_delta < 0x2000)) {
            turn = current_delta * (1.0f / 65536.0f);
            return turn / FRAMETIME;
        }
    }
    return 0.0f;
}
