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
static TERRAIN_CALLBACK_LIFECYCLE PlatCallback[8];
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
    VARIPTR *cursor;
    VARIPTR saved_cursor;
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

float NewShadow(NUVEC *ppos, float size, float ytol, int extramask) {
    return NewShadowEx(ppos, size, ytol, ytol, extramask);
}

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
