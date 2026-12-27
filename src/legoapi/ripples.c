// from saga-pc src/legoapi/ripples.cpp
#include "nu2api/nu3d/nuspline.h"

typedef struct ripple_set_s RIPPLE_SET;
typedef struct ripple_node_s RIPPLE_NODE;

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
    unsigned short flags;
    unsigned char unknown_76[2];
    RIPPLE_NODE *next;
    RIPPLE_NODE *previous;
} ripple_node_s;

typedef struct ripple_set_s {
    unsigned short capacity;
    unsigned short active_count;
    RIPPLE_NODE *nodes;
    RIPPLE_NODE *free_head;
    RIPPLE_NODE *newest;
    RIPPLE_NODE *oldest;
} ripple_set_s;

void DrawRipple(RIPPLE_NODE *node);

void DrawRippleSet(RIPPLE_SET *set) {
    RIPPLE_NODE *node;
    int i;
    if (set == NULL) {
        return;
    }
    node = set->newest;
    for (i = 0; i < set->active_count; ++i) {
        if (node != NULL) {
            DrawRipple(node);
            node = node->next;
        }
    }
}
