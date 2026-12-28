// from saga-pc src/legogame/grabber.cpp
extern "C" {
#include "gameapi/gamelib/NewTerrain.h"
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/rtl/rtl.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numath.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
}
#include "legoapi/explosions.h"
#include "legoapi/gamepads.h"
#include "legoapi/lighting.h"
#include "legoapi/minikits.h"
#include "legoapi/parts.h"
#include "legoapi/surfaces.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legogame/game.h"
#include "legogame/game_obj.h"
#include "legogame/gamecam.h"
#include "legogame/gizmopickup.h"
#include "legogame/grabber.h"
#include "legogame/players.h"

#define LEVEL_OBSTACLERETURN 4
#define LEVEL_DEATHSTARESCAPEB 0x29
#define LEVEL_MAGNET 0x6b
#define LEVEL_CLOUDCITYTRAPA 0x70
#define LEVEL_JABBASPALACEB 0x7e

#define ANIMATION_PICKUP 0x68
#define ANIMATION_DROP 0x69

#define CHARACTER_GRABMACHINE 0x32
#define CHARACTER_ROBOTBASE 0x7d
#define CHARACTER_GRABCONTROL 0x82 /* who takes it over controls the grabber */
#define CHARACTER_GRABMAGNET 0x83
#define CHARACTER_GRABCONTROL2 0x9f

extern "C" {
    extern CHARACTERDATA CDataList[];
    extern int Done_AnyGrab;

    CHARACTER_MODEL_LAYERS *APICharacterLoaded(int id);
    float AnimListFrame(CHARACTER_MODEL_LAYERS *model, int animation, int index);
    int APIDrawCharacterModel(CHARACTER_MODEL_LAYERS *model, CHARACTERDATA *character_data, ANIMPACKET *animation, NUMTX *matrix,
                              NUMTX *unused_matrix, NUMTX *reflection_matrix, NUVEC *locator_positions, NUMTX *locator_matrices,
                              GAMEOBJECT *object, unsigned int flags, NUJOINTANIM *joint_overrides, int joint_override_count, int paused,
                              float frame_time, NUMTX *output_matrices, void (*footprint_callback)(void *, GAMEOBJECT *, int, int),
                              APIDEBRISSYS *debris_sys);
    int FindPlatInst(int instance);
    u16 GetInputAngle(GAMEOBJECT *object, GAMEPAD *pad);
    int MatrixReflection(NUMTX *matrix, int axis, float plane, NUMTX *result);
    int MatrixReflectionVU0_AXISY(NUMTX *matrix, float plane, NUMTX *result);
    void NewTerrPlatformsOff(void);
    void NuRndrAddShadow(NUVEC *position, float radius, int alpha, int x_rotation, int y_rotation, int z_rotation);
    void PlaySfxAndSetPitch(char *name, NUVEC *position, float pitch);
    int ShadowInfo(void);
}

static void VuVecCopy(float *to, float *from) {
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    to[3] = from[3];
}

static void VuMtxInitRotZ(NUMTX *mtx, int angle) {
    float cosine = NU_COS_LUT(angle);
    float sine = NU_SIN_LUT(angle);

    mtx->_00 = cosine;
    mtx->_01 = sine;
    mtx->_02 = 0.0f;
    mtx->_03 = 0.0f;
    mtx->_10 = -sine;
    mtx->_11 = cosine;
    mtx->_12 = 0.0f;
    mtx->_13 = 0.0f;
    VuVecCopy(&mtx->_20, &numtx_identity._20);
    VuVecCopy(&mtx->_30, &numtx_identity._30);
}

static void VuMtxRotateX(NUMTX *mtx, int angle) {
    float cosine = NU_COS_LUT(angle);
    float sine = NU_SIN_LUT(angle);
    float a = mtx->_01;
    float b = mtx->_11;
    float c = mtx->_21;
    float d = mtx->_31;

    mtx->_01 = a * cosine - mtx->_02 * sine;
    mtx->_02 = mtx->_02 * cosine + a * sine;
    mtx->_11 = b * cosine - mtx->_12 * sine;
    mtx->_12 = mtx->_12 * cosine + b * sine;
    mtx->_21 = c * cosine - mtx->_22 * sine;
    mtx->_22 = c * sine + mtx->_22 * cosine;
    mtx->_31 = d * cosine - mtx->_32 * sine;
    mtx->_32 = d * sine + mtx->_32 * cosine;
}

