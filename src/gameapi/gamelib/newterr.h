// from saga-pc src/legoapi/render/core/gameliball.h
#ifndef NEWTERR_H
#define NEWTERR_H

#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/numath.h"
#include "nu2api/numath/nuvec4.h"
#include "gameapi/gamelib/NewTerrain.h"

typedef struct TERRAIN_POLYGON_INFO {
    float min_x;       /* 0x00 */
    float max_x;       /* 0x04 */
    float min_y;       /* 0x08 */
    float max_y;       /* 0x0c */
    float min_z;       /* 0x10 */
    float max_z;       /* 0x14 */
    NUVEC vertices[4]; /* 0x18 */
    NUVEC normals[2];  /* 0x48 */

    union {
        unsigned int packed_metadata;

        struct {
            unsigned char material[2];  /* 0x60 */
            unsigned char flags;        /* 0x62 */
            unsigned char normal_flags; /* 0x63 */
        };
    }; /* 0x60 */
} TERRAIN_POLYGON_INFO;

typedef struct TERRAIN_SHAPE_BATCH {
    i16 kind;    /* 0x00 */
    i16 count;   /* 0x02 */
    float min_x; /* 0x04 */
    float max_x; /* 0x08 */
    float min_z; /* 0x0c */
    float max_z; /* 0x10 */
} TERRAIN_SHAPE_BATCH;

typedef struct TERRAIN_SKIN_STREAM {
    TERRAIN_SHAPE_BATCH header;       /* 0x00 */
    TERRAIN_POLYGON_INFO polygons[1]; /* 0x14 */
} TERRAIN_SKIN_STREAM;

typedef struct TerrainQuery_s {
    unsigned int flags;                           /* 0x000 */
    NUVEC start_position;                         /* 0x004 */
    NUVEC start_movement;                         /* 0x010 */
    NUVEC position;                               /* 0x01c */
    NUVEC movement;                               /* 0x028 */
    unsigned char scan_result;                    /* 0x034 */
    unsigned char shape_adjusted;                 /* 0x035 */
    i16 object_index;                             /* 0x036 */
    float radius;                                 /* 0x038 */
    float horizontal_movement_length;             /* 0x03c */
    unsigned char *hit_flags;                     /* 0x040 */
    float movement_pitch;                         /* 0x044 */
    float movement_yaw;                           /* 0x048 */
    float movement_length;                        /* 0x04c */
    float collision_radius;                       /* 0x050 */
    float collision_radius_sq;                    /* 0x054 */
    float inverse_collision_radius;               /* 0x058 */
    float object_scale;                           /* 0x05c */
    float object_scale_sq;                        /* 0x060 */
    float inverse_object_scale;                   /* 0x064 */
    float inverse_object_scale_sq;                /* 0x068 */
    i16 terrain_group_index;                      /* 0x06c */
    unsigned char pad_06e[2];                     /* 0x06e */
    NUVEC local_start;                            /* 0x070 */
    NUVEC local_end;                              /* 0x07c */
    unsigned char hit_type;                       /* 0x088 */
    unsigned char hit_edge;                       /* 0x089 */
    i16 scan_group_index;                         /* 0x08a */
    void *scan_list;                              /* 0x08c */
    struct TERRAIN_POLYGON_INFO *surface;         /* 0x090 */
    struct TERRAIN_POLYGON_INFO *working_surface; /* 0x094 */
    float hit_time;                               /* 0x098 */
    float unclamped_hit_time;                     /* 0x09c */
    float separation_epsilon;                     /* 0x0a0 */
    float compare_epsilon;                        /* 0x0a4 */
    NUVEC movement_normal;                        /* 0x0a8 */
    NUVEC impact_normal;                          /* 0x0b4 */
    NUVEC platform_position;                      /* 0x0c0 */
    NUVEC platform_normal;                        /* 0x0cc */
    NUVEC previous_movement_normal;               /* 0x0d8 */
    unsigned char pad_0e4[0x18];                  /* 0x0e4 */
    NUVEC transformed_vertices[4];                /* 0x0fc */
    unsigned char pad_12c[0x1c];                  /* 0x12c */

    union {
        unsigned char scan_list_storage[0x800];
        TERRAIN_SCAN_WORD scan_words[512];
    }; /* 0x148 */
} TerrainQuery_s;

