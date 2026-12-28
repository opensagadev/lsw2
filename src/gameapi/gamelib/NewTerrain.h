#ifndef NEWTERRAIN_H
#define NEWTERRAIN_H

#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/numath.h"

/* What a shadow cast finds under a point: the floor, the roof, and the same for the
 * triangles with a terrain filter ("extra"). */
typedef struct shadinfo_s {
    float y;
    NUVEC norm;
    int info;
    float roof_y;
    NUVEC roof_norm;
    int roof_info;
    float extra_y;
    NUVEC extra_norm;
    int extra_info;
    float extra_roof_y;
    NUVEC extra_roof_norm;
    int extra_roof_info;
} SHADINFO;

typedef union TERRAIN_SCAN_WORD {
    struct {
        i16 shape_count;   /* 0x0 */
        i16 terrain_group; /* 0x2 */
    } header;

    struct TERRAIN_POLYGON_INFO *shape;
    unsigned int opaque_bits;
} TERRAIN_SCAN_WORD;

typedef struct TERRAIN_TRACK_SLOT {
    void *id;                   /* 0x00 */
    i16 platform_index;         /* 0x04 */
    i16 flags;                  /* 0x06 */
    i16 platform_contact_state; /* 0x08 */
    i16 wall_contact_state;     /* 0x0a */
    NUVEC impact_normal;        /* 0x0c */
} TERRAIN_TRACK_SLOT;

typedef struct TERRAIN_GROUP {
    NUVEC origin;                     /* 0x00 */
    struct TERRAIN_SKIN_STREAM *data; /* 0x0c */
    NUVEC bounds_min;                 /* 0x10 */
    NUVEC bounds_max;                 /* 0x1c */
    unsigned int platform_flags;      /* 0x28 */
    int chunk_type;                   /* 0x2c */
    i16 scene_index;                  /* 0x30 */
    i16 group_info;                   /* 0x32 */
    float radius;                     /* 0x34 */
} TERRAIN_GROUP;

typedef struct TERRAIN_CELL {
    i16 first_group; /* 0x00 */
    i16 group_count; /* 0x02 */
    float min_x;     /* 0x04 */
    float min_z;     /* 0x08 */
    float max_x;     /* 0x0c */
    float max_z;     /* 0x10 */
} TERRAIN_CELL;

typedef struct TERRAIN_INDEX_LEVEL {
    i16 cache_age;                     /* 0x000 */
    unsigned char unknown_02[2];       /* 0x002 */
    float center_x;                    /* 0x004 */
    float center_z;                    /* 0x008 */
    TERRAIN_SCAN_WORD scan_words[512]; /* 0x00c */
} TERRAIN_INDEX_LEVEL;

typedef struct TERRAIN_PLATFORM {
    NUMTX previous_matrix;        /* 0x00 */
    struct numtx_s *scene_object; /* 0x40 */
    int motion_status;            /* 0x44 */
    i16 terrain_group_index;      /* 0x48 */
    i16 scene_object_index;       /* 0x4a */

    union {
        unsigned int flags;

        struct {
            unsigned int rotating : 1;            /* 0x4c:0 */
            unsigned int collided : 1;            /* 0x4c:1 */
            unsigned int display_list_backed : 1; /* 0x4c:2 */
        };
    }; /* 0x4c */

    i16 bounce_frames;            /* 0x50 */
    float bounce_impulse;         /* 0x54 */
    float bounce_offset;          /* 0x58 */
    float bounce_velocity;        /* 0x5c */
    float bounce_spring;          /* 0x60 */
    float bounce_damping;         /* 0x64 */
    unsigned int *instance_flags; /* 0x68 */
} TERRAIN_PLATFORM;

typedef struct TERRAIN_SET {
    struct TERRAIN_GROUP *groups;               /* 0x0000 */
    unsigned char unknown_004[0x60];            /* 0x0004 */
    void *user_data;                            /* 0x0064 */
    struct TERRAIN_PLATFORM *platforms;         /* 0x0068 */
    i16 active_platform_groups[96];             /* 0x006c */
    int active_platform_count;                  /* 0x012c */
    float platform_query_min_x;                 /* 0x0130 */
    unsigned char unknown_134[4];               /* 0x0134 */
    float platform_query_min_z;                 /* 0x0138 */
    float platform_query_max_x;                 /* 0x013c */
    unsigned char unknown_140[4];               /* 0x0140 */
    float platform_query_max_z;                 /* 0x0144 */
    struct TERRAIN_SPATIAL_NODE *spatial_nodes; /* 0x0148 */
    i16 group_count;                            /* 0x014c */
    u16 file_version;                           /* 0x014e */
    int group_index_count;                      /* 0x0150 */
    int removed_platform_count;                 /* 0x0154 */
    i16 removed_platforms[32];                  /* 0x0158 */
    TERRAIN_TRACK_SLOT track_slots[64];         /* 0x0198 */
    TERRAIN_CELL cells[256];                    /* 0x0798 */
    TERRAIN_CELL platform_cell;                 /* 0x1b98 */
    int minimum_height;                         /* 0x1bac */
    int used_cell_count;                        /* 0x1bb0 */
    i16 *group_indices;                         /* 0x1bb4 */
    TERRAIN_INDEX_LEVEL index_levels[17];       /* 0x1bb8 */
    int max_group_indices;                      /* 0xa484 */
    int max_groups;                             /* 0xa488 */
    int max_platforms;                          /* 0xa48c */
} TERRAIN_SET;
typedef struct TERRAIN_SET TERRSET;

#ifdef __cplusplus
extern "C" {
#endif

    /* The normals under the last NewShadowEx. */
    extern NUVEC ShadNorm;
    extern NUVEC ShadRoofNorm;
    extern NUVEC GetSurfaceInfoWaterNormal;
    extern NUVEC EShadRoofNorm;
    /* The water and the roof that the last NewShadowEx found, 2000000 for none. */
    extern float EShadY;
    extern float GetSurfaceInfoRoofHeight;
    extern float TerrainShadowHeight;

    /* What the last slide over the terrain ran into: 1 terrain with a surface, 2 without, 0 nothing. */
    extern i16 TerrImpact;

    extern struct TERRAIN_SET *CurrentTerrain;

    void TerrainSetCur(void *CurrentScene);
    void *TerrainGetCur(void);
    float NewRayCastGetTOFI(void);
    int NewRayCastGetImpactTerrainType(void);
    float NewRayCastGetEmbedDist(void);
    void FullReflect(NUVEC *N, NUVEC *L, NUVEC *R);
    float NewShadowEx(NUVEC *ppos, float size, float ytol, float eytol, int extra_mask);
    float NewShadow(NUVEC *ppos, float size, float ytol, int extramask);
    void PlatOnOff(int platform, int on);
    void NewTerrPlatformsOff(void);
    int ShadowInfo(void);
    int EShadowInfo(void);
    int ShadowRoofInfo(void);
    int NewShadowOnPlatform(void);

#ifdef __cplusplus
}

struct RayResult;
struct KdTerrain;

RayResult *NewTerrainGetRayCastResult(void);
void NuShadow(KdTerrain *t, NUVEC *ppos, float ytol, float eytol, int extra_mask, SHADINFO &rv);
#endif

#ifdef __cplusplus
extern "C" {
#endif
    int FindPlatInst(int);
#ifdef __cplusplus
}
#endif

#endif
