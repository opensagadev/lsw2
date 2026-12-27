#ifndef NUMTL_H
#define NUMTL_H

#include "common.h"
#include "nu2api/nu3d/nugscn.h"

typedef struct rndrstream_s RNDRSTREAM;

typedef struct numtlattrib_s {
    unsigned int alpha : 4;
    unsigned int filter : 2;
    unsigned int fx : 2;
    unsigned int utc : 2;
    unsigned int vtc : 2;
    unsigned int cull : 2;
    unsigned int zmode : 2;
    unsigned int lighting : 2;
    unsigned int colour : 1;
    unsigned int fill : 1;
    unsigned int atst : 3;
    unsigned int aref : 8;
    unsigned int afail : 2;
    unsigned int uvmode : 1;
    unsigned int ot : 1;
    unsigned int shade : 1;
    unsigned int date : 1;
    unsigned int datm : 1;
    unsigned int trackskin : 1;
    unsigned int only2d : 1;
    unsigned int fastblend : 1;
    unsigned int sortpri : 1;
    unsigned int stencil_shadows : 2;
    unsigned int sticky : 1;
    unsigned int mtl_layers : 8;
    unsigned int pad : 10;
} NUMTLATTRIB;

typedef struct numtlgeomref_s {
    struct numtlgeomref_s *next;
    int unknown_04[7];
    void *geom;
} NUMTLGEOMREF;

typedef struct nurndritemmtlref_s {
    int unknown_00;
    struct numtl_s *mtl;
} NURNDRITEMMTLREF;

/* A colour with 1.0 after it, as the shader takes them. */
typedef struct nurndritemcol_s {
    NUCOLOUR3 col;
    float one;
} NURNDRITEMCOL;

typedef struct nurndritemgeom_s {
    NUMTX view;                 /* 0x000 */
    NUMTX projection;           /* 0x040 */
    NUMTX viewproj;             /* 0x080 */
    NUMTX world;                /* 0x0c0 (the item's matrix, copied in by its draw handler) */
    float alpha;                /* 0x100 */
    NUVEC light_dir[3];         /* 0x104 the directional lights as the shader takes them */
    NURNDRITEMCOL light_col[3]; /* 0x128 their colours */
    NURNDRITEMCOL ambient;      /* 0x158 */
    NUMTX specular;             /* 0x168 */
    int unknown_1a8;            /* NuRndIsReflectionGobj at queue time */
    struct numtl_s *mtl;        /* the material it's drawn with, if not its own */
} NURNDRITEMGEOM;

typedef struct nurndritem_s {
    struct nurndritem_s *next;
    int type;
    int flags;
    int unknown_0c;
    int unknown_10;
    i16 unknown_14; /* 1 */
    i16 unknown_16;
    i16 unknown_18; /* set from the material's bytes at 0x24 and 0x25 */
    i16 unknown_1a;
    void *unknown_1c;             /* the matrix, or the array of them */
    NUGEOM *unknown_20;           /* the geometry (its mtl is the item's unless unknown_24 says otherwise) */
    NURNDRITEMMTLREF *unknown_24; /* the material, when unknown_20 is NULL */
    void *unknown_28;
    int effect;     /* the PCEFFECT slot to draw with (0: none) */
    i16 unknown_30; /* the number of matrices of an item of type 9 */
    i16 unknown_32;
    NURNDRITEMGEOM *unknown_34;
} NURNDRITEM;

