// from saga-pc src/legoapi/legoapi_types.h
#ifndef PUSHBLOCKS_H
#define PUSHBLOCKS_H

#include "legoapi/gizforce.h"
#include "legoapi/obstacles.h"
#include "legoapi/world.h"

struct GameObject_s;

#define MAX_PUSH_BLOCKS 32
#define MAX_PUSH_POSITIONS 192

/* A block that the player pushes, over a force object that has the type for it. */
typedef struct pushblock_s {
    float ground_offset;                           /* 0x00 */
    float ground_height;                           /* 0x04 */
    float snap_timer;                              /* 0x08 */
    float settled_height;                          /* 0x0c */
    signed char terrain_info[4];                   /* 0x10 */
    signed char extra_terrain_info[4];             /* 0x14 */
    int previous_extra_terrain_info;               /* 0x18 */
    struct pushblock_s *supporting_block;          /* 0x1c */
    struct pushblock_s *previous_supporting_block; /* 0x20 */
    GIZFORCE *force;                               /* 0x24 */
    NUVEC *snap_positions;                         /* 0x28 */
    NUVEC *position;                               /* 0x2c */
    OBSTACLE *snap_obstacles[6];                   /* 0x30, what a snap position sets off */
    NUHSPECIAL end_shadow_special;                 /* 0x48 */
    NUVEC velocity;                                /* 0x54 */
    NUVEC target_velocity;                         /* 0x60 */
    NUVEC snap_origin;                             /* 0x6c */
    NUVEC bounds_min;                              /* 0x78 */
    NUVEC bounds_max;                              /* 0x84 */

    union { /* 0x90 */
        unsigned int state_flags;

        struct {
            unsigned int pushed : 1;      /* 0 */
            unsigned int was_pushed : 1;  /* 1 */
            unsigned int moved : 1;       /* 2 */
            unsigned int falling : 1;     /* 3 */
            unsigned int was_falling : 1; /* 4 */
            unsigned int flag_005 : 1;
            unsigned int flag_006 : 1;
            unsigned int flag_007 : 1;
            unsigned int snapped : 1;        /* 8 */
            unsigned int snapping : 1;       /* 9 */
            unsigned int blocked : 1;        /* 10 */
            unsigned int landed : 1;         /* 11 */
            unsigned int position_count : 3; /* 12 */
            unsigned int snap_index : 3;     /* 15 */
            unsigned int unknown_18 : 3;
            unsigned int x_axis_only : 1; /* 21 */
            unsigned int z_axis_only : 1; /* 22 */
            unsigned int visible : 1;     /* 23 */
            unsigned int unknown_24 : 8;
        };
    };
} PUSH_BLOCK;

typedef char check_PUSH_BLOCK_size[sizeof(PUSH_BLOCK) == 0x94 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

    int InitPushBlocks(WORLDINFO *world);
    PUSH_BLOCK *NearestFacingPushBlock(WORLDINFO *world, struct GameObject_s *object, float range);
    void PushBlock(struct GameObject_s *object);
    void UpdatePushBlocks(WORLDINFO *world);
    void StoreProgressPushblocks(WORLDINFO *world);
    PUSH_BLOCK *NearestPushBlock(WORLDINFO *world, NUVEC *position, float range);
    void ResetSinglePushBlock(WORLDINFO *world, PUSH_BLOCK *block, int index);
    void ResetSinglePushBlockHeight(WORLDINFO *world, PUSH_BLOCK *block, int index);
    int ResetPushBlocks(WORLDINFO *world, int load);

#ifdef __cplusplus
}
#endif

#endif
