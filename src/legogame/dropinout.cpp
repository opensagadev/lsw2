extern "C" {
#include "gameapi/gamelib/apiobject.h"
#include "legoapi/gameobject.h"
#include "legoapi/gamepads.h"
#include "legoapi/world.h"
}
#include "legoapi/timing.h"
#include "legogame/game.h"
#include "legogame/gamecam.h"
#include "legogame/gizmopickup.h"
#include "legogame/hub.h"
#include "legogame/levels.h"
#include "legogame/move.h"
#include "legogame/players.h"

extern "C" {
    extern float FRAMETIME;
    extern float TOGGLEHOLDTIME;
    extern float JoinInTime;
    extern float DropBackInDelay;
    extern float g_unk0066a8a0;
    extern unsigned char g_unk03713108[8];
    extern unsigned char g_unk03735f0c;

    extern int newgamecam;

    int TagCharacter(GAMEOBJECT *object, GAMEOBJECT *target);
    void pc_storescreendata(void);
    void SetHitPoints(GAMEOBJECT *obj, int hitpoints);
    void ResetForceLineOfSight(GAMEOBJECT *obj);
    void StartDropIn(GAMEOBJECT *object);
}
int GetMenuID(void);

#define ON_SCREEN(object)                                                                                                                  \
    ((object)->player.camera_screen_position.x > -0.85f && (object)->player.camera_screen_position.x < 0.85f &&                            \
     (object)->player.camera_screen_position.y > -0.85f && (object)->player.camera_screen_position.y < 0.85f)
#define FAR_OFF_SCREEN(object)                                                                                                             \
    ((object)->player.camera_screen_position.x < -1.0f || (object)->player.camera_screen_position.x > 1.0f ||                              \
     (object)->player.camera_screen_position.y < -1.0f || (object)->player.camera_screen_position.y > 1.0f)
#define ON_GROUND(object)                                                                                                                  \
    ((object)->ground_flags != 0 ||                                                                                                        \
     ((object)->player.jump_variant_state == 1 && (object)->character_data->game_character->hover_height > 0.0f))

/* Gives a player whose character is gone another one of the party. */
static void CheckForPlayersTurnedOff(void) {
    int i;
    int j;

    for (i = 0; i < 2; i++) {
        if (Player[i] != NULL && !(Player[i]->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE) &&
            !(Player[i]->flags_1fc_word & APIOBJECT_FLAG_CHARACTER)) {
            for (j = 2; j < 8; j++) {
                if (Player[j] != NULL && !Player[j]->tag_disabled && !Player[j]->cannot_drop_in &&
                    Player[j]->player.character_context != 0x25 && Player[j]->player.character_context != CHARACTER_CONTEXT_BIG_JUMP &&
                    ON_GROUND(Player[j])) {
                    TagCharacter(Player[i], Player[j]);
                }
            }
        }
    }
}

