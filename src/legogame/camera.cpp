// from saga-pc src/legogame/camera.cpp
#include "legogame/gamecam.h"
#include "legoapi/levels.h"
#include "legoapi/areas.h"
#include "legoapi/audio.h"
#include "legoapi/characters.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizmo.h"
#include "gameapi/effects/objects/part.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/cutscenes.h"
#include "legoapi/edsplines.h"
#include "legoapi/screen.h"
#include "legoapi/world.h"
#include "legogame/movetables.h"
#include "legogame/cable.h"
#include "legogame/customise.h"
#include "legogame/game_obj.h"
#include "legogame/levels.h"
#include "legogame/missions.h"
#include "legogame/shop.h"
#include "legogame/game.h"
#include "legogame/grabber.h"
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

/* The two ends of one edge of what the camera sees. */
typedef struct PLAYCORNER {
    NUVEC near_point;
    NUVEC far_point;
} PLAYCORNER;

/* A camera of the pad for looking around the player. */
typedef struct VIEWCAM {
    int mode;         /* 0x00 */
    NUVEC target;     /* 0x04 */
    i16 pitch;        /* 0x10 */
    i16 yaw;          /* 0x12 */
    float distance;   /* 0x14 */
    float unknown_18; /* 0x18 */
    float unknown_1c; /* 0x1c */
    float unknown_20; /* 0x20 */
    GAMEPAD *pad;     /* 0x24 */
} VIEWCAM;

extern "C" {
    extern float CutBorderScale;
    extern float ObstacleCamTime;
    extern float ObstacleCamEnd;
    extern float ObstacleCamBlendOutTime;
    extern float Fade;
    extern float PANEL3DMULX;
    extern float PANEL3DMULY;
    extern float g_unk03735fb8;
    extern float g_unk03735c20;
    extern int g_unk03735c24;
    extern NUGSPLINE g_unk03735f30;
    extern NUVEC g_unk03735fa0[2];

    int ObstacleChain_GetPhase(WORLDINFO *world, int chain);
    extern NUGSPLINE *ObstacleCamSpl;
    extern int g_unk03735fbc; /* the obstacle camera stays until a player moves */
    extern NUVEC g_unk03735c30;
    extern float g_unk03735f20;
    extern NUMTX g_unk03735f40;
    extern NUVEC g_unk03735f90;
    extern float g_unk03735f9c;
    extern int g_unk00660c5c; /* the camera of a door is used */
    extern int g_unk00660c60; /* and it looks at the players */
    extern int g_unk037063f0; /* the area that the minikit viewer shows */
    extern u16 g_unk036f604c[2];
    extern int g_unk03713078;
    extern unsigned char g_unk03710b2e;
    extern NUVEC *g_unk037079a0[8]; /* the position of each player at the start */
    extern float CutSceneCameraFocalLength;
    extern int newgamecam;
    extern float newgamecamtime;
    extern int PLAYERCOUNT;
    extern char CutSceneCameraCTRL;
    extern char set_cutscenecammtx;
    extern NUMTX cutscenecammtx;

    void SetEnvMapMtx(void);
    int AveragePlayerPos(NUVEC *position, SOCKPOSITION *sock);
    int SockSysCamera(SOCKSYS *sock_sys, NUVEC *camera_position, int reset, NUVEC *focus, NUVEC *positions, int count,
                      SOCKPOSITION *sock_position, NUVEC *position, NUVEC *target, float *blend_duration, float *position_seek,
                      float *angle_seek, float *shake, float *separation);
}

extern NUVEC *shopcampos;
extern NUVEC *shopcamlookat;
extern NUVEC g_unk037130c0[];

#define LEVEL_JABBASPALACEB 0x7e
#define LEVEL_TATOOINEE 0x0f
#define LEVEL_DEATHSTARBATTLED 0x36
#define LEVEL_CLOUDCITYTRAPB 0x71
#define LEVEL_SARLACCPITA 0x86
#define LEVEL_SARLACCPITC 0x88
#define LEVEL_SPEEDERCHASEA 0x8c
#define LEVEL_ENDORBATTLEC 0x92
#define LEVEL_DEATHSTAR2BATTLED 0x9b
#define LEVEL_TITLES 0xb1
#define LEVEL_DEMO_TITLES 0xb3
#define CHARACTER_LANDSPEEDER 0xa
#define CHARACTER_DEWBACK 0x84
#define CHARACTER_ATST 0xa0

/* GAMECAMERA.mode */
#define GAMECAM_MODE_NONE (-1)
#define GAMECAM_MODE_DEFAULT 0
#define GAMECAM_MODE_SOCKS 1
#define GAMECAM_MODE_OBSTACLE 2
#define GAMECAM_MODE_TITLES 3
#define GAMECAM_MODE_DOOR 4
#define GAMECAM_MODE_VIEWCAM 6
#define GAMECAM_MODE_ORIGIN 7
#define GAMECAM_MODE_MISSION 8
#define GAMECAM_MODE_CUSTOMISE 9
#define GAMECAM_MODE_SHOP 10
#define GAMECAM_MODE_MINIKIT_VIEWER 11
#define GAMECAM_MODE_NEW_GAME 12

#define CHARACTER_CONTEXT_FORCE 8
#define CHARACTER_CONTEXT_FORCE_DEFLECT 30
#define CHARACTER_CONTEXT_DOOMED 44
#define CHARACTER_CONTEXT_BUILD_IT 46

int GetMenuID(void);

