// from saga-pc src/legoapi/pushblocks.cpp
#include <stdlib.h>
#include <string.h>
#include "legoapi/gameanim.h"
extern "C" {
#include "gameapi/gamelib/NewTerrain.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/world.h"
#include "legoapi/gameobject.h"
#include "legoapi/gamepads.h"
#include "legoapi/pushblocks.h"
#include "legoapi/surfaces.h"
#include "legoapi/utilities.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/numath.h"
#include "nu2api/numath/nutrig.h"
}

extern "C" {
    extern float FRAMETIME;
    extern int Done_AnyPush;
    void NuSpecialUpdate(NUHSPECIAL *special);
    void AddShoveObject(NUHSPECIAL *special, u16 platform);
}

int g_unk0064e544 = 1;

static __inline float PushblocksFabs(float value) {
    float result;
    *(int *)&result = *(int *)&value & 0x7fffffff;
    return result;
}

static float PushBlockOverlapShrink = 0.0f;
static float PushBlockGapEpsilon = 0.01f;
static float PushCornerInset = -0.006f;
static float PushGroundOffset = -0.001f;
static float PushVelocitySeekRate = 1.0f;
static float SnapTime = 0.5f;
static float PushFallingSpeed = 10.0f;

void LoadPushBlocks(WORLDINFO *world) {
    GIZFORCE *force;
    PUSH_BLOCK *block;
    NUHSPECIAL special;
    char name[256];
    char *force_name;
    int count;
    int i;
    world->push_position_count = 0;
    world->push_block_count = 0;
    memset(world->push_blocks, 0, MAX_PUSH_BLOCKS * sizeof(PUSH_BLOCK));
    force = world->forces;
    block = world->push_blocks;
    count = 0;
    for (i = 0; i < world->force_count; ++i, ++force) {
        if (force->config->type == 0x4000) {
            block->force = force;
            force_name = force->name;
            memset(name, 0, sizeof(name));
            if (GetObjShadowName(name, force_name, "_shadow2") && NuSpecialFind(world->current_gscn, &special, name, 1)) {
                block->end_shadow_special = special;
            }
            block->state_flags &= 0xffe000f2;
            block->force->user = NULL;
            NuSpecialGetBounds(&block->force->special, &block->bounds_min, &block->bounds_max);
            ++block;
            ++count;
        }
        if (count >= MAX_PUSH_BLOCKS) {
            break;
        }
    }
    world->push_block_count = count;
}

extern "C" int InitPushBlocks(WORLDINFO *world) {
    if (world != NULL && world->force_count != 0 && world->forces != NULL) {
        world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
        world->push_blocks = (PUSH_BLOCK *)world->giz_buffer.voidptr;
        world->giz_buffer.intaddr += MAX_PUSH_BLOCKS * sizeof(PUSH_BLOCK);
        world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
        world->push_positions = (NUVEC *)world->giz_buffer.voidptr;
        world->giz_buffer.intaddr += MAX_PUSH_POSITIONS * sizeof(NUVEC);
        world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
        LoadPushBlocks(world);
        return 1;
    }
    return 0;
}

