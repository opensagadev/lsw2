#ifndef NUGSCN_H
#define NUGSCN_H

#include "nu2api/numath/numath.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nutypes.h"

typedef struct numtl_s NUMTL;
typedef struct nugscn_s NUGSCN;
typedef struct nudisplayscene_s NUDISPLAYSCENE;
typedef struct nuglobalrndrstate_s NUGLOBALRNDRSTATE;
typedef struct deformerweightsarray_s DEFORMERWEIGHTSARRAY;

typedef struct nucolour3_s {
    float r;
    float g;
    float b;
} NUCOLOUR3;

typedef struct nurndrstate_s {
    int gs_bot;
    int gs_top;
    NUMTL *mtl;
    u16 unused;
    unsigned char *mpg;
    int tid;
    int gs_ptr;
    u16 texture_slots;
    i16 konst_id;
    int global_id;
    i16 lights_id;
    i16 lights_type;
    i16 lights_specular_id;
    i16 lights_fx_id;
    i16 camera_id;
    i16 fog_id;
    i16 vertexgroups_id;
    i16 reflection_id;
} NURNDRSTATE;

struct nuglobalrndrstate_s {
    NURNDRSTATE state;
    void *light_state;
    NUCOLOUR3 ambient_intensity;
    NUVEC light_direction[3];
    NUCOLOUR3 light_intensity[3];
    float global_specular;
    NUMTX specular_mtx;
    NUVEC specular_intensity;
    void *lights_state_diffuse;
    void *lights_state_specular;
    void *lights_state_fx;
    unsigned int const_alpha_enabled;
    float const_alpha;
    NUMTL *const_alpha_mtl;
    unsigned int const_tint_enabled;
    NUCOLOUR3 const_tint;
    void *camera_state;
    NUMTX view;
    float proj_00;
    float proj_11;
    float proj_22;
    float proj_23;
    float proj_32;
    void *fog_state;
    int fog_enabled;
    float fog_near;
    float fog_far;
    unsigned int fog_rgba;
    float fog_density;
    void *konst_state;
    float vpx;
    float vpy;
    float vpw;
    float vph;
    int reflection;
    void *reflection_state;
    int pad[2];
};

typedef struct nudisplaylistitem_s {
    unsigned char type;
    unsigned char id;
    u16 size;
    void *next;
    unsigned int p[2];
} NUDISPLAYLISTITEM;

typedef void (*NUDISPLAYLISTITEMFN)(void *data);

typedef struct nudisplaylist_s {
    NUDISPLAYSCENE *dlist;
    int mtl_id;
    NURNDRSTATE *state;
    NUDISPLAYLISTITEM *mtl_item;
    NUDISPLAYLISTITEM *first;
    NUDISPLAYLISTITEM *mtl_last;
    NUDISPLAYLISTITEM *dyn_geom;
    unsigned int texture_slots;
    int can_be_updated : 1;
    int pad : 31;
    NUDISPLAYLISTITEM *add_item;
    NUDISPLAYLISTITEM *scene_first[2];
    NUDISPLAYLISTITEM *scene_next;
    int scene_buffer;
    int nscene_items;
    int expansion_5;
    int expansion_6;
} NUDISPLAYLIST;

/* A sort priority's run of materials; the global list is ordered by sort_pri. */
typedef struct nusortpri_s {
    int sort_pri;
    NUDISPLAYLISTITEM *items;
    struct nusortpri_s *sys_next;
    struct nusortpri_s *sys_last;
    struct nusortpri_s *dlist_next;
    int used : 1;
    int rendered_this_frame : 1;
    int pad : 30;
    NUMTL *mtl;
    NUDISPLAYSCENE *display_scene;
    u16 nmtls;
    u16 mtl_first;
} NUSORTPRI;

/* Clip object of a display list special: materials and items it covers. */
typedef struct nuclipobject_s {
    unsigned int nclip_items;
    unsigned int *mtls;
    int *items;
} NUCLIPOBJECT;

typedef struct nugeomvbset_s {
    int n;
    unsigned int vb[8];
    unsigned int vb_24;
    unsigned int vb_28;
} NUGEOMVBSET;

/* The int the morph's draw reads past the set (cl: at 0x2c + 4n, as the original reads it). */
#define NUGEOMVBSET_COUNT(vbset, n) (*(int *)((char *)(vbset) + 0x2c + (n) * 4))

#define NUGEOM_VB_MAX 8