struct numtl_s {
    i16 used : 1;
    i16 fromblock : 1;
    i16 intalloc : 1;
    i16 zupd : 1;
    i16 renderplane : 8;
    i16 pad : 4;
    i16 unknown_02;
    NURNDRITEM *rs;
    NUMTLGEOMREF *unknown_08;
    NUMTLGEOMREF *unknown_0c;
    NUMTLGEOMREF *unknown_10; /* a list of them */
    int unknown_14[(0x24 - 0x14) / 4];
    unsigned char unknown_24; /* copied to render items (NuMtlAddRndrItemEx) */
    unsigned char unknown_25;
    i16 unknown_26;
    struct numtl_s *snext;
    struct numtl_s *slast;
    struct numtl_s *next; /* the next pass of a multi-pass material */
    int unknown_34[2];
    NUDISPLAYLIST *dlist_mtl; /* the material's list in a dynamic scene */
    NUMTLATTRIB attrib;
    unsigned char unknown_48[0x54 - 0x48];
    NUCOLOUR3 diffuse;
    float power;
    int unknown_64;
    float unknown_68; /* scaled for "misc/things.nup" (NuGScnLoadFix) */
    float unknown_6c;
    void **anim_textures;
    float alpha;
    i16 tid;
    i16 sort_pri;
    i16 K;
    unsigned char L;
    unsigned char uanmmode;
    unsigned char vanmmode;
    unsigned char unknown_81[3];
    float du;
    float dv;
    float su;
    float sv;
    int unknown_94[(0x9c - 0x94) / 4];
    char context;
    unsigned char fxid;       /* the shader effect: 0x81 and 0x85 are specular */
    unsigned char special_id; /* index into nurndr_forced_mtl_table */
    unsigned char unknown_9f;
    unsigned int fb_mask;
    int unknown_a4[(0xac - 0xa4) / 4];
    float uoffset;
    float voffset;
    int unknown_b4; /* set when the material has a shader description */
    /* 0xb8: the material's NUSHADERMTLDESC, kept as ints here because the struct's double
     * would pad NUMTL past its 0x214 bytes */
    int desc[(0x1b8 - 0xb8) / 4];
    unsigned int shader_flags; /* the description's unknown_100; a forced material stands
                                * in directly only if these agree */
    int shader;                /* the description's unknown_104: the shader built from it (a PCSHADEROBJECT) */
    int desc_1c0[(0x210 - 0x1c0) / 4];
    void *unknown_210; /* looked up from shader_flags (0x214 bytes in all: NuQFntCreate
                        * copies whole ones) */
};

typedef struct nushaderlayeranim_s {
    unsigned char uanmmode;
    unsigned char vanmmode;
    i16 pad;
    float du;
    float dv;
    float su;
    float sv;
} NUSHADERLAYERANIM;

typedef struct NUSHADERDESCFLAGS {
    unsigned int blend : 1;
    unsigned int b1 : 1;
    unsigned int b2 : 1;
    unsigned int b3 : 1;
    unsigned int b4 : 1;
    unsigned int b5 : 1;
    unsigned int layer1 : 1;
    unsigned int layer2 : 1;
    unsigned int layer3 : 1;
    unsigned int b9 : 1;
    unsigned int b10 : 1;
    unsigned int b11 : 1;
    unsigned int b12 : 1;
    unsigned int b13 : 1;
    unsigned int b14 : 1;
    unsigned int no_layer0 : 1;
    unsigned int b16 : 1;
    unsigned int b17 : 1;
    unsigned int b18 : 1;
    unsigned int extra_pass : 1;
    unsigned int f20 : 12;
} NUSHADERDESCFLAGS;

typedef struct NUSHADERDESCBITS {
    unsigned int f0 : 2;
    unsigned int group_a : 2;
    unsigned int f4 : 2;
    unsigned int flag6 : 1; /* the two tested together are `flag6 || flag7` in the original */
    unsigned int flag7 : 1;
    unsigned int f8 : 1;
    unsigned int uvsets : 2;
    unsigned int f11 : 5;
    unsigned int skin0 : 1;
    unsigned int skin1 : 1;
    unsigned int plain : 1;
    unsigned int f19 : 1;
    unsigned int f20 : 2;
    unsigned int skin_alt : 1;
    unsigned int f23 : 1;
    unsigned int f24 : 1;
    unsigned int f25 : 7;
} NUSHADERDESCBITS;