static NUVEC *g_unk00660c54;
extern "C" int g_unk00660c64 = 0; /* the camera looks at both players, also at one that does not play */
static int g_unk00660c68;
static int g_unk00660c6c;
extern "C" {
    GAMECAMERA *g_unk0063c07c = GameCam;
}
float camstopblend = 1.0f;
static float g_unk0063c084 = 1.0f;
static float newgamecam_duration = 10.0f;
extern "C" int movegamecamera_forcesock = -1;
static float g_unk0063c090 = 0.005f;
static float g_unk0063c094 = 5.0f; /* how near a walker lifts the camera, and how high */
static float g_unk0063c098 = 4.0f;
static float g_unk0063c09c = 5.0f;
static float g_unk0063c0a0 = 1.5f;
float g_unk0063c0a4 = 3.0f;
float g_unk0063c0a8 = 1.75f;
static int g_unk0063c0ac = 10; /* the degrees that the pad turns the camera by */
static int g_unk0063c0b0 = 15;
static float g_unk0063c0b4 = 0.1f;
static float g_unk0063c0b8 = 0.025f;
static float g_unk0063c0bc = 10.0f;
static float g_unk0063c0c0 = 2.0f;
static int g_unk0063c0c4 = 1;
static NUVEC g_unk0063c0c8[4] = {{-0.85f, 0.85f, 1.0f}, {0.85f, 0.85f, 1.0f}, {-0.85f, -0.85f, 1.0f}, {0.85f, -0.85f, 1.0f}};
static float g_unk0063c0f8 = 5.0f;
static VIEWCAM g_unk0063c0fc = {0, {1.0e9f, 0.0f, 0.0f}, -0x2000, -0x733c, 2.66f, 0.0f, 120.0f, 200.0f, NULL};
static float g_unk0063c124 = 0.5f;
float g_unk0063c128 = 0.35f;
float g_unk0063c12c = 0.1f;
float g_unk0063c130 = 0.35f;
float g_unk0063c134 = 0.1f;
extern "C" {
    NARROWSOCKEXCEPTION g_unk0063c138[4] = {{54, 1, 67.5f, 999.0f}, {153, 0, 67.5f, 999.0f}, {154, 0, 30.0f, 999.0f}, {-1}};
}
PLAYPLANE g_unk03735c40[6];

