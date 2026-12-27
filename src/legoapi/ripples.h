// from saga-pc src/legoapi/ripples.cpp
#ifndef RIPPLES_H
#define RIPPLES_H

#include "common.h"
#include "nu2api/numath/numath.h"
#include "nu2api/nu3d/nugscn.h"

typedef struct ripple_node_s {
    NUMTX matrix;
    NUVEC velocity;
    NUMTL *material;
    float initial_size;
    float size;
    float growth;

    union {
        unsigned int start_color;
        unsigned char start_rgba[4];
    };

    union {
        unsigned int color;
        unsigned char rgba[4];
    };

    union {
        unsigned int end_color;
        unsigned char end_rgba[4];
    };

    float age;
    float lifetime;
    float delay;
    u16 flags;
    unsigned char unknown_76[2];
    struct ripple_node_s *next;
    struct ripple_node_s *previous;
} RIPPLE_NODE;

typedef struct ripple_set_s {
    u16 capacity;
    u16 active_count;
    RIPPLE_NODE *nodes;
    RIPPLE_NODE *free_head;
    RIPPLE_NODE *newest;
    RIPPLE_NODE *oldest;
} RIPPLE_SET;

/* How the ripples of one kind look, from the level's file. */
typedef struct ripple_effect_s {
    union { /* 0x00 */
        unsigned int start_color;
        unsigned char start_rgba[4];
    };

    union { /* 0x04 */
        unsigned int end_color;
        unsigned char end_rgba[4];
    };

    float lifetime;     /* 0x08 */
    float initial_size; /* 0x0c */
    float end_size;     /* 0x10 */
    char name[0x14];    /* 0x14, of its texture */
    NUMTL *material;    /* 0x28 */
} RIPPLE_EFFECT;

#ifdef __cplusplus
extern "C" {
#endif

    int LookupRippleEffectIndex(char *name);
    void InitRipples(RIPPLE_SET **result, VARIPTR *buffer, VARIPTR *unused_end, int count);
    void AddRipple(RIPPLE_SET *set, NUMTX *matrix, float size, float growth, float lifetime, float delay, unsigned int start_color,
                   unsigned int end_color, int flags, NUMTL *material, NUVEC *velocity);
    void UpdateRippleSet(RIPPLE_SET *set);
    void DrawRippleSet(RIPPLE_SET *set);

#ifdef __cplusplus
}
#endif

#endif
