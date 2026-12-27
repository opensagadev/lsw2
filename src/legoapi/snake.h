// from saga-pc src/legoapi/actions/character/snake.h
#ifndef SNAKE_H
#define SNAKE_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#define MAX_SNAKE_BODIES 4
#define MAX_SNAKE_SEGMENTS 11
#define SNAKE_BODY_IN_USE 1

typedef struct snake_segment_s {
    NUVEC position;      /* 0x00 */
    float ground_height; /* 0x0c */
    int yaw;             /* 0x10 */
    int pitch;           /* 0x14 */
} SNAKE_SEGMENT;

/* The body that trails behind a snake character's head. */
typedef struct snake_body_s {
    SNAKE_SEGMENT segments[MAX_SNAKE_SEGMENTS]; /* 0x000 */
    float scale;                                /* 0x108 */
    u16 segment_count;                          /* 0x10c */
    u16 flags;                                  /* 0x10e */
} SNAKE_BODY;

#ifdef __cplusplus
extern "C" {
#endif

    extern SNAKE_BODY snakebodies[MAX_SNAKE_BODIES];

    void InitSnakes(WORLDINFO *world);
    SNAKE_BODY *CreateSnakeBody(GAMEOBJECT *object, int segment_count);
    void DestroySnakeBody(GAMEOBJECT *object);
    void UpdateSnakeBody(GAMEOBJECT *object);
    void DrawSnakeBody(GAMEOBJECT *object);
    void BlowUpSnakeBody(GAMEOBJECT *object);
    void SnakeBeenHit(GAMEOBJECT *object);

#ifdef __cplusplus
}
#endif

#endif