/* The right sticks of the players turn the camera a little. */
static void FUN_0040aaf0(GAMECAMERA *camera) {
    int i;
    camera->look_pitch_target = 0.0f;
    camera->look_yaw_target = 0.0f;
    if (!MiniCutCam) {
        float count = 0.0f;
        for (i = 0; i < 2; i++) {
            if (Player[i] && (Player[i]->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && Player[i]->player.pad->bound_pad) {
                float x = (Player[i]->player.pad->bound_pad->r_alg_x - 127.5f) * (1.0f / 127.5f);
                float y = (Player[i]->player.pad->bound_pad->r_alg_y - 127.5f) * (1.0f / 127.5f);
                y *= (g_unk0063c0ac * 65536 / 360) * WORLD->current_level->cam_look_rot_mul_x;
                camera->look_pitch_target += y;
                x *= (g_unk0063c0b0 * 65536 / 360) * WORLD->current_level->cam_look_rot_mul_y;
                camera->look_yaw_target += x;
                count += 1.0f;
            }
        }
        if (count > 1.0f) {
            float scale = 1.0f / count;

            camera->look_pitch_target *= scale;
            camera->look_yaw_target *= scale;
        }
    }
    camera->look_pitch = SeekLinearF(camera->look_pitch, camera->look_pitch_target, (g_unk0063c0ac * 65536 / 360) * FRAMETIME * 2.0f);
    camera->look_yaw = SeekLinearF(camera->look_yaw, camera->look_yaw_target, (g_unk0063c0b0 * 65536 / 360) * FRAMETIME * 2.0f);
    camera->adjusted_pitch_offset = SeekValF(camera->adjusted_pitch_offset, camera->look_pitch, 3.0f);
    camera->adjusted_yaw_offset = SeekValF(camera->adjusted_yaw_offset, camera->look_yaw, 3.0f);
}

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
        camera->shake_target.y = g_unk0063c0b4 * (qrand() * (1.0f / 65535.0f));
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

static void ResetLook(GAMECAMERA *camera) {
    camera->adjusted_yaw_offset = camera->adjusted_pitch_offset = 0.0f;
    camera->look_yaw = camera->look_pitch = 0.0f;
    camera->look_yaw_target = camera->look_pitch_target = 0.0f;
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
        camera->unknown_22e = camera->previous_mode;
        camera->blend_duration = duration;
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

/* The point that the camera looks at for one player. */
static void PlayerCamPos(GAMEOBJECT *object, NUVEC *position, NUVEC *reference) {
    NUVEC centre;
    NUVEC focus;
    NUVEC *target;
    float height = (object->character_data->top + object->character_data->bottom) * object->character_data->model_scale * 0.5f;

    if (object->dead || object->player.character_context == CHARACTER_CONTEXT_DOOMED) {
        if (object->dead) {
            *position = object->position;
        } else {
            *position = object->previous_position;
        }
        position->y += height;
        if (VehicleArea && (object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && object->invulnerable_timer > 0.0f) {
            float blend = 1.0f - object->invulnerable_timer * 0.5f;

            if (blend < 0.5f) {
                blend = NU_SIN_LUT_F((blend + blend) * 16384.0f);
            } else {
                blend -= 0.5f;
                blend = 1.0f - (1.0f - (NU_SIN_LUT_F((blend + blend) * 32768.0f + 16384.0f) + 1.0f) * 0.5f);
            }
            position->x += object->velocity.x * blend;
            position->z += object->velocity.z * blend;
        }
        return;
    }
    position->x = object->position.x;
    position->y = object->position.y + height;
    position->z = object->position.z;
    target = NULL;
    if (object->cable && object->cable->target) {
        target = &object->cable->target->collision_position;
    } else if ((object->id == 0x82 || object->id == 0x9f) && WORLD->grabber) {
        focus.x = (WORLD->grabber->grab_position.x + position->x) * 0.5f;
        focus.y = position->y;
        focus.z = (position->z + WORLD->grabber->grab_position.z) * 0.5f;
        target = &focus;
    } else if (WORLD->level_idx == LEVEL_JABBASPALACEB && object->player.character_context == CHARACTER_CONTEXT_NONE) {
        GRABBER *grabber = WORLD->grabber;

        if (grabber && grabber->direction_switches[0] && grabber->direction_switches[1] && grabber->direction_switches[2] &&
            grabber->direction_switches[3] && ObstacleChain_GetPhase(WORLD, 20) == 3 && ObstacleChain_GetPhase(WORLD, 42) == 2) {
            float radius;
            float x;
            float z;

            centre = v000;
            for (int i = 0; i < 4; i++) {
                centre.x += grabber->direction_switches[i]->position.x;
                centre.z += grabber->direction_switches[i]->position.z;
            }
            centre.x *= 0.25f;
            centre.z *= 0.25f;
            radius = (grabber->direction_switches[3]->position.x - centre.x) * 1.5f;
            x = position->x - centre.x;
            z = position->z - centre.z;
            if (x * x + z * z < radius * radius) {
                focus.x = (grabber->grab_position.x - position->x) * 0.8f;
                focus.y = grabber->grab_position.y;
                focus.z = (grabber->grab_position.z - position->z) * 0.8f;
                focus.x += position->x;
                focus.z += position->z;
                target = &focus;
                if (g_unk0063c0c4) {
                    GameCam_Blend(GameCam, 0.75f, 0.0f, 1);
                    g_unk0063c0c4 = 0;
                    g_unk00660c6c = 1;
                }
            } else {
                g_unk0063c0c4 = 1;
                if (g_unk00660c6c) {
                    GameCam_Blend(GameCam, 0.75f, 0.0f, 1);
                    g_unk00660c6c = 0;
                }
            }
        }
    } else {
        switch (object->player.character_context) {
            case CHARACTER_CONTEXT_FORCE:
                target = &object->player.gizforce_target->position;
                break;
            case CHARACTER_CONTEXT_FORCE_PUSH:
                if (object->player.force_target) {
                    target = &object->player.force_target->collision_position;
                }
                break;
            case CHARACTER_CONTEXT_FORCE_DEFLECT:
                if (object->player.force_part && object->player.force_part->active) {
                    target = (NUVEC *)&object->player.force_part->mtx._30;
                }
                break;
            case CHARACTER_CONTEXT_BUILD_IT:
                if (object->player.buildit) {
                    target = &object->player.buildit->position;
                }
                break;
        }
    }
    if (target) {
        PerspectMidPoint(position, position, target, reference);
    }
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
/* The middle between the points that the camera looks at for the players. */
static void PlayersCamLookPos(NUVEC *target, NUVEC *reference) {
    NUVEC focus;
    int count;
    int i;

    target->x = target->y = target->z = 0.0f;
    count = 0;
    for (i = 0; i < 2; i++) {
        GAMEOBJECT *object = Player[i];

        if (object && ((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) || g_unk00660c64)) {
            PlayerCamPos(object, &focus, reference);
            NuVecAdd(target, target, &focus);
            count++;
        }
    }
    if (count > 0) {
        NuVecScale(target, target, 1.0f / count);
    }
}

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

/* The small movements of a camera that stands still. */
#define CAMERA_SWAY(period) NU_SIN_LUT_F(65536.0f * (NuFmod(GameTimer.time_elapsed, period) / period))

extern "C" void MoveGameCamera(GAMECAMERA *camera) {
    int menu_id;
    int previous_mode;
    SOCKPOSITION previous_sock_position;
    NUVEC position;
    NUVEC target;
    NUVEC direction;
    NUVEC offset;
    NUVEC delta;
    NUVEC rail_position;
    float position_seek;
    float angle_seek;
    float blend;
    float angle_blend;
    float amount;
    float dx;
    float dy;
    float dz;
    float separation;
    int roll_override;
    u16 roll_hint;
    int roll_hint_valid;
    int pitch;
    int yaw;
    int roll;
    int i;
    NUVEC player_focus[2];
    NUVEC player_positions[2];
    GAMEOBJECT *camera_players[2];
    int player_roll[2];
    int player_lean[2];
    int vehicle_player[2];
    u16 player_yaw[2];
    int count = 0;
    float nearest_distance;
    float roll_seek_override = 0.0f;
    float blend_duration = 0.5f;
    float camera_shake = 0.0f;
    float lookahead = 0.0f;
    float speeder_yaw = -1.0f;
    float speeder_speed = 0.0f;

    nucamera_farclip_hack = WORLD->current_level->farclip_hack;
    MiniCutCam = 0;
    menu_id = GetMenuID();
    if (MainRenderTime < 1.0f) {
        camera->render_mtx = numtx_identity;
        camera->mtx = numtx_identity;
        pNuCam->mtx = camera->render_mtx;
        NuCameraSet(pNuCam);
        ResetLook(camera);
        return;
    }
    if (CutSceneCameraCTRL && (CUTSTOPGAME || CUTCAMONLY)) {
        camera->render_mtx = cutscenecammtx;
        camera->mtx = cutscenecammtx;
        set_cutscenecammtx = 0;
        pNuCam->mtx = camera->render_mtx;
        if (CutSceneCameraFocalLength > 0.0f) {
            pNuCam->fov = NuCameraFocalLenToFOV(CutSceneCameraFocalLength);
            if (g_unk03710b2e == 1) {
                pNuCam->fov *= 0.75f;
            } else if (g_unk03710b2e == 2) {
                pNuCam->fov *= 0.8333333f;
            }
        }
        NuCameraSet(pNuCam);
        g_unk03735f40 = camera->render_mtx;
        g_unk03713078 = 1;
        return;
    }
    if ((!CutSceneCameraCTRL && CUTSTOPGAME) || new_mode != -1 || new_level != -1) {
        ResetLook(camera);
        return;
    }
    camera->previous_mode = camera->mode;
    previous_mode = camera->mode;
    previous_sock_position = camera->sock_position;
    camera->mode = GAMECAM_MODE_NONE;
    if (g_unk0063c0fc.pad) {
        camera->mode = GAMECAM_MODE_VIEWCAM;
    }
    if (newgamecam) {
        newgamecamtime += FRAMETIME;
        if (newgamecamtime >= newgamecam_duration || !WORLD->newgame_cam_spline || !WORLD->newgame_look_spline) {
            newgamecam = 0;
        }
    }
    if (newgamecam) {
        camera->mode = GAMECAM_MODE_NEW_GAME;
    } else if (SHOPACTIVE && shopcampos && shopcamlookat) {
        camera->mode = GAMECAM_MODE_SHOP;
    } else if (menu_id == 12 && g_unk037063f0 != -1 && AData[g_unk037063f0].viewer_spline) {
        camera->mode = GAMECAM_MODE_MINIKIT_VIEWER;
    } else if (menu_id == 10 && WORLD->customise_cam_spline) {
        camera->mode = GAMECAM_MODE_CUSTOMISE;
    } else if (menu_id == 9 && WORLD->mission_cam_spline) {
        camera->mode = GAMECAM_MODE_MISSION;
    } else if (ObstacleCamSpl && (ObstacleCamTime <= ObstacleCamEnd || g_unk03735fbc)) {
        float old_time = ObstacleCamTime;

        if (ObstacleCamTime < ObstacleCamEnd) {
            ObstacleCamTime += FRAMETIME;
        }
        if (ObstacleCamTime >= ObstacleCamEnd) {
            ObstacleCamTime = ObstacleCamEnd;
            if (g_unk03735fbc) {
                camera->mode = GAMECAM_MODE_OBSTACLE;
                for (i = 0; g_unk03735fbc && i < 2; i++) {
                    if (Player[i] && (Player[i]->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) &&
                        (!Player[i]->model_draw_result || Player[i]->player.pad->input_magnitude > 0.0f ||
                         (Player[i]->player.pad->buttons_held & 0x8ff))) {
                        g_unk03735fbc = 0;
                    }
                }
            } else {
                ObstacleCamSpl = NULL;
                if (ObstacleCamBlendOutTime <= 0.0f) {
                    GameCam_Reset(camera);
                    previous_mode = camera->mode;
                    camera->previous_mode = camera->mode;
                    previous_sock_position = camera->sock_position;
                    CutBorderScale = 0.0f;
                } else {
                    blend_duration = ObstacleCamBlendOutTime;
                }
            }
        } else if (ObstacleCamTime >= g_unk03735fb8 && ObstacleCamTime < ObstacleCamEnd) {
            camera->mode = GAMECAM_MODE_OBSTACLE;
            if (g_unk03735fb8 > 0.0f && old_time < g_unk03735fb8 && g_unk03735c20 <= 0.0f) {
                camera->previous_mode = GAMECAM_MODE_NONE;
                camera->blend_time = camera->blend_duration = 0.0f;
                CutBorderScale = 1.0f;
            }
        }
    } else if (g_unk00660c5c && g_unk00660c60 && g_unk03735f20 > 0.0f) {
        g_unk03735f20 -= FRAMETIME;
        camera->mode = GAMECAM_MODE_DOOR;
    }
    if (camera->mode == GAMECAM_MODE_NONE) {
        camera->mode = GAMECAM_MODE_DEFAULT;
        if (g_unk00660c5c && !g_unk036f60d0) {
            camera->mode = GAMECAM_MODE_DOOR;
        } else if (WORLD->current_level->flags & 0x40) {
            camera->mode = GAMECAM_MODE_ORIGIN;
        } else if ((WORLD->level_idx == LEVEL_TITLES || (GAMEDEMO && WORLD->level_idx == LEVEL_DEMO_TITLES)) && WORLD->titles_cam_spline) {
            camera->mode = GAMECAM_MODE_TITLES;
        } else if (PLAYERCOUNT > 0 && WORLD->sock_sys) {
            camera->mode = GAMECAM_MODE_SOCKS;
        }
    }
    if (camera->mode != previous_mode) {
        if (previous_mode == GAMECAM_MODE_DOOR) {
            float delay = g_unk00660c60 ? 0.0f : g_unk03735f20;
            GameCam_Blend(camera, g_unk03735f9c, delay, 1);
            g_unk00660c5c = 0;
        } else if (previous_mode != GAMECAM_MODE_NONE) {
            float duration;

            if (camera->mode == GAMECAM_MODE_OBSTACLE) {
                duration = g_unk03735c20;
            } else if (camera->mode == GAMECAM_MODE_SHOP || previous_mode == GAMECAM_MODE_SHOP) {
                duration = g_unk0063c084;
            } else if (camera->mode == GAMECAM_MODE_MINIKIT_VIEWER || previous_mode == GAMECAM_MODE_MINIKIT_VIEWER) {
                duration = 1.5f;
            } else if (camera->mode == GAMECAM_MODE_CUSTOMISE || previous_mode == GAMECAM_MODE_CUSTOMISE) {
                duration = GAMEDEMO ? 3.0f : 1.5f;
            } else if (camera->mode == GAMECAM_MODE_MISSION || previous_mode == GAMECAM_MODE_MISSION) {
                duration = 1.5f;
            } else {
                duration = blend_duration;
            }
            if (camera->previous_mode != GAMECAM_MODE_NONE && duration != 0.0f) {
                GameCam_Blend(camera, duration, 0.0f, 1);
            }
        }
    }
    if (camera->mode == GAMECAM_MODE_OBSTACLE || camera->mode == GAMECAM_MODE_DOOR) {
        MiniCutCam = camera->blend_time < camera->blend_duration ? 1 : (g_unk03735fbc ? 3 : 2);
    } else if (camera->blend_time < camera->blend_duration &&
               (camera->unknown_22e == GAMECAM_MODE_OBSTACLE || camera->unknown_22e == GAMECAM_MODE_DOOR)) {
        MiniCutCam = 4;
    }
    position = *g_unk037079a0[0];
    position_seek = WORLD->current_level->cam_pos_seek;
    angle_seek = WORLD->current_level->cam_angle_seek;
    roll_override = 0;
    roll_hint_valid = 0;
    roll_hint = 0;
    blend_duration = 0.5f;
    target = v000;
    switch (camera->mode) {
        case GAMECAM_MODE_SOCKS: {
            int player_count = 0;
            int vehicle_count = 0;

            for (i = 0; i < 2; i++) {
                GAMEOBJECT *object = Player[i];

                if (object && ((object->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) || g_unk00660c64) &&
                    (BonusWinner == -1 || i == BonusWinner)) {
                    vehicle_player[i] = object->character_data->model_flags & CHARACTER_MODEL_VEHICLE;
                    if (vehicle_player[i]) {
                        vehicle_count++;
                        if (object->id == CHARACTER_LANDSPEEDER) {
                            if (lookahead != 0.0f) {
                                lookahead += object->horizontal_velocity_magnitude * 0.6f;
                                lookahead *= 0.5f;
                                speeder_yaw += object->movement_angle;
                                speeder_yaw *= 0.5f;
                                speeder_speed += object->horizontal_velocity_magnitude;
                                speeder_speed *= 0.5f;
                            } else {
                                lookahead = object->horizontal_velocity_magnitude * 0.6f;
                                speeder_yaw = object->movement_angle;
                                speeder_speed = object->horizontal_velocity_magnitude;
                            }
                        }
                    }
                    PlayerCamPos(object, &player_focus[player_count], &camera->position);
                    NUVEC *source_position;
                    if (object->player.character_context == CHARACTER_CONTEXT_DOOMED && !object->dead) {
                        source_position = &object->previous_position;
                    } else {
                        source_position = &object->position;
                    }
                    player_positions[player_count] = *source_position;
                    if (object->character_data->model_flags & CHARACTER_MODEL_VEHICLE) {
                        player_roll[player_count] = RotDiff(0, object->player.movement_lean_angle);
                        player_lean[player_count] = RotDiff(0, object->player.tertiary_lean_angle);
                    } else {
                        player_roll[player_count] = 0;
                        player_lean[player_count] = 0;
                    }
                    player_yaw[player_count] = object->movement_angle;
                    camera_players[player_count] = object;
                    player_count++;
                }
            }
            if (player_count > 0) {
                float ease;

                complexsockposition_forcesock = movegamecamera_forcesock;
                i = SockSysCamera(WORLD->sock_sys, &camera->position, camera->mode != camera->previous_mode, player_focus, player_positions,
                                  player_count, &camera->sock_position, &position, &target, &blend_duration, &position_seek, &angle_seek,
                                  &camera_shake, &separation);
                blend_duration *= 1.5f;
                rail_position = position;
                if (WORLD->current_level->cam_pullback_dist > 0.0f) {
                    NUVEC behind;
                    float pullback;
                    u16 heading;
                    int angle = NuAtan2D(target.x - position.x, target.z - position.z);

                    NuVecSub(&behind, &position, &target);
                    behind.y = 0.0f;
                    NuVecNorm(&behind, &behind);
                    if (vehicle_count <= 0) {
                        pullback = 0.0f;
                    } else if (WORLD->level_idx == LEVEL_SPEEDERCHASEA && disable_narrow_socks) {
                        pullback = 0.0f;
                    } else {
                        if (player_count == 2) {
                            if (vehicle_player[0] && vehicle_player[1]) {
                                int turn = RotDiff(player_yaw[0], player_yaw[1]);
                                heading = player_yaw[0] + turn / 2;
                            } else if (vehicle_player[0]) {
                                heading = player_yaw[0];
                            } else {
                                heading = player_yaw[1];
                            }
                        } else if (vehicle_player[0]) {
                            heading = player_yaw[0];
                        } else {
                            heading = player_yaw[1];
                        }
                        i = RotDiff(angle, heading);
                        pullback = 0.0f;
                        if ((camera->sock_position.sock_index == -1 ||
                             !(WORLD->sock_sys->socks[camera->sock_position.sock_index].flags & 0x2000)) &&
                            abs(i) > 0x4000) {
                            int excess = abs(i) - 0x4000;
                            pullback = excess * (1.0f / 16384.0f);
                        }
                    }
                    camera->pullback_target = SeekLinearF(camera->pullback_target, pullback, FRAMETIME);
                    camera->pullback = SeekValF(camera->pullback, camera->pullback_target, 3.0f);
                    float pull_distance = camera->pullback * WORLD->current_level->cam_pullback_dist;
                    NuVecScale(&delta, &behind, pull_distance);
                    NuVecAdd(&position, &position, &delta);
                    NuVecAdd(&target, &target, &delta);
                    amount = 0.0f;
                    if (vehicle_count > 0 && (camera->sock_position.sock_index == -1 ||
                                              !(WORLD->sock_sys->socks[camera->sock_position.sock_index].flags & 0x2000))) {
                        int across = abs(0x4000 - abs(i));
                        amount = 1.0f - across * (1.0f / 16384.0f);
                        if (i < 0) {
                            amount = -amount;
                        }
                    }
                    camera->lateral_target = SeekLinearF(camera->lateral_target, amount, FRAMETIME);
                    camera->lateral = SeekValF(camera->lateral, camera->lateral_target, 3.0f);
                    NuVecRotateY(&delta, &behind, 0x4000);
                    float shift = WORLD->current_level->cam_lateral_dist * camera->lateral * 0.5f;
                    NuVecScale(&delta, &delta, shift);
                    NuVecSub(&position, &position, &delta);
                    NuVecSub(&target, &target, &delta);
                }
                if (lookahead != 0.0f) {
                    float opposite = camera->heading - 0x8000;

                    if (opposite < 0.0f) {
                        opposite += 65536.0f;
                    }
                    NuVecSub(&delta, &position, &target);
                    NuVecNorm(&delta, &delta);
                    NuVecScale(&delta, &delta, lookahead);
                    position.y += lookahead;
                    if (opposite - 4096.0f < speeder_yaw && opposite + 4096.0f > speeder_yaw) {
                        speeder_speed *= 0.5f;
                        float sine = NU_SIN_LUT_F(opposite);
                        position.x += sine * speeder_speed + delta.x;
                        position.z += NU_SIN_LUT_F(opposite + 16384.0f) * speeder_speed + delta.z;
                    } else if (camera->heading - 0x1000 < speeder_yaw && camera->heading + 0x1000 > speeder_yaw) {
                        speeder_speed *= 0.75f;
                        position.x += NU_SIN_LUT(camera->heading) * speeder_speed + delta.x;
                        position.z += NU_SIN_LUT(camera->heading + 0x4000) * speeder_speed + delta.z;
                    } else {
                        position.x += delta.x;
                        position.z += delta.z;
                    }
                    GameCam_Blend(GameCam, 0.75f, 0.0f, 0);
                } else {
                    GAMEOBJECT *walker = NULL;
                    NUVEC average;
                    if (WORLD->level_idx == LEVEL_SPEEDERCHASEA || WORLD->level_idx == LEVEL_ENDORBATTLEC) {
                        AveragePlayerPos(&average, NULL);
                    } else {
                        walker = FindNearestGameObject(&position, NULL, 0, g_unk0063c094, 0.0f, -1, CHARACTER_ATST, -1, &nearest_distance,
                                                       0, NULL);
                    }
                    if (walker) {
                        int is_player = 0;

                        for (i = 0; i < 8; i++) {
                            GAMEOBJECT *object = Player[i];
                            if (object && object == walker) {
                                is_player = 1;
                            }
                        }
                        if (is_player) {
                            lookahead = g_unk0063c098;
                        } else {
                            lookahead = g_unk0063c098 * 0.5f;
                        }
                        float distance = NuFsqrt(nearest_distance);
                        ease = 1.0f - distance / g_unk0063c094;
                        if (ease < 0.0f) {
                            ease = 0.0f;
                        }
                        ease = 1.0f - (NU_SIN_LUT_F(ease * 32768.0f + 16384.0f) + 1.0f) * 0.5f;
                        NuVecSub(&delta, &position, &target);
                        NuVecNorm(&delta, &delta);
                        float lift = ease * lookahead;
                        NuVecScale(&delta, &delta, lift);
                        position.y += lift;
                        position.x += delta.x;
                        position.z += delta.z;
                    }
                    if (lookahead == 0.0f && FindNearestGameObject(&position, NULL, 0, g_unk0063c094, 0.0f, -1, CHARACTER_DEWBACK, -1,
                                                                   &nearest_distance, 0, NULL)) {
                        float distance = NuFsqrt(nearest_distance);
                        ease = 1.0f - distance / g_unk0063c09c;
                        ease = 1.0f - (NU_SIN_LUT_F(ease * 32768.0f + 16384.0f) + 1.0f) * 0.5f;
                        NuVecSub(&delta, &position, &target);
                        NuVecNorm(&delta, &delta);
                        NuVecScale(&delta, &delta, ease * g_unk0063c0a0);
                        position.y += ease * g_unk0063c0a0;
                        position.x += delta.x;
                        position.z += delta.z;
                    }
                }
                if (WORLD->level_idx == LEVEL_TATOOINEE && lookahead == 0.0f) {
                    NUVEC average;
                    float distance;

                    AveragePlayerPos(&average, NULL);
                    NuVecSub(&delta, &rail_position, &average);
                    distance = NuVecMagSqr(&delta);
                    float ease;
                    if (player2) {
                        ease = 0.0f;
                    } else {
                        ease = distance * (1.0f / 125.0f);
                        if (ease > 0.75f) {
                            ease = 0.6f;
                        }
                    }
                    float scale = NU_SIN_LUT_F(16384.0f + (32768.0f + ease * 16384.0f)) + 1.0f;
                    NuVecScale(&delta, &delta, scale);
                    delta.y = 0.0f;
                    NuVecSub(&position, &position, &delta);
                }
                if (WORLD->current_level->cam_tilt != 0.0f && camera->mode == camera->previous_mode) {
                    int total = 0;
                    float tilt;

                    NuVecRotateY(&direction, &v001, camera->heading);
                    for (i = 0; i < player_count; i++) {
                        int lean = -RotDiff(0, player_roll[i]);
                        GAMEOBJECT *object = camera_players[i];
                        total += lean * (direction.x * object->facing_direction.x + direction.z * object->facing_direction.z);
                    }
                    LEVELDATA *level = WORLD->current_level;
                    tilt = level->cam_tilt;
                    if (player_count > 1) {
                        float scale = 1.0f / player_count;
                        tilt *= scale;
                    }
                    if (WORLD->level_idx == LEVEL_DEATHSTARBATTLED && camera->sock_position.sock_index == g_unk0063c138[0].sock &&
                        camera->sock_position.distance < g_unk0063c138[0].start) {
                        tilt += tilt;
                    }
                    roll = total * tilt;
                    roll_hint = roll;
                    roll_override = -1;
                    roll_hint_valid = 1;
                    roll_seek_override = 1.0f;
                }
                if (BonusWinner != -1) {
                    ease = NuVecDist(&position, &target, &delta);
                    NuVecNorm(&delta, &delta);
                    float closer = ease * 0.666f;
                    NuVecScale(&delta, &delta, closer);
                    NuVecAdd(&position, &target, &delta);
                }
            }
            movegamecamera_forcesock = -1;
            break;
        }
        case GAMECAM_MODE_OBSTACLE:
            if (g_unk00660c54) {
                g_unk03735fa0[1] = *g_unk00660c54;
            }
            position = ((NUVEC *)ObstacleCamSpl->pts)[0];
            target = ((NUVEC *)ObstacleCamSpl->pts)[1];
            ComplexSockPosition(WORLD->sock_sys, &position, -1, -1, &camera->sock_position);
            CancelHint();
            break;
        case GAMECAM_MODE_DOOR:
            position = g_unk03735f90;
            target = g_unk03735c30;
            if (g_unk00660c60) {
                PlayersCamLookPos(&target, &position);
            }
            ComplexSockPosition(WORLD->sock_sys, &position, -1, -1, &camera->sock_position);
            break;
        case GAMECAM_MODE_TITLES:
            position = ((NUVEC *)WORLD->titles_cam_spline->pts)[0];
            target = ((NUVEC *)WORLD->titles_cam_spline->pts)[1];
            if (WORLD->level_idx == LEVEL_DEMO_TITLES && GAMEDEMO == 1) {
                target.x = position.x - (target.x - position.x);
                target.y = position.y - (target.y - position.y);
                target.z = position.z - (target.z - position.z);
            }
            break;
        case GAMECAM_MODE_ORIGIN:
            position.x = 0.0f;
            position.y = 0.0f;
            position.z = 0.0f;
            target.x = 0.0f;
            target.y = 0.0f;
            target.z = 1.0f;
            break;
        case GAMECAM_MODE_VIEWCAM: {
            float speed = NuFabs(g_unk0063c0fc.distance) * g_unk0063c090 * FRAMETIME;

            if (g_unk0063c0fc.pad) {
                i16 angle;

                offset.x = g_unk0063c0fc.pad->bound_pad->ldx * speed;
                offset.y = g_unk0063c0fc.pad->bound_pad->l1_alg * speed;
                offset.y -= g_unk0063c0fc.pad->bound_pad->l2_alg * speed;
                offset.z = g_unk0063c0fc.pad->bound_pad->ldy * speed;
                NuVecRotateY(&offset, &offset, camera->heading);
                NuVecAdd(&g_unk0063c0fc.target, &g_unk0063c0fc.target, &offset);
                angle = g_unk0063c0fc.pitch - g_unk0063c0fc.pad->bound_pad->rdy * 2.0f;
                g_unk0063c0fc.pitch = angle > 0x4000 ? 0x4000 : angle;
                g_unk0063c0fc.pitch = g_unk0063c0fc.pitch < -0x4000 ? -0x4000 : g_unk0063c0fc.pitch;
                g_unk0063c0fc.yaw = g_unk0063c0fc.yaw - g_unk0063c0fc.pad->bound_pad->rdx * 4.0f;
                if (!(g_unk0063c0fc.pad->bound_pad->paddata & PADBIT_SELECT)) {
                    float step = 0.1f / g_unk0063c0fc.unknown_1c;

                    g_unk0063c0fc.distance -= g_unk0063c0fc.pad->bound_pad->r1_alg * step;
                    g_unk0063c0fc.distance += g_unk0063c0fc.pad->bound_pad->r2_alg * step;
                    if (0.1f > g_unk0063c0fc.distance) {
                        g_unk0063c0fc.distance = 0.1f;
                    }
                }
            }
            position = g_unk0063c0fc.target;
            target = g_unk0063c0fc.target;
            target.y += g_unk0063c0fc.unknown_18;
            NuVecRotateX(&direction, &v001, g_unk0063c0fc.pitch);
            NuVecRotateY(&direction, &direction, g_unk0063c0fc.yaw);
            position.x += g_unk0063c0fc.distance * direction.x;
            position.y += g_unk0063c0fc.distance * direction.y;
            position.z += g_unk0063c0fc.distance * direction.z;
            break;
        }
        case GAMECAM_MODE_MISSION:
            position = ((NUVEC *)WORLD->mission_cam_spline->pts)[0];
            target = ((NUVEC *)WORLD->mission_cam_spline->pts)[1];
            position.x += CAMERA_SWAY(9.321f) * 0.05f;
            position.y += CAMERA_SWAY(5.792f) * 0.025f;
            position.z += CAMERA_SWAY(7.183f) * 0.025f;
            break;
        case GAMECAM_MODE_CUSTOMISE:
            position = ((NUVEC *)WORLD->customise_cam_spline->pts)[0];
            target = ((NUVEC *)WORLD->customise_cam_spline->pts)[1];
            Customiser_GetActiveWeirdoIndex(&i, &count);
            if (count == 1) {
                if (MapPacket.customise_other_player[i]) {
                    i = !i;
                }
                target.x = g_unk037130c0[i].x;
                target.z = g_unk037130c0[i].z;
                NuVecSub(&delta, &target, &position);
                NuVecScale(&delta, &delta, 0.25f);
                NuVecAdd(&position, &position, &delta);
                target.y -= 0.075f;
            }
            position.x += CAMERA_SWAY(9.321f) * 0.05f;
            position.y += CAMERA_SWAY(5.792f) * 0.025f;
            position.z += CAMERA_SWAY(7.183f) * 0.025f;
            break;
        case GAMECAM_MODE_SHOP:
            position = *shopcampos;
            GetShopCamLookPos(&target);
            position.x += CAMERA_SWAY(9.321f) * 0.1f;
            position.y += CAMERA_SWAY(5.792f) * 0.05f;
            position.z += CAMERA_SWAY(7.183f) * 0.05f;
            break;
        case GAMECAM_MODE_MINIKIT_VIEWER:
            position = ((NUVEC *)AData[g_unk037063f0].viewer_spline->pts)[0];
            target = ((NUVEC *)AData[g_unk037063f0].viewer_spline->pts)[1];
            position_seek = 10.0f;
            angle_seek = 10.0f;
            break;
        case GAMECAM_MODE_NEW_GAME:
            amount = newgamecamtime / newgamecam_duration;
            PointAlongSpline(WORLD->newgame_cam_spline, amount, &position, NULL, NULL, 0);
            PointAlongSpline(WORLD->newgame_look_spline, amount, &target, NULL, NULL, 0);
            break;
    }
    if (WORLD->level_idx == LEVEL_SARLACCPITA || WORLD->level_idx == LEVEL_SARLACCPITC) {
        position.x += CAMERA_SWAY(9.321f) * 0.1f;
        position.y += CAMERA_SWAY(5.792f) * 0.05f;
        position.z += CAMERA_SWAY(7.183f) * 0.05f;
    }
    if (camera->mode == previous_mode) {
        if (previous_sock_position.sock_index != -1 && camera->sock_position.sock_index != -1 &&
            (camera->sock_position.candidate_count != previous_sock_position.candidate_count ||
             camera->sock_position.sock_index != previous_sock_position.sock_index)) {
            GameCam_Blend(GameCam, blend_duration, 0.0f, 1);
        } else if (camera->sock_position.sock_index != previous_sock_position.sock_index) {
            GameCam_Blend(GameCam, 1.0f, 0.0f, 1);
        }
    }
    if (camera->reset_blend) {
        camera->blend_destination_position = position;
        camera->reset_blend = 0;
        camera->blend_destination_target = target;
    }
    if (camera->blend_time < camera->blend_duration) {
        if (camera->blend_curve > 0.0f) {
            camera->blend_curve -= FRAMETIME;
        } else {
            camera->blend_time += FRAMETIME;
            if (camera->blend_time > camera->blend_duration) {
                camera->blend_time = camera->blend_duration;
            }
        }
    }
    if (camera->blend_time < camera->blend_duration) {
        blend = camera->blend_time / camera->blend_duration;
        angle_blend = blend + blend;
        if (angle_blend > 1.0f) {
            angle_blend = 1.0f;
        }
    } else {
        blend = angle_blend = 0.0f;
    }
    if (camera->blend_time < camera->blend_duration) {
        camera->blend_start_position.x =
            (camera->blend_destination_position.x - camera->blend_end_position.x) * blend + camera->blend_end_position.x;
        camera->blend_start_position.y =
            (camera->blend_destination_position.y - camera->blend_end_position.y) * blend + camera->blend_end_position.y;
        camera->blend_start_position.z =
            (camera->blend_destination_position.z - camera->blend_end_position.z) * blend + camera->blend_end_position.z;
        camera->blend_start_target.x =
            (camera->blend_destination_target.x - camera->blend_end_target.x) * blend + camera->blend_end_target.x;
        camera->blend_start_target.y =
            (camera->blend_destination_target.y - camera->blend_end_target.y) * blend + camera->blend_end_target.y;
        camera->blend_start_target.z =
            (camera->blend_destination_target.z - camera->blend_end_target.z) * blend + camera->blend_end_target.z;
    }
    camera->position_seek = position_seek;
    camera->angle_seek = angle_seek;
    if (camera->mode != previous_mode && camera->blend_time >= camera->blend_duration) {
        camera->position_seek = position_seek;
        camera->angle_seek = angle_seek;
        camera->position = position;
    } else {
        if (camera->blend_time < camera->blend_duration) {
            position.x = (position.x - camera->blend_start_position.x) * blend + camera->blend_start_position.x;
            position.y = (position.y - camera->blend_start_position.y) * blend + camera->blend_start_position.y;
            position.z = (position.z - camera->blend_start_position.z) * blend + camera->blend_start_position.z;
        }
        amount = FRAMETIME * position_seek;
        if (amount > 1.0f) {
            amount = 1.0f;
        }
        amount *= camstopblend;
        camera->position.x += (position.x - camera->position.x) * amount;
        camera->position.y += (position.y - camera->position.y) * amount;
        camera->position.z += (position.z - camera->position.z) * amount;
    }
    camera->desired_position = position;
    camera->target = target;
    dx = camera->target.x - camera->position.x;
    dy = camera->target.y - camera->position.y;
    dz = camera->target.z - camera->position.z;
    pitch = -NuAtan2D(dy, NuFsqrt(dx * dx + dz * dz)) & 0xffff;
    if (WORLD->level_idx == 0x24) {
        pitch -= g_unk036f604c[1];
    }
    if (camera->blend_time < camera->blend_duration && camera->blend_mode == 2) {
        pitch = camera->blend_start_pitch + (int)(RotDiff(camera->blend_start_pitch, pitch) * angle_blend);
    }
    camera->desired_pitch = pitch;
    yaw = NuAtan2D(dx, dz);
    if (WORLD->level_idx == 0x24) {
        yaw += g_unk036f604c[0];
    }
    if (camera->blend_time < camera->blend_duration && camera->blend_mode == 2) {
        yaw = camera->blend_start_yaw + (int)(RotDiff(camera->blend_start_yaw, yaw) * angle_blend);
    }
    camera->desired_yaw = yaw;
    if (roll_override == -1) {
        roll = roll_hint_valid ? roll_hint : 0;
    } else {
        roll = roll_override;
    }
    if (camera->blend_time < camera->blend_duration && camera->blend_mode == 2) {
        roll = camera->blend_start_roll + (int)(RotDiff(camera->blend_start_roll, roll) * angle_blend);
    }
    camera->desired_roll = roll;
    if (camera->mode != previous_mode && camera->blend_time >= camera->blend_duration) {
        camera->pitch = pitch;
        camera->heading = yaw;
        camera->roll = roll;
    } else {
        if (NuAngSub(camera->pitch, pitch) < 0) {
            camstopblend += FRAMETIME;
            if (camstopblend > 1.0f) {
                camstopblend = 1.0f;
            }
        }
        camera->pitch = SeekRot(camera->pitch, pitch, NuFsqrt(camstopblend) * camera->angle_seek);
        camera->heading = SeekRot(camera->heading, yaw, camstopblend * camera->angle_seek);
        if (roll_override != -1) {
            camera->roll = roll_override;
        } else {
            camera->roll =
                SeekRot(camera->roll, roll, (roll_seek_override > 0.0f ? roll_seek_override : camera->angle_seek) * camstopblend);
        }
    }
    pitch = camera->pitch;
    yaw = camera->heading;
    roll = camera->roll;
    camstopblend += FRAMETIME * 0.1f;
    if (camstopblend > 1.0f) {
        camstopblend = 1.0f;
    }
    count = 0;
    FUN_0040aaf0(camera);
    NuMtxSetRotationZ(&camera->mtx, roll);
    NuMtxRotateX(&camera->mtx, (u16)camera->adjusted_pitch_offset + pitch);
    NuMtxRotateY(&camera->mtx, (u16)camera->adjusted_yaw_offset + yaw);
    NuMtxTranslate(&camera->mtx, &camera->position);
    camera->render_mtx = camera->mtx;
    NuMtxSetRotationZ(&camera->target_mtx, roll);
    NuMtxRotateX(&camera->target_mtx, pitch);
    NuMtxRotateY(&camera->target_mtx, yaw);
    NuMtxTranslate(&camera->target_mtx, &camera->position);
    if (camera->judder_time > 0.0f) {
        camera->judder_time -= FRAMETIME;
        if (camera->judder_time > 0.0f) {
            float swing;
            float scale;
            int phase;

            i = (1 - (int)(camera->judder_duration * -(1.0f / 0.333f))) * 360;
            phase = (int)(((camera->judder_duration - camera->judder_time) / camera->judder_duration) * ((i * 0x10000) / 360));
            swing = 546.0f * camera->judder_duration;
            swing = NU_SIN_LUT(phase) * swing;
            amount = (camera->judder_time / camera->judder_duration) * swing;
            if (camera->judder_reverse) {
                amount = -amount;
            }
            if (camera->judder_axis == 0) {
                NuMtxPreRotateX(&camera->render_mtx, (u16)amount);
            } else if (camera->judder_axis == 1) {
                NuMtxPreRotateY(&camera->render_mtx, (u16)amount);
            } else {
                NuMtxPreRotateZ(&camera->render_mtx, (u16)amount);
            }
        }
    }
    if (WORLD->level_idx == LEVEL_SPEEDERCHASEA && !disable_narrow_socks && camera->sock_position.sock_index == 1) {
        camera_shake = 0.5f;
    } else if (WORLD->level_idx == LEVEL_CLOUDCITYTRAPB && WORLD->chain_phase[4] >= 2 &&
               (camera->sock_position.sock_index == 0 || camera->sock_position.sock_index == 1)) {
        camera_shake = 0.5f;
    } else if (WORLD->level_idx == LEVEL_DEATHSTARBATTLED && camera->sock_position.sock_index == g_unk0063c138[0].sock &&
               camera->sock_position.distance < g_unk0063c138[0].start) {
        camera_shake = 0.6f;
    } else if (WORLD->level_idx == LEVEL_DEATHSTAR2BATTLED && LevFlag[0] > 0) {
        camera_shake = 1.5f;
    }
    UpdateGameCameraShake(camera, camera_shake);
    camera->shaken_right = *(NUVEC *)&camera->render_mtx._00;
    camera->shaken_up = *(NUVEC *)&camera->render_mtx._10;
    camera->dir = *(NUVEC *)&camera->render_mtx._20;
    pNuCam->mtx = camera->render_mtx;
    NuCameraSet(pNuCam);
    FUN_0040ba70(camera);
    FUN_0040bd00();
}
