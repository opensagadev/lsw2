#pragma once

#include "legoapi/gameobject.h"

/* Something that blows up: a sphere that grows for as long as it lasts and hits what it reaches. */

#define EXPLOSION_HITS_CHARACTERS 0x1
#define EXPLOSION_HITS_BLOWUPS 0x2
#define EXPLOSION_HITS_PARTS 0x4
#define EXPLOSION_KNOCKBACK 0x8
#define EXPLOSION_AS_BOLT 0x10
#define EXPLOSION_KILLS_NON_BOSS 0x20
#define EXPLOSION_SHAKE 0x40
#define EXPLOSION_BLOWUP_EXPLOSION 0x100
#define EXPLOSION_SPARES_DROIDS 0x200

typedef struct EXPLOSION_s {
    u64 hit_identity_mask;   /* 0x00, the characters it has hit */
    GAMEOBJECT *owner;       /* 0x08 */
    NUVEC position;          /* 0x0c */
    float radius;            /* 0x18, at the end */
    float time;              /* 0x1c */
    float duration;          /* 0x20 */
    u16 flags;               /* 0x24, EXPLOSION_ */
    u16 random_angle;        /* 0x26 */
    i16 effect_id;           /* 0x28 */
    unsigned char hit_flags; /* 0x2a, for ObjHitObj */
} EXPLOSION;

extern "C" {
    extern EXPLOSION Explosions[8];
    void ResetExplosions(void);
    EXPLOSION *AddExplosion(NUVEC *position, float radius, float duration, GAMEOBJECT *owner, int effect, int flags);
    void UpdateExplosions(void);
}
