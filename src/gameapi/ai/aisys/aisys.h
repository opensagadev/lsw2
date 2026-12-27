#ifndef AISYS_H
#define AISYS_H

#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/numath.h"
#include "nu2api/nucore/nulist.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/numath/nuvu0.h"

#define AISIDE_DEFAULT 3
#define AISIDE_GOODIE -1
#define AISIDE_GOODIE_BADDIE 2
#define AISIDE_NEUTRAL 0
#define AISIDE_BADDIE 1

typedef struct AIEDITOR_s {
    void *gameaieditor;
    struct eduimenu_s *main_menu;
    NUGSCN *scene;
    void *terrain;
    NUVEC real_cam_pos;
    NUVEC real_cam_dp;
    NUVEC cam_pos;
    int cam_ax;
    int cam_ay;
    char pad_3c[0x24c74 - 0x3c];
    int over_selected : 1;
    int active : 1; /* the editor is open: the creatures draw their debug sets */
    int dont_move_cursor : 1;
} AIEDITOR;

typedef char check_AIEDITOR_flags[sizeof(AIEDITOR) == 0x24c78 ? 1 : -1];

/* aisys.c: the AI editor while it's open. */
extern AIEDITOR *aieditor;

/* aidraw.c */
void AiRndrLine3dDbg(float x0, float y0, float z0, float x1, float y1, float z1, unsigned int colour);

typedef struct AISCRIPT_s AISCRIPT;
typedef struct AIREFSCRIPT_s AIREFSCRIPT;

typedef struct AISTATE_s {
    NULISTLNK lnk;
    NULISTHDR conditions;
    NULISTHDR actions;
    char *name;
    NULISTHDR refscripts;
} AISTATE;

/* AISCRIPTPROCESS.action_data1 of the engage actions */
#define AIENGAGE_OFFSCREEN 1          /* fire at what is off the screen */
#define AIENGAGE_KEEP_RANGE 2         /* "minrange": do not come nearer */
#define AIENGAGE_NO_FIRE_IN_MINICUT 4 /* hold the fire during a mini cut */
#define AIENGAGE_CIRCLE 8             /* go round the opponent */
#define AIENGAGE_BACKING_OFF 0x10     /* too near, walking backwards */

typedef struct APIOBJECT_s APIOBJECT;
typedef struct AIPACKET_s AIPACKET;

/* One connection between two nodes of a path. */
typedef struct AIPATHCNX_s {
    unsigned int flags[2];
    unsigned int orig_flags[2];
    unsigned char ix[2];
    i16 roty;
    u16 routes;
    char open;
    unsigned char last_checksum;
    float dist;
    float xzdist;
    float max_xzdist;
} AIPATHCNX;

typedef struct AIROUTE_s {
    char *name;
    unsigned char *remap_full2reduced;
    unsigned char *remap_reduced2full;
    unsigned char *exitnodes;
    unsigned char nnodes;
    unsigned char nexits;
    char pad[2];
    unsigned char **routes;
    u64 users;
    u64 original_users;
} AIROUTE;

typedef struct AIPATHNODE_s {
    char *name;
    NUVEC p;
    float r;
    float r2;
    float miny;
    float dminy;
    float maxy;
    float dmaxy;
    unsigned char ncnx;
    unsigned char appflags;
    unsigned char on_platform;
    unsigned char flags;
    u16 levelcnx;
    unsigned char distance_ixs[2];
    AIPATHCNX **cnxs;
    float distances[2];
    NUHSPECIAL platform;
    NUVEC spos;
    u16 routes;
    u16 routeaccess;
} AIPATHNODE;

enum { AIANTINODE_CIRCLE = 0, AIANTINODE_ELLIPSE = 1, AIANTINODE_RECTANGLE = 2, AIANTINODE_NUMTYPES = 3 };

typedef struct AIANTINODE_s {
    NUVEC p;
    float r;
    float miny;
    float dminy;
    float maxy;
    float dmaxy;
    NUHSPECIAL platform;
    NUVEC spos;
    NUANG roty;
    NUANG sroty;
    float rx;
    float rz;
    unsigned char used;
    unsigned char flags;
    unsigned char type;
    unsigned char on_platform;
    u64 ignore_mask;
} AIANTINODE;