typedef struct nugeom_s {
    struct nugeom_s *next;
    NUMTL *mtl;
    int mtl_id;
    int unknown_0c;
    int nverts; /* of the vertex buffer (the count of a draw without an index buffer) */
    int unknown_14[3];
    int unknown_20; /* an allocation NuPCGeomRelease frees */
    int unknown_24[(0x2c - 0x24) / 4];
    struct nugeomprim_s *prim;
    int unknown_30[2];
    NUGEOMVBSET *vbset;   /* a display list's geometry holds a NUGEOMDLSET here */
    unsigned int ib;      /* the index buffer's id, then the buffer */
    unsigned int pcflags; /* bit 0: fixed up by FixDisplayGeomCall */
    unsigned int nvb;
    unsigned int vb[NUGEOM_VB_MAX]; /* nvb of them */
    int vtxtype;                    /* 0x68, a NUVT */
    int tangent_type;               /* 0x6c, what the second stream holds: 0x400, 0x480, 0xc00 or 0xc80 */
    int unknown_70[(0x98 - 0x70) / 4];
} NUGEOM;

/* The vertex types (names from the messages about those that have no effect). */
enum NUVT {
    NUVT_OFFSET = 0x01,
    NUVT_BLENDOFFSETS = 0x03,
    NUVT_PS = 0x11,
    NUVT_DEBRIS = 0x4b,
    NUVT_LC1 = 0x51,
    NUVT_TLTC1 = 0x53,
    NUVT_TC1 = 0x59,
    NUVT_SK3TC1 = 0x5d,
    NUVT_TC2 = 0xd9,
    NUVT_SK3TC2 = 0xdd,
};

typedef struct nugeomprim_s {
    struct nugeomprim_s *next;
    int type; /* 2: a list of triangles, 3: a strip (drawn without an index buffer if unknown_08 is 0) */
    i16 unknown_08;
    i16 unknown_0a;
    int unknown_0c; /* set to 1 by the loader */
    int unknown_10;
    signed char nbones; /* the matrices of a skinned geometry's part (type 9 items) */
    char unknown_15;
    i16 bones[17]; /* their indices in the item's array of matrices */
    int primtype;  /* the D3DPT: 4 or 5 */
    int vtxcount;  /* the vertex buffer's vertices used (the stream's size is this times the vertex size) */
    int minindex;  /* the draw call's arguments: */
    int numverts;
    int startindex;
    int primcount;
} NUGEOMPRIM;

typedef struct nugeomdlset_s {
    int n;
    void **items;
    void *unknown_08;
    void *unknown_0c;
} NUGEOMDLSET;

/* One face-on sprite (0x18 bytes): a position, the half sizes and the vertex colour. */
typedef struct nufaceon_s {
    NUVEC pos;
    float width;
    float height;
    unsigned int colour;
} NUFACEON;

typedef struct nufaceongeom_s {
    struct nufaceongeom_s *next;
    NUMTL *mtl;
    int mtl_id;
    int faceon_type;
    NUFACEON *faceons;
    int nfaceons;
    float faceon_radius;
} NUFACEONGEOM;

/* A graphics object; next_gobj chains the levels of detail. */
typedef struct nugobj_s {
    struct nugobj_s *sysnext;
    struct nugobj_s *syslast;
    int type;
    NUGEOM *geom;
    void *faceon_geom;
    float r;
    float r2;
    NUVEC min;
    NUVEC max;
    NUVEC cntr;
    float cntr_r;
    float cntr_r2;
    unsigned int flags;
    struct nugobj_s *next_gobj;

    union {
        NUVEC origin;

        struct {
            float dist;
            float dist2;
            u16 centre_at_origin : 1;
            u16 pad : 15;
        } lod;
    } exdata;
    struct nucolourref_s *colourref;
    int colourref_size;
    struct nucolourref_s *focolourref;
    int focolourref_size;
    int unknown_6c;
} NUGOBJ;

typedef struct nuinstanim_s {
    NUMTX mtx;
    float tfactor;
    float tfirst;
    float tinterval;
    float ltime;
    unsigned int playing : 1;
    unsigned int backwards : 1;
    unsigned int waiting : 1;
    unsigned int repeating : 1;
    unsigned int oscillate : 1;
    unsigned int unused : 27;
    float fparam1;
    float prev_eval_time;
    u16 anim_ix;
    u16 instance_ix;
} NUINSTANIM;

typedef struct nuinstflags_s {
    unsigned int visible : 1;
    unsigned int onscreen : 1;
    unsigned int visitest : 1;
    unsigned int novisitest : 1;
    unsigned int nolospan : 1;
    unsigned int isspecial : 1;
    unsigned int polycliptest : 1;
    unsigned int occlusion : 3;
    unsigned int receives_shadows : 1;
    unsigned int floor_object : 1;
    unsigned int does_not_move : 1;
    unsigned int pad : 19;
} NUINSTFLAGS;

typedef struct nuinstance_s {
    NUMTX mtx;
    i16 objid;
    i16 drawdist;
    NUINSTFLAGS flags;
    NUINSTANIM *anim;
    i16 windscale;
    i16 windspeed;
} NUINSTANCE;

