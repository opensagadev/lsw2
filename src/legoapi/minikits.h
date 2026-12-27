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
    unsigned char unknown_65[2];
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
    unsigned char unknown_00[0x7e];
    unsigned char visible; /* 0x7e */
    unsigned char unknown_7f;
    NUVEC position; /* 0x80 */
    NUVEC minimum;  /* 0x8c */
    NUVEC maximum;  /* 0x98 */
    float radius;   /* 0xa4 */
    float y_scale;  /* 0xa8 */
    unsigned char unknown_ac[8];
    float push_x; /* 0xb4 */
    float push_z; /* 0xb8 */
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
