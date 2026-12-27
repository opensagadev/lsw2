// from saga-pc src/legoapi/snake.cpp
extern "C" {
#include <string.h>
#include "legoapi/gameobject.h"
#include "legoapi/parts.h"
#include "legoapi/snake.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"
}

static float SnakeSegmentSpacing = 0.15f;
static float SnakeHeadHeight = 0.15f;
static float SnakeYawSeekRate = 5.0f;
static float SnakeSegmentHeight = 0.02f;
static float SnakeDebrisUpwardSpeed = 1.0f;
static float SnakeBodyDefaultScale = 1.0f;

static NUHSPECIAL snake_hspecials[3];
SNAKE_BODY snakebodies[MAX_SNAKE_BODIES];

static __inline void SetRotationXY(NUMTX *matrix, NUANG x, NUANG y) {
    NUANGVEC angles;
    angles.x = x;
    angles.y = y;
    NuMtxSetRotationXYVU0(matrix, &angles);
}

extern "C" {

    void InitSnakes(WORLDINFO *world) {
        memset(snakebodies, 0, sizeof(snakebodies));
        NuSpecialFind(world->current_gscn, &snake_hspecials[0], "Snake_bit_1", 1);
        NuSpecialFind(world->current_gscn, &snake_hspecials[1], "Snake_bit_2", 1);
        NuSpecialFind(world->current_gscn, &snake_hspecials[2], "Snake_bit_3", 1);
    }

    SNAKE_BODY *CreateSnakeBody(GAMEOBJECT *object, int segment_count) {
        SNAKE_BODY *body;
        int slot;
        int index;

        if (object->id != 0x80) {
            return NULL;
        }
        for (slot = 0; slot < 4; slot++) {
            body = &snakebodies[slot];
            if ((body->flags & 1) == 0) {
                object->snake_body = body;
                body->scale = SnakeBodyDefaultScale;
                body->flags |= 1;
                body->segment_count = (u16)segment_count;
                for (index = 0; index < body->segment_count; index++) {
                    body->segments[index].yaw = object->movement_angle;
                    body->segments[index].pitch = 0;
                    body->segments[index].ground_height = 1000000000.0f;
                }
                return body;
            }
        }
        return NULL;
    }

    void DestroySnakeBody(GAMEOBJECT *object) {
        if (object != NULL && object->snake_body != NULL) {
            memset(object->snake_body, 0, sizeof(*object->snake_body));
            object->snake_body = NULL;
        }
    }

    void UpdateSnakeBody(GAMEOBJECT *object) {
        NUVEC position;
        NUVEC offset;
        int index;
        float ground;
        float shadow;
        float length;
        if (object == NULL || object->snake_body == NULL) {
            return;
        }
        object->collision_scale = object->snake_body->scale;
        position = object->lower_position;
        position.y += object->snake_body->scale * SnakeHeadHeight;
        for (index = 0; index < object->snake_body->segment_count; ++index) {
            object->snake_body->segments[index].position = position;
            object->snake_body->segments[index].yaw =
                SeekRot((u16)object->snake_body->segments[index].yaw,
                        index != 0 ? object->snake_body->segments[index - 1].yaw : object->movement_angle, SnakeYawSeekRate);
            object->snake_body->segments[index].pitch = 0;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = -(object->snake_body->scale * SnakeSegmentSpacing);
            NuVecRotateY(&offset, &offset, object->snake_body->segments[index].yaw);
            NuVecAdd(&position, &object->snake_body->segments[index].position, &offset);
            shadow = GameShadow(NULL, &position, 5.0f, 0x1f);
            ground = shadow == 2000000.0f ? object->snake_body->segments[index].position.y : shadow;
            if (object->snake_body->segments[index].ground_height == 1000000000.0f) {
                object->snake_body->segments[index].ground_height = ground;
            } else {
                object->snake_body->segments[index].ground_height =
                    SeekValF(object->snake_body->segments[index].ground_height, ground, 10.0f);
            }
            if (object->snake_body->segments[index].ground_height != 2000000.0f) {
                position.y = object->snake_body->segments[index].ground_height;
                length = NuVecDist(&position, &object->snake_body->segments[index].position, &offset);
                NuVecScale(&offset, &offset, (SnakeSegmentSpacing * object->snake_body->scale) / length);
                NuVecAdd(&position, &object->snake_body->segments[index].position, &offset);
                object->snake_body->segments[index].pitch = NuASin(-offset.y / (object->snake_body->scale * SnakeSegmentSpacing));
            }
        }
    }

    void DrawSnakeBody(GAMEOBJECT *object) {
        int segment_index;
        int special_index;
        NUVEC scale;
        NUMTX matrix;
        if (object == NULL || object->snake_body == NULL) {
            return;
        }
        for (segment_index = 0; segment_index < object->snake_body->segment_count; ++segment_index) {
            object->collision_scale = object->snake_body->scale;
            SetRotationXY(&matrix, object->snake_body->segments[segment_index].pitch,
                          NuAngAdd(object->snake_body->segments[segment_index].yaw, 0x8000));
            if (object->snake_body->scale != 1.0f) {
                scale.z = object->snake_body->scale;
                scale.y = scale.z;
                scale.x = scale.y;
                NuMtxPreScale(&matrix, &scale);
            }
            matrix._30 = object->snake_body->segments[segment_index].position.x + matrix._30;
            matrix._31 =
                object->snake_body->scale * SnakeSegmentHeight + object->snake_body->segments[segment_index].position.y + matrix._31;
            matrix._32 = object->snake_body->segments[segment_index].position.z + matrix._32;
            special_index = segment_index == object->snake_body->segment_count - 1 ? 2 : segment_index % 2;
            if (NuSpecialExistsFn(&snake_hspecials[special_index])) {
                NuSpecialDrawAt(&snake_hspecials[special_index], &matrix);
            }
        }
    }

    void BlowUpSnakeBody(GAMEOBJECT *object) {
        int index;
        int special_index;
        NUMTX matrix;
        NUVEC scale;
        NUVEC momentum;
        ADDPART params;
        NUHSPECIAL *special;
        if (object == NULL || object->snake_body == NULL) {
            return;
        }
        for (index = 0; index < object->snake_body->segment_count; ++index) {
            SetRotationXY(&matrix, object->snake_body->segments[index].pitch, NuAngAdd(object->snake_body->segments[index].yaw, 0x8000));
            if (object->snake_body->scale != 1.0f) {
                scale.x = scale.y = scale.z = object->snake_body->scale;
                NuMtxPreScale(&matrix, &scale);
            }
            matrix._30 = matrix._30 + object->snake_body->segments[index].position.x;
            matrix._31 = (object->snake_body->scale * SnakeSegmentHeight) + object->snake_body->segments[index].position.y + matrix._31;
            matrix._32 = object->snake_body->segments[index].position.z + matrix._32;
            special_index = index == object->snake_body->segment_count - 1 ? 2 : index % 2;
            special = &snake_hspecials[special_index];
            if (NuSpecialExistsFn(special)) {
                SetKillPartMom(&momentum);
                momentum.y += SnakeDebrisUpwardSpeed;
                params = Default_ADDPART;
                params.mtx = &matrix;
                params.mom = &momentum;
                params.radius = 0.1f;
                params.collide_radius = 0.1f;
                params.gravity = -5.0f;
                params.hspecial = special;
                params.rtl = &object->lighting_packet;
                params.flags = PART_FLAG_KEEP_OFF_SCREEN | PART_FLAG_ROTATE_RANDOMLY;
                params.frametime = FRAMETIME;
                params.StopFn = PartStop_Flickerer;
                params.DrawFn = PartDraw_Flickerer;
                params.ImpactFn = PartImpact_Brick;
                AddPart(&params);
            }
        }
        if (object->snake_body != NULL) {
            memset(object->snake_body, 0, sizeof(*object->snake_body));
            object->snake_body = NULL;
        }
    }

    void SnakeBeenHit(GAMEOBJECT *object) {
        int i;
        int index;
        int special_index;
        NUMTX matrix;
        NUVEC scale;
        NUVEC momentum;
        ADDPART params;
        NUHSPECIAL *special;
        if (object == NULL || object->snake_body == NULL || object->snake_body->segment_count <= 2) {
            return;
        }
        for (i = 0; i < 2; ++i) {
            index = object->snake_body->segment_count - i - 1;
            SetRotationXY(&matrix, object->snake_body->segments[index].pitch, NuAngAdd(object->snake_body->segments[index].yaw, 0x8000));
            if (object->snake_body->scale != 1.0f) {
                scale.x = scale.y = scale.z = object->snake_body->scale;
                NuMtxPreScale(&matrix, &scale);
            }
            matrix._30 += object->snake_body->segments[index].position.x;
            matrix._31 += object->snake_body->segments[index].position.y + object->snake_body->scale * SnakeSegmentHeight;
            matrix._32 += object->snake_body->segments[index].position.z;
            special_index = index == object->snake_body->segment_count - 1 ? 2 : index % 2;
            special = &snake_hspecials[special_index];
            if (NuSpecialExistsFn(special)) {
                SetKillPartMom(&momentum);
                momentum.y += SnakeDebrisUpwardSpeed;
                params = Default_ADDPART;
                params.mtx = &matrix;
                params.mom = &momentum;
                params.radius = 0.1f;
                params.collide_radius = 0.1f;
                params.gravity = -5.0f;
                params.hspecial = special;
                params.rtl = &object->lighting_packet;
                params.flags = PART_FLAG_KEEP_OFF_SCREEN | PART_FLAG_ROTATE_RANDOMLY;
                params.frametime = FRAMETIME;
                params.StopFn = PartStop_Flickerer;
                params.DrawFn = PartDraw_Flickerer;
                params.ImpactFn = PartImpact_Brick;
                AddPart(&params);
            }
        }
        object->snake_body->segment_count -= 2;
    }
}
