// from saga-pc src/legogame/speederchase.cpp
extern "C" {
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizforce.h"
#include "legoapi/levels.h"
#include "legoapi/obstacles.h"
#include "legoapi/parts.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/hint.h"
#include "legogame/players.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nuvec.h"
#include <string.h>

    extern unsigned char LevSfxFlag[12];
    int GoingForwardsAlongNarrowSock(GAMEOBJECT *object);
}

void InitTrooperCannons(WORLDINFO *world);
void UpdateTrooperCannons(WORLDINFO *world);
#include "legogame/levels.h"
#include "legogame/speederchase.h"

int players_going_forward = 1;
float speeder_ahead_time = 15.0f;
float speeder_midrange_time = 10.0f;
float speeder_kill_dist = 75.0f;
/* How far a speeder with all its hit points stays in front. */
float g_unk0064f4e0 = 5.0f;
int g_unk0064f4e4 = 1; /* use the new action */
float speeder_shootrate = 1.0f;
float speederfirerange = -1.0f;
SPEEDERCHASEVALUES speedervals[4] = {
    {9.0f, -3.0f, 1.5f, 5.0f, 10.0f, 0.5f, 5.0f},
    {-3.0f, -3.0f, 1.5f, 5.0f, 5.0f, 0.3f, 5.0f},
    {-3.0f, -3.0f, 1.5f, 5.0f, 2.0f, 0.3f, 5.0f},
    {4.0f, -3.0f, 1.5f, 5.0f, 10.0f, 0.5f, 5.0f},
};
float speeder_level_height = 1.0f;
float speeder_level_height_lerpf = 5.0f;
float zoom_ahead_extra_time = 5.0f;
float zoom_ahead_extra = 3.0f;
/* The same as in speedervals for the old action. */
float g_unk0064f570 = 10.0f;
float g_unk0064f574 = 0.5f;
float g_unk0064f578 = -3.0f;
float g_unk0064f57c = 1.5f;
float g_unk0064f580 = 5.0f;

int players_cannot_exit_speeder = 0;
float speeder_mode_ahead_timer = 0.0f;

void SpeederChaseA_Init(WORLDINFO *world) {
    InitLevChainChar(10, "atst_01");
    InitLevChainChar(16, "atst_02");
    LevGizObst[0] = Obstacle_Find(world, "fuel_bothlev");
    LevGizObst[1] = Obstacle_Find(world, "atat_launch");
    InitTrooperCannons(world);
    players_cannot_exit_speeder = 0;
    LevForceObj[0] = FindForceObject(world, "shieldgen_01_blow", NULL);
    LevForceObj[1] = FindForceObject(world, "shieldgen_01_blowb", NULL);
    LevForceObj[2] = FindForceObject(world, "shieldgen_01_blowc", NULL);
    LevForceObj[3] = FindForceObject(world, "shieldgen_01_blowd", NULL);
    LevForceObj[4] = FindForceObject(world, "shieldgen_02_blow", NULL);
    LevForceObj[5] = FindForceObject(world, "shieldgen_02_blowb", NULL);
    LevForceObj[6] = FindForceObject(world, "shieldgen_02_blowc", NULL);
    LevForceObj[7] = FindForceObject(world, "shieldgen_02_blowd", NULL);
    LevForceObj[8] = FindForceObject(world, "shieldgen_03_blow", NULL);
    LevForceObj[9] = FindForceObject(world, "shieldgen_03_blowb", NULL);
    LevForceObj[10] = FindForceObject(world, "shieldgen_03_blowc", NULL);
    LevForceObj[11] = FindForceObject(world, "shieldgen_03_blowd", NULL);
    LevForceObj[12] = FindForceObject(world, "shieldgen_04_blow", NULL);
    LevForceObj[13] = FindForceObject(world, "shieldgen_04_blowb", NULL);
    LevForceObj[14] = FindForceObject(world, "shieldgen_04_blowc", NULL);
    LevForceObj[15] = FindForceObject(world, "shieldgen_04_blowd", NULL);
    InitBikeParts();
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "clear1_ffield1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "clear1_ffield2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "clear2_ffield1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "clear2_ffield2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[4], "clear1_ffield1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[5], "clear3_ffield1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[6], "clear3_ffield2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[7], "clear4_ffield1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[8], "clear4_ffield2", 1);
    memset(LevSfxFlag, 0, 9);
}

