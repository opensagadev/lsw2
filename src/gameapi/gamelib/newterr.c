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