extern "C" PUSH_BLOCK *NearestFacingPushBlock(WORLDINFO *world, GAMEOBJECT *object, float range) {
    static u16 PushBlockFacingTolerance = 910;
    u16 facing;
    int mode;
    int i;
    float nearest_dist;
    float gap;
    PUSH_BLOCK *nearest;
    if (world == NULL || world->push_blocks == NULL || world->push_block_count == 0 || object->player.character_context != 0x28) {
        return NULL;
    }
    facing = object->movement_facing_angle;
    if (facing == 0 || (facing > 0x10000 - PushBlockFacingTolerance && facing < 0x10000) ||
        (facing > 0 && facing < PushBlockFacingTolerance)) {
        mode = 2;
    } else if (facing == 0x4000 || (facing > 0x4000 - PushBlockFacingTolerance && facing < 0x4000 + PushBlockFacingTolerance)) {
        mode = 0;
    } else if (facing == 0x8000 || (facing > 0x8000 - PushBlockFacingTolerance && facing < 0x8000 + PushBlockFacingTolerance)) {
        mode = 3;
    } else if (facing == 0xc000 || (facing > 0xc000 - PushBlockFacingTolerance && facing < 0xc000 + PushBlockFacingTolerance)) {
        mode = 1;
    } else {
        return NULL;
    }
    nearest_dist = 1000000000.0f;
    gap = 0.0f;
    nearest = NULL;
    for (i = 0; i < world->push_block_count; ++i) {
        PUSH_BLOCK *block = &world->push_blocks[i];
        NUVEC bmin;
        NUVEC bmax;
        NUVEC pos;
        NUVEC delta;
        float top;
        float bottom;
        float dx;
        float dz;
        u16 yaw;
        u16 pitch;
        u16 pitch_abs;
        u16 yaw_abs;
        if (NuSpecialExistsFn(&block->force->special) && !NuSpecialGetOnScreenFn(&block->force->special)) {
            continue;
        }
        if (block->force->config->unknown_13 || (block->state_flags & 0x100)) {
            continue;
        }
        if ((block->force->flags & 0x100) && block->force->config->one_time) {
            continue;
        }
        bmin = block->bounds_min;
        bmax = block->bounds_max;
        top = block->position->y + PushblocksFabs(bmax.y);
        bottom = block->position->y - PushblocksFabs(bmin.y);
        if (top < object->collision_position.y || bottom > object->collision_position.y) {
            continue;
        }
        pos = *block->position;
        dx = pos.x - object->collision_position.x;
        delta.x = dx;
        delta.y = pos.y - object->collision_position.y;
        dz = pos.z - object->collision_position.z;
        delta.z = dz;
        switch (mode) {
            case 0:
                gap = dx - PushblocksFabs(bmin.x);
                if (object->collision_position.z <= bmin.z + pos.z - PushBlockGapEpsilon ||
                    object->collision_position.z >= bmax.z + pos.z - PushBlockGapEpsilon) {
                    continue;
                }
                if (!(block->state_flags & 0x400000)) {
                    break;
                }
                continue;
            case 1:
                gap = PushblocksFabs(dx) - bmax.x;
                if (object->collision_position.z >= bmax.z + pos.z - PushBlockGapEpsilon ||
                    object->collision_position.z <= bmin.z + pos.z - PushBlockGapEpsilon) {
                    continue;
                }
                if (!(block->state_flags & 0x400000)) {
                    break;
                }
                continue;
            case 2:
                gap = dz - PushblocksFabs(bmin.z);
                if (object->collision_position.x >= bmax.x + pos.x - PushBlockGapEpsilon ||
                    object->collision_position.x <= bmin.x + pos.x - PushBlockGapEpsilon) {
                    continue;
                }
                if (!(block->state_flags & 0x200000)) {
                    break;
                }
                continue;
            case 3:
                gap = PushblocksFabs(dz) - bmax.z;
                if (object->collision_position.x <= bmin.x + pos.x - PushBlockGapEpsilon ||
                    object->collision_position.x >= bmax.x + pos.x - PushBlockGapEpsilon) {
                    continue;
                }
                if (!(block->state_flags & 0x200000)) {
                    break;
                }
                continue;
        }
        if (gap > (object->bounds_radius + PushBlockGapEpsilon) * 2.0f) {
            continue;
        }
        yaw = NuAtan2D(dx, dz);
        NuVecRotateY(&delta, &delta, 0x4000 - yaw);
        pitch = NuAtan2D(delta.x, delta.y);
        pitch_abs = abs(0x4000 - pitch);
        yaw_abs = abs((i16)(yaw - object->movement_facing_angle));
        if (yaw_abs > 0x2000 || pitch_abs > 0x4000) {
            continue;
        }
        gap = dx * dx + dz * dz;
        if (gap < range && gap < nearest_dist) {
            nearest_dist = gap;
            nearest = block;
        }
    }
    return nearest;
}

extern "C" void PushBlock(GAMEOBJECT *object) {
    if (object->player.character_context == 0x28) {
        PUSH_BLOCK *block = NearestFacingPushBlock(WORLD, object, 2.0f);
        if (block != NULL) {
            block->state_flags |= 1;
            block->force->user = object;
        } else {
            object->player.character_context = -1;
        }
    }
}

PUSH_BLOCK *BlockInBlock(WORLDINFO *world, PUSH_BLOCK *block, int excluded, PUSH_BLOCK **support) {
    NUVEC *position = block->position;
    int i;
    if (support != NULL) {
        *support = NULL;
    }
    for (i = 0; i < world->push_block_count; ++i) {
        PUSH_BLOCK *other;
        NUVEC *other_position;
        NUVEC offset;
        NUVEC minimum;
        NUVEC maximum;
        int overlap_x;
        int overlap_y;
        int overlap_z;
        if (i == excluded) {
            continue;
        }
        other = &world->push_blocks[i];
        if ((other->force->flags & 0x100) && other->force->config->one_time) {
            continue;
        }
        if (!NuSpecialGetVisibilityFn(&other->force->special)) {
            continue;
        }
        other_position = other->position;
        offset = *position;
        offset.x -= other_position->x;
        offset.y -= other_position->y;
        offset.z -= other_position->z;
        minimum = other->bounds_min;
        minimum.x -= block->bounds_max.x;
        minimum.y -= block->bounds_max.y;
        minimum.z -= block->bounds_max.z;
        maximum = other->bounds_max;
        maximum.x -= block->bounds_min.x;
        maximum.y -= block->bounds_min.y;
        maximum.z -= block->bounds_min.z;
        if (PushBlockOverlapShrink > 0.0f) {
            minimum.x += PushBlockOverlapShrink;
            minimum.y += PushBlockOverlapShrink;
            minimum.z += PushBlockOverlapShrink;
            maximum.x -= PushBlockOverlapShrink;
            maximum.y -= PushBlockOverlapShrink;
            maximum.z -= PushBlockOverlapShrink;
        }
        overlap_x = offset.x > minimum.x + PushBlockGapEpsilon && offset.x < maximum.x - PushBlockGapEpsilon;
        overlap_y = offset.y > minimum.y && offset.y < maximum.y;
        overlap_z = offset.z > minimum.z + PushBlockGapEpsilon && offset.z < maximum.z - PushBlockGapEpsilon;
        if (support != NULL && overlap_x && overlap_z) {
            float gap = offset.y - maximum.y;
            if (gap > 0.0f) {
                if (*support != NULL) {
                    PUSH_BLOCK *previous = *support;
                    offset = *position;
                    offset.y -= previous->position->y;
                    maximum = previous->bounds_max;
                    maximum.y -= block->bounds_min.y;
                    if (PushBlockOverlapShrink > 0.0f) {
                        maximum.y -= PushBlockOverlapShrink;
                    }
                    if (gap < offset.y - maximum.y) {
                        other->supporting_block = previous;
                        *support = other;
                    }
                } else {
                    *support = other;
                }
            }
        }
        if (overlap_x && overlap_y && overlap_z) {
            return other;
        }
    }
    return NULL;
}