typedef struct AIPATH_s {
    char name[16];
    unsigned char nnodes;
    unsigned char flags;
    u16 ncnxs;
    unsigned char nspecialroutes;
    unsigned char pad[3];
    unsigned char updatedpos[32];
    unsigned char occupied[32];
    unsigned char current_occupied[32];
    unsigned char search_checksum;
    unsigned char search_resetnode;
    unsigned char pad1;
    unsigned char pad2;
    AIPATHNODE *nodes;
    AIPATHCNX *cnxs;
    unsigned char **routes;
    AIROUTE *specialroutes;
} AIPATH;

typedef struct AIPATHSYS_s {
    unsigned char npaths;
    unsigned char pad1;
    unsigned char pad2;
    unsigned char pad3;
    AIPATH **paths;
    AIPATH *levelpath;
} AIPATHSYS;

typedef struct AIPATHINFO_s {
    AIPATH *path;
    AIPATHCNX *cnx;
    unsigned char dir;
    unsigned char pad;
    u16 gameflags;
    u16 nextcheck;
    u16 onpath : 1;
    u16 onpathlast : 1;
    u16 checkedroute : 1;
    u16 narrow_path : 1;
    float dist;
    float width;
} AIPATHINFO;

typedef struct AILOCATOR_s {
    char name[16];
    NUVEC pos;
    NUANG roty;
    AIPATHINFO pathinfo;
    NUANG pathroty;
} AILOCATOR;

typedef struct AIAREA_s {
    char name[16];
    NUVEC pos;
    NUVEC size;
    i16 roty;
    char flags;
    char pad;
    u64 checks;
} AIAREA;

typedef struct AISCRIPTPROCESSSTACK_s {
    float complexparams[4];
    unsigned char firsttimestate;
    unsigned char forcecomplexeval;
} AISCRIPTPROCESSSTACK;

typedef struct AISCRIPTPROCESS_s {
    AISCRIPT *base_aiscript;
    AISCRIPT *aiscript;
    AISTATE *aistate;
    NULISTLNK *aiactionlnk;
    AISTATE *new_aistate;
    float scriptparams[4];
    float script_timer;
    AISCRIPTPROCESSSTACK paramstack[2];
    unsigned int firsttimeaction : 1;
    AIREFSCRIPT *active_refscripts[4];
    int nactive_refscripts;
    unsigned char action_data1;
    unsigned char action_data2;
    u16 action_data6;
    void *action_data3;
    float action_data4;
    float action_data5;
    NUVEC action_pos;
    AIPATHINFO action_pathinfo;
    float action_timer;
    unsigned char interrupt_priority;
    unsigned char interrupt_id;
    u16 action_data7;
    float interrupt_timer;
    AISTATE *interrupt_state;
} AISCRIPTPROCESS;

typedef char check_AISCRIPTPROCESS_size[sizeof(AISCRIPTPROCESS) == 0xac ? 1 : -1];

/* aiscript.c: the parsed form of an AI script. */
typedef struct AISCRIPTCONDITIONDEF_s AICONDITIONDEF;
typedef struct AISCRIPTACTIONDEF_s AIACTIONDEF;

struct AIREFSCRIPT_s {
    NULISTLNK lnk;
    char *name;
    AISCRIPT *script;
    char *returnstatename;
    AISTATE *returnstate;
    unsigned int checkglobalscripts : 1;
    unsigned int checklevelscripts : 1;
    NULISTHDR conditions;
};

typedef struct AICONDITION_s AICONDITION;

struct AICONDITION_s {
    NULISTLNK lnk;
    float param;
    char type;
    char paramix;
    u16 _and : 1;
    u16 useparamix : 1;
    u16 complexparam : 1;
    char *paramarg;
    char *arg;
    void *varg;
    AICONDITIONDEF *conditiondef;
    char *nextstatename;
    AISTATE *nextstate;
};

typedef struct AIACTION_s {
    NULISTLNK lnk;
    char **params;
    int nparams;
    AIACTIONDEF *actiondef;
} AIACTION;

typedef struct AISCRIPTPARAMS_s {
    char *name;
    float default_value;
} AISCRIPTPARAMS;

struct AISCRIPT_s {
    NULISTLNK lnk;
    char *name;
    char *derived_from;
    NULISTHDR states;
    AISCRIPTPARAMS scriptparams[4];
    AISTATE *base;
    unsigned int levelscript : 1;
    unsigned int needs_deriving : 1;
    unsigned int derived_from_level_script : 1;
    NULISTHDR refscripts;
};

typedef struct AIROW_s {
    AIPATHINFO pathinfo;
    NUVEC p;
    NUANG roty;
    AIPATHCNX *nextcnx;
    unsigned char nextdir;
    unsigned char alive;
    char pad[2];
    unsigned int clockwise : 1;
    unsigned int turning : 1;
} AIROW;

