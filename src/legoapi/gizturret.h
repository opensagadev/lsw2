#ifndef GIZTURRET_H
#define GIZTURRET_H

#ifdef __cplusplus
extern "C" {
#endif
#include "nu2api/nu3d/nuspecial.h"
#ifdef __cplusplus
}
#endif

struct GameObject_s;
struct WORLDINFO_s;

#define MAX_TURRETS 64

/* A gun of the level that can be blown up. */
typedef struct GIZTURRET_s {
    unsigned char unknown_00[8];
    char name[0x10];                 /* 0x08 */
    struct GameObject_s *controller; /* 0x18, the character that has to live for it to shoot */
    struct GameObject_s *opponent;   /* 0x1c, who it shoots at */
    NUHSPECIAL special;              /* 0x20 */
    NUHSPECIAL gun_special;          /* 0x2c, the part that turns, if it is its own */
    float unknown_38;                /* 0x38 */
    int max_x_rot;                   /* 0x3c */
    int min_x_rot;                   /* 0x40 */
    float unknown_44;                /* 0x44 */
    int max_y_rot;                   /* 0x48 */
    int min_y_rot;                   /* 0x4c */
    int disabled_rot_x;              /* 0x50 */
    int disabled_rot_y;              /* 0x54 */
    NUVEC fire_offset[2];            /* 0x58 */
    NUMTX base_matrix;               /* 0x70 */
    unsigned char unknown_b0[4];
    float fire_interval; /* 0xb4, 0.5 while its cut scene plays, then 2 */
    float view_range;    /* 0xb8 */
    float fire_range;    /* 0xbc */
    float x_turn_factor; /* 0xc0 */
    float y_turn_factor; /* 0xc4 */
    i16 platform;        /* 0xc8 */
    i16 gun_platform;    /* 0xca */

    union {
        u16 flags; /* 0xcc */

        struct {
            u16 disabled : 1;
            u16 unknown_cc_1 : 6;
            u16 destroyed : 1;
        };

        unsigned char state;
    };

    u16 start_flags; /* 0xce */
    unsigned char unknown_d0;
    unsigned char hitpoints;       /* 0xd1 */
    unsigned char start_hitpoints; /* 0xd2 */
    unsigned char bolt_type;       /* 0xd3 */
    i16 sfx_fire;                  /* 0xd4 */
    i16 sfx_move;                  /* 0xd6 */
    unsigned char unknown_d8;      /* 0xd8 */
    unsigned char unknown_d9[0xdc - 0xd9];
} GIZTURRET;

typedef struct GIZTURRETSYS_s {
    int count;
    signed char cursor; /* 0x04, the turret that chooses its opponent next */
    unsigned char unknown_05[3];
    GIZTURRET turrets[MAX_TURRETS]; /* 0x0008 */
    NUGSCN *scene;                  /* 0x3708 */
} GIZTURRETSYS;

#ifdef __cplusplus
extern "C" {
#endif
    extern int g_unk0064f75c;

    GIZTURRETSYS *CreateTurretSys(VARIPTR *buffer, VARIPTR *buffer_end, void *data);
    GIZTURRET *CreateTurret(GIZTURRETSYS *system, char *name, int unknown);
    void HitTurret(GIZTURRETSYS *system, GIZTURRET *turret, NUVEC *position, int player, int damage);
    void TurretOpponentSelection(GIZTURRETSYS *system, int goody_count, struct GameObject_s ***goodies, int baddy_count,
                                 struct GameObject_s ***baddies);
    NUVEC *GetTurretPos(GIZTURRET *turret);
    void StoreProgressTurrets(struct WORLDINFO_s *world);
    void ResetTurrets(struct WORLDINFO_s *world);
    void FindTurretPlatIDs(GIZTURRETSYS *system);
    GIZTURRET *FindTurretPlatID(GIZTURRETSYS *system, int platform);
    GIZTURRET *FindTurret(GIZTURRETSYS *system, char *name);
    GIZTURRET *FindTurretByHSpecial(GIZTURRETSYS *system, NUHSPECIAL *special, int *index);
#ifdef __cplusplus
}
#endif

#endif