void Grabber_Init(WORLDINFO *world) {
    GRABBER grabber;
    float speed;
    float radius;
    float scale;
    int rotate;

    if (world->grabber != NULL || NuSpecialFind(world->current_gscn, &grabber.special, "grabber", 1) == 0) {
        return;
    }
    if (world->level_idx == LEVEL_JABBASPALACEB) {
        grabber.character_id = CHARACTER_ROBOTBASE;
        radius = 0.25f;
        speed = 0.5f;
        rotate = 1;
        scale = 1.0f;
    } else {
        if (world->level_idx == LEVEL_MAGNET) {
            grabber.character_id = CHARACTER_GRABMAGNET;
            radius = 0.5f;
            speed = 1.0f;
            scale = 2.0f;
            rotate = 0;
        } else {
            grabber.character_id = CHARACTER_GRABMACHINE;
            radius = 0.5f;
            speed = 1.0f;
            scale = 1.0f;
            rotate = 0;
        }
    }
    grabber.character_model = APICharacterLoaded(grabber.character_id);
    if (grabber.character_model != NULL) {
        NuSpecialSetVisibility(&grabber.special, 0);
    } else {
        NuSpecialSetVisibility(&grabber.special, 1);
        grabber.character_id = -1;
    }
    grabber.matrix = *NuSpecialGetDrawMtx(&grabber.special);
    grabber.initial_position = *(NUVEC *)&grabber.matrix._30;
    NuSpecialFind(world->current_gscn, &grabber.shadow_special, "grabber_shadow", 1);
    grabber.action_switch = Obstacle_Find(world, "pad_drop");
    if (grabber.action_switch != NULL && grabber.action_switch->anim_set == NULL) {
        grabber.action_switch = NULL;
    }
    grabber.direction_switches[0] = Obstacle_Find(world, "pad_n");
    if (grabber.direction_switches[0] != NULL && grabber.direction_switches[0]->anim_set == NULL) {
        grabber.direction_switches[0] = NULL;
    }
    grabber.direction_switches[1] = Obstacle_Find(world, "pad_s");
    if (grabber.direction_switches[1] != NULL && grabber.direction_switches[1]->anim_set == NULL) {
        grabber.direction_switches[1] = NULL;
    }
    grabber.direction_switches[2] = Obstacle_Find(world, "pad_e");
    if (grabber.direction_switches[2] != NULL && grabber.direction_switches[2]->anim_set == NULL) {
        grabber.direction_switches[2] = NULL;
    }
    grabber.direction_switches[3] = Obstacle_Find(world, "pad_w");
    if (grabber.direction_switches[3] != NULL && grabber.direction_switches[3]->anim_set == NULL) {
        grabber.direction_switches[3] = NULL;
    }
    world->grabber = (GRABBER *)((world->giz_buffer.intaddr + 3) & ~3);
    world->giz_buffer.intaddr = (int)(world->grabber + 1);
    *world->grabber = grabber;
    world->grabber->speed = speed;
    world->grabber->rotate = rotate;
    world->grabber->scale = scale;
    world->grabber->radius = radius * world->grabber->scale;
    world->grabber->platform_id = -1;
}

static int Grabber_Terrain(GRABBER *grabber, NUVEC *position) {
    NUVEC probe;
    float height;
    int surface;

    probe.x = position->x;
    probe.y = position->y + 0.25f;
    probe.z = position->z;
    if (WORLD->level_idx != LEVEL_CLOUDCITYTRAPA) {
        NewTerrPlatformsOff();
    }
    height = GameShadow(NULL, &probe, 5.0f, -1);
    if (height != 2000000.0f) {
        surface = ShadowInfo();
        if (surface >= 0 && surface < 32 && (TerSurface[surface].flags & 0x200) != 0) {
            grabber->shadow_height = height;
            FindAnglesZX(&ShadNorm, &grabber->shadow_x_angle, &grabber->shadow_z_angle);
            if ((TerSurface[surface].flags & TERSURFACE_REFLECTIVE) != 0) {
                grabber->floor_height = height;
            } else {
                grabber->floor_height = 2000000.0f;
            }
            return 1;
        }
    }
    return 0;
}

