#ifndef RTL_H
#define RTL_H

#include "nu2api/numath/numath.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/gamelib/listman.h"
#include "nu2api/nucore/nupad.h"

enum {
    RTL_INVALID = 0,
    RTL_AMBIENT = 1,
    RTL_POINT = 2,
    RTL_POINTFLICKER = 3,
    RTL_DIRECTIONAL = 4,
    RTL_CAMDIR = 5,
    RTL_POINTBLEND = 6,
    RTL_ANTILIGHT = 7,
    RTL_JONFLICKER = 8,
    RTL_CNT = 9
};

enum { RTLERR_NONE = 0, RTLERR_TOO_MANY_LIGHTS_IN_ONE_PLACE = 1, RTLERR_CNT = 2 };

typedef struct fogset_s {
    float start;
    float end;
    unsigned int colour;
    int blur;
    unsigned int haze;
    int type;
    unsigned char dof_fstop;
    char pad[3];
    float r;
    NUVEC pos;
    float fog_density;
    float psp_start;
    float psp_end;
    unsigned int rffe[5];
} FOGSET;

typedef struct burn_s {
    int active;
    NUVEC pos;
    float threshold;
    float intensity;
    float flare;
    float radius;
    float falloff;
} BURN;

typedef struct burnset_s {
    float DefaultThreshold;
    float DefaultIntensity;
    float DefaultFlare;
    float CurrentThreshold;
    float CurrentIntensity;
    float CurrentFlare;
    int Overbright;
    int Overdark;
    int Settling;
    int FirstFrame;
    float NormalRate;
    float OvershootRate;
    float OvershootCutin;
    float OvershootAmount;
    float OverbrightCap;
    float OverdarkCap;
    BURN burn[32];
    int burns_used;
    int nearest_burn;
    float burn_radius;
    float burn_falloff;
    int dataloaded;
} BURNSET;

typedef struct rtl_s {
    NUVEC pos;
    NUVEC dir;
    NUCOLOUR3 col;
    NUCOLOUR3 hicol;
    NUCOLOUR3 locol;
    float r;
    float fr;
    float t_hi;
    float rt_hi;
    float t_low;
    float rt_low;
    float timer;
    unsigned char type;
    unsigned char disable_flag : 1;
    unsigned char cast_shadow : 1;
    unsigned char has_specular : 1;
    i16 ax;
    i16 ay;
    u16 assoc_id;
    u16 exclude_id;
    float targtime;
    u16 user_id;
    u16 uid;
    float multiplier;
    float flicker_rate;
    float flicker_val;
    unsigned char group_id;
    char next_id;
    char prev_id;
    char modifier_id;
    struct rtl_s *owner_array;
    int rffe[3];
} RTL;

typedef struct rtlidata_s {
    RTL *lgt_ptr[3];
    float lgt_i[3];
    RTL *amb_lgt_ptr[3];
    float amb_lgt_i[3];
    RTL *algt_ptr[3];
    float algt_i[3];
    int antilight_cnt;
    RTL *shadow_rtl;
    NUVEC shadow_d;
    float shadow_i;
    NUVEC old_shadow_d;
    float old_shadow_i;
    float shadow_blend;
    u16 shadow_uid;
    u16 pad;
    NUCOLOUR3 cols[3];
    NUVEC dirs[3];
    NUCOLOUR3 amb;
    NUCOLOUR3 last_cols[3];
    NUVEC last_dirs[3];
    NUCOLOUR3 last_amb;
    float blend;
    NUVEC shadow_dir;
    float shadow_intensity;
    NUVEC specular_dir;
    float specular_intensity;
} RTLIDATA;

