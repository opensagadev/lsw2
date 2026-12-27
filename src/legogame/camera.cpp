// from saga-pc src/legogame/camera.cpp
#include "legogame/gamecam.h"
#include "legoapi/audio.h"
#include "legoapi/characters.h"
#include "legoapi/gamepads.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/cable.h"
#include "legogame/game.h"
#include "legogame/hint.h"
#include "legogame/players.h"

extern "C" {
#include "gameapi/gamelib/apiobject.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
}

#include <stdlib.h>
#include <string.h>

/* One side of what the camera sees. */
typedef struct PLAYPLANE_s {
    NUVEC point;
    NUVEC normal;
} PLAYPLANE;

/* A sock that is not narrow for a part of its length. */
typedef struct NARROWSOCKEXCEPTION {
    i16 level; /* -1 ends the list */
    i16 sock;
    float start;
    float end;
} NARROWSOCKEXCEPTION;

/* The two ends of one edge of what the camera sees. */
typedef struct PLAYCORNER {
    NUVEC near_point;
    NUVEC far_point;
} PLAYCORNER;

/* A camera of the pad for looking around the player. */
typedef struct VIEWCAM {
    int mode;         /* 0x00 */
    NUVEC target;     /* 0x04 */
    u16 pitch;        /* 0x10 */
    u16 yaw;          /* 0x12 */
    float distance;   /* 0x14 */
    float unknown_18; /* 0x18 */
    float unknown_1c; /* 0x1c */
    float unknown_20; /* 0x20 */
    GAMEPAD *pad;     /* 0x24 */
} VIEWCAM;

extern "C" {
    extern int GAMEDEMO;
    extern int VehicleArea;
    extern float CutBorderScale;
    extern NUGSPLINE *ObstacleCamSpl;
    extern float ObstacleCamTime;
    extern float ObstacleCamEnd;
    extern float ObstacleCamBlendOutTime;
    extern int MiniCutCam;
    extern float Fade;
    extern float PANEL3DMULX;
    extern float PANEL3DMULY;
    extern NARROWSOCKEXCEPTION g_unk0063c138[];
    extern float g_unk03735fb8;
    extern int g_unk03735fbc;
    extern float g_unk03735c20;
    extern int g_unk03735c24;
    extern NUGSPLINE g_unk03735f30;
    extern NUVEC g_unk03735fa0[2];

    int qrand(void);
    int GetMenuID(void);
    int RotDiff(u16 from, u16 to);
    int ObstacleChain_GetPhase(WORLDINFO *world, int chain);
    void SetEnvMapMtx(void);
}

static NUVEC *g_unk00660c54;
static int g_unk00660c64;
static int g_unk00660c68;
static float g_unk0063c0b4 = 0.1f;
static float g_unk0063c0b8 = 0.025f;
static float g_unk0063c0bc = 10.0f;
static float g_unk0063c0c0 = 2.0f;
static NUVEC g_unk0063c0c8[4] = {{-0.85f, 0.85f, 1.0f}, {0.85f, 0.85f, 1.0f}, {-0.85f, -0.85f, 1.0f}, {0.85f, -0.85f, 1.0f}};
static float g_unk0063c0f8 = 5.0f;
static VIEWCAM g_unk0063c0fc = {0, {1.0e9f, 0.0f, 0.0f}, 0xe000, 0x8cc4, 2.66f, 0.0f, 120.0f, 200.0f, NULL};
static float g_unk0063c124 = 0.5f;
static PLAYPLANE g_unk03735c40[6];

extern "C" void GameCameraMakeMiniCut(NUGSPLINE *spline, float start, float end, float blend_in, float blend_out, int borders,
                                      int follow_target) {
    if (GAMEDEMO && WORLD->level_idx == 0xb0) {
        return;
    }
    if (!spline) {
        return;
    }
    ObstacleCamSpl = spline;
    g_unk03735fb8 = start;
    ObstacleCamEnd = end;
    g_unk03735c20 = blend_in;
    ObstacleCamBlendOutTime = blend_out;
    ObstacleCamTime = 0.0f;
    g_unk00660c54 = NULL;
    g_unk03735c24 = borders;
    g_unk03735fbc = VehicleArea ? 0 : follow_target;
    if (borders && start == 0.0f && blend_in <= 0.0f) {
        CutBorderScale = 1.0f;
    }
    if (start <= 0.0f && blend_in <= 0.0f) {
        GameCam->mode = -1;
        GameCam->blend_time = GameCam->blend_duration;
    }
    CancelHint();
}