void Grabber_Reset(WORLDINFO *world) {
    GRABBER *grabber = world->grabber;

    if (grabber == NULL) {
        return;
    }
    grabber->grab_position.y = grabber->initial_position.y;
    if (world->level_progress != NULL && world->level_progress->grabber_position.y != 2000000.0f) {
        grabber->grab_position.x = world->level_progress->grabber_position.x;
        grabber->grab_position.z = world->level_progress->grabber_position.z;
    } else {
        grabber->grab_position.x = grabber->initial_position.x;
        grabber->grab_position.z = grabber->initial_position.z;
    }
    grabber->floor_height = grabber->shadow_height = 2000000.0f;
    ResetAnimPacket(&grabber->animation, -1);
    grabber->state = GRABBER_IDLE;
    grabber->victim = NULL;
    grabber->carried_blowup = NULL;
    Grabber_Terrain(grabber, &grabber->grab_position);
    grabber->drawn = 0;
    grabber->switch_latched = 0;
    grabber->yaw = grabber->target_yaw = 0;
    grabber->target_velocity.x = grabber->target_velocity.y = grabber->target_velocity.z = 0.0f;
    grabber->velocity = grabber->target_velocity;
    grabber->platform_contact_timer = 0.0f;
    if (world->terrain != NULL) {
        grabber->platform_id = FindPlatInst(NuSpecialGetInstanceix(&grabber->special));
    }
}

NUVEC *Grabber_GetGrabPos(GRABBER *grabber, NUMTX *matrix) {
    if (grabber->character_model != NULL && grabber->drawn && grabber->character_model->points_of_interest[0] != NULL) {
        if (matrix != NULL) {
            *matrix = grabber->grab_matrices[0];
        }
        return (NUVEC *)&grabber->grab_matrices[0]._30;
    }
    if (matrix != NULL) {
        *matrix = numtx_identity;
    }
    return &grabber->grab_position;
}

static void PartKill_Grabber(PART *part, int mode) {
    GIZFORCEBLOWUP *blowup = (GIZFORCEBLOWUP *)part->streak;
    NUVEC *position = (NUVEC *)&part->mtx._30;
    int i;

    PlaySfx("Explode2", position);
    GameCam_Judder(GameCam, 0.5f, 0, position);
    for (i = 0; i < 3; i++) {
        if (blowup->debris[i] != -1) {
            AddGameDebris(WORLD->game_debris_sys, blowup->debris[i], position);
        }
    }
    AddBlowUpParts(blowup, position);
    if (blowup->part_effect != -1) {
        AddFiniteShotPART(blowup->part_effect, position, 1);
    }
    AddForcePickups(blowup->force, -1, position);
    AddExplosion(position, 0.6f, 0.3f, NULL, -1, 0x27);
    GameCam_NewShake(GameCam, 0.5f, 0.5f, 1.0f);
    NewRumbleAllPlayers(0.7f, 0.0f, 0);
}

static void Grabber_SetVictimPos(GRABBER *grabber) {
    if (grabber->victim != NULL) {
        NUVEC position = *Grabber_GetGrabPos(grabber, NULL);

        if (grabber->character_id == CHARACTER_GRABMAGNET) {
            NUVEC start = grabber->victim->player.external_force;
            float fraction = grabber->victim->player.context_timer / grabber->victim->player.context_duration;

            if (fraction > 1.0f) {
                fraction = 1.0f;
            }
            grabber->victim->position.x = (position.x - start.x) * fraction + start.x;
            grabber->victim->position.y = (position.y - start.y) * fraction + start.y;
            grabber->victim->position.z = (position.z - start.z) * fraction + start.z;
            grabber->victim->position.x -= NU_SIN_LUT(grabber->victim->movement_angle) * grabber->victim->bounds_half_height * fraction;
            grabber->victim->position.z -= NU_COS_LUT(grabber->victim->movement_angle) * grabber->victim->bounds_half_height * fraction;
            if (grabber->victim->player.context_phase == 0 && fraction == 1.0f) {
                PlaySfx("imp_C3PO_magnet", &position);
                grabber->victim->player.context_phase = 1;
            }
        } else if (grabber->victim->player.context_animation == 5) {
            grabber->victim->position.x = position.x - NU_SIN_LUT(grabber->victim->movement_angle) * grabber->victim->bounds_half_height;
            grabber->victim->position.y = position.y;
            grabber->victim->position.z = position.z - NU_COS_LUT(grabber->victim->movement_angle) * grabber->victim->bounds_half_height;
        } else {
            grabber->victim->position = position;
        }
        grabber->victim->flags_ef0 &= ~0x400000;
        grabber->victim->ai_update_position = grabber->victim->position;
    }
}

static void Grabber_StartVictimGrab(GAMEOBJECT *victim) {
    victim->player.character_context = 0x30;
    victim->player.context_animation = 0x6a;
    if (victim->character_model->model_data_b[0x6a] == NULL) {
        victim->player.context_animation = 5;
    }
    NewRumbleAllPlayers(0.0f, 0.1f, 0);
    victim->player.external_force = victim->start_position;
    victim->player.context_timer = 0.0f;
    victim->player.context_duration = 0.75f;
    victim->player.context_phase = 0;
    Done_AnyGrab = 1;
}