typedef struct AIGROUP_s {
    APIOBJECT *leader;
    i16 rotspeed;
    unsigned char nrows;
    unsigned char nmembers;
    unsigned char nacross;
    unsigned char pad[3];
    APIOBJECT *members[16];
    int alive;
    unsigned int used : 1;
    unsigned int can_respawn : 1;
    unsigned int reversed : 1;
    unsigned int in_formation : 1;
    unsigned int row_turning : 1;
    AIROW rows[4];
    float r;
    float xspacing;
    float zspacing;
    float maxspeed;
} AIGROUP;

typedef struct AICREATURE_s {
    char name[16];
    char scriptname[16];
    NUVEC pos;
    NUANG roty;
    AIPATHINFO pathinfo;
    int flags;
    unsigned char set;
    i16 aitype;
    unsigned char ngroup;
    unsigned char nacross;
    char pad1;
    char pad2;
    char pad3;
    unsigned int validpos;
    float xspacing;
    float zspacing;
    float scriptparams[4];
    AIAREA *activate_area;
    AIAREA *area;
    AILOCATOR *locator;
    AILOCATOR *respawn_locator;
    unsigned char activate_difficulty;
    char min_n_respawns;
    char max_n_respawns;
    unsigned char activate_type;
    float min_t_respawn;
    float max_t_respawn;
    float stagger_start;
    float viewdistance;
    float heardistance;
    float maxviewheight;
    float minviewheight;
} AICREATURE;

typedef struct AISYS_s {
    VARIPTR buff;
    VARIPTR endbuff;
    int buffsize;
    AIPATHSYS *aipathsys;
    int ncreatures;
    AICREATURE *creatures;
    NULISTHDR aiscripts;
    int nlocators;
    AILOCATOR *locators;
    int nareas;
    AIAREA *areas;
    AIGROUP groups[16];
    int nantinodes;
    AIANTINODE *antinodes;
    unsigned char nextareacheck;
    unsigned char goody_ix;
    i16 done_reset : 1;
    i16 set_some_baddy_working_opponents : 1;
    void *gameaisys;
    APIOBJECT *player;
    APIOBJECT *player2;
    NUGSCN *scene;
} AISYS;

/* One creature's AI state (GAMEOBJECT.ai_packet). The names saga-pc gives a member, where they differ, are in the comment. */
struct AIPACKET_s {
    AISCRIPTPROCESS processor;            /* 0x000 script_processor */
    APIOBJECT *apiobj;                    /* 0x0ac owner */
    APIOBJECT *nearest_opponent;          /* 0x0b0 */
    float nearest_opponent_range;         /* 0x0b4 nearest_opponent_metric */
    APIOBJECT *working_nearest_opponent;  /* 0x0b8 pending_nearest_opponent */
    float working_nearest_opponent_range; /* 0x0bc pending_nearest_metric */
    APIOBJECT *opponent;                  /* 0x0c0 */
    float opponent_rng;                   /* 0x0c4 opponent_metric */
    APIOBJECT *working_opponent;          /* 0x0c8 pending_opponent */
    float working_opponent_rng;           /* 0x0cc pending_opponent_metric */
    u64 knows_about;                      /* 0x0d0 */
    NUVEC goalp;                          /* 0x0d8 movement_destination */
    float goalr;                          /* 0x0e4 movement_stopping_distance */
    NUVEC movep;                          /* 0x0e8 movement_position */
    float mover;                          /* 0x0f4 mover_height */
    i16 insidenodeix;                     /* 0x0f8 inside_path_node */
    i16 anim_override[2];                 /* 0x0fa animation_override_from, animation_override_to */
    u64 typemask;                         /* 0x100 route_mask_low, route_mask_high */
    unsigned char creatdataix;            /* 0x108 creature_index */
    unsigned char jumpmode;               /* 0x109 path_connection_state */
    u16 routesavailable;                  /* 0x10a available_routes */
    unsigned char current_route;          /* 0x10c */
    unsigned char next_route;             /* 0x10d */
    unsigned char state;                  /* 0x10e reset_mode */
    unsigned char speed;                  /* 0x10f goal_speed_mode */
    unsigned char control_system;         /* 0x110 movement_stopped */
    unsigned char pad1;
    unsigned char pad2;
    unsigned char pad3;
    u64 dont_avoid_mask;        /* 0x118 */
    AIGROUP *group;             /* 0x120 */
    unsigned char groupix;      /* 0x124 group_member_index */
    unsigned char column;       /* 0x125 group_column */
    unsigned char row;          /* 0x126 group_row */
    unsigned char nextdir;      /* 0x127 movement_target_direction */
    AIAREA *area;               /* 0x128 */
    AILOCATOR *locator;         /* 0x12c */
    NUVEC aipos;                /* 0x130 terrain_origin */
    AIPATHINFO pathinfo;        /* 0x13c path_info */
    NUVEC pathpos;              /* 0x154 last_path_position */
    AIPATHNODE *goalnode;       /* 0x160 goal_path_node */
    float goalrange;            /* 0x164 movement_instruction_parameter */
    AIPATHNODE *jumptonode;     /* 0x168 path_target, special_move_node */
    AIPATHCNX *nextcnx;         /* 0x16c movement_target */
    float antinode_timer;       /* 0x170 */
    AIPATHCNX *icnx_from;       /* 0x174 intersection_connection */
    AIPATHCNX *icnx_to;         /* 0x178 intersection_target_connection */
    NUVEC intersection_left;    /* 0x17c right_diversion */
    NUVEC intersection_right;   /* 0x188 left_diversion */
    AILOCATOR *respawn_locator; /* 0x194 */
    NUVEC dest_pos;             /* 0x198 fallback_destination */
    float dest_radius;          /* 0x1a4 fallback_stopping_distance */
    float dest_goalrange;       /* 0x1a8 movement_parameter */
    AIPATHINFO dest_pathinfo;   /* 0x1ac fallback_path_info */
    NUVEC *facepos;             /* 0x1c4 movement_look_target */

