// from saga-pc src/gameapi/gameliball.cpp
#include "nu2api/nu3d/nulight.h"
#include "gameapi/gamelib/NewTerrain.h"
#include "gameapi/gamelib/newterr.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec4.h"

#include "nu2api/nu3d/nucamera.h"

#define TERRAIN_GROUP_PLATFORM(group) (CurrentTerrain->platforms[(group)->scene_index])
#define TERRAIN_SHAPE_MATERIAL_OK(shape, mask) ((shape)->material[1] == 0 || ((shape)->material[1] & (mask)) != 0)
#define TERRAIN_GROUP_MATRIX(group) (TERRAIN_GROUP_PLATFORM(group).scene_object)

/* The "indefinite" value a division of 0 by 0 leaves behind. */
/* A polygon vertex into a homogeneous vector (w = 0) for the platform transforms, and back. */
#define TERRAIN_LOAD_VERTEX(vector, vertex) ((vector).x = (vertex).x, (vector).y = (vertex).y, (vector).z = (vertex).z, (vector).w = 0.0f)
#define TERRAIN_STORE_VERTEX(vertex, vector) ((vertex).x = (vector).x, (vertex).z = (vector).z, (vertex).y = (vector).y)

#define TERRAIN_IS_NAN(value) (*(unsigned int *)&(value) == 0xffc00000)

#include <limits.h>
#include <stddef.h>
#include <string.h>

static void *TerImpactData;
static int *TerImpactDataCount;
static int TerImpactDataMax;
static int terraincnt;
static int curSphereter;
static int platinrange;
static struct TERRAIN_POLYGON_INFO *ShadPoly;
static struct TerrainQuery_s *TerI;
static int TerrShapeAdjCnt;
extern struct TERRAIN_POLYGON_INFO TerrPolyInfo;

/* A callback run by the next platform update. */
typedef struct TERRAIN_CALLBACK_LIFECYCLE {
    void (*function)(void *argument); /* 0x0 */
    void *argument;                   /* 0x4 */
} TERRAIN_CALLBACK_LIFECYCLE;

static float TerConTol = 0.1f;
float TerrPlatScanDist = 10.0f;

enum {
    TERRAIN_HIT_TYPE_NONE = 0,
    TERRAIN_HIT_TYPE_FACE = 1,
    TERRAIN_HIT_TYPE_CYLINDER = 2,
    TERRAIN_HIT_TYPE_VERTEX = 3,
    TERRAIN_HIT_TYPE_SPHERE = 4,
    TERRAIN_HIT_TYPE_SECOND_NORMAL = 16,
    TERRAIN_HIT_TYPE_CLASS_MASK = 15,
    TERRAIN_TRACK_FLAG_CONNECTED = 1,
    TERRAIN_TRACK_CONTACT_ACTIVE = 4,
    TERRAIN_QUERY_FLAG_PREVIOUS_NORMAL = 1,
    TERRAIN_SURFACE_CLASS_MASK = 0x7c,
    TERRAIN_SURFACE_CLASS_WALL_OVERRIDE = 4,
    TERRAIN_IMPACT_RESULT_WALL = 1,
    TERRAIN_IMPACT_RESULT_GROUND = 2,
    TERRAIN_IMPACT_RESULT_STATIC_WALL = 16
};

enum {
    TERRAIN_HIT_EDGE_0_1 = 1,
    TERRAIN_HIT_EDGE_2_0 = 3,
    TERRAIN_HIT_EDGE_1_2 = 2,
    TERRAIN_HIT_EDGE_1_3 = 4,
    TERRAIN_HIT_EDGE_3_2 = 5,
    TERRAIN_TRACK_FLAG_NONE = 0
};

typedef struct TERRAIN_IMPACT_RECORD {
    NUVEC position;
    NUVEC normal;
    u8 material[2];
    u8 flags;
    u8 normal_flags;
} TERRAIN_IMPACT_RECORD;

/* The contact point of the last impact. */
typedef struct TERRAIN_LAST_IMPACT {
    NUVEC position; /* 0x0 */
    float hit_type; /* 0xc */
} TERRAIN_LAST_IMPACT;

typedef struct TERRAIN_AXIS_FREEDOM_SHAPE {
    NUVEC offset; /* 0x00 */
    float angle;  /* 0x0c */
    float radius; /* 0x10 */
} TERRAIN_AXIS_FREEDOM_SHAPE;

typedef struct TERRAIN_SPHERE {
    NUVEC position; /* 0x0 */
    float radius;   /* 0xc */
} TERRAIN_SPHERE;

static TERRAIN_CALLBACK_LIFECYCLE PlatCallback[8];
i16 TerrImpact;
static TERRAIN_LAST_IMPACT TerrLastImpact;
static NUVEC TerrImpactPos;
static NUVEC TerrImpactNormal;
static int PlatCodeCallback;
int cntrots;
static TERRAIN_POLYGON_INFO *ScaleTerrain;
static u16 NuTerrPlatsOff;
i16 debug_index;
static float TerrWallDeflectYScale;
static unsigned char *TerrainCrashData;
static TERRAIN_POLYGON_INFO *ScaleTerrainT1;
static void *ScaleTerrainT2;
static void *TempScanStack;
static TERRAIN_WALL_POINT *WallSplList;
static TERRAIN_POLYGON_INFO *TerrPoly;
static unsigned char TerrWallInfo;
static int PlatImpactId;
static int PlatSkinCnt;
static int TerrainUpadteCnt;
static TERRAIN_SKIN_INFO *PlatSkinInfo;
static TERRAIN_SKIN_USE_RECORD *SkinMemInfo;
static int PlatSkinMaxStore;
static unsigned char *PlatSkinMem;
static int PlatSkinMaxSize;
int SkinFlipTab[8] = {0, 1, 2, 3, 0, 2, 1, 3};
static TERRAIN_POLYGON_INFO *TerrainCastAuxPolygon = 0;
float EShadY = 0;
static int terrhitflags = 0;
static TERRAIN_SPHERE SphereData[16] = {0};
static TERRAIN_POLYGON_INFO *ShadRoofPoly = 0;
static int PlatCrush = 0;
static TERRAIN_AXIS_FREEDOM_SHAPE *TerrShape = 0;
static float GetSurfaceInfoRoofHeight = 0;
static NUVEC4 tertempvec4 = {0};
static NUVEC TerrWallNorm = {0};
static int WallSplCount = 0;
float TerrainShadowHeight = 0;
static u8 TerrWallTab[4] = {0};
static int plathitid = 0;
static i16 TerrainShadowFloorIndex = 0;
TERRAIN_SET *CurrentTerrain = 0;
static TERRAIN_POLYGON_INFO PlatImpactTer = {0};
static TERRAIN_POLYGON_INFO *EShadPoly = 0;
NUVEC ShadNorm = {0};
static int TerrPolyObj = 0;
static u16 TerrainWaterCastIndex = 0;
static NUMTX tertempmat = {0};
static float wallover = 0;
static TERRAIN_TRACK_SLOT *CurTrackInfo = 0;
static u16 TerrainSurfaceClass = 0;
static void *TerrOverRideScan = 0;
static int curPickInst = 0;
static NUVEC PlatImpactNorm = {0};
static i16 castnum = 0;
static NUVEC GetSurfaceInfoWaterNormal = {0};

void TerrainSetImpactData(void *records, int *count, int max_records);
void TerrainSetPlatConnectTol(float tolerance);
void TerrainSetWallDeflectYScale(float scale);
int ReadTerrain(unsigned char *base_path, int first_group, i16 **buffer, TERRSET *terrain);
void *TerrainInitEx(int level_num, void *buf, void *buf_end, int options, char *path, void *gscn, int scene_id, int max_group_indices,
                    int max_groups, int max_platforms);
void noterraininit(void);
void TerrainSetCur(void *terrain);
void TerrSetPlatScanDist(float distance);
void TerrainPlatformNewUpdate(void);
NUVEC TerCrossProduct(NUVEC *a, NUVEC *b);
NUVEC TerrainSkin(TERRAIN_SKIN_INFO *info, NUVEC *position, float weight, int mode);
void SkinPlatform(TERRAIN_GROUP *group, TERRAIN_SKIN_STREAM *output, TERRAIN_SKIN_INFO *info);
void TerrainSkinAllocate(TERRAIN_GROUP *group);
void DerotateMovementVector();
void RotateVec(NUVEC *source, NUVEC *destination);
void DeRotateTerrain(TERRAIN_POLYGON_INFO *surface);
void DeRotatePoint(NUVEC *point);
short InsideLineF(float point_u, float point_v, float line_start_u, float line_start_v, float line_end_u, float line_end_v);
short InsidePolLines(float point_x, float point_y, float point_z, float edge_a_x, float edge_a_y, float edge_a_z, float edge_b_x,
                     float edge_b_y, float edge_b_z, NUVEC *normal);