static void Grabber_Drop(GRABBER *grabber, NUVEC *previous) {
    grabber->lifted = 1;
    if (grabber->victim != NULL) {
        if (grabber->character_id == CHARACTER_GRABMAGNET && grabber->victim->player.context_phase != 0) {
            PlaySfx("imp_C3PO_magnet_drop", Grabber_GetGrabPos(grabber, NULL));
        }
        Grabber_SetVictimPos(grabber);
        grabber->victim->velocity.x = (grabber->grab_position.x - previous->x) / FRAMETIME * 0.5f;
        if (grabber->character_id == CHARACTER_GRABMAGNET) {
            grabber->victim->velocity.y = -1.0f;
        }
        grabber->victim->velocity.z = (grabber->grab_position.z - previous->z) / FRAMETIME * 0.5f;
        grabber->victim->player.character_context = CHARACTER_CONTEXT_NONE;
        grabber->victim = NULL;
    } else if (grabber->carried_blowup != NULL) {
        ADDPART params = Default_ADDPART;
        NUMTX matrix = grabber->carried_matrix;
        NUVEC velocity;
        NUVEC centre;
        PART *part;

        *(NUVEC *)&matrix._30 = *Grabber_GetGrabPos(grabber, NULL);
        params.mtx = &matrix;
        velocity.x = (grabber->grab_position.x - previous->x) / FRAMETIME * 0.5f;
        velocity.y = -0.1f;
        velocity.z = (grabber->grab_position.z - previous->z) / FRAMETIME * 0.5f;
        params.mom = &velocity;
        NuSpecialGetRadius(&grabber->carried_blowup->force->special, &centre, &params.radius);
        params.collide_radius = params.radius;
        params.gravity = -6.0f;
        params.hspecial = &grabber->carried_blowup->force->special;
        params.flags = 0x311;
        params.KillFn = PartKill_Grabber;
        params.frametime = FRAMETIME;
        params.lifeleft = 3.0f;
        part = AddPart(&params);
        if (part != NULL) {
            part->streak = grabber->carried_blowup;
        }
        grabber->carried_blowup = NULL;
    }
}

static int IsGrabbable(GAMEOBJECT *object) {
    if ((object->character_data->game_character->flags & 0x8000) != 0) {
        return 0;
    }
    if (WORLD->level_idx == LEVEL_MAGNET) {
        return (*(unsigned char *)&object->character_data->model_flags & 0x10) == 0x10;
    }
    return 1;
}

/* The switch is pressed down. */
#define GRABBER_SWITCH_ON(obstacle)                                                                                                        \
    ((obstacle) != NULL && !(obstacle)->invisible && GameAnimSet_IsAnimationFinished((obstacle)->anim_set, 0))

