// from saga-pc src/legoapi/props/system/socksys.h
#pragma once

#ifdef __cplusplus
extern "C" {
#endif
#include "common.h"
#include "nu2api/numath/nuvec.h"
#ifdef __cplusplus
}
#endif

typedef struct SOCKROT {
    u16 x;
    u16 y;
} SOCKROT;

typedef struct socksegment_s { // size 0x80
    NUVEC min;                 // 0x00
    NUVEC max;                 // 0x0c
    NUVEC planes[6];           // 0x18
    NUVEC midpoint;            // 0x60
    NUVEC next_midpoint;       // 0x6c
    f32 length;                // 0x78
    f32 distance_from_start;   // 0x7c
} SOCKSEGMENT;

/* sock_s.flags: set by the keywords of a sock's block in the config. */
#define SOCK_FLAG_NO_CD 0x1                        /* no c and d splines of the cam spline's length: it runs on a and b alone */
#define SOCK_FLAG_MID_FORCE_Y 0x2                  /* mid_force y */
#define SOCK_FLAG_MID_FORCE_XZ 0x4                 /* mid_force xz (xyz clears it) */
#define SOCK_FLAG_MID_FORCE_DOWN 0x8               /* mid_force_down */
#define SOCK_FLAG_CLAMP_TARGET_Y 0x20              /* y_limits */
#define SOCK_FLAG_MOVE_ANGLE 0x40                  /* move_angle */
#define SOCK_FLAG_PROJECT_CAMERA_FROM_PLAYER 0x80  /* cam_behind_setting */
#define SOCK_FLAG_PLAYER_DRIFT 0x100               /* player_drift */
#define SOCK_FLAG_TURN_OFF 0x200                   /* turn_off, SockOff */
#define SOCK_FLAG_SCALE_LATERAL_OFFSET 0x400       /* cam_scale_lateral */
#define SOCK_FLAG_TWO_PLAYER_PLANAR_PULLBACK 0x800 /* cam_pullback_ratio_xz */
#define SOCK_FLAG_MISC_1 0x1000                    /* set_misc_1 */
#define SOCK_FLAG_MISC_2 0x2000                    /* set_misc_2 */
#define SOCK_FLAG_CAMERA_DISTANCE_XZ 0x4000        /* cam_dist_to_target_xz */

struct nugspline_s;
struct nugscn_s;

typedef struct sock_s {             // size 0xf8
    struct nugspline_s *cam;        // 0x00
    struct nugspline_s *a;          // 0x04
    struct nugspline_s *b;          // 0x08
    struct nugspline_s *c;          // 0x0c
    struct nugspline_s *d;          // 0x10
    struct nugspline_s *mid;        // 0x14
    struct nugspline_s *left;       // 0x18
    struct nugspline_s *right;      // 0x1c
    struct nugspline_s *look;       // 0x20
    struct nugspline_s *lateral;    // 0x24
    struct nugspline_s *trackin;    // 0x28
    u16 length;                     // 0x2c
    u8 valid;                       // 0x2e
    u8 looped;                      // 0x2f
    SOCKSEGMENT *segments;          // 0x30
    SOCKROT *cam_rotations;         // 0x34
    SOCKROT *mid_rotations;         // 0x38
    NUVEC min;                      // 0x3c
    NUVEC max;                      // 0x48
    NUVEC center;                   // 0x54
    f32 extent;                     // 0x60
    u16 flags;                      // 0x64
    u8 pad_66[2];                   // 0x66
    u8 type;                        // 0x68
    u8 look_ahead_segments;         // 0x69
    u16 input_yaw;                  // 0x6a
    f32 current_speed;              // 0x6c
    f32 mid_force_inner_radius;     // 0x70
    f32 mid_force_outer_radius;     // 0x74
    f32 look_scale;                 // 0x78
    f32 look_width;                 // 0x7c
    f32 look_height;                // 0x80
    f32 look_ratio_xz;              // 0x84
    f32 look_ratio_y;               // 0x88
    f32 cam_pos_seek;               // 0x8c
    f32 cam_angle_seek;             // 0x90
    f32 loop_length;                // 0x94
    f32 camera_local_x_ratio;       // 0x98
    f32 camera_vertical_ratio;      // 0x9c
    f32 camera_lateral_ratio;       // 0xa0
    NUVEC camera_arena_offset;      // 0xa4
    f32 camera_rail_offset;         // 0xb0
    NUVEC camera_arena_blend;       // 0xb4
    f32 camera_distance_to_target;  // 0xc0
    f32 camera_pullback_ratio;      // 0xc4
    f32 single_player_pullback;     // 0xc8
    f32 two_player_pullback;        // 0xcc
    f32 camera_height_above_ground; // 0xd0
    f32 camera_shake;               // 0xd4
    u32 overlap_exclusion_mask[1];  // 0xd8
    char name[16];                  // 0xdc
    f32 overlap_blend_ratio;        // 0xec
    struct nuhspecial_s *objects;   // 0xf0
    u16 object_count;               // 0xf4
    u16 pad_f6;                     // 0xf6
} SOCK;

/* A word of the config that sets a sock's type (name ours). */
typedef struct SOCKTYPENAME_s {
    char *name;
    u8 value;
} SOCKTYPENAME;

typedef struct socksys_s { // size 0x8
    SOCK *socks;           // 0x0
    int count;             // 0x4
} SOCKSYS;

/* Where something is along the socks, the tubes the camera and the players move in. */
typedef struct SOCKPOSITION {
    unsigned char unknown_00; /* 0x00 */
    signed char sock_index;   /* 0x01 */
    i16 segment;              /* 0x02 */
    float ratio;              /* 0x04 */
    NUVEC midpoint;           /* 0x08 */
    NUVEC camera_position;    /* 0x14 */
    SOCKROT camera_rotation;  /* 0x20 */

    union { /* 0x24 */
        SOCKROT midpoint_rotation;

        struct {
            u16 midpoint_pitch;
            u16 heading;
        };
    };

    i16 next_segment;            /* 0x28 */
    signed char candidate_count; /* 0x2a */
    unsigned char flags;         /* 0x2b */
    float distance;              /* 0x2c */
    float normalized_distance;   /* 0x30 */
    unsigned int candidate_mask; /* 0x34 */
} SOCKPOSITION;

typedef char check_SOCKPOSITION_size[sizeof(SOCKPOSITION) == 0x38 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    extern int complexsockposition_forcesock;
    void ComplexSockPosition(SOCKSYS *sock_sys, NUVEC *position, int prior_sock, int prior_segment, SOCKPOSITION *result);
    void ComplexSockAngles(SOCKROT *angles);
    SOCK *FindSock(SOCKSYS *sys, char *name);
    void MoveSockPosition(SOCKSYS *sys, SOCKPOSITION *from, float distance, SOCKPOSITION *to);
    void SetSockPostion(SOCKSYS *sys, SOCKPOSITION *position, int index, int section, float ratio);
    float MidDistanceFromSockStart(SOCKSYS *, SOCKPOSITION *);
    void SockOff(SOCKSYS *sys, int index);
    void SockOn(SOCKSYS *sys, int index);
#ifdef __cplusplus
}
#endif
