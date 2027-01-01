#pragma once

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

/* The parts that the game throws around, by number; what is loaded of them. */
typedef struct PARTDEBRISENTRY {
    int id;          /* 0x00, -1: not there */
    char name[0x10]; /* 0x04 */
} PARTDEBRISENTRY;

typedef struct partdebrissys_s {
    int named_count;
    int capacity;
    PARTDEBRISENTRY *entries;
} PARTDEBRISSYS;

/* One edge of a streak, from the hilt to the tip of what draws it. */
typedef struct streak_s {
    struct streak_s *next;
    struct streak_s *prev;
    NUVEC position;          /* 0x08 */
    NUVEC previous_position; /* 0x14, the other end */
    NUVEC start_tangent;     /* 0x20 */
    NUVEC end_tangent;       /* 0x2c */
    NUVEC positions[7];      /* 0x38, points of the curve to the edge before */
    NUVEC tangents[7];       /* 0x8c, and of the other end */
    int segment_count;       /* 0xe0 */
    float remaining_time;    /* 0xe4 */
} STREAK_NODE;

typedef struct streak_colour_s {
    unsigned char b;
    unsigned char g;
    unsigned char r;
    unsigned char a;
} STREAK_COLOUR;

typedef struct streakhdr_s {
    struct streakhdr_s *next;
    struct streakhdr_s *prev;
    STREAK_NODE *nodes;   /* 0x08 */
    u16 index;            /* 0x0c */
    unsigned char mode;   /* 0x0e, not 0: drawn with streakmtl_ref */
    int has_new_node;     /* 0x10 */
    void **owner_slot;    /* 0x14, where the owner keeps this streak */
    STREAK_COLOUR colour; /* 0x18 */
    GAMEOBJECT *owner;    /* 0x1c */
} STREAK_HEADER;

typedef char check_STREAK_NODE_size[sizeof(STREAK_NODE) == 0xe8 ? 1 : -1];
typedef char check_STREAK_HEADER_size[sizeof(STREAK_HEADER) == 0x20 ? 1 : -1];

/* The sparks that go from one character to the other as a player changes. */
typedef struct tag_transfer_s {
    GAMEOBJECT *source;       /* 0x00 */
    NUVEC previous[3];        /* 0x04 */
    float height_fraction[3]; /* 0x28 */
    float elapsed;            /* 0x34 */
} TAG_TRANSFER;

extern "C" {
    extern TAG_TRANSFER TagTransfers[2];
    extern struct ripple_set_s *RippleSet;
    extern unsigned char g_unk037007c4[]; /* the ripples of each kind of effect, first those of the water */
    extern unsigned char g_unk037007c5;   /* and of the force field */
    extern int FalconDebKey[2];           /* the burning ship of each player */
    extern int g_unk00644eb0;
    extern int g_unk00644eb4;
    extern int g_unk00644eb8;

    void AddPartDebris(PARTDEBRISSYS *system, int type, NUVEC *position);
    void AddFootSteps(GAMEOBJECT *object);
    void AddStreakPoints(NUVEC *points, float duration, unsigned int colour, void **handle, int mode, GAMEOBJECT *owner);
    void UpdateStreaks(float elapsed);
    void DrawStreaks(void);
    void ResetStreaks(void);
    void InitStreaks(VARIPTR *buffer, VARIPTR end, char *name);
    void ResetTransfers(void);
    void NewTransfer(GAMEOBJECT *from, GAMEOBJECT *to);
    void BuildRippleMtx(NUMTX *matrix, NUVEC *normal, NUVEC *position, u16 unused_x, u16 unused_y);
    void LoadParticleFile(WORLDINFO *world);
    int FindPartDebris(PARTDEBRISSYS *system, char *name);
    PARTDEBRISSYS *InitPartDebris(VARIPTR *buffer, VARIPTR *end, int capacity, int named_count, char **names, int page);
    void StartDebris(void);
    void StopDebris(void);
    void DebrisKillPlayers(void);
    void AddSurfaceDebris(GAMEOBJECT *object);
    void AddWaterSplash(GAMEOBJECT *object, NUVEC *position);
    void AddSlamDebris(GAMEOBJECT *object);
    void InitRippleMtl(char *name, struct numtl_s **result, VARIPTR *buffer, VARIPTR *end);
    void BurnoutApply(int paused);
    void SetEffectVisiblity(char *name, int visible);
    void UpdateTransfers(void);
    void LoadPARTFile(WORLDINFO *world);
    void AddSurfaceRipples(GAMEOBJECT *object);
}
void CalculateBezierPoint(NUVEC *result, NUVEC *start, NUVEC *end, NUVEC *start_tangent, NUVEC *end_tangent, int negate_start,
                          int negate_end, float amount);