typedef struct nuspecial_s {
    NUMTX mtx;
    NUINSTANCE *instance;
    char *name;
    unsigned int flags;
} NUSPECIAL;

/* Specials outside the instance list (anim is (NUINSTANIM *)-1 when unset). */
typedef struct nuspecialobject_s {
    NUMTX mtx;
    NUMTX draw_mtx;
    NUVEC4 min;
    NUVEC4 max;
    NUVEC4 sphere;
    NUCLIPOBJECT *clip_objects;
    char *name;
    unsigned int flags;
    float *clip_range;
    int instance_ix;
    NUINSTANIM *anim;
    i16 wind_speed;
    i16 wind_scale;
    void *RigidBody;
} NUSPECIALOBJECT;

typedef struct nubounds_s {
    int nspheres;
    int nbounds;
    NUVEC4 *spheres;
    NUVEC4 *boxes;
} NUBOUNDS;

struct nudisplayscene_s {
    char *name;
    int nitems;
    NUDISPLAYLISTITEM *items;
    int CRC;
    int nclip_objects;
    NUCLIPOBJECT *clip_objects;
    u16 *nclip_items;
    u16 *cliptags;
    int *tagoffset;
    unsigned int *mtl_clip;
    float *clip_range;
    float *farclip;
    unsigned char *clip_used[2];
    NUBOUNDS bounds; /* boxes: a min/max (or centre/extents) pair per special */
    char *visibility_flags;
    unsigned int nmtls;
    NUMTL **mtls;
    NUDISPLAYLIST **dlist_mtls;
    unsigned char *mtl_used[2];
    int nsort_pris;
    NUSORTPRI *sort_pris;
    unsigned int nstaticinstances;
    int nspecials;
    NUSPECIALOBJECT *specials;
    unsigned int used_this_frame : 1;
    unsigned int dynamic_used_this_frame : 1;
    unsigned int scene_used_this_frame : 1;
    unsigned int sorted_this_frame : 1;
    unsigned int scene_supports_instancing : 1;
    unsigned int mtl_layer_mask : 8;
    unsigned int is_a_clone : 1;
    unsigned int bounds_version : 1;
    unsigned int buffer : 1;
    unsigned int scene_specials : 1;
    unsigned int pad : 15;
    NUGSCN *gscene;
    void *ps;
    NUGLOBALRNDRSTATE *local_state;
    unsigned int NumInstances;
    unsigned char *SpecialFlags;
    struct numtlanimset_s *mtl_anims;
};

typedef struct nuroom_s {
    i16 *instances;
    NUVEC4 *plane_eqns;
    i16 *portals;
    i16 ninstances;
    unsigned char nplanes;
    unsigned char nportals;
    unsigned int contains_room : 1;
    unsigned int is_nested : 1;
    unsigned int is_visible : 1;
    unsigned int padbits : 29;
    unsigned char depth;
    unsigned char pad[3];
} NUROOM;

typedef struct nuportal_s {
    NUVEC4 plane_eqn;
    NUVEC *points;
    i16 npoints;
    i16 left_room;
    i16 right_room;
    char id;
    char pad;
    unsigned int flags;
} NUPORTAL;

typedef struct nufrustrum_s {
    NUMTX clip_planes[2]; /* the planes transposed, four per matrix */
    NUVEC4 *planes;
    NUVEC min;
    NUVEC max;
    i16 nplanes;
    i16 roomid;
} NUFRUSTRUM;

typedef struct nuportalinfo_s {
    int nportals;
    NUPORTAL *portals;
    int nrooms;
    NUROOM *rooms;
    int ninstances;
    i16 *instances;
    int nplanes;
    NUVEC4 *planes;
    int npoints;
    NUVEC *points;
    int nportal_index;
    i16 *portal_index;
    NUFRUSTRUM *frustra[16];
    int nfrustra;
    int camera_roomid;
    int max_depth;
    int version;
} NUPORTALINFO;

typedef struct nuprelight_s {
    NUVEC direction;
    float intensity;
    NUVEC pos;
    int type;
    NUCOLOUR3 colour;
    unsigned char decay_rate;
    unsigned char pad[3];
} NUPRELIGHT;

typedef struct nuprelightinfo_s {
    int ngobjs;
    int nfgeoms;
    int ngeoms;
    int nvtx;
    i16 *geommtl;
    i16 *gobjgeom;
    i16 *fgeommtl;
    i16 *fgobjgeom;
    unsigned int *gobjvtxindex;
    void *vtx; /* NUVTX_PRELIGHT, 0x20 bytes each */
    int nface;
    i16 *findex;
    void *face;
    struct nucolourref_s *indices;
    int nlights[4];
    NUPRELIGHT *lights[4];
    int nmtls;
    void *mtls; /* NUPRELIGHTMTL, 0x70 bytes each */
    unsigned int nlight_sets;
    float gamma;
    float brightness;
    float ambient;
    int pad;
} NUPRELIGHTINFO;