    union { /* 0x1c8 */
        unsigned int flags;

        struct {
            unsigned int movemode : 3;
            unsigned int ignore_speed : 1;
            unsigned int intersection_clockwise : 1;
            unsigned int intersection_left_valid : 1;
            unsigned int intersection_right_valid : 1;
            unsigned int ignore_wallsplines : 1;
            unsigned int check_wallsplines : 1;
            unsigned int clockwise : 1;
            unsigned int circling : 1;
            unsigned int opponent_is_threat : 1;
            unsigned int working_opponent_is_threat : 1;
            unsigned int can_be_opponent : 1;
            unsigned int been_spotted : 1;
            unsigned int antinode_clockwise : 1;
            unsigned int started_processing : 1;
            unsigned int requires_los : 1;
            unsigned int zero_acceleration : 1;
            unsigned int no_min_speed : 1;
            unsigned int special_route_cannot_reach_destination : 1;
            unsigned int stuck_not_got_capability : 1;
            unsigned int stuck_path_cnx_blocked : 1;
            unsigned int stuck_dont_jump_now : 1;
            unsigned int commander : 1;
            unsigned int dont_do_path_check : 1;
            unsigned int move_range_type : 2;
            unsigned int move_range_returning : 1;
            unsigned int can_teleport : 1;
            unsigned int pre_special_move : 1;
            unsigned int mid_special_move : 1;
        };
    };

    union { /* 0x1cc */
        unsigned int navigation_flags;
        unsigned int going_to_special_move_cnx : 1;
    };

    float move_range;             /* 0x1d0 movement_target_radius */
    unsigned int capabilities;    /* 0x1d4 */
    unsigned int stuck_cnx_flags; /* 0x1d8 frame_state */
    unsigned int n_times_spawned; /* 0x1dc respawn_count */
    float spawn_timer;            /* 0x1e0 spawn_delay */
    float speed_override;         /* 0x1e4 */
    float time_off_path;          /* 0x1e8 */
};

typedef char check_AIPACKET_size[sizeof(struct AIPACKET_s) == 0x1f0 ? 1 : -1];

/* An object the AI moves around: the first part of every GAMEOBJECT (legoapi/gameobject.h, where the
 * members have saga-pc's names). objptr points back at the object itself. */
