// from saga-pc src/legoapi/legoapi_types.h
#pragma once

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "nu2api/nu3d/nuspecial.h"
#ifdef __cplusplus
}
#endif

struct GAMEANIMSET_s;
struct WORLDINFO_s;

/* GIZSPINNER.flags */
#define SPINNER_FORWARDS 0x1 /* it turns that way now */
#define SPINNER_REVERSED 0x2 /* its animation runs the other way round */
#define SPINNER_ENDLESS 0x4  /* it goes on past the end of its animation */
#define SPINNER_PASSIVE 0x8  /* no character can push it */
#define SPINNER_UNKNOWN_10 0x10
#define SPINNER_HALTED 0x20
#define SPINNER_PUSHED 0x40
#define SPINNER_X_AXIS 0x80
#define SPINNER_NUDGE_POSITIVE 0x100
#define SPINNER_NUDGE_NEGATIVE 0x200
#define SPINNER_END_LOCK 0x400
#define SPINNER_OVER_PLATFORM 0x800
#define SPINNER_RESETS 0x2000 /* it goes back once its obstacle is open */
#define SPINNER_ONLY_FORWARDS 0x4000
#define SPINNER_ONLY_BACKWARDS 0x8000

/* The ways to push a spinner: contexts of a character. */
#define SPINNER_PUSH_FORWARDS 0x1e
#define SPINNER_PUSH_BACKWARDS 0x1f

/* Something that characters turn by walking around it. */
typedef struct GIZSPINNER_s {
    NUHSPECIAL special;             /* 0x00 */
    NUVEC position;                 /* 0x0c */
    struct GAMEANIMSET_s *anim_set; /* 0x18 */
    float unknown_1c;
    float speed;                 /* 0x20 */
    u16 rotation;                /* 0x24 */
    u16 target_rotation;         /* 0x26 */
    u16 start_rotation;          /* 0x28, when it was pushed */
    u16 reset_rotation;          /* 0x2a */
    u16 flags;                   /* 0x2c, SPINNER_ */
    unsigned char object_count;  /* 0x2e, in anim_set */
    signed char player;          /* 0x2f, who pushes it, -1 for nobody */
    unsigned char state;         /* 0x30, 0 at the start, 1 between, 2 at the end */
    unsigned char steps;         /* 0x31, to a whole turn */
    u16 paddle_offset;           /* 0x32, from the first paddle to the turn of the special */
    float timer;                 /* 0x34 */
    float target_radius;         /* 0x38, where the characters stand */
    float target_y_offset;       /* 0x3c */
    float collide_radius;        /* 0x40 */
    float floor_height;          /* 0x44 */
    struct obstacle_s *obstacle; /* 0x48, what it opens */
} GIZSPINNER;

typedef char check_GIZSPINNER_size[sizeof(GIZSPINNER) == 0x4c ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    int Spinners_Configure(struct WORLDINFO_s *world, char *text);
    void Spinners_Reset(struct WORLDINFO_s *world);
    GIZSPINNER *Spinner_Find(struct WORLDINFO_s *world, NUVEC *position, int passive);
    GIZSPINNER *Spinner_FindBySpecialName(struct WORLDINFO_s *world, char *name);
    void Spinner_SetToStart(GIZSPINNER *spinner);
    int Spinner_Spin(GIZSPINNER *spinner, int direction);
    int Spinner_Push(GIZSPINNER *spinner, int direction);
    void Spinner_PushFail(struct GameObject_s *object, GIZSPINNER *spinner);
    void Spinners_Update(struct WORLDINFO_s *world);
    NUVEC *Spinner_Target(struct WORLDINFO_s *world, NUVEC *position, NUVEC *direction, float range, float range_squared, int directed);
    void Spinners_StoreProgress(struct WORLDINFO_s *world);
    void Spinners_DrawReflections(struct WORLDINFO_s *world);
#ifdef __cplusplus
}
#endif