typedef struct TERRAIN_FILE_CHUNK {
    i16 chunk_count;                /* 0x00 */
    u16 version;                    /* 0x02 */
    unsigned int data_word_count;   /* 0x04 */
    NUVEC origin;                   /* 0x08 */
    i16 chunk_type;                 /* 0x14 */
    u16 scene_index;                /* 0x16 */
    unsigned char unknown_18[0x14]; /* 0x18 */
    unsigned int platform_flags;    /* 0x2c */
    u16 unknown_30;                 /* 0x30 */
    u16 group_info;                 /* 0x32 */
} TERRAIN_FILE_CHUNK;

typedef struct TERRAIN_SPATIAL_NODE {
    u16 point_count;   /* 0x0 */
    u16 material_mask; /* 0x2 */
    NUVEC points[1];   /* 0x4 */
} TERRAIN_SPATIAL_NODE;

typedef struct TERRAIN_SPATIAL_CHUNK {
    TERRAIN_SPATIAL_NODE *previous; /* 0x00 */
    TERRAIN_SPATIAL_NODE node;      /* 0x04 */
} TERRAIN_SPATIAL_CHUNK;

typedef struct TERRAIN_SKIN_BLEND {
    NUMTX end_matrix;             /* 0x00 */
    NUVEC row_amplitude;          /* 0x40 */
    unsigned char opaque4c_50[4]; /* 0x4c */
    NUVEC translation_amplitude;  /* 0x50 */
} TERRAIN_SKIN_BLEND;

typedef struct TERRAIN_SKIN_INFO {
    NUMTX *matrix;                   /* 0x00 */
    const TERRAIN_SKIN_BLEND *blend; /* 0x04 */

    union {
        const NUVEC4 (*sample_rows)[11]; /* four sampled matrix rows of 11 steps each */
        NUMTX *static_matrix;            /* static platform matrix */
    }; /* 0x08 */

    float scale;                         /* 0x0c */
    TERRAIN_SKIN_STREAM *original_shape; /* 0x10 */
    i16 group_index;                     /* 0x14 */
    i16 pool_slot;                       /* 0x16 */
    i16 mode;                            /* 0x18 */
    i16 vertex_order;                    /* 0x1a */
} TERRAIN_SKIN_INFO;

typedef struct TERRAIN_SKIN_USE_RECORD {
    int last_use;                /* 0x0 */
    i16 skin_index;              /* 0x4 */
    unsigned char unknown_06[2]; /* 0x6 */
} TERRAIN_SKIN_USE_RECORD;

/* A point of a wall spline near the moving object. */
typedef struct TERRAIN_WALL_POINT {
    NUVEC position;            /* 0x0 */
    unsigned char material[4]; /* 0xc */
} TERRAIN_WALL_POINT;

enum {
    TERRAIN_CHUNK_GROUP_PRIMARY = 0,
    TERRAIN_CHUNK_GROUP_SECONDARY = 1,
    TERRAIN_CHUNK_SPATIAL_INDEX = 2,
    TERRAIN_CHUNK_CRASH_DATA = 3,
    TERRAIN_INDEX_LEVEL_COUNT = 17,
    TERRAIN_CELL_RECORD_COUNT = 257,
    TERRAIN_TRACK_SLOT_COUNT = 64,
    TERRAIN_GRID_WIDTH = 7,
    TERRAIN_GRID_CELL_COUNT = 49,
    TERRAIN_PLATFORM_CELL = 256,
    TERRAIN_PLATFORM_FLAG_ROTATING = 1,
    TERRAIN_PLATFORM_FLAG_COLLIDED = 2,
    TERRAIN_PLATFORM_FLAG_DISPLAY_LIST_BACKED = 4,
    TERRAIN_TRACK_CONTACT_NONE = 0,
    TERRAIN_SHAPE_FLAG_MATERIAL_ALIAS = 0x80,
    TERRAIN_SHAPE_FLAG_MATERIAL_HIGH_BIT = 0x40,
    TERRAIN_SHAPE_NORMAL_FLAG_FIRST_STEEP = 1,
    TERRAIN_SHAPE_NORMAL_FLAG_SECOND_STEEP = 2
};

#endif