typedef struct rtldata_s {
    void *lgt_ptr[3];
    float lgt_i[3];
    void *amb_lgt_ptr[3];
    float amb_lgt_i[3];
    void *algt_ptr[3];
    float algt_i[3];
    int antilight_cnt;
    void *shadow_rtl;
    NUVEC shadow_d;
    float shadow_i;
    NUVEC old_shadow_d;
    float old_shadow_i;
    float shadow_blend;
    u16 shadow_uid;
    u16 pad;
    NUCOLOUR3 cols[3];
    NUVEC dirs[3];
    NUCOLOUR3 amb;
    NUCOLOUR3 last_cols[3];
    NUVEC last_dirs[3];
    NUCOLOUR3 last_amb;
    float blend;
    NUVEC shadow_dir;
    float shadow_intensity;
    NUVEC specular_dir;
    float specular_intensity;
} RTLDATA;

typedef struct rtlset {
    unsigned int version;
    RTL rtls[128];
    FOGSET fogs[32];
} RTLSET;

/* The layout of version 2 and 3 files (64 lights). */
typedef struct rtlset_2 {
    int version;
    RTL rtls[64];
    FOGSET fogs[32];
} RTLSET_3;

typedef struct rtlindex_s {
    int valid;
    float f_rng_x;
    float f_rng_z;
    int cnt_x;
    int cnt_z;
    float scale;
    float offset_x;
    float offset_z;
    unsigned char **buckets;
    RTLIDATA *bucket_lighting;
} RTLINDEX;

void rtlSetLights(RTLDATA *rd);
RTL *rtlAlloc(void);
void rtlFree(RTL *rtl);
FOGSET *fogAlloc(void);
void fogFree(FOGSET *fog);
void rtlProcessLights(void *set, float frametime);
void rtlApplySetScale(void *set, RTLDATA *rd, NUVEC *pos, NUMTX *rmtx, int identity, float scale);
void rtlResetEx(RTLDATA *rd, int all);
FOGSET *rtlGetFogSet(void *set, NUVEC *pos);
void edrtlSaveUndo(void);
void edrtlInit(void);
void edrtlEnter(void);
void edrtlLeave(void);
int edrtlProc(float frametime, NUPAD *ctlpad);
void edrtlRender(void);
FOGSET *edrtlGetFogSet(void);
extern int RTL_EditorActive; /* the editor is up (rtl.c) */
void edrtlInitBurnset(BURNSET *set);
void edrtlCalculateBurnout(BURNSET *set, float *threshold, float *intensity, float *flare, NUVEC *pos, float frametime);
BURNSET *edrtlBurnoutLoad(char *file, VARIPTR *ptr, VARIPTR end);
int edrtlBurnoutLoadSet(char *file, BURNSET *set);
int edrtlBurnoutSave(char *file, BURNSET *set);
int edrtlAddBurnout(NUVEC *pos);
void edrtlRemoveBurnout(int ix);
void edrtlPlaceBurnout(int ix, NUVEC *pos);
void edrtlDetermineNearestBurn(float ndist, BURNSET *set);
int rtlFindByUserId(void *set, int uid);
int rtlGetDirection(RTLSET *set, int index, NUVEC **out);
int rtlDynamicAlloc(void);
void rtlDynamicFree(int handle);
int rtlDynamicAllocTemplate(void *set, int uid);
int rtlDynamicSetType(int id, int type);
int rtlDynamicSetPos(int handle, NUVEC *pos);
int rtlDynamicSetRadii(int id, float inner, float outer);
int rtlDynamicSetColours(int id, NUCOLOUR3 *hicol, NUCOLOUR3 *locol);
int rtlDynamicEnable(int id, int enabled);
int rtlDynamicMasterEnable(int enabled);
void rtlSwapSetEndianess(RTLSET *set);
void rtlSetSpecularLight(RTLDATA *data);
float rtlSpecularValue(RTLIDATA *data);
void rtlSetSpecularValue(RTLDATA *data, float value);
void rtlFrameUpdate(float frametime);
int rtlResetDynamic(void);
void *rtlLoadSet(char *fname, VARIPTR *ptr, VARIPTR end);
int rtlInitDynamic(VARIPTR *ptr, VARIPTR end, int maxcnt);

#endif