void Grabber_Update(WORLDINFO *world) {
    GRABBER *grabber = world->grabber;
    GAMEOBJECT *control;
    NUVEC next;
    NUVEC previous;
    NUVEC scale;
    NUVEC minimum;
    NUMTX matrix;
    int moved;
    int minus;
    int plus;

    if (grabber == NULL) {
        return;
    }
    if (grabber->platform_contact_timer > 0.0f) {
        grabber->platform_contact_timer -= FRAMETIME;
    }
    if (world->level_idx == LEVEL_JABBASPALACEB) {
        if (world->chain_phase[0x2a] < 2) {
            NuSpecialSetVisibility(&grabber->special, 0);
            return;
        }
        NuSpecialSetVisibility(&grabber->special, 1);
    }
    if (grabber->victim != NULL && ((grabber->victim->flags_1fc_word & APIOBJECT_FLAG_IN_USE) == 0 ||
                                    (grabber->victim->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) == 0 || grabber->victim->dead != 0)) {
        grabber->victim = NULL;
    }
    next = grabber->grab_position;
    grabber->target_velocity.x = grabber->target_velocity.y = grabber->target_velocity.z = 0.0f;
    previous = grabber->grab_position;
    moved = 0;
    control = FindGameObject(CHARACTER_GRABCONTROL, 0, 0, 1, 0);
    if (control == NULL) {
        control = FindGameObject(CHARACTER_GRABCONTROL2, 0, 0, 1, 0);
    }
    if (control != NULL && control->player.takeover_source != NULL && (control->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) != 0) {
        if (control->player.pad->input_magnitude > 0.0f) {
            if (world->level_idx == LEVEL_DEATHSTARESCAPEB) {
                grabber->target_velocity.x = 0.0f;
                grabber->target_velocity.y = control->player.pad->input_direction_x * grabber->speed;
                grabber->target_velocity.z = -(control->player.pad->input_direction_z * grabber->speed);
            } else {
                u16 angle = GetInputAngle(control, control->player.pad);

                grabber->target_velocity.x = NU_SIN_LUT(angle) * grabber->speed;
                grabber->target_velocity.z = NU_COS_LUT(angle) * grabber->speed;
            }
        }
    } else {
        plus = GRABBER_SWITCH_ON(grabber->direction_switches[0]);
        minus = GRABBER_SWITCH_ON(grabber->direction_switches[1]);
        if (plus) {
            if (!minus) {
                grabber->target_velocity.z = grabber->speed;
            }
        } else if (minus) {
            grabber->target_velocity.z = -grabber->speed;
        }
        plus = GRABBER_SWITCH_ON(grabber->direction_switches[2]);
        minus = GRABBER_SWITCH_ON(grabber->direction_switches[3]);
        if (plus) {
            if (!minus) {
                grabber->target_velocity.x = grabber->speed;
            }
        } else if (minus) {
            grabber->target_velocity.x = -grabber->speed;
        }
    }
    grabber->velocity.x = SeekValF(grabber->velocity.x, grabber->target_velocity.x, 5.0f);
    grabber->velocity.y = SeekValF(grabber->velocity.y, grabber->target_velocity.y, 5.0f);
    grabber->velocity.z = SeekValF(grabber->velocity.z, grabber->target_velocity.z, 5.0f);
    if (grabber->rotate && (grabber->target_velocity.x != 0.0f || grabber->target_velocity.z != 0.0f)) {
        grabber->target_yaw = NuAtan2D(grabber->target_velocity.x, grabber->target_velocity.z);
    }
    next.x += grabber->velocity.x * FRAMETIME;
    next.y += grabber->velocity.y * FRAMETIME;
    next.z += grabber->velocity.z * FRAMETIME;
    if (world->level_idx == LEVEL_DEATHSTARESCAPEB) {
        if (next.z >= 11.84f) {
            next.z = 11.84f;
            grabber->velocity.z = grabber->target_velocity.z = 0.0f;
        } else if (next.z < 10.125f) {
            next.z = 10.125f;
            grabber->velocity.z = grabber->target_velocity.z = 0.0f;
        }
        if (next.y < -4.85f) {
            next.y = -4.85f;
            grabber->velocity.y = grabber->target_velocity.y = 0.0f;
        } else if (next.y > -3.9f) {
            next.y = -3.9f;
            grabber->velocity.y = grabber->target_velocity.y = 0.0f;
        }
    } else if (world->level_idx == LEVEL_JABBASPALACEB) {
        float phase;
        float pitch = NuVecMag(&grabber->velocity) / grabber->speed * 0.25f + 0.5f;

        if (pitch > 1.0f) {
            pitch = 1.0f;
        }
        PlaySfxAndSetPitch("env_hover_box_lp", &next, pitch);
        phase = NuFmod(GameTimer.time_elapsed, 2.0f) * 0.5f;
        next.y = NU_SIN_LUT((int)(phase * 65536.0f)) * 0.0125f + grabber->initial_position.y;
        grabber->velocity.y = grabber->target_velocity.y = 0.0f;
        if (grabber->platform_contact_timer > 0.0f) {
            phase = grabber->platform_contact_timer * 4.0f;
            phase = (1.0f - NU_SIN_LUT((int)(phase * 65536.0f + 16384.0f))) * 0.5f;
            next.y -= phase * 0.02f;
        }
    }
    if (next.x != grabber->grab_position.x || next.y != grabber->grab_position.y || next.z != grabber->grab_position.z) {
        if (world->level_idx != LEVEL_JABBASPALACEB &&
            (grabber->target_velocity.x != 0.0f || grabber->target_velocity.y != 0.0f || grabber->target_velocity.z != 0.0f)) {
            if (world->level_idx == LEVEL_CLOUDCITYTRAPA) {
                PlaySfx("CarbonFreezeCraneLp", &grabber->grab_position);
            } else {
                PlaySfx("env_crane_mvt_lp", &grabber->grab_position);
            }
        }
        if (Grabber_Terrain(grabber, &next)) {
            grabber->grab_position.x = next.x;
            grabber->grab_position.y = next.y;
            grabber->grab_position.z = next.z;
            moved = 1;
            if (grabber->target_velocity.x != 0.0f || grabber->target_velocity.y != 0.0f || grabber->target_velocity.z != 0.0f) {
                ConstantForceRumble(NULL, (NuVecMag(&grabber->velocity) / grabber->speed) * 0.4f * (qrand() * (1.0f / 65535.0f)), 0.15f);
            }
        } else {
            grabber->target_velocity = v000;
            grabber->velocity = v000;
            if (world->level_idx == LEVEL_JABBASPALACEB) {
                grabber->grab_position.y = next.y;
            }
        }
    }
    if (grabber->rotate) {
        grabber->yaw = SeekRot(grabber->yaw, grabber->target_yaw, 3.0f);
    }
    matrix = grabber->matrix;
    if (grabber->rotate) {
        NuMtxPreRotateY(&matrix, grabber->yaw);
    }
    if (grabber->scale != 1.0f) {
        scale.x = scale.y = scale.z = grabber->scale;
        NuMtxPreScale(&matrix, &scale);
    }
    *(NUVEC *)&matrix._30 = grabber->grab_position;
    NuSpecialSetDrawMtx(&grabber->special, &matrix);
    switch (grabber->state) {
        case GRABBER_PICKING_UP: {
            float *time = AnimPlaying(&grabber->animation, ANIMATION_PICKUP, 1, 0);

            if (time != NULL) {
                grabber->animation_timer -= FRAMETIME;
                if (grabber->animation_timer <= 0.0f) {
                    if (grabber->victim == NULL && grabber->carried_blowup == NULL) {
                        grabber->state = GRABBER_IDLE;
                    } else {
                        grabber->state = GRABBER_HOLDING;
                        grabber->stuck_timer = 0.0f;
                    }
                } else if (!grabber->lifted) {
                    float frame = AnimListFrame(grabber->character_model, ANIMATION_PICKUP, 0);

                    if (frame > 0.0f && *time >= frame) {
                        NUVEC *position;
                        PICKUP *pickup;

                        grabber->lifted = 1;
                        position = Grabber_GetGrabPos(grabber, NULL);
                        minimum.x = position->x - 0.5f;
                        previous.x = position->x + 0.5f;
                        minimum.y = position->y - 0.5f;
                        previous.y = position->y + 0.5f;
                        minimum.z = position->z - 0.5f;
                        previous.z = position->z + 0.5f;
                        pickup = PickupInBox(PICKUP_TYPE_MINIKIT, &minimum, &previous);
                        if (pickup != NULL) {
                            pickup->active = 0;
                            PickupMiniPiece(&pickup->position);
                            NewRumbleAllPlayers(0.0f, 0.1f, 0);
                        } else {
                            int flags = world->level_idx == LEVEL_MAGNET ? 0x10 : 0;

                            grabber->victim = FindNearestGameObject(position, NULL, 0, 0.5f, 0.0f, -1, -1, -1, NULL, 0, IsGrabbable);
                            if (grabber->victim != NULL) {
                                Grabber_StartVictimGrab(grabber->victim);
                                goto grabbed;
                            }
                            if (flags != 0) {
                                goto lifted;
                            }
                            grabber->carried_blowup = FindNearestBlowUp(world, position, 0.5f, 0, NULL, -1);
                            if (grabber->carried_blowup == NULL) {
                                goto lifted;
                            }
                            grabber->carried_matrix = *NuSpecialGetDrawMtx(&grabber->carried_blowup->force->special);
                            BlowUpForceObject(grabber->carried_blowup->force, 0, -1);
                            NewRumbleAllPlayers(0.0f, 0.1f, 0);
                        }
                        Done_AnyGrab = 1;
                    grabbed:
                        PlaySfx("env_grabber_down", position);
                    lifted:
                        PlaySfx("env_grabber_up", position);
                    }
                }
            }
            break;
        }
        case GRABBER_DROPPING: {
            float *time = AnimPlaying(&grabber->animation, ANIMATION_DROP, 1, 0);

            if (time != NULL) {
                grabber->animation_timer -= FRAMETIME;
                if (grabber->animation_timer <= 0.0f) {
                    grabber->state = GRABBER_IDLE;
                    if (!grabber->lifted) {
                        Grabber_Drop(grabber, &previous);
                    }
                } else if (!grabber->lifted) {
                    float frame = AnimListFrame(grabber->character_model, ANIMATION_DROP, 0);

                    if (frame > 0.0f && *time >= frame) {
                        Grabber_Drop(grabber, &previous);
                    }
                }
            }
            break;
        }
        case GRABBER_HOLDING: {
            int release = 0;

            if (!moved && grabber->victim != NULL && (grabber->victim->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) != 0) {
                grabber->stuck_timer += FRAMETIME;
                if (grabber->stuck_timer >= 3.0f) {
                    release = 1;
                }
            } else {
                grabber->stuck_timer = 0.0f;
            }
            if (!release) {
                if (control != NULL) {
                    if (grabber->victim == NULL && grabber->carried_blowup == NULL) {
                        grabber->state = GRABBER_IDLE;
                    } else if ((control->player.pad->buttons_pressed & (GAMEPAD_ACTION | GAMEPAD_SPECIAL)) != 0) {
                        release = 1;
                    }
                } else {
                    if (grabber->switch_latched && grabber->action_switch != NULL && !grabber->action_switch->invisible &&
                        GameAnimSet_IsAnimationReset(grabber->action_switch->anim_set)) {
                        grabber->switch_latched = 0;
                    }
                    if (grabber->victim == NULL && grabber->carried_blowup == NULL) {
                        grabber->state = GRABBER_IDLE;
                    } else if (!grabber->switch_latched && GRABBER_SWITCH_ON(grabber->action_switch)) {
                        release = 1;
                    }
                }
            }
            if (release) {
                if (grabber->character_model != NULL && grabber->character_model->model_data_b[ANIMATION_DROP] != NULL) {
                    grabber->state = GRABBER_DROPPING;
                    grabber->animation_timer = AnimDuration(grabber->character_model->model_id, ANIMATION_DROP, 0.0f, 0.0f, 1);
                    grabber->lifted = 0;
                    if (control == NULL) {
                        grabber->switch_latched = 1;
                    }
                    NewRumbleAllPlayers(0.0f, 0.0f, 2);
                } else {
                    Grabber_Drop(grabber, &previous);
                    if (control == NULL) {
                        grabber->switch_latched = 1;
                    }
                }
                PlaySfx("env_grabber_down", Grabber_GetGrabPos(grabber, NULL));
            }
            break;
        }
        case GRABBER_IDLE: {
            int grab = 0;

            if (control != NULL) {
                if ((control->player.pad->buttons_pressed & (GAMEPAD_ACTION | GAMEPAD_SPECIAL)) != 0) {
                    grab = 1;
                }
            } else {
                if (grabber->switch_latched && grabber->action_switch != NULL && !grabber->action_switch->invisible &&
                    GameAnimSet_IsAnimationReset(grabber->action_switch->anim_set)) {
                    grabber->switch_latched = 0;
                }
                if (!grabber->switch_latched && GRABBER_SWITCH_ON(grabber->action_switch)) {
                    grab = 1;
                }
            }
            if (grab) {
                if (grabber->character_model != NULL && grabber->character_model->model_data_b[ANIMATION_PICKUP] != NULL) {
                    grabber->state = GRABBER_PICKING_UP;
                    grabber->animation_timer = AnimDuration(grabber->character_model->model_id, ANIMATION_PICKUP, 0.0f, 0.0f, 1);
                    grabber->lifted = 0;
                    if (control == NULL) {
                        grabber->switch_latched = 1;
                    }
                    NewRumbleAllPlayers(0.0f, 0.0f, 2);
                } else if (grabber->character_id == CHARACTER_GRABMAGNET) {
                    grabber->victim =
                        FindNearestGameObject(Grabber_GetGrabPos(grabber, NULL), NULL, 0, 0.5f, 0.0f, -1, -1, -1, NULL, 1, IsGrabbable);
                    if (grabber->victim != NULL) {
                        Grabber_StartVictimGrab(grabber->victim);
                        grabber->state = GRABBER_HOLDING;
                        grabber->stuck_timer = 0.0f;
                        if (control == NULL) {
                            grabber->switch_latched = 1;
                        }
                    }
                }
                PlaySfx("env_grabber_pickup", Grabber_GetGrabPos(grabber, NULL));
            }
            break;
        }
    }
    if (grabber->character_model != NULL) {
        grabber->animation.previous_animation = grabber->animation.animation_index;
        switch (grabber->state) {
            case GRABBER_PICKING_UP:
                grabber->animation.requested_animation = ANIMATION_PICKUP;
                break;
            case GRABBER_HOLDING:
                grabber->animation.requested_animation = 0xf;
                break;
            case GRABBER_DROPPING:
                grabber->animation.requested_animation = ANIMATION_DROP;
                break;
            default:
                grabber->animation.requested_animation = 1;
                break;
        }
        UpdateAnimPacket(grabber->character_model, &grabber->animation, FRAMETIME * 30.0f, grabber->speed, FRAMETIME, 0.0f);
    }
    if (grabber->victim != NULL) {
        grabber->victim->player.context_timer += FRAMETIME;
        Grabber_SetVictimPos(grabber);
        grabber->victim->velocity.x = grabber->victim->velocity.z = 0.0f;
        grabber->victim->velocity.y = -0.1f;
        grabber->victim->ground_flags = 0;
    }
    if (grabber->character_id == CHARACTER_GRABMACHINE) {
        int mask = 0;
        int found = 0;
        GAMEOBJECT *object = Obj;
        int i;

        for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
            if ((object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 && (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0) {
                if (IsGrabbable(object)) {
                    mask |= (u64)1 << object->object_id;
                } else {
                    found = 1;
                }
            }
        }
        if (found) {
            AIANTINODE *node = AIAntinodeCreateSingleFrame(&grabber->grab_position, 0.25f);

            if (node != NULL) {
                node->miny = node->p.y - 4.0f;
                node->ignore_mask = mask;
            }
        }
    }
}

void Grabber_Draw(WORLDINFO *world) {
    GRABBER *grabber = world->grabber;
    NUVEC *grab_position = NULL;
    NUMTX matrix;
    NUMTX reflection;
    NUVEC position;
    RTLDATA lights;
    NUMTX joints[256];

    if (grabber == NULL) {
        return;
    }
    if (grabber->character_model != NULL) {
        grab_position = Grabber_GetGrabPos(grabber, NULL);
        rtlResetEx(&lights, 1);
        rtlApplySetScale(WORLD->rtl_set, &lights, grab_position, NULL, -1, 1.0f);
        rtlSetLights(&lights);
    } else if (!NuSpecialGetVisibilityFn(&grabber->special)) {
        return;
    }
    matrix = *NuSpecialGetDrawMtx(&grabber->special);
    if (world->level_idx == LEVEL_OBSTACLERETURN) {
        float distance = NuVecXZDist(&GameCam->position, (NUVEC *)&matrix._30, NULL);

        if (distance < 2.0f) {
            matrix._31 += (1.0f - (NU_SIN_LUT((int)((1.0f - distance * 0.5f) * 32768.0f + 16384.0f)) + 1.0f) * 0.5f) * 1.25f;
        }
    }
    if (grabber->shadow_height != 2000000.0f) {
        if (grabber->character_model == NULL || grabber->character_model->hierarchy->shadow_data == NULL) {
            position.x = grabber->grab_position.x;
            position.y = grabber->shadow_height + 0.005f;
            if (WORLD->level_idx == LEVEL_CLOUDCITYTRAPA) {
                position.y += 0.005f;
            }
            position.z = grabber->grab_position.z;
            if (NuSpecialExistsFn(&grabber->shadow_special)) {
                VuMtxInitRotZ(&reflection, grabber->shadow_z_angle);
                VuMtxRotateX(&reflection, grabber->shadow_x_angle);
                NuMtxTranslate(&reflection, &position);
                NuSpecialDrawAt(&grabber->shadow_special, &reflection);
            } else {
                NuRndrAddShadow(&position, grabber->radius, 0x80, grabber->shadow_x_angle, 0, grabber->shadow_z_angle);
            }
        }
        if (grabber->floor_height != 2000000.0f) {
            MatrixReflectionVU0_AXISY(&matrix, grabber->floor_height, &reflection);
        }
    }
    if (grabber->character_model != NULL) {
        grabber->character_model->hierarchy->shadowoff = 0;
        grabber->drawn = 0;
        if (APIDrawCharacterModel(grabber->character_model, &CDataList[grabber->character_model->model_id], &grabber->animation, &matrix,
                                  NULL, grabber->floor_height != 2000000.0f ? &reflection : NULL, NULL, grabber->grab_matrices, NULL,
                                  0xffff, NULL, 0, Paused, FRAMETIME, joints, NULL, WORLD->game_debris_sys)) {
            grabber->drawn = 1;
        }
        SetLevelLights(1.0f);
    } else if (grabber->floor_height != 2000000.0f) {
        NuSpecialDrawAt(&grabber->special, &reflection);
    }
    if (grabber->carried_blowup != NULL && grab_position != NULL) {
        matrix = grabber->carried_matrix;
        *(NUVEC *)&matrix._30 = *grab_position;
        NuSpecialDrawAt(&grabber->carried_blowup->force->special, &matrix);
        if (grabber->floor_height != 2000000.0f && MatrixReflection(&matrix, 2, grabber->floor_height, &reflection)) {
            NuSpecialDrawAt(&grabber->carried_blowup->force->special, &reflection);
        }
    }
}

void Grabber_StoreProgress(WORLDINFO *world) {
    if (world->level_progress != NULL) {
        GRABBER *grabber = world->grabber;

        if (grabber != NULL) {
            world->level_progress->grabber_position.x = grabber->grab_position.x;
            world->level_progress->grabber_position.y = grabber->initial_position.y;
            world->level_progress->grabber_position.z = grabber->grab_position.z;
        } else {
            world->level_progress->grabber_position.y = 2000000.0f;
        }
    }
}