struct APIOBJECT_s {
    void *objptr;                                   // 0x000
    AIPACKET *ai;                                   // 0x004
    unsigned char pad_008[0x58];                    // 0x008
    struct CHARACTER_MODEL_LAYERS *character_model; // 0x060
    struct characterdata_s *character_data;         // 0x064
    u16 yrot;                                       // 0x068
    u16 move_yrot;                                  // 0x06a
    NUVEC pos;                                      // 0x06c
    NUVEC vel;                                      // 0x078
    NUVEC old_vel;                                  // 0x084
    unsigned char pad_090[0x2c];                    // 0x090
    float RADIUS;                                   // 0x0bc
    unsigned char pad_0c0[0xc8];                    // 0x0c0
    NUVEC min;                                      // 0x188
    NUVEC max;                                      // 0x194
    unsigned char pad_1a0[0x24];                    // 0x1a0
    NUVEC last_safe_pos;                            // 0x1c4
    NUVEC previous_pos;                             // 0x1d0
    NUVEC respawn_pos;                              // 0x1dc
    float stuck_time;                               // 0x1e8
    float bounds_radius;                            // 0x1ec
    float bounds_half_height;                       // 0x1f0
    unsigned char pad_1f4[4];                       // 0x1f4
    u64 collision_identity_mask;                    // 0x1f8
    u64 collision_contact_mask;                     // 0x200
    unsigned int flags;                             // 0x208
    unsigned int used : 1;
    unsigned int dontpush : 1;
    unsigned int stopped : 1;
    unsigned int shadow_terrain : 1;
    unsigned int flat_terrain : 1;
    unsigned int no_terrain : 1;
    unsigned int dont_use_shadow_terrain : 1;
    unsigned int player_control : 1;
    unsigned int ai_override_control : 1;
    unsigned int dont_range_check_los : 1;
    unsigned int dont_check_los : 1;
    unsigned int can_see_behind : 1;
    unsigned int on : 1;
    unsigned int got_lastsafepathpos : 1;
    unsigned int is_jumping : 1;
    unsigned int forceflag : 1;
    unsigned int terrupdatemom : 1;
    unsigned int ignore_antinodes : 1;
    unsigned int interacting_with_antinode : 1;
    unsigned int full_path_search_off : 1;
    unsigned char pad_210[0xc];            // 0x210
    NUHSPECIAL ignore_platforms_antinodes; // 0x21c
    unsigned char pad_228[0x10];           // 0x228
    float vel_mag;                         // 0x238
    float xz_vel;                          // 0x23c
    float viewdistance;                    // 0x240
    float heardistance;                    // 0x244
    float maxviewheight;                   // 0x248
    float minviewheight;                   // 0x24c
    float visibility_extension;            // 0x250
    unsigned char pad_254[0x36];           // 0x254
    u16 unk_28a;                           // 0x28a yrot in saga-pc
    unsigned char pad_28c[2];              // 0x28c
    i16 platform;                          // 0x28e
    signed char player_id;                 // 0x290
    signed char ground;                    // 0x291
    unsigned char pad_292[6];              // 0x292
    unsigned char drawn;                   // 0x298
    unsigned char pad_299[2];              // 0x299
    signed char dead;                      // 0x29b
    unsigned char pad_29c;                 // 0x29c
    unsigned char objid;                   // 0x29d
    unsigned char pad_29e[4];              // 0x29e
    u16 push_priority;                     // 0x2a2
    u16 priority_pushed_by;                // 0x2a4
    APIOBJECT *no_collision_obj;           // 0x2a8
    u64 no_collision_mask;                 // 0x2b0
};

typedef char OffsetCheckApiObj[sizeof(APIOBJECT) == 0x2b8 ? 1 : -1];

/* A named value the scripts and the game pass to each other. */
typedef struct AIMESSAGE_s {
    NULISTLNK lnk;
    char name[32];
    float val;
} AIMESSAGE;

typedef struct AIMESSAGESYS_s {
    int nmessages;
    AIMESSAGE *message_array;
    NULISTHDR free_messages;
    NULISTHDR used_messages;
} AIMESSAGESYS;

/* A path connection that a game object opens and closes: a special, a cut scene or something to build. */
typedef struct AIPATHCNXCONTROLLER_s {
    NULISTLNK lnk;                      /* 0x00 */
    AIPATHCNX *cnx;                     /* 0x08 */
    NUHSPECIAL hspecial;                /* 0x0c */
    struct instNUGCUTSCENE_s *cutscene; /* 0x18 */
    void *buildit;                      /* 0x1c */
    int fakeanimid;                     /* 0x20 */
    unsigned int on_flags;              /* 0x24 */
    unsigned int off_flags;             /* 0x28 */
    unsigned int bitfield[32];          /* 0x2c */
    unsigned int dir : 1;               /* 0xac */
    unsigned int bothways : 1;
    unsigned int checkvisible : 1;
    unsigned int on_open : 1;
    unsigned int off_open : 1;
} AIPATHCNXCONTROLLER;