extern "C" void GameCameraMakeMiniCut2(NUVEC *position, NUVEC *target, float start, float end, float blend_in, float blend_out,
                                       int follow_target, int borders) {
    if (GAMEDEMO && WORLD->level_idx == 0xb0) {
        return;
    }
    g_unk03735f30.len = 2;
    g_unk03735f30.ptsize = sizeof(NUVEC);
    g_unk03735f30.pts = (char *)g_unk03735fa0;
    if (position) {
        g_unk03735fa0[0] = *position;
    }
    if (target) {
        g_unk03735fa0[1] = *target;
    }
    GameCameraMakeMiniCut(&g_unk03735f30, start, end, blend_in, blend_out, borders, 0);
    if (target && follow_target) {
        g_unk00660c54 = target;
    }
}

extern "C" void UpdateGameCameraShake(GAMECAMERA *camera, float ambient_amount) {
    NUVEC offset;
    float amount;

    if (camera->shake_decay > 0.0f) {
        camera->shake_decay -= FRAMETIME;
    }
    if (camera->shake_decay > 0.0f) {
        amount = camera->shake_intensity;
    } else {
        amount = ambient_amount > 0.0f ? ambient_amount : 0.0f;
    }
    camera->shake_amplitude = SeekLinearF(camera->shake_amplitude, amount, FRAMETIME * 2.0f);
    if (NuVecDistSqr(&camera->shake_direction, &camera->shake_target, NULL) < g_unk0063c0b8 * g_unk0063c0b8) {
        camera->shake_target.x = 0.0f;
        camera->shake_target.y = qrand() * (1.0f / 65535.0f) * g_unk0063c0b4;
        camera->shake_target.z = 0.0f;
        NuVecRotateZ(&camera->shake_target, &camera->shake_target, qrand());
        camera->shake_target.x *= 1.3333334f;
    }
    amount = g_unk0063c0bc;
    if (camera->shake_decay > 0.0f) {
        amount = g_unk0063c0bc * camera->shake_freq;
    }
    SeekVec(&camera->shake_direction, &camera->shake_direction, &camera->shake_target, amount);
    amount = g_unk0063c0c0;
    if (camera->shake_decay > 0.0f) {
        amount = g_unk0063c0c0 * camera->shake_freq;
    }
    SeekVec(&camera->shake_offset, &camera->shake_offset, &camera->shake_direction, amount);
    NuVecScale(&offset, &camera->shake_offset, camera->shake_amplitude);
    NuMtxPreRotateX(&camera->render_mtx, camera->shake_amplitude * (offset.y / g_unk0063c0b4) * 910.0f);
    NuMtxPreRotateY(&camera->render_mtx, camera->shake_amplitude * (offset.x / g_unk0063c0b4) * 910.0f);
}

extern "C" void GameCam_NewShake(GAMECAMERA *camera, float amount, float duration, float speed) {
    camera->shake_intensity = amount;
    camera->shake_decay = duration;
    camera->shake_freq = speed;
}

extern "C" void GameCam_Reset(GAMECAMERA *camera) {
    camera->mode = camera->previous_mode = -1;
    camera->judder_time = 0.0f;
    camera->shake_amplitude = 0.0f;
    camera->shake_intensity = 0.0f;
    camera->shake_decay = 0.0f;
    camera->shake_freq = 1.0f;
    camera->blend_duration = 0.0f;
    camera->blend_time = 0.0f;
    camera->sock_position.segment = -1;
    camera->sock_position.sock_index = -1;
    ObstacleCamSpl = NULL;
    MiniCutCam = 0;
    camera->position_seek = WORLD->current_level->cam_pos_seek;
    camera->angle_seek = WORLD->current_level->cam_angle_seek;
    camera->pullback_target = camera->pullback = 0.0f;
    camera->lateral_target = camera->lateral = 0.0f;
    camera->seek_override = 0;
    camera->adjusted_pitch_offset = 0.0f;
    camera->adjusted_yaw_offset = 0.0f;
    camera->look_pitch = 0.0f;
    camera->look_yaw = 0.0f;
    camera->look_pitch_target = 0.0f;
    camera->look_yaw_target = 0.0f;
}

extern "C" void GameCam_Judder(GAMECAMERA *camera, float amount, int axis, NUVEC *position) {
    float size;
    float distance;
    float range;

    size = NuFabs(amount);
    if (size > camera->judder_time) {
        if (position) {
            distance = NuVecDist(&camera->position, position, NULL);
            range = WORLD->current_level->reflection_range;
            if (distance < range) {
                size *= (range - distance) / range;
                if (size > camera->judder_time) {
                    camera->judder_duration = size;
                    camera->judder_time = size;
                    if (amount < 0.0f) {
                        camera->judder_reverse = 1;
                    } else {
                        camera->judder_reverse = 0;
                    }
                }
            }
        } else {
            camera->judder_duration = size;
            camera->judder_time = size;
            if (amount < 0.0f) {
                camera->judder_reverse = 1;
            } else {
                camera->judder_reverse = 0;
            }
        }
        camera->judder_axis = axis;
    }
}