void SpeederChaseA_Reset(WORLDINFO *world) {
    ResetTrooperCannons(world, 0xf);
    InitBikeParts();
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "SpeedersToKill", NULL);
    LevAIMessage[1] = CheckAIMessage(gizaimessagesys, "SpeedersKilled", NULL);
    LevAIMessage[2] = CheckAIMessage(gizaimessagesys, "Stage", NULL);
    LevAIMessage[3] = CheckAIMessage(gizaimessagesys, "Phase", NULL);
    LevAIMessage[4] = CheckAIMessage(gizaimessagesys, "KeepPlayersOnSpeeders", NULL);
    LevAIMessage[5] = CheckAIMessage(gizaimessagesys, "SpeederMode", NULL);
    players_going_forward = 1;
}

void SpeederChaseA_Update(WORLDINFO *world) {
    NUINSTANIM *animation;
    NUANIMDATA *data;
    NUVEC *position;
    int i;

    if (FreePlay != 0) {
        FinishObstCompleteLevel(0, 0, 1, 3.0f);
    } else {
        FinishObstPlayCutScene(0, 0, 1, 3.0f, "speederchase_outro");
    }
    UpdateTrooperCannons(world);
    if (LevAIMessage[4] != NULL && LevAIMessage[4]->val == 1.0f) {
        players_cannot_exit_speeder = 1;
    } else {
        players_cannot_exit_speeder = 0;
    }
    players_going_forward = 1;
    for (i = 0; i < 2; ++i) {
        if (Player[i] != NULL && Player[i]->player_controlled) {
            if (GoingForwardsAlongNarrowSock(Player[i]) == 0 || Player[i]->player.character_context == 0x2b) {
                players_going_forward = 0;
                break;
            }
        }
    }
    for (i = 0; i < 9; ++i) {
        animation = NuSpecialGetInstAnim(&LevHSpecial[i]);
        position = NuSpecialGetDrawPos(&LevHSpecial[i]);
        if (animation != NULL) {
            data = WORLD->current_gscn->instanimdata[animation->anim_ix];
            if (LevSfxFlag[i] == 0) {
                if (animation->ltime > 0.0f && animation->ltime != NuAnimEndFrameOld(data)) {
                    PlaySfx("env_laser_gate_on", position);
                    LevSfxFlag[i] = 1;
                }
            } else if (!animation->playing && animation->ltime == NuAnimEndFrameOld(data)) {
                PlaySfx("env_laser_gate_off", position);
                LevSfxFlag[i] = 0;
            } else {
                PlaySfx("env_laser_gate_lp", position);
            }
        }
    }
}

void SpeederChaseA_Panel(WORLDINFO *world) {
    i16 targets[10];
    unsigned char defeated[10] = {0};
    int count;
    int killed;
    int i;

    if (LevAIMessage[0] == NULL || LevAIMessage[1] == NULL || LevAIMessage[3] == NULL || LevAIMessage[3]->val != 1.0f ||
        !(LevAIMessage[0]->val > 0.0f)) {
        return;
    }
    count = (int)LevAIMessage[0]->val;
    if (count > 10) {
        count = 10;
    }
    killed = (int)LevAIMessage[1]->val;
    for (i = 0; i < count; ++i) {
        targets[i] = 0x19;
        if (i >= count - killed) {
            defeated[i] = 1;
        }
    }
    SpeederChase_DrawMeleeTargets(targets, defeated, count);
}

extern "C" {

    int ObjIsTargetSpeeder(GAMEOBJECT *object) {
        if (object->id != 0x19) {
            return 0;
        } else if (WORLD->level_idx != LEVEL_SPEEDERCHASEA) {
            return 0;
        } else if (object->player.rider == NULL) {
            return 0;
        } else {
            return object->player_index == -1;
        }
    }

    int SpeedersDroppedBack(void) {
        if (WORLD->level_idx == LEVEL_SPEEDERCHASEA && disable_narrow_socks == 0 && set_speedermode == 2) {
            return 1;
        }
        return 0;
    }
}

static void SpeederChase_SetMode(AISCRIPTPROCESS *processor, int mode) {
    set_speedermode = mode;
    processor->action_data1 = mode;
    processor->action_timer = 0.0f;
    speeder_hitpoints_lost = 0;
    speeder_mode_ahead_timer = 0.0f;
}