typedef char OffsetCheckCnxCtl[sizeof(AIPATHCNXCONTROLLER) == 0xb0 ? 1 : -1];

typedef struct AIPATHCNXCONTROLSYS_s {
    int ncontrollers;
    AIPATHCNXCONTROLLER *controllers;
    NULISTHDR free_controllers;
    NULISTHDR used_controllers;
} AIPATHCNXCONTROLSYS;

typedef void CHECKANTINODEFN(APIOBJECT *apiobj, AIANTINODE *antinode, NUVEC *dp, float min_dist_apart);

typedef unsigned char LEVELCHARACTERTYPEID(char *name);
typedef char *LEVELCHARACTERNAME(unsigned char index);
typedef unsigned char LEVELCHARACTERGLOBALID(unsigned char index);
typedef int GLOBALCHARACTERTYPEID(char *name);
typedef char *GLOBALCHARACTERNAME(int id);
typedef void GLOBALCHARACTERRENDER(NUVEC *position, i16 angle, int character, int unused, struct EDCREATURE_s *creature);
typedef void *GLOBALCHARACTERHGOBJ(int id);
typedef void CLEARAICREATURES(void);
typedef float GETCHARACTERGOALSPEED(APIOBJECT *apiobj);
typedef float GETVIEWRANGEFN(int id);
typedef float GETHEARDISTANCEFN(int id);
typedef float GETMAXVIEWHEIGHTFN(int id);
typedef float GETMINVIEWHEIGHTFN(int id);
typedef int FINDALTERNATIVESPECIALOBJECT(struct AISYS_s *aisys, NUHSPECIAL *special);
typedef int AIACTIONPARSESPEED(char *param, unsigned char *speed);
typedef void SCRIPTPROCESSFIRSTTIMEACTION(struct AISYS_s *aisys, AIPACKET *ai, AISCRIPTPROCESS *processor);
typedef int AIRESPAWNONPATH(APIOBJECT *apiobj);
typedef int AIBIGJUMPTODESTINATION(APIOBJECT *apiobj, NUVEC *dest);
typedef void GAMEAILOAD(struct AISYS_s *aisys, int version, NUGSCN *scene, VARIPTR *buff, VARIPTR *endbuff);
typedef int GAMEPARAMTOFLOAT();
typedef int PREPARINGFORSPECIALMOVE(AIPACKET *ai, APIOBJECT *apiobj, int ground);
typedef int MIDSPECIALMOVE(struct AISYS_s *aisys, AIPACKET *ai, APIOBJECT *apiobj);
typedef APIOBJECT *GETNAMEDAPIOBJECT(struct AISYS_s *aisys, char *name);

