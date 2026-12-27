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
    unsigned char unknown_1c[4];
    NUHSPECIAL special;     /* 0x20 */
    NUHSPECIAL gun_special; /* 0x2c, the part that turns, if it is its own */
    float unknown_38;       /* 0x38 */
    unsigned char unknown_3c[0x44 - 0x3c];
    float unknown_44; /* 0x44 */
    unsigned char unknown_48[0xb4 - 0x48];
    float unknown_b4; /* 0xb4, 0.5 while its cut scene plays, then 2 */
    unsigned char unknown_b8[0xc8 - 0xb8];
    i16 platform;     /* 0xc8 */
    i16 gun_platform; /* 0xca */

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
    unsigned char unknown_d3[0xd8 - 0xd3];
    unsigned char unknown_d8; /* 0xd8 */
    unsigned char unknown_d9[0xdc - 0xd9];
} GIZTURRET;

typedef struct GIZTURRETSYS_s {
    int count;
    int unknown_04;
    GIZTURRET turrets[MAX_TURRETS]; /* 0x0008 */
    void *unknown_3708;             /* 0x3708 */
} GIZTURRETSYS;

#ifdef __cplusplus
extern "C" {
#endif
    extern int g_unk0064f75c;

    GIZTURRETSYS *CreateTurretSys(VARIPTR *buffer, VARIPTR *buffer_end, void *data);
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