int Action_SpeederBeingChased2(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int param_count, int first_time,
                               float elapsed) {
    SOCK *sock = &WORLD->sock_sys->socks[1];
    GAMEOBJECT *object;
    GAMEOBJECT *reference;
    float base_speed;
    float distance;
    float error;
    float seek;
    int can_fire = 0;

    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
        if (first_time != 0) {
            object->run_speed_override = object->character_data->game_character->run_speed;
            set_speedermode = 0;
            processor->action_data1 = 0;
            processor->action_timer = 0.0f;
            speeder_mode_ahead_timer = 0.0f;
            speeder_hitpoints_lost = 0;
            processor->action_data2 = object->current_hp;
        }
        if (processor->action_data1 > 4) {
            processor->action_data1 = 0;
        }
        base_speed = object->character_data->game_character->run_speed;
        if (player->sock_position.sock_index == 1) {
            if (player2 != NULL) {
                error = MidDistanceFromSockStart(WORLD->sock_sys, &player2->sock_position) -
                        MidDistanceFromSockStart(WORLD->sock_sys, &player->sock_position);
                if (error > sock->loop_length * 0.5f) {
                    error -= sock->loop_length;
                } else if (error < sock->loop_length * -0.5f) {
                    error += sock->loop_length;
                }
                if (speedervals[processor->action_data1].distance < 0.0f) {
                    if (error > 0.0f) {
                        reference = player;
                    } else {
                        reference = player2;
                    }
                } else {
                    if (error > 0.0f) {
                        reference = player2;
                    } else {
                        reference = player;
                    }
                }
                distance = MidDistanceFromSockStart(WORLD->sock_sys, &object->sock_position) -
                           MidDistanceFromSockStart(WORLD->sock_sys, &reference->sock_position);
            } else {
                distance = MidDistanceFromSockStart(WORLD->sock_sys, &object->sock_position) -
                           MidDistanceFromSockStart(WORLD->sock_sys, &player->sock_position);
            }
            if (distance > sock->loop_length * 0.5f) {
                distance -= sock->loop_length;
            } else if (distance < sock->loop_length * -0.5f) {
                distance += sock->loop_length;
            }
            if (distance < speederfirerange) {
                can_fire = 1;
            }
            if (distance > speeder_kill_dist) {
                KillGameObject(object, KILL_REASON_REMOVED);
                return 1;
            }
            error = distance - speedervals[processor->action_data1].distance;
            if (processor->action_data1 == 0) {
                if (processor->action_timer < zoom_ahead_extra_time) {
                    error -= (zoom_ahead_extra_time - processor->action_timer) / zoom_ahead_extra_time * zoom_ahead_extra;
                }
                if (speeder_mode_ahead_timer < 2.0f) {
                    speeder_hitpoints_lost = 0;
                }
            }
        } else {
            error = 0.0f;
            distance = 0.0f;
        }
        if (error > 0.0f) {
            error = error / speedervals[processor->action_data1].behind_range;
            if (error > 1.0f) {
                error = 1.0f;
            }
            float rest = 1.0f - error;
            error *= speedervals[processor->action_data1].behind_speed;
            error += rest;
            seek = speedervals[processor->action_data1].behind_seek;
        } else {
            error = error / speedervals[processor->action_data1].ahead_range;
            if (error > 1.0f) {
                error = 1.0f;
            }
            float rest = 1.0f - error;
            error *= speedervals[processor->action_data1].ahead_speed;
            error += rest;
            seek = speedervals[processor->action_data1].ahead_seek;
        }
        object->run_speed_override = SeekValF(object->run_speed_override, error * base_speed, seek);
        if (processor->action_data3 == NULL) {
            if (distance > 0.0f) {
                processor->action_data3 = (void *)1;
            } else {
                processor->action_timer = 0.0f;
            }
        } else {
            speeder_mode_ahead_timer += elapsed;
        }
        if (processor->action_data1 == 1 || processor->action_data3 == NULL) {
            object->movement_spline_offset.y = SeekValF(object->movement_spline_offset.y, speeder_level_height, speeder_level_height_lerpf);
        } else {
            object->movement_spline_offset.y = SeekValF(object->movement_spline_offset.y, 0.0f, speeder_level_height_lerpf);
        }
        if (processor->action_data2 > object->current_hp) {
            speeder_hitpoints_lost++;
            processor->action_data2 = object->current_hp;
        }
        if (object->player.character_context != -1) {
            return 0;
        }
        if (processor->action_data1 != (u8)set_speedermode) {
            processor->action_data1 = (u8)set_speedermode;
            if (set_speedermode == 1) {
                processor->action_timer = 0.25f;
            } else {
                processor->action_timer = 0.0f;
            }
        }
        switch (processor->action_data1) {
            case 0:
                if (players_going_forward == 0) {
                    processor->action_timer = 0.0f;
                    return 0;
                }
                if (distance > speedervals[0].distance * 0.8f || processor->action_timer > 0.0f) {
                    if (speeder_hitpoints_lost < 2) {
                        processor->action_timer += elapsed;
                        if (!(processor->action_timer > speeder_ahead_time)) {
                            return 0;
                        }
                    }
                    SpeederChase_SetMode(processor, 1);
                    object->player.pad->buttons_pressed |= GAMEPAD_JUMP;
                    return 0;
                }
                break;
            case 1:
                if (players_going_forward == 0) {
                    SpeederChase_SetMode(processor, 0);
                    return 0;
                }
                if (distance < 0.0f) {
                    SpeederChase_SetMode(processor, 2);
                    return 0;
                }
                processor->action_timer -= elapsed;
                if (!(processor->action_timer > 0.0f) && processor->action_timer < -1.0f && player->player.character_context == 0x37) {
                    SpeederChase_SetMode(processor, 3);
                    return 0;
                }
                break;
            case 2:
                if (players_going_forward != 0) {
                    if (player->player.character_context == 0x37) {
                        SpeederChase_SetMode(processor, 3);
                    }
                    if (speeder_shootrate > 0.0f) {
                        processor->action_timer -= elapsed;
                        if (processor->action_timer <= 0.0f) {
                            processor->action_timer = (NuRandFloat() * speeder_shootrate) + (speeder_shootrate * 0.5f);
                            if (can_fire != 0) {
                                object->player.pad->buttons_pressed |= GAMEPAD_ACTION;
                                return 0;
                            }
                        }
                    }
                } else {
                    SpeederChase_SetMode(processor, 0);
                    return 0;
                }
                break;
            case 3:
                if (speeder_hitpoints_lost < 3) {
                    processor->action_timer += elapsed;
                    if (!(processor->action_timer > speeder_midrange_time)) {
                        return 0;
                    }
                }
                SpeederChase_SetMode(processor, 0);
                return 0;
        }
    }
    return 0;
}

