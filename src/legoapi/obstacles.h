#ifndef OBSTACLES_H
#define OBSTACLES_H

#include "legoapi/gameanim.h"
#include "legoapi/world.h"

/* OBSTACLE.flags */
#define OBSTACLE_NEEDS_PULLER 8 /* only a character that can pull levers */
#define OBSTACLE_HELMET 0x800   /* its panel asks for a helmet */
#define OBSTACLE_LEVER 0x2000   /* a character pulls it */

/* A door, gadget or other animated thing that opens and closes. */
typedef struct obstacle_s {
    char name[0x10];                   /* 0x00 */
    NUVEC position;                    /* 0x10 */
    struct GAMEANIMSET_s *trigger_set; /* 0x1c, the objects of the obstacles that open it */
    struct GAMEANIMSET_s *anim_set;    /* 0x20 */
    int anim_state;                    /* 0x24, 2 at the end */
    unsigned char unknown_28[0x34 - 0x28];
    NUGSPLINE *lever;               /* 0x34, two points when a character pulls it: the lever and where to stand from it */
    struct GameObject_s *opened_by; /* 0x38 */
    unsigned char unknown_3c[0x54 - 0x3c];
    float unknown_54;
    float unknown_58;
    unsigned char unknown_5c[0x70 - 0x5c];
    unsigned int flags; /* 0x70, OBSTACLE_* */
    unsigned char unknown_74[0x84 - 0x74];
    signed char next_chain;       /* 0x84, -1 without one */
    signed char next_chain_phase; /* 0x85 */
    unsigned char unknown_86[2];
    signed char chain;       /* 0x88, -1 without one */
    signed char chain_phase; /* 0x89 */
    unsigned char unknown_8a;
    unsigned char invisible : 1;
    unsigned char locked : 1;
    unsigned char being_used : 1;
    unsigned char disabled : 1;
    unsigned char unknown_8b_4 : 1;
    unsigned char unknown_8b_5 : 3;
    unsigned char unknown_8c[0x95 - 0x8c];
    unsigned char helmet; /* 0x95, the kind of helmet that its panel asks for */
} OBSTACLE;

#ifdef __cplusplus
extern "C" {
#endif

    void Obstacle_SetVisibility(OBSTACLE *obstacle, int visible);
    OBSTACLE *Obstacle_Find(WORLDINFO *world, char *name);
    void Obstacle_Reset(WORLDINFO *world, OBSTACLE *obstacle, int unknown_1, int unknown_2);
    void Obstacle_Lock(char *name, OBSTACLE *obstacle);
    void Obstacle_Unlock(char *name, OBSTACLE *obstacle);
    void Obstacle_PlayForwards(char *name, OBSTACLE *obstacle, int unknown, int stay_open);
    void Obstacle_PlayBackwards(char *name, OBSTACLE *obstacle);
    int ObstacleChain_GetPhase(WORLDINFO *world, int chain);
    int Obstacle_AtStart(OBSTACLE *obstacle);
    int Obstacle_Finished(OBSTACLE *obstacle);
    int Obstacle_LockState(OBSTACLE *obstacle);
    void Obstacle_Stop(char *name, OBSTACLE *obstacle);
    void Obstacle_SetToStart(OBSTACLE *obstacle);
    int ObstacleChain_GetPhase(WORLDINFO *world, int chain);
    void Obstacle_SetToEnd(OBSTACLE *obstacle);
    void Obstacle_SetRepeating(OBSTACLE *obstacle, int repeating);
    void ObstacleChain_SetPhase(WORLDINFO *world, int chain, int phase, int unknown);

#ifdef __cplusplus
}
#endif

#endif