void MoveBlocksOverBlock(WORLDINFO *world, PUSH_BLOCK *block, int excluded, NUVEC *delta) {
    NUVEC *position;
    NUVEC box_min;
    NUVEC box_max;
    int i;
    if (block->state_flags & 0x400) {
        return;
    }
    position = block->position;
    box_min = block->bounds_min;
    box_max = block->bounds_max;
    box_min.x += position->x;
    box_min.y += position->y;
    box_min.z += position->z;
    box_max.x += position->x;
    box_max.y += position->y;
    box_max.z += position->z;
    for (i = 0; i < world->push_block_count; ++i) {
        PUSH_BLOCK *other;
        NUVEC *other_position;
        NUVEC other_min;
        NUVEC other_max;
        NUVEC test_min;
        NUVEC test_max;
        if (i == excluded) {
            continue;
        }
        other = &world->push_blocks[i];
        if (other->force->config->unknown_13 || !(other->state_flags & 0x800000)) {
            continue;
        }
        other_position = other->position;
        if (other_position->y <= position->y) {
            continue;
        }
        other_min = other->bounds_min;
        other_max = other->bounds_max;
        test_min = box_min;
        test_max = box_max;
        test_min.x -= other_max.x;
        test_min.y -= other_max.y;
        test_min.z -= other_max.z;
        test_max.x -= other_min.x;
        test_max.y -= other_min.y;
        test_max.z -= other_min.z;
        if (PushBlockGapEpsilon > 0.0f) {
            test_min.x += PushBlockGapEpsilon;
            test_min.z += PushBlockGapEpsilon;
            test_max.x -= PushBlockGapEpsilon;
            test_max.z -= PushBlockGapEpsilon;
        }
        if (other_position->x >= test_min.x && other_position->x <= test_max.x && other_position->z >= test_min.z &&
            other_position->z <= test_max.z) {
            other->snap_origin = *other_position;
            other_position->x += delta->x;
            other_position->y -= delta->y;
            other->ground_offset -= delta->y;
            other_position->z += delta->z;
            other->state_flags |= 4;
            if (BlockInBlock(world, other, i, &other->supporting_block)) {
                other->state_flags |= 0x400;
            }
            NuSpecialUpdate(&other->force->special);
        }
    }
}

void MoveBlocks(WORLDINFO *world, PUSH_BLOCK *block, int index, NUVEC *velocity) {
    float amount;
    NUVEC delta;
    PUSH_BLOCK *hit;
    delta.x = velocity->x;
    delta.y = 0.0f;
    delta.z = velocity->z;
    block->position->x += delta.x;
    block->position->z += delta.z;
    NuSpecialUpdate(&block->force->special);
    if (NuSpecialExistsFn(&block->force->shadow_special)) {
        NUVEC *translation = (NUVEC *)&NuSpecialGetInstanceMtx(&block->force->shadow_special)->_30;
        NUVEC position = *block->position;
        translation->x = position.x;
        translation->z = position.z;
        NuSpecialUpdate(&block->force->shadow_special);
    }
    if (NuSpecialExistsFn(&block->end_shadow_special)) {
        NUVEC *translation = (NUVEC *)&NuSpecialGetInstanceMtx(&block->end_shadow_special)->_30;
        NUVEC position = *block->position;
        translation->x = position.x;
        translation->z = position.z;
        NuSpecialUpdate(&block->end_shadow_special);
    }
    if (BlockInBlock(world, block, index, &block->supporting_block)) {
        block->state_flags |= 0x400;
    } else {
        MoveBlocksOverBlock(world, block, index, &delta);
        if (block->force->user != NULL && (PushblocksFabs(delta.x) > 0.01f || PushblocksFabs(delta.z) > 0.01f)) {
            amount = qrand();
            amount *= 1.0f / 65535.0f;
            NewRumble(block->force->user->player.pad->bound_pad, 0.4f * amount);
        }
    }
    if (block->state_flags & 8) {
        delta.x = 0.0f;
        delta.y = velocity->y;
        delta.z = 0.0f;
        block->position->y -= delta.y;
        block->ground_offset -= delta.y;
        hit = BlockInBlock(world, block, index, &block->supporting_block);
        if (hit != NULL) {
            block->settled_height = hit->position->y + hit->bounds_max.y;
            block->state_flags |= 0x800;
        } else {
            MoveBlocksOverBlock(world, block, index, &delta);
        }
        NuSpecialUpdate(&block->force->special);
    }
}

