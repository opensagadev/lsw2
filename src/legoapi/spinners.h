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
#define SPINNER_OVER_PLATFORM 0x800
#define SPINNER_RESETS 0x2000 /* it goes back once its obstacle is open */
#define SPINNER_ONLY_FORWARDS 0x4000
#define SPINNER_ONLY_BACKWARDS 0x8000

/* The ways to push a spinner: contexts of a character. */
#define SPINNER_PUSH_FORWARDS 0x1e
#define SPINNER_PUSH_BACKWARDS 0x1f

/* Something that characters turn by walking around it. */
typedef struct GIZSPINNER_s {
    NUHSPECIAL special; /* 0x00 */
    unsigned char unknown_0c[0x18 - 0xc];
    struct GAMEANIMSET_s *anim_set; /* 0x18 */
    float unknown_1c;
    float speed;         /* 0x20 */
    u16 rotation;        /* 0x24 */
    u16 target_rotation; /* 0x26 */
    u16 start_rotation;  /* 0x28, when it was pushed */
    u16 reset_rotation;  /* 0x2a */
    u16 flags;           /* 0x2c, SPINNER_; 0x1 with 0x40: pushed the other way round */
    unsigned char unknown_2e;
    signed char player;  /* 0x2f, who pushes it, -1 for nobody */
    unsigned char state; /* 0x30, 0 at the start, 1 between, 2 at the end */
    unsigned char steps; /* 0x31, to a whole turn */
    unsigned char unknown_32[2];
    float timer; /* 0x34 */
    unsigned char unknown_38[0x44 - 0x38];
    float floor_height;          /* 0x44 */
    struct obstacle_s *obstacle; /* 0x48, what it opens */
} GIZSPINNER;

typedef char check_GIZSPINNER_size[sizeof(GIZSPINNER) == 0x4c ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    void Spinners_Reset(struct WORLDINFO_s *world);
    GIZSPINNER *Spinner_Find(struct WORLDINFO_s *world, NUVEC *position, int passive);
    GIZSPINNER *Spinner_FindBySpecialName(struct WORLDINFO_s *world, char *name);
    void Spinner_SetToStart(GIZSPINNER *spinner);
    int Spinner_Spin(GIZSPINNER *spinner, int direction);
#ifdef __cplusplus
}
#endif