void ScanTerrIDRemovePlat(int platform_index);
struct TERRAIN_TRACK_SLOT *AllocTerrId();
void NewScanRot(NUVEC *position, int terrain_mask);
float NewShadow(NUVEC *ppos, float size, float ytol, int extramask);
void NewTerrHitInfo(unsigned char *info);
void NewRayCastGetImpactNormal(NUVEC *normal);
static int IgnoreWallSplines = 0;
static int WallSplinesOnly = 0;
void ScanWallSplineTerrain(int scan_type, int terrain_mask, int scan_flags);
/* Appends a candidate shape to the scan list; under a non-unit object scale it appends a scaled copy from ScaleTerrain. */
#define TERRAIN_STORE_SCAN_SHAPE(source, group)                                                                                            \
    if (TerI->object_scale == 1.0f) {                                                                                                      \
        (cursor++)->shape = source;                                                                                                        \
        ++group_shape_count;                                                                                                               \
    } else {                                                                                                                               \
        ScaleTerrain[scaled_shape_count].material[0] = source->material[0];                                                                \
        ScaleTerrain[scaled_shape_count].material[1] = source->material[1];                                                                \
        ScaleTerrain[scaled_shape_count].flags = source->flags;                                                                            \
        ScaleTerrain[scaled_shape_count].normal_flags = source->normal_flags;                                                              \
        ScaleTerrain[scaled_shape_count].vertices[0].x = source->vertices[0].x;                                                            \
        ScaleTerrain[scaled_shape_count].vertices[0].z = source->vertices[0].z;                                                            \
        ScaleTerrain[scaled_shape_count].vertices[0].y =                                                                                   \
            (source->vertices[0].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;                                      \
        ScaleTerrain[scaled_shape_count].vertices[1].x = source->vertices[1].x;                                                            \
        ScaleTerrain[scaled_shape_count].vertices[1].z = source->vertices[1].z;                                                            \
        ScaleTerrain[scaled_shape_count].vertices[1].y =                                                                                   \
            (source->vertices[1].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;                                      \
        ScaleTerrain[scaled_shape_count].vertices[2].x = source->vertices[2].x;                                                            \
        ScaleTerrain[scaled_shape_count].vertices[2].z = source->vertices[2].z;                                                            \
        ScaleTerrain[scaled_shape_count].vertices[2].y =                                                                                   \
            (source->vertices[2].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;                                      \
        if (source->normals[1].y < 65535.0f) {                                                                                             \
            ScaleTerrain[scaled_shape_count].vertices[3].x = source->vertices[3].x;                                                        \
            ScaleTerrain[scaled_shape_count].vertices[3].z = source->vertices[3].z;                                                        \
            ScaleTerrain[scaled_shape_count].vertices[3].y =                                                                               \
                (source->vertices[3].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;                                  \
            inverse = NuFdiv(1.0f, NuFsqrt(source->normals[1].x * source->normals[1].x +                                                   \
                                           TerI->object_scale_sq * source->normals[1].y * source->normals[1].y +                           \
                                           source->normals[1].z * source->normals[1].z));                                                  \
            ScaleTerrain[scaled_shape_count].normals[1].x = source->normals[1].x * inverse;                                                \
            ScaleTerrain[scaled_shape_count].normals[1].y = TerI->object_scale * source->normals[1].y * inverse;                           \
            ScaleTerrain[scaled_shape_count].normals[1].z = source->normals[1].z * inverse;                                                \
        } else {                                                                                                                           \
            ScaleTerrain[scaled_shape_count].normals[1].y = 65536.0f;                                                                      \
        }                                                                                                                                  \
        inverse = NuFdiv(1.0f, NuFsqrt(source->normals[0].x * source->normals[0].x +                                                       \
                                       TerI->object_scale_sq * source->normals[0].y * source->normals[0].y +                               \
                                       source->normals[0].z * source->normals[0].z));                                                      \
        ScaleTerrain[scaled_shape_count].normals[0].x = source->normals[0].x * inverse;                                                    \
        ScaleTerrain[scaled_shape_count].normals[0].y = TerI->object_scale * source->normals[0].y * inverse;                               \
        ScaleTerrain[scaled_shape_count].normals[0].z = source->normals[0].z * inverse;                                                    \
        (cursor++)->shape = &ScaleTerrain[scaled_shape_count];                                                                             \
        ++group_shape_count;                                                                                                               \
        ++scaled_shape_count;                                                                                                              \
    }

void ScanTerrain(int scan_type, int terrain_mask, int scan_flags);
void FullReflect(NUVEC *normal, NUVEC *movement, NUVEC *result);
void RayImpact(NUVEC *movement);
float NewRayCastGetTOFI(void);
int NewRayCastGetImpactTerrainType(void);
float NewRayCastGetEmbedDist(void);
int NewRayCastHitWallSpline(void);
int NewRayCast(NUVEC *position, NUVEC *movement, float radius, int scan_flags);
int TerrainPlatId(void);
float NewCast(NUVEC *position, float height_above, float roof_range);
int PlatformChecks(int count, NUVEC *movement);
static u16 TerrainCastAuxValid = 0;
static i16 TerrainCastAuxIndex = 0;
static NUVEC TerrainCastAuxNormal = {0};
static u16 TerrainRoofValid = 0;
static i16 TerrainRoofIndex = 0;
static NUVEC TerrainRoofNormal = {0};
float NewShadowEx(NUVEC *position, float unused, float height_above, float roof_range, int mask);
int CheckCylinder(int first_vertex, int second_vertex, int *vertex_mask, int remaining_vertex_mask);
int CheckSphere(int vertex_index);
int CheckSphereTer(NUVEC *position, float radius);
int HitPoly(float primary_start, float primary_end, float secondary_start, float secondary_end, TERRAIN_POLYGON_INFO *surface);
int HitWallSpline();
int HitTerrain();
void FullDeflect(NUVEC *normal, NUVEC *movement, NUVEC *result);
void FullDeflectSmallY(NUVEC *normal, NUVEC *movement, NUVEC *result);
int FullDeflectTest(NUVEC *normal, NUVEC *movement, NUVEC *result);
void NewTerrStoreAnyInfo();
void TerrainMoveImpactData();
void TerrainImpactNorm();
void PlatformConnect(char *track_id, NUVEC *position_delta, NUVEC *movement_delta, int platform_index);
void TerrainImpact(NUVEC *position, NUVEC *movement, u8 *hit_flags);
int TerrainImpactPlatform(unsigned char *hit_flags);
int TerrainPlatformMoveCheck(NUVEC *position, NUVEC *normal, int platform_index, int resolve_impact, int keep_embedded_disabled);
int TerrainPlatformEmbedded(NUVEC *movement_delta);
void StorePlatImpact();
int ShadowInfo(void);
int ShadowRoofInfo(void);
void NewTerrPlatformsOff(void);
int NewShadowOnPlatform(void);
void TerrainSideClamp(NUVEC *axis, NUVEC *position);
int TerrShapeSideStep(NUVEC *, NUVEC *, u8 *);
int FindPlatInst(int instance);
void PlatInstBounce(int index, float impulse, float spring, float damping);

void TerrainSetImpactData(void *records, int *count, int max_records) {
    TerImpactData = records;
    TerImpactDataCount = count;
    *count = 0;
    TerImpactDataMax = max_records;
}

void TerrainSetPlatConnectTol(float tolerance) {
    TerConTol = tolerance;
}

void TerrainSetWallDeflectYScale(float scale) {
    TerrWallDeflectYScale = scale;
}

int ReadTerrain(unsigned char *base_path, int first_group, i16 **buffer, TERRSET *terrain) {
    char path[100];
    TERRAIN_FILE_CHUNK *chunk;
    int i;
    int group_count;
    int first;
    int j;
    int count;
    TERRAIN_SPATIAL_NODE *node;
    float min_x;
    float max_x;
    float min_z;
    float max_z;

    TerrainCrashData = NULL;
    strcpy(path, (char *)base_path);
    strcat(path, ".ter");
    i = NuFileLoadBuffer(path, *buffer, 0x7fffffff);
    if (i == 0) {
        return -1;
    }

    chunk = (TERRAIN_FILE_CHUNK *)((unsigned char *)*buffer + 2 * *(unsigned int *)*buffer);
    *buffer += 2;
    group_count = 0;
    terrain->file_version = chunk->version;
    terrain->spatial_nodes = NULL;
    for (i = 0; i < chunk->chunk_count; ++i) {
        switch (chunk[i].chunk_type) {
            case TERRAIN_CHUNK_GROUP_PRIMARY:
            case TERRAIN_CHUNK_GROUP_SECONDARY:
                terrain->groups[first_group].group_info = chunk[i].group_info;
                terrain->groups[first_group].chunk_type = chunk[i].chunk_type;
                terrain->groups[first_group].scene_index = chunk[i].scene_index;
                terrain->groups[first_group].origin.x = chunk[i].origin.x;
                terrain->groups[first_group].origin.y = chunk[i].origin.y;
                terrain->groups[first_group].origin.z = chunk[i].origin.z;
                terrain->groups[first_group].data = (TERRAIN_SKIN_STREAM *)*buffer;
                terrain->groups[first_group].platform_flags = chunk[i].platform_flags;
                ++group_count;
                ++first_group;
                break;
            case TERRAIN_CHUNK_SPATIAL_INDEX:
                if (*(unsigned int *)*buffer == 0x12345678) {
                    *(TERRAIN_SPATIAL_NODE **)*buffer = terrain->spatial_nodes;
                    terrain->spatial_nodes = (TERRAIN_SPATIAL_NODE *)(*buffer + 2);
                    --terrain->spatial_nodes->point_count;
                }
                break;
            case TERRAIN_CHUNK_CRASH_DATA:
                TerrainCrashData = (unsigned char *)*buffer;
                break;
        }
        *buffer += chunk[i].data_word_count;
    }

    /* Every block covers sixteen terrain cells, so seventeen boundary points. The X and Z bounds of
     * the block go into the unused Y of its first four points. */
    for (node = terrain->spatial_nodes; node != NULL;
         node = ((TERRAIN_SPATIAL_CHUNK *)((char *)node - offsetof(TERRAIN_SPATIAL_CHUNK, node)))->previous) {
        for (first = 0; first < node->point_count; first += 16) {
            if (node->points[first].y == 2147483648.0f) {
                continue;
            }
            if (first + 15 < node->point_count) {
                min_x = max_x = node->points[first].x;
                min_z = max_z = node->points[first].z;
                for (j = first + 1; j <= first + 16; ++j) {
                    if (node->points[j].x < min_x) {
                        min_x = node->points[j].x;
                    }
                    if (node->points[j].x > max_x) {
                        max_x = node->points[j].x;
                    }
                    if (node->points[j].z < min_z) {
                        min_z = node->points[j].z;
                    }
                    if (node->points[j].z > max_z) {
                        max_z = node->points[j].z;
                    }
                }
                node->points[first].y = min_x;
                node->points[first + 1].y = max_x;
                node->points[first + 2].y = min_z;
                node->points[first + 3].y = max_z;
            } else {
                node->points[first].y = 2147483648.0f;
            }
        }
    }
    return group_count;
}

void *TerrainInitEx(int level_num, void *buf, void *buf_end, int options, char *path, void *gscn, int scene_id, int max_group_indices,
                    int max_groups, int max_platforms) {
    TERRAIN_SKIN_STREAM *batch;
    TERRAIN_GROUP *extent_group;
    TERRAIN_GROUP *primary_group;
    TERRAIN_GROUP *cell_group;
    TERRAIN_GROUP *platform_group;
    int i;
    int platform_index;
    int cell_index;
    int object_index;
    NUGSCN *scene;
    unsigned int scratch;
    i16 *group_cells;
    float *group_min_x;
    float *group_max_x;
    float *group_min_z;
    float *group_max_z;
    TERRSET *terrain;
    TERRAIN_GROUP *group;
    float min_x;
    float min_y;
    float min_z;
    float max_x;
    float max_y;
    float max_z;
    float radius_squared;
    float length_squared;
    int x_distance;
    int x_cell;
    int z_distance;
    int z_cell;
    int platform_count;
    int scene_object_index;
    NUSPECIALOBJECT *candidate;
    int found;
    VARIPTR *cursor;
    VARIPTR saved_cursor;

    cursor = (VARIPTR *)buf;
    saved_cursor = *cursor;
    scene = (NUGSCN *)gscn;

    scratch = ((unsigned int)(buf_end)) & ~((unsigned int)(1));
    scratch -= max_groups * sizeof(i16);
    group_cells = (i16 *)(scratch);

    scratch &= ~((unsigned int)(3));
    scratch -= max_groups * sizeof(float);
    group_min_x = (float *)(scratch);
    scratch -= max_groups * sizeof(float);
    group_max_x = (float *)(scratch);
    scratch -= max_groups * sizeof(float);
    group_min_z = (float *)(scratch);
    scratch -= max_groups * sizeof(float);
    group_max_z = (float *)(scratch);

    if (ScaleTerrainT1 == NULL) {
        ScaleTerrainT1 = (TERRAIN_POLYGON_INFO *)NuMemAllocFn(0xc800, ".\\gamelib\\terrain.c", 1879);
    }
    if (ScaleTerrainT2 == NULL) {
        ScaleTerrainT2 = NuMemAllocFn(0xc800, ".\\gamelib\\terrain.c", 1881);
    }
    if (TempScanStack == NULL) {
        TempScanStack = NuMemAllocFn(0x2000, ".\\gamelib\\terrain.c", 1883);
    }
    if (WallSplList == NULL) {
        WallSplList = (TERRAIN_WALL_POINT *)NuMemAllocFn(0x600, ".\\gamelib\\terrain.c", 1885);
    }

    terrain = (TERRSET *)(cursor->s8);
    cursor->s8 += sizeof(TERRSET);
    terrain->max_group_indices = max_group_indices;
    terrain->max_platforms = max_platforms;
    terrain->max_groups = max_groups;

    terrain->groups = (TERRAIN_GROUP *)(cursor->s8);
    cursor->s8 += (terrain->max_groups + 0x80) * sizeof(TERRAIN_GROUP) / 2 * 2;
    terrain->group_indices = (i16 *)(cursor->s8);
    cursor->s8 += max_group_indices * sizeof(i16) / 2 * 2;
    terrain->platforms = (TERRAIN_PLATFORM *)(cursor->s8);
    cursor->s8 += terrain->max_platforms * sizeof(TERRAIN_PLATFORM) / 2 * 2;

    for (i = 0; i < TERRAIN_INDEX_LEVEL_COUNT; ++i) {
        terrain->index_levels[i].cache_age = 0;
        terrain->index_levels[i].scan_words[0].shape = NULL;
    }

    memset(terrain->groups, 0, terrain->max_groups * sizeof(TERRAIN_GROUP));
    group = terrain->groups;
    for (i = 0; i < terrain->max_groups; ++i, ++group) {
        group->chunk_type = -1;
    }

    /* The platform cell directly follows the 256 grid cells. */
    for (i = 0; i < TERRAIN_CELL_RECORD_COUNT; ++i) {
        terrain->cells[i].group_count = 0;
    }

    for (platform_index = 0; platform_index < terrain->max_platforms; ++platform_index) {
        terrain->platforms[platform_index].scene_object = NULL;
        terrain->platforms[platform_index].motion_status = 0;
        terrain->platforms[platform_index].bounce_impulse = 0;
        terrain->platforms[platform_index].bounce_offset = 0;
        terrain->platforms[platform_index].bounce_velocity = 0;
        terrain->platforms[platform_index].bounce_damping = 0;
        terrain->platforms[platform_index].bounce_spring = 0;
        terrain->platforms[platform_index].flags &= ~TERRAIN_PLATFORM_FLAG_DISPLAY_LIST_BACKED;
    }

    for (i = 0; i < TERRAIN_TRACK_SLOT_COUNT; ++i) {
        terrain->track_slots[i].id = NULL;
        terrain->track_slots[i].wall_contact_state = TERRAIN_TRACK_CONTACT_NONE;
    }

    terrain->user_data = NULL;
    terrain->active_platform_count = 0;
    terrain->removed_platform_count = 0;

    terraincnt = 0;
    curSphereter = 0;
    platinrange = 0;
    platform_count = 0;
    ShadPoly = 0;
    TerrPoly = 0;
    TerrWallInfo = 0;
    PlatImpactId = -1;

    terrain->group_count = (i16)ReadTerrain(((unsigned char *)(path)), 0, ((i16 **)(cursor)), terrain);
    if (terrain->group_count < 0) {
        *cursor = saved_cursor;
        return NULL;
    }

    terrain->minimum_height = INT_MAX;

    group = terrain->groups;
    for (i = 0; i < terrain->group_count; ++i, ++group) {
        if (group->chunk_type != TERRAIN_CHUNK_GROUP_PRIMARY && group->chunk_type != TERRAIN_CHUNK_GROUP_SECONDARY) {
            continue;
        }

        radius_squared = 0.0f;
        min_x = 200000000.0f;
        min_y = 200000000.0f;
        min_z = 200000000.0f;
        max_x = -200000000.0f;
        max_y = -200000000.0f;
        max_z = -200000000.0f;

        batch = group->data;
        while (batch->header.kind >= 0) {
            int shape_index = batch->header.count;
            TERRAIN_POLYGON_INFO *shape = batch->polygons;
            for (; shape_index > 0; --shape_index, ++shape) {
                if (TERRAIN_IS_NAN(shape->normals[0].x) || TERRAIN_IS_NAN(shape->normals[0].y) || TERRAIN_IS_NAN(shape->normals[0].z)) {
                    shape->normals[0].x = 0.0f;
                    shape->normals[0].y = 1.0f;
                    shape->normals[0].z = 0.0f;
                }
                if (TERRAIN_IS_NAN(shape->normals[1].x) || TERRAIN_IS_NAN(shape->normals[1].y) || TERRAIN_IS_NAN(shape->normals[1].z)) {
                    shape->normals[1].x = 0.0f;
                    shape->normals[1].y = 1.0f;
                    shape->normals[1].z = 0.0f;
                }

                if (shape->material[1] > 0xef) {
                    shape->normal_flags |= (shape->material[1] - 0xef) * 4;
                    shape->material[1] = 0;
                }

                if (shape->material[0] == 0xff) {
                    shape->material[0] = shape->material[1];
                    shape->material[1] = 0;
                    shape->flags |= TERRAIN_SHAPE_FLAG_MATERIAL_ALIAS;
                } else if (shape->material[0] & 0x80) {
                    shape->flags |= TERRAIN_SHAPE_FLAG_MATERIAL_HIGH_BIT;
                    shape->material[0] &= 0x7f;
                }

                if (terrain->file_version == 0) {
                    shape->normal_flags &=
                        (unsigned char)(~(TERRAIN_SHAPE_NORMAL_FLAG_FIRST_STEEP | TERRAIN_SHAPE_NORMAL_FLAG_SECOND_STEEP));
                    if (shape->normals[0].y <= 0.707f) {
                        shape->normal_flags |= TERRAIN_SHAPE_NORMAL_FLAG_FIRST_STEEP;
                    }
                    if (shape->normals[1].y <= 0.707f) {
                        shape->normal_flags |= TERRAIN_SHAPE_NORMAL_FLAG_SECOND_STEEP;
                    }
                }

                if (shape->min_x < min_x) {
                    min_x = shape->min_x;
                }
                if (shape->min_y < min_y) {
                    min_y = shape->min_y;
                }
                if (shape->min_z < min_z) {
                    min_z = shape->min_z;
                }
                if (shape->max_x > max_x) {
                    max_x = shape->max_x;
                }
                if (shape->max_y > max_y) {
                    max_y = shape->max_y;
                }
                if (shape->max_z > max_z) {
                    max_z = shape->max_z;
                }

                if (shape->vertices[0].y + group->origin.y < terrain->minimum_height) {
                    terrain->minimum_height = (int)(shape->vertices[0].y + group->origin.y);
                }
                if (shape->vertices[1].y + group->origin.y < terrain->minimum_height) {
                    terrain->minimum_height = (int)(shape->vertices[1].y + group->origin.y);
                }
                if (shape->vertices[2].y + group->origin.y < terrain->minimum_height) {
                    terrain->minimum_height = (int)(shape->vertices[2].y + group->origin.y);
                }
                if (shape->vertices[3].y + group->origin.y < terrain->minimum_height) {
                    terrain->minimum_height = (int)(shape->vertices[3].y + group->origin.y);
                }
                length_squared = shape->vertices[0].x * shape->vertices[0].x + shape->vertices[0].y * shape->vertices[0].y +
                                 shape->vertices[0].z * shape->vertices[0].z;
                if (radius_squared < length_squared) {
                    radius_squared = length_squared;
                }
                length_squared = shape->vertices[1].x * shape->vertices[1].x + shape->vertices[1].y * shape->vertices[1].y +
                                 shape->vertices[1].z * shape->vertices[1].z;
                if (radius_squared < length_squared) {
                    radius_squared = length_squared;
                }
                length_squared = shape->vertices[2].x * shape->vertices[2].x + shape->vertices[2].y * shape->vertices[2].y +
                                 shape->vertices[2].z * shape->vertices[2].z;
                if (radius_squared < length_squared) {
                    radius_squared = length_squared;
                }
                length_squared = shape->vertices[3].x * shape->vertices[3].x + shape->vertices[3].y * shape->vertices[3].y +
                                 shape->vertices[3].z * shape->vertices[3].z;
                if (radius_squared < length_squared) {
                    radius_squared = length_squared;
                }
            }

            batch = (TERRAIN_SKIN_STREAM *)shape;
        }

        group->radius = NuFsqrt(radius_squared);
        if (group->chunk_type == TERRAIN_CHUNK_GROUP_SECONDARY) {
            group->bounds_min.x = min_x;
            group->bounds_min.y = min_y;
            group->bounds_min.z = min_z;
            group->bounds_max.x = max_x;
            group->bounds_max.y = max_y;
            group->bounds_max.z = max_z;
        } else {
            group->bounds_min.x = group->origin.x + min_x;
            group->bounds_min.y = group->origin.y + min_y;
            group->bounds_min.z = group->origin.z + min_z;
            group->bounds_max.x = group->origin.x + max_x;
            group->bounds_max.y = group->origin.y + max_y;
            group->bounds_max.z = group->origin.z + max_z;
        }
        ++terraincnt;
    }

    min_x = 200000000.0f;
    min_z = 200000000.0f;
    max_x = -200000000.0f;
    max_z = -200000000.0f;

    extent_group = terrain->groups;
    for (i = 0; i < terrain->group_count; ++i, ++extent_group) {
        if (extent_group->chunk_type != TERRAIN_CHUNK_GROUP_PRIMARY) {
            continue;
        }

        batch = extent_group->data;
        while (batch->header.kind >= 0) {
            int shape_index = batch->header.count;
            if (batch->header.min_x + extent_group->origin.x < min_x) {
                min_x = batch->header.min_x + extent_group->origin.x;
            }
            if (batch->header.max_x + extent_group->origin.x > max_x) {
                max_x = batch->header.max_x + extent_group->origin.x;
            }
            if (batch->header.min_z + extent_group->origin.z < min_z) {
                min_z = batch->header.min_z + extent_group->origin.z;
            }
            if (batch->header.max_z + extent_group->origin.z > max_z) {
                max_z = batch->header.max_z + extent_group->origin.z;
            }

            batch = (TERRAIN_SKIN_STREAM *)(batch->polygons + shape_index);
        }
    }

    terrain->group_index_count = 0;
    primary_group = terrain->groups;
    for (i = 0; i < terrain->group_count; ++primary_group, ++i) {
        if (primary_group->chunk_type != TERRAIN_CHUNK_GROUP_PRIMARY) {
            continue;
        }

        batch = primary_group->data;
        group_min_x[i] = 200000000.0f;
        group_min_z[i] = 200000000.0f;
        group_max_x[i] = -200000000.0f;
        group_max_z[i] = -200000000.0f;
        while (batch->header.kind >= 0) {
            int shape_index = batch->header.count;
            if (batch->header.min_x + primary_group->origin.x < group_min_x[i]) {
                group_min_x[i] = batch->header.min_x + primary_group->origin.x;
            }
            if (batch->header.max_x + primary_group->origin.x > group_max_x[i]) {
                group_max_x[i] = batch->header.max_x + primary_group->origin.x;
            }
            if (batch->header.min_z + primary_group->origin.z < group_min_z[i]) {
                group_min_z[i] = batch->header.min_z + primary_group->origin.z;
            }
            if (batch->header.max_z + primary_group->origin.z > group_max_z[i]) {
                group_max_z[i] = batch->header.max_z + primary_group->origin.z;
            }

            batch = (TERRAIN_SKIN_STREAM *)(batch->polygons + shape_index);
        }

        x_distance = (int)((group_max_x[i] + group_min_x[i]) * 0.5f - min_x);
        x_cell = (int)((float)(x_distance * TERRAIN_GRID_WIDTH) / (max_x - min_x));
        if (x_cell < 0) {
            x_cell = 0;
        } else if (x_cell > TERRAIN_GRID_WIDTH - 1) {
            x_cell = TERRAIN_GRID_WIDTH - 1;
        }

        z_distance = (int)((group_max_z[i] + group_min_z[i]) * 0.5f - min_z);
        z_cell = (int)((float)(z_distance * TERRAIN_GRID_WIDTH) / (max_z - min_z));
        if (z_cell < 0) {
            z_cell = 0;
        } else if (z_cell > TERRAIN_GRID_WIDTH - 1) {
            z_cell = TERRAIN_GRID_WIDTH - 1;
        }

        group_cells[i] = (i16)(z_cell * TERRAIN_GRID_WIDTH + x_cell);
    }

    terrain->used_cell_count = 0;
    for (cell_index = 0; cell_index < TERRAIN_GRID_CELL_COUNT; ++cell_index) {
        terrain->cells[terrain->used_cell_count].first_group = (i16)(terrain->group_index_count);
        min_x = 200000000.0f;
        min_z = 200000000.0f;
        max_x = -200000000.0f;
        max_z = -200000000.0f;
        cell_group = terrain->groups;
        for (i = 0; i < terrain->group_count; ++cell_group, ++i) {
            if (group_cells[i] != cell_index || cell_group->chunk_type != TERRAIN_CHUNK_GROUP_PRIMARY) {
                continue;
            }

            if (group_min_x[i] < min_x) {
                min_x = group_min_x[i];
            }
            if (group_min_z[i] < min_z) {
                min_z = group_min_z[i];
            }
            if (group_max_x[i] > max_x) {
                max_x = group_max_x[i];
            }
            if (group_max_z[i] > max_z) {
                max_z = group_max_z[i];
            }

            ++terrain->cells[terrain->used_cell_count].group_count;
            terrain->group_indices[terrain->group_index_count] = (i16)i;
            ++terrain->group_index_count;
        }

        if (terrain->cells[terrain->used_cell_count].group_count != 0) {
            terrain->cells[terrain->used_cell_count].min_x = min_x;
            terrain->cells[terrain->used_cell_count].min_z = min_z;
            terrain->cells[terrain->used_cell_count].max_x = max_x;
            terrain->cells[terrain->used_cell_count].max_z = max_z;
            ++terrain->used_cell_count;
        }
    }

    terrain->platform_cell.first_group = (u16)(terrain->group_index_count);

    platform_group = terrain->groups;
    for (i = 0; i < terrain->group_count; ++i, ++platform_group) {
        if (platform_group->chunk_type != TERRAIN_CHUNK_GROUP_SECONDARY) {
            continue;
        }
        if (platform_count < terrain->max_platforms) {
            debug_index = platform_group->scene_index;
            if (scene != NULL && scene->numinstanceixs) {
                debug_index = scene->instanceixs[(u16)debug_index];
            }
            scene_object_index = (u16)debug_index;
            platform_group->scene_index = (u16)(platform_count);
            if (scene != NULL) {
                if (scene->display_list != NULL) {
                    terrain->group_indices[terrain->group_index_count] = (i16)i;
                    ++terrain->group_index_count;
                    ++terrain->platform_cell.group_count;

                    terrain->platforms[platform_group->scene_index].rotating = platform_group->platform_flags;
                    terrain->platforms[platform_group->scene_index].scene_object_index = scene_object_index;
                    terrain->platforms[platform_group->scene_index].terrain_group_index = (i16)i;
                    terrain->platforms[platform_group->scene_index].flags &= ~TERRAIN_PLATFORM_FLAG_DISPLAY_LIST_BACKED;

                    found = 0;
                    for (object_index = 0; object_index < scene->display_list->nspecials; ++object_index) {
                        candidate = &scene->display_list->specials[object_index];
                        if (candidate->instance_ix == scene_object_index) {
                            found = 1;
                            if (candidate->anim != (NUINSTANIM *)-1 && candidate->anim != NULL) {
                                terrain->platforms[platform_group->scene_index].scene_object = (NUMTX *)candidate->anim;
                            } else {
                                terrain->platforms[platform_group->scene_index].scene_object = (NUMTX *)&candidate->draw_mtx;
                            }
                            break;
                        }
                    }
                    if (found) {
                        terrain->platforms[platform_group->scene_index].instance_flags =
                            (unsigned int *)&scene->display_list->specials[object_index].flags;
                        terrain->platforms[platform_group->scene_index].flags |= TERRAIN_PLATFORM_FLAG_DISPLAY_LIST_BACKED;
                        ++platform_count;
                    } else {
                        platform_group->chunk_type = -1;
                    }
                } else if (scene_object_index < scene->numinstance) {
                    terrain->group_indices[terrain->group_index_count] = (i16)i;
                    ++terrain->group_index_count;
                    ++terrain->platform_cell.group_count;

                    terrain->platforms[platform_group->scene_index].rotating = platform_group->platform_flags;
                    terrain->platforms[platform_group->scene_index].scene_object_index = scene_object_index;
                    terrain->platforms[platform_group->scene_index].terrain_group_index = (i16)i;
                    terrain->platforms[platform_group->scene_index].flags &= ~TERRAIN_PLATFORM_FLAG_DISPLAY_LIST_BACKED;

                    if (scene->instances[scene_object_index].anim != NULL) {
                        terrain->platforms[platform_group->scene_index].scene_object = (NUMTX *)scene->instances[scene_object_index].anim;
                    } else {
                        terrain->platforms[platform_group->scene_index].scene_object = (NUMTX *)&scene->instances[scene_object_index];
                    }
                    terrain->platforms[platform_group->scene_index].instance_flags =
                        (unsigned int *)&scene->instances[scene_object_index].flags;
                    ++platform_count;
                } else {
                    platform_group->chunk_type = -1;
                }
            } else {
                platform_group->chunk_type = -1;
            }
        } else {
            platform_group->chunk_type = -1;
        }
    }

    TerrFlush();
    return saved_cursor.voidptr;
}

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

void TerrainSetCur(void *terrain) {
    CurrentTerrain = (TERRAIN_SET *)terrain;
}

void TerrSetPlatScanDist(float distance) {
    TerrPlatScanDist = distance;
}

void TerrainPlatformNewUpdate(void) {
    int i;
    float corner;
    float force;
    float min_x;
    float min_z;
    float max_x;
    float max_z;
    i16 *indices;
    if (CurrentTerrain != NULL) {
        for (i = 0; i < 64; ++i) {
            if (CurrentTerrain->track_slots[i].id != NULL) {
                if (CurrentTerrain->track_slots[i].platform_contact_state > 0) {
                    --CurrentTerrain->track_slots[i].platform_contact_state;
                }
                if (CurrentTerrain->track_slots[i].wall_contact_state > 0) {
                    --CurrentTerrain->track_slots[i].wall_contact_state;
                }
            }
        }
        for (i = 0; i < 16; ++i) {
            if (CurrentTerrain->index_levels[i].cache_age > 0) {
                --CurrentTerrain->index_levels[i].cache_age;
            }
        }
    }
    for (i = 0; i < PlatCodeCallback; ++i) {
        PlatCallback[i].function(PlatCallback[i].argument);
    }
    PlatCodeCallback = 0;
    cntrots = 0;
    if (CurrentTerrain == NULL) {
        return;
    }
    min_x = (-global_camera.mtx._00 * 0.25f - global_camera.mtx._20 * 0.25f) * TerrPlatScanDist;
    max_x = (-global_camera.mtx._00 * 0.25f - global_camera.mtx._20 * 0.25f) * TerrPlatScanDist;
    min_z = (-global_camera.mtx._02 * 0.25f - global_camera.mtx._22 * 0.25f) * TerrPlatScanDist;
    max_z = (-global_camera.mtx._02 * 0.25f - global_camera.mtx._22 * 0.25f) * TerrPlatScanDist;
    corner = (global_camera.mtx._20 - global_camera.mtx._00 * 0.35f) * TerrPlatScanDist;
    if (corner < min_x) {
        min_x = corner;
    }
    if (corner > max_x) {
        max_x = corner;
    }
    corner = (global_camera.mtx._22 - global_camera.mtx._02 * 0.35f) * TerrPlatScanDist;
    if (corner < min_z) {
        min_z = corner;
    }
    if (corner > max_z) {
        max_z = corner;
    }
    corner = (global_camera.mtx._20 + global_camera.mtx._00 * 0.35f) * TerrPlatScanDist;
    if (corner < min_x) {
        min_x = corner;
    }
    if (corner > max_x) {
        max_x = corner;
    }
    corner = (global_camera.mtx._22 + global_camera.mtx._02 * 0.35f) * TerrPlatScanDist;
    if (corner < min_z) {
        min_z = corner;
    }
    if (corner > max_z) {
        max_z = corner;
    }
    corner = (global_camera.mtx._00 * 0.25f - global_camera.mtx._20 * 0.25f) * TerrPlatScanDist;
    if (corner < min_x) {
        min_x = corner;
    }
    if (corner > max_x) {
        max_x = corner;
    }
    corner = (global_camera.mtx._02 * 0.25f - global_camera.mtx._22 * 0.25f) * TerrPlatScanDist;
    if (corner < min_z) {
        min_z = corner;
    }
    if (corner > max_z) {
        max_z = corner;
    }
    min_x += global_camera.mtx._30 - 1.0f;
    max_x += global_camera.mtx._30 + 1.0f;
    min_z += global_camera.mtx._32 - 1.0f;
    max_z += global_camera.mtx._32 + 1.0f;
    CurrentTerrain->platform_query_min_x = min_x;
    CurrentTerrain->platform_query_max_x = max_x;
    CurrentTerrain->platform_query_min_z = min_z;
    CurrentTerrain->platform_query_max_z = max_z;
    CurrentTerrain->active_platform_count = 0;
    indices = &CurrentTerrain->group_indices[CurrentTerrain->platform_cell.first_group];
    for (i = 0; i < CurrentTerrain->platform_cell.group_count; ++i, ++indices) {
        TERRAIN_GROUP *group = &CurrentTerrain->groups[*indices];
        int index = group->scene_index;
        int visible = 1;
        if (CurrentTerrain->platforms[index].instance_flags != NULL) {
            if (CurrentTerrain->platforms[index].display_list_backed) {
                visible = *CurrentTerrain->platforms[index].instance_flags & 2;
            } else if ((*CurrentTerrain->platforms[index].instance_flags & 1) == 0) {
                visible = 0;
            }
        }
        if (visible != 0 && group->chunk_type != 0) {
            if (CurrentTerrain->platforms[index].scene_object != NULL) {
                if (CurrentTerrain->platforms[index].bounce_frames != 0) {
                    if (CurrentTerrain->platforms[index].bounce_frames > 124) {
                        CurrentTerrain->platforms[index].bounce_velocity +=
                            CurrentTerrain->platforms[index].bounce_impulse -
                            CurrentTerrain->platforms[index].bounce_damping * CurrentTerrain->platforms[index].bounce_velocity;
                    } else {
                        CurrentTerrain->platforms[index].bounce_velocity =
                            (1.0f - CurrentTerrain->platforms[index].bounce_damping) * CurrentTerrain->platforms[index].bounce_velocity;
                    }
                    force = -CurrentTerrain->platforms[index].bounce_offset;
                    force *= NuFabs(CurrentTerrain->platforms[index].bounce_offset);
                    CurrentTerrain->platforms[index].bounce_velocity +=
                        force * CurrentTerrain->platforms[index].bounce_spring * 0.5f -
                        CurrentTerrain->platforms[index].bounce_offset * CurrentTerrain->platforms[index].bounce_spring;
                    CurrentTerrain->platforms[index].bounce_offset += CurrentTerrain->platforms[index].bounce_velocity;
                    --CurrentTerrain->platforms[index].bounce_frames;
                    CurrentTerrain->platforms[index].scene_object->_31 += CurrentTerrain->platforms[index].bounce_offset;
                }
                group->origin.x = CurrentTerrain->platforms[index].scene_object->_30;
                group->origin.y = CurrentTerrain->platforms[index].scene_object->_31;
                group->origin.z = CurrentTerrain->platforms[index].scene_object->_32;
            }
            if (CurrentTerrain->platforms[index].collided) {
                CurrentTerrain->platforms[index].bounce_frames = 128;
            }
            CurrentTerrain->platforms[index].collided = 0;
            CurrentTerrain->platforms[index].motion_status = 0;
            if (CurrentTerrain->platforms[index].rotating) {
                if (!(group->origin.x - group->radius > max_x || group->radius + group->origin.x < min_x ||
                      group->origin.z - group->radius > max_z || group->origin.z + group->radius < min_z)) {
                    if (CurrentTerrain->active_platform_count < 96) {
                        CurrentTerrain->active_platform_groups[CurrentTerrain->active_platform_count] = *indices;
                        ++CurrentTerrain->active_platform_count;
                    }
                }
            } else {
                if (!(group->bounds_min.x + group->origin.x > max_x || group->bounds_max.x + group->origin.x < min_x ||
                      group->bounds_min.z + group->origin.z > max_z || group->bounds_max.z + group->origin.z < min_z)) {
                    if (CurrentTerrain->active_platform_count < 96) {
                        CurrentTerrain->active_platform_groups[CurrentTerrain->active_platform_count] = *indices;
                        ++CurrentTerrain->active_platform_count;
                    }
                }
            }
        }
    }
}

NUVEC TerCrossProduct(NUVEC *a, NUVEC *b) {
    NUVEC result;
    result.x = a->y * b->z - a->z * b->y;
    result.y = -(b->z * a->x) + a->z * b->x;
    result.z = a->x * b->y - b->x * a->y;
    return result;
}

NUVEC TerrainSkin(TERRAIN_SKIN_INFO *info, NUVEC *position, float weight, int mode) {
    NUVEC4 points[2];
    NUMTX matrix;
    NUVEC result;
    switch (mode) {
        default:
            if (weight < 0.0f) {
                weight = position->z / info->scale;
                if (weight < 0.0f) {
                    weight = 0.0f;
                }
            }
            if (weight > 1.0f) {
                weight = 1.0f;
            }
            points[0].x = points[1].x = position->x;
            points[0].y = points[1].y = position->y;
            if (info->sample_rows != NULL) {
                weight = (int)(weight * 8.0f + 0.5f) / 8.0f;
            } else {
                weight = (int)(weight * 10.0f + 0.5f) / 10.0f;
            }
            points[0].z = points[1].z = position->z - info->scale * weight;
            points[0].w = points[1].w = 1.0f;
            if (info->sample_rows != NULL) {
                int sample = (int)(weight * -8.0f);
                matrix._00 = info->sample_rows[0][-sample].x;
                matrix._01 = info->sample_rows[0][-sample].y;
                matrix._02 = info->sample_rows[0][-sample].z;
                matrix._03 = info->sample_rows[0][-sample].w;
                matrix._10 = info->sample_rows[1][-sample].x;
                matrix._11 = info->sample_rows[1][-sample].y;
                matrix._12 = info->sample_rows[1][-sample].z;
                matrix._13 = info->sample_rows[1][-sample].w;
                matrix._20 = info->sample_rows[2][-sample].x;
                matrix._21 = info->sample_rows[2][-sample].y;
                matrix._22 = info->sample_rows[2][-sample].z;
                matrix._23 = info->sample_rows[2][-sample].w;
                matrix._30 = info->sample_rows[3][-sample].x;
                matrix._31 = info->sample_rows[3][-sample].y;
                matrix._32 = info->sample_rows[3][-sample].z;
                matrix._33 = info->sample_rows[3][-sample].w;
                NuVec4MtxTransformH(points, points, &matrix);
            } else {
                matrix._00 = (weight * info->blend->end_matrix._00 + info->matrix->_00 * (1.0f - weight)) *
                             (NU_SIN_LUT_F(weight * 32768.0f) * info->blend->row_amplitude.x + 1.0f);
                matrix._01 = (weight * info->blend->end_matrix._01 + info->matrix->_01 * (1.0f - weight)) *
                             (NU_SIN_LUT_F(weight * 32768.0f) * info->blend->row_amplitude.x + 1.0f);
                matrix._02 = (weight * info->blend->end_matrix._02 + info->matrix->_02 * (1.0f - weight)) *
                             (NU_SIN_LUT_F(weight * 32768.0f) * info->blend->row_amplitude.x + 1.0f);
                matrix._03 = (weight * info->blend->end_matrix._03 + info->matrix->_03 * (1.0f - weight)) *
                             (NU_SIN_LUT_F(weight * 32768.0f) * info->blend->row_amplitude.x + 1.0f);
                matrix._10 = (weight * info->blend->end_matrix._10 + info->matrix->_10 * (1.0f - weight)) *
                             (NU_SIN_LUT_F(weight * 32768.0f) * info->blend->row_amplitude.y + 1.0f);
                matrix._11 = (weight * info->blend->end_matrix._11 + info->matrix->_11 * (1.0f - weight)) *
                             (NU_SIN_LUT_F(weight * 32768.0f) * info->blend->row_amplitude.y + 1.0f);
                matrix._12 = (weight * info->blend->end_matrix._12 + info->matrix->_12 * (1.0f - weight)) *
                             (NU_SIN_LUT_F(weight * 32768.0f) * info->blend->row_amplitude.y + 1.0f);
                matrix._13 = (weight * info->blend->end_matrix._13 + info->matrix->_13 * (1.0f - weight)) *
                             (NU_SIN_LUT_F(weight * 32768.0f) * info->blend->row_amplitude.y + 1.0f);
                matrix._20 = (weight * info->blend->end_matrix._20 + info->matrix->_20 * (1.0f - weight)) *
                             (NU_SIN_LUT_F(weight * 32768.0f) * info->blend->row_amplitude.z + 1.0f);
                matrix._21 = (weight * info->blend->end_matrix._21 + info->matrix->_21 * (1.0f - weight)) *
                             (NU_SIN_LUT_F(weight * 32768.0f) * info->blend->row_amplitude.z + 1.0f);
                matrix._22 = (weight * info->blend->end_matrix._22 + info->matrix->_22 * (1.0f - weight)) *
                             (NU_SIN_LUT_F(weight * 32768.0f) * info->blend->row_amplitude.z + 1.0f);
                matrix._23 = (weight * info->blend->end_matrix._23 + info->matrix->_23 * (1.0f - weight)) *
                             (NU_SIN_LUT_F(weight * 32768.0f) * info->blend->row_amplitude.z + 1.0f);
                matrix._30 = NU_SIN_LUT_F(weight * 32768.0f) * info->blend->translation_amplitude.x +
                             (weight * info->blend->end_matrix._30 + info->matrix->_30 * (1.0f - weight));
                matrix._31 = NU_SIN_LUT_F(weight * 32768.0f) * info->blend->translation_amplitude.y +
                             (weight * info->blend->end_matrix._31 + info->matrix->_31 * (1.0f - weight));
                matrix._32 = NU_SIN_LUT_F(weight * 32768.0f) * info->blend->translation_amplitude.z +
                             (weight * info->blend->end_matrix._32 + info->matrix->_32 * (1.0f - weight));
                matrix._33 = weight * info->blend->end_matrix._33 + info->matrix->_33 * (1.0f - weight);
                NuVec4MtxTransformH(points, points, &matrix);
            }
            break;
        case 1:
            points[0].x = position->x;
            points[0].y = position->y;
            points[0].z = position->z;
            points[0].w = 1.0f;
            NuVec4MtxTransformH(points, points, info->matrix);
            break;
    }
    result.x = points[0].x;
    result.y = points[0].y;
    result.z = points[0].z;
    return result;
}

/* Valid initialized variable records, vertex_order 0 or 1, and enough output
 * storage for each complete 20-byte header and 100-byte polygon. */
void SkinPlatform(TERRAIN_GROUP *group, TERRAIN_SKIN_STREAM *output, TERRAIN_SKIN_INFO *info) {
    float length;
    float inverse;
    TERRAIN_SKIN_STREAM *input;
    TERRAIN_SKIN_STREAM *cursor;
    TERRAIN_POLYGON_INFO *source;
    TERRAIN_POLYGON_INFO *polygon;
    int count;
    int vertex;
    NUVEC4 edges[4];
    NUVEC min;
    NUVEC max;
    NUVEC pmin;
    NUVEC pmax;
    if (CurrentTerrain == NULL) {
        return;
    }
    if (group->chunk_type != 0 && group->chunk_type != 1) {
        return;
    }
    input = group->data;
    cursor = output;
    while (input->header.kind >= 0) {
        cursor->header.kind = input->header.kind;
        cursor->header.count = input->header.count;
        count = input->header.count;
        source = input->polygons;
        polygon = cursor->polygons;
        min.x = min.y = min.z = 123456789.0f;
        max.x = max.y = max.z = -123456789.0f;
        for (; count > 0; --count) {
            if (source->normals[1].y > 65535.0f) {
                vertex = 2;
            } else {
                vertex = 3;
            }
            *polygon = *source;
            pmin.x = pmin.y = pmin.z = 123456789.0f;
            pmax.x = pmax.y = pmax.z = -123456789.0f;
            for (; vertex >= 0; --vertex) {
                polygon->vertices[vertex] =
                    TerrainSkin(info, &source->vertices[SkinFlipTab[vertex + info->vertex_order * 4]], -1.0f, info->mode);
                polygon->vertices[vertex].x -= info->matrix->_30;
                polygon->vertices[vertex].y -= info->matrix->_31;
                polygon->vertices[vertex].z -= info->matrix->_32;
                if (polygon->vertices[vertex].x < min.x) {
                    min.x = polygon->vertices[vertex].x;
                }
                if (polygon->vertices[vertex].x > max.x) {
                    max.x = polygon->vertices[vertex].x;
                }
                if (polygon->vertices[vertex].y < min.y) {
                    min.y = polygon->vertices[vertex].y;
                }
                if (polygon->vertices[vertex].y > max.y) {
                    max.y = polygon->vertices[vertex].y;
                }
                if (polygon->vertices[vertex].z < min.z) {
                    min.z = polygon->vertices[vertex].z;
                }
                if (polygon->vertices[vertex].z > max.z) {
                    max.z = polygon->vertices[vertex].z;
                }
                if (polygon->vertices[vertex].x < pmin.x) {
                    pmin.x = polygon->vertices[vertex].x;
                }
                if (polygon->vertices[vertex].x > pmax.x) {
                    pmax.x = polygon->vertices[vertex].x;
                }
                if (polygon->vertices[vertex].y < pmin.y) {
                    pmin.y = polygon->vertices[vertex].y;
                }
                if (polygon->vertices[vertex].y > pmax.y) {
                    pmax.y = polygon->vertices[vertex].y;
                }
                if (polygon->vertices[vertex].z < pmin.z) {
                    pmin.z = polygon->vertices[vertex].z;
                }
                if (polygon->vertices[vertex].z > pmax.z) {
                    pmax.z = polygon->vertices[vertex].z;
                }
            }
            polygon->min_x = pmin.x - 0.05f;
            polygon->min_y = pmin.y - 0.05f;
            polygon->min_z = pmin.z - 0.05f;
            polygon->max_x = pmax.x + 0.05f;
            polygon->max_y = pmax.y + 0.05f;
            polygon->max_z = pmax.z + 0.05f;
            if (source->normals[1].y < 65535.0f) {
                edges[0].x = polygon->vertices[1].x - polygon->vertices[3].x;
                edges[0].y = polygon->vertices[1].y - polygon->vertices[3].y;
                edges[0].z = polygon->vertices[1].z - polygon->vertices[3].z;
                edges[1].x = polygon->vertices[2].x - polygon->vertices[3].x;
                edges[1].y = polygon->vertices[2].y - polygon->vertices[3].y;
                edges[1].z = polygon->vertices[2].z - polygon->vertices[3].z;
                polygon->normals[1] = TerCrossProduct((NUVEC *)&edges[0], (NUVEC *)&edges[1]);
                length = NuFsqrt(polygon->normals[1].x * polygon->normals[1].x + polygon->normals[1].y * polygon->normals[1].y +
                                 polygon->normals[1].z * polygon->normals[1].z);
                if (length != 0.0f) {
                    inverse = 1.0f / length;
                } else {
                    inverse = 0.0f;
                }
                polygon->normals[1].x *= inverse;
                polygon->normals[1].y *= inverse;
                polygon->normals[1].z *= inverse;
            }
            edges[0].x = polygon->vertices[2].x - polygon->vertices[0].x;
            edges[0].y = polygon->vertices[2].y - polygon->vertices[0].y;
            edges[0].z = polygon->vertices[2].z - polygon->vertices[0].z;
            edges[1].x = polygon->vertices[1].x - polygon->vertices[0].x;
            edges[1].y = polygon->vertices[1].y - polygon->vertices[0].y;
            edges[1].z = polygon->vertices[1].z - polygon->vertices[0].z;
            polygon->normals[0] = TerCrossProduct((NUVEC *)&edges[0], (NUVEC *)&edges[1]);
            length = NuFsqrt(polygon->normals[0].x * polygon->normals[0].x + polygon->normals[0].y * polygon->normals[0].y +
                             polygon->normals[0].z * polygon->normals[0].z);
            if (length != 0.0f) {
                inverse = 1.0f / length;
            } else {
                inverse = 0.0f;
            }
            polygon->normals[0].x *= inverse;
            polygon->normals[0].y *= inverse;
            polygon->normals[0].z *= inverse;
            ++source;
            ++polygon;
        }
        cursor->header.min_x = min.x - 0.05f;
        cursor->header.max_x = max.x + 0.05f;
        cursor->header.min_z = min.z - 0.05f;
        cursor->header.max_z = max.z + 0.05f;
        input = (TERRAIN_SKIN_STREAM *)source;
        cursor = (TERRAIN_SKIN_STREAM *)polygon;
    }
    cursor->header.kind = -1;
    cursor->header.count = -1;
    group->data = output;
}

void TerrainSkinAllocate(TERRAIN_GROUP *group) {
    int selected;
    int candidate;
    int oldest;
    i16 previous_skin;
    int original_scene_index = group->scene_index;

    if (-1 - original_scene_index >= PlatSkinCnt) {
        return;
    }

    ++TerrainUpadteCnt;
    if (group->data != NULL) {
        selected = PlatSkinInfo[-1 - original_scene_index].pool_slot;
    } else {
        selected = 0;
        if (SkinMemInfo[0].skin_index != -1) {
            oldest = SkinMemInfo[0].last_use;
            for (candidate = selected + 1; candidate < PlatSkinMaxStore; ++candidate) {
                if (SkinMemInfo[candidate].skin_index == -1) {
                    selected = candidate;
                    break;
                }
                if (SkinMemInfo[candidate].last_use < oldest) {
                    oldest = SkinMemInfo[candidate].last_use;
                    selected = candidate;
                }
            }
        }

        previous_skin = SkinMemInfo[selected].skin_index;
        if (previous_skin >= 0) {
            CurrentTerrain->groups[PlatSkinInfo[previous_skin].group_index].data = NULL;
            for (candidate = 0; candidate < 16; ++candidate) {
                CurrentTerrain->index_levels[candidate].cache_age = 0;
            }
        }

        group->data = PlatSkinInfo[-1 - group->scene_index].original_shape;
        PlatSkinInfo[-1 - group->scene_index].pool_slot = (i16)selected;
        SkinMemInfo[selected].skin_index = -1 - group->scene_index;
        SkinPlatform(group, (TERRAIN_SKIN_STREAM *)(PlatSkinMem + PlatSkinMaxSize * selected), &PlatSkinInfo[-(group->scene_index + 1)]);
    }
    SkinMemInfo[selected].last_use = TerrainUpadteCnt;
}

void DerotateMovementVector() {
    TerI->movement_yaw = NuAtan2DA(TerI->movement.x, TerI->movement.z);
    TerI->movement_pitch = NuAtan2DA(-TerI->movement.y, NuFsqrt(TerI->movement.x * TerI->movement.x + TerI->movement.z * TerI->movement.z));
    TerI->movement_length =
        NuFsqrt(TerI->movement.x * TerI->movement.x + TerI->movement.y * TerI->movement.y + TerI->movement.z * TerI->movement.z);
}

void RotateVec(NUVEC *source, NUVEC *destination) {
    float rotated_z = NU_COS_LUT_F(TerI->movement_pitch) * source->z + NU_SIN_LUT_F(TerI->movement_pitch) * source->y;
    destination->y = source->y * NU_COS_LUT_F(TerI->movement_pitch) - NU_SIN_LUT_F(TerI->movement_pitch) * source->z;
    destination->z = NU_COS_LUT_F(TerI->movement_yaw) * rotated_z - NU_SIN_LUT_F(TerI->movement_yaw) * source->x;
    destination->x = NU_COS_LUT_F(TerI->movement_yaw) * source->x + NU_SIN_LUT_F(TerI->movement_yaw) * rotated_z;
}

void DeRotateTerrain(TERRAIN_POLYGON_INFO *surface) {
    float relative_z;
    float relative_x;
    float rotated_z;
    float pitch;
    float sin_pitch;
    float cos_pitch;
    float yaw;
    float sin_yaw;
    float cos_yaw;
    pitch = -TerI->movement_pitch;
    sin_pitch = NU_SIN_LUT_F(pitch);
    cos_pitch = NU_COS_LUT_F(pitch);
    yaw = -TerI->movement_yaw;
    sin_yaw = NU_SIN_LUT_F(yaw);
    cos_yaw = NU_COS_LUT_F(yaw);

    relative_z = surface->vertices[0].z - TerI->local_start.z;
    relative_x = surface->vertices[0].x - TerI->local_start.x;
    rotated_z = relative_z * cos_yaw - relative_x * sin_yaw;
    TerI->transformed_vertices[0].x = relative_z * sin_yaw + relative_x * cos_yaw;
    TerI->transformed_vertices[0].y = (surface->vertices[0].y - TerI->local_start.y) * cos_pitch - rotated_z * sin_pitch;
    TerI->transformed_vertices[0].z = (surface->vertices[0].y - TerI->local_start.y) * sin_pitch + rotated_z * cos_pitch;
    relative_z = surface->vertices[1].z - TerI->local_start.z;
    relative_x = surface->vertices[1].x - TerI->local_start.x;
    rotated_z = relative_z * cos_yaw - relative_x * sin_yaw;
    TerI->transformed_vertices[1].x = relative_z * sin_yaw + relative_x * cos_yaw;
    TerI->transformed_vertices[1].y = (surface->vertices[1].y - TerI->local_start.y) * cos_pitch - rotated_z * sin_pitch;
    TerI->transformed_vertices[1].z = (surface->vertices[1].y - TerI->local_start.y) * sin_pitch + rotated_z * cos_pitch;
    relative_z = surface->vertices[2].z - TerI->local_start.z;
    relative_x = surface->vertices[2].x - TerI->local_start.x;
    rotated_z = relative_z * cos_yaw - relative_x * sin_yaw;
    TerI->transformed_vertices[2].x = relative_z * sin_yaw + relative_x * cos_yaw;
    TerI->transformed_vertices[2].y = (surface->vertices[2].y - TerI->local_start.y) * cos_pitch - rotated_z * sin_pitch;
    TerI->transformed_vertices[2].z = (surface->vertices[2].y - TerI->local_start.y) * sin_pitch + rotated_z * cos_pitch;
    if (surface->normals[1].y < 65536.0f) {
        relative_z = surface->vertices[3].z - TerI->local_start.z;
        relative_x = surface->vertices[3].x - TerI->local_start.x;
        rotated_z = relative_z * cos_yaw - relative_x * sin_yaw;
        TerI->transformed_vertices[3].x = relative_z * sin_yaw + relative_x * cos_yaw;
        TerI->transformed_vertices[3].y = (surface->vertices[3].y - TerI->local_start.y) * cos_pitch - rotated_z * sin_pitch;
        TerI->transformed_vertices[3].z = (surface->vertices[3].y - TerI->local_start.y) * sin_pitch + rotated_z * cos_pitch;
    }
}

void DeRotatePoint(NUVEC *point) {
    float pitch = -TerI->movement_pitch;
    float sin_pitch = NU_SIN_LUT_F(pitch);
    float cos_pitch = NU_COS_LUT_F(pitch);
    float yaw = -TerI->movement_yaw;
    float sin_yaw = NU_SIN_LUT_F(yaw);
    float cos_yaw = NU_COS_LUT_F(yaw);

    float relative_z = point->z - TerI->position.z;
    float relative_x = point->x - TerI->position.x;
    float rotated_z = relative_z * cos_yaw - relative_x * sin_yaw;
    point->x = relative_z * sin_yaw + relative_x * cos_yaw;
    point->z = (TerI->collision_radius + point->y - TerI->position.y) * sin_pitch + rotated_z * cos_pitch;
    point->y = (TerI->collision_radius + point->y - TerI->position.y) * cos_pitch - rotated_z * sin_pitch;
}

short InsideLineF(float point_u, float point_v, float line_start_u, float line_start_v, float line_end_u, float line_end_v) {
    if ((point_u - line_start_u) * (line_end_v - line_start_v) + (point_v - line_start_v) * (line_start_u - line_end_u) < 0.0f) {
        return 0;
    }
    return 1;
}

short InsidePolLines(float point_x, float point_y, float point_z, float edge_a_x, float edge_a_y, float edge_a_z, float edge_b_x,
                     float edge_b_y, float edge_b_z, NUVEC *normal) {
    /* Project onto the plane across the largest component of the normal; the order of the calls
     * keeps the winding of the polygon there. */
    if (NuFabs(normal->y) >= NuFabs(normal->x) && NuFabs(normal->y) >= NuFabs(normal->z)) {
        if (normal->y < 0.0f) {
            if (InsideLineF(point_x, point_z, 0.0f, 0.0f, edge_a_x, edge_a_z) != 0 &&
                InsideLineF(point_x, point_z, edge_b_x, edge_b_z, 0.0f, 0.0f) != 0 &&
                InsideLineF(point_x, point_z, edge_a_x, edge_a_z, edge_b_x, edge_b_z) != 0) {
                return 1;
            }
        } else {
            if (InsideLineF(point_x, point_z, edge_a_x, edge_a_z, 0.0f, 0.0f) != 0 &&
                InsideLineF(point_x, point_z, 0.0f, 0.0f, edge_b_x, edge_b_z) != 0 &&
                InsideLineF(point_x, point_z, edge_b_x, edge_b_z, edge_a_x, edge_a_z) != 0) {
                return 1;
            }
        }
    } else if (NuFabs(normal->x) >= NuFabs(normal->y) && NuFabs(normal->x) >= NuFabs(normal->z)) {
        if (normal->x < 0.0f) {
            if (InsideLineF(point_y, point_z, edge_a_y, edge_a_z, 0.0f, 0.0f) != 0 &&
                InsideLineF(point_y, point_z, 0.0f, 0.0f, edge_b_y, edge_b_z) != 0 &&
                InsideLineF(point_y, point_z, edge_b_y, edge_b_z, edge_a_y, edge_a_z) != 0) {
                return 1;
            }
        } else {
            if (InsideLineF(point_y, point_z, 0.0f, 0.0f, edge_a_y, edge_a_z) != 0 &&
                InsideLineF(point_y, point_z, edge_b_y, edge_b_z, 0.0f, 0.0f) != 0 &&
                InsideLineF(point_y, point_z, edge_a_y, edge_a_z, edge_b_y, edge_b_z) != 0) {
                return 1;
            }
        }
    } else {
        if (normal->z < 0.0f) {
            if (InsideLineF(point_y, point_x, 0.0f, 0.0f, edge_a_y, edge_a_x) != 0 &&
                InsideLineF(point_y, point_x, edge_b_y, edge_b_x, 0.0f, 0.0f) != 0 &&
                InsideLineF(point_y, point_x, edge_a_y, edge_a_x, edge_b_y, edge_b_x) != 0) {
                return 1;
            }
        } else {
            if (InsideLineF(point_y, point_x, edge_a_y, edge_a_x, 0.0f, 0.0f) != 0 &&
                InsideLineF(point_y, point_x, 0.0f, 0.0f, edge_b_y, edge_b_x) != 0 &&
                InsideLineF(point_y, point_x, edge_b_y, edge_b_x, edge_a_y, edge_a_x) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

void ScanTerrIDRemovePlat(int platform_index) {
    int i;

    for (i = 0; i < 64; i++) {
        if (CurrentTerrain->track_slots[i].platform_index == platform_index) {
            CurrentTerrain->track_slots[i].id = NULL;
        }
    }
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

void NewScanRot(NUVEC *position, int terrain_mask) {
    TERRAIN_SCAN_WORD *shapes;
    int visible;
    int transformed_count = 0;
    NUVEC4 *vertices;
    NUVEC saved_position;
    TERRAIN_GROUP *groups;
    int hit_index;
    int group_index;
    int oldest_index;
    int level_index;
    int i;
    TERRAIN_INDEX_LEVEL *cache;
    TERRAIN_SCAN_WORD *group_header;
    TERRAIN_SCAN_WORD *cursor;
    TERRAIN_SCAN_WORD *limit;
    int shape_count;
    int count;
    float min_x;
    float max_x;
    float min_z;
    float max_z;
    i16 *indices;
    TERRAIN_GROUP *group;
    TERRAIN_POLYGON_INFO *shape;
    TERRAIN_SKIN_STREAM *batch;
    float local_min_x;
    float local_max_x;
    float local_min_z;
    float local_max_z;

    vertices = (NUVEC4 *)(((unsigned int)NuScratchAlloc32(0xd0) + 31) & ~(unsigned int)15);
    saved_position = *position;
    hit_index = -1;
    oldest_index = -1;
    /* i is the age of the oldest level during the search and counts the loops below. */
    i = 0x7fffffff;
    for (level_index = 0; level_index < 16; ++level_index) {
        if (CurrentTerrain->index_levels[level_index].cache_age > 0) {
            if (saved_position.x + 1.0f - CurrentTerrain->index_levels[level_index].center_x > 0.0f &&
                saved_position.x + 1.0f - CurrentTerrain->index_levels[level_index].center_x < 2.0f) {
                if (saved_position.z + 1.0f - CurrentTerrain->index_levels[level_index].center_z > 0.0f &&
                    saved_position.z + 1.0f - CurrentTerrain->index_levels[level_index].center_z < 2.0f) {
                    hit_index = level_index;
                    break;
                }
            }
        }
        if (CurrentTerrain->index_levels[level_index].cache_age < i) {
            i = CurrentTerrain->index_levels[level_index].cache_age;
            oldest_index = level_index;
        }
    }
    groups = CurrentTerrain->groups;
    if (hit_index >= 0) {
        TERRAIN_SCAN_WORD *entry;

        oldest_index = hit_index;
        cache = &CurrentTerrain->index_levels[oldest_index];
        group_header = TerI->scan_words;
        max_x = saved_position.x + 0.1f;
        max_z = saved_position.z + 0.1f;
        min_x = saved_position.x - 0.1f;
        min_z = saved_position.z - 0.1f;
        cache->cache_age = 8;
        cursor = TerI->scan_words + 1;
        limit = cursor + 508;
        shape_count = 0;
        entry = CurrentTerrain->index_levels[oldest_index].scan_words;
        while (entry->header.shape_count > 0) {
            group_index = entry->header.terrain_group;
            group = &groups[group_index];
            shapes = entry + 1;

            if ((max_x >= group->bounds_min.x && max_z >= group->bounds_min.z && min_x <= group->bounds_max.x &&
                 min_z < group->bounds_max.z) &&
                group->chunk_type != -1) {
                local_max_x = max_x - group->origin.x;
                local_max_z = max_z - group->origin.z;
                local_min_x = min_x - group->origin.x;
                local_min_z = min_z - group->origin.z;
                for (count = entry->header.shape_count; count != 0; --count, ++shapes) {
                    shape = shapes->shape;
                    if ((local_max_x >= shape->min_x && local_min_x < shape->max_x && local_max_z >= shape->min_z &&
                         local_min_z < shape->max_z) &&
                        cursor < limit && TERRAIN_SHAPE_MATERIAL_OK(shape, terrain_mask)) {
                        (cursor++)->shape = shape;
                        ++shape_count;
                    }
                }
                if (shape_count != 0) {
                    group_header->header.shape_count = (i16)shape_count;
                    group_header->header.terrain_group = (i16)(group_index);
                    group_header = cursor;
                    cursor++;
                    shape_count = 0;
                }
                entry = shapes;
            } else {
                entry = shapes + entry->header.shape_count;
            }
        }
    } else {
        int cell_index;

        cache = &CurrentTerrain->index_levels[oldest_index];
        if (CurrentTerrain->index_levels[oldest_index].cache_age < 2) {
            max_x = saved_position.x + 1.0f;
            max_z = saved_position.z + 1.0f;
            min_x = saved_position.x - 1.0f;
            min_z = saved_position.z - 1.0f;
            cursor = cache->scan_words + 1;
            group_header = cache->scan_words;
        } else {
            max_x = saved_position.x + 0.1f;
            max_z = saved_position.z + 0.1f;
            min_x = saved_position.x - 0.1f;
            min_z = saved_position.z - 0.1f;
            cursor = TerI->scan_words + 1;
            group_header = TerI->scan_words;
        }
        limit = cursor + 508;
        shape_count = 0;
        for (cell_index = 0; cell_index < CurrentTerrain->used_cell_count; ++cell_index) {
            if (!(max_x >= CurrentTerrain->cells[cell_index].min_x && min_x <= CurrentTerrain->cells[cell_index].max_x &&
                  max_z >= CurrentTerrain->cells[cell_index].min_z && min_z <= CurrentTerrain->cells[cell_index].max_z)) {
                continue;
            }
            indices = CurrentTerrain->group_indices + CurrentTerrain->cells[cell_index].first_group;
            for (i = 0; i < CurrentTerrain->cells[cell_index].group_count; ++i, ++indices) {
                group = &groups[*indices];

                if (max_x >= group->bounds_min.x && max_z >= group->bounds_min.z && min_x <= group->bounds_max.x &&
                    min_z < group->bounds_max.z && group->chunk_type != -1) {
                    local_max_x = max_x - group->origin.x;
                    local_max_z = max_z - group->origin.z;
                    local_min_x = min_x - group->origin.x;
                    local_min_z = min_z - group->origin.z;
                    if (group->scene_index < 0) {
                        TerrainSkinAllocate(group);
                    }
                    batch = group->data;
                    while (batch->header.kind >= 0) {
                        shape = batch->polygons;
                        count = batch->header.count;

                        if (local_max_x >= batch->header.min_x && local_min_x < batch->header.max_x) {
                            if (local_max_z >= batch->header.min_z && local_min_z < batch->header.max_z) {
                                for (; count != 0; --count, ++shape) {
                                    if ((local_max_x >= shape->min_x && local_min_x < shape->max_x && local_max_z >= shape->min_z &&
                                         local_min_z < shape->max_z) &&
                                        cursor < limit && TERRAIN_SHAPE_MATERIAL_OK(shape, terrain_mask)) {
                                        (cursor++)->shape = shape;
                                        ++shape_count;
                                    }
                                }
                                batch = (TERRAIN_SKIN_STREAM *)shape;
                            } else {
                                batch = (TERRAIN_SKIN_STREAM *)(shape + count);
                            }
                        } else {
                            batch = (TERRAIN_SKIN_STREAM *)(shape + count);
                        }
                    }
                    if (shape_count != 0) {
                        group_header->header.shape_count = (i16)shape_count;
                        group_header->header.terrain_group = *indices;
                        group_header = cursor;
                        cursor++;
                        shape_count = 0;
                    }
                }
            }
        }
        if (CurrentTerrain->index_levels[oldest_index].cache_age < 2) {
            TERRAIN_SCAN_WORD *entry;

            CurrentTerrain->index_levels[oldest_index].cache_age = 8;
            CurrentTerrain->index_levels[oldest_index].center_x = position->x;
            CurrentTerrain->index_levels[oldest_index].center_z = position->z;
            group_header->header.shape_count = 0;
            group_header->header.terrain_group = 0;
            group_header = TerI->scan_words;
            cursor = TerI->scan_words + 1;
            limit = cursor + 508;
            shape_count = 0;
            max_x = saved_position.x + 0.1f;
            max_z = saved_position.z + 0.1f;
            min_x = saved_position.x - 0.1f;
            min_z = saved_position.z - 0.1f;
            entry = CurrentTerrain->index_levels[oldest_index].scan_words;
            while (entry->header.shape_count > 0) {
                group_index = entry->header.terrain_group;
                group = &groups[group_index];
                shapes = entry + 1;

                if ((max_x >= group->bounds_min.x && min_x <= group->bounds_max.x && max_z >= group->bounds_min.z &&
                     min_z < group->bounds_max.z) &&
                    group->chunk_type != -1) {
                    local_max_x = max_x - group->origin.x;
                    local_max_z = max_z - group->origin.z;
                    local_min_x = min_x - group->origin.x;
                    local_min_z = min_z - group->origin.z;
                    for (count = entry->header.shape_count; count != 0; --count, ++shapes) {
                        shape = shapes->shape;
                        if ((local_max_x >= shape->min_x && local_min_x < shape->max_x && local_max_z >= shape->min_z &&
                             local_min_z < shape->max_z) &&
                            TERRAIN_SHAPE_MATERIAL_OK(shape, terrain_mask) && cursor < limit) {
                            (cursor++)->shape = shape;
                            ++shape_count;
                        }
                    }
                    if (shape_count != 0) {
                        group_header->header.shape_count = (i16)shape_count;
                        group_header->header.terrain_group = (i16)(group_index);
                        group_header = cursor;
                        cursor++;
                        shape_count = 0;
                    }
                    entry = shapes;
                } else {
                    entry = shapes + entry->header.shape_count;
                }
            }
        }
    }

    if (NuTerrPlatsOff == 0) {
        min_x -= 0.05f;
        max_x += 0.05f;
        min_z -= 0.05f;
        max_z += 0.05f;
        if (min_x > CurrentTerrain->platform_query_min_x && max_x < CurrentTerrain->platform_query_max_x &&
            min_z > CurrentTerrain->platform_query_min_z && max_z < CurrentTerrain->platform_query_max_z) {
            indices = CurrentTerrain->active_platform_groups;
            i = CurrentTerrain->active_platform_count;
        } else {
            indices = CurrentTerrain->group_indices + CurrentTerrain->platform_cell.first_group;
            i = CurrentTerrain->platform_cell.group_count;
        }
        for (; i > 0; --i, ++indices) {
            group = &groups[*indices];

            if (group->origin.x - group->radius > max_x || group->origin.x + group->radius < min_x ||
                group->origin.z - group->radius > max_z || group->origin.z + group->radius < min_z) {
                continue;
            }
            if (TERRAIN_GROUP_MATRIX(group) != NULL) {
                if (TERRAIN_GROUP_MATRIX(group)->_30 > TERRAIN_GROUP_PLATFORM(group).previous_matrix._30) {
                    local_min_x = min_x - group->origin.x;
                    local_max_x = (TERRAIN_GROUP_MATRIX(group)->_30 - TERRAIN_GROUP_PLATFORM(group).previous_matrix._30) * 1.5f + max_x -
                                  group->origin.x;
                } else {
                    local_max_x = max_x - group->origin.x;
                    local_min_x = (TERRAIN_GROUP_MATRIX(group)->_30 - TERRAIN_GROUP_PLATFORM(group).previous_matrix._30) * 1.5f + min_x -
                                  group->origin.x;
                }
                if (TERRAIN_GROUP_MATRIX(group)->_32 > TERRAIN_GROUP_PLATFORM(group).previous_matrix._32) {
                    local_min_z = min_z - group->origin.z;
                    local_max_z = (TERRAIN_GROUP_MATRIX(group)->_32 - TERRAIN_GROUP_PLATFORM(group).previous_matrix._32) * 1.5f + max_z -
                                  group->origin.z;
                } else {
                    local_max_z = max_z - group->origin.z;
                    local_min_z = (TERRAIN_GROUP_MATRIX(group)->_32 - TERRAIN_GROUP_PLATFORM(group).previous_matrix._32) * 1.5f + min_z -
                                  group->origin.z;
                }
            } else {
                local_max_x = max_x - group->origin.x;
                local_min_x = min_x - group->origin.x;
                local_max_z = max_z - group->origin.z;
                local_min_z = min_z - group->origin.z;
            }
            if (TERRAIN_GROUP_PLATFORM(group).rotating) {
                float dz;
                float dx;
                float distance_squared;
                float reach;

                dz = (min_z + max_z) * 0.5f - group->origin.z;
                dx = (max_x + min_x) * 0.5f - group->origin.x;
                distance_squared = dx * dx + dz * dz;
                if (group->chunk_type == -1) {
                    continue;
                }
                reach = group->radius + 0.00001f;
                if (!(distance_squared < reach * reach)) {
                    continue;
                }
                visible = 1;

                if (TERRAIN_GROUP_PLATFORM(group).instance_flags != NULL) {
                    if (TERRAIN_GROUP_PLATFORM(group).display_list_backed) {
                        visible = *TERRAIN_GROUP_PLATFORM(group).instance_flags & 2;
                    } else if ((*TERRAIN_GROUP_PLATFORM(group).instance_flags & 1) == 0) {
                        visible = 0;
                    }
                }
                if (visible) {
                    batch = group->data;
                    while (batch->header.kind >= 0) {
                        count = batch->header.count;
                        shape = batch->polygons;
                        for (; count != 0; --count, ++shape) {
                            float length;
                            float inverse;

                            if (!TERRAIN_SHAPE_MATERIAL_OK(shape, terrain_mask) || cursor >= limit) {
                                continue;
                            }
                            vertices[0].x = shape->vertices[0].x;
                            vertices[0].y = shape->vertices[0].y;
                            vertices[0].z = shape->vertices[0].z;
                            vertices[0].w = 0.0f;
                            vertices[1].x = shape->vertices[1].x;
                            vertices[1].y = shape->vertices[1].y;
                            vertices[1].z = shape->vertices[1].z;
                            vertices[1].w = 0.0f;
                            vertices[2].x = shape->vertices[2].x;
                            vertices[2].y = shape->vertices[2].y;
                            vertices[2].z = shape->vertices[2].z;
                            vertices[2].w = 0.0f;
                            NuVec4MtxTransformVU0x3(vertices, vertices, TERRAIN_GROUP_MATRIX(group));
                            if (shape->normals[1].y < 65535.0f) {
                                vertices[3].x = shape->vertices[3].x;
                                vertices[3].y = shape->vertices[3].y;
                                vertices[3].z = shape->vertices[3].z;
                                vertices[3].w = 0.0f;
                                NuVec4MtxTransformH(&vertices[3], &vertices[3], TERRAIN_GROUP_MATRIX(group));
                            } else {
                                vertices[3] = vertices[2];
                            }
                            if (!(vertices[0].x > local_min_x || vertices[1].x > local_min_x || vertices[2].x > local_min_x ||
                                  vertices[3].x > local_min_x)) {
                                continue;
                            }
                            if (!(vertices[0].x < local_max_x || vertices[1].x < local_max_x || vertices[2].x < local_max_x ||
                                  vertices[3].x < local_max_x)) {
                                continue;
                            }
                            if (!(vertices[0].z > local_min_z || vertices[1].z > local_min_z || vertices[2].z > local_min_z ||
                                  vertices[3].z > local_min_z)) {
                                continue;
                            }
                            if (!(vertices[0].z < local_max_z || vertices[1].z < local_max_z || vertices[2].z < local_max_z ||
                                  vertices[3].z < local_max_z)) {
                                continue;
                            }
                            ScaleTerrain[transformed_count].packed_metadata = shape->packed_metadata;
                            ScaleTerrain[transformed_count].vertices[0].x = vertices[0].x;
                            ScaleTerrain[transformed_count].vertices[0].y = vertices[0].y;
                            ScaleTerrain[transformed_count].vertices[0].z = vertices[0].z;
                            ScaleTerrain[transformed_count].vertices[1].x = vertices[1].x;
                            ScaleTerrain[transformed_count].vertices[1].y = vertices[1].y;
                            ScaleTerrain[transformed_count].vertices[1].z = vertices[1].z;
                            ScaleTerrain[transformed_count].vertices[2].x = vertices[2].x;
                            ScaleTerrain[transformed_count].vertices[2].y = vertices[2].y;
                            ScaleTerrain[transformed_count].vertices[2].z = vertices[2].z;
                            if (shape->normals[1].y < 65535.0f) {
                                ScaleTerrain[transformed_count].vertices[3].x = vertices[3].x;
                                ScaleTerrain[transformed_count].vertices[3].y = vertices[3].y;
                                ScaleTerrain[transformed_count].vertices[3].z = vertices[3].z;
                                vertices[0].x =
                                    ScaleTerrain[transformed_count].vertices[1].x - ScaleTerrain[transformed_count].vertices[3].x;
                                vertices[0].y =
                                    ScaleTerrain[transformed_count].vertices[1].y - ScaleTerrain[transformed_count].vertices[3].y;
                                vertices[0].z =
                                    ScaleTerrain[transformed_count].vertices[1].z - ScaleTerrain[transformed_count].vertices[3].z;
                                vertices[1].x =
                                    ScaleTerrain[transformed_count].vertices[2].x - ScaleTerrain[transformed_count].vertices[3].x;
                                vertices[1].y =
                                    ScaleTerrain[transformed_count].vertices[2].y - ScaleTerrain[transformed_count].vertices[3].y;
                                vertices[1].z =
                                    ScaleTerrain[transformed_count].vertices[2].z - ScaleTerrain[transformed_count].vertices[3].z;
                                ScaleTerrain[transformed_count].normals[1] = TerCrossProduct((NUVEC *)&vertices[0], (NUVEC *)&vertices[1]);
                                length =
                                    NuFsqrt(ScaleTerrain[transformed_count].normals[1].x * ScaleTerrain[transformed_count].normals[1].x +
                                            ScaleTerrain[transformed_count].normals[1].y * ScaleTerrain[transformed_count].normals[1].y +
                                            ScaleTerrain[transformed_count].normals[1].z * ScaleTerrain[transformed_count].normals[1].z);
                                if (length != 0.0f) {
                                    inverse = 1.0f / length;
                                } else {
                                    inverse = 0.0f;
                                }
                                ScaleTerrain[transformed_count].normals[1].x *= inverse;
                                ScaleTerrain[transformed_count].normals[1].y *= inverse;
                                ScaleTerrain[transformed_count].normals[1].z *= inverse;
                            } else {
                                ScaleTerrain[transformed_count].normals[1].y = 65536.0f;
                            }
                            vertices[0].x = ScaleTerrain[transformed_count].vertices[2].x - ScaleTerrain[transformed_count].vertices[0].x;
                            vertices[0].y = ScaleTerrain[transformed_count].vertices[2].y - ScaleTerrain[transformed_count].vertices[0].y;
                            vertices[0].z = ScaleTerrain[transformed_count].vertices[2].z - ScaleTerrain[transformed_count].vertices[0].z;
                            vertices[1].x = ScaleTerrain[transformed_count].vertices[1].x - ScaleTerrain[transformed_count].vertices[0].x;
                            vertices[1].y = ScaleTerrain[transformed_count].vertices[1].y - ScaleTerrain[transformed_count].vertices[0].y;
                            vertices[1].z = ScaleTerrain[transformed_count].vertices[1].z - ScaleTerrain[transformed_count].vertices[0].z;
                            ScaleTerrain[transformed_count].normals[0] = TerCrossProduct((NUVEC *)&vertices[0], (NUVEC *)&vertices[1]);
                            length = NuFsqrt(ScaleTerrain[transformed_count].normals[0].x * ScaleTerrain[transformed_count].normals[0].x +
                                             ScaleTerrain[transformed_count].normals[0].y * ScaleTerrain[transformed_count].normals[0].y +
                                             ScaleTerrain[transformed_count].normals[0].z * ScaleTerrain[transformed_count].normals[0].z);
                            if (length != 0.0f) {
                                inverse = 1.0f / length;
                            } else {
                                inverse = 0.0f;
                            }
                            ScaleTerrain[transformed_count].normals[0].x *= inverse;
                            ScaleTerrain[transformed_count].normals[0].y *= inverse;
                            ScaleTerrain[transformed_count].normals[0].z *= inverse;
                            (cursor++)->shape = &ScaleTerrain[transformed_count];
                            ++shape_count;
                            ++transformed_count;
                        }
                        batch = (TERRAIN_SKIN_STREAM *)shape;
                    }
                    if (shape_count != 0) {
                        group_header->header.shape_count = (i16)shape_count;
                        group_header->header.terrain_group = *indices;
                        group_header = cursor;
                        cursor++;
                        shape_count = 0;
                    }
                }
            } else {
                if (!(local_max_x >= group->bounds_min.x && local_max_z >= group->bounds_min.z && local_min_x <= group->bounds_max.x &&
                      local_min_z < group->bounds_max.z) ||
                    group->chunk_type == -1) {
                    continue;
                }
                visible = 1;

                if (TERRAIN_GROUP_PLATFORM(group).instance_flags != NULL) {
                    if (TERRAIN_GROUP_PLATFORM(group).display_list_backed) {
                        visible = *TERRAIN_GROUP_PLATFORM(group).instance_flags & 2;
                    } else if ((*TERRAIN_GROUP_PLATFORM(group).instance_flags & 1) == 0) {
                        visible = 0;
                    }
                }
                if (visible) {
                    batch = group->data;
                    while (batch->header.kind >= 0) {
                        count = batch->header.count;
                        shape = batch->polygons;
                        if (local_max_x >= batch->header.min_x && local_min_x < batch->header.max_x) {
                            if (local_max_z >= batch->header.min_z && local_min_z < batch->header.max_z) {
                                for (; count != 0; --count, ++shape) {
                                    if ((local_max_x >= shape->min_x && local_min_x < shape->max_x && local_max_z >= shape->min_z &&
                                         local_min_z < shape->max_z) &&
                                        cursor < limit && TERRAIN_SHAPE_MATERIAL_OK(shape, terrain_mask)) {
                                        (cursor++)->shape = shape;
                                        ++shape_count;
                                    }
                                }
                                batch = (TERRAIN_SKIN_STREAM *)shape;
                            } else {
                                batch = (TERRAIN_SKIN_STREAM *)(shape + count);
                            }
                        } else {
                            batch = (TERRAIN_SKIN_STREAM *)(shape + count);
                        }
                    }
                    if (shape_count != 0) {
                        group_header->header.shape_count = (i16)shape_count;
                        group_header->header.terrain_group = *indices;
                        group_header = cursor;
                        cursor++;
                        shape_count = 0;
                    }
                }
            }
        }
    }
    NuScratchRelease();
    group_header->header.shape_count = 0;
    group_header->header.terrain_group = 0;
}

float NewCast(NUVEC *position, float height_above, float roof_range) {
    TERRAIN_SCAN_WORD *scan;
    i16 roof_group;
    i16 eroof_group;
    float floor_y;
    float roof_y;
    NUVEC floor_normal;
    NUVEC roof_normal;
    TERRAIN_POLYGON_INFO *floor_poly;
    TERRAIN_POLYGON_INFO *roof_poly;
    float efloor_y;
    float eroof_y;
    NUVEC efloor_normal;
    NUVEC eroof_normal;
    TERRAIN_POLYGON_INFO *efloor_poly;
    TERRAIN_POLYGON_INFO *eroof_poly;
    int group_index;
    int i;
    int facing;
    int side;
    float x;
    float y;
    float z;

    floor_y = -2000000.0f;
    roof_y = 2000000.0f;
    floor_poly = NULL;
    roof_poly = NULL;
    efloor_y = -2000000.0f;
    eroof_y = 2000000.0f;
    efloor_poly = NULL;
    eroof_poly = NULL;
    roof_group = -1;
    eroof_group = -1;
    castnum = -1;
    TerrainShadowFloorIndex = -1;
    scan = TerI->scan_words;
    while (scan->header.shape_count > 0) {
        TERRAIN_SCAN_WORD *entry;
        group_index = scan->header.terrain_group;
        x = position->x;
        x -= CurrentTerrain->groups[scan->header.terrain_group].origin.x;
        z = position->z;
        z -= CurrentTerrain->groups[scan->header.terrain_group].origin.z;
        entry = scan + 1;
        for (i = scan->header.shape_count; i > 0; --i, ++entry) {
            TERRAIN_POLYGON_INFO *surface = entry->shape;
            facing = 0;
            if (surface->normals[1].y > 65535.0f) {
                /* Triangle: a single plane. */
                if (surface->normals[0].y > 0.0f) {
                    if (InsideLineF(x, z, surface->vertices[1].x, surface->vertices[1].z, surface->vertices[0].x, surface->vertices[0].z) &&
                        InsideLineF(x, z, surface->vertices[0].x, surface->vertices[0].z, surface->vertices[2].x, surface->vertices[2].z) &&
                        InsideLineF(x, z, surface->vertices[2].x, surface->vertices[2].z, surface->vertices[1].x, surface->vertices[1].z)) {
                        facing = 1;
                    }
                } else if (surface->normals[0].y < 0.0f) {
                    if (InsideLineF(x, z, surface->vertices[0].x, surface->vertices[0].z, surface->vertices[1].x, surface->vertices[1].z) &&
                        InsideLineF(x, z, surface->vertices[2].x, surface->vertices[2].z, surface->vertices[0].x, surface->vertices[0].z) &&
                        InsideLineF(x, z, surface->vertices[1].x, surface->vertices[1].z, surface->vertices[2].x, surface->vertices[2].z)) {
                        facing = 2;
                    }
                }
                if (facing == 0) {
                    continue;
                }
                /* The height of the chosen plane under the point; keep the nearest floor below and roof above. */
                y = ((x - surface->vertices[0].x) * surface->normals[0].x + (z - surface->vertices[0].z) * surface->normals[0].z) /
                    -surface->normals[0].y;
                y = y + (surface->vertices[0].y + CurrentTerrain->groups[group_index].origin.y);
                if (surface->material[1] != 0) {
                    if (y <= position->y && y > efloor_y && facing == 1) {
                        efloor_y = y;
                        efloor_poly = surface;
                        efloor_normal = surface->normals[0];
                        TerrainShadowFloorIndex = group_index;
                    } else if (position->y < y && eroof_y >= y && (y != eroof_y || surface->normals[0].y < eroof_normal.y)) {
                        eroof_poly = surface;
                        eroof_normal = surface->normals[0];
                        eroof_y = y;
                        eroof_group = group_index;
                    }
                } else {
                    if (y <= position->y && y > floor_y && facing == 1) {
                        floor_y = y;
                        floor_poly = surface;
                        floor_normal = surface->normals[0];
                        castnum = group_index;
                    } else if (position->y < y && roof_y >= y && (y != roof_y || surface->normals[0].y < roof_normal.y)) {
                        roof_poly = surface;
                        roof_normal = surface->normals[0];
                        roof_y = y;
                        roof_group = group_index;
                    }
                }
            } else {
                /* Quad: two planes sharing the 1-2 edge. */
                if (surface->normals[0].y > 0.0f) {
                    side =
                        InsideLineF(x, z, surface->vertices[2].x, surface->vertices[2].z, surface->vertices[1].x, surface->vertices[1].z);
                    if (side != 0 ? (InsideLineF(x, z, surface->vertices[1].x, surface->vertices[1].z, surface->vertices[0].x,
                                                 surface->vertices[0].z) &&
                                     InsideLineF(x, z, surface->vertices[0].x, surface->vertices[0].z, surface->vertices[2].x,
                                                 surface->vertices[2].z))
                                  : (InsideLineF(x, z, surface->vertices[3].x, surface->vertices[3].z, surface->vertices[1].x,
                                                 surface->vertices[1].z) &&
                                     InsideLineF(x, z, surface->vertices[2].x, surface->vertices[2].z, surface->vertices[3].x,
                                                 surface->vertices[3].z))) {
                        facing = 1;
                        if (side != 0) {
                            side = 1;
                        } else {
                            side = 0;
                        }
                    }
                } else if (surface->normals[0].y < 0.0f) {
                    side =
                        InsideLineF(x, z, surface->vertices[1].x, surface->vertices[1].z, surface->vertices[2].x, surface->vertices[2].z);
                    if ((side != 0 &&
                         InsideLineF(x, z, surface->vertices[0].x, surface->vertices[0].z, surface->vertices[1].x,
                                     surface->vertices[1].z) &&
                         InsideLineF(x, z, surface->vertices[2].x, surface->vertices[2].z, surface->vertices[0].x,
                                     surface->vertices[0].z)) ||
                        (side == 0 &&
                         InsideLineF(x, z, surface->vertices[1].x, surface->vertices[1].z, surface->vertices[3].x,
                                     surface->vertices[3].z) &&
                         InsideLineF(x, z, surface->vertices[3].x, surface->vertices[3].z, surface->vertices[2].x,
                                     surface->vertices[2].z))) {
                        facing = 2;
                    }
                }
                if (facing == 0) {
                    continue;
                }
                /* The height of the chosen plane under the point; keep the nearest floor below and roof above. */
                if (side == 0 && surface->normals[1].y != 0.0f) {
                    y = ((x - surface->vertices[3].x) * surface->normals[1].x + (z - surface->vertices[3].z) * surface->normals[1].z) /
                        -surface->normals[1].y;
                    y += surface->vertices[3].y + CurrentTerrain->groups[group_index].origin.y;
                    if (surface->material[1] != 0) {
                        if (y <= position->y && y > efloor_y && facing == 1) {
                            efloor_poly = surface;
                            efloor_y = y;
                            efloor_normal = surface->normals[1];
                            TerrainShadowFloorIndex = group_index;
                        } else if (position->y < y && eroof_y >= y && (y != eroof_y || surface->normals[1].y < eroof_normal.y)) {
                            eroof_poly = surface;
                            eroof_normal = surface->normals[1];
                            eroof_y = y;
                            eroof_group = group_index;
                        }
                    } else {
                        if (y <= position->y && y > floor_y && facing == 1) {
                            floor_poly = surface;
                            floor_y = y;
                            floor_normal = surface->normals[1];
                            castnum = group_index;
                        } else if (position->y < y && roof_y >= y && (y != roof_y || surface->normals[1].y < roof_normal.y)) {
                            roof_poly = surface;
                            roof_normal = surface->normals[1];
                            roof_y = y;
                            roof_group = group_index;
                        }
                    }
                } else {
                    y = ((x - surface->vertices[0].x) * surface->normals[0].x + (z - surface->vertices[0].z) * surface->normals[0].z) /
                        -surface->normals[0].y;
                    y += surface->vertices[0].y + CurrentTerrain->groups[group_index].origin.y;
                    if (surface->material[1] != 0) {
                        if (y <= position->y && y > efloor_y && facing == 1) {
                            efloor_poly = surface;
                            efloor_y = y;
                            efloor_normal = surface->normals[0];
                            TerrainShadowFloorIndex = group_index;
                        } else if (position->y < y && eroof_y >= y && (y != eroof_y || surface->normals[0].y < eroof_normal.y)) {
                            eroof_poly = surface;
                            eroof_normal = surface->normals[0];
                            eroof_y = y;
                            eroof_group = group_index;
                        }
                    } else {
                        if (y <= position->y && y > floor_y && facing == 1) {
                            floor_poly = surface;
                            floor_y = y;
                            floor_normal = surface->normals[0];
                            castnum = group_index;
                        } else if (position->y < y && roof_y >= y && (y != roof_y || surface->normals[0].y < roof_normal.y)) {
                            roof_poly = surface;
                            roof_normal = surface->normals[0];
                            roof_y = y;
                            roof_group = group_index;
                        }
                    }
                }
            }
        }
        scan = entry;
    }

    if (eroof_y < 2000000.0f && eroof_normal.y < 0.0f && eroof_y < position->y + roof_range) {
        if (roof_y < 2000000.0f && roof_normal.y < 0.0f && roof_y < position->y + roof_range && roof_y < eroof_y) {
            TerrainCastAuxPolygon = NULL;
            TerrainShadowHeight = 2000000.0f;
        } else {
            TerrainCastAuxValid = 1;
            TerrainShadowHeight = eroof_y;
            TerrainCastAuxPolygon = eroof_poly;
            TerrainCastAuxIndex = eroof_group;
            TerrainCastAuxNormal.x = eroof_normal.x;
            TerrainCastAuxNormal.y = eroof_normal.y;
            TerrainCastAuxNormal.z = eroof_normal.z;
        }
    } else {
        TerrainCastAuxPolygon = NULL;
        TerrainShadowHeight = 2000000.0f;
    }

    if (eroof_y < 2000000.0f && eroof_normal.y > 0.0f && eroof_y < position->y + roof_range) {
        if (roof_y < 2000000.0f && roof_normal.y < 0.0f && roof_y < position->y + roof_range && eroof_y > roof_y) {
            TerrainWaterCastIndex = 3;
            EShadPoly = NULL;
            EShadY = 2000000.0f;
            GetSurfaceInfoWaterNormal.y = 1.0f;
        } else {
            TerrainWaterCastIndex = 1;
            EShadY = eroof_y;
            EShadPoly = eroof_poly;
            TerrainShadowFloorIndex = eroof_group;
            GetSurfaceInfoWaterNormal.x = eroof_normal.x;
            GetSurfaceInfoWaterNormal.y = eroof_normal.y;
            GetSurfaceInfoWaterNormal.z = eroof_normal.z;
        }
    } else if (efloor_y > -2000000.0f) {
        if (floor_y > -2000000.0f && floor_y > efloor_y) {
            TerrainWaterCastIndex = 3;
            EShadPoly = NULL;
            EShadY = 2000000.0f;
            GetSurfaceInfoWaterNormal.y = 1.0f;
        } else {
            EShadY = efloor_y;
            TerrainWaterCastIndex = 2;
            GetSurfaceInfoWaterNormal.x = efloor_normal.x;
            EShadPoly = efloor_poly;
            GetSurfaceInfoWaterNormal.y = efloor_normal.y;
            GetSurfaceInfoWaterNormal.z = efloor_normal.z;
        }
    } else {
        TerrainWaterCastIndex = 3;
        EShadPoly = NULL;
        EShadY = 2000000.0f;
        GetSurfaceInfoWaterNormal.y = 1.0f;
    }

    if (roof_y < 2000000.0f && roof_normal.y < 0.0f && roof_y < position->y + roof_range) {
        TerrainRoofValid = 1;
        GetSurfaceInfoRoofHeight = roof_y;
        ShadRoofPoly = roof_poly;
        TerrainRoofIndex = roof_group;
        TerrainRoofNormal.x = roof_normal.x;
        TerrainRoofNormal.y = roof_normal.y;
        TerrainRoofNormal.z = roof_normal.z;
    } else {
        ShadRoofPoly = NULL;
        GetSurfaceInfoRoofHeight = 2000000.0f;
    }

    if (roof_y < 2000000.0f && roof_normal.y > 0.0f && roof_y < position->y + height_above) {
        ShadPoly = roof_poly;
        position->y = roof_y;
        castnum = roof_group;
        ShadNorm.x = roof_normal.x;
        TerrainSurfaceClass = 1;
        ShadNorm.y = roof_normal.y;
        ShadNorm.z = roof_normal.z;
    } else if (floor_y > -2000000.0f) {
        ShadNorm.x = floor_normal.x;
        ShadNorm.y = floor_normal.y;
        TerrainSurfaceClass = 2;
        ShadPoly = floor_poly;
        ShadNorm.z = floor_normal.z;
        position->y = floor_y;
    } else {
        position->y = 2000000.0f;
        TerrainSurfaceClass = 3;
        ShadNorm.y = 1.0f;
        ShadPoly = NULL;
    }
    return 0.0f;
}

float NewShadowEx(NUVEC *position, float unused, float height_above, float roof_range, int mask) {
    NUVEC local_position;
    TerrPolyObj = -1;
    castnum = -1;
    TerrainShadowFloorIndex = -1;
    TerrainShadowHeight = 2000000.0f;
    EShadY = 2000000.0f;
    GetSurfaceInfoRoofHeight = 2000000.0f;
    TerrainCastAuxPolygon = NULL;
    TerrainWaterCastIndex = 0;
    GetSurfaceInfoWaterNormal.y = 1.0f;
    EShadPoly = NULL;
    ShadRoofPoly = NULL;
    TerrainSurfaceClass = 0;
    ShadNorm.y = 1.0f;
    ShadPoly = NULL;

    if (CurrentTerrain == NULL) {
        return 2000000.0f;
    }

    TerI = (TerrainQuery_s *)NuScratchAlloc32(0x948);
    ScaleTerrain = ScaleTerrainT1;
    local_position = *position;
    NewScanRot(&local_position, mask);
    (void)NewCast(&local_position, height_above, roof_range);
    NuScratchRelease();
    NuTerrPlatsOff = 0;
    return local_position.y;
}

float NewShadow(NUVEC *ppos, float size, float ytol, int extramask) {
    return NewShadowEx(ppos, size, ytol, ytol, extramask);
}

int CheckCylinder(int first_vertex, int second_vertex, int *vertex_mask, int remaining_vertex_mask) {
    float a;
    float b;
    float hit_distance;
    float height_offset;
    float edge_length;
    NUVEC horizontal_perpendicular;
    NUVEC edge_direction;
    NUVEC cylinder_side;
    NUVEC line_cross_vector;
    float horizontal_length_sq_wide;
    float negative_start_radius;
    // Reject an edge when both endpoints lie outside the swept sphere's
    // expanded bounds. Once an edge is rejected this way, its endpoint bits
    // can be removed from the later vertex tests as well.
    if ((TerI->transformed_vertices[first_vertex].x > TerI->collision_radius &&
         TerI->transformed_vertices[second_vertex].x > TerI->collision_radius) ||
        (TerI->transformed_vertices[first_vertex].x < -TerI->collision_radius &&
         TerI->transformed_vertices[second_vertex].x < -TerI->collision_radius) ||
        (TerI->transformed_vertices[first_vertex].y > TerI->collision_radius &&
         TerI->transformed_vertices[second_vertex].y > TerI->collision_radius) ||
        (TerI->transformed_vertices[first_vertex].y < -TerI->collision_radius &&
         TerI->transformed_vertices[second_vertex].y < -TerI->collision_radius) ||
        (TerI->transformed_vertices[first_vertex].z < -TerI->collision_radius &&
         TerI->transformed_vertices[second_vertex].z < -TerI->collision_radius) ||
        (TerI->transformed_vertices[first_vertex].z > TerI->movement_length + TerI->collision_radius &&
         TerI->transformed_vertices[second_vertex].z > TerI->movement_length + TerI->collision_radius)) {
        *vertex_mask &= remaining_vertex_mask;
        return 0;
    }

    // a and b are scratch values that the stages below reuse in turn.
    edge_direction.x = TerI->transformed_vertices[second_vertex].x - TerI->transformed_vertices[first_vertex].x;
    edge_direction.y = TerI->transformed_vertices[second_vertex].y - TerI->transformed_vertices[first_vertex].y;
    a = horizontal_length_sq_wide = edge_direction.x * edge_direction.x + edge_direction.y * edge_direction.y;

    // An almost vertical edge has no stable radial cylinder in the XY plane.
    // It can only overlap the sphere at the start of the sweep when it crosses
    // z = 0.f
    if (a < 1.0e-12f) {
        if ((TerI->transformed_vertices[first_vertex].z <= 0.0f && TerI->transformed_vertices[second_vertex].z >= 0.0f) ||
            (TerI->transformed_vertices[first_vertex].z >= 0.0f && TerI->transformed_vertices[second_vertex].z <= 0.0f)) {
            a = TerI->transformed_vertices[second_vertex].x * TerI->transformed_vertices[second_vertex].x +
                TerI->transformed_vertices[second_vertex].y * TerI->transformed_vertices[second_vertex].y;
            if (a <= TerI->collision_radius_sq) {
                a = NuFsqrt(a);
                if (a - TerI->collision_radius < TerI->hit_time) {
                    horizontal_perpendicular.x = -TerI->transformed_vertices[second_vertex].x;
                    horizontal_perpendicular.y = -TerI->transformed_vertices[second_vertex].y;
                    horizontal_perpendicular.z = 0.0f;
                    RotateVec(&horizontal_perpendicular, &horizontal_perpendicular);
                    if (TerI->working_surface->normals[0].y * horizontal_perpendicular.y +
                            TerI->working_surface->normals[0].x * horizontal_perpendicular.x +
                            TerI->working_surface->normals[0].z * horizontal_perpendicular.z >
                        0.0f) {
                        float inverse_distance;
                        TerI->hit_time = a - TerI->collision_radius;
                        inverse_distance = NuFdiv(1.0f, a);
                        TerI->hit_type = TERRAIN_HIT_TYPE_CYLINDER | TERRAIN_HIT_TYPE_SECOND_NORMAL;
                        TerI->movement_normal.x = -TerI->transformed_vertices[second_vertex].x * inverse_distance;
                        TerI->movement_normal.y = -TerI->transformed_vertices[second_vertex].y * inverse_distance;
                        TerI->movement_normal.z = 0.0f;
                        return 1;
                    }
                }
            }
        }
        return 0;
    }

    // Squared radial a from the movement axis to the infinite line
    // containing the edge. This avoids a square root for the common miss.
    b = TerI->transformed_vertices[first_vertex].x * edge_direction.y - TerI->transformed_vertices[first_vertex].y * edge_direction.x;
    if (b * b > TerI->collision_radius_sq * a) {
        *vertex_mask &= remaining_vertex_mask;
        return 0;
    }

    b = NuFdiv(b, a) * b;
    edge_direction.z = TerI->transformed_vertices[second_vertex].z - TerI->transformed_vertices[first_vertex].z;
    edge_length = NuFsqrt(edge_direction.z * edge_direction.z + horizontal_length_sq_wide);
    a = NuFdiv(1.0f, edge_length);
    edge_direction.x *= a;
    edge_direction.y *= a;
    edge_direction.z *= a;

    horizontal_perpendicular.x = -edge_direction.y;
    horizontal_perpendicular.y = edge_direction.x;
    line_cross_vector.x = -TerI->transformed_vertices[first_vertex].x;
    line_cross_vector.y = -TerI->transformed_vertices[first_vertex].y;
    line_cross_vector.z = -TerI->transformed_vertices[first_vertex].z;
    NuVecCross(&line_cross_vector, &line_cross_vector, &edge_direction);

    hit_distance =
        -NuFdiv(line_cross_vector.y * horizontal_perpendicular.y + line_cross_vector.x * horizontal_perpendicular.x,
                horizontal_perpendicular.x * horizontal_perpendicular.x + horizontal_perpendicular.y * horizontal_perpendicular.y);

    // This normal lies in the plane formed by the edge and the movement axis.
    // Its z component tells how far along the sweep the cylinder surface is
    // reached.
    cylinder_side.x = horizontal_perpendicular.y * edge_direction.z;
    cylinder_side.y = -(horizontal_perpendicular.x * edge_direction.z);
    cylinder_side.z = horizontal_perpendicular.x * edge_direction.y - horizontal_perpendicular.y * edge_direction.x;
    cylinder_side.z = NuFdiv(cylinder_side.z, NuFsqrt(cylinder_side.x * cylinder_side.x + cylinder_side.y * cylinder_side.y +
                                                      cylinder_side.z * cylinder_side.z));
    height_offset = NuFdiv(NuFsqrt(TerI->collision_radius_sq - b), cylinder_side.z);

    if (height_offset < 0.0f) {
        hit_distance = height_offset + hit_distance;
    } else {
        hit_distance = hit_distance - height_offset;
    }
    if (hit_distance >= 0.0f && hit_distance <= TerI->movement_length) {
        const float start_x = -TerI->transformed_vertices[first_vertex].x;
        const float start_y = -TerI->transformed_vertices[first_vertex].y;
        b = start_x * edge_direction.x + start_y * edge_direction.y +
            (hit_distance - TerI->transformed_vertices[first_vertex].z) * edge_direction.z;
        if (b > 0.0f && b <= edge_length) {
            if (NuFdiv(hit_distance, TerI->movement_length) < TerI->hit_time) {
                TerI->hit_type = TERRAIN_HIT_TYPE_CYLINDER;
                TerI->hit_time = NuFdiv(hit_distance, TerI->movement_length);
                TerI->movement_normal.x = -(b * edge_direction.x + TerI->transformed_vertices[first_vertex].x);
                TerI->movement_normal.y = -(b * edge_direction.y + TerI->transformed_vertices[first_vertex].y);
                TerI->movement_normal.z = hit_distance - (b * edge_direction.z + TerI->transformed_vertices[first_vertex].z);
                *vertex_mask &= remaining_vertex_mask;
                return 1;
            }
            *vertex_mask &= remaining_vertex_mask;
            return 0;
        }
    }

    // No forward-time hit was found. Test whether the sphere already overlaps
    // the finite edge at the start of the sweep.
    negative_start_radius = -TerI->collision_radius;
    if (!(TerI->transformed_vertices[first_vertex].z >= negative_start_radius) &&
        !(TerI->transformed_vertices[second_vertex].z >= negative_start_radius)) {
        return 0;
    }
    if (!(TerI->transformed_vertices[first_vertex].z <= TerI->collision_radius) &&
        !(TerI->transformed_vertices[second_vertex].z <= TerI->collision_radius)) {
        return 0;
    }

    a = -edge_direction.x * TerI->transformed_vertices[first_vertex].x - TerI->transformed_vertices[first_vertex].y * edge_direction.y -
        TerI->transformed_vertices[first_vertex].z * edge_direction.z;
    b = (TerI->transformed_vertices[second_vertex].x - TerI->transformed_vertices[first_vertex].x) * edge_direction.x +
        (TerI->transformed_vertices[second_vertex].y - TerI->transformed_vertices[first_vertex].y) * edge_direction.y +
        (TerI->transformed_vertices[second_vertex].z - TerI->transformed_vertices[first_vertex].z) * edge_direction.z;
    if (a < 0.0f || a > b) {
        return 0;
    }

    // The normalized direction is no longer needed after the closest
    // parameter has been bounded, so reuse it for the closest point itself.
    edge_direction.x = edge_direction.x * a + TerI->transformed_vertices[first_vertex].x;
    edge_direction.y = edge_direction.y * a + TerI->transformed_vertices[first_vertex].y;
    edge_direction.z = edge_direction.z * a + TerI->transformed_vertices[first_vertex].z;
    a = edge_direction.x * edge_direction.x + edge_direction.y * edge_direction.y + edge_direction.z * edge_direction.z;
    if (a < TerI->collision_radius_sq) {
        a = NuFsqrt(a);
        if (a - TerI->collision_radius < TerI->hit_time) {
            RotateVec(&edge_direction, &horizontal_perpendicular);
            if (TerI->working_surface->normals[0].y * horizontal_perpendicular.y +
                    TerI->working_surface->normals[0].x * horizontal_perpendicular.x +
                    TerI->working_surface->normals[0].z * horizontal_perpendicular.z <
                0.0f) {
                float inverse_distance;
                TerI->hit_type = TERRAIN_HIT_TYPE_CYLINDER | TERRAIN_HIT_TYPE_SECOND_NORMAL;
                TerI->hit_time = a - TerI->collision_radius;
                inverse_distance = 1.0f / a;
                TerI->movement_normal.x = -edge_direction.x * inverse_distance;
                TerI->movement_normal.y = -edge_direction.y * inverse_distance;
                TerI->movement_normal.z = -edge_direction.z * inverse_distance;
                return 1;
            }
        }
    }
    return 0;
}

int CheckSphere(int vertex_index) {
    float distance_sq;
    float radial_extent;
    float hit_time;
    if (TerI->transformed_vertices[vertex_index].z < -TerI->collision_radius ||
        TerI->transformed_vertices[vertex_index].z > TerI->movement_length + TerI->collision_radius) {
        return 0;
    }

    distance_sq = TerI->transformed_vertices[vertex_index].x * TerI->transformed_vertices[vertex_index].x +
                  TerI->transformed_vertices[vertex_index].y * TerI->transformed_vertices[vertex_index].y;
    if (distance_sq > TerI->collision_radius_sq) {
        return 0;
    }

    radial_extent = NuFsqrt(TerI->collision_radius_sq - distance_sq);
    if (TerI->transformed_vertices[vertex_index].z - radial_extent < 0.0f ||
        TerI->transformed_vertices[vertex_index].z - radial_extent > TerI->movement_length) {
        distance_sq += TerI->transformed_vertices[vertex_index].z * TerI->transformed_vertices[vertex_index].z;
        if (distance_sq < TerI->collision_radius_sq) {
            float overlap_time;
            distance_sq = NuFsqrt(distance_sq);
            overlap_time = distance_sq - TerI->collision_radius;
            if (overlap_time < TerI->hit_time) {
                const float primary_distance =
                    (TerI->local_start.x - TerI->working_surface->vertices[vertex_index].x) * TerI->working_surface->normals[0].x +
                    (TerI->local_start.y - TerI->working_surface->vertices[vertex_index].y) * TerI->working_surface->normals[0].y +
                    (TerI->local_start.z - TerI->working_surface->vertices[vertex_index].z) * TerI->working_surface->normals[0].z;
                if (primary_distance > 0.0f) {
                    TerI->hit_time = overlap_time;
                    /* the extent variable is reused for the inverse distance */
                    radial_extent = NuFdiv(1.0f, distance_sq);
                    TerI->hit_type = TERRAIN_HIT_TYPE_VERTEX | TERRAIN_HIT_TYPE_SECOND_NORMAL;
                    TerI->movement_normal.x = -TerI->transformed_vertices[vertex_index].x * radial_extent;
                    TerI->movement_normal.y = -TerI->transformed_vertices[vertex_index].y * radial_extent;
                    TerI->movement_normal.z = -TerI->transformed_vertices[vertex_index].z * radial_extent;
                    return 1;
                }
            }
        }
        return 0;
    }

    hit_time = (TerI->transformed_vertices[vertex_index].z - radial_extent) / TerI->movement_length;
    if (hit_time < TerI->hit_time) {
        TerI->hit_time = hit_time;
        TerI->hit_type = TERRAIN_HIT_TYPE_VERTEX;
        TerI->movement_normal.x = -TerI->transformed_vertices[vertex_index].x;
        TerI->movement_normal.y = -TerI->transformed_vertices[vertex_index].y;
        TerI->movement_normal.z = -radial_extent;
        return 1;
    }
    return 0;
}

int CheckSphereTer(NUVEC *position, float radius) {
    float distance_sq;
    float combined_radius_sq;
    if (position->z < -TerI->collision_radius - radius || position->z > radius + TerI->collision_radius + TerI->movement_length) {
        return 0;
    }

    distance_sq = position->x * position->x + position->y * position->y;
    combined_radius_sq = (radius + TerI->collision_radius) * (radius + TerI->collision_radius);
    if (distance_sq > combined_radius_sq) {
        return 0;
    }

    radius = NuFsqrt(combined_radius_sq - distance_sq);
    if (position->z - radius < 0.0f || position->z - radius > TerI->movement_length) {
        distance_sq += position->z * position->z;
        if (distance_sq < combined_radius_sq) {
            const float inverse_distance = NuFdiv(1.0f, NuFsqrt(distance_sq));
            TerI->hit_type = TERRAIN_HIT_TYPE_SPHERE | TERRAIN_HIT_TYPE_SECOND_NORMAL;
            TerI->hit_time = 0.0f;
            TerI->movement_normal.x = -position->x * inverse_distance;
            TerI->movement_normal.y = -position->y * inverse_distance;
            TerI->movement_normal.z = -position->z * inverse_distance;
            return 1;
        }
        return 0;
    }

    distance_sq = (position->z - radius) / TerI->movement_length;
    if (distance_sq < TerI->hit_time) {
        TerI->hit_time = distance_sq;
        TerI->hit_type = TERRAIN_HIT_TYPE_SPHERE;
        TerI->movement_normal.x = -position->x;
        TerI->movement_normal.y = -position->y;
        TerI->movement_normal.z = -radius;
        return 1;
    }
    return 0;
}

int HitPoly(float primary_start, float primary_end, float secondary_start, float secondary_end, TERRAIN_POLYGON_INFO *surface) {
    int collision_found = 0;
    int test_face;
    float candidate_time;
    NUVEC contact_point;

    contact_point.x = -(surface->normals[0].x * TerI->collision_radius) + TerI->local_start.x - surface->vertices[0].x;
    contact_point.y = -(surface->normals[0].y * TerI->collision_radius) + TerI->local_start.y - surface->vertices[0].y;
    contact_point.z = -(surface->normals[0].z * TerI->collision_radius) + TerI->local_start.z - surface->vertices[0].z;
    test_face = 1;
    if (primary_start > 0.0f && primary_end < 0.0f) {
        candidate_time = primary_start / (primary_start - primary_end);
        contact_point.x += TerI->movement.x * candidate_time;
        contact_point.y += TerI->movement.y * candidate_time;
        contact_point.z += TerI->movement.z * candidate_time;
    } else if (primary_start <= 0.0f && primary_end <= 0.0f && primary_start >= -TerI->collision_radius &&
               primary_end >= -TerI->collision_radius) {
        candidate_time = primary_start;
        contact_point.x -= primary_start * surface->normals[0].x;
        contact_point.y -= primary_start * surface->normals[0].y;
        contact_point.z -= primary_start * surface->normals[0].z;
    } else {
        test_face = 0;
    }
    if (test_face != 0 &&
        InsidePolLines(contact_point.x, contact_point.y, contact_point.z, surface->vertices[1].x - surface->vertices[0].x,
                       surface->vertices[1].y - surface->vertices[0].y, surface->vertices[1].z - surface->vertices[0].z,
                       surface->vertices[2].x - surface->vertices[0].x, surface->vertices[2].y - surface->vertices[0].y,
                       surface->vertices[2].z - surface->vertices[0].z, &surface->normals[0]) != 0 &&
        candidate_time <= TerI->hit_time) {
        if (primary_start > 0.0f) {
            TerI->hit_type = TERRAIN_HIT_TYPE_FACE;
        } else {
            TerI->hit_type = TERRAIN_HIT_TYPE_FACE | TERRAIN_HIT_TYPE_SECOND_NORMAL;
        }
        collision_found = 1;
        TerI->hit_time = candidate_time;
        TerI->movement_normal.x = surface->normals[0].x;
        TerI->movement_normal.y = surface->normals[0].y;
        TerI->movement_normal.z = surface->normals[0].z;
        TerI->shape_adjusted = surface->normal_flags & 1;
    }
    if (surface->normals[1].y < 65536.0f) {
        contact_point.x = -(surface->normals[1].x * TerI->collision_radius) + TerI->local_start.x - surface->vertices[3].x;
        contact_point.y = -(surface->normals[1].y * TerI->collision_radius) + TerI->local_start.y - surface->vertices[3].y;
        contact_point.z = -(surface->normals[1].z * TerI->collision_radius) + TerI->local_start.z - surface->vertices[3].z;
        test_face = 1;
        if (secondary_start > 0.0f && secondary_end < 0.0f) {
            candidate_time = secondary_start / (secondary_start - secondary_end);
            contact_point.x += TerI->movement.x * candidate_time;
            contact_point.y += TerI->movement.y * candidate_time;
            contact_point.z += TerI->movement.z * candidate_time;
        } else if (secondary_start <= 0.0f && secondary_end <= 0.0f && secondary_start >= -TerI->collision_radius &&
                   secondary_end >= -TerI->collision_radius) {
            candidate_time = secondary_start;
            contact_point.x -= secondary_start * surface->normals[1].x;
            contact_point.y -= secondary_start * surface->normals[1].y;
            contact_point.z -= secondary_start * surface->normals[1].z;
        } else {
            test_face = 0;
        }
        if (test_face != 0 &&
            InsidePolLines(contact_point.x, contact_point.y, contact_point.z, surface->vertices[2].x - surface->vertices[3].x,
                           surface->vertices[2].y - surface->vertices[3].y, surface->vertices[2].z - surface->vertices[3].z,
                           surface->vertices[1].x - surface->vertices[3].x, surface->vertices[1].y - surface->vertices[3].y,
                           surface->vertices[1].z - surface->vertices[3].z, &surface->normals[1]) != 0 &&
            candidate_time < TerI->hit_time) {
            if (secondary_start > 0.0f) {
                TerI->hit_type = TERRAIN_HIT_TYPE_FACE;
                TerI->hit_time = candidate_time;
                TerI->movement_normal.x = surface->normals[1].x;
                TerI->movement_normal.y = surface->normals[1].y;
                TerI->movement_normal.z = surface->normals[1].z;
            } else {
                TerI->hit_type = TERRAIN_HIT_TYPE_FACE | TERRAIN_HIT_TYPE_SECOND_NORMAL;
                TerI->hit_time = candidate_time;
                TerI->movement_normal.x = surface->normals[1].x;
                TerI->movement_normal.y = surface->normals[1].y;
                TerI->movement_normal.z = surface->normals[1].z;
            }
            collision_found = 1;
            TerI->shape_adjusted = (surface->normal_flags >> 1) & 1;
        }
    }

    if (TerI->collision_radius != 0.0f) {
        int vertex_mask;
        int hit;
        TerI->working_surface = surface;
        vertex_mask = 0xf;
        DeRotateTerrain(surface);

        if (primary_start >= -TerI->collision_radius) {
            if (CheckCylinder(0, 1, &vertex_mask, 0xc) != 0) {
                TerI->hit_edge = TERRAIN_HIT_EDGE_0_1;
                collision_found |= 1;
                TerI->shape_adjusted = surface->normal_flags & 1;
            }
            if (CheckCylinder(2, 0, &vertex_mask, 0xa) != 0) {
                TerI->hit_edge = TERRAIN_HIT_EDGE_2_0;
                collision_found |= 1;
                TerI->shape_adjusted = surface->normal_flags & 1;
            }
        }
        hit = CheckCylinder(1, 2, &vertex_mask, 0x9);
        if (hit != 0) {
            TerI->hit_edge = TERRAIN_HIT_EDGE_1_2;
            collision_found |= 1;
            TerI->shape_adjusted = ((surface->normal_flags >> 1) | surface->normal_flags) & 1;
        }

        if (surface->normals[1].y < 65536.0f && secondary_start >= -TerI->collision_radius) {
            if (CheckCylinder(1, 3, &vertex_mask, 0x5) != 0) {
                TerI->hit_edge = TERRAIN_HIT_EDGE_1_3;
                collision_found |= 1;
                TerI->shape_adjusted = (surface->normal_flags >> 1) & 1;
            }
            hit = CheckCylinder(3, 2, &vertex_mask, 0x3);
            if (hit != 0) {
                TerI->hit_edge = TERRAIN_HIT_EDGE_3_2;
                collision_found |= 1;
                TerI->shape_adjusted = (surface->normal_flags >> 1) & 1;
            }
            if ((vertex_mask & (1 << 3)) != 0) {
                const int vertex_hit = CheckSphere(3);
                if (vertex_hit != 0) {
                    collision_found = 1;
                    TerI->shape_adjusted = (surface->normal_flags >> 1) & 1;
                }
            }
        }

        if (primary_start >= -TerI->collision_radius) {
            if ((vertex_mask & (1 << 0)) != 0) {
                const int vertex_hit = CheckSphere(0);
                if (vertex_hit != 0) {
                    collision_found = 1;
                    TerI->shape_adjusted = surface->normal_flags & 1;
                }
            }
            if ((vertex_mask & (1 << 1)) != 0) {
                const int vertex_hit = CheckSphere(1);
                if (vertex_hit != 0) {
                    collision_found = 1;
                    TerI->shape_adjusted = ((surface->normal_flags >> 1) | surface->normal_flags) & 1;
                }
            }
        }
        if ((vertex_mask & (1 << 2)) != 0) {
            const int vertex_hit = CheckSphere(2);
            if (vertex_hit != 0) {
                collision_found = 1;
                TerI->shape_adjusted = ((surface->normal_flags >> 1) | surface->normal_flags) & 1;
            }
        }
    }

    if (collision_found != 0) {
        TerI->surface = surface;
    }
    TerI->unclamped_hit_time = TerI->hit_time;
    if (TerI->hit_time < 0.0f) {
        TerI->hit_time = 0.0f;
    }
    return collision_found;
}

int HitWallSpline() {
    float time;
    float swept_time;
    float hit;
    NUVEC normal;
    NUVEC edge;
    float distance;
    float root;
    NUVEC closest;
    int i;
    normal.y = 0.0f;
    if (WallSplCount == 0) {
        return 0;
    }
    hit = 0.0f;
    for (i = 0; i < WallSplCount; i += 2) {
        float end_distance;
        float start_distance;
        if (!(NuFabs(TerI->position.x - WallSplList[i].position.x) < 64.0f &&
              NuFabs(TerI->position.z - WallSplList[i].position.z) < 64.0f)) {
            continue;
        }
        normal.x = WallSplList[i + 1].position.z - WallSplList[i].position.z;
        normal.z = WallSplList[i].position.x - WallSplList[i + 1].position.x;
        NuVecNorm(&normal, &normal);
        end_distance = ((TerI->movement.x + TerI->position.x - WallSplList[i].position.x) * normal.x) +
                       ((TerI->movement.z + TerI->position.z - WallSplList[i].position.z) * normal.z) - TerI->collision_radius;
        start_distance = ((TerI->position.x - WallSplList[i].position.x) * normal.x) +
                         ((TerI->position.z - WallSplList[i].position.z) * normal.z) - TerI->collision_radius;
        if ((end_distance < 0.0f || start_distance < 0.0f) && start_distance > -TerI->collision_radius) {
            edge.x = WallSplList[i + 1].position.x - WallSplList[i].position.x;
            edge.z = WallSplList[i + 1].position.z - WallSplList[i].position.z;
            if (start_distance < 0.0f) {
                time = start_distance;
                closest.x = TerI->position.x - (normal.x * start_distance) - (normal.x * TerI->collision_radius);
                closest.z = TerI->position.z - (normal.z * start_distance) - (normal.z * TerI->collision_radius);
            } else {
                time = start_distance / (start_distance - end_distance);
                closest.x = ((TerI->movement.x * time) + TerI->position.x) - (normal.x * TerI->collision_radius);
                closest.z = ((TerI->movement.z * time) + TerI->position.z) - (normal.z * TerI->collision_radius);
            }
            distance = ((closest.x - WallSplList[i].position.x) * edge.x) + ((closest.z - WallSplList[i].position.z) * edge.z);
            if (distance >= -0.00005f) {
                root = (-edge.x * (closest.x - WallSplList[i + 1].position.x)) - ((closest.z - WallSplList[i + 1].position.z) * edge.z);
                if (root >= -0.00005f && time < TerI->hit_time) {
                    if (start_distance > 0.0f) {
                        TerI->hit_type = TERRAIN_HIT_TYPE_FACE;
                    } else {
                        TerI->hit_type = TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_FACE;
                    }
                    TerI->hit_time = time;
                    TerrWallInfo = 1;
                    TerI->movement_normal.x = normal.x;
                    TerI->movement_normal.y = normal.y;
                    TerI->movement_normal.z = normal.z;
                    TerI->terrain_group_index = -1;
                    TerI->shape_adjusted = 4;
                    TerI->surface = NULL;
                    TerrWallTab[0] = WallSplList[i].material[0];
                    TerrWallTab[1] = WallSplList[i].material[1];
                    hit = 1.0f;
                }
            }
        }
        distance = (TerI->collision_radius + 0.005f + TerI->horizontal_movement_length) *
                   (TerI->collision_radius + 0.005f + TerI->horizontal_movement_length);
        if (!(NuFabs(WallSplList[i].position.x - TerI->position.x) < 64.0f &&
              NuFabs(WallSplList[i].position.z - TerI->position.z) < 64.0f)) {
            continue;
        }
        if (!(((WallSplList[i].position.x - TerI->position.x) * (WallSplList[i].position.x - TerI->position.x) +
               (WallSplList[i].position.z - TerI->position.z) * (WallSplList[i].position.z - TerI->position.z)) < distance)) {
            continue;
        }
        edge.x = TerI->movement.x;
        edge.y = 0.0f;
        edge.z = TerI->movement.z;
        NuVecNorm(&edge, &edge);
        distance = ((WallSplList[i].position.x - TerI->position.x) * edge.x) + ((WallSplList[i].position.z - TerI->position.z) * edge.z);
        if (distance >= 0.0f) {
            closest.x = (edge.x * distance) + TerI->position.x;
            closest.z = (edge.z * distance) + TerI->position.z;
            if ((TerI->collision_radius + 0.0005f) * (TerI->collision_radius + 0.0005f) >=
                (WallSplList[i].position.x - closest.x) * (WallSplList[i].position.x - closest.x) +
                    (WallSplList[i].position.z - closest.z) * (WallSplList[i].position.z - closest.z)) {
                root = NuFsqrt(TerI->collision_radius * TerI->collision_radius -
                               (WallSplList[i].position.x - closest.x) * (WallSplList[i].position.x - closest.x) -
                               (WallSplList[i].position.z - closest.z) * (WallSplList[i].position.z - closest.z));
                distance = distance - root;
                if (distance >= -0.0005f &&
                    distance * distance <= TerI->movement.x * TerI->movement.x + TerI->movement.z * TerI->movement.z) {
                    root = NuFsqrt(TerI->movement.x * TerI->movement.x + (TerI->movement.z * TerI->movement.z));
                    swept_time = NuFdiv(distance, root);
                    if (swept_time < 0.0f) {
                        swept_time = 0.0f;
                    }
                    if (swept_time < TerI->hit_time) {
                        normal.x = (edge.x * distance) + TerI->position.x - WallSplList[i].position.x;
                        normal.z = (edge.z * distance) + TerI->position.z - WallSplList[i].position.z;
                        NuVecNorm(&normal, &normal);
                        TerI->hit_type = 1;
                        TerI->hit_time = swept_time;
                        TerrWallInfo = 1;
                        TerI->movement_normal.x = normal.x;
                        TerI->movement_normal.y = normal.y;
                        TerI->movement_normal.z = normal.z;
                        TerI->shape_adjusted = 4;
                        TerI->terrain_group_index = -1;
                        TerI->surface = NULL;
                        TerrWallTab[0] = WallSplList[i].material[0];
                        TerrWallTab[1] = WallSplList[i].material[1];
                        hit = 1.0f;
                    }
                } else {
                    distance = (WallSplList[i].position.x - TerI->position.x) * (WallSplList[i].position.x - TerI->position.x) +
                               (WallSplList[i].position.z - TerI->position.z) * (WallSplList[i].position.z - TerI->position.z);
                    if ((TerI->collision_radius + 0.0005f) * (TerI->collision_radius + 0.0005f) >= distance) {
                        normal.x = TerI->position.x - WallSplList[i].position.x;
                        normal.z = TerI->position.z - WallSplList[i].position.z;
                        NuVecNorm(&normal, &normal);
                        TerI->hit_type = 0x11;
                        TerI->hit_time = (NuFsqrt(distance) - TerI->collision_radius) - 0.0005f;
                        TerrWallInfo = 1;
                        TerI->movement_normal.x = normal.x;
                        TerI->movement_normal.y = normal.y;
                        TerI->movement_normal.z = normal.z;
                        TerI->shape_adjusted = 4;
                        TerI->terrain_group_index = -1;
                        TerI->surface = NULL;
                        TerrWallTab[0] = WallSplList[i].material[0];
                        TerrWallTab[1] = WallSplList[i].material[1];
                        hit = 1.0f;
                    }
                }
            } else {
                distance = (WallSplList[i].position.x - TerI->position.x) * (WallSplList[i].position.x - TerI->position.x) +
                           (WallSplList[i].position.z - TerI->position.z) * (WallSplList[i].position.z - TerI->position.z);
                if ((TerI->collision_radius + 0.0005f) * (TerI->collision_radius + 0.0005f) >= distance) {
                    normal.x = TerI->position.x - WallSplList[i].position.x;
                    normal.z = TerI->position.z - WallSplList[i].position.z;
                    NuVecNorm(&normal, &normal);
                    TerI->hit_type = 0x11;
                    TerI->hit_time = (NuFsqrt(distance) - TerI->collision_radius) - 0.0005f;
                    TerrWallInfo = 1;
                    TerI->movement_normal.x = normal.x;
                    TerI->movement_normal.y = normal.y;
                    TerI->movement_normal.z = normal.z;
                    TerI->shape_adjusted = 4;
                    TerI->terrain_group_index = -1;
                    TerI->surface = NULL;
                    TerrWallTab[0] = WallSplList[i].material[0];
                    TerrWallTab[1] = WallSplList[i].material[1];
                    hit = 1.0f;
                }
            }
        } else {
            distance = (WallSplList[i].position.x - TerI->position.x) * (WallSplList[i].position.x - TerI->position.x) +
                       (WallSplList[i].position.z - TerI->position.z) * (WallSplList[i].position.z - TerI->position.z);
            if ((TerI->collision_radius + 0.0005f) * (TerI->collision_radius + 0.0005f) >= distance) {
                normal.x = TerI->position.x - WallSplList[i].position.x;
                normal.z = TerI->position.z - WallSplList[i].position.z;
                NuVecNorm(&normal, &normal);
                TerI->hit_type = 0x11;
                TerI->hit_time = (NuFsqrt(distance) - TerI->collision_radius) - 0.0005f;
                TerrWallInfo = 1;
                TerI->movement_normal.x = normal.x;
                TerI->movement_normal.y = normal.y;
                TerI->movement_normal.z = normal.z;
                TerI->shape_adjusted = 4;
                TerI->terrain_group_index = -1;
                TerI->surface = NULL;
                TerrWallTab[0] = WallSplList[i].material[0];
                TerrWallTab[1] = WallSplList[i].material[1];
                hit = 1.0f;
            }
        }
    }
    TerI->unclamped_hit_time = TerI->hit_time;
    if (TerI->hit_time < 0.0f) {
        TerI->hit_time = 0.0f;
    }
    return hit;
}

int HitTerrain() {
    float primary_start_distance = 0.0f;
    float secondary_start_distance = 0.0f;
    float secondary_end_distance = 0.0f;
    i16 *scan = (i16 *)(TerrOverRideScan);
    float radius;
    int collision_found;
    int sphere_index;
    if (scan == NULL) {
        scan = (i16 *)(TerI->scan_list_storage);
    }

    radius = TerI->collision_radius;
    collision_found = 0;
    TerI->shape_adjusted = 0;
    TerI->hit_type = TERRAIN_HIT_TYPE_NONE;
    TerI->hit_time = 999.9f;
    TerI->terrain_group_index = -1;

    HitWallSpline();

    TerI->horizontal_movement_length = NuFsqrt(TerI->movement.x * TerI->movement.x + TerI->movement.z * TerI->movement.z);

    for (;;) {
        while (scan[0] > 0) {
            TERRAIN_POLYGON_INFO **entry = (TERRAIN_POLYGON_INFO **)(scan + 2);
            int count;
            TerI->local_start.x = TerI->position.x - CurrentTerrain->groups[scan[1]].origin.x;
            TerI->local_start.y = TerI->position.y - CurrentTerrain->groups[scan[1]].origin.y;
            TerI->local_start.z = TerI->position.z - CurrentTerrain->groups[scan[1]].origin.z;
            TerI->local_end.x = TerI->movement.x + TerI->position.x - CurrentTerrain->groups[scan[1]].origin.x;
            TerI->local_end.y = TerI->movement.y + TerI->position.y - CurrentTerrain->groups[scan[1]].origin.y;
            TerI->local_end.z = TerI->movement.z + TerI->position.z - CurrentTerrain->groups[scan[1]].origin.z;

            for (count = scan[0]; count > 0; --count, ++entry) {
                TERRAIN_POLYGON_INFO *surface = *entry;
                int crosses_surface = 0;
                const float primary_end_distance = ((TerI->local_end.y - surface->vertices[0].y) * surface->normals[0].y +
                                                    (TerI->local_end.z - surface->vertices[0].z) * surface->normals[0].z +
                                                    (TerI->local_end.x - surface->vertices[0].x) * surface->normals[0].x) -
                                                   radius - TerI->compare_epsilon;
                if (primary_end_distance < 0.0f) {
                    primary_start_distance = ((TerI->local_start.y - surface->vertices[0].y) * surface->normals[0].y +
                                              (TerI->local_start.z - surface->vertices[0].z) * surface->normals[0].z +
                                              (TerI->local_start.x - surface->vertices[0].x) * surface->normals[0].x) -
                                             radius;
                    if (primary_start_distance > -radius) {
                        crosses_surface = 1;
                    }
                }
                if (surface->normals[1].y < 65536.0f) {
                    secondary_end_distance = ((TerI->local_end.y - surface->vertices[3].y) * surface->normals[1].y +
                                              (TerI->local_end.z - surface->vertices[3].z) * surface->normals[1].z +
                                              (TerI->local_end.x - surface->vertices[3].x) * surface->normals[1].x) -
                                             radius - TerI->compare_epsilon;
                    if (secondary_end_distance < 0.0f) {
                        secondary_start_distance = ((TerI->local_start.y - surface->vertices[3].y) * surface->normals[1].y +
                                                    (TerI->local_start.z - surface->vertices[3].z) * surface->normals[1].z +
                                                    (TerI->local_start.x - surface->vertices[3].x) * surface->normals[1].x) -
                                                   radius;
                        if (secondary_start_distance > -radius) {
                            crosses_surface = 1;
                        }
                    }
                }

                if (crosses_surface != 0) {
                    const int hit =
                        HitPoly(primary_start_distance, primary_end_distance, secondary_start_distance, secondary_end_distance, surface);
                    if (hit != 0) {
                        TerI->terrain_group_index = scan[1];
                        collision_found = 1;
                        if ((TerI->hit_type & TERRAIN_HIT_TYPE_SECOND_NORMAL) != 0 &&
                            (TerI->surface->flags & TERRAIN_SHAPE_FLAG_MATERIAL_ALIAS) != 0) {
                            PlatCrush = TerI->surface->material[0] + 1;
                        }
                    }
                }
            }
            scan = (i16 *)(entry);
        }

        if (scan[0] >= 0) {
            break;
        }
        do {
            scan += abs(scan[0]) * 2 + 2;
        } while (scan[0] < 0);
    }

    for (sphere_index = 0; sphere_index < curSphereter; ++sphere_index) {
        NUVEC sphere_position = SphereData[sphere_index].position;
        sphere_position.y = TerI->inverse_object_scale * sphere_position.y - TerI->object_scale * TerI->collision_radius;
        DeRotatePoint(&sphere_position);
        collision_found |= CheckSphereTer(&sphere_position, SphereData[sphere_index].radius);
    }

    if (TerI->hit_type != TERRAIN_HIT_TYPE_NONE && TerI->terrain_group_index != -1) {
        if (CurrentTerrain->groups[TerI->terrain_group_index].chunk_type == TERRAIN_CHUNK_GROUP_SECONDARY) {
            plathitid = CurrentTerrain->groups[TerI->terrain_group_index].scene_index;
        }
    }

    TerrOverRideScan = NULL;
    return collision_found;
}

void ScanWallSplineTerrain(int scan_type, int terrain_mask, int scan_flags) {
    i16 *terminator;
    float min_x;
    float min_y;
    float min_z;
    float max_x;
    float max_y;
    float max_z;
    float scan_radius;
    TERRAIN_SPATIAL_NODE *node;
    WallSplinesOnly = 0;
    ScaleTerrain = ScaleTerrainT1;
    terminator = (i16 *)(TerI->scan_list_storage);
    platinrange = 0;
    TerI->scan_group_index = -1;
    switch (TerI->scan_result) {
        default:
            scan_radius =
                NuFsqrt(TerI->movement.x * TerI->movement.x + TerI->movement.y * TerI->movement.y + TerI->movement.z * TerI->movement.z);
            scan_radius = TerI->collision_radius + 0.1f + scan_radius;
            max_x = TerI->position.x + 0.05f + scan_radius;
            max_y = TerI->position.y + 0.05f + TerI->object_scale * scan_radius;
            max_z = TerI->position.z + 0.05f + scan_radius;
            min_x = TerI->position.x - 0.05f - scan_radius;
            min_y = TerI->position.y - 0.05f - TerI->object_scale * scan_radius;
            min_z = TerI->position.z - 0.05f - scan_radius;
            break;
        case 1:
            if (TerI->movement.x > 0.0f) {
                min_x = TerI->position.x - 0.02f - TerI->collision_radius;
                max_x = TerI->position.x + TerI->movement.x + 0.02f + TerI->collision_radius;
            } else {
                min_x = TerI->position.x + TerI->movement.x - 0.02f - TerI->collision_radius;
                max_x = TerI->position.x + 0.02f + TerI->collision_radius;
            }
            if (TerI->movement.y > 0.0f) {
                min_y = TerI->position.y - 0.02f - TerI->collision_radius;
                max_y = TerI->position.y + TerI->movement.y + 0.02f + TerI->collision_radius;
            } else {
                min_y = TerI->position.y + TerI->movement.y - 0.02f - TerI->collision_radius;
                max_y = TerI->position.y + 0.02f + TerI->collision_radius;
            }
            if (TerI->movement.z > 0.0f) {
                min_z = TerI->position.z - 0.02f - TerI->collision_radius;
                max_z = TerI->position.z + TerI->movement.z + 0.02f + TerI->collision_radius;
            } else {
                min_z = TerI->position.z + TerI->movement.z - 0.02f - TerI->collision_radius;
                max_z = TerI->position.z + 0.02f + TerI->collision_radius;
            }
            NuFsqrt((min_x - max_x) * (min_x - max_x) + (min_y - max_y) * (min_y - max_y) + (min_z - max_z) * (min_z - max_z));
            break;
    }
    terminator[0] = 0;
    terminator[1] = 0;
    min_x -= 0.02f;
    min_z -= 0.02f;
    WallSplCount = 0;
    node = CurrentTerrain->spatial_nodes;
    max_x += 0.02f;
    max_z += 0.02f;
    for (; node != NULL; node = ((TERRAIN_SPATIAL_CHUNK *)((u8 *)node - offsetof(TERRAIN_SPATIAL_CHUNK, node)))->previous) {
        const u8 *material_bytes = (const u8 *)(&node->material_mask);
        int material[2];
        int first;
        if (material_bytes[1] != 0 && (material_bytes[1] & terrain_mask) == 0) {
            continue;
        }
        material[0] = material_bytes[0];
        material[1] = material_bytes[1];
        for (first = 0; first < node->point_count; first += 16) {
            int end;
            int i;
            if (node->points[first].y != 2147483648.0f) {
                if (node->points[first + 1].y >= min_x && node->points[first].y <= max_x && node->points[first + 3].y >= min_z &&
                    node->points[first + 2].y <= max_z) {
                    end = first + 16;
                    if (end > node->point_count) {
                        end = node->point_count;
                    }
                } else {
                    end = 0;
                }
            } else {
                end = node->point_count;
            }
            for (i = first; i < end; ++i) {
                if (((node->points[i].x >= min_x && node->points[i + 1].x <= max_x) ||
                     (node->points[i + 1].x >= min_x && node->points[i].x <= max_x)) &&
                    ((node->points[i].z >= min_z && node->points[i + 1].z <= max_z) ||
                     (node->points[i + 1].z >= min_z && node->points[i].z <= max_z)) &&
                    WallSplCount < 64) {
                    WallSplList[WallSplCount].position = node->points[i];
                    WallSplList[WallSplCount].material[0] = material[0];
                    WallSplList[WallSplCount].material[1] = material[1];
                    WallSplList[WallSplCount].material[2] = 0;
                    WallSplList[WallSplCount].material[3] = 0;
                    ++WallSplCount;
                    WallSplList[WallSplCount].position = node->points[i + 1];
                    WallSplList[WallSplCount].material[0] = material[0];
                    WallSplList[WallSplCount].material[1] = material[1];
                    WallSplList[WallSplCount].material[2] = 0;
                    WallSplList[WallSplCount].material[3] = 0;
                    ++WallSplCount;
                }
            }
        }
    }
    TerrOverRideScan = NULL;
}

void ScanTerrain(int scan_type, int terrain_mask, int scan_flags) {
    NUVEC4 vertices[4];
    int scaled_shape_count = 0;
    TERRAIN_SCAN_WORD *group_header;
    TERRAIN_SCAN_WORD *cursor;
    TERRAIN_SCAN_WORD *limit;
    int group_shape_count;
    int index;
    int shape_count;
    float local_min_x;
    float local_min_y;
    float local_min_z;
    float local_max_x;
    float local_max_y;
    float local_max_z;
    const i16 *indices;
    float inverse;
    TERRAIN_POLYGON_INFO *shape;
    int i;
    TERRAIN_GROUP *group;
    TERRAIN_GROUP *terrain_groups;
    float min_x;
    float min_y;
    float min_z;
    float max_x;
    float max_y;
    float max_z;
    float scan_radius;
    TERRAIN_SPATIAL_NODE *node;

    if (WallSplinesOnly != 0) {
        ScanWallSplineTerrain(scan_type, terrain_mask, scan_flags);
        return;
    }

    ScaleTerrain = ScaleTerrainT1;
    cursor = &TerI->scan_words[1];
    limit = cursor + 508;
    group_header = TerI->scan_words;
    TerI->scan_group_index = -1;
    group_shape_count = 0;
    platinrange = 0;

    terrain_groups = CurrentTerrain->groups;

    switch (TerI->scan_result) {
        default:
            scan_radius =
                NuFsqrt(TerI->movement.x * TerI->movement.x + TerI->movement.y * TerI->movement.y + TerI->movement.z * TerI->movement.z);
            scan_radius = TerI->collision_radius + 0.1f + scan_radius;
            max_x = TerI->position.x + 0.05f + scan_radius;
            max_y = TerI->position.y + 0.05f + TerI->object_scale * scan_radius;
            max_z = TerI->position.z + 0.05f + scan_radius;
            min_x = TerI->position.x - 0.05f - scan_radius;
            min_y = TerI->position.y - 0.05f - TerI->object_scale * scan_radius;
            min_z = TerI->position.z - 0.05f - scan_radius;
            break;
        case 1:
            if (TerI->movement.x > 0.0f) {
                min_x = TerI->position.x - 0.02f - TerI->collision_radius;
                max_x = TerI->position.x + TerI->movement.x + 0.02f + TerI->collision_radius;
            } else {
                min_x = TerI->position.x + TerI->movement.x - 0.02f - TerI->collision_radius;
                max_x = TerI->position.x + 0.02f + TerI->collision_radius;
            }
            if (TerI->movement.y > 0.0f) {
                min_y = TerI->position.y - 0.02f - TerI->collision_radius;
                max_y = TerI->position.y + TerI->movement.y + 0.02f + TerI->collision_radius;
            } else {
                min_y = TerI->position.y + TerI->movement.y - 0.02f - TerI->collision_radius;
                max_y = TerI->position.y + 0.02f + TerI->collision_radius;
            }
            if (TerI->movement.z > 0.0f) {
                min_z = TerI->position.z - 0.02f - TerI->collision_radius;
                max_z = TerI->position.z + TerI->movement.z + 0.02f + TerI->collision_radius;
            } else {
                min_z = TerI->position.z + TerI->movement.z - 0.02f - TerI->collision_radius;
                max_z = TerI->position.z + 0.02f + TerI->collision_radius;
            }
            scan_radius = (min_x - max_x) * (min_x - max_x) + (min_y - max_y) * (min_y - max_y) + (min_z - max_z) * (min_z - max_z);
            scan_radius = NuFsqrt(scan_radius);
            break;
    }
    if (TerI->object_scale > 1.0f) {
        scan_radius += (TerI->object_scale - 1.0f) * TerI->collision_radius;
    }

    for (index = 0; index < CurrentTerrain->used_cell_count; ++index) {
        if (!(max_x >= CurrentTerrain->cells[index].min_x && max_z >= CurrentTerrain->cells[index].min_z &&
              min_x <= CurrentTerrain->cells[index].max_x && min_z <= CurrentTerrain->cells[index].max_z)) {
            continue;
        }

        indices = CurrentTerrain->group_indices + CurrentTerrain->cells[index].first_group;
        for (i = 0; i < CurrentTerrain->cells[index].group_count; ++i, ++indices) {
            group = &terrain_groups[*indices];
            if (max_x >= group->bounds_min.x && max_y >= group->bounds_min.y && max_z >= group->bounds_min.z &&
                min_x <= group->bounds_max.x && min_y < group->bounds_max.y && min_z < group->bounds_max.z && group->chunk_type != -1) {
                TERRAIN_SKIN_STREAM *batch;
                local_max_x = max_x - group->origin.x;
                local_max_y = max_y - group->origin.y;
                local_max_z = max_z - group->origin.z;
                local_min_x = min_x - group->origin.x;
                local_min_y = min_y - group->origin.y;
                local_min_z = min_z - group->origin.z;

                if (group->scene_index < 0) {
                    TerrainSkinAllocate(group);
                }

                batch = group->data;
                while (batch->header.kind >= 0) {
                    shape_count = batch->header.count;
                    shape = batch->polygons;
                    if (local_max_x >= batch->header.min_x && local_min_x < batch->header.max_x) {
                        if (local_max_z >= batch->header.min_z && local_min_z < batch->header.max_z) {
                            for (; shape_count > 0; --shape_count, ++shape) {
                                if (local_max_x >= shape->min_x && local_min_x < shape->max_x && local_max_z >= shape->min_z &&
                                    local_min_z < shape->max_z && local_max_y >= shape->min_y && local_min_y < shape->max_y &&
                                    cursor < limit && (shape->material[1] == 0 || (shape->material[1] & terrain_mask) != 0) &&
                                    (shape->flags & scan_flags) != 0x40) {
                                    TERRAIN_STORE_SCAN_SHAPE(shape, group);
                                }
                            }
                            batch = (TERRAIN_SKIN_STREAM *)shape;
                        } else {
                            batch = (TERRAIN_SKIN_STREAM *)(shape + shape_count);
                        }
                    } else {
                        batch = (TERRAIN_SKIN_STREAM *)(shape + shape_count);
                    }
                }
                if (group_shape_count != 0) {
                    group_header->header.shape_count = (i16)group_shape_count;
                    group_header->header.terrain_group = *indices;
                    group_header = cursor;
                    cursor++;
                    group_shape_count = 0;
                }
            }
        }
    }

    if (curPickInst != 0) {
        for (index = 0; index < curPickInst; ++index) {
            group = &terrain_groups[CurrentTerrain->max_groups + index];
            local_max_x = max_x - group->origin.x;
            local_max_y = max_y - group->origin.y;
            local_max_z = max_z - group->origin.z;
            local_min_x = min_x - group->origin.x;
            local_min_y = min_y - group->origin.y;
            local_min_z = min_z - group->origin.z;
            if (local_max_x >= group->bounds_min.x && local_max_y >= group->bounds_min.y && local_max_z >= group->bounds_min.z &&
                local_min_x <= group->bounds_max.x && local_min_y < group->bounds_max.y && local_min_z < group->bounds_max.z &&
                group->chunk_type != -1) {
                TERRAIN_SKIN_STREAM *batch = group->data;
                while (batch->header.kind >= 0) {
                    shape_count = batch->header.count;
                    shape = batch->polygons;
                    if (local_max_x >= batch->header.min_x && local_min_x < batch->header.max_x) {
                        if (local_max_z >= batch->header.min_z && local_min_z < batch->header.max_z) {
                            for (; shape_count > 0; --shape_count, ++shape) {
                                if (local_max_x >= shape->min_x && local_min_x < shape->max_x && local_max_z >= shape->min_z &&
                                    local_min_z < shape->max_z && local_max_y >= shape->min_y && local_min_y < shape->max_y &&
                                    cursor < limit && (shape->material[1] == 0 || (shape->material[1] & terrain_mask) != 0) &&
                                    (shape->flags & scan_flags) != 0x40) {
                                    TERRAIN_STORE_SCAN_SHAPE(shape, group);
                                }
                            }
                            batch = (TERRAIN_SKIN_STREAM *)shape;
                        } else {
                            batch = (TERRAIN_SKIN_STREAM *)(shape + shape_count);
                        }
                    } else {
                        batch = (TERRAIN_SKIN_STREAM *)(shape + shape_count);
                    }
                }
                if (group_shape_count != 0) {
                    group_header->header.shape_count = (i16)group_shape_count;
                    group_header->header.terrain_group = (i16)(CurrentTerrain->max_groups + index);
                    group_header = cursor;
                    cursor++;
                    group_shape_count = 0;
                }
            }
        }
    }
    TerI->scan_list = group_header;
    min_x -= 0.05f;
    max_x += 0.05f;
    min_y -= 0.05f;
    max_y += 0.05f;
    min_z -= 0.05f;
    max_z += 0.05f;
    if (scan_type != 0) {
        if (min_x > CurrentTerrain->platform_query_min_x && max_x < CurrentTerrain->platform_query_max_x &&
            min_z > CurrentTerrain->platform_query_min_z && max_z < CurrentTerrain->platform_query_max_z) {
            indices = CurrentTerrain->active_platform_groups;
            i = CurrentTerrain->active_platform_count;
        } else {
            indices = CurrentTerrain->group_indices + CurrentTerrain->platform_cell.first_group;
            i = CurrentTerrain->platform_cell.group_count;
        }
        for (; i > 0; --i, ++indices) {
            const int group_index = *indices;
            int visible;
            group = &terrain_groups[group_index];
            if (group->origin.x - group->radius > max_x || group->origin.x + group->radius < min_x ||
                group->origin.z - group->radius > max_z || group->origin.z + group->radius < min_z) {
                continue;
            }
            visible = 1;
            if (TERRAIN_GROUP_PLATFORM(group).instance_flags != NULL) {
                if (TERRAIN_GROUP_PLATFORM(group).display_list_backed) {
                    visible = *TERRAIN_GROUP_PLATFORM(group).instance_flags & 2;
                } else if ((*TERRAIN_GROUP_PLATFORM(group).instance_flags & 1) == 0) {
                    visible = 0;
                }
            }
            if (!visible) {
                continue;
            }
            if (TERRAIN_GROUP_MATRIX(group) != NULL) {
                if (TERRAIN_GROUP_MATRIX(group)->_30 > TERRAIN_GROUP_PLATFORM(group).previous_matrix._30) {
                    local_min_x = min_x - group->origin.x;
                    local_max_x =
                        (TERRAIN_GROUP_MATRIX(group)->_30 - TERRAIN_GROUP_PLATFORM(group).previous_matrix._30) + max_x - group->origin.x;
                } else {
                    local_max_x = max_x - group->origin.x;
                    local_min_x =
                        (TERRAIN_GROUP_MATRIX(group)->_30 - TERRAIN_GROUP_PLATFORM(group).previous_matrix._30) + min_x - group->origin.x;
                }
                if (TERRAIN_GROUP_MATRIX(group)->_31 > TERRAIN_GROUP_PLATFORM(group).previous_matrix._31) {
                    local_min_y = min_y - group->origin.y;
                    local_max_y =
                        (TERRAIN_GROUP_MATRIX(group)->_31 - TERRAIN_GROUP_PLATFORM(group).previous_matrix._31) + max_y - group->origin.y;
                } else {
                    local_max_y = max_y - group->origin.y;
                    local_min_y =
                        (TERRAIN_GROUP_MATRIX(group)->_31 - TERRAIN_GROUP_PLATFORM(group).previous_matrix._31) + min_y - group->origin.y;
                }
                if (TERRAIN_GROUP_MATRIX(group)->_32 > TERRAIN_GROUP_PLATFORM(group).previous_matrix._32) {
                    local_min_z = min_z - group->origin.z;
                    local_max_z =
                        (TERRAIN_GROUP_MATRIX(group)->_32 - TERRAIN_GROUP_PLATFORM(group).previous_matrix._32) + max_z - group->origin.z;
                } else {
                    local_max_z = max_z - group->origin.z;
                    local_min_z =
                        (TERRAIN_GROUP_MATRIX(group)->_32 - TERRAIN_GROUP_PLATFORM(group).previous_matrix._32) + min_z - group->origin.z;
                }
            } else {
                local_max_x = max_x - group->origin.x;
                local_min_x = min_x - group->origin.x;
                local_max_y = max_y - group->origin.y;
                local_min_y = min_y - group->origin.y;
                local_max_z = max_z - group->origin.z;
                local_min_z = min_z - group->origin.z;
            }
            if (TERRAIN_GROUP_PLATFORM(group).rotating) {
                TERRAIN_SKIN_STREAM *batch;
                float y;
                float x;
                float z;
                float reach;
                z = (min_z + max_z) * 0.5f - group->origin.z;
                y = (min_y + max_y) * 0.5f - group->origin.y;
                x = (min_x + max_x) * 0.5f - group->origin.x;
                inverse = x * x + y * y + z * z;
                if (group->chunk_type == -1) {
                    continue;
                }
                reach = scan_radius + group->radius;
                if (!(inverse < reach * reach)) {
                    continue;
                }
                batch = group->data;
                while (batch->header.kind >= 0) {
                    shape_count = batch->header.count;
                    shape = batch->polygons;
                    for (; shape_count > 0; --shape_count, ++shape) {
                        if (cursor >= limit) {
                            continue;
                        }
                        if (shape->material[1] != 0 && (shape->material[1] & terrain_mask) == 0) {
                            continue;
                        }
                        if ((shape->flags & scan_flags) == 0x40) {
                            continue;
                        }
                        vertices[0].x = shape->vertices[0].x;
                        vertices[0].y = shape->vertices[0].y;
                        vertices[0].z = shape->vertices[0].z;
                        vertices[0].w = 0.0f;
                        vertices[1].x = shape->vertices[1].x;
                        vertices[1].y = shape->vertices[1].y;
                        vertices[1].z = shape->vertices[1].z;
                        vertices[1].w = 0.0f;
                        vertices[2].x = shape->vertices[2].x;
                        vertices[2].y = shape->vertices[2].y;
                        vertices[2].z = shape->vertices[2].z;
                        vertices[2].w = 0.0f;
                        NuVec4MtxTransformVU0x3(vertices, vertices, TERRAIN_GROUP_MATRIX(group));
                        if (shape->normals[1].y < 65535.0f) {
                            vertices[3].x = shape->vertices[3].x;
                            vertices[3].y = shape->vertices[3].y;
                            vertices[3].z = shape->vertices[3].z;
                            vertices[3].w = 0.0f;
                            NuVec4MtxTransformVU0(&vertices[3], &vertices[3], TERRAIN_GROUP_MATRIX(group));
                        } else {
                            vertices[3] = vertices[2];
                        }
                        if (!(vertices[0].x > local_min_x || vertices[1].x > local_min_x || vertices[2].x > local_min_x ||
                              vertices[3].x > local_min_x)) {
                            continue;
                        }
                        if (!(vertices[0].x < local_max_x || vertices[1].x < local_max_x || vertices[2].x < local_max_x ||
                              vertices[3].x < local_max_x)) {
                            continue;
                        }
                        if (!(vertices[0].z > local_min_z || vertices[1].z > local_min_z || vertices[2].z > local_min_z ||
                              vertices[3].z > local_min_z)) {
                            continue;
                        }
                        if (!(vertices[0].z < local_max_z || vertices[1].z < local_max_z || vertices[2].z < local_max_z ||
                              vertices[3].z < local_max_z)) {
                            continue;
                        }
                        ScaleTerrain[scaled_shape_count].material[0] = shape->material[0];
                        ScaleTerrain[scaled_shape_count].material[1] = shape->material[1];
                        ScaleTerrain[scaled_shape_count].flags = shape->flags;
                        ScaleTerrain[scaled_shape_count].normal_flags = shape->normal_flags;
                        platinrange = 1;
                        ScaleTerrain[scaled_shape_count].vertices[0].x = vertices[0].x;
                        ScaleTerrain[scaled_shape_count].vertices[0].z = vertices[0].z;
                        ScaleTerrain[scaled_shape_count].vertices[0].y =
                            (vertices[0].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;
                        ScaleTerrain[scaled_shape_count].vertices[1].x = vertices[1].x;
                        ScaleTerrain[scaled_shape_count].vertices[1].z = vertices[1].z;
                        ScaleTerrain[scaled_shape_count].vertices[1].y =
                            (vertices[1].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;
                        ScaleTerrain[scaled_shape_count].vertices[2].x = vertices[2].x;
                        ScaleTerrain[scaled_shape_count].vertices[2].z = vertices[2].z;
                        ScaleTerrain[scaled_shape_count].vertices[2].y =
                            (vertices[2].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;
                        if (shape->normals[1].y < 65535.0f) {
                            ScaleTerrain[scaled_shape_count].vertices[3].x = vertices[3].x;
                            ScaleTerrain[scaled_shape_count].vertices[3].z = vertices[3].z;
                            ScaleTerrain[scaled_shape_count].vertices[3].y =
                                (vertices[3].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;
                            vertices[0].x = ScaleTerrain[scaled_shape_count].vertices[1].x - ScaleTerrain[scaled_shape_count].vertices[3].x;
                            vertices[0].y = ScaleTerrain[scaled_shape_count].vertices[1].y - ScaleTerrain[scaled_shape_count].vertices[3].y;
                            vertices[0].z = ScaleTerrain[scaled_shape_count].vertices[1].z - ScaleTerrain[scaled_shape_count].vertices[3].z;
                            vertices[1].x = ScaleTerrain[scaled_shape_count].vertices[2].x - ScaleTerrain[scaled_shape_count].vertices[3].x;
                            vertices[1].y = ScaleTerrain[scaled_shape_count].vertices[2].y - ScaleTerrain[scaled_shape_count].vertices[3].y;
                            vertices[1].z = ScaleTerrain[scaled_shape_count].vertices[2].z - ScaleTerrain[scaled_shape_count].vertices[3].z;
                            ScaleTerrain[scaled_shape_count].normals[1] = TerCrossProduct((NUVEC *)&vertices[0].x, (NUVEC *)&vertices[1].x);
                            inverse = NuFdiv(
                                1.0f,
                                NuFsqrt(ScaleTerrain[scaled_shape_count].normals[1].x * ScaleTerrain[scaled_shape_count].normals[1].x +
                                        ScaleTerrain[scaled_shape_count].normals[1].y * ScaleTerrain[scaled_shape_count].normals[1].y +
                                        ScaleTerrain[scaled_shape_count].normals[1].z * ScaleTerrain[scaled_shape_count].normals[1].z));
                            ScaleTerrain[scaled_shape_count].normals[1].x *= inverse;
                            ScaleTerrain[scaled_shape_count].normals[1].y *= inverse;
                            ScaleTerrain[scaled_shape_count].normals[1].z *= inverse;
                        } else {
                            ScaleTerrain[scaled_shape_count].normals[1].y = 65536.0f;
                        }
                        vertices[0].x = ScaleTerrain[scaled_shape_count].vertices[2].x - ScaleTerrain[scaled_shape_count].vertices[0].x;
                        vertices[0].y = ScaleTerrain[scaled_shape_count].vertices[2].y - ScaleTerrain[scaled_shape_count].vertices[0].y;
                        vertices[0].z = ScaleTerrain[scaled_shape_count].vertices[2].z - ScaleTerrain[scaled_shape_count].vertices[0].z;
                        vertices[1].x = ScaleTerrain[scaled_shape_count].vertices[1].x - ScaleTerrain[scaled_shape_count].vertices[0].x;
                        vertices[1].y = ScaleTerrain[scaled_shape_count].vertices[1].y - ScaleTerrain[scaled_shape_count].vertices[0].y;
                        vertices[1].z = ScaleTerrain[scaled_shape_count].vertices[1].z - ScaleTerrain[scaled_shape_count].vertices[0].z;
                        ScaleTerrain[scaled_shape_count].normals[0] = TerCrossProduct((NUVEC *)&vertices[0].x, (NUVEC *)&vertices[1].x);
                        inverse = NuFdiv(
                            1.0f, NuFsqrt(ScaleTerrain[scaled_shape_count].normals[0].x * ScaleTerrain[scaled_shape_count].normals[0].x +
                                          ScaleTerrain[scaled_shape_count].normals[0].y * ScaleTerrain[scaled_shape_count].normals[0].y +
                                          ScaleTerrain[scaled_shape_count].normals[0].z * ScaleTerrain[scaled_shape_count].normals[0].z));
                        ScaleTerrain[scaled_shape_count].normals[0].x *= inverse;
                        ScaleTerrain[scaled_shape_count].normals[0].y *= inverse;
                        ScaleTerrain[scaled_shape_count].normals[0].z *= inverse;
                        (cursor++)->shape = &ScaleTerrain[scaled_shape_count];
                        ++group_shape_count;
                        ++scaled_shape_count;
                    }
                    batch = (TERRAIN_SKIN_STREAM *)(shape);
                }
                if (group_shape_count != 0) {
                    group_header->header.shape_count = (i16)group_shape_count;
                    group_header->header.terrain_group = group_index;
                    group_header = cursor;
                    cursor++;
                    group_shape_count = 0;
                }
            } else {
                TERRAIN_SKIN_STREAM *batch;
                if (!(local_max_x >= group->bounds_min.x && local_max_y >= group->bounds_min.y && local_max_z >= group->bounds_min.z &&
                      local_min_x <= group->bounds_max.x && local_min_y < group->bounds_max.y && local_min_z < group->bounds_max.z) ||
                    group->chunk_type == -1) {
                    continue;
                }
                batch = group->data;
                while (batch->header.kind >= 0) {
                    shape_count = batch->header.count;
                    shape = batch->polygons;
                    if (local_max_x >= batch->header.min_x && local_min_x < batch->header.max_x) {
                        if (local_max_z >= batch->header.min_z && local_min_z < batch->header.max_z) {
                            for (; shape_count > 0; --shape_count, ++shape) {
                                if (local_max_x >= shape->min_x && local_min_x < shape->max_x && local_max_z >= shape->min_z &&
                                    local_min_z < shape->max_z && local_max_y >= shape->min_y && local_min_y < shape->max_y &&
                                    cursor < limit && (shape->material[1] == 0 || (shape->material[1] & terrain_mask) != 0) &&
                                    (shape->flags & scan_flags) != 0x40) {
                                    platinrange = 1;
                                    TERRAIN_STORE_SCAN_SHAPE(shape, group);
                                }
                            }
                            batch = (TERRAIN_SKIN_STREAM *)shape;
                        } else {
                            batch = (TERRAIN_SKIN_STREAM *)(shape + shape_count);
                        }
                    } else {
                        batch = (TERRAIN_SKIN_STREAM *)(shape + shape_count);
                    }
                }
                if (group_shape_count != 0) {
                    group_header->header.shape_count = (i16)group_shape_count;
                    group_header->header.terrain_group = group_index;
                    group_header = cursor;
                    cursor++;
                    group_shape_count = 0;
                }
            }
        }
    }

    group_header->header.shape_count = 0;
    group_header->header.terrain_group = 0;
    min_x -= 0.02f;
    min_z -= 0.02f;
    WallSplCount = 0;
    node = CurrentTerrain->spatial_nodes;
    max_x += 0.02f;
    max_z += 0.02f;
    if (IgnoreWallSplines != 0) {
        IgnoreWallSplines = 0;
    } else {
        for (; node != NULL; node = ((TERRAIN_SPATIAL_CHUNK *)((u8 *)node - offsetof(TERRAIN_SPATIAL_CHUNK, node)))->previous) {
            const u8 *material_bytes = (const u8 *)(&node->material_mask);
            int material[2];
            if (material_bytes[1] != 0 && (material_bytes[1] & terrain_mask) == 0) {
                continue;
            }
            material[0] = material_bytes[0];
            material[1] = material_bytes[1];
            for (index = 0; index < node->point_count; index += 16) {
                int end;
                if (node->points[index].y != 2147483648.0f) {
                    if (node->points[index + 1].y >= min_x && node->points[index].y <= max_x && node->points[index + 3].y >= min_z &&
                        node->points[index + 2].y <= max_z) {
                        end = index + 16;
                        if (end > node->point_count) {
                            end = node->point_count;
                        }
                    } else {
                        end = 0;
                    }
                } else {
                    end = node->point_count;
                }
                for (i = index; i < end; ++i) {
                    if (((node->points[i].x >= min_x && node->points[i + 1].x <= max_x) ||
                         (node->points[i + 1].x >= min_x && node->points[i].x <= max_x)) &&
                        ((node->points[i].z >= min_z && node->points[i + 1].z <= max_z) ||
                         (node->points[i + 1].z >= min_z && node->points[i].z <= max_z)) &&
                        WallSplCount < 64) {
                        WallSplList[WallSplCount].position = node->points[i];
                        WallSplList[WallSplCount].material[0] = material[0];
                        WallSplList[WallSplCount].material[1] = material[1];
                        WallSplList[WallSplCount].material[2] = 0;
                        WallSplList[WallSplCount].material[3] = 0;
                        ++WallSplCount;
                        WallSplList[WallSplCount].position = node->points[i + 1];
                        WallSplList[WallSplCount].material[0] = material[0];
                        WallSplList[WallSplCount].material[1] = material[1];
                        WallSplList[WallSplCount].material[2] = 0;
                        WallSplList[WallSplCount].material[3] = 0;
                        ++WallSplCount;
                    }
                }
            }
        }
    }
    TerrOverRideScan = NULL;
}

void FullDeflect(NUVEC *normal, NUVEC *movement, NUVEC *result) {
    const float deflection = -(normal->x * movement->x) - normal->z * movement->z - normal->y * movement->y + 0.0003f;
    result->x = normal->x * deflection + movement->x;
    result->y = normal->y * deflection + movement->y;
    result->z = normal->z * deflection + movement->z;
}

void FullDeflectSmallY(NUVEC *normal, NUVEC *movement, NUVEC *result) {
    const float deflection = -(normal->x * movement->x) - normal->z * movement->z - normal->y * movement->y + 0.0003f;
    result->x = normal->x * deflection + movement->x;
    result->y = normal->y * deflection * TerrWallDeflectYScale + movement->y;
    result->z = normal->z * deflection + movement->z;
}

int FullDeflectTest(NUVEC *normal, NUVEC *movement, NUVEC *result) {
    const float deflection = -(normal->x * movement->x) - normal->z * movement->z - normal->y * movement->y + 0.0003f;
    result->x = normal->x * deflection + movement->x;
    result->y = normal->y * deflection + movement->y;
    result->z = normal->z * deflection + movement->z;
    return deflection > 0.0f;
}

void FullReflect(NUVEC *normal, NUVEC *movement, NUVEC *result) {
    const float reflection = -(normal->x * movement->x) - normal->z * movement->z - normal->y * movement->y;
    result->x = normal->x * reflection * 2.0f + movement->x;
    result->y = normal->y * reflection * 2.0f + movement->y;
    result->z = normal->z * reflection * 2.0f + movement->z;
}

void NewTerrStoreAnyInfo() {
    if (TerI->surface == NULL || TerI->terrain_group_index == -1) {
        return;
    }

    if (TerI->surface->material[0] != 0) {
        TerrPolyInfo.material[0] = TerI->surface->material[0];
    }
    if (TerI->surface->material[1] != 0) {
        TerrPolyInfo.material[1] = TerI->surface->material[1];
    }
    if (TerI->surface->flags != 0) {
        TerrPolyInfo.flags = TerI->surface->flags;
    }
    if (TerI->surface->normal_flags != 0) {
        TerrPolyInfo.normal_flags = TerI->surface->normal_flags;
    }
}

void TerrainMoveImpactData() {
    switch (TerI->hit_type) {
        case TERRAIN_HIT_TYPE_FACE:
        case TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_VERTEX:
        case TERRAIN_HIT_TYPE_SPHERE:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_FACE:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_VERTEX:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_SPHERE:
            if (TerI->terrain_group_index != -1) {
                int group_index;
                NewTerrStoreAnyInfo();
                group_index = TerI->terrain_group_index;
                TerrPoly = &TerrPolyInfo;
                TerrPolyObj = group_index;
            }
            break;
    }
}

void TerrainImpactNorm() {
    TerrainMoveImpactData();

    switch (TerI->hit_type) {
        case TERRAIN_HIT_TYPE_SPHERE:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_SPHERE:
            terrhitflags |= 4;
        case TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_VERTEX:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_VERTEX: {
            NUVEC *normal = &TerI->movement_normal;
            RotateVec(normal, normal);
            // Curved hits are produced in collision-height-scaled space and
            // need to be transformed back.
            if ((TerI->hit_type & TERRAIN_HIT_TYPE_SECOND_NORMAL) == 0) {
                TerI->movement_normal.x *= TerI->inverse_collision_radius;
                TerI->movement_normal.y *= TerI->inverse_collision_radius;
                TerI->movement_normal.z *= TerI->inverse_collision_radius;
            }
        }
        case TERRAIN_HIT_TYPE_FACE:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_FACE:
            if (TerI->object_scale == 1.0f) {
                TerI->impact_normal.x = TerI->movement_normal.x;
                TerI->impact_normal.y = TerI->movement_normal.y;
                TerI->impact_normal.z = TerI->movement_normal.z;
                return;
            }
            {
                const float normal_length = NuFsqrt(TerI->movement_normal.x * TerI->movement_normal.x +
                                                    TerI->movement_normal.y * TerI->movement_normal.y * TerI->inverse_object_scale_sq +
                                                    TerI->movement_normal.z * TerI->movement_normal.z);
                const float inverse_normal_length = NuFdiv(1.0f, normal_length);
                TerI->impact_normal.x = TerI->movement_normal.x * inverse_normal_length;
                TerI->impact_normal.y = TerI->movement_normal.y * TerI->inverse_object_scale * inverse_normal_length;
                TerI->impact_normal.z = TerI->movement_normal.z * inverse_normal_length;
            }
            break;
    }
}

void RayImpact(NUVEC *movement) {
    TerrainMoveImpactData();
    switch (TerI->hit_type) {
        case TERRAIN_HIT_TYPE_FACE:
        case TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_VERTEX:
        case TERRAIN_HIT_TYPE_SPHERE:
            TerI->hit_time -= TerI->separation_epsilon;
            if (TerI->hit_time < 0.0f) {
                TerI->hit_time = 0.0f;
            }
            movement->x = TerI->movement.x * TerI->hit_time;
            movement->y = TerI->movement.y * TerI->hit_time;
            movement->z = TerI->movement.z * TerI->hit_time;
            break;
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_FACE:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_VERTEX:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_SPHERE:
            movement->x = 0.0f;
            movement->y = 0.0f;
            movement->z = 0.0f;
            break;
    }
}

void PlatformConnect(char *track_id, NUVEC *position_delta, NUVEC *movement_delta, int platform_index) {
    TERRAIN_TRACK_SLOT *track = CurTrackInfo;
    if (track != NULL) {
        track->flags |= TERRAIN_TRACK_FLAG_CONNECTED;
        track->platform_index = (i16)(platform_index);
        track->platform_contact_state = TERRAIN_TRACK_CONTACT_ACTIVE;
    } else {
        track = AllocTerrId();
        CurTrackInfo = track;
        if (track != NULL) {
            track->id = track_id;
            track->flags |= TERRAIN_TRACK_FLAG_CONNECTED;
            track->platform_index = (i16)(platform_index);
            track->platform_contact_state = TERRAIN_TRACK_CONTACT_ACTIVE;
            position_delta->y = 0.0f;
            movement_delta->y = 0.0f;
        }
    }

    castnum = CurrentTerrain->platforms[platform_index].terrain_group_index;
}

void TerrainImpact(NUVEC *position, NUVEC *movement, u8 *hit_flags) {
    float walkable_normal_y = 0.0f;
    TerrainMoveImpactData();

    if (TerI->hit_type != TERRAIN_HIT_TYPE_NONE) {
        TERRAIN_POLYGON_INFO *surface = TerI->surface;
        if (surface != NULL) {
            walkable_normal_y = TerI->movement_normal.x * surface->normals[0].x + TerI->movement_normal.y * surface->normals[0].y +
                                TerI->movement_normal.z * surface->normals[0].z;
        } else {
            walkable_normal_y = 0.707f;
        }

        if ((TerI->terrain_group_index != -1 &&
             CurrentTerrain->groups[TerI->terrain_group_index].chunk_type == TERRAIN_CHUNK_GROUP_SECONDARY)) {
            if ((TerI->hit_type & TERRAIN_HIT_TYPE_CLASS_MASK) > TERRAIN_HIT_TYPE_FACE && walkable_normal_y < 0.95f) {
                walkable_normal_y = 0.98f;
            } else {
                walkable_normal_y = 0.707f;
            }
        } else if (TerI->shape_adjusted != 0) {
            walkable_normal_y = 1.1f;
        } else {
            walkable_normal_y = -1.1f;
        }

        if (TerI->terrain_group_index >= 0 && (surface->normal_flags & TERRAIN_SURFACE_CLASS_MASK) == TERRAIN_SURFACE_CLASS_WALL_OVERRIDE) {
            TerI->position.x += TerI->movement_normal.x * 0.0015f;
            TerI->position.z += TerI->movement_normal.z * 0.0015f;
            walkable_normal_y = 1.1f;
        }
        if (wallover != 0.0f) {
            walkable_normal_y = wallover;
        }
    }

    switch (TerI->hit_type) {
        case TERRAIN_HIT_TYPE_NONE:
            hit_flags[0] = 0;
            position->x = TerI->movement.x + TerI->position.x;
            position->y = (TerI->movement.y + TerI->position.y) * TerI->object_scale - TerI->collision_radius * TerI->object_scale;
            position->z = TerI->movement.z + TerI->position.z;
            TerI->flags &= ~TERRAIN_QUERY_FLAG_PREVIOUS_NORMAL;
            break;
        case TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_VERTEX:
        case TERRAIN_HIT_TYPE_SPHERE:
            if (!(TerI->terrain_group_index >= 0 &&
                  (TerI->surface->normal_flags & TERRAIN_SURFACE_CLASS_MASK) == TERRAIN_SURFACE_CLASS_WALL_OVERRIDE)) {
                walkable_normal_y = 0.707f;
            }
            // Fall through to the shared first-normal response.
        case TERRAIN_HIT_TYPE_FACE: {
            TerI->hit_time -= TerI->separation_epsilon;
            if (TerI->hit_time < 0.0f) {
                TerI->hit_time = 0.0f;
            }

            TerI->position.x += TerI->movement.x * TerI->hit_time;
            TerI->position.y += TerI->movement.y * TerI->hit_time;
            TerI->position.z += TerI->movement.z * TerI->hit_time;
            TerI->movement.x -= TerI->movement.x * TerI->hit_time;
            TerI->movement.y -= TerI->movement.y * TerI->hit_time;
            TerI->movement.z -= TerI->movement.z * TerI->hit_time;

            if (TerI->impact_normal.y < walkable_normal_y) {
                hit_flags[0] = 0;
                terrhitflags |= TERRAIN_IMPACT_RESULT_WALL;
                if (!(TerI->terrain_group_index != -1 &&
                      CurrentTerrain->groups[TerI->terrain_group_index].chunk_type == TERRAIN_CHUNK_GROUP_SECONDARY)) {
                    terrhitflags |= TERRAIN_IMPACT_RESULT_STATIC_WALL;
                }

                TerI->position.x += TerI->movement_normal.x * 0.0006f;
                TerI->position.z += TerI->movement_normal.z * 0.0006f;
                TerI->movement.x += TerI->movement_normal.x * 0.0006f;
                TerI->movement.z += TerI->movement_normal.z * 0.0006f;
                movement->x += TerI->movement_normal.x * 0.0009f;
                movement->z += TerI->movement_normal.z * 0.0009f;

                FullDeflect(&TerI->movement_normal, &TerI->movement, &TerI->movement);
                FullDeflectSmallY(&TerI->impact_normal, movement, movement);

                if (CurTrackInfo == NULL) {
                    CurTrackInfo = AllocTerrId();
                    CurTrackInfo->id = TerI->hit_flags;
                    CurTrackInfo->flags = TERRAIN_TRACK_FLAG_NONE;
                    CurTrackInfo->platform_index = 0;
                    CurTrackInfo->platform_contact_state = TERRAIN_TRACK_CONTACT_NONE;
                }
                CurTrackInfo->wall_contact_state = TERRAIN_TRACK_CONTACT_ACTIVE;
                CurTrackInfo->impact_normal = TerI->impact_normal;
                TerrWallNorm = TerI->impact_normal;
                TerI->flags &= ~TERRAIN_QUERY_FLAG_PREVIOUS_NORMAL;
            } else {
                FullDeflect(&TerI->movement_normal, &TerI->movement, &TerI->movement);
                FullDeflect(&TerI->impact_normal, movement, movement);

                terrhitflags |= TERRAIN_IMPACT_RESULT_GROUND;
                hit_flags[0] = 1;
                hit_flags[1] = 1;
                TerI->position.y += TerI->movement_normal.y * 0.0003f;

                if ((TerI->terrain_group_index != -1 &&
                     CurrentTerrain->groups[TerI->terrain_group_index].chunk_type == TERRAIN_CHUNK_GROUP_SECONDARY)) {
                    CurrentTerrain->platforms[CurrentTerrain->groups[TerI->terrain_group_index].scene_index].flags |=
                        TERRAIN_PLATFORM_FLAG_COLLIDED;
                }
                TerI->flags &= ~TERRAIN_QUERY_FLAG_PREVIOUS_NORMAL;
            }
            break;
        }
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_VERTEX:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_SPHERE:
            walkable_normal_y = 0.707f;
            // Fall through to the shared second-normal response.
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_FACE: {
            NUVEC response_normal = TerI->movement_normal;
            if ((TerI->flags & TERRAIN_QUERY_FLAG_PREVIOUS_NORMAL) != 0) {
                if (response_normal.x * TerI->previous_movement_normal.x + response_normal.y * TerI->previous_movement_normal.y +
                        response_normal.z * TerI->previous_movement_normal.z <
                    0.0f) {
                    NUVEC corrected_normal;
                    float correction_alignment;
                    FullDeflect(&response_normal, &TerI->previous_movement_normal, &corrected_normal);
                    correction_alignment = corrected_normal.x * response_normal.x + corrected_normal.y * response_normal.y +
                                           corrected_normal.z * response_normal.z;
                    if (correction_alignment > 0.25f) {
                        response_normal.x = corrected_normal.x / correction_alignment;
                        response_normal.y = corrected_normal.y / correction_alignment;
                        response_normal.z = corrected_normal.z / correction_alignment;
                    }
                }
            }

            if (TerI->impact_normal.y < walkable_normal_y) {
                float contact_push = 0.0035f - TerI->unclamped_hit_time * 1.05f;
                float movement_push;
                TerI->position.x += response_normal.x * contact_push;
                TerI->position.y += response_normal.y * contact_push;
                TerI->position.z += response_normal.z * contact_push;
                movement_push = 0.0035f - TerI->unclamped_hit_time * 0.35f;
                TerI->movement.x += response_normal.x * movement_push;
                TerI->movement.y += response_normal.y * movement_push;
                TerI->movement.z += response_normal.z * movement_push;
                hit_flags[0] = 1;

                FullDeflect(&response_normal, &TerI->movement, &TerI->movement);
                FullDeflectSmallY(&TerI->impact_normal, movement, movement);

                if (CurTrackInfo == NULL) {
                    CurTrackInfo = AllocTerrId();
                    CurTrackInfo->id = TerI->hit_flags;
                    CurTrackInfo->flags = TERRAIN_TRACK_FLAG_NONE;
                    CurTrackInfo->platform_index = 0;
                    CurTrackInfo->platform_contact_state = TERRAIN_TRACK_CONTACT_NONE;
                }
                CurTrackInfo->wall_contact_state = TERRAIN_TRACK_CONTACT_ACTIVE;
                CurTrackInfo->impact_normal = TerI->impact_normal;
            } else {
                float contact_push = 0.0035f - TerI->unclamped_hit_time * 1.05f;
                TerI->position.x += response_normal.x * contact_push;
                TerI->position.y += response_normal.y * contact_push;
                TerI->position.z += response_normal.z * contact_push;
                TerI->position.y += response_normal.y * 0.01f;
                TerI->movement.y += response_normal.y * 0.01f;

                FullDeflect(&response_normal, &TerI->movement, &TerI->movement);
                FullDeflect(&TerI->impact_normal, movement, movement);
            }
            TerI->flags |= TERRAIN_QUERY_FLAG_PREVIOUS_NORMAL;
            TerI->previous_movement_normal = TerI->movement_normal;
            break;
        }
    }

    if (TerI->hit_type != TERRAIN_HIT_TYPE_NONE && TerI->hit_type < TERRAIN_HIT_TYPE_SECOND_NORMAL &&
        (TerI->terrain_group_index != -1 &&
         CurrentTerrain->groups[TerI->terrain_group_index].chunk_type == TERRAIN_CHUNK_GROUP_SECONDARY) &&
        TerI->impact_normal.y >= walkable_normal_y) {
        PlatformConnect((char *)(TerI->hit_flags), &TerI->movement, movement,
                        CurrentTerrain->groups[TerI->terrain_group_index].scene_index);
    }

    if (TerImpactData != NULL && *TerImpactDataCount < TerImpactDataMax && TerI->hit_type != TERRAIN_HIT_TYPE_NONE) {
        TERRAIN_IMPACT_RECORD *records = (TERRAIN_IMPACT_RECORD *)TerImpactData;
        int *count = TerImpactDataCount;
        records[*count].position.x = TerI->position.x - TerI->movement_normal.x * TerI->collision_radius;
        records[*count].position.y = (TerI->position.y - TerI->movement_normal.y * TerI->collision_radius) * TerI->object_scale;
        records[*count].position.z = TerI->position.z - TerI->movement_normal.z * TerI->collision_radius;
        records[*count].normal = TerI->movement_normal;
        if (TerI->surface != NULL) {
            records[*count].material[0] = TerI->surface->material[0];
            records[*count].material[1] = TerI->surface->material[1];
            records[*count].flags = TerI->surface->flags;
            records[*count].normal_flags = TerI->surface->normal_flags;
        } else if (TerrWallInfo != 0) {
            records[*count].material[0] = TerrWallTab[0];
            records[*count].material[1] = TerrWallTab[1];
            records[*count].flags = 0;
            records[*count].normal_flags = 0;
        }
        ++*count;
    }
}

int TerrainImpactPlatform(unsigned char *hit_flags) {
    TerrainMoveImpactData();

    switch (TerI->hit_type) {
        case TERRAIN_HIT_TYPE_NONE:
            hit_flags[0] = 0;
            TerI->position.x += TerI->movement.x;
            TerI->position.y += TerI->movement.y;
            TerI->position.z += TerI->movement.z;
            return 0;
        case TERRAIN_HIT_TYPE_FACE:
        case TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_VERTEX:
        case TERRAIN_HIT_TYPE_SPHERE:
            TerI->hit_time -= TerI->separation_epsilon;
            if (TerI->hit_time < 0.0f) {
                TerI->hit_time = 0.0f;
            }

            TerI->position.x += TerI->movement.x * TerI->hit_time;
            TerI->position.y += TerI->movement.y * TerI->hit_time;
            TerI->position.z += TerI->movement.z * TerI->hit_time;

            if (TerI->impact_normal.y < 0.707f) {
                hit_flags[0] = 0;
                return 0;
            }

            hit_flags[0] = 1;
            hit_flags[1] = 1;
            TerI->position.y += TerI->movement_normal.y * 0.004f;
            return 0;
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_FACE:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_VERTEX:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_SPHERE:
            return 1;
    }
    return 1;
}

int TerrainPlatformMoveCheck(NUVEC *position, NUVEC *normal, int platform_index, int resolve_impact, int keep_embedded_disabled) {
    const int group_index = CurrentTerrain->platforms[platform_index].terrain_group_index;
    i16 *entry = (i16 *)(TerI->scan_list);
    NUVEC saved_movement;
    i16 saved_group;
    TERRAIN_POLYGON_INFO *saved_surface;
    float saved_time;
    float saved_unclamped_time;
    u16 saved_hit_type;
    i16 saved_scan_group;
    NUVEC saved_movement_normal;
    NUVEC saved_impact_normal;
    while (entry[0] > 0) {
        if (entry[1] == group_index) {
            entry[0] = (i16)(-abs(entry[0]));
        }
        entry += abs(entry[0]) * 2 + 2;
    }
    if (position->y > TerI->position.y && position->y < TerI->position.y + 0.01f) {
        TerI->position.y = position->y;
    }
    saved_movement = TerI->movement;
    saved_group = TerI->terrain_group_index;
    saved_surface = TerI->surface;
    saved_time = TerI->hit_time;
    saved_unclamped_time = TerI->unclamped_hit_time;
    saved_hit_type = TerI->hit_type;
    saved_scan_group = TerI->scan_group_index;
    saved_movement_normal = TerI->movement_normal;
    saved_impact_normal = TerI->impact_normal;
    TerI->movement.x = position->x - TerI->position.x;
    TerI->movement.y = position->y - TerI->position.y;
    TerI->movement.z = position->z - TerI->position.z;
    DerotateMovementVector();
    HitTerrain();
    if (resolve_impact != 0 && TerI->hit_type != TERRAIN_HIT_TYPE_NONE) {
        TerrainImpactNorm();
        TerrainImpactPlatform(TerI->hit_flags);
        if (normal != NULL) {
            *normal = TerI->movement_normal;
        }
        *position = TerI->position;
    }
    TerI->movement = saved_movement;
    TerI->terrain_group_index = saved_group;
    TerI->surface = saved_surface;
    TerI->scan_group_index = saved_scan_group;
    TerI->hit_time = saved_time;
    TerI->unclamped_hit_time = saved_unclamped_time;
    TerI->movement_normal = saved_movement_normal;
    TerI->impact_normal = saved_impact_normal;
    entry = (i16 *)(TerI->scan_list);
    if (TerI->hit_type < TERRAIN_HIT_TYPE_SECOND_NORMAL || keep_embedded_disabled == 0) {
        while (entry[0] != 0) {
            if (entry[1] == group_index) {
                entry[0] = (i16)(abs(entry[0]));
            }
            entry += abs(entry[0]) * 2 + 2;
        }
    }
    if (TerI->hit_type != TERRAIN_HIT_TYPE_NONE) {
        TerI->hit_type = (u8)(saved_hit_type);
        return 0;
    }
    TerI->hit_type = (u8)(saved_hit_type);
    return 1;
}

int TerrainPlatformEmbedded(NUVEC *movement_delta) {
    float inverse;
    int transformed_count = 0;
    int platform_index = CurrentTerrain->groups[TerI->terrain_group_index].scene_index;
    TerrainQuery_s *old_query;
    int saved_sphere;
    TerrainQuery_s *new_query;
    NUVEC4 *vertices;
    TERRAIN_SCAN_WORD *header;
    TERRAIN_SCAN_WORD *cursor;
    int count;
    int remaining;
    TERRAIN_POLYGON_INFO *source;
    TERRAIN_GROUP *group;
    TERRAIN_SKIN_STREAM *batch;
    u8 flags[2];
    float start_y;
    if (CurrentTerrain->platforms[platform_index].scene_object != NULL) {
        if (CurrentTerrain->platforms[platform_index].previous_matrix._30 == CurrentTerrain->platforms[platform_index].scene_object->_30 &&
            CurrentTerrain->platforms[platform_index].previous_matrix._31 == CurrentTerrain->platforms[platform_index].scene_object->_31 &&
            CurrentTerrain->platforms[platform_index].previous_matrix._32 == CurrentTerrain->platforms[platform_index].scene_object->_32 &&
            (!(CurrentTerrain->platforms[platform_index].flags & TERRAIN_PLATFORM_FLAG_ROTATING) ||
             (CurrentTerrain->platforms[platform_index].previous_matrix._00 ==
                  CurrentTerrain->platforms[platform_index].scene_object->_00 &&
              CurrentTerrain->platforms[platform_index].previous_matrix._01 ==
                  CurrentTerrain->platforms[platform_index].scene_object->_01 &&
              CurrentTerrain->platforms[platform_index].previous_matrix._02 ==
                  CurrentTerrain->platforms[platform_index].scene_object->_02 &&
              CurrentTerrain->platforms[platform_index].previous_matrix._10 ==
                  CurrentTerrain->platforms[platform_index].scene_object->_10 &&
              CurrentTerrain->platforms[platform_index].previous_matrix._11 ==
                  CurrentTerrain->platforms[platform_index].scene_object->_11 &&
              CurrentTerrain->platforms[platform_index].previous_matrix._12 ==
                  CurrentTerrain->platforms[platform_index].scene_object->_12 &&
              CurrentTerrain->platforms[platform_index].previous_matrix._20 ==
                  CurrentTerrain->platforms[platform_index].scene_object->_20 &&
              CurrentTerrain->platforms[platform_index].previous_matrix._21 ==
                  CurrentTerrain->platforms[platform_index].scene_object->_21 &&
              CurrentTerrain->platforms[platform_index].previous_matrix._22 ==
                  CurrentTerrain->platforms[platform_index].scene_object->_22))) {
            return 1;
        }
        old_query = TerI;
        saved_sphere = curSphereter;
        curSphereter = 0;
        ScaleTerrain = (TERRAIN_POLYGON_INFO *)(ScaleTerrainT2);
        TerI = (TerrainQuery_s *)(NuScratchAlloc32(sizeof(TerrainQuery_s)));
        new_query = TerI;
        vertices = (NUVEC4 *)(((unsigned int)(NuScratchAlloc32(0xd0)) + 31) & ~15u);
        TerI->collision_radius = old_query->collision_radius;
        TerI->object_scale = old_query->object_scale;
        TerI->inverse_object_scale_sq = old_query->inverse_object_scale_sq;
        TerI->inverse_collision_radius = old_query->inverse_collision_radius;
        TerI->separation_epsilon = old_query->separation_epsilon;
        TerI->inverse_object_scale = old_query->inverse_object_scale;
        TerI->compare_epsilon = old_query->compare_epsilon;
        TerI->collision_radius_sq = old_query->collision_radius_sq;
        TerI->object_scale_sq = old_query->object_scale_sq;
        TerI->object_index = old_query->object_index;
        TerI->hit_flags = old_query->hit_flags;
        TerI->scan_result = old_query->scan_result;
        TerI->radius = old_query->radius;
        TerI->movement.x =
            (CurrentTerrain->platforms[platform_index].previous_matrix._30 - CurrentTerrain->platforms[platform_index].scene_object->_30) *
            1.73f;
        TerI->movement.y =
            1.73f *
            ((CurrentTerrain->platforms[platform_index].previous_matrix._31 - CurrentTerrain->platforms[platform_index].scene_object->_31) *
             TerI->inverse_object_scale);
        TerI->movement.z =
            (CurrentTerrain->platforms[platform_index].previous_matrix._32 - CurrentTerrain->platforms[platform_index].scene_object->_32) *
            1.73f;
        if (CurrentTerrain->platforms[platform_index].flags & TERRAIN_PLATFORM_FLAG_ROTATING) {
            NuMtxInvRSS(&tertempmat, &CurrentTerrain->platforms[platform_index].previous_matrix);
            tertempvec4.x = old_query->position.x - CurrentTerrain->platforms[platform_index].previous_matrix._30;
            tertempvec4.y = (old_query->position.y - TerI->collision_radius) * TerI->object_scale -
                            CurrentTerrain->platforms[platform_index].previous_matrix._31;
            tertempvec4.z = old_query->position.z - CurrentTerrain->platforms[platform_index].previous_matrix._32;
            tertempvec4.w = 1.0f;
            NuVec4MtxTransformVU0(&tertempvec4, &tertempvec4, &tertempmat);
            NuVec4MtxTransformVU0(&tertempvec4, &tertempvec4, CurrentTerrain->platforms[platform_index].scene_object);
            TerI->movement.x = (old_query->position.x - tertempvec4.x) * 1.3f;
            TerI->movement.y = (old_query->position.y - (TerI->inverse_object_scale * tertempvec4.y + TerI->collision_radius)) * 1.3f;
            TerI->movement.z = (old_query->position.z - tertempvec4.z) * 1.3f;
        }
        header = TerI->scan_words;
        cursor = &TerI->scan_words[1];
        TerI->movement.x -= old_query->movement_normal.x * 0.01f;
        TerI->movement.y -= old_query->movement_normal.y * 0.01f;
        TerI->movement.z -= old_query->movement_normal.z * 0.01f;
        TerI->position.x = old_query->position.x - TerI->movement.x * 0.91f;
        TerI->position.y = old_query->position.y - TerI->movement.y * 0.91f;
        TerI->position.z = old_query->position.z - TerI->movement.z * 0.91f;

        count = 0;
        group = &CurrentTerrain->groups[old_query->terrain_group_index];
        batch = group->data;
        if (TerI->object_scale == 1.0f) {
            if (CurrentTerrain->platforms[platform_index].flags & TERRAIN_PLATFORM_FLAG_ROTATING) {
                while (batch->header.kind >= 0) {
                    remaining = batch->header.count;
                    source = batch->polygons;
                    for (; remaining > 0; --remaining, ++source) {
                        if (source->material[1] != 0) {
                            continue;
                        }
                        TERRAIN_LOAD_VERTEX(vertices[0], source->vertices[0]);
                        TERRAIN_LOAD_VERTEX(vertices[1], source->vertices[1]);
                        TERRAIN_LOAD_VERTEX(vertices[2], source->vertices[2]);
                        NuVec4MtxTransformVU0x3(vertices, vertices, TERRAIN_GROUP_MATRIX(group));
                        if (source->normals[1].y < 65535.0f) {
                            TERRAIN_LOAD_VERTEX(vertices[3], source->vertices[3]);
                            NuVec4MtxTransformVU0(&vertices[3], &vertices[3], TERRAIN_GROUP_MATRIX(group));
                        } else {
                            vertices[3] = vertices[2];
                        }
                        ScaleTerrain[transformed_count].packed_metadata = source->packed_metadata;
                        TERRAIN_STORE_VERTEX(ScaleTerrain[transformed_count].vertices[0], vertices[0]);
                        TERRAIN_STORE_VERTEX(ScaleTerrain[transformed_count].vertices[1], vertices[1]);
                        TERRAIN_STORE_VERTEX(ScaleTerrain[transformed_count].vertices[2], vertices[2]);
                        if (source->normals[1].y < 65535.0f) {
                            TERRAIN_STORE_VERTEX(ScaleTerrain[transformed_count].vertices[3], vertices[3]);
                            vertices[0].x = ScaleTerrain[transformed_count].vertices[1].x - ScaleTerrain[transformed_count].vertices[3].x;
                            vertices[0].y = ScaleTerrain[transformed_count].vertices[1].y - ScaleTerrain[transformed_count].vertices[3].y;
                            vertices[0].z = ScaleTerrain[transformed_count].vertices[1].z - ScaleTerrain[transformed_count].vertices[3].z;
                            vertices[1].x = ScaleTerrain[transformed_count].vertices[2].x - ScaleTerrain[transformed_count].vertices[3].x;
                            vertices[1].y = ScaleTerrain[transformed_count].vertices[2].y - ScaleTerrain[transformed_count].vertices[3].y;
                            vertices[1].z = ScaleTerrain[transformed_count].vertices[2].z - ScaleTerrain[transformed_count].vertices[3].z;
                            ScaleTerrain[transformed_count].normals[1] = TerCrossProduct((NUVEC *)&vertices[0].x, (NUVEC *)&vertices[1].x);
                            inverse = NuFdiv(
                                1.0f, NuFsqrt(ScaleTerrain[transformed_count].normals[1].x * ScaleTerrain[transformed_count].normals[1].x +
                                              ScaleTerrain[transformed_count].normals[1].y * ScaleTerrain[transformed_count].normals[1].y +
                                              ScaleTerrain[transformed_count].normals[1].z * ScaleTerrain[transformed_count].normals[1].z));
                            ScaleTerrain[transformed_count].normals[1].x *= inverse;
                            ScaleTerrain[transformed_count].normals[1].y *= inverse;
                            ScaleTerrain[transformed_count].normals[1].z *= inverse;
                        } else {
                            ScaleTerrain[transformed_count].normals[1].y = 65536.0f;
                        }
                        vertices[0].x = ScaleTerrain[transformed_count].vertices[2].x - ScaleTerrain[transformed_count].vertices[0].x;
                        vertices[0].y = ScaleTerrain[transformed_count].vertices[2].y - ScaleTerrain[transformed_count].vertices[0].y;
                        vertices[0].z = ScaleTerrain[transformed_count].vertices[2].z - ScaleTerrain[transformed_count].vertices[0].z;
                        vertices[1].x = ScaleTerrain[transformed_count].vertices[1].x - ScaleTerrain[transformed_count].vertices[0].x;
                        vertices[1].y = ScaleTerrain[transformed_count].vertices[1].y - ScaleTerrain[transformed_count].vertices[0].y;
                        vertices[1].z = ScaleTerrain[transformed_count].vertices[1].z - ScaleTerrain[transformed_count].vertices[0].z;
                        ScaleTerrain[transformed_count].normals[0] = TerCrossProduct((NUVEC *)&vertices[0].x, (NUVEC *)&vertices[1].x);
                        inverse = NuFdiv(
                            1.0f, NuFsqrt(ScaleTerrain[transformed_count].normals[0].x * ScaleTerrain[transformed_count].normals[0].x +
                                          ScaleTerrain[transformed_count].normals[0].y * ScaleTerrain[transformed_count].normals[0].y +
                                          ScaleTerrain[transformed_count].normals[0].z * ScaleTerrain[transformed_count].normals[0].z));
                        ScaleTerrain[transformed_count].normals[0].x *= inverse;
                        ScaleTerrain[transformed_count].normals[0].y *= inverse;
                        ScaleTerrain[transformed_count].normals[0].z *= inverse;
                        (cursor++)->shape = &ScaleTerrain[transformed_count];
                        ++count;
                        ++transformed_count;
                    }
                    batch = (TERRAIN_SKIN_STREAM *)(source);
                }
            } else {
                while (batch->header.kind >= 0) {
                    remaining = batch->header.count;
                    source = batch->polygons;
                    for (; remaining > 0; --remaining, ++source) {
                        if (source->material[1] != 0) {
                            continue;
                        }
                        (cursor++)->shape = source;
                        ++count;
                    }
                    batch = (TERRAIN_SKIN_STREAM *)(source);
                }
            }
        } else if (CurrentTerrain->platforms[platform_index].flags & TERRAIN_PLATFORM_FLAG_ROTATING) {
            while (batch->header.kind >= 0) {
                remaining = batch->header.count;
                source = batch->polygons;
                for (; remaining > 0; --remaining, ++source) {
                    if (source->material[1] != 0) {
                        continue;
                    }
                    TERRAIN_LOAD_VERTEX(vertices[0], source->vertices[0]);
                    TERRAIN_LOAD_VERTEX(vertices[1], source->vertices[1]);
                    TERRAIN_LOAD_VERTEX(vertices[2], source->vertices[2]);
                    NuVec4MtxTransformVU0x3(vertices, vertices, TERRAIN_GROUP_MATRIX(group));
                    if (source->normals[1].y < 65535.0f) {
                        TERRAIN_LOAD_VERTEX(vertices[3], source->vertices[3]);
                        NuVec4MtxTransformVU0(&vertices[3], &vertices[3], TERRAIN_GROUP_MATRIX(group));
                    } else {
                        vertices[3] = vertices[2];
                    }
                    ScaleTerrain[transformed_count].packed_metadata = source->packed_metadata;
                    ScaleTerrain[transformed_count].vertices[0].x = vertices[0].x;
                    ScaleTerrain[transformed_count].vertices[0].z = vertices[0].z;
                    ScaleTerrain[transformed_count].vertices[0].y =
                        (vertices[0].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;
                    ScaleTerrain[transformed_count].vertices[1].x = vertices[1].x;
                    ScaleTerrain[transformed_count].vertices[1].z = vertices[1].z;
                    ScaleTerrain[transformed_count].vertices[1].y =
                        (vertices[1].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;
                    ScaleTerrain[transformed_count].vertices[2].x = vertices[2].x;
                    ScaleTerrain[transformed_count].vertices[2].z = vertices[2].z;
                    ScaleTerrain[transformed_count].vertices[2].y =
                        (vertices[2].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;
                    if (source->normals[1].y < 65535.0f) {
                        ScaleTerrain[transformed_count].vertices[3].x = vertices[3].x;
                        ScaleTerrain[transformed_count].vertices[3].z = vertices[3].z;
                        ScaleTerrain[transformed_count].vertices[3].y =
                            (vertices[3].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;
                        vertices[0].x = ScaleTerrain[transformed_count].vertices[1].x - ScaleTerrain[transformed_count].vertices[3].x;
                        vertices[0].y = ScaleTerrain[transformed_count].vertices[1].y - ScaleTerrain[transformed_count].vertices[3].y;
                        vertices[0].z = ScaleTerrain[transformed_count].vertices[1].z - ScaleTerrain[transformed_count].vertices[3].z;
                        vertices[1].x = ScaleTerrain[transformed_count].vertices[2].x - ScaleTerrain[transformed_count].vertices[3].x;
                        vertices[1].y = ScaleTerrain[transformed_count].vertices[2].y - ScaleTerrain[transformed_count].vertices[3].y;
                        vertices[1].z = ScaleTerrain[transformed_count].vertices[2].z - ScaleTerrain[transformed_count].vertices[3].z;
                        ScaleTerrain[transformed_count].normals[1] = TerCrossProduct((NUVEC *)&vertices[0].x, (NUVEC *)&vertices[1].x);
                        inverse = NuFdiv(
                            1.0f, NuFsqrt(ScaleTerrain[transformed_count].normals[1].x * ScaleTerrain[transformed_count].normals[1].x +
                                          ScaleTerrain[transformed_count].normals[1].y * ScaleTerrain[transformed_count].normals[1].y +
                                          ScaleTerrain[transformed_count].normals[1].z * ScaleTerrain[transformed_count].normals[1].z));
                        ScaleTerrain[transformed_count].normals[1].x *= inverse;
                        ScaleTerrain[transformed_count].normals[1].y *= inverse;
                        ScaleTerrain[transformed_count].normals[1].z *= inverse;
                    } else {
                        ScaleTerrain[transformed_count].normals[1].y = 65536.0f;
                    }
                    vertices[0].x = ScaleTerrain[transformed_count].vertices[2].x - ScaleTerrain[transformed_count].vertices[0].x;
                    vertices[0].y = ScaleTerrain[transformed_count].vertices[2].y - ScaleTerrain[transformed_count].vertices[0].y;
                    vertices[0].z = ScaleTerrain[transformed_count].vertices[2].z - ScaleTerrain[transformed_count].vertices[0].z;
                    vertices[1].x = ScaleTerrain[transformed_count].vertices[1].x - ScaleTerrain[transformed_count].vertices[0].x;
                    vertices[1].y = ScaleTerrain[transformed_count].vertices[1].y - ScaleTerrain[transformed_count].vertices[0].y;
                    vertices[1].z = ScaleTerrain[transformed_count].vertices[1].z - ScaleTerrain[transformed_count].vertices[0].z;
                    ScaleTerrain[transformed_count].normals[0] = TerCrossProduct((NUVEC *)&vertices[0].x, (NUVEC *)&vertices[1].x);
                    inverse =
                        NuFdiv(1.0f, NuFsqrt(ScaleTerrain[transformed_count].normals[0].x * ScaleTerrain[transformed_count].normals[0].x +
                                             ScaleTerrain[transformed_count].normals[0].y * ScaleTerrain[transformed_count].normals[0].y +
                                             ScaleTerrain[transformed_count].normals[0].z * ScaleTerrain[transformed_count].normals[0].z));
                    ScaleTerrain[transformed_count].normals[0].x *= inverse;
                    ScaleTerrain[transformed_count].normals[0].y *= inverse;
                    ScaleTerrain[transformed_count].normals[0].z *= inverse;
                    (cursor++)->shape = &ScaleTerrain[transformed_count];
                    ++count;
                    ++transformed_count;
                }
                batch = (TERRAIN_SKIN_STREAM *)(source);
            }
        } else {
            while (batch->header.kind >= 0) {
                remaining = batch->header.count;
                source = batch->polygons;
                for (; remaining > 0; --remaining, ++source) {
                    if (source->material[1] != 0) {
                        continue;
                    }
                    ScaleTerrain[transformed_count].packed_metadata = source->packed_metadata;
                    ScaleTerrain[transformed_count].vertices[0].x = source->vertices[0].x;
                    ScaleTerrain[transformed_count].vertices[0].z = source->vertices[0].z;
                    ScaleTerrain[transformed_count].vertices[0].y =
                        (source->vertices[0].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;
                    ScaleTerrain[transformed_count].vertices[1].x = source->vertices[1].x;
                    ScaleTerrain[transformed_count].vertices[1].z = source->vertices[1].z;
                    ScaleTerrain[transformed_count].vertices[1].y =
                        (source->vertices[1].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;
                    ScaleTerrain[transformed_count].vertices[2].x = source->vertices[2].x;
                    ScaleTerrain[transformed_count].vertices[2].z = source->vertices[2].z;
                    ScaleTerrain[transformed_count].vertices[2].y =
                        (source->vertices[2].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;
                    if (source->normals[1].y < 65535.0f) {
                        ScaleTerrain[transformed_count].vertices[3].x = source->vertices[3].x;
                        ScaleTerrain[transformed_count].vertices[3].z = source->vertices[3].z;
                        ScaleTerrain[transformed_count].vertices[3].y =
                            (source->vertices[3].y + group->origin.y) * TerI->inverse_object_scale - group->origin.y;
                        inverse = NuFdiv(1.0f, NuFsqrt(source->normals[1].y * source->normals[1].y * TerI->object_scale_sq +
                                                       source->normals[1].x * source->normals[1].x +
                                                       source->normals[1].z * source->normals[1].z));
                        ScaleTerrain[transformed_count].normals[1].x = source->normals[1].x * inverse;
                        ScaleTerrain[transformed_count].normals[1].y = (TerI->object_scale * source->normals[1].y) * inverse;
                        ScaleTerrain[transformed_count].normals[1].z = source->normals[1].z * inverse;
                    } else {
                        ScaleTerrain[transformed_count].normals[1].y = 65536.0f;
                    }
                    inverse =
                        NuFdiv(1.0f, NuFsqrt(source->normals[0].y * source->normals[0].y * TerI->object_scale_sq +
                                             source->normals[0].x * source->normals[0].x + source->normals[0].z * source->normals[0].z));
                    ScaleTerrain[transformed_count].normals[0].x = source->normals[0].x * inverse;
                    ScaleTerrain[transformed_count].normals[0].y = (TerI->object_scale * source->normals[0].y) * inverse;
                    ScaleTerrain[transformed_count].normals[0].z = source->normals[0].z * inverse;
                    (cursor++)->shape = &ScaleTerrain[transformed_count];
                    ++count;
                    ++transformed_count;
                }
                batch = (TERRAIN_SKIN_STREAM *)(source);
            }
        }
        if (count != 0) {
            header->header.shape_count = count;
            header->header.terrain_group = old_query->terrain_group_index;
            header = cursor;
        }
        header->header.shape_count = 0;
        header->header.terrain_group = 0;
        DerotateMovementVector();
        HitTerrain();
        TerrainImpactNorm();
        if (TerrainImpactPlatform(flags) != 0) {
            NuScratchRelease();
            NuScratchRelease();
            ScaleTerrain = ScaleTerrainT1;
            curSphereter = saved_sphere;
            TerI = old_query;
            return 1;
        }
        new_query->start_position = new_query->position;
        TerI->position.y = new_query->start_position.y + 0.025f;
        TerI->movement.x = 0.0f;
        TerI->movement.y = -0.05f;
        TerI->movement.z = 0.0f;
        DerotateMovementVector();
        TerrOverRideScan = (TERRAIN_POLYGON_INFO **)(old_query->scan_list_storage);
        HitTerrain();
        start_y = new_query->start_position.y;
        TerI->position.y = start_y;
        if (TerI->hit_type != TERRAIN_HIT_TYPE_NONE && TerI->hit_type < TERRAIN_HIT_TYPE_SECOND_NORMAL) {
            new_query->start_position.y = TerI->hit_time * TerI->movement.y + start_y + 0.001f + 0.025f;
        } else {
            new_query->start_position.y = 2000000.0f;
        }
        TerI = old_query;
        flags[0] = 0;
        if (new_query->start_position.y >= 2000000.0f) {
            new_query->start_position.y = new_query->position.y;
        } else {
            const float delta = new_query->start_position.y - new_query->position.y;
            if (!(delta < -0.008f)) {
                if (delta < 0.01f) {
                    new_query->position.y = delta + new_query->position.y;
                    flags[0] = 1;
                } else if ((delta - 0.0025f) * (delta - 0.0025f) <
                           new_query->movement.x * new_query->movement.x + new_query->movement.z * new_query->movement.z) {
                    new_query->position.y = delta + new_query->position.y;
                    flags[0] = 1;
                }
            }
        }
        if (!TerrainPlatformMoveCheck(&new_query->position, NULL, platform_index, 1, 1)) {
            flags[0] = 0;
        }
        TerI->position.x = new_query->position.x;
        TerI->position.y = new_query->position.y;
        TerI->position.z = new_query->position.z;
        if (flags[0] != 0 && CurrentTerrain->groups[castnum].chunk_type == 1) {
            TerI->hit_flags[1] = 1;
            PlatformConnect((char *)(old_query->hit_flags), &old_query->movement, movement_delta,
                            CurrentTerrain->groups[castnum].scene_index);
        } else if (CurTrackInfo != NULL) {
            CurTrackInfo->flags &= ~TERRAIN_TRACK_FLAG_CONNECTED;
        }
        NuScratchRelease();
        NuScratchRelease();
        ScaleTerrain = ScaleTerrainT1;
        curSphereter = saved_sphere;
        TerI = old_query;
        return 0;
    }
    return 1;
}

void StorePlatImpact() {
    const u8 hit_type = TerI->hit_type;
    TERRAIN_GROUP *group;
    NUVEC impact_normal;
    if (hit_type == TERRAIN_HIT_TYPE_NONE || TerI->terrain_group_index == -1) {
        return;
    }

    group = &CurrentTerrain->groups[TerI->terrain_group_index];
    if (group->chunk_type != TERRAIN_CHUNK_GROUP_SECONDARY) {
        return;
    }

    castnum = TerI->terrain_group_index;
    impact_normal = TerI->movement_normal;

    switch (hit_type) {
        case TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_VERTEX:
        case TERRAIN_HIT_TYPE_SPHERE:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_VERTEX:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_SPHERE:
            RotateVec(&impact_normal, &impact_normal);
            if ((hit_type & TERRAIN_HIT_TYPE_SECOND_NORMAL) == 0) {
                impact_normal.x *= TerI->inverse_collision_radius;
                impact_normal.y *= TerI->inverse_collision_radius;
                impact_normal.z *= TerI->inverse_collision_radius;
            }
        case TERRAIN_HIT_TYPE_FACE:
        case TERRAIN_HIT_TYPE_SECOND_NORMAL | TERRAIN_HIT_TYPE_FACE:
            if (TerI->object_scale != 1.0f) {
                const float inverse_normal_length = NuFdiv(1.0f, NuFsqrt(impact_normal.x * impact_normal.x +
                                                                         impact_normal.y * impact_normal.y * TerI->inverse_object_scale_sq +
                                                                         impact_normal.z * impact_normal.z));
                impact_normal.x *= inverse_normal_length;
                impact_normal.y *= TerI->inverse_object_scale * inverse_normal_length;
                impact_normal.z *= inverse_normal_length;
            }

            PlatImpactId = CurrentTerrain->groups[TerI->terrain_group_index].scene_index;
            PlatImpactNorm = impact_normal;
            PlatImpactTer = *TerI->surface;
            break;
    }
}

int ShadowInfo(void) {
    return ShadPoly != NULL ? ShadPoly->material[0] : -1;
}

int EShadowInfo(void) {
    return EShadPoly != NULL ? EShadPoly->material[1] : -1;
}

int ShadowRoofInfo(void) {
    return ShadRoofPoly != NULL ? ShadRoofPoly->material[0] : -1;
}

void NewTerrPlatformsOff(void) {
    NuTerrPlatsOff = 1;
}

int NewShadowOnPlatform(void) {
    if (CurrentTerrain != NULL && castnum != -1 && CurrentTerrain->groups[castnum].chunk_type == 1) {
        return CurrentTerrain->groups[castnum].scene_index;
    }
    return -1;
}

void NewTerrHitInfo(unsigned char *info) {
    info[0] = TerrPolyInfo.material[0];
    info[1] = TerrPolyInfo.material[1];
    info[2] = TerrPolyInfo.flags;
    info[3] = TerrPolyInfo.normal_flags;
}

void TerrainSideClamp(NUVEC *axis, NUVEC *position) {
    float forward = axis->x * TerrShape->offset.x + TerrShape->offset.z * axis->z;
    float side = axis->z * TerrShape->offset.x - axis->x * TerrShape->offset.z;
    TERRAIN_AXIS_FREEDOM_SHAPE *shape = TerrShape;
    float negative_radius;
    if (forward > shape->radius) {
        forward = shape->radius;
    }
    negative_radius = -shape->radius;
    if (forward < negative_radius) {
        forward = negative_radius;
    }
    if (side > shape->radius * 0.2f) {
        side = shape->radius * 0.2f;
    }
    if (side < shape->radius * -0.2f) {
        side = shape->radius * -0.2f;
    }

    position->x -= axis->x * forward + side * axis->z - shape->offset.x;
    position->z -= forward * axis->z - axis->x * side - shape->offset.z;

    shape->offset.x = axis->x * forward + side * axis->z;
    shape->offset.z = forward * axis->z - side * axis->x;
}

int TerrShapeSideStep(NUVEC *position, NUVEC *movement, u8 *hit_flags) {
    TERRAIN_AXIS_FREEDOM_SHAPE *shape;
    int push;
    NUVEC axis;
    u8 side_step_hit_flags[2];
    NUVEC impact_result;
    switch (TerI->hit_type) {
        case TERRAIN_HIT_TYPE_NONE:
            return 1;
        case TERRAIN_HIT_TYPE_CYLINDER:
        case TERRAIN_HIT_TYPE_VERTEX:
            if (TerI->impact_normal.y < 0.5f) {
                push = 0;
            } else {
                push = 1;
            }
            break;
        default:
            if (TerI->impact_normal.y >= 0.707f || TerI->impact_normal.y < -0.8f) {
                return 1;
            }
            push = 0;
            break;
    }

    shape = TerrShape;
    axis.x = NuTrigTable[(int)(shape->angle + 16384.0f) >> 1 & 0x7fff];
    axis.y = 0.0f;
    axis.z = -NuTrigTable[(int)(shape->angle) >> 1 & 0x7fff];

    TerI->start_position.x = TerI->position.x;
    TerI->start_position.y = TerI->position.y;
    TerI->start_position.z = TerI->position.z;
    TerI->start_movement.x = TerI->movement.x;
    TerI->start_movement.y = TerI->movement.y;
    TerI->start_movement.z = TerI->movement.z;
    TerI->movement.y = 0.0f;

    if (push == 1) {
        TerI->movement.x = shape->radius * TerI->movement_normal.x * 0.15f;
        TerI->movement.z = shape->radius * TerI->movement_normal.z * 0.15f;
        shape->offset.x += shape->radius * TerI->movement_normal.x * 0.05f;
        shape->offset.z += shape->radius * TerI->movement_normal.z * 0.05f;
    } else {
        float axis_impact = TerI->impact_normal.x * axis.x + (TerI->impact_normal.z * axis.z);
        if (axis_impact == 0.0f) {
            axis_impact = (shape->offset.x * axis.x + shape->offset.z * axis.z) / shape->radius;
            if (axis_impact == 0.0f) {
                return 1;
            }
        }
        if (axis_impact < 0.0f) {
            axis_impact = -NuFsqrt(-axis_impact);
        } else {
            axis_impact = NuFsqrt(axis_impact);
        }
        TerI->movement.x = axis_impact * axis.x * TerrShape->radius + TerrShape->offset.x;
        TerI->movement.z = axis_impact * axis.z * TerrShape->radius + TerrShape->offset.z;
    }

    do {
        DerotateMovementVector();
        HitTerrain();
        TerrainImpactNorm();
        TerrainImpact(&impact_result, &impact_result, side_step_hit_flags);

        TerrShapeAdjCnt--;
    } while (TerrShapeAdjCnt > 0 && TerI->hit_type != TERRAIN_HIT_TYPE_NONE);

    if (TerI->hit_type == TERRAIN_HIT_TYPE_NONE) {
        TerI->position.x = TerI->movement.x + TerI->position.x;
        TerI->position.y = TerI->movement.y + TerI->position.y;
        TerI->position.z = TerI->movement.z + TerI->position.z;
    }

    TerrShape->offset.x += TerI->start_position.x - TerI->position.x;
    TerrShape->offset.z += TerI->start_position.z - TerI->position.z;
    TerI->hit_type = TERRAIN_HIT_TYPE_FACE;
    TerI->movement.x = TerI->start_movement.x;
    TerI->movement.y = TerI->start_movement.y;
    TerI->movement.z = TerI->start_movement.z;
    TerrainSideClamp(&axis, &TerI->position);
    return 0;
}

float NewRayCastGetTOFI(void) {
    return TerI->hit_time;
}

int NewRayCastGetImpactTerrainType(void) {
    TERRAIN_POLYGON_INFO *surface = TerI->surface;
    return surface ? surface->material[0] : 0;
}

void NewRayCastGetImpactNormal(NUVEC *normal) {
    if (TerI != NULL) {
        *normal = TerI->movement_normal;
    }
}

float NewRayCastGetEmbedDist(void) {
    return TerI->unclamped_hit_time;
}

int NewRayCastHitWallSpline(void) {
    return TerI->shape_adjusted;
}

int NewRayCast(NUVEC *position, NUVEC *movement, float radius, int scan_flags) {
    plathitid = -1;
    TerrPolyObj = -1;
    TerrPoly = NULL;
    TerrWallInfo = 0;
    castnum = -1;
    if (CurrentTerrain == NULL) {
        return 0;
    }
    TerI = (TerrainQuery_s *)(NuScratchAlloc32(sizeof(TerrainQuery_s)));
    TerI->object_scale = 1.0f;
    TerI->object_scale_sq = 1.0f;
    TerI->inverse_object_scale = 1.0f;
    TerI->inverse_object_scale_sq = 1.0f;
    TerI->collision_radius = radius;
    TerrOverRideScan = NULL;
    if (radius == 0.0f) {
        TerI->inverse_collision_radius = 0.0f;
    } else {
        TerI->inverse_collision_radius = NuFdiv(1.0f, radius);
    }
    TerI->collision_radius_sq = radius * radius;
    TerI->start_position.x = TerI->position.x = position->x;
    TerI->start_position.y = TerI->position.y = position->y;
    TerI->start_position.z = TerI->position.z = position->z;
    TerI->movement = *movement;
    TerI->start_movement = *movement;
    TerI->object_index = -1;
    TerI->hit_flags = NULL;
    TerI->scan_result = 1;
    TerI->separation_epsilon = 0.01f;
    TerI->compare_epsilon = 0.00001f;
    if (scan_flags != 0) {
        scan_flags = 0x40;
    } else {
        scan_flags = 0;
    }
    ScanTerrain(1, 0, scan_flags);
    DerotateMovementVector();
    HitTerrain();
    if (TerI->hit_type != 0) {
        RayImpact(movement);
        TerrainImpactNorm();
        ShadNorm = TerI->movement_normal;
    }
    NuScratchRelease();
    return TerI->hit_type;
}

int FindPlatInst(int instance) {
    TERRAIN_SET *terrain;
    int index;
    int result;
    if (instance == -1) {
        return -1;
    }
    result = -1;
    terrain = CurrentTerrain;
    for (index = 0; index < terrain->max_platforms; ++index) {
        if (terrain->platforms[index].scene_object != NULL && terrain->platforms[index].scene_object_index == instance) {
            result = index;
            break;
        }
    }
    return result;
}

void PlatInstBounce(int index, float impulse, float spring, float damping) {
    if (index >= 0) {
        if (index < CurrentTerrain->max_platforms) {
            if (CurrentTerrain->platforms[index].bounce_impulse == 0.0f) {
                CurrentTerrain->platforms[index].bounce_offset = 0.0f;
                CurrentTerrain->platforms[index].bounce_velocity = 0.0f;
            }
            CurrentTerrain->platforms[index].bounce_impulse = impulse;
            CurrentTerrain->platforms[index].bounce_spring = spring;
            CurrentTerrain->platforms[index].bounce_damping = damping;
        }
    }
}

void PlatOnOff(int platform_index, int enabled) {
    if (CurrentTerrain != NULL && platform_index >= 0 && platform_index < CurrentTerrain->max_platforms) {
        if (enabled != 0) {
            CurrentTerrain->groups[CurrentTerrain->platforms[platform_index].terrain_group_index].chunk_type = 1;
        } else {
            CurrentTerrain->groups[CurrentTerrain->platforms[platform_index].terrain_group_index].chunk_type = -1;
        }
    }
}

int DeletePlatinst(int platform_index) {
    int i;
    int cell_group_index;

    if (platform_index >= 0 && platform_index < CurrentTerrain->max_platforms &&
        CurrentTerrain->platforms[platform_index].scene_object != NULL) {
        CurrentTerrain->group_count--;
        CurrentTerrain->group_index_count--;
        CurrentTerrain->platforms[CurrentTerrain->groups[CurrentTerrain->group_count].scene_index].terrain_group_index =
            CurrentTerrain->platforms[platform_index].terrain_group_index;
        CurrentTerrain->groups[CurrentTerrain->platforms[platform_index].terrain_group_index] =
            CurrentTerrain->groups[CurrentTerrain->group_count];
        CurrentTerrain->groups[CurrentTerrain->group_count].chunk_type = -1;
        CurrentTerrain->platforms[platform_index].scene_object = NULL;

        cell_group_index = CurrentTerrain->platform_cell.first_group;
        for (i = 0; i < CurrentTerrain->platform_cell.group_count; cell_group_index++, i++) {
            if (CurrentTerrain->group_indices[cell_group_index] == CurrentTerrain->group_count) {
                CurrentTerrain->group_indices[cell_group_index] = CurrentTerrain->group_indices[CurrentTerrain->group_index_count];
                break;
            }
        }
        CurrentTerrain->platform_cell.group_count--;
        ScanTerrIDRemovePlat(platform_index);
        return 1;
    }
    return 0;
}

int TerrainPlatId(void) {
    return plathitid;
}

void TerrainPlatGetMtx(int index, NUMTX **previous, NUMTX **current) {
    if (index > -1) {
        *previous = &CurrentTerrain->platforms[index].previous_matrix;
        *current = CurrentTerrain->platforms[index].scene_object;
    }
}

void TerrainPlatformOldUpdate(void) {
    int i;
    if (CurrentTerrain == NULL) {
        return;
    }
    curPickInst = 0;
    for (i = 0; i < CurrentTerrain->removed_platform_count; ++i) {
        DeletePlatinst(CurrentTerrain->removed_platforms[i]);
    }
    CurrentTerrain->removed_platform_count = 0;
    curSphereter = 0;
    for (i = 0; i < CurrentTerrain->max_platforms; ++i) {
        if (CurrentTerrain->platforms[i].scene_object != NULL) {
            CurrentTerrain->platforms[i].previous_matrix = *CurrentTerrain->platforms[i].scene_object;
        }
    }
}

int PlatformChecks(int count, NUVEC *movement) {
    NUVEC4 points[2];
    float dist;
    float dist2;
    u8 flags[2];
    TerrainQuery_s *old_query;
    TerrainQuery_s *query;
    i16 *output;
    i16 *input;
    float tolerance;
    TERRAIN_GROUP *group;
    int platform_index;
    float platform_z;
    int clear;
    if (TerI->scan_list == NULL || *(i16 *)(TerI->scan_list) == 0 || CurTrackInfo == NULL || CurTrackInfo->platform_contact_state == 0 ||
        TerConTol == 0.0f) {
        return count;
    }
    old_query = TerI;
    query = (TerrainQuery_s *)(NuScratchAlloc32(sizeof(TerrainQuery_s)));
    TerI = query;
    output = (i16 *)(query->scan_list_storage);
    input = (i16 *)(old_query->scan_list);
    while (*input > 0) {
        int remaining = output[0] = input[0];
        output[1] = input[1];
        output += 2;
        input += 2;
        for (; remaining > 0; --remaining) {
            *output++ = *input++;
            *output++ = *input++;
        }
    }
    output[0] = 0;
    output[1] = 0;
    TerI->collision_radius = old_query->collision_radius;
    TerI->object_scale = old_query->object_scale;
    TerI->inverse_object_scale_sq = old_query->inverse_object_scale_sq;
    TerI->inverse_collision_radius = old_query->inverse_collision_radius;
    TerI->separation_epsilon = old_query->separation_epsilon;
    TerI->inverse_object_scale = old_query->inverse_object_scale;
    TerI->compare_epsilon = old_query->compare_epsilon;
    TerI->collision_radius_sq = old_query->collision_radius_sq;
    TerI->object_scale_sq = old_query->object_scale_sq;
    TerI->platform_position = old_query->position;
    if (CurTrackInfo != NULL && (CurTrackInfo->flags & TERRAIN_TRACK_FLAG_CONNECTED)) {
        if (CurrentTerrain->platforms[CurTrackInfo->platform_index].flags & TERRAIN_PLATFORM_FLAG_ROTATING) {
            float height;
            NuMtxInvRSS(&tertempmat, &CurrentTerrain->platforms[CurTrackInfo->platform_index].previous_matrix);
            tertempvec4.x = old_query->position.x - CurrentTerrain->platforms[CurTrackInfo->platform_index].previous_matrix._30;
            tertempvec4.y = (old_query->position.y - TerI->collision_radius) * TerI->object_scale -
                            CurrentTerrain->platforms[CurTrackInfo->platform_index].previous_matrix._31;
            tertempvec4.z = old_query->position.z - CurrentTerrain->platforms[CurTrackInfo->platform_index].previous_matrix._32;
            tertempvec4.w = 1.0f;
            NuVec4MtxTransformVU0(&tertempvec4, &tertempvec4, &tertempmat);
            NuVec4MtxTransformVU0(&tertempvec4, &tertempvec4, CurrentTerrain->platforms[CurTrackInfo->platform_index].scene_object);
            TerI->platform_position.x = tertempvec4.x;
            height = tertempvec4.y * TerI->inverse_object_scale;
            TerI->platform_position.y = height + TerI->collision_radius;
            TerI->platform_position.z = tertempvec4.z;
        } else {
            TerI->platform_position.x += CurrentTerrain->platforms[CurTrackInfo->platform_index].scene_object->_30 -
                                         CurrentTerrain->platforms[CurTrackInfo->platform_index].previous_matrix._30;
            TerI->platform_position.y += (CurrentTerrain->platforms[CurTrackInfo->platform_index].scene_object->_31 -
                                          CurrentTerrain->platforms[CurTrackInfo->platform_index].previous_matrix._31) *
                                         old_query->inverse_object_scale;
            TerI->platform_position.z += CurrentTerrain->platforms[CurTrackInfo->platform_index].scene_object->_32 -
                                         CurrentTerrain->platforms[CurTrackInfo->platform_index].previous_matrix._32;
        }
    }
    TerI->position = TerI->platform_normal = TerI->platform_position;
    TerI->movement.x = 0.0f;
    TerI->movement.z = 0.0f;
    tolerance = TerConTol;
    TerI->position.y += tolerance;
    TerI->movement.y = tolerance * -2.0f;
    DerotateMovementVector();
    dist = TerI->separation_epsilon;
    TerI->separation_epsilon = 0.0f;
    HitTerrain();
    StorePlatImpact();
    TerI->separation_epsilon = dist;
    TerrainImpactNorm();
    TerrainImpactPlatform(flags);
    if (TerI->hit_type != 0) {
        ShadNorm = TerI->impact_normal;
    }
    TerI->platform_position.y = TerI->position.y - TerI->collision_radius;
    TerI = old_query;
    if (query->hit_type == 0) {
        NuScratchRelease();
        return count;
    }
    if (NuFabs(query->platform_normal.y - query->platform_position.y - TerI->collision_radius) > TerConTol * 0.5f) {
        NuScratchRelease();
        return count;
    }
    if (query->movement_normal.y < 0.707f) {
        NuScratchRelease();
        return count;
    }
    group = &CurrentTerrain->groups[query->terrain_group_index];
    platform_index = group->scene_index;
    if (movement->y > TerConTol * 0.5f && movement->y > TerConTol * 0.5f + CurrentTerrain->platforms[platform_index].scene_object->_31 -
                                                            CurrentTerrain->platforms[platform_index].previous_matrix._31) {
        NuScratchRelease();
        return count;
    }
    if (query->movement_normal.y >= 0.707f && query->terrain_group_index >= 0 && group->chunk_type == 1) {
        CurrentTerrain->platforms[group->scene_index].flags |= TERRAIN_PLATFORM_FLAG_COLLIDED;
    }
    TerI->platform_position.x = query->platform_position.x;
    if (CurrentTerrain->platforms[CurTrackInfo->platform_index].flags & TERRAIN_PLATFORM_FLAG_ROTATING) {
        TerI->platform_position.y = TerI->collision_radius + query->platform_position.y;
    } else {
        TerI->platform_position.y = TerI->collision_radius + query->platform_position.y + (float)0.0025f;
    }
    platform_z = query->platform_position.z;
    TerI->platform_position.z = platform_z;
    points[0].x = TerI->platform_position.x - TerI->position.x;
    points[0].y = TerI->platform_position.y - TerI->position.y;
    points[0].z = platform_z - TerI->position.z;
    points[0].w = NuFsqrt(points[0].x * points[0].x + points[0].y * points[0].y + points[0].z * points[0].z);
    points[0].x = NuFdiv(points[0].x, points[0].w);
    points[0].y = NuFdiv(points[0].y, points[0].w);
    points[0].z = NuFdiv(points[0].z, points[0].w);
    points[1].x = TerI->position.x;
    points[1].y = TerI->position.y;
    points[1].z = TerI->position.z;
    clear = TerrainPlatformMoveCheck(&TerI->platform_position, &TerI->platform_normal, platform_index, 1, 0);
    if (TerI->hit_type != 0 && TerI->terrain_group_index >= 0) {
        TERRAIN_GROUP *hit_group = &CurrentTerrain->groups[TerI->terrain_group_index];
        if (hit_group->chunk_type == 1) {
            CurTrackInfo->platform_index = hit_group->scene_index;
        }
        if (TerI->platform_normal.y * points[0].y + TerI->platform_normal.x * points[0].x + TerI->platform_normal.z * points[0].z < -0.7f) {
            clear = 1;
        }
    }
    --count;
    if (clear == 0 && count > 0) {
        dist = (TerI->position.x - points[1].x) * points[0].x + (TerI->position.y - points[1].y) * points[0].y +
               (TerI->position.z - points[1].z) * points[0].z;
        if (dist < points[0].w && FullDeflectTest(&TerI->platform_normal, (NUVEC *)&points[0].x, &TerI->platform_position)) {
            dist2 =
                points[0].x * TerI->platform_position.x + points[0].y * TerI->platform_position.y + points[0].z * TerI->platform_position.z;
            if (dist2 > 0.0f) {
                dist2 = (points[0].w - dist) / dist2;
                if (dist2 < (float)0.8f) {
                    TerI->platform_position.x = TerI->platform_position.x * dist2 + TerI->position.x;
                    TerI->platform_position.y = TerI->platform_position.y * dist2 + TerI->position.y;
                    TerI->platform_position.z = TerI->platform_position.z * dist2 + TerI->position.z;
                }
            }
        }
    } else if (clear != 0) {
        TerrPoly = query->surface;
        TerI->position = TerI->platform_position;
        if (movement->y < 0.0f) {
            FullDeflect(&ShadNorm, &TerI->movement, &TerI->movement);
            FullDeflect(&ShadNorm, movement, movement);
        } else {
            TerI->movement.y *= (float)0.75f;
        }
        TerI->hit_flags[1] = 1;
        PlatformConnect((char *)(old_query->hit_flags), &old_query->movement, movement,
                        CurrentTerrain->groups[query->terrain_group_index].scene_index);
    }
    NuScratchRelease();
    TerI = old_query;
    return count;
}

static TERRAIN_TRACK_SLOT *ScanTerrId(void *id) {
    int slot_index;
    for (slot_index = 0; slot_index < TERRAIN_TRACK_SLOT_COUNT; ++slot_index) {
        if (CurrentTerrain->track_slots[slot_index].id == id) {
            return &CurrentTerrain->track_slots[slot_index];
        }
    }
    return NULL;
}

void NewTerrainScaleYMask(NUVEC *position, NUVEC *movement, u8 *hit_flags, int object_index, float radius, float collision_radius,
                          float object_scale, int embedded_retry, int scan_flags, int terrain_mask) {
    u8 *info = TerrPolyInfo.material;
    float inverse;
    int resolved;
    int scan_count;
    info[0] = 0;
    info[1] = 0;
    info[2] = 0;
    info[3] = 0;
    TerrImpact = 0;
    plathitid = -1;
    TerrPolyObj = -1;
    TerrPoly = 0;
    TerrWallInfo = 0;
    PlatCrush = 0;
    terrhitflags = 0;
    castnum = -1;

    if (CurrentTerrain == NULL) {
        TerImpactData = 0;
        return;
    }

    TerrLastImpact.hit_type = 0.0f;
    CurTrackInfo = ScanTerrId(hit_flags);
    TerrOverRideScan = 0;

    TerI = (TerrainQuery_s *)(NuScratchAlloc32(sizeof(TerrainQuery_s)));
    TerI->object_scale = object_scale;
    TerI->object_scale_sq = object_scale * object_scale;
    inverse = NuFdiv(1.0f, object_scale);
    TerI->inverse_object_scale = inverse;
    TerI->inverse_object_scale_sq = inverse * inverse;
    TerI->collision_radius = collision_radius;
    TerI->inverse_collision_radius = NuFdiv(1.0f, collision_radius);
    TerI->collision_radius_sq = collision_radius * collision_radius;

    TerI->start_position.x = TerI->position.x = position->x;
    TerI->start_position.y = TerI->position.y = collision_radius * object_scale + position->y;
    TerI->start_position.z = TerI->position.z = position->z;
    TerI->start_movement.x = TerI->movement.x = movement->x;
    TerI->start_movement.y = TerI->movement.y = movement->y;
    TerI->start_movement.z = TerI->movement.z = movement->z;
    TerI->object_index = (i16)object_index;
    TerI->flags &= ~1u;
    TerI->radius = radius;
    TerI->hit_flags = hit_flags;
    TerI->scan_result = 0;
    TerI->separation_epsilon = 0.005f;
    TerI->compare_epsilon = 0.000005f;
    castnum = -1;
    if (scan_flags != 0) {
        scan_flags = 0x40;
    } else {
        scan_flags = 0;
    }
    ScanTerrain(1, terrain_mask, scan_flags);

    if (hit_flags[1] != 0) {
        float absolute_x;
        absolute_x = NuFabs(movement->x);
        if (absolute_x < radius) {
            float absolute_y;
            absolute_y = NuFabs(movement->y);
            if (absolute_y < radius) {
                float absolute_z;
                absolute_z = NuFabs(movement->z);
                if (absolute_z < radius && platinrange == 0) {
                    NuScratchRelease();
                    terrhitflags |= 2;
                    ShadNorm.x = 0.0f;
                    ShadNorm.y = 1.0f;
                    ShadNorm.z = 0.0f;
                    TerrShapeAdjCnt = 0;
                    TerImpactData = 0;
                    return;
                }
            }
        }
    }

    TerI->position.y = TerI->position.y * TerI->inverse_object_scale;
    TerI->movement.y = TerI->movement.y * TerI->inverse_object_scale;
    hit_flags[0] = 0;
    hit_flags[1] = 0;

    scan_count = PlatformChecks(6, movement);
    do {
        DerotateMovementVector();
        HitTerrain();
        TerrainImpactNorm();
        StorePlatImpact();

        resolved = 0;
        if (TerI->hit_type > TERRAIN_HIT_TYPE_SECOND_NORMAL && TerI->terrain_group_index != -1 &&
            CurrentTerrain->groups[TerI->terrain_group_index].chunk_type == TERRAIN_CHUNK_GROUP_SECONDARY) {
            NUVEC before;
            int embedded;
            --scan_count;
            NewTerrStoreAnyInfo();
            before = TerI->position;
            embedded = TerrainPlatformEmbedded(movement);
            if (embedded == 0 && (before.x != TerI->position.x || before.y != TerI->position.y || before.z != TerI->position.z)) {
                resolved = 1;
            }
        }

        if (resolved == 0) {
            --scan_count;
            if (TerI->hit_type != TERRAIN_HIT_TYPE_NONE && TerI->terrain_group_index >= 0) {
                TERRAIN_POLYGON_INFO *surface;
                float wall_limit;
                ShadNorm = TerI->impact_normal;

                surface = TerI->surface;
                if (surface != NULL) {
                    wall_limit = TerI->movement_normal.y * surface->normals[0].y + TerI->movement_normal.x * surface->normals[0].x +
                                 TerI->movement_normal.z * surface->normals[0].z;
                } else {
                    wall_limit = 0.707f;
                }

                if (CurrentTerrain->groups[TerI->terrain_group_index].chunk_type == TERRAIN_CHUNK_GROUP_SECONDARY) {
                    wall_limit =
                        (TerI->hit_type & TERRAIN_HIT_TYPE_CLASS_MASK) > TERRAIN_HIT_TYPE_FACE && wall_limit < 0.95f ? 0.98f : 0.707f;
                } else {
                    wall_limit = TerI->shape_adjusted != 0 ? 1.1f : -1.1f;
                }

                if (wallover != 0.0f) {
                    wall_limit = wallover;
                }
                if ((TerI->hit_type & TERRAIN_HIT_TYPE_CLASS_MASK) != TERRAIN_HIT_TYPE_FACE) {
                    wall_limit = 0.707f;
                }
                if (surface != NULL && TerI->terrain_group_index >= 0 &&
                    (surface->normal_flags & TERRAIN_SURFACE_CLASS_MASK) == TERRAIN_SURFACE_CLASS_WALL_OVERRIDE) {
                    TerI->position.x += TerI->movement_normal.x * 0.001f;
                    TerI->position.z += TerI->movement_normal.z * 0.001f;
                    wall_limit = 1.1f;
                }

                if (TerI->impact_normal.y >= wall_limit &&
                    CurrentTerrain->groups[TerI->terrain_group_index].chunk_type == TERRAIN_CHUNK_GROUP_SECONDARY) {
                    CurrentTerrain->platforms[CurrentTerrain->groups[TerI->terrain_group_index].scene_index].flags |=
                        TERRAIN_PLATFORM_FLAG_COLLIDED;
                }
            }

            if (TerrShapeAdjCnt != 0) {
                if (TerrShapeSideStep(position, movement, hit_flags) != 0) {
                    TerrainImpact(position, movement, hit_flags);
                }
            } else {
                TerrainImpact(position, movement, hit_flags);
            }

            TerrLastImpact.position.x = TerI->position.x - TerI->movement_normal.x * TerI->collision_radius;
            TerrLastImpact.position.y = (TerI->position.y - TerI->movement_normal.y * TerI->collision_radius) * TerI->object_scale;
            TerrLastImpact.position.z = TerI->position.z - TerI->movement_normal.z * TerI->collision_radius;
            TerrLastImpact.hit_type = (float)TerI->hit_type;
        }

        if (TerI->hit_type != TERRAIN_HIT_TYPE_NONE) {
            TerrImpact = TerI->surface == NULL ? 2 : 1;
            TerrImpactPos.x = TerI->position.x - TerI->movement_normal.x * TerI->collision_radius;
            TerrImpactPos.y = (TerI->position.y - TerI->movement_normal.y * TerI->collision_radius) * TerI->object_scale;
            TerrImpactPos.z = TerI->position.z - TerI->movement_normal.z * TerI->collision_radius;
            TerrImpactNormal = TerI->impact_normal;
        }
    } while (TerI->hit_type != TERRAIN_HIT_TYPE_NONE && scan_count > 0 &&
             TerI->movement_normal.y * TerI->movement_normal.y + TerI->movement_normal.x * TerI->movement_normal.x +
                     TerI->movement_normal.z * TerI->movement_normal.z <=
                 1.5f);

    if (TerI->hit_type != TERRAIN_HIT_TYPE_NONE) {
        position->x = TerI->position.x;
        position->y = TerI->position.y * TerI->object_scale - TerI->collision_radius * TerI->object_scale;
        position->z = TerI->position.z;
    } else if (scan_count > 3 && hit_flags[0] == 0 && hit_flags[1] == 0 && embedded_retry != 0) {
        TerI->position.x = position->x;
        TerI->position.y = TerI->inverse_object_scale * position->y + TerI->collision_radius + 0.003f;
        TerI->position.z = position->z;
        TerI->movement.x = 0.0f;
        TerI->movement.y = -0.007f;
        TerI->movement.z = 0.0f;
        DerotateMovementVector();
        HitTerrain();
        if (TerI->hit_type != TERRAIN_HIT_TYPE_NONE &&
            (TerI->terrain_group_index < 0 ||
             (TerI->surface->normal_flags & TERRAIN_SURFACE_CLASS_MASK) != TERRAIN_SURFACE_CLASS_WALL_OVERRIDE)) {
            TerrainImpactNorm();
            ShadNorm = TerI->impact_normal;
            TerI->start_movement.x = movement->x;
            TerI->start_movement.y = movement->y;
            TerI->start_movement.z = movement->z;
            TerrainImpact(position, movement, hit_flags);
            position->x = TerI->position.x;
            position->y = TerI->position.y * TerI->object_scale - TerI->collision_radius * TerI->object_scale;
            position->z = TerI->position.z;
            movement->x = TerI->start_movement.x;
            movement->y = TerI->start_movement.y;
            movement->z = TerI->start_movement.z;
        }
    }

    NuScratchRelease();
    TerrShapeAdjCnt = 0;
    TerImpactData = 0;
}