typedef struct nushadermtldesc_s {
    union {
        unsigned int flags;
        NUSHADERDESCFLAGS fb;
    };

    int unknown_004;
    int unknown_008[3];
    unsigned int unknown_014;
    int unknown_018[3];
    float unknown_024;
    int unknown_028[3];
    float unknown_034;
    int unknown_038[(0xa8 - 0x38) / 4]; /* not chars: /GS would guard the frame */
    unsigned char unknown_0a8;
    unsigned char unknown_0a9;
    i16 unknown_0aa;
    int unknown_0ac[(0xd0 - 0xac) / 4];
    int layer_tid[4];
    float layer_uv[4][2]; /* each layer's UV offset, animated by NuMtlAnimate */

    union {
        unsigned int unknown_100; /* bits */
        NUSHADERDESCBITS bits;
    };

    int unknown_104;

    union {
        NUSHADERLAYERANIM layer[4];
        double align; /* something 8-byte aligned: users align their frames */
    } anim;
} NUSHADERMTLDESC;

extern int numtl_renderplane;
extern NUMTL *numtl_defaultmtl3d;
extern NUMTL *numtl_defaultmtl2d;
extern NUMTL *numtl_defaultmtl2dblend;

void NuMtlInit(void);
void NuMtlRelease(void);
NUMTL *NuMtlCreateBuff(int cnt, VARIPTR *buff, VARIPTR buffend);
void NuMtlCreateDefault(void);
void NuMtlInsert(NUMTL *sm, int renderplane);
void NuMtlRemove(NUMTL *mtl);
void NuMtlCountRelease(void);
void NuMtlAdd(NUMTL *mtl);
void NuMtlAnimate(float timestep);
void NuMtlAnimateSetMask(int mask);
void NuMtlAnimateSetSpeedScale(float scale);
void NuMtlDetachMtl(NUMTL *host);
int NuMtlSetCurrentRenderPlane(int renderplane);
void NuMtlSetAlphaTest(NUMTL *mtl);
void NuMtlSetAlphaFail(NUMTL *mtl);
NUMTL *NuMtlCreateEx(int cnt, int renderplane);
NUMTL *NuMtlCreate(int cnt);
void NuMtlSetShaderDescPS(NUMTL *mtl, NUSHADERMTLDESC *desc);
void NuMtlUpdate(NUMTL *mtl);
void NuMtlAddEx(NUMTL *mtl, int renderplane);
void NuMtlDestroy(NUMTL *mtl);

void NuMtlAddFxItem(NUMTL *mtl, NURNDRITEM *item);
void NuMtlAddRndrItem(NUMTL *mtl, NURNDRITEM *item);
void NuMtlAddRndrItemEx(NUMTL *mtl, NURNDRITEM *item);
void NuMtlSetCullOption(int enable);
void NuMtlRenderSorted(int first, int last);
void NuMtlRenderItems(int renderplane);
void NuMtlRender(void);
extern int numtl_rndr_once_hi;
extern int numtl_rndr_once_lo;

void NuMtlSetRenderStates(NUMTL *mtl);

void NuRndrFogBlack(void);
void NuRndrFogRestore(void);
int NuRndrFxItemsDisabled(void);
float NuRndrItemDistance(NURNDRITEM *item);

void NuMtlVariantsInit(int count, VARIPTR *buff, VARIPTR *buffend);
NUMTL *NuMtlFindVariant(NUMTL *forced, unsigned int shader);
void NuMtlCreateVariants(NUMTL *forced, unsigned int *shaders, int n, ...);
NUMTL *NuMtlGetForcedVariant(NUMTL *mtl, NUMTL *forced);
NUMTL *NuMtlGetVariant(NUMTL *forced, unsigned int shader);

void NuMtlShaderDescInit(NUMTL *mtl, int flags);
void NuMtlShaderUpdate(NUMTL *mtl);

void NuShaderMtlDescInit(NUSHADERMTLDESC *desc);
void NuPCShaderRelease(int shader);
int NuPCShaderCreate(NUSHADERMTLDESC *desc, NUMTL *mtl);
void NuTexSetMtl(NUMTL *mtl);
void NuPCGeomRelease(void *geom);
void *NuPCShaderLookup(unsigned int flags);

#endif
