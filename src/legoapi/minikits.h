// from saga-pc src/legoapi/items/collect/minikits.h
#pragma once

#ifdef __cplusplus
extern "C" {
#endif
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/numath/numtx.h"
#ifdef __cplusplus
}
#endif

/* One of the ten pieces of a minikit model. */
typedef struct MINIKIT_PIECE {
    NUHSPECIAL special; /* 0x00 */
    NUMTX matrix;       /* 0x0c */
    unsigned char unknown_4c[0x18];
    unsigned char direction; /* 0x64 */
    unsigned char unknown_65;
    unsigned char enabled;         /* 0x66, drawn in the hub */
    unsigned char direction_index; /* 0x67 */
} MINIKIT_PIECE;

typedef struct MINIKIT_s {
    NUGSCN *scene;             /* 0x00 */
    MINIKIT_PIECE *pieces;     /* 0x04 */
    unsigned char piece_count; /* 0x08 */
    unsigned char area_index;  /* 0x09 */
    NUHSPECIAL shadow;         /* 0x0c */
} MINIKIT;

/* A minikit model that stands in the hub; bolts bounce off it. */
typedef struct MINIKITSTAND {
    NUVEC position;               /* 0x00 */
    float scale;                  /* 0x0c */
    float target_scale;           /* 0x10 */
    NUMTX shadow;                 /* 0x14 */
    int phase_x;                  /* 0x54, the swaying of the model, and how fast each part of it goes */
    int rate_x;                   /* 0x58 */
    int phase_y;                  /* 0x5c */
    int rate_y;                   /* 0x60 */
    int phase_z;                  /* 0x64 */
    int rate_z;                   /* 0x68 */
    int phase_height;             /* 0x6c */
    int rate_height;              /* 0x70 */
    u16 pitch;                    /* 0x74 */
    u16 rotation;                 /* 0x76 */
    u16 rotation_velocity;        /* 0x78 */
    u16 tilt;                     /* 0x7a */
    u16 target_rotation;          /* 0x7c */
    unsigned char visible;        /* 0x7e, the pieces that are drawn */
    unsigned char target_visible; /* 0x7f */
    NUVEC centre;                 /* 0x80 */
    NUVEC minimum;                /* 0x8c */
    NUVEC maximum;                /* 0x98 */
    float radius;                 /* 0xa4 */
    float y_scale;                /* 0xa8 */
    float offset_x;               /* 0xac, how far it is pushed away */
    float offset_z;               /* 0xb0 */
    float push_x;                 /* 0xb4 */
    float push_z;                 /* 0xb8 */
} MINIKITSTAND;

typedef char check_MINIKITSTAND_size[sizeof(MINIKITSTAND) == 0xbc ? 1 : -1];

struct WORLDINFO_s;

#ifdef __cplusplus
extern "C" {
#endif
    extern float DrawMiniKitTime;
    extern float AreaMinikitScale;
    extern int new_minipieces;
    extern i16 BountyHunterIDList[16];
    extern int BOUNTYHUNTERIDCOUNT;

    extern char MiniKitDirectionNames[6][5];
    extern MINIKIT *Bonus_MiniKit[240];
    int AllMiniKitsDone(void);
    void LoadMiniKit(MINIKIT *minikit, int area_index, VARIPTR *buffer, VARIPTR *buffer_end);
    void InitMiniKit(MINIKIT *minikit, VARIPTR *buffer, VARIPTR *buffer_end);
    void DumpMiniKits(struct WORLDINFO_s *world);
    void UpdateMiniHint(void);
    void PickupMiniPiece(NUVEC *position);
    void DrawMiniKitCount(float time, float scale, int count, int total);
    int GotAllBountyHunters(void);
#ifdef __cplusplus
}
#endif