int Action_SpeederBeingChased(AISYS *system, AISCRIPTPROCESS *processor, AIPACKET *packet, char **params, int param_count, int first_time,
                              float elapsed) {
    SOCK *sock;
    GAMEOBJECT *object;
    float speed;
    float distance;

    if (g_unk0064f4e4 != 0) {
        return Action_SpeederBeingChased2(system, processor, packet, params, param_count, first_time, elapsed);
    }
    sock = &WORLD->sock_sys->socks[1];
    if (packet != NULL && packet->apiobj != NULL && packet->apiobj->objptr != NULL) {
        object = (GAMEOBJECT *)packet->apiobj->objptr;
        if (first_time != 0) {
            object->run_speed_override = object->character_data->game_character->run_speed;
        }
        if (player->sock_position.sock_index == 1) {
            distance = MidDistanceFromSockStart(WORLD->sock_sys, &object->sock_position) -
                       MidDistanceFromSockStart(WORLD->sock_sys, &player->sock_position);
            distance -= NuFdiv((float)(object->current_hp - 1), (float)(object->max_hitpoints - 1)) * g_unk0064f4e0;
            if (distance > sock->loop_length * 0.5f) {
                distance -= sock->loop_length;
            } else if (distance < sock->loop_length * -0.5f) {
                distance += sock->loop_length;
            }
        } else {
            distance = 0.0f;
        }
        speed = object->character_data->game_character->run_speed;
        switch (processor->action_data1) {
            case 0:
                if (distance > g_unk0064f4e0) {
                    processor->action_data1 = 1;
                } else {
                    speed *= 2.0f;
                    break;
                }
            case 1:
                if (distance > speeder_kill_dist) {
                    KillGameObject(object, KILL_REASON_REMOVED);
                    return 1;
                }
                if (distance > 0.0f) {
                    distance /= g_unk0064f570;
                    if (distance > 1.0f) {
                        distance = 1.0f;
                    }
                    distance = g_unk0064f574 * distance + (1.0f - distance);
                } else {
                    distance /= g_unk0064f578;
                    if (distance > 1.0f) {
                        distance = 1.0f;
                    }
                    distance = g_unk0064f57c * distance + (1.0f - distance);
                }
                speed *= distance;
                break;
        }
        object->run_speed_override = SeekValF(object->run_speed_override, speed, g_unk0064f580);
    }
    return 0;
}

extern "C" {

    float SpeederChaseATATInOutMul(NUVEC *start, NUVEC *end) {
        float multiplier = NuVecXZDist(start, end, NULL) * 0.125f;

        if (multiplier > 1.0f) {
            multiplier = 1.0f;
        } else if (multiplier < 0.1f) {
            multiplier = 0.1f;
        }
        return multiplier;
    }
}