int TerrainBlockOnBlock(WORLDINFO *world, PUSH_BLOCK *block, NUVEC *points, float *heights) {
    int i;
    int j;
    if (points == NULL || heights == NULL) {
        return 0;
    }
    heights[0] = -10000.0f;
    heights[1] = -10000.0f;
    heights[2] = -10000.0f;
    heights[3] = -10000.0f;
    for (i = 0; i < world->push_block_count; ++i) {
        PUSH_BLOCK *other = &world->push_blocks[i];
        NUVEC min;
        NUVEC max;
        if (other == block) {
            continue;
        }
        min = *other->position;
        max = *other->position;
        min.x -= PushblocksFabs(other->bounds_min.x);
        min.z -= PushblocksFabs(other->bounds_min.z);
        max.x += PushblocksFabs(other->bounds_max.x);
        max.y += PushblocksFabs(other->bounds_max.y);
        max.z += PushblocksFabs(other->bounds_max.z);
        for (j = 0; j < 4; ++j) {
            if (points[j].x > min.x && points[j].x < max.x && points[j].z > min.z && points[j].z < max.z) {
                heights[j] = max.y;
            }
        }
    }
    return 1;
}

int OtherBlockInRange(WORLDINFO *world, PUSH_BLOCK *block, NUVEC *position, int excluded) {
    int i;
    for (i = 0; i < world->push_block_count; ++i) {
        PUSH_BLOCK *other;
        NUVEC centre;
        float radius;
        float range;
        float x;
        float z;
        if (i == excluded) {
            continue;
        }
        other = &world->push_blocks[i];
        if (other->force->config->unknown_13) {
            continue;
        }
        if (!NuSpecialGetVisibilityFn(&other->force->special)) {
            continue;
        }
        NuSpecialGetRadius(&other->force->special, &centre, &radius);
        range = radius + block->force->config->radius;
        centre = *other->position;
        x = centre.x - position->x;
        z = centre.z - position->z;
        if (x * x + z * z < range * range) {
            return 1;
        }
    }
    return 0;
}

void PushSeekComplete(PUSH_BLOCK *block, int index) {
    SetAnimFrame(&block->force->special, 1000000000.0f);
    block->force->flags |= 0x100;
    block->snap_obstacles[index]->flags |= 0x4000;
    block->snapping = 0;
    block->snapped = 1;
    NuSpecialSetVisibility(&block->force->special, 0);
    if (NuSpecialExistsFn(&block->force->shadow_special)) {
        NuSpecialSetVisibility(&block->force->shadow_special, 0);
    }
    if (NuSpecialExistsFn(&block->end_shadow_special)) {
        NuSpecialSetVisibility(&block->end_shadow_special, 0);
    }
    AddForcePickups(block->force, -1, block->position);
    if (block->force->user != NULL) {
        NewBuzz(block->force->user->player.pad->bound_pad, 0.1f);
    }
}

