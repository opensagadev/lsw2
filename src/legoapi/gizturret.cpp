// from saga-pc src/legoapi/gizturret.cpp
extern "C" {
#include <stdlib.h>
#include <string.h>
#include "gameapi/gamelib/NewTerrain.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/bolts.h"
#include "legoapi/gameobject.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizforce.h"
#include "legoapi/gizturret.h"
#include "legoapi/levels.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/gamecam.h"
#include "legogame/players.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"
}

extern "C" GIZTURRETSYS *CreateTurretSys(VARIPTR *buffer, VARIPTR *buffer_end, void *data) {
    GIZTURRETSYS *system;
    unsigned int end;

    buffer->intaddr = (buffer->intaddr + 3) & ~3;
    system = (GIZTURRETSYS *)buffer->voidptr;
    end = (unsigned int)(system + 1);
    if (end >= buffer_end->intaddr) {
        return NULL;
    }
    buffer->intaddr = end;
    if (system != NULL) {
        memset(system, 0, sizeof(GIZTURRETSYS));
        system->scene = (NUGSCN *)data;
    }
    return system;
}

extern "C" {
    float g_unk0064f758 = 0.2f;
    int g_unk0064f75c = 5461;
    u16 g_unk0064f760 = 1024;
}

/* The character that a turret shoots at: the nearest one in front of it. */
GAMEOBJECT *GetTurretTgt(GIZTURRET *turret, NUMTX *matrix) {
    GAMEOBJECT *best = NULL;
    float best_distance = 1000000000.0f;
    NUVEC forward = {0.0f, 0.0f, -1.0f};
    GAMEOBJECT *object;
    NUVEC direction;
    float distance;
    float scale;
    int i;

    NuVecMtxRotate(&forward, &forward, matrix);
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; ++i, ++object) {
        if ((object->flags_1fc_word & 1) != 0 && (object->flags_1fc_word & 0x1000) != 0 && object->dead == 0 &&
            (object->flags_1f8 & 1) != 0 && object->model_draw_result != 0) {
            distance = NuVecDistSqr(&object->collision_position, (NUVEC *)&matrix->_30, &direction);
            if (distance < best_distance) {
                scale = NuFsqrt(distance);
                if (scale > 0.0f) {
                    scale = 1.0f / scale;
                } else {
                    scale = 0.0f;
                }
                direction.x *= scale;
                direction.y *= scale;
                direction.z *= scale;
                if (NuVecDot(&direction, &forward) > NU_COS_LUT(g_unk0064f75c)) {
                    best_distance = distance;
                    best = object;
                }
            }
        }
    }
    return best;
}

static float DistanceSqr(NUVEC *a, NUVEC *b) {
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;

    return dx * dx + dy * dy + dz * dz;
}

