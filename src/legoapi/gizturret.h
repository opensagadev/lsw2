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

/* A gun of the level that can be blown up. */
typedef struct GIZTURRET_s {
    unsigned char unknown_00[8];
    char name[0x10];                 /* 0x08 */
    struct GameObject_s *controller; /* 0x18, the character that has to live for it to shoot */
    unsigned char unknown_1c[4];
    NUHSPECIAL special; /* 0x20 */
    unsigned char unknown_2c[0xcc - 0x2c];
    u16 disabled : 1; /* 0xcc */
    u16 unknown_cc_1 : 6;
    u16 destroyed : 1;
    unsigned char unknown_ce[0xdc - 0xce];
} GIZTURRET;

typedef struct GIZTURRETSYS_s {
    int count;
    int unknown_04;
    GIZTURRET turrets[1];
} GIZTURRETSYS;

#ifdef __cplusplus
extern "C" {
#endif
    NUVEC *GetTurretPos(GIZTURRET *turret);
    GIZTURRET *FindTurret(GIZTURRETSYS *system, char *name);
#ifdef __cplusplus
}
#endif

#endif