void AiSysUsePackFile(int b);
void AiSysOnlyUsePakFile(int b);
void AiSysSetStateDebugee(AISCRIPTPROCESS *pProc);
void InitFn_LevelCharacterTypeID(LEVELCHARACTERTYPEID *fn);
void InitFn_LevelCharacterName(LEVELCHARACTERNAME *fn);
void InitFn_LevelCharacterGlobalID(LEVELCHARACTERGLOBALID *fn);
void InitFn_GlobalCharacterTypeID(GLOBALCHARACTERTYPEID *fn);
void InitFn_GlobalCharacterName(GLOBALCHARACTERNAME *fn);
void InitFn_GlobalCharacterRender(GLOBALCHARACTERRENDER *fn);
void InitFn_GlobalCharacterHGobj(GLOBALCHARACTERHGOBJ *fn);
void InitFn_ClearAICreatures(CLEARAICREATURES *fn);
void InitFn_AIBigJumpToDestination(AIBIGJUMPTODESTINATION *fn);
void InitFn_GetCharacterGoalSpeedFn(GETCHARACTERGOALSPEED *fn);
void InitFn_FindAlternativeSpecialObjectFn(FINDALTERNATIVESPECIALOBJECT *fn);
void InitFn_GameAILoad(GAMEAILOAD *fn);
void InitFn_AIActionParseSpeed(AIACTIONPARSESPEED *fn);
void InitFn_AIRespawnOnPath(AIRESPAWNONPATH *fn);
void InitFn_GetViewRange(GETVIEWRANGEFN *fn);
void InitFn_GetHearDistance(GETHEARDISTANCEFN *fn);
void InitFn_GlobalGetMaxViewHeight(GETMAXVIEWHEIGHTFN *fn);
void InitFn_GlobalGetMinViewHeight(GETMINVIEWHEIGHTFN *fn);
int AIScriptSetInterrupt(AISCRIPTPROCESS *pProcessor, unsigned char uPriority, unsigned char uID, char *pcStateName, float fTime);
void AIScriptClearInterrupt(AISCRIPTPROCESS *pProcessor, char *pcStateName);
void *AISysBufferAlloc(VARIPTR *buff, VARIPTR *endbuff, int size);
int AISysSetLevelPath(AISYS *aisys, char *pathname);
AIGROUP *CreateAIGroup(AISYS *aisys, int nacross, float xspacing, float zspacing, float maxspeed);
void AddToAIGroup(AIGROUP *group, APIOBJECT *obj);
void DestroyAIGroup(AIGROUP *group);
void AISysProcess(AISYS *aisys, APIOBJECT *player, APIOBJECT *player2);
AIANTINODE *AIAntinodeCreateSingleFrame(NUVEC *p, float r);
void AIAntinodeCullSingleFrame(void);
void LEGO_AISysCreatureInteraction2D(AISYS *aisys, int nobjs, APIOBJECT **apiobjs, int *dontpush, float _FRAMETIME);
void AISysCreatureAntinodeInteraction(AISYS *aisys, int nobjs, APIOBJECT **apiobjs, int *dontpush);
void AISysCharacterSetPath(AIPACKET *ai, AIPATH *path);
float AIPathNodeDistanceToPathNode(AIPATH *path, int fromix, int toix, int sroute_ix, int forbidden_mask);
AILOCATOR *AIPathFindLocator(AISYS *aisys, char *name);
AIAREA *AISysFindArea(AISYS *aisys, char *name);
AIPATH *AISysFindPath(AISYS *aisys, char *name);
AIPATHNODE *AIPathFindNode(AISYS *aisys, AIPATH *path, char *name);
AIPATHCNX *AIPAthFindPathCnx(AISYS *aisys, AIPATH *path, char *from, char *to, int *dir);
void AIPathNodeUpdatePos(AISYS *aisys, AIPATH *path, AIPATHNODE *node1);
void AISysCharacterSetPathCnx(AIPACKET *ai, NUVEC *pos, AIPATHCNX *cnx, int dir);
void AIMoveToDestination(AISYS *aisys, AIPACKET *ai, APIOBJECT *apiobj, int ground);
void AIMoveToDestinationAvoidingCamera(AISYS *sys, AIPACKET *ai, APIOBJECT *apiobj, int ground);
void AICircle(AISYS *aisys, AIPACKET *ai, APIOBJECT *apiobj, int ground);
void AIWander(AISYS *aisys, AIPACKET *ai, APIOBJECT *apiobj, int ground);
void AIMoveDirectlyToDestination(AISYS *aisys, AIPACKET *ai, APIOBJECT *apiobj, int ground);
void AISysGetCharacterPathPos(AISYS *aisys, APIOBJECT *apiobj, AIPACKET *ai, int numchecks, int ground);
void AIMoveInstruction(AIPACKET *ai, NUVEC *p, float r, AIPATHINFO *pathinfo, int mode, float goalrange);
void AIFormationFollow(AIPACKET *ai);
void AIRetreatFromDestination2(AISYS *aisys, AIPACKET *ai, APIOBJECT *apiobj, int ground);
void AIRetreatFromDestination(AISYS *aisys, AIPACKET *ai, APIOBJECT *apiobj, int ground);
void AISysProcessCharacter(AISYS *aisys, APIOBJECT *apiobj, AIPACKET *ai, int ground, float _FRAMETIME, int move_3d, int full_process);
void AISysCharacterMovement(AISYS *aisys, AIPACKET *ai, APIOBJECT *apiobj, int ground);
AIMESSAGESYS *CreateAIMessageSys(VARIPTR *buff, VARIPTR *endbuff, int nmessages);
AIMESSAGE *SetAIMessage(AIMESSAGESYS *sys, char *name, float val, AIMESSAGE *message);
float GetAIMessage(AIMESSAGESYS *sys, char *name, AIMESSAGE *message);
void ResetAIMessageSys(AIMESSAGESYS *sys);
void ClearAIMessageSys(AIMESSAGESYS *sys);
AIMESSAGE *CheckAIMessage(AIMESSAGESYS *sys, char *name, AIMESSAGE *message);
AIMESSAGE *QueryAIMessage(AIMESSAGESYS *sys, AIMESSAGE *message);
void InitFn_PreparingForSpecialMove(PREPARINGFORSPECIALMOVE *fn);
void InitFn_MidSpecialMove(MIDSPECIALMOVE *fn);
void InitFn_GetNamedAPIObject(GETNAMEDAPIOBJECT *fn);