extern "C" void GameCam_Blend(GAMECAMERA *camera, float duration, float curve, int mode) {
    if (duration > 0.0f && camera->mode != -1) {
        camera->blend_start_pitch = camera->desired_pitch;
        camera->blend_start_yaw = camera->desired_yaw;
        camera->blend_start_roll = camera->desired_roll;
        camera->blend_mode = mode ? 2 : 1;
        camera->blend_curve = curve;
        camera->blend_duration = duration;
        camera->unknown_22e = camera->previous_mode;
        camera->blend_start_position = camera->desired_position;
        camera->blend_start_target = camera->target;
        camera->reset_blend = 1;
        camera->blend_time = 0.0f;
        camera->blend_end_position = camera->desired_position;
        camera->blend_end_target = camera->target;
    }
}

static void PerspectMidPoint(NUVEC *result, NUVEC *first, NUVEC *second, NUVEC *position) {
    float distance[2];
    float ratio;

    distance[0] = NuVecDist(position, first, NULL);
    distance[1] = NuVecDist(position, second, NULL);
    ratio = distance[0] / (distance[0] + distance[1]);
    result->x = (second->x - first->x) * ratio + first->x;
    result->y = (second->y - first->y) * ratio + first->y;
    result->z = (second->z - first->z) * ratio + first->z;
}

static void MakePlayPlane(PLAYPLANE *plane, NUVEC *a, NUVEC *b, NUVEC *c, NUVEC *d) {
    NUVEC first_edge;
    NUVEC second_edge;

    plane->point.x = (a->x + b->x + c->x + d->x) * 0.25f;
    plane->point.y = (a->y + b->y + c->y + d->y) * 0.25f;
    plane->point.z = (a->z + b->z + c->z + d->z) * 0.25f;
    NuVecSub(&first_edge, b, a);
    NuVecSub(&second_edge, c, a);
    NuVecCross(&plane->normal, &first_edge, &second_edge);
    NuVecNorm(&plane->normal, &plane->normal);
}

extern "C" void FUN_0040ba70(GAMECAMERA *camera) {
    NUVEC ray;
    PLAYCORNER corners[4];
    int i;

    for (i = 0; i < 4; i++) {
        ray.x = g_unk0063c0c8[i].x * PANEL3DMULX;
        ray.y = g_unk0063c0c8[i].y * PANEL3DMULY;
        ray.z = g_unk0063c0c8[i].z;
        NuVecMtxRotate(&ray, &ray, g_unk00660c68 ? &camera->render_mtx : &camera->target_mtx);
        NuVecAdd(&corners[i].near_point, &ray, &camera->position);
        NuVecNorm(&ray, &ray);
        corners[i].far_point.x = corners[i].near_point.x + g_unk0063c0f8 * ray.x;
        corners[i].far_point.y = corners[i].near_point.y + g_unk0063c0f8 * ray.y;
        corners[i].far_point.z = corners[i].near_point.z + g_unk0063c0f8 * ray.z;
        corners[i].near_point.x -= ray.x * 0.333f;
        corners[i].near_point.y -= ray.y * 0.333f;
        corners[i].near_point.z -= ray.z * 0.333f;
    }
    MakePlayPlane(&g_unk03735c40[1], &corners[0].near_point, &corners[0].far_point, &corners[2].far_point, &corners[2].near_point);
    MakePlayPlane(&g_unk03735c40[2], &corners[1].far_point, &corners[1].near_point, &corners[3].near_point, &corners[3].far_point);
    MakePlayPlane(&g_unk03735c40[3], &corners[0].near_point, &corners[1].near_point, &corners[1].far_point, &corners[0].far_point);
    MakePlayPlane(&g_unk03735c40[4], &corners[2].near_point, &corners[2].far_point, &corners[3].far_point, &corners[3].near_point);
    MakePlayPlane(&g_unk03735c40[0], &corners[0].near_point, &corners[2].near_point, &corners[3].near_point, &corners[1].near_point);
    MakePlayPlane(&g_unk03735c40[5], &corners[0].far_point, &corners[1].far_point, &corners[3].far_point, &corners[2].far_point);
}

extern "C" void ViewCamSetActive(int mode, GAMEPAD *pad) {
    if (player) {
        g_unk0063c0fc.mode = mode;
        if (mode) {
            g_unk0063c0fc.pad = pad;
            g_unk0063c0fc.target = player->collision_position;
        } else {
            g_unk0063c0fc.pad = NULL;
        }
    }
}

extern "C" GAMEPAD *ViewCamGetGamePad(void) {
    return g_unk0063c0fc.pad;
}

