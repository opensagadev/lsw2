#ifndef OBSTACLES_H
#define OBSTACLES_H

#include "legoapi/gameanim.h"
#include "legoapi/world.h"

/* OBSTACLE.flags */
#define OBSTACLE_START_LOCKED 1
#define OBSTACLE_NEEDS_PULLER 8 /* only a character that can pull levers */
#define OBSTACLE_HELMET 0x800   /* its panel asks for a helmet */
#define OBSTACLE_LEVER 0x2000   /* a character pulls it */
#define OBSTACLE_NOT_FREE_PLAY 0x400000
#define OBSTACLE_TORPEDO_MACHINE 0x20000000

/* A door, gadget or other animated thing that opens and closes. */
typedef struct obstacle_s {
    char name[0x10];                   /* 0x00 */
    NUVEC position;                    /* 0x10 */
    struct GAMEANIMSET_s *trigger_set; /* 0x1c, the objects of the obstacles that open it */
    struct GAMEANIMSET_s *anim_set;    /* 0x20 */
    int anim_state;                    /* 0x24, 2 at the end */
    struct GIZBUILDIT *buildit;        /* 0x28, what must be built first */
    int unknown_2c;
    NUGSPLINE *camera_spline;       /* 0x30, the path of the camera while it opens */
    NUGSPLINE *lever;               /* 0x34, two points when a character pulls it: the lever and where to stand from it */
    struct GameObject_s *opened_by; /* 0x38 */
    struct obstacle_s *needed_for;  /* 0x3c, the obstacle whose lever this one shows */
    unsigned char unknown_40[4];
    float camera_start;     /* 0x44 */
    float camera_end;       /* 0x48 */
    float camera_blend_in;  /* 0x4c */
    float camera_blend_out; /* 0x50 */
    float unknown_54;
    float unknown_58;
    float unknown_5c;
    float unknown_60;
    float shadow_y;       /* 0x64, the floor below the lever */
    unsigned int bits[2]; /* 0x68 */
    unsigned int flags;   /* 0x70, OBSTACLE_* */
    unsigned char unknown_74[2];
    unsigned char finish_type; /* 0x76, what counts as finished: 0 and 2 the end, 1 any place on the way */
    unsigned char unknown_77;
    unsigned char unknown_78[0x84 - 0x78];
    signed char next_chain;       /* 0x84, -1 without one */
    signed char next_chain_phase; /* 0x85 */
    unsigned char unknown_86;
    signed char unknown_87;
    signed char chain;       /* 0x88, -1 without one */
    signed char chain_phase; /* 0x89 */
    signed char next_phase;  /* 0x8a, -1: the one after chain_phase */
    unsigned char invisible : 1;
    unsigned char locked : 1;
    unsigned char being_used : 1;
    unsigned char disabled : 1;
    unsigned char unknown_8b_4 : 1;
    unsigned char has_spinner : 1;
    unsigned char unknown_8b_6 : 1;
    unsigned char has_free_play_objects : 1; /* objects that free play hides */
    float activation_time;                   /* 0x8c */
    unsigned char unknown_90[0x95 - 0x90];
    unsigned char helmet; /* 0x95, the kind of helmet that its panel asks for */
    unsigned char unknown_96;
    unsigned char level_pickup; /* 0x97, what the level does with the next phase, or 0x20 and the pickup of the level without which the
                                   camera shows it */
} OBSTACLE;

/* What an obstacle keeps with each of its objects (GAMEANIMOBJ.data). */
typedef struct OBSTACLEOBJECT {
    NUVEC position; /* 0x00 */
    unsigned char unknown_0c[0x20 - 0xc];
    u16 flags;    /* 0x20, OBSTACLEOBJECT_* */
    i16 platform; /* 0x22, -1 without one */
    unsigned char unknown_24[4];
    struct gizforce_s *force; /* 0x28 */
} OBSTACLEOBJECT;

/* OBSTACLEOBJECT.flags */
#define OBSTACLEOBJECT_CAMERA_TARGET 4 /* the camera looks at it while the obstacle opens */
#define OBSTACLEOBJECT_RESET_FORCE 0x20
#define OBSTACLEOBJECT_NOT_FREE_PLAY 0x400 /* hidden in free play */

#ifdef __cplusplus
extern "C" {
#endif

    void Obstacle_SetBit(OBSTACLE *obstacle, int bit);
    int Obstacle_BitSet(OBSTACLE *obstacle, int bit);
    void Obstacle_SetVisibility(OBSTACLE *obstacle, int visible);
    OBSTACLE *Obstacle_Find(WORLDINFO *world, char *name);
    OBSTACLE *Obstacle_Reset(WORLDINFO *world, OBSTACLE *obstacle, char *name, int mode);
    struct TORPEDOMACHINE *Obstacle_FindTorpedoMachine(WORLDINFO *world, NUVEC *position, float *distance);
    OBSTACLE *Obstacle_FindFromHSpecial(WORLDINFO *world, NUHSPECIAL *special, int *index);
    void Obstacle_Lock(char *name, OBSTACLE *obstacle);
    void Obstacle_Unlock(char *name, OBSTACLE *obstacle);
    void Obstacle_PlayForwards(char *name, OBSTACLE *obstacle, int unknown, int stay_open);
    void Obstacle_PlayBackwards(char *name, OBSTACLE *obstacle);
    int ObstacleChain_GetPhase(WORLDINFO *world, int chain);
    int Obstacle_AtStart(OBSTACLE *obstacle);
    int Obstacle_Finished(OBSTACLE *obstacle);
    int Obstacle_LockState(char *name, OBSTACLE *obstacle);
    void Obstacle_Stop(char *name, OBSTACLE *obstacle);
    void Obstacle_SetToStart(OBSTACLE *obstacle);
    void Obstacle_SetToEnd(OBSTACLE *obstacle);
    void Obstacle_SetRepeating(OBSTACLE *obstacle, int repeating);
    void ObstacleChain_SetPhase(WORLDINFO *world, int chain, int phase, int keep_built);
    OBSTACLE *ObstacleChains_FindPhase(WORLDINFO *world, int chain, int phase, int *count);
    void Obstacles_Init(WORLDINFO *world);
    void ObstacleChains_Update(WORLDINFO *world);
    void Obstacles_FixUp(WORLDINFO *world);
    int Obstacle_TriggersFinished(OBSTACLE *obstacle);
    void Obstacles_Reset(WORLDINFO *world);
    void Obstacles_ResetProgress(WORLDINFO *world);
    void Obstacles_StoreProgress(WORLDINFO *world);
    void ObstacleChains_Reset(WORLDINFO *world);
    void Obstacles_OpenAllDoors(void);

#ifdef __cplusplus
}
#endif

#endif