extern "C" {

    NUVEC *GetTurretPos(GIZTURRET *turret) {
        NUMTX *matrix;

        if (turret != NULL && !turret->destroyed && NuSpecialGetVisibilityFn(&turret->special) != 0) {
            matrix = NuSpecialGetMtx(&turret->special);
            return (NUVEC *)&(NuSpecialExistsFn(&turret->gun_special) != 0 ? NuSpecialGetMtx(&turret->gun_special) : matrix)->_30;
        }
        return NULL;
    }

    /* Each frame one turret chooses who it shoots at. */
    void TurretOpponentSelection(GIZTURRETSYS *system, int goody_count, GAMEOBJECT ***goodies, int baddy_count, GAMEOBJECT ***baddies) {
        GAMEOBJECT *selected = NULL;
        float selected_distance = 1000000000.0f;
        GAMEOBJECT ***candidates;
        GAMEOBJECT *candidate;
        GIZTURRET *turret;
        NUVEC *position;
        unsigned int flag;
        float distance;
        int count;
        int i;

        if (system == NULL) {
            return;
        }
        if (system->cursor >= system->count) {
            system->cursor = 0;
            return;
        }
        turret = &system->turrets[system->cursor];
        if (turret != NULL && !turret->destroyed && NuSpecialGetVisibilityFn(&turret->special) != 0) {
            position = GetTurretPos(turret);
            if ((turret->flags & 0x2000) != 0) {
                count = baddy_count;
                candidates = baddies;
            } else {
                count = goody_count;
                candidates = goodies;
            }
            if (count != 0 && candidates != NULL) {
                for (i = 0; i < count; ++i) {
                    candidate = *candidates[i];
                    if (turret->fire_range != 0.0f && (candidate->character_data->model_flags & 0x80000) != 0) {
                        continue;
                    }
                    if ((turret->flags & 0x4000) != 0 && candidate->player.rider == NULL) {
                        continue;
                    }
                    distance = NuVecDistSqr(&candidate->collision_position, position, NULL);
                    if ((turret->flags & 0x800) != 0) {
                        if (!(distance < turret->view_range * turret->view_range)) {
                            continue;
                        }
                        if (selected != NULL) {
                            flag = candidate->character_data->model_flags & 0x10;
                            if (flag == 0 || (selected->character_data->model_flags & 0x10) != 0) {
                                if (flag != (selected->character_data->model_flags & 0x10)) {
                                    continue;
                                }
                                if (!(distance < selected_distance)) {
                                    continue;
                                }
                            }
                        }
                    } else if ((turret->flags & 0x200) != 0) {
                        if (!(distance < turret->view_range * turret->view_range)) {
                            continue;
                        }
                        if (selected != NULL) {
                            flag = candidate->player_controlled;
                            if (flag == 0 || (selected->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) != 0) {
                                if (flag != selected->player_controlled) {
                                    continue;
                                }
                                if (!(distance < selected_distance)) {
                                    continue;
                                }
                            }
                        }
                    } else if (!(distance < turret->view_range * turret->view_range) || !(distance < selected_distance)) {
                        continue;
                    }
                    selected_distance = distance;
                    selected = candidate;
                }
            }
            if (selected != NULL) {
                turret->opponent = selected;
            } else {
                turret->opponent = NULL;
            }
            if (++system->cursor >= system->count) {
                system->cursor = 0;
            }
        } else if (++system->cursor >= system->count) {
            system->cursor = 0;
        }
    }

    /* A random angle up to the spread either way. */
    static __inline int RandomSpread(float spread) {
        return (int)(spread - NuRandFloat() * spread * 2.0f);
    }

    /* Aims the turrets, turns their models and lets them shoot. */
    void UpdateTurretSys(GIZTURRETSYS *system, float elapsed) {
        int averaged = 0;
        GIZTURRET *turret;
        BOLTTYPE *bolt_type;
        GAMEOBJECT *autoaim_target;
        NUMTX *draw;
        NUMTX *base;
        NUMTX *gun_draw;
        NUMTX *gun_base;
        NUMTX *reference;
        NUVEC *target_position;
        NUVEC *target_velocity;
        NUVEC *position;
        GAMEPAD *pad;
        NUMTX muzzle_matrix;
        NUMTX direction_matrix;
        NUVEC direction;
        NUVEC local;
        NUANGVEC angles;
        char name[16];
        float distance;
        float pitch_rate;
        float yaw_rate;
        float spread;
        u16 old_pitch;
        u16 old_yaw;
        int desired_pitch;
        int desired_yaw;
        int should_fire;

        int angle;
        int scatter_pitch;
        int scatter_yaw;
        int barrels;
        int sound_barrel;
        int i;
        int j;

        g_unk036f604c[1] = 0;
        g_unk036f604c[0] = 0;
        turret = system->turrets;
        for (i = 0; i < system->count; ++i, ++turret) {
            autoaim_target = NULL;
            if (!turret->destroyed && NuSpecialGetVisibilityFn(&turret->special) != 0) {
                bolt_type = GetBoltTypeByID(turret->bolt_type, WORLD);
                draw = NuSpecialGetDrawMtx(&turret->special);
                base = NuSpecialGetMtx(&turret->special);
                should_fire = 0;
                if (NuSpecialExistsFn(&turret->gun_special) != 0) {
                    gun_base = NuSpecialGetMtx(&turret->gun_special);
                    gun_draw = NuSpecialGetDrawMtx(&turret->gun_special);
                    reference = gun_base;
                } else {
                    gun_base = NULL;
                    gun_draw = NULL;
                    reference = base;
                }
                turret->fire_timer -= elapsed;
                if (turret->fire_timer < 0.0f) {
                    turret->fire_timer = 0.0f;
                }
                if (WORLD->level_idx == 0x24) {
                    desired_pitch = turret->min_x_rot > 0 ? turret->min_x_rot : (turret->max_x_rot < 0 ? turret->max_x_rot : 0);
                    desired_yaw = turret->min_y_rot > 0 ? turret->min_y_rot : (turret->max_y_rot < 0 ? turret->max_y_rot : 0);
                } else {
                    desired_yaw = 0;
                    desired_pitch = 0;
                }
                if (turret->controller != NULL) {
                    if (turret->controller->player.takeover_source != NULL &&
                        (turret->controller->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) != 0) {
                        pad = turret->controller->player.pad;
                        pitch_rate = -(pad->input_direction_x * turret->x_turn_factor);
                        if (pitch_rate < 0.0f) {
                            desired_pitch = turret->max_x_rot;
                            pitch_rate = -pitch_rate;
                        } else if (pitch_rate > 0.0f) {
                            desired_pitch = turret->min_x_rot;
                        } else {
                            desired_pitch = turret->pitch;
                        }
                        yaw_rate = -(pad->input_direction_z * turret->y_turn_factor);
                        if (yaw_rate < 0.0f) {
                            desired_yaw = turret->max_y_rot;
                            yaw_rate = -yaw_rate;
                        } else if (yaw_rate > 0.0f) {
                            desired_yaw = turret->min_y_rot;
                        } else {
                            desired_yaw = turret->yaw;
                        }
                        old_pitch = turret->pitch;
                        old_yaw = turret->yaw;
                        turret->pitch = SeekRot(turret->pitch, desired_pitch, pitch_rate);
                        turret->yaw = SeekRot(turret->yaw, desired_yaw, yaw_rate);
                        if (WORLD->level_idx == 0x24 && gun_draw != NULL) {
                            if (abs(RotDiff(old_yaw, turret->yaw)) > FRAMETIME * 910.0f) {
                                PlaySfx("Turret_YawLp", (NUVEC *)&gun_draw->_30);
                            } else if (abs(RotDiff(old_pitch, turret->pitch)) > FRAMETIME * 910.0f) {
                                PlaySfx("Turret_PitchLp", (NUVEC *)&gun_draw->_30);
                            }
                        }
                        if (averaged == 0) {
                            g_unk036f604c[1] = RotDiff(0, turret->pitch) * 0.05f;
                            g_unk036f604c[0] = RotDiff(0, turret->yaw) * 0.05f;
                            averaged = 1;
                        } else if (averaged == 1) {
                            g_unk036f604c[1] += (RotDiff(g_unk036f604c[1], RotDiff(0, turret->pitch) * 0.05f) * 0.5f);
                            g_unk036f604c[0] += (RotDiff(g_unk036f604c[0], RotDiff(0, turret->yaw) * 0.05f) * 0.5f);
                        }
                        if (turret->fire_timer > 0.0f && (turret->controller->player.pad->buttons_pressed & GAMEPAD_ACTION) != 0) {
                            if (turret->fire_timer > turret->fire_interval * g_unk0064f758) {
                                turret->fire_timer = turret->fire_interval * g_unk0064f758;
                            }
                            turret->fire_pending = 1;
                        }
                        if (turret->fire_timer == 0.0f &&
                            ((turret->controller->player.pad->buttons_held & GAMEPAD_ACTION) != 0 || turret->fire_pending != 0)) {
                            should_fire = 1;
                            if (turret->fire_pending != 0) {
                                turret->fire_timer = turret->fire_interval * g_unk0064f758;
                            } else {
                                turret->fire_timer = turret->fire_interval;
                            }
                            turret->fire_pending = 0;
                            if (WORLD->level_idx == 0x24) {
                                autoaim_target = GetTurretTgt(turret, draw);
                            }
                        }
                    } else {
                        turret->pitch = SeekRot(turret->pitch, desired_pitch, turret->x_turn_factor);
                        turret->yaw = SeekRot(turret->yaw, desired_yaw, turret->y_turn_factor);
                        turret->fire_pending = 0;
                    }
                } else {
                    target_velocity = NULL;
                    target_position = NULL;
                    if ((turret->flags & 1) == 0) {
                        if ((turret->flags & 0x40) != 0) {
                            desired_pitch = turret->disabled_rot_x;
                            desired_yaw = turret->disabled_rot_y;
                        } else if ((turret->flags & 0x1002) == 0x1002) {
                            if ((turret->flags & 0x400) == 0 || NuSpecialGetOnScreenFn(&turret->special) != 0) {
                                if (turret->fire_timer == 0.0f) {
                                    turret->fire_timer = (NuRandFloat() + 0.5f) * turret->fire_interval;
                                    should_fire = 1;
                                }
                            }
                        } else {
                            if (turret->opponent != NULL) {
                                target_position = &turret->opponent->collision_position;
                                target_velocity = &turret->opponent->velocity;
                                distance = NuVecDistSqr(target_position, (NUVEC *)&reference->_30, &local);
                            } else if (WORLD->level_idx == 0x56) {
                                NuStrCpy(name, NuSpecialGetName(&turret->special));
                                name[0] = name[4];
                                name[1] = 0;
                                switch (NuAToI(name)) {
                                    case 1:
                                        target_position = NuSpecialGetDrawPos(&g_unk0370fd60[6]);
                                        break;
                                    case 2:
                                        target_position = NuSpecialGetDrawPos(&g_unk0370fd60[4]);
                                        break;
                                    case 3:
                                        target_position = NuSpecialGetDrawPos(&g_unk0370fd60[2]);
                                        break;
                                    case 4:
                                        target_position = NuSpecialGetDrawPos(&g_unk0370fd60[0]);
                                        break;
                                    default:
                                        target_position = NuSpecialGetDrawPos(&g_unk0370fd60[0]);
                                        break;
                                }
                                distance = 1.0f;
                            } else {
                                turret->pitch = SeekRot(turret->pitch, 0, turret->x_turn_factor);
                                turret->yaw = SeekRot(turret->yaw, 0, turret->y_turn_factor);
                                turret->fire_pending = 0;
                            }
                            if (target_position != NULL) {
                                if ((turret->flags & 0x100) != 0 && target_velocity != NULL) {
                                    CalculateInterceptVector((NUVEC *)&reference->_30, target_position, target_velocity, bolt_type->speed,
                                                             &direction, NULL);
                                } else {
                                    NuVecSub(&direction, target_position, (NUVEC *)&reference->_30);
                                }
                                if ((turret->flags & 0x1002) != 0x1002) {
                                    NuVecInvMtxRotate(&local, &direction, reference);
                                    if ((turret->flags & 0x1000) == 0) {
                                        angle = NuAtan2(-local.x, -local.z) * 10430.378f;
                                        desired_yaw = NuAngAdd(angle, 0);
                                        if (turret->max_y_rot != 0 && desired_yaw > turret->max_y_rot) {
                                            desired_yaw = turret->max_y_rot;
                                        } else if (turret->min_y_rot != 0 && desired_yaw < turret->min_y_rot) {
                                            desired_yaw = turret->min_y_rot;
                                        }
                                    }
                                    if ((turret->flags & 2) == 0) {
                                        if (gun_base != NULL) {
                                            local.y -= turret->base_matrix._31;
                                            NuVecInvMtxRotate(&local, &local, &turret->base_matrix);
                                            local.y -= turret->fire_offset[0].y;
                                        }
                                        spread = NuFsqrt(local.x * local.x + local.z * local.z);
                                        angle = NuAtan2(local.y, spread) * 10430.378f;
                                        desired_pitch = NuAngAdd(angle, 0);
                                        if (turret->max_x_rot != 0 && desired_pitch > turret->max_x_rot) {
                                            desired_pitch = turret->max_x_rot;
                                        } else if (turret->min_x_rot != 0 && desired_pitch < turret->min_x_rot) {
                                            desired_pitch = turret->min_x_rot;
                                        }
                                    }
                                }
                                if ((turret->flags & 0x400) == 0 || NuSpecialGetOnScreenFn(&turret->special) != 0) {
                                    if (distance < turret->fire_range * turret->fire_range && turret->fire_timer == 0.0f) {
                                        turret->fire_timer = (NuRandFloat() + 0.5f) * turret->fire_interval;
                                        should_fire = 1;
                                    }
                                }
                            }
                        }
                    }
                    if ((turret->flags & 4) != 0) {
                        turret->pitch = desired_pitch;
                        turret->yaw = desired_yaw;
                    } else {
                        turret->pitch = SeekRot(turret->pitch, desired_pitch, turret->x_turn_factor);
                        turret->yaw = SeekRot(turret->yaw, desired_yaw, turret->y_turn_factor);
                    }
                }
                if (gun_base != NULL) {
                    *gun_draw = *gun_base;
                    if (turret->yaw != 0) {
                        NuMtxPreRotateY(gun_draw, turret->yaw);
                    }
                    NuMtxMul(draw, &turret->base_matrix, gun_draw);
                    if (turret->pitch != 0 && (turret->flags & 2) == 0) {
                        NuMtxPreRotateX(draw, turret->pitch);
                    }
                } else {
                    *draw = *base;
                    if (turret->yaw != 0) {
                        NuMtxPreRotateY(draw, turret->yaw);
                    }
                    if (turret->pitch != 0 && (turret->flags & 2) == 0) {
                        NuMtxPreRotateX(draw, turret->pitch);
                    }
                }
                NuSpecialUpdate(&turret->special);
                NuSpecialUpdate(&turret->gun_special);
                if (turret->sfx_move != -1) {
                    position = (NUVEC *)&reference->_30;
                    if (player != NULL &&
                        ((DistanceSqr(position, &player->collision_position) < 9.0f && player->model_draw_result != 0) ||
                         (player2 != NULL && DistanceSqr(position, &player2->collision_position) < 9.0f &&
                          player2->model_draw_result != 0)) &&
                        (abs((u16)desired_pitch - (u16)turret->pitch) > g_unk0064f760 ||
                         abs((u16)desired_yaw - (u16)turret->yaw) > g_unk0064f760)) {
                        PlaySfxById(turret->sfx_move, position);
                    }
                }
                if (should_fire && (MiniCutCam == 0 || WORLD->level_idx == 0x56)) {
                    barrels = (turret->flags & 8) != 0 ? 2 : 1;
                    if (turret->sfx_fire != -1) {
                        PlaySfxById(turret->sfx_fire, (NUVEC *)&reference->_30);
                        BoltNoSfx = 1;
                    }
                    if (bolt_type->random_angle != 0) {
                        int *random_angle = &bolt_type->random_angle;
                        scatter_pitch = RandomSpread(*random_angle) / 2;
                        scatter_yaw = RandomSpread(*random_angle);
                    } else {
                        scatter_pitch = 0;
                        scatter_yaw = 0;
                    }
                    if (WORLD->level_idx == 0x24) {
                        GameCam_Judder(GameCam, 0.1f, 0, NULL);
                        NewRumbleAllPlayers(0.5f, 0.0f, 1);
                    }
                    if (barrels > 1) {
                        sound_barrel = qrand() / (0xffff / barrels + 1);
                    } else {
                        sound_barrel = 0;
                    }
                    for (j = 0; j < barrels; ++j) {
                        muzzle_matrix = *draw;
                        if (turret->fire_offset[j].x != 0.0f || turret->fire_offset[j].y != 0.0f || turret->fire_offset[j].z != 0.0f) {
                            NuMtxPreRotateY(&muzzle_matrix, 0x8000);
                            NuMtxPreTranslate(&muzzle_matrix, &turret->fire_offset[j]);
                        }
                        direction_matrix = *draw;
                        if ((turret->flags & 2) != 0) {
                            NuMtxPreRotateX(&direction_matrix, turret->pitch);
                        }
                        NuMtxPreRotateY(&direction_matrix, 0x8000);
                        if (bolt_type->random_angle != 0) {
                            NuMtxPreRotateX(&direction_matrix, scatter_pitch);
                            NuMtxPreRotateY(&direction_matrix, scatter_yaw);
                        }
                        if (autoaim_target != NULL) {
                            CalculateInterceptVector((NUVEC *)&muzzle_matrix._30, &autoaim_target->collision_position,
                                                     &autoaim_target->velocity, bolt_type->speed, &direction, NULL);
                            FindAnglesXY(&direction, NULL, NULL);
                            angles.x = temp_zrot;
                            angles.y = temp_yrot;
                            NuMtxSetRotationXYVU0(&direction_matrix, &angles);
                        }
                        int owner = turret->controller != NULL ? 4 : 2;
                        if (j != sound_barrel) {
                            BoltNoSfx = 1;
                        }
                        AddBolt(NULL, (NUVEC *)&muzzle_matrix._30, &direction_matrix, turret->bolt_type, owner);
                    }
                }
            }
        }
    }

    GIZTURRET *CreateTurret(GIZTURRETSYS *system, char *name, int unknown) {
        GIZTURRET *turret = NULL;
        NUHSPECIAL special;

        if (system != NULL && system->count < MAX_TURRETS && NuSpecialFind(system->scene, &special, name, 1) != 0) {
            turret = &system->turrets[system->count++];
            if (turret != NULL) {
                turret->special = special;
                turret->unknown_d0 = unknown;
                turret->fire_interval = 1.0f;
                turret->view_range = 70.0f;
                turret->fire_range = 50.0f;
                turret->hitpoints = 1;
                turret->x_turn_factor = 8.0f;
                turret->y_turn_factor = 8.0f;
            }
        }
        return turret;
    }

    /* A bolt hits a turret. */
    void HitTurret(GIZTURRETSYS *system, GIZTURRET *turret, NUVEC *position, int player, int damage) {
        GIZFORCEBLOWUP *blowup;
        float judder;
        int found;
        int i;

        if (turret->disabled || (signed char)turret->hitpoints <= 0) {
            return;
        }
        if (damage == -1) {
            turret->hitpoints = 0;
        } else {
            turret->hitpoints -= damage;
        }
        found = 0;
        blowup = NULL;
        i = 0;
        while (!found && i < WORLD->blownup_count) {
            blowup = (GIZFORCEBLOWUP *)WORLD->blownups[i];
            if (NuSpecialCompare(&blowup->force->special, &turret->special) != 0 ||
                NuSpecialCompare(&blowup->force->special, &turret->gun_special) != 0) {
                found = 1;
            } else {
                ++i;
            }
        }
        if ((signed char)turret->hitpoints <= 0) {
            if (found) {
                BlowUpForceObject(blowup->force, 1, player);
                if (WORLD->level_idx == 0x56) {
                    PlaySfx("exp_asteroid", NULL);
                }
            }
            turret->hitpoints = 0;
            judder = qrand() < 0x8000 ? 0.4f : -0.4f;
            GameCam_Judder(GameCam, judder, 2, NULL);
            NewRumbleAllPlayers(1.0f, 0.0f, 0);
            if ((turret->flags & 0x20) != 0) {
                turret->flags |= 0x40;
                NuSpecialSetVisibility(&turret->special, 1);
            } else {
                if (!found) {
                    NuSpecialSetVisibility(&turret->special, 0);
                }
                turret->destroyed = 1;
            }
        } else {
            if (found) {
                AddBlowUpParts(blowup, NULL);
            }
            if (player != -1 && (Player[player]->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) != 0) {
                NewBuzz(Player[player]->player.pad->bound_pad, 0.1f);
            }
        }
    }

    void StoreProgressTurrets(WORLDINFO *world) {
        GIZTURRETSYS *system;
        int i;

        if (world == NULL || world->level_progress == NULL || world->turret_sys == NULL) {
            return;
        }
        system = world->turret_sys;
        world->level_progress->destroyed_turrets = 0;
        for (i = 0; i < system->count; ++i) {
            if (system->turrets[i].destroyed) {
                world->level_progress->destroyed_turrets |= 1 << i;
            }
        }
    }

    void ResetTurrets(WORLDINFO *world) {
        GIZTURRETSYS *system;
        GIZTURRET *turret;
        int i;

        if (world == NULL) {
            return;
        }
        system = world->turret_sys;
        if (system == NULL) {
            return;
        }
        turret = system->turrets;
        for (i = 0; i < system->count; ++i, ++turret) {
            NuSpecialSetDrawMtx(&turret->special, NuSpecialGetMtx(&turret->special));
            turret->yaw = 0;
            turret->pitch = 0;
            turret->fire_pending = 0;
            if (world->level_progress != NULL && (world->level_progress->destroyed_turrets & (1 << i)) != 0) {
                system->turrets[i].destroyed = 1;
                NuSpecialSetVisibility(&turret->special, 0);
            } else {
                turret->hitpoints = turret->start_hitpoints;
                turret->flags = turret->start_flags;
            }
        }
    }

    void FindTurretPlatIDs(GIZTURRETSYS *system) {
        GIZTURRET *turret;
        int i;

        if (system == NULL) {
            return;
        }
        turret = system->turrets;
        for (i = 0; i < system->count; ++i, ++turret) {
            turret->platform = FindPlatInst(NuSpecialGetInstanceix(&turret->special));
            if (NuSpecialExistsFn(&turret->gun_special) != 0) {
                turret->gun_platform = FindPlatInst(NuSpecialGetInstanceix(&turret->gun_special));
            } else {
                turret->gun_platform = -1;
            }
        }
    }

    GIZTURRET *FindTurretPlatID(GIZTURRETSYS *system, int platform) {
        GIZTURRET *turret;
        int i;

        if (system != NULL) {
            turret = system->turrets;
            for (i = 0; i < system->count; ++i, ++turret) {
                if (turret->platform == platform || (turret->gun_platform != -1 && turret->gun_platform == platform)) {
                    return turret;
                }
            }
        }
        return NULL;
    }

    GIZTURRET *FindTurret(GIZTURRETSYS *system, char *name) {
        GIZTURRET *turret;
        int i;

        if (system != NULL) {
            turret = system->turrets;
            for (i = 0; i < system->count; ++i, ++turret) {
                if (NuStrICmp(name, turret->name) == 0) {
                    return turret;
                }
            }
        }
        return NULL;
    }

    GIZTURRET *FindTurretByHSpecial(GIZTURRETSYS *system, NUHSPECIAL *special, int *index) {
        GIZTURRET *turret;
        int i;

        if (system != NULL && special != NULL && NuSpecialExistsFn(special) != 0) {
            turret = system->turrets;
            for (i = 0; i < system->count; ++i, ++turret) {
                if (NuSpecialCompare(special, &turret->special) != 0 || NuSpecialCompare(special, &turret->gun_special) != 0) {
                    if (index != NULL) {
                        *index = i;
                    }
                    return turret;
                }
            }
        }
        if (index != NULL) {
            *index = -1;
        }
        return NULL;
    }
}