extern "C" void UpdatePushBlocks(WORLDINFO *world) {
    int i;
    int j;
    if (world == NULL || world->push_block_count == 0 || world->push_blocks == NULL) {
        return;
    }
    switch (Level) {
        case 125:
            SnapTime = 0.75f;
            break;
        case 11:
            SnapTime = 0.05f;
            break;
        case 134:
        case 135:
        case 136:
            SnapTime = 0.3f;
            break;
        case 146:
            SnapTime = 0.1f;
            break;
        default:
            SnapTime = 0.25f;
            break;
    }
    for (i = 0; i < world->push_block_count; ++i) {
        PUSH_BLOCK *block = &world->push_blocks[i];
        NUVEC *position;
        block->visible = NuSpecialGetVisibilityFn(&block->force->special);
        if (!block->visible) {
            continue;
        }
        if (block->pushed && block->flag_007) {
            block->state_flags &= ~0xc0;
        }
        if (block->flag_007) {
            block->flag_006 = 1;
        }
        if (block->snapped) {
            continue;
        }
        if ((block->force->flags & 0x100) && block->force->config->one_time) {
            continue;
        }
        if (block->snap_positions != NULL) {
            if (block->snapping) {
                if (block->snap_timer <= SnapTime) {
                    NUVEC *position = block->position;
                    float phase = block->snap_timer / SnapTime * 16384.0f + 49152.0f;
                    int angle = (int)(phase + 16384.0f);
                    position->x =
                        (block->snap_positions[block->snap_index].x - block->snap_origin.x) * NU_SIN_LUT(angle) + block->snap_origin.x;
                    position->y =
                        (block->snap_positions[block->snap_index].y - block->snap_origin.y) * NU_SIN_LUT(angle) + block->snap_origin.y;
                    position->z =
                        (block->snap_positions[block->snap_index].z - block->snap_origin.z) * NU_SIN_LUT(angle) + block->snap_origin.z;
                    NuSpecialUpdate(&block->force->special);
                    block->snap_timer += FRAMETIME;
                    continue;
                }
                j = block->snap_index;
                if (j >= 0 && block->snap_obstacles[j] != NULL) {
                    if (world->chain_phase[block->snap_obstacles[j]->chain] == block->snap_obstacles[j]->chain_phase) {
                        if (Level == 0x17 && !NuStrCmp(block->force->name, "push")) {
                            continue;
                        }
                        PushSeekComplete(block, j);
                    }
                } else {
                    block->force->flags |= 0x100;
                    block->snapping = 0;
                    block->snapped = 1;
                    AddForcePickups(block->force, -1, NULL);
                    if (block->force->user != NULL) {
                        NewBuzz(block->force->user->player.pad->bound_pad, 0.1f);
                    }
                }
            } else {
                NUVEC *target = &block->snap_positions[1];
                for (j = 1; j < block->position_count; ++j) {
                    NUVEC previous = *target;
                    NUVEC *position;
                    float x;
                    float y;
                    float z;
                    float radius;
                    float y_squared;
                    target = &block->snap_positions[j];
                    if (j > 1 && block->snap_positions[j].x == previous.x && block->snap_positions[j].y == previous.y &&
                        block->snap_positions[j].z == previous.z) {
                        continue;
                    }
                    if (block->snap_obstacles[j] != NULL &&
                        world->chain_phase[block->snap_obstacles[j]->chain] != block->snap_obstacles[j]->chain_phase) {
                        continue;
                    }
                    position = block->position;
                    x = target->x - position->x;
                    y = target->y - position->y;
                    z = target->z - position->z;
                    radius = block->force->config->radius;
                    y_squared = y * y;
                    if (x * x + y_squared + z * z < radius * radius && !OtherBlockInRange(world, block, target, i)) {
                        block->snapping = 1;
                        block->snap_origin.x = position->x;
                        block->snap_origin.z = position->z;
                        block->snap_index = j;
                        if (!block->falling && block->snap_timer != 1000000000.0f) {
                            block->snap_timer = FRAMETIME;
                        } else {
                            j = block->snap_index;
                            if (j >= 0 && block->snap_obstacles[j] != NULL) {
                                PushSeekComplete(block, j);
                            }
                        }
                        break;
                    }
                }
            }
        }
        position = block->position;
        if (!block->flag_006 &&
            ((block->was_pushed && !block->pushed) || block->snap_origin.x != position->x || block->snap_origin.z != position->z)) {
            block->velocity.x = block->velocity.z = block->target_velocity.x = block->target_velocity.z = 0.0f;
        }
        if (!block->pushed && !block->falling && !block->flag_006) {
            continue;
        }
        if (block->pushed || block->flag_006) {
            if (block->force->user != NULL) {
                if (*(int *)block->terrain_info == 0x11111111) {
                    block->flag_006 = 1;
                }
                if (!block->flag_006) {
                    block->target_velocity.x = block->target_velocity.z = 0.0f;
                }
                if (PushblocksFabs(block->force->user->target_velocity.x) > PushblocksFabs(block->force->user->target_velocity.z)) {
                    block->target_velocity.x = block->force->user->target_velocity.x * FRAMETIME;
                    block->target_velocity.z = block->velocity.z = 0.0f;
                } else {
                    block->target_velocity.x = block->velocity.x = 0.0f;
                    block->target_velocity.z = block->force->user->target_velocity.z * FRAMETIME;
                }
            } else if (block->terrain_info[0] == block->terrain_info[1] && block->terrain_info[0] == block->terrain_info[2] &&
                       block->terrain_info[0] == block->terrain_info[3]) {
                float scale = TerSurface[block->terrain_info[0]].movement_scale;
                block->target_velocity.x *= scale;
                block->target_velocity.z *= scale;
            } else {
                block->velocity.x = block->target_velocity.x = 0.0f;
                block->velocity.z = block->target_velocity.z = 0.0f;
            }
            block->velocity.x = SeekValF(block->velocity.x, block->target_velocity.x, PushVelocitySeekRate);
            block->velocity.z = SeekValF(block->velocity.z, block->target_velocity.z, PushVelocitySeekRate);
            if (block->velocity.x == 0.0f) {
                if (PushblocksFabs(block->velocity.z) <= 0.0001f) {
                    block->target_velocity.z = block->velocity.z = 0.0f;
                    block->state_flags &= ~0xc0;
                }
            } else if (PushblocksFabs(block->velocity.x) <= 0.0001f) {
                block->target_velocity.x = block->velocity.x = 0.0f;
                block->state_flags &= ~0xc0;
            }
        }
        if (block->falling) {
            block->target_velocity.x = 0.0f;
            block->target_velocity.y = PushFallingSpeed * FRAMETIME;
            block->target_velocity.z = 0.0f;
            block->velocity.x = 0.0f;
            block->velocity.y = SeekValF(block->velocity.y, block->target_velocity.y, PushVelocitySeekRate);
            block->velocity.z = 0.0f;
        } else {
            block->target_velocity.y = 0.0f;
        }
    }
    for (i = 0; i < world->push_block_count; ++i) {
        PUSH_BLOCK *block = &world->push_blocks[i];
        if (!block->visible || block->snapped || block->force->config->unknown_13) {
            continue;
        }
        if ((block->force->flags & 0x100) && block->force->config->one_time) {
            continue;
        }
        if (block->pushed || block->falling || block->flag_005 || block->flag_006) {
            MoveBlocks(world, block, i, &block->velocity);
        }
    }
    for (i = 0; i < world->push_block_count; ++i) {
        PUSH_BLOCK *block = &world->push_blocks[i];
        NUVEC corners[4];
        float heights[4];
        float support[4];
        float left;
        float right;
        float back;
        float front;
        float ground;
        NUVEC *position;
        PUSH_BLOCK *below;
        int safe;
        if (!block->visible) {
            continue;
        }
        if ((block->force->flags & 0x100) && block->force->config->one_time) {
            continue;
        }
        if (!NuSpecialGetVisibilityFn(&block->force->special) || (!block->pushed && !block->moved && !block->falling && !block->flag_006)) {
            continue;
        }
        left = PushblocksFabs(block->bounds_min.x) + PushCornerInset;
        right = PushblocksFabs(block->bounds_max.x) + PushCornerInset;
        back = PushblocksFabs(block->bounds_min.z) + PushCornerInset;
        front = PushblocksFabs(block->bounds_max.z) + PushCornerInset;
        position = block->position;
        corners[0] = *position;
        corners[1] = *position;
        corners[2] = *position;
        corners[3] = *position;
        corners[0].y -= PushblocksFabs(block->bounds_min.y);
        corners[0].y -= PushGroundOffset;
        corners[1].y -= PushblocksFabs(block->bounds_min.y);
        corners[1].y -= PushGroundOffset;
        corners[2].y -= PushblocksFabs(block->bounds_min.y);
        corners[2].y -= PushGroundOffset;
        corners[3].y -= PushblocksFabs(block->bounds_min.y);
        corners[3].y -= PushGroundOffset;
        corners[0].y += 0.025f;
        corners[1].y += 0.025f;
        corners[2].y += 0.025f;
        corners[3].y += 0.025f;
        corners[0].x -= left;
        corners[0].z -= back;
        corners[1].x += right;
        corners[1].z -= back;
        corners[2].x += right;
        corners[2].z += front;
        corners[3].x -= left;
        corners[3].z += front;
        PlatOnOff(block->force->platform, 0);
        if (block->supporting_block == NULL && block->previous_supporting_block == NULL) {
            heights[0] = GameShadow(NULL, &corners[0], 1.0f, -1);
            block->terrain_info[0] = ShadowInfo();
            block->extra_terrain_info[0] = EShadowInfo();
            heights[1] = GameShadow(NULL, &corners[1], 1.0f, -1);
            block->terrain_info[1] = ShadowInfo();
            block->extra_terrain_info[1] = EShadowInfo();
            heights[2] = GameShadow(NULL, &corners[2], 1.0f, -1);
            block->terrain_info[2] = ShadowInfo();
            block->extra_terrain_info[2] = EShadowInfo();
            heights[3] = GameShadow(NULL, &corners[3], 1.0f, -1);
            block->terrain_info[3] = ShadowInfo();
            block->extra_terrain_info[3] = EShadowInfo();
        } else {
            NewTerrPlatformsOff();
            heights[0] = GameShadow(NULL, &corners[0], 1.0f, -1);
            block->terrain_info[0] = ShadowInfo();
            block->extra_terrain_info[0] = EShadowInfo();
            NewTerrPlatformsOff();
            heights[1] = GameShadow(NULL, &corners[1], 1.0f, -1);
            block->terrain_info[1] = ShadowInfo();
            block->extra_terrain_info[1] = EShadowInfo();
            NewTerrPlatformsOff();
            heights[2] = GameShadow(NULL, &corners[2], 1.0f, -1);
            block->terrain_info[2] = ShadowInfo();
            block->extra_terrain_info[2] = EShadowInfo();
            NewTerrPlatformsOff();
            heights[3] = GameShadow(NULL, &corners[3], 1.0f, -1);
            block->terrain_info[3] = ShadowInfo();
            block->extra_terrain_info[3] = EShadowInfo();
        }
        PlatOnOff(block->force->platform, 1);
        BlockInBlock(world, block, i, &block->supporting_block);
        below = block->supporting_block;
        if (below != NULL || block->previous_supporting_block != NULL) {
            block->previous_supporting_block = below;
            TerrainBlockOnBlock(world, block, corners, support);
            for (j = 0; j < 4; ++j) {
                if (support[j] != -10000.0f) {
                    heights[j] = support[j];
                }
            }
        } else {
            block->previous_supporting_block = NULL;
        }
        position = block->position;
        ground = block->ground_height;
        if ((heights[0] < ground - PushBlockGapEpsilon && heights[1] < ground - PushBlockGapEpsilon &&
             heights[2] < ground - PushBlockGapEpsilon && heights[3] < ground - PushBlockGapEpsilon) ||
            (heights[0] > ground + PushBlockGapEpsilon && heights[1] > ground + PushBlockGapEpsilon &&
             heights[2] > ground + PushBlockGapEpsilon && heights[3] > ground + PushBlockGapEpsilon)) {
            block->ground_height = (heights[0] + heights[1] + heights[2] + heights[3]) * 0.25f + PushBlockGapEpsilon;
            block->ground_offset = position->y + block->bounds_min.y - block->ground_height;
            block->falling = 1;
        }
        if (below != NULL) {
            block->ground_height = position->y + below->bounds_max.y;
            block->ground_offset = position->y + block->bounds_min.y - block->ground_height;
        }
        if (block->ground_offset > PushBlockGapEpsilon) {
            block->falling = 1;
        } else if (block->falling) {
            block->settled_height = block->ground_height;
            block->falling = 0;
            block->landed = 1;
        }
        safe = 0;
        for (j = 0; j < 4; ++j) {
            if (block->extra_terrain_info[j] == 8 || block->terrain_info[j] == 14) {
                ++safe;
            }
        }
        if (safe < 4) {
            block->blocked = 1;
        }
    }
    for (i = 0; i < world->push_block_count; ++i) {
        PUSH_BLOCK *block = &world->push_blocks[i];
        NUVEC *position;
        if (!block->visible || block->snapped) {
            continue;
        }
        if ((block->force->flags & 0x100) && block->force->config->one_time) {
            continue;
        }
        if (!block->blocked && block->pushed) {
            PlaySfx("Block_Push_Lp", block->position);
        }
        if (block->blocked || block->landed) {
            position = block->position;
            if (block->blocked) {
                NUVEC *translation;
                position->x = block->snap_origin.x;
                position->z = block->snap_origin.z;
                *(int *)block->extra_terrain_info = block->previous_extra_terrain_info;
                block->velocity.z = block->velocity.x = block->target_velocity.z = block->target_velocity.x = 0.0f;
                block->state_flags &= ~0xc0;
                NuSpecialUpdate(&block->force->special);
                if (NuSpecialExistsFn(&block->force->shadow_special)) {
                    translation = (NUVEC *)&NuSpecialGetInstanceMtx(&block->force->shadow_special)->_30;
                    if (translation != NULL) {
                        translation->x = block->snap_origin.x;
                        translation->z = block->snap_origin.z;
                        NuSpecialUpdate(&block->force->shadow_special);
                    }
                }
                if (NuSpecialExistsFn(&block->end_shadow_special)) {
                    translation = (NUVEC *)&NuSpecialGetInstanceMtx(&block->end_shadow_special)->_30;
                    if (translation != NULL) {
                        translation->x = block->snap_origin.x;
                        translation->z = block->snap_origin.z;
                        NuSpecialUpdate(&block->end_shadow_special);
                    }
                }
                block->pushed = 0;
                block->blocked = 0;
            }
            if (block->landed) {
                block->falling = 0;
                block->landed = 0;
                block->ground_height = block->settled_height;
                block->velocity.y = block->target_velocity.y = 0.0f;
                position->y = block->ground_height - block->bounds_min.y;
                block->ground_offset = position->y + block->bounds_min.y - block->ground_height;
                NuSpecialUpdate(&block->force->special);
            }
        } else if (block->pushed) {
            if (!block->was_pushed && block->force->user != NULL) {
                PlaySfx("Block_Shove", &block->force->user->collision_position);
            }
            if (block->force->user != NULL && (block->force->user->flags_1fc_word & 1) && (block->force->user->flags_1fc_word & 0x80)) {
                Done_AnyPush = 1;
            }
        }
    }
    for (i = 0; i < world->push_block_count; ++i) {
        PUSH_BLOCK *block = &world->push_blocks[i];
        if (!block->visible) {
            continue;
        }
        if (block->force->user != NULL) {
            if (block->force->platform != -1 && (block->pushed || block->falling)) {
                block->force->user->portal_flags |= 0x20000000;
                AddShoveObject(&block->force->special, block->force->platform);
            } else {
                block->force->user->portal_flags &= ~0x20000000;
            }
        }
        if (!block->flag_005 && !block->snapping) {
            int safe = 0;
            for (j = 0; j < 4; ++j) {
                if (block->extra_terrain_info[j] == 8 || block->terrain_info[j] == 14) {
                    ++safe;
                }
            }
            if (safe == 4) {
                block->previous_extra_terrain_info = *(int *)block->extra_terrain_info;
                block->snap_origin = *block->position;
            }
        }
        block->was_pushed = block->pushed;
        block->was_falling = block->falling;
        block->pushed = 0;
        block->moved = 0;
        block->force->user = NULL;
    }
}

