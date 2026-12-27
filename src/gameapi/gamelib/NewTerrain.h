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
        i16 shape_count;
        i16 terrain_group;
    } header;

    struct TERRAIN_POLYGON_INFO *shape;
    unsigned int opaque_bits;
} TERRAIN_SCAN_WORD;

typedef struct TERRAIN_TRACK_SLOT {
    void *id;
    i16 platform_index;
    i16 flags;
    i16 platform_contact_state;
    i16 wall_contact_state;
    NUVEC impact_normal;
} TERRAIN_TRACK_SLOT;

typedef struct TERRAIN_GROUP {
    NUVEC origin;
    struct TERRAIN_SKIN_STREAM *data;
    NUVEC bounds_min;
    NUVEC bounds_max;
    unsigned int platform_flags;
    int chunk_type;
    i16 scene_index;
    i16 group_info;
    float radius;
} TERRAIN_GROUP;

typedef struct TERRAIN_CELL {
    i16 first_group;
    i16 group_count;
    float min_x;
    float min_z;
    float max_x;
    float max_z;
} TERRAIN_CELL;

typedef struct TERRAIN_INDEX_LEVEL {
    i16 cache_age;
    unsigned char unknown_02[2];
    float center_x;
    float center_z;
    union TERRAIN_SCAN_WORD scan_words[512];
} TERRAIN_INDEX_LEVEL;

typedef struct TERRAIN_PLATFORM {
    NUMTX previous_matrix;        /* 0x00 */
    NUMTX *scene_object;          /* 0x40 */
    int motion_status;            /* 0x44 */
    i16 terrain_group_index;      /* 0x48 */
    i16 scene_object_index;       /* 0x4a */
    unsigned int flags;           /* 0x4c */
    i16 bounce_frames;            /* 0x50 */
    float bounce_impulse;         /* 0x54 */
    float bounce_offset;          /* 0x58 */
    float bounce_velocity;        /* 0x5c */
    float bounce_spring;          /* 0x60 */
    float bounce_damping;         /* 0x64 */
    unsigned int *instance_flags; /* 0x68 */
} TERRAIN_PLATFORM;

typedef struct TERRAIN_SET {
    struct TERRAIN_GROUP *groups;
    unsigned char unknown_004[0x60];
    void *user_data;
    struct TERRAIN_PLATFORM *platforms;
    i16 active_platform_groups[96];
    int active_platform_count;
    float platform_query_min_x;
    unsigned char unknown_134[4];
    float platform_query_min_z;
    float platform_query_max_x;
    unsigned char unknown_140[4];
    float platform_query_max_z;
    struct TERRAIN_SPATIAL_NODE *spatial_nodes;
    i16 group_count;
    u16 file_version;
    int group_index_count;
    int removed_platform_count;
    i16 removed_platforms[32];
    struct TERRAIN_TRACK_SLOT track_slots[64];
    struct TERRAIN_CELL cells[256];
    struct TERRAIN_CELL platform_cell;
    int minimum_height;
    int used_cell_count;
    i16 *group_indices;
    struct TERRAIN_INDEX_LEVEL index_levels[17];
    int max_group_indices;
    int max_groups;
    int max_platforms;
} TERRAIN_SET;
typedef struct TERRAIN_SET TERRSET;

#ifdef __cplusplus
extern "C" {
#endif

    /* The normals under the last NewShadowEx. */
    extern NUVEC ShadNorm;
    extern NUVEC ShadRoofNorm;
    extern NUVEC EShadNorm;
    extern NUVEC EShadRoofNorm;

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
