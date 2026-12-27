// from saga-pc src/legoapi/items/collect/bolts.h
#ifndef BOLTS_H
#define BOLTS_H

#include "legoapi/gameobject.h"

#define MAX_BOLTS 32
#define GLOBAL_BOLT_TYPES 29
#define LEVEL_BOLT_TYPES 8

/* BOLT.flags; a bolt starts with the flags of its type */
#define BOLT_NO_TERRAIN 0x2
#define BOLT_KEEP 0x4               /* not replaced by a new one */
#define BOLT_KEEP_OFF_SCREEN 0x10   /* not dropped when it is no longer drawn */
#define BOLT_DEFLECTS_ANYWHERE 0x20 /* never straight back to its owner */
#define BOLT_CAN_ONLY_HIT_PLAYERS 0x40
#define BOLT_NO_DEFLECT 0x80
#define BOLT_SINGLE_POINT 0x100 /* only the middle one of its points hits */
#define BOLT_ORIENTATE 0x800
#define BOLT_NO_RICOCHET 0x4000
#define BOLT_NO_COLLIDE 0x8000
#define BOLT_NO_HIT_SFX 0x80000

#define BOLTTYPE_HURTS_SHIELDS 0x1000
#define BOLTTYPE_NO_GLOW 0x40000 /* BOLTTYPE.flags: only one object is drawn for it */

struct bolt_s;
struct WORLDINFO_s;

/* A kind of bolt. */
typedef struct BOLTTYPE_s {
    char name[16];                             /* 0x00 */
    float speed;                               /* 0x10 */
    float lifetime;                            /* 0x14 */
    float acceleration_y;                      /* 0x18 */
    float radius;                              /* 0x1c */
    float scale;                               /* 0x20 */
    float grow_time;                           /* 0x24 */
    i16 object_id;                             /* 0x28, the level's object that is drawn for it, -1 for none */
    i16 shadow_id;                             /* 0x2a */
    i16 debris_id;                             /* 0x2c */
    unsigned char damage;                      /* 0x2e */
    unsigned char unknown_2f;                  /* 0x2f */
    int random_angle;                          /* 0x30 */
    void (*update_callback)(struct bolt_s *);  /* 0x34 */
    void (*end_callback)(struct bolt_s *bolt); /* 0x38 */
    char sfx_name[0x10];                       /* 0x3c */
    unsigned int flags;                        /* 0x4c */
    NUHSPECIAL object_special;                 /* 0x50 */
    NUHSPECIAL glow_special;                   /* 0x5c */
    NUHSPECIAL reflected_object_special;       /* 0x68 */
    NUHSPECIAL reflected_glow_special;         /* 0x74 */
    NUHSPECIAL shadow_special;                 /* 0x80 */
} BOLTTYPE;

typedef char check_BOLTTYPE_size[sizeof(BOLTTYPE) == 0x8c ? 1 : -1];

/* A shot that flies. */
typedef struct bolt_s {
    GAMEOBJECT *owner;          /* 0x000 */
    NUMTX orientation;          /* 0x004 */
    NUMTX effect_orientation;   /* 0x044 */
    NUVEC position;             /* 0x084 */
    NUVEC previous_position;    /* 0x090 */
    NUVEC velocity;             /* 0x09c */
    NUVEC direction;            /* 0x0a8 */
    NUVEC ray_end;              /* 0x0b4 */
    float scale;                /* 0x0c0 */
    float time;                 /* 0x0c4 */
    float speed;                /* 0x0c8 */
    float lifetime;             /* 0x0cc */
    float radius;               /* 0x0d0 */
    float collision_radius;     /* 0x0d4 */
    float ray_time;             /* 0x0d8 */
    float ray_radius;           /* 0x0dc */
    float floor_height;         /* 0x0e0 */
    float reflection_height;    /* 0x0e4 */
    float acceleration_y;       /* 0x0e8 */
    unsigned int flags;         /* 0x0ec, BOLT_ */
    u16 surface_x_rotation;     /* 0x0f0 */
    u16 surface_z_rotation;     /* 0x0f2 */
    u16 unknown_f4;             /* 0x0f4 */
    i16 hit_platform;           /* 0x0f6 */
    i16 hit_debris;             /* 0x0f8 */
    unsigned char active;       /* 0x0fa */
    unsigned char type_id;      /* 0x0fb */
    unsigned char drawn;        /* 0x0fc */
    unsigned char hit_flags;    /* 0x0fd */
    signed char impact_surface; /* 0x0fe */
    signed char deflected_by;   /* 0x0ff, the mini kit that the bolt comes back from */
    NUVEC bounds_min;           /* 0x100 */
    NUVEC bounds_max;           /* 0x10c */
    NUVEC hit_normal;           /* 0x118 */
} BOLT;

typedef char check_BOLT_size[sizeof(BOLT) == 0x124 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    extern BOLTTYPE g_unk0063b060[GLOBAL_BOLT_TYPES];
    extern BOLT Bolt[MAX_BOLTS];
    extern int BoltNoSfx; /* the next bolt makes no sound */

    void InitBoltTypes(struct WORLDINFO_s *world);
    void ResetBoltTypes(struct WORLDINFO_s *world);
    void ResetBolts(void);
    void AddBoltType(BOLTTYPE *type, struct WORLDINFO_s *world);
    BOLT *FindBolt(int type_id, NUVEC *position, GAMEOBJECT *owner);
    BOLTTYPE *GetBoltTypeByID(int id, struct WORLDINFO_s *world);
    int GetBoltTypeIDByName(char *name, struct WORLDINFO_s *world);
    int GetBoltTypeIDByCreature(int id);
    void BoltDebris(BOLT *bolt, NUVEC *points, int point, NUVEC *velocity);
    void BoltReflect(NUVEC *normal, NUVEC *incoming, NUVEC *out);
    BOLT *FindIncomingBolt(GAMEOBJECT *object, int others_only, int mark_hit);
    void EndBolt(BOLT *bolt, int run_callback);
    struct PART_s *BoltHitParts(BOLT *bolt, NUVEC *points, NUVEC *minimum, NUVEC *maximum, float radius, int reason);
    void AddDeflectedBolt(BOLT *bolt, NUVEC *incoming, NUVEC *normal, unsigned char *processed);
    void UpdateBolts(void);
    void ShootBolt(GAMEOBJECT *object, int type_id, int mode);
    int AddBolt(GAMEOBJECT *owner, NUVEC *position, NUMTX *mtx, int type_id, int hit_flags);
#ifdef __cplusplus
}
#endif

#endif