extern "C" void StoreProgressPushblocks(WORLDINFO *world) {
    int i;
    NUVEC *position;
    LEVELPROGRESS *progress;
    if (world->push_block_count == 0 || world->level_progress == NULL) {
        return;
    }
    position = world->level_progress->push_block_positions;
    memset(position, 0, sizeof(world->level_progress->push_block_positions));
    world->level_progress->push_blocks_hidden = 0;
    progress = world->level_progress;
    for (i = 0; i < world->push_block_count; ++i) {
        PUSH_BLOCK *block = &world->push_blocks[i];
        if (!NuSpecialGetVisibilityFn(&block->force->special)) {
            progress->push_blocks_hidden |= 1 << i;
        }
        position[i] = *(NUVEC *)&NuSpecialGetInstanceMtx(&block->force->special)->_30;
        progress->push_blocks_stored |= 1 << i;
    }
}

extern "C" PUSH_BLOCK *NearestPushBlock(WORLDINFO *world, NUVEC *position, float range) {
    NUVEC minimum;
    NUVEC maximum;
    PUSH_BLOCK *nearest;
    PUSH_BLOCK *block;
    float nearest_distance;
    int i;
    if (world == NULL || position == NULL) {
        return NULL;
    }
    block = world->push_blocks;
    nearest = NULL;
    nearest_distance = 1000000000.0f;
    minimum.x = position->x - range;
    minimum.y = position->y - range;
    minimum.z = position->z - range;
    maximum.x = position->x + range;
    maximum.y = position->y + range;
    maximum.z = position->z + range;
    for (i = 0; i < world->push_block_count; ++i, ++block) {
        NUVEC *candidate;
        float distance;
        if (!block->force->active || !block->force->visible || (block->state_flags & 0x100)) {
            continue;
        }
        candidate = block->position;
        if (candidate->x < minimum.x || candidate->x > maximum.x || candidate->z < minimum.z || candidate->z > maximum.z ||
            candidate->y < minimum.y || candidate->y > maximum.y) {
            continue;
        }
        distance = NuVecDistSqr(position, candidate, NULL);
        if (distance < nearest_distance) {
            nearest_distance = distance;
            nearest = block;
        }
    }
    return nearest;
}

