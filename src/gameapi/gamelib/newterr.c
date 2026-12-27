// from saga-pc src/gameapi/gameliball.cpp
#include "nu2api/nu3d/nulight.h"
#include "gameapi/gamelib/NewTerrain.h"

extern void *TerImpactData;
extern int *TerImpactDataCount;
extern int TerImpactDataMax;

void TerrainSetImpactData(void *records, int *count, int max_records) {
    TerImpactData = records;
    TerImpactDataCount = count;
    *count = 0;
    TerImpactDataMax = max_records;
}

typedef union TERRAIN_SCAN_WORD {
    struct {
        short shape_count;
        short terrain_group;
    } header;

    struct TERRAIN_POLYGON_INFO *shape;
    unsigned int opaque_bits;
} TERRAIN_SCAN_WORD;

typedef struct TerrainQuery_s {
    unsigned int flags;
    NUVEC start_position;
    NUVEC start_movement;
    NUVEC position;
    NUVEC movement;
    unsigned char scan_result;
    unsigned char shape_adjusted;
    short object_index;
    float radius;
    float horizontal_movement_length;
    unsigned char *hit_flags;
    float movement_pitch;
    float movement_yaw;
    float movement_length;
    float collision_radius;
    float collision_radius_sq;
    float inverse_collision_radius;
    float object_scale;
    float object_scale_sq;
    float inverse_object_scale;
    float inverse_object_scale_sq;
    short terrain_group_index;
    unsigned char pad_06e[2];
    NUVEC local_start;
    NUVEC local_end;
    unsigned char hit_type;
    unsigned char hit_edge;
    short scan_group_index;
    void *scan_list;
    struct TERRAIN_POLYGON_INFO *surface;
    struct TERRAIN_POLYGON_INFO *working_surface;
    float hit_time;
    float unclamped_hit_time;
    float separation_epsilon;
    float compare_epsilon;
    NUVEC movement_normal;
    NUVEC impact_normal;
    NUVEC platform_position;
    NUVEC platform_normal;
    NUVEC previous_movement_normal;
    unsigned char pad_0e4[0x18];
    NUVEC transformed_vertices[4];
    unsigned char pad_12c[0x1c];

    union {
        unsigned char scan_list_storage[0x800];
        union TERRAIN_SCAN_WORD scan_words[512];
    };
} TerrainQuery_s;

extern int terraincnt;
extern int curSphereter;
extern int platinrange;
extern struct TERRAIN_POLYGON_INFO *ShadPoly;
extern struct TerrainQuery_s *TerI;
extern struct TERRAIN_SET *CurrentTerrain;
extern int TerrShapeAdjCnt;

void noterraininit(void) {
    terraincnt = 0;
    curSphereter = 0;
    platinrange = 0;
    ShadPoly = NULL;
    TerI = (struct TerrainQuery_s *)NuScratchAlloc32(0x948);
    NuScratchRelease();
    CurrentTerrain = NULL;
    TerrShapeAdjCnt = 0;
}

NUVEC TerCrossProduct(NUVEC *a, NUVEC *b) {
    NUVEC result;
    result.x = a->y * b->z - a->z * b->y;
    result.y = -(b->z * a->x) + a->z * b->x;
    result.z = a->x * b->y - b->x * a->y;
    return result;
}

short InsideLineF(float point_u, float point_v, float line_start_u, float line_start_v, float line_end_u, float line_end_v) {
    if ((point_u - line_start_u) * (line_end_v - line_start_v) + (point_v - line_start_v) * (line_start_u - line_end_u) < 0.0f) {
        return 0;
    }
    return 1;
}

typedef struct TERRAIN_TRACK_SLOT {
    void *id;
    short platform_index;
    short flags;
    short platform_contact_state;
    short wall_contact_state;
    NUVEC impact_normal;
} TERRAIN_TRACK_SLOT;

typedef struct TERRAIN_GROUP {
    NUVEC origin;
    struct TERRAIN_SKIN_STREAM *data;
    NUVEC bounds_min;
    NUVEC bounds_max;
    unsigned int platform_flags;
    int chunk_type;
    short scene_index;
    short group_info;
    float radius;
} TERRAIN_GROUP;

typedef struct TERRAIN_CELL {
    short first_group;
    short group_count;
    float min_x;
    float min_z;
    float max_x;
    float max_z;
} TERRAIN_CELL;

typedef struct TERRAIN_INDEX_LEVEL {
    short cache_age;
    unsigned char unknown_02[2];
    float center_x;
    float center_z;
    union TERRAIN_SCAN_WORD scan_words[512];
} TERRAIN_INDEX_LEVEL;

typedef struct TERRAIN_SET {
    struct TERRAIN_GROUP *groups;
    unsigned char unknown_004[0x60];
    void *user_data;
    struct TERRAIN_PLATFORM *platforms;
    short active_platform_groups[96];
    int active_platform_count;
    float platform_query_min_x;
    unsigned char unknown_134[4];
    float platform_query_min_z;
    float platform_query_max_x;
    unsigned char unknown_140[4];
    float platform_query_max_z;
    struct TERRAIN_SPATIAL_NODE *spatial_nodes;
    short group_count;
    unsigned short file_version;
    int group_index_count;
    int removed_platform_count;
    short removed_platforms[32];
    struct TERRAIN_TRACK_SLOT track_slots[64];
    struct TERRAIN_CELL cells[256];
    struct TERRAIN_CELL platform_cell;
    int minimum_height;
    int used_cell_count;
    short *group_indices;
    struct TERRAIN_INDEX_LEVEL index_levels[17];
    int max_group_indices;
    int max_groups;
    int max_platforms;
} TERRAIN_SET;
typedef struct TERRAIN_SET TERRSET;

struct TERRAIN_TRACK_SLOT *AllocTerrId() {
    int slot_index;

    TERRSET *terrain = CurrentTerrain;
    if (terrain == NULL) {
        return NULL;
    }

    for (slot_index = 0; slot_index < 64; ++slot_index) {
        if (terrain->track_slots[slot_index].id == NULL) {
            return &terrain->track_slots[slot_index];
        }
    }

    return NULL;
}

float NewShadow(NUVEC *ppos, float size, float ytol, int extramask) {
    return NewShadowEx(ppos, size, ytol, ytol, extramask);
}

typedef struct TERRAIN_POLYGON_INFO {
    float min_x;
    float max_x;
    float min_y;
    float max_y;
    float min_z;
    float max_z;
    NUVEC vertices[4];
    NUVEC normals[2];

    union {
        unsigned int packed_metadata;

        struct {
            unsigned char material[2];
            unsigned char flags;
            unsigned char normal_flags;
        };
    };
} TERRAIN_POLYGON_INFO;
extern struct TERRAIN_POLYGON_INFO TerrPolyInfo;

void NewTerrHitInfo(unsigned char *info) {
    info[0] = TerrPolyInfo.material[0];
    info[1] = TerrPolyInfo.material[1];
    info[2] = TerrPolyInfo.flags;
    info[3] = TerrPolyInfo.normal_flags;
}

void NewRayCastGetImpactNormal(NUVEC *normal) {
    if (TerI != NULL) {
        *normal = TerI->movement_normal;
    }
}