/* Lets players join when they press start, and drops out those who are left behind. */
extern "C" int PlayersDropInOut(void) {
    GAMEOBJECT *obj;
    int force_join = 0;
    int changed = 0;
    int menu;
    int drop;
    int joined;
    int i;
    int j;

    CheckForPlayersTurnedOff();
    if (newgamecam) {
        return 0;
    }
    if (WORLD != NULL && WORLD->area_index == 0x1c && g_unk03735f0c == 4) {
        return 0;
    }
    menu = GetMenuID();
    if (!Paused && menu == -1 && drop_back_in_timer > 0.0f) {
        drop_back_in_timer -= FRAMETIME;
        if (drop_back_in_timer < 0.0f) {
            drop_back_in_timer = 0.0f;
            for (i = 0; i < 8; i++) {
                if (Player[i] != NULL && (Player[i]->flags_ef0 & 0x40000) && !(Player[i]->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                    if (Player[i]->player.camera_screen_position.z < 1.0f) {
                        force_join = 1;
                    }
                    break;
                }
            }
        }
    }
    for (i = 0; i < 2; i++) {
        obj = Player[i];
        if (!(((GamePad[i].buttons_pressed & PADBIT_START) && !MiniCutCam) || drop_back_in_timer > 0.0f || force_join)) {
            continue;
        }
        if (obj == NULL || Paused || menu != -1 || (obj->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
            continue;
        }
        joined = 0;
        if ((VehicleArea && obj->player.character_context != 0x25) ||
            (!CUTSTOPGAME && MiniCutCam != 2 && !obj->tag_disabled && !obj->cannot_drop_in && obj->player.character_context != 0x25 &&
             obj->player.character_context != CHARACTER_CONTEXT_BIG_JUMP && ((obj->model_draw_result && ON_SCREEN(obj)) || force_join) &&
             (force_join || obj->ground_flags != 0 || obj->id == 0x19 ||
              (obj->player.jump_variant_state == 1 && obj->character_data->game_character->hover_height > 0.0f)))) {
            joined = 1;
        } else {
            for (j = 2; j < 8; j++) {
                GAMEOBJECT *target = Player[j];

                if (target != NULL &&
                    ((VehicleArea && obj->player.character_context != 0x25) ||
                     (!CUTSTOPGAME && MiniCutCam != 2 && !target->tag_disabled && !target->cannot_drop_in &&
                      target->player.character_context != 0x25 && target->player.character_context != CHARACTER_CONTEXT_BIG_JUMP &&
                      target->model_draw_result && ON_GROUND(target) && ON_SCREEN(target))) &&
                    TagCharacter(obj, target)) {
                    obj = target;
                    joined = 1;
                    break;
                }
            }
        }
        if (joined) {
            obj->flags_1fc_word |= APIOBJECT_FLAG_PLAYER_ACTIVE;
            obj->player.hud_icon_timer = 2.0f;
            obj->player.input_toggle_hold_time = TOGGLEHOLDTIME;
            pc_storescreendata();
            JoinInTime = 0.0f;
            changed = 1;
            SetHitPoints(obj, g_unk03713108[i]);
            ResetForceLineOfSight(obj);
            obj->flags_ef0 &= ~0x30000;
            obj->camera_blocked_time = 0.0f;
            if (MiniCutCam != 2 && !VehicleArea) {
                GameCam_Blend(GameCam, 1.0f, 0.0f, 1);
            }
            if (VehicleArea && obj->player.character_context != 0x25) {
                StartDropIn(obj);
            }
            obj->flags_ef0 |= 0x10;
            PlaySfx("SwChar", &obj->collision_position);
            drop_back_in_timer = 0.0f;
            force_join = 0;
        } else {
            if (!VehicleArea) {
                if (drop_back_in_timer == 0.0f && !force_join) {
                    drop_back_in_timer = DropBackInDelay;
                }
                if (GamePad[i].buttons_pressed & PADBIT_START) {
                    obj->flags_ef0 |= 0x40000;
                }
            }
        }
    }
    if (!VehicleArea && !CUTSTOPGAME && !MiniCutCam && menu != 0xb && menu != 0xa && menu != 0xc && menu != 9) {
        drop = -1;
        for (i = 0; i < 2; i++) {
            obj = Player[i];
            if (obj == NULL || obj->dead || obj->player.character_context == 0x2c ||
                obj->player.character_context == CHARACTER_CONTEXT_BIG_JUMP) {
                continue;
            }
            if (obj->flags_ef0 & 0x40000) {
                if (ON_SCREEN(obj) && obj->player.camera_screen_position.z < 1.0f) {
                    for (j = 0; j < 8; j++) {
                        if (Player[j] != NULL) {
                            Player[j]->flags_ef0 &= ~0x40000;
                        }
                    }
                } else if (obj->player.keep_time >= 2.0f) {
                    continue;
                } else if ((obj->model_draw_result || !FAR_OFF_SCREEN(obj)) && !obj->tag_disabled && !obj->cannot_drop_in) {
                    drop_back_in_timer = 0.000001f;
                }
            } else if (Player[0] != NULL && (Player[0]->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE) && Player[1] != NULL &&
                       (Player[1]->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
                if (obj->player.keep_time >= 2.0f || (!obj->model_draw_result && FAR_OFF_SCREEN(obj))) {
                    drop = i;
                }
            }
        }
        if (drop != -1 && BonusWinner == -1 && (WORLD->level_idx != 0xb0 || g_unk0066a8a0 <= 0.0f)) {
            drop_back_in_timer = DropBackInDelay;
            DropOut(drop, 0, 1);
        }
    }
    return changed;
}