extern "C" void ResetSinglePushBlock(WORLDINFO *world, PUSH_BLOCK *block, int index) {
    NUVEC centre;
    NUVEC corners[4];
    float height_0;
    float height_1;
    float height_2;
    float height_3;
    float left;
    float right;
    float back;
    float front;
    float min_y;
    NUVEC corner;
    if (index != -1 && world->level_progress != NULL && block->force != NULL) {
        if (world->level_progress->push_blocks_hidden & (1 << index)) {
            NuSpecialSetVisibility(&block->force->special, 0);
            if (NuSpecialExistsFn(&block->force->shadow_special)) {
                NuSpecialSetVisibility(&block->force->shadow_special, 0);
            }
            return;
        }
        if (world->level_progress->push_blocks_stored & (1 << index)) {
            NUMTX *mtx = NuSpecialGetInstanceMtx(&block->force->special);
            *(NUVEC *)&mtx->_30 = world->level_progress->push_block_positions[index];
            NuSpecialUpdate(&block->force->special);
        }
    }
    SetAnimFrame(&block->force->special, 1.0f);
    min_y = block->bounds_min.y;
    block->snapped = 0;
    centre = *block->position;
    corner = centre;
    block->velocity = v000;
    block->target_velocity = v000;
    block->snap_origin = centre;
    left = PushblocksFabs(block->bounds_min.x);
    right = PushblocksFabs(block->bounds_max.x);
    back = PushblocksFabs(block->bounds_min.z);
    front = PushblocksFabs(block->bounds_max.z);
    corners[0] = corner;
    corners[0].y -= min_y;
    corners[1] = corner;
    corners[1].y -= min_y;
    corners[2] = corner;
    corners[2].y -= min_y;
    corners[3] = corner;
    corners[3].y -= min_y;
    corners[0].x -= left;
    corners[0].z -= back;
    corners[1].x += right;
    corners[1].z -= back;
    corners[2].x += right;
    corners[2].z += front;
    corners[3].x -= left;
    corners[3].z += front;
    PlatOnOff(block->force->platform, 0);
    height_0 = GameShadow(NULL, &corners[0], 5.0f, -1);
    block->extra_terrain_info[0] = EShadowInfo();
    height_1 = GameShadow(NULL, &corners[1], 5.0f, -1);
    block->extra_terrain_info[1] = EShadowInfo();
    height_2 = GameShadow(NULL, &corners[2], 5.0f, -1);
    block->extra_terrain_info[2] = EShadowInfo();
    height_3 = GameShadow(NULL, &corners[3], 5.0f, -1);
    block->extra_terrain_info[3] = EShadowInfo();
    PlatOnOff(block->force->platform, 1);
    if (((height_0 == height_1) == height_2) == height_3) {
        NewTerrPlatformsOff();
        centre.y = GameShadow(NULL, &centre, 5.0f, -1);
        if (centre.y == 2000000.0f) {
            centre.y = 0.0f;
        }
        block->ground_height = centre.y;
    }
    block->previous_extra_terrain_info = *(int *)block->extra_terrain_info;
}