typedef struct nuvisibility_s {
    int nobjects;
    void *octree;
    void *boxtree;
    void *occlusion;
    void *shadows;
    void *InstTree;
    NUPORTALINFO *portalsys;
    unsigned char *PortalVisiFlags; /* one bit per instance */
    unsigned char *visibuff;
    unsigned char *visiflags;
    unsigned int clipping_done : 1;
    unsigned int shadows_done : 1;
    unsigned int octree_done : 1;
    unsigned int boxtree_done : 1;
    unsigned int InstTree_done : 1;
    unsigned int portals_done : 1;
    unsigned int pad : 26;
} NUVISIBILITY;

typedef struct nucolourref_s {
    unsigned int *addr;
    int count;
    unsigned int cols;
} NUCOLOURREF;

/* A named path of points. */
typedef struct nugspline_s {
    i16 len;
    i16 ptsize;
    char *name;
    char *pts;
} NUGSPLINE;

struct nugscn_s {
    int *tids;
    int numtid;
    NUMTL **mtls;
    int nummtl;
    int numgobj;
    NUGOBJ **gobjs;
    int numinstance;
    NUINSTANCE *instances;
    int numspecial;
    NUSPECIAL *specials;
    int numsplines;
    NUGSPLINE *splines;
    char *nametable;
    char unknown_034[0x40 - 0x34];
    int multirender_current; /* cleared each frame */
    NUINSTANIM *instanimblock;
    NUMTX *prev_eval_mtx; /* one per instance animation */
    struct nuanimdata_s **instanimdata;
    i16 ninstanims;
    i16 ninstanimdata;
    int numinstanceixs;
    i16 *instanceixs;
    int unknown_5c;
    void **unknown_60;
    int unknown_64;
    void **unknown_68;
    i16 crossfade;
    i16 crossfaderate;
    int crossfadegobj;
    int crossfadefirst;
    NUCOLOURREF *crossfadecref;
    int do_crossfade;
    int use_crossfade_alpha;
    int crossfade_alpha;
    int crossfade_darken;
    int numtexanims;
    struct nutexanim_s *texanims;
    i16 *texanim_tids;
    int unknown_98;
    NUPORTALINFO portalinfo;
    NUPRELIGHTINFO prelight_info;
    void *appvisi;
    NUBOUNDS bounds;
    char unknown_1a4[0x1b4 - 0x1a4];
    NUDISPLAYSCENE *display_list;
    int nbinary;
    char **binary_names;
    void **binary_blocks;

    int ntextures;
    void **textures; /* Direct3D textures, laid over the file's texture descriptions */
    int nvbs;
    void **vbs; /* vertex buffers, by the id in a NUGEOM */
    int nibs;
    void **ibs; /* index buffers */
    int owns_gobjs;
    NUVISIBILITY visibility; /* placed by PortalVisiFlags at 0x1fc */
    void *KdTerrainBlock;
    void *TerrainKd;
    void *DynoBlock;
    struct DynoSetData *DynoBlock2; /* gameapi/DynoSDK/Engine/DynoSetData.h */
};

/* Handle to a special: one of special/special_obj is set. */
typedef struct nuhspecial_s {
    NUGSCN *scene;
    NUSPECIAL *special;
    NUSPECIALOBJECT *special_obj;
} NUHSPECIAL;

/* nugscn_gen.c */
void ReadInstAnimBlockDlist(NUFILE fh, NUGSCN *gscene);
void ReadInstanceIDs(NUFILE fh, NUGSCN *gscene);
void ReadInstAnimBlock(NUFILE fh, NUGSCN *gscene);
int NuGScnNumSpecials(NUGSCN *gsc);
void NuGScnGetSpecial(NUHSPECIAL *spec, NUGSCN *gsc, int i);

void GammaCorrect(unsigned char *col);
void NuGSceneProcessCrossFade(NUGSCN *sc);
void NuGScnSetPCParams(float a, float b, int c);
void NuGScnReleasePC(NUGSCN *scn);
void NuGScnRndr3(NUGSCN *scn);
void NuGScnRemove(NUGSCN *scn);
void *NuGScnBufferAllocAligned(int size, int alignment);
int NuGScnLoad(VARIPTR *buffer, VARIPTR buffend, char *gscfile);
NUGSCN *NuGScnRead(VARIPTR *buffer, VARIPTR buffend, char *gscfile);
NUGSCN *NuGScnLoadFix(void);
void FixDisplayScene(NUDISPLAYSCENE *ds, NUMTL **mtls, NUBOUNDS *bounds, NUGSCN *gscene);

#endif