float SlowButSafeDiv(float Numerator, float Denominator);

AISYS *AISysLoadPakFile(void *pakfile, VARIPTR *buff, VARIPTR *endbuff, int buffsize, NUGSCN *scene, char *levpath, char *levname,
                        char *foldername);
AISYS *AISysLoad(VARIPTR *buff, VARIPTR *endbuff, int buffsize, NUGSCN *scene, char *levpath, char *levname, char *foldername);

/* aiscript.c */
enum {
    AIMOVE_NONE = 0,
    AIMOVE_TOWARDS = 1,
    AIMOVE_RETREAT = 2,
    AIMOVE_CIRCLE = 3,
    AIMOVE_WANDER = 4,
    AIMOVE_FORMATION = 5,
    AIMOVE_TOWARDS_AVOIDCAMERA = 6,
    AIMOVE_DIRECTLYTOWARDS = 7
};

typedef float AICONDITIONFN(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
typedef void *AICONDITIONINITFN(AISYS *aisys, char *arg);
typedef int AIACTIONFN(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);

struct AISCRIPTCONDITIONDEF_s {
    char *name;
    AICONDITIONFN *fn;
    AICONDITIONINITFN *init;
};

struct AISCRIPTACTIONDEF_s {
    char *name;
    AIACTIONFN *fn;
};

extern NULISTHDR global_aiscripts;
extern GAMEPARAMTOFLOAT *GameParamToFloatFn;
extern AIBIGJUMPTODESTINATION *AIBigJumpToDestinationFn;
extern SCRIPTPROCESSFIRSTTIMEACTION *ScriptProcessFirstTimeActionFn;
extern AIACTIONPARSESPEED *AIActionParseSpeedFn;
extern GETNAMEDAPIOBJECT *GetNamedAPIObjectFn;
extern float ai_moveradius;
extern int ai_usepackfile;
extern GETVIEWRANGEFN *GetViewRangeFn;
extern GETHEARDISTANCEFN *GetHearDistanceFn;
extern GETMAXVIEWHEIGHTFN *GetMaxViewHeightFn;
extern GETMINVIEWHEIGHTFN *GetMinViewHeightFn;
void SetScriptErrorLevel(int level);
void RegisterAIScriptActions(AIACTIONDEF *def);
void RegisterAIScriptConditions(AICONDITIONDEF *def);
void *Condition_TriggerAreaInit(AISYS *aisys, char *arg); /* also the game's NumInArea initializer */
AISCRIPT *AIScriptFind(AISYS *aisys, char *name, int can_use_default, int look_on_level_list, int look_on_global_list);
void AIScriptInitConditions(AISYS *aisys);
void AIScriptProcessorInit(AISYS *aisys, AIPACKET *ai, AISCRIPTPROCESS *processor, AICREATURE *aicreat, char *scriptname,
                           char *startstatename, int can_use_default_script, AISCRIPT *aiscript, AISTATE *startstate);
void AIScriptLoadAll(char *path, VARIPTR *endbuff, VARIPTR *buff, AISYS *aisys);
int AIScriptSetBaseScriptStateByName(AISCRIPTPROCESS *processor, char *name);
float AIParamToFloat(AISCRIPTPROCESS *processor, char *param);
float AIParamToFloatEx(AIPACKET *ai, AISCRIPTPROCESS *processor, char *param);
void FollowAPIObject(APIOBJECT *apiobj, APIOBJECT *tgtobj, unsigned char flags, float goalrange);
AISTATE *AIStateFind(char *name, AISCRIPT *aiscript);
void AIScriptLoadAllPakFile(void *pakfile, char *path, VARIPTR *buff, VARIPTR *endbuff, AISYS *aisys);
int AIScriptSetStateByName(AISCRIPTPROCESS *processor, char *name);
void AIScriptSetState(AISCRIPTPROCESS *processor, AISTATE *aistate);
void AIScriptProcess(AISYS *aisys, APIOBJECT *apiobj, AIPACKET *ai, AISCRIPTPROCESS *processor, float dt);

extern float antinode_time;
extern float default_path_heighttol;
extern unsigned char default_activate_difficulty;
extern char default_min_n_respawns;
extern char default_max_n_respawns;
extern float default_min_t_respawn;
extern float default_max_t_respawn;

void AISysFindRoute(AIPACKET *ai);
#endif