/* Whether the camera sees the players: they are drawn differently when it does not. */
extern "C" void FUN_0040bd00(void) {
    GAMEOBJECT *object;
    NUVEC sample;
    NUVEC ray;
    int was_blocked;
    int i;

    if (VehicleArea) {
        return;
    }
    for (i = 0; i < 2; i++) {
        object = Player[i];
        if (!object || !(object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
            continue;
        }
        if (Fade == -0.1f && !object->dead && object->player.character_context != 0x2c && !(object->player.hud_icon_timer > 0.0f) &&
            GetMenuID() == -1 && object->player.character_context != 0xf && !object->player.rider && WORLD->level_idx != 0x24 &&
            (!(object->character_data->model_flags & CHARACTER_MODEL_ASTROMECH) || !(object->player.communicate_blend > 0.0f))) {
            was_blocked = object->camera_blocked_now;
            if ((GameTimer.update_count & 1) == i) {
                sample.x = sample.y = 0.0f;
                sample.z = object->bounds_radius * (qrand() * (1.0f / 65535.0f));
                NuVecRotateX(&sample, &sample, -16384.0f * (qrand() * (1.0f / 65535.0f)));
                sample.y *= object->bounds_half_height / object->bounds_radius;
                NuVecRotateY(&sample, &sample, qrand());
                NuVecAdd(&sample, &sample, &object->collision_position);
                NuVecSub(&ray, &sample, &GameCam->position);
                object->camera_blocked_now = NewRayCast(&GameCam->position, &ray, 0.0f, 0);
            }
            if (object->camera_blocked_now == was_blocked) {
                if (object->camera_blocked_time < g_unk0063c124) {
                    object->camera_blocked_time += FRAMETIME;
                    if (object->camera_blocked_time >= g_unk0063c124) {
                        object->camera_blocked_time = g_unk0063c124;
                        object->camera_blocked = object->camera_blocked_now;
                    }
                }
            } else {
                object->camera_blocked_time = 0.0f;
            }
        } else {
            object->flags_ef0 &= 0xfffcffff;
            object->camera_blocked_time = 0.0f;
        }
    }
}

extern "C" void SetEnvMapMtx(void) {
    NUMTX mtx;
    NUVEC scalevec;

    scalevec.x = 0.5f;
    scalevec.y = 0.5f;
    scalevec.z = 0.5f;
    NuMtxInvR(&mtx, &global_camera.mtx);
    NuMtxScale(&mtx, &scalevec);
    mtx._30 = 0.5f;
    mtx._31 = 0.5f;
    mtx._32 = 0.0f;
    mtx._33 = 1.0f;
    mtx._23 = 0.0f;
    mtx._13 = 0.0f;
    mtx._03 = 0.0f;
    NuRndrSetEnvMapMtx(&mtx);
}

extern "C" void SetCameraMatrices(void) {
    NuRndrSetSpecularLight(NULL, NULL);
    SetEnvMapMtx();
}

/* 0 when it is not in a narrow sock, 2 on Dagobah. */
static int GetNarrowSock(GAMEOBJECT *object) {
    int sock = object->sock_index;
    int i;

    if (sock == -1 || !(WORLD->sock_sys->socks[sock].flags & 0x1000)) {
        return 0;
    }
    for (i = 0; g_unk0063c138[i].level != -1; i++) {
        if (WORLD->level_idx == g_unk0063c138[i].level && object->sock_index == g_unk0063c138[i].sock &&
            object->sock_position.distance >= g_unk0063c138[i].start && object->sock_position.distance <= g_unk0063c138[i].end) {
            return 0;
        }
    }
    return WORLD->area_index == 5 ? 2 : 1;
}

extern "C" int InNarrowSock(GAMEOBJECT *object) {
    GAMEOBJECT *other;

    if ((!VehicleArea && WORLD->area_index != 0x14) || disable_narrow_socks) {
        return 0;
    }
    if (object->player_index != -1) {
        other = NULL;
        if (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) {
            if (object == Player[0]) {
                other = Player[1];
            } else if (object == Player[1]) {
                other = Player[0];
            }
        }
        if (other && (other->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && !GetNarrowSock(other)) {
            return 0;
        }
        if (GetNarrowSock(object)) {
            return 1;
        }
    }
    return 0;
}

extern "C" int GoingForwardsAlongNarrowSock(GAMEOBJECT *object) {
    int forwards;

    if (object->player.in_narrow_socket) {
        u16 heading = object->sock_heading;
        forwards = abs(RotDiff(heading, object->movement_angle)) < 0x4000;
        if (object->player.character_context == CHARACTER_CONTEXT_TURN &&
            object->player.context_timer < object->player.context_duration * 0.8f) {
            forwards = 1 - forwards;
        }
        return forwards;
    }
    return 0;
}

/* The part of MoveGameCamera that gives PerspectMidPoint above its caller. */
extern "C" void Unk_InlineUser_0040bf60(NUVEC *result, NUVEC *positions, GAMECAMERA *camera) {
    PerspectMidPoint(result, &positions[0], &positions[1], &camera->position);
}