extern "C" void ResetSinglePushBlockHeight(WORLDINFO *world, PUSH_BLOCK *block, int index) {
    BlockInBlock(world, block, index, &block->supporting_block);
    if (block->supporting_block != NULL) {
        block->ground_height = block->supporting_block->position->y + block->supporting_block->bounds_max.y + PushBlockGapEpsilon;
    }
    block->ground_offset = block->position->y + block->bounds_min.y - block->ground_height;
    if (block->ground_offset > PushBlockGapEpsilon) {
        block->state_flags |= 8;
    }
}

extern "C" int ResetPushBlocks(WORLDINFO *world, int load) {
    int i;
    int j;
    if (world->push_blocks == NULL) {
        return 0;
    }
    if (load) {
        LoadPushBlocks(world);
    }
    for (i = 0; i < world->push_block_count; ++i) {
        PUSH_BLOCK *block = &world->push_blocks[i];
        if (block->force != NULL) {
            block->position = (NUVEC *)&NuSpecialGetInstanceMtx(&block->force->special)->_30;
        }
    }
    world->push_position_count = 0;
    for (i = 0; i < world->push_block_count; ++i) {
        ResetSinglePushBlock(world, &world->push_blocks[i], i);
    }
    for (i = 0; i < world->push_block_count; ++i) {
        NUMTX matrix;
        PUSH_BLOCK *block = &world->push_blocks[i];
        NUINSTANIM *anim = NuSpecialGetInstAnim(&block->force->special);
        if (anim != NULL) {
            float frame;
            int count;
            float end = NuAnimEndFrameOld(block->force->special.scene->instanimdata[anim->anim_ix]);
            block->snap_positions = &world->push_positions[world->push_position_count];
            block->position_count = ((int)end < 0 ? 0 : (int)end) < 6 ? ((int)end < 0 ? 0 : (int)end) : 6;
            frame = 1.0f;
            for (j = 0; j < block->position_count; ++j) {
                EvalAnim(&block->force->special, anim, frame, &matrix);
                block->snap_positions[j] = *(NUVEC *)&matrix._30;
                matrix = *NuSpecialGetMtx(&block->force->special);
                block->snap_positions[j].x = matrix._30 + block->snap_positions[j].x;
                block->snap_positions[j].y = matrix._31 + block->snap_positions[j].y;
                block->snap_positions[j].z = matrix._32 + block->snap_positions[j].z;
                frame += 1.0f;
            }
            world->push_position_count += block->position_count;
        }
        ResetSinglePushBlockHeight(world, block, i);
    }
    return 1;
}
