// from saga-pc src/legoapi/charconfig.cpp
#include "legoapi/areas.h"
#include "legoapi/bolts.h"
#include "legoapi/characters.h"
#include "legoapi/doors.h"
#include "legoapi/fx.h"
#include "legoapi/gizforce.h"
#include "legoapi/gizturret.h"
#include "legoapi/minikits.h"
#include "legoapi/obstacles.h"
#include "legoapi/ripples.h"
#include "legoapi/teleport.h"
#include "legoapi/tubes.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legoapi/zipups.h"
#include "legogame/game_deb.h"
#include "legogame/gizbombgen.h"
#include "legogame/levels.h"
#include "legogame/missions.h"
#include "legogame/movetables.h"

extern "C" {
#include "gameapi/ai/aisys/socksys.h"
#include "gameapi/gamelib/audio.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nufilepak.h"
#include "nu2api/nucore/nufpar.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvu0.h"
}

#include <stdio.h>
#include <string.h>

typedef void CONFIGFN(int value, float fvalue);

typedef struct configentry_s {
    char *name;
    CONFIGFN *func;
    int type;
} CONFIGENTRY;

/* CONFIGENTRY.type: what follows the name */
#define CONFIG_NONE 0
#define CONFIG_INT 1
#define CONFIG_FLOAT 2
#define CONFIG_TEXT 4

extern "C" {
    extern NUGSCN *vehicle_scene;
    extern NUGSCN *g_unk0066a3c4;
    extern int BlowUpMiniKitArea;
}

extern float g_unk0063c0a4;
extern float g_unk0063c0a8;
extern struct nusound_filename_info_s *g_unk03700444;

static char *g_unk00660d08;
static char *g_unk00660c7c;

static int g_unk00660c78;
static int g_unk00660c80;
static CHARACTERDATA *g_unk00660c84;
static int g_unk00660c88;
static int g_unk00660c8c;
static int g_unk00660c90;
static int g_unk00660c94;
static int g_unk00660c98;
static PLAYERCHARACTERCONFIG *g_unk00660c9c;
static CONFIGENTRY *g_unk00660ca0[26]; /* the first keyword of a character config with each letter */
static int g_unk00660d10;              /* set while the rest of a config file with a redirection is read */

WORLDINFO *g_unk03724400;
volatile LEVELDATA *levelconfig_ldata; // the original loads, changes and stores its flags in three steps, as only for volatile data
char g_unk03724420[0x11800];

/* Which levels are loaded together with a level. */
typedef struct LEVELSTREAMING {
    i16 level;
    i16 unknown_2;
    i16 unknown_4;
    i16 unknown_6;
} LEVELSTREAMING;

extern u16 g_unk0370fe44;

extern "C" {
    extern PLAYERCHARACTERCONFIG g_unk0063c9d0;
    extern VARIPTR g_unk0066a3dc;
    extern VARIPTR g_unk0066a3e0;
    extern VARIPTR g_unk0066a3fc;
    extern int g_unk03706580;
    extern int g_unk0370b050;
    extern int g_unk03707788;
    extern int g_unk03707998;
    extern int g_unk03707990;
    extern APICHARACTERMODELLIST g_unk03707960[]; /* the players, g_unk03706580 of them */
    extern APICHARACTERMODELLIST g_unk037065a0[]; /* g_unk0370b050 of them */
    extern APICHARACTERMODELLIST g_unk037075e0[]; /* the residents, g_unk03707788 of them */
    extern APICHARACTERMODELLIST g_unk0370dfa0[]; /* g_unk03707998 of them */
    extern LEVELSTREAMING g_unk03706520[];        /* g_unk03707990 of them */
    extern i16 g_unk03706680[];
    extern int g_unk03700448;

    void CheckOverflow(WORLDINFO *world);
    void AddLevelSfx(WORLDINFO *world, NUVEC *position, char *name, int sfx_id);
}

extern "C" int GetMusicIndex(char *name, struct nusound_filename_info_s *music, int count);

extern "C" int IntFromString(char *text, int *value) {
    char buffer[32];
    int i = 0;

    while ((text[i] >= '0' && text[i] <= '9') || (i == 0 && text[0] == '-')) {
        buffer[i] = text[i];
        i++;
    }
    if (i == 0) {
        return 0;
    }
    buffer[i] = '\0';
    *value = NuAToI(buffer);
    return i;
}

extern "C" int FloatFromString(char *text, float *value) {
    char buffer[32];
    int i = 0;
    int point = 0;

    while ((text[i] >= '0' && text[i] <= '9') || (text[i] == '.' && !point) || (i == 0 && text[0] == '-')) {
        if (text[i] == '.') {
            point = 1;
        }
        buffer[i] = text[i];
        i++;
    }
    if (i == 0) {
        return 0;
    }
    buffer[i] = '\0';
    *value = NuAToF(buffer);
    return i;
}

extern "C" int GetSettingI(char *text, char *name, int *value) {
    int setting;
    char *found;

    found = g_unk00660d08 = NuStrIStr(text, name);
    if (g_unk00660d08) {
        found += NuStrLen(name);
        if (IntFromString(found, &setting)) {
            *value = setting;
        }
        return 1;
    }
    return 0;
}

extern "C" int GetSettingF(char *text, char *name, float *value) {
    float setting;
    char *found;

    found = g_unk00660d08 = NuStrIStr(text, name);
    if (g_unk00660d08) {
        g_unk00660c7c = g_unk00660d08;
        found += NuStrLen(name);
        if (FloatFromString(found, &setting)) {
            *value = setting;
        }
        return 1;
    }
    g_unk00660c7c = NULL;
    return 0;
}

static char *FindPreviousString(char *pos, char *start, char *text) {
    int last;
    int i;

    last = NuStrLen(text);
    i = last - 1;
    while (i >= 0 && pos >= start) {
        if (*pos == text[i]) {
            i--;
        } else {
            i = last - 1;
        }
        pos--;
    }
    if (i < 0) {
        return pos + 1;
    }
    return NULL;
}

static int StringWithin(char *pos, char *text, char *start_name, char *end_name) {
    int prev_start;
    int prev_end;
    int next_start;
    int next_end;

    prev_start = (int)FindPreviousString(pos, text, start_name);
    prev_end = (int)FindPreviousString(pos, text, end_name);
    next_start = (int)NuStrIStr(pos, start_name);
    next_end = (int)NuStrIStr(pos, end_name);
    if (prev_start != 0 && (prev_end == 0 || prev_end <= prev_start) && next_end != 0 && (next_start == 0 || next_start >= next_end)) {
        return 1;
    }
    return 0;
}

extern "C" int ExtractConfigString(char *text, char *dest, int max, int spaces, int any, int slashes) {
    int i = 0;
    while (i < max) {
        if (text[i] == '"') {
            break;
        }
        if (!any && !(text[i] >= 'a' && text[i] <= 'z') && !(text[i] >= 'A' && text[i] <= 'Z') && !(text[i] >= '0' && text[i] <= '9') &&
            text[i] != '_' && !(spaces && text[i] == ' ') && !(slashes && text[i] == '\\')) {
            break;
        }
        dest[i] = text[i];
        i++;
    }
    dest[i] = '\0';
    return i;
}

extern "C" int CharIDFromName(char *name) {
    int id = -1;
    int i = 0;

    while (i < 240 && id == -1) {
        if (NuStrICmp(name, apicharsys->char_data[i].name) == 0) {
            id = i;
        } else {
            i++;
        }
    }
    return id;
}

extern "C" int ExtractMultipleInts(char *text, int *values, int max) {
    int count = 0;
    int length;

    while (count < max) {
        length = IntFromString(text, &values[count]);
        if (length != 0) {
            text += length;
            count++;
            if (*text == ',') {
                text++;
                continue;
            }
        }
        break;
    }
    return count;
}

extern "C" int ExtractMultipleFloats(char *text, float *values, int max) {
    int count = 0;
    int length;

    while (count < max) {
        length = FloatFromString(text, &values[count]);
        if (length != 0) {
            text += length;
            count++;
            if (*text == ',') {
                text++;
                continue;
            }
        }
        break;
    }
    return count;
}

extern "C" int ExtractMultipleStrings(char *text, char **values, int length, int max, char **end) {
    int count = 0;
    int i;

    while (count < max) {
        i = ExtractConfigString(text, values[count], length, 0, 0, 0);
        if (i <= 0) {
            break;
        }
        text += i + 1;
        count++;
        if (text[0] != ',' || text[1] != '"') {
            break;
        }
        text += 2;
    }
    if (end != NULL) {
        if (count > 0) {
            *end = text - 2;
        } else {
            *end = text;
        }
    }
    return count;
}

static int FUN_0040ec70(char *name, char *pos, char *text) {
    int i;
    char c;

    for (i = 0; i < 2; i++) {
        if (i != 0) {
            NuStrLen(name);
        } else if (pos != text) {
            c = pos[-1];
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '"') {
                return 0;
            }
        }
    }
    return 1;
}

int StripComments(char *text, char *dest) {
    int count = 0;
    char *end = text + NuStrLen(text);

    while (text <= end) {
        if (*text == ';' || (*text == '/' && *++text == '/')) {
            for (text++; *text != '\r' && *text != '\n' && *text != '\0'; text++) {
            }
        }
        *dest++ = *text++;
        count++;
    }
    *dest = '\0';
    return count;
}

extern "C" void LoadLevelConfigFile(WORLDINFO *world) {
    char path[128];
    int size;

    g_unk03724420[0] = '\0';
    if (world->current_level->flags & LEVEL_STATUS) {
        NuStrCpy(path, "levels\\status\\status.txt");
    } else {
        sprintf(path, "%s.txt", world->config_file);
    }
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    size = NuFileLoadBuffer(path, world->giz_buffer.voidptr, 0x11800);
    if (size > 0) {
        world->giz_buffer.s8[size] = '\0';
        world->config_count = StripComments(world->giz_buffer.s8, g_unk03724420);
    }
}

extern "C" void ConfigureLevelBeforeLoad(WORLDINFO *world) {
    int value;
    int loaded;
    if (world->current_level->flags & 1) {
        loaded = 1;
    } else {
        loaded = 0;
    }

    if (world->config_count > 0 && !loaded) {
        if (GetSettingI(g_unk03724420, "mipmapmode=", &value)) {
            world->current_level->mipmap_mode = value;
        }
        if (NuStrIStr(g_unk03724420, "fix_strobing_anims")) {
            world->current_level->flags |= LEVEL_FIX_STROBING_ANIMS;
        }
        if (GetSettingI(g_unk03724420, "max_ter_groups=", &value)) {
            world->current_level->max_ter_groups = value;
        }
        if (GetSettingI(g_unk03724420, "max_ter_platforms=", &value)) {
            world->current_level->max_ter_platforms = value;
        }
    }
}

static void LC_hover_height(int value, float fvalue) {
    levelconfig_ldata->hover_height = fvalue;
}

static void FUN_0040eee0(int value) {
    if (value < 10) {
        value = 10;
    } else if (value > 20000) {
        value = 20000;
    }
    levelconfig_ldata->far_clip = value;
}

static void FUN_0040ef10(float fvalue) {
    if (fvalue < 0.001f) {
        fvalue = 0.001f;
    } else if (fvalue > 1.0f) {
        fvalue = 1.0f;
    }
    levelconfig_ldata->near_clip = fvalue;
}

static void LC_campos_seek(int value, float fvalue) {
    int i;

    levelconfig_ldata->cam_pos_seek = value;
    if (g_unk03724400->sock_sys != NULL) {
        i = 0;
        do {
            g_unk03724400->sock_sys->socks[i].cam_pos_seek = levelconfig_ldata->cam_pos_seek;
            i++;
        } while (i < 0x20);
    }
}

static void LC_camang_seek(int value, float fvalue) {
    int i;

    levelconfig_ldata->cam_angle_seek = value;
    if (g_unk03724400->sock_sys != NULL) {
        i = 0;
        do {
            g_unk03724400->sock_sys->socks[i].cam_angle_seek = levelconfig_ldata->cam_angle_seek;
            i++;
        } while (i < 0x20);
    }
}

static void LC_farclip_hack(int value, float fvalue) {
    if (fvalue < 0.1f) {
        fvalue = 0.1f;
    } else if (fvalue > 50.0f) {
        fvalue = 50.0f;
    }
    levelconfig_ldata->farclip_hack = fvalue;
}

static void LC_blobshadow_alpha(int value, float fvalue) {
    levelconfig_ldata->blob_shadow_alpha = value;
}

static void LC_blobshadow_fadenear(int value, float fvalue) {
    levelconfig_ldata->blob_shadow_fade_near = value;
}

static void LC_blobshadow_fadefar(int value, float fvalue) {
    levelconfig_ldata->blob_shadow_fade_far = value;
}

static void LC_reflect_range(int value, float fvalue) {
    levelconfig_ldata->reflection_range = value;
}

static void LC_reflect_y(int value, float fvalue) {
    levelconfig_ldata->reflection_y = fvalue;
}

static void LC_metal(int value, float fvalue) {
    levelconfig_ldata->metal = 1;
}

static void LC_double_score(int value, float fvalue) {
    levelconfig_ldata->double_score = 1;
}

static void LC_flat_terrain(int value, float fvalue) {
    levelconfig_ldata->flat_terrain = 1;
}

static void LC_cam_tilt(int value, float fvalue) {
    levelconfig_ldata->cam_tilt = fvalue;
}

static void LC_raycaststep(int value, float fvalue) {
    levelconfig_ldata->raycast_step = value;
}

static void LC_waterripple_startcol_r(int value, float fvalue) {
    levelconfig_ldata->water_ripple_start_rgba[0] = value;
}

static void LC_waterripple_startcol_g(int value, float fvalue) {
    levelconfig_ldata->water_ripple_start_rgba[1] = value;
}

static void LC_waterripple_startcol_b(int value, float fvalue) {
    levelconfig_ldata->water_ripple_start_rgba[2] = value;
}

static void LC_waterripple_startcol_a(int value, float fvalue) {
    levelconfig_ldata->water_ripple_start_rgba[3] = value;
}

static void LC_waterripple_endcol_r(int value, float fvalue) {
    levelconfig_ldata->water_ripple_end_rgba[0] = value;
}

static void LC_waterripple_endcol_g(int value, float fvalue) {
    levelconfig_ldata->water_ripple_end_rgba[1] = value;
}

static void LC_waterripple_endcol_b(int value, float fvalue) {
    levelconfig_ldata->water_ripple_end_rgba[2] = value;
}

static void LC_waterripple_endcol_a(int value, float fvalue) {
    levelconfig_ldata->water_ripple_end_rgba[3] = value;
}

static void LC_waterripple_life(int value, float fvalue) {
    levelconfig_ldata->water_ripple_life = fvalue;
}

static void LC_cam_pullback_dist(int value, float fvalue) {
    levelconfig_ldata->cam_pullback_dist = fvalue < 0.0f ? 0.0f : fvalue;
}

static void LC_cam_lateral_dist(int value, float fvalue) {
    levelconfig_ldata->cam_lateral_dist = fvalue < 0.0f ? 0.0f : fvalue;
}

static void LC_cam_look_rot_mul_x(int value, float fvalue) {
    levelconfig_ldata->cam_look_rot_mul_x = fvalue < 0.0f ? 0.0f : fvalue;
}

static void LC_cam_look_rot_mul_y(int value, float fvalue) {
    levelconfig_ldata->cam_look_rot_mul_y = fvalue < 0.0f ? 0.0f : fvalue;
}

static void LC_speedercam_zoom_in(int value, float fvalue) {
    g_unk0063c0a4 = fvalue < 0.0f ? 0.0f : fvalue;
}

static void LC_speedercam_zoom_in_y(int value, float fvalue) {
    g_unk0063c0a8 = fvalue < 0.0f ? 0.0f : fvalue;
}

static void LC_plat_scan_dist(int value, float fvalue) {
    levelconfig_ldata->platform_scan_distance = value;
}

int LC_getmusicid(char *text) {
    char name[64];

    if (*text == '"' && ExtractConfigString(text + 1, name, 63, 0, 0, 0) > 0) {
        return GetMusicIndex(name, g_unk03700444, -1);
    }
    return -1;
}

static void LC_music(int value, float fvalue) {
    i16 id = LC_getmusicid((char *)value);

    levelconfig_ldata->music_other_index = id;
    levelconfig_ldata->music_index = id;
}

static void LC_music_other(int value, float fvalue) {
    levelconfig_ldata->music_other_index = LC_getmusicid((char *)value);
}

static CONFIGENTRY g_unk0063c168[] = {
    {"hover_height=", LC_hover_height, CONFIG_FLOAT},
    {"campos_seek=", LC_campos_seek, CONFIG_INT},
    {"camang_seek=", LC_camang_seek, CONFIG_INT},
    {"farclip_hack=", LC_farclip_hack, CONFIG_FLOAT},
    {"blobshadow_alpha=", LC_blobshadow_alpha, CONFIG_INT},
    {"blobshadow_fadenear=", LC_blobshadow_fadenear, CONFIG_INT},
    {"blobshadow_fadefar=", LC_blobshadow_fadefar, CONFIG_INT},
    {"reflect_range=", LC_reflect_range, CONFIG_INT},
    {"reflect_y=", LC_reflect_y, CONFIG_FLOAT},
    {"metal", LC_metal, CONFIG_NONE},
    {"double_score", LC_double_score, CONFIG_NONE},
    {"flat_terrain", LC_flat_terrain, CONFIG_NONE},
    {"cam_tilt=", LC_cam_tilt, CONFIG_FLOAT},
    {"waterripple_startcol_r=", LC_waterripple_startcol_r, CONFIG_INT},
    {"waterripple_startcol_g=", LC_waterripple_startcol_g, CONFIG_INT},
    {"waterripple_startcol_b=", LC_waterripple_startcol_b, CONFIG_INT},
    {"waterripple_startcol_a=", LC_waterripple_startcol_a, CONFIG_INT},
    {"waterripple_endcol_r=", LC_waterripple_endcol_r, CONFIG_INT},
    {"waterripple_endcol_g=", LC_waterripple_endcol_g, CONFIG_INT},
    {"waterripple_endcol_b=", LC_waterripple_endcol_b, CONFIG_INT},
    {"waterripple_endcol_a=", LC_waterripple_endcol_a, CONFIG_INT},
    {"waterripple_life=", LC_waterripple_life, CONFIG_FLOAT},
    {"raycaststep=", LC_raycaststep, CONFIG_INT},
    {"cam_pullback_dist=", LC_cam_pullback_dist, CONFIG_FLOAT},
    {"cam_lateral_dist=", LC_cam_lateral_dist, CONFIG_FLOAT},
    {"cam_look_rot_mul_x=", LC_cam_look_rot_mul_x, CONFIG_FLOAT},
    {"cam_look_rot_mul_y=", LC_cam_look_rot_mul_y, CONFIG_FLOAT},
    {"speedercam_zoom_in=", LC_speedercam_zoom_in, CONFIG_FLOAT},
    {"speedercam_zoom_in_y=", LC_speedercam_zoom_in_y, CONFIG_FLOAT},
    {"plat_scan_dist=", LC_plat_scan_dist, CONFIG_INT},
    {"music=", LC_music, CONFIG_TEXT},
    {"music_other=", LC_music_other, CONFIG_TEXT},
    {NULL, NULL, CONFIG_NONE},
};

extern "C" void ConfigureLevelAfterLoad(WORLDINFO *world) {
    char start[64];
    char end[64];
    char key[64];
    char name[128];
    char *sfx_keys[4] = {"sfx_default=\"", "sfx_default_form=\"", "sfx_default_switch=\"", "sfx_default_null=\""};
    NUHSPECIAL specials[64];
    int values[8];
    NUHSPECIAL special;
    CONFIGENTRY *entry;
    EQUIVALENT_GROUP *group;
    TELEPORT_CONFIG *teleport;
    DOOR *door;
    char *text;
    char *body;
    char *next;
    char *section_end;
    char *pos;
    char *cursor;
    float fvalue;
    int number;
    int length;
    int loaded;
    int type;
    int i;
    int j;
    char saved;
    char *settings_end;
    char *settings;
    char *next_object;
    int index;
    char *object;
    char *next_teleport;
    char *spline;
    char *blocker;
    char *chain;
    char *flap;

    g_unk03724400 = world;
    levelconfig_ldata = world->current_level;
    if (world->current_level->flags & 1) {
        loaded = 1;
    } else {
        loaded = 0;
    }
    if (world->config_count > 0) {
        world->current_level->flags &= ~LEVEL_DOUBLE_SCORE;
        entry = g_unk0063c168;
        while (entry->name != NULL) {
            pos = NuStrIStr(g_unk03724420, entry->name);
            if (pos != NULL && !StringWithin(pos, g_unk03724420, "sock_start", "sock_end") &&
                !StringWithin(pos, g_unk03724420, "obstacle_start", "obstacle_end") &&
                !StringWithin(pos, g_unk03724420, "door_start", "door_end") &&
                !StringWithin(pos, g_unk03724420, "teleport_start", "teleport_end") &&
                !StringWithin(pos, g_unk03724420, "zipup_start", "zipup_end") &&
                !StringWithin(pos, g_unk03724420, "turret_start", "turret_end") &&
                !StringWithin(pos, g_unk03724420, "blowup_start", "blowup_end") &&
                !StringWithin(pos, g_unk03724420, "settings_start", "settings_end")) {
                pos += NuStrLen(entry->name);
                if (entry->type & CONFIG_TEXT) {
                    entry->func((int)pos, 0.0f);
                } else if (entry->type & CONFIG_INT) {
                    if (IntFromString(pos, &number)) {
                        entry->func(number, 0.0f);
                    }
                } else if (entry->type & CONFIG_FLOAT) {
                    if (FloatFromString(pos, &fvalue)) {
                        entry->func(0, fvalue);
                    }
                } else {
                    entry->func(0, 0.0f);
                }
            }
            entry++;
        }
        if (world->current_level->blob_shadow_fade_near > world->current_level->blob_shadow_fade_far) {
            world->current_level->blob_shadow_fade_near = world->current_level->blob_shadow_fade_far;
        }
        if (!loaded) {
            NuStrCpy(start, "settings_start=");
            NuStrCpy(end, "settings_end");
            settings = NuStrIStr(g_unk03724420, start);
            if (settings != NULL) {
                body = settings + NuStrLen(start);
                next = NuStrIStr(body, start);
                settings_end = NuStrIStr(body, end);
                if (settings_end != NULL && (next == NULL || next >= settings_end) && (i = IntFromString(body, &number)) != 0) {
                    number--;
                    saved = *settings_end;
                    body += i;
                    *settings_end = '\0';
                    if (GetSettingI(body, "farclip=", &i)) {
                        FUN_0040eee0(i);
                    }
                    if (GetSettingF(body, "nearclip=", &fvalue)) {
                        FUN_0040ef10(fvalue);
                    }
                    if (GetSettingI(body, "farclip_pc=", &i)) {
                        FUN_0040eee0(i);
                    }
                    if (GetSettingF(body, "nearclip_pc=", &fvalue)) {
                        FUN_0040ef10(fvalue);
                    }
                    if (GetSettingI(body, "backr_top=", &i)) {
                        levelconfig_ldata->bg_red_bottom = levelconfig_ldata->bg_red_top = i;
                    }
                    if (GetSettingI(body, "backg_top=", &i)) {
                        levelconfig_ldata->bg_green_bottom = levelconfig_ldata->bg_green_top = i;
                    }
                    if (GetSettingI(body, "backb_top=", &i)) {
                        levelconfig_ldata->bg_blue_bottom = levelconfig_ldata->bg_blue_top = i;
                    }
                    if (GetSettingI(body, "backr_bottom=", &i)) {
                        levelconfig_ldata->bg_red_bottom = i;
                    }
                    if (GetSettingI(body, "backg_bottom=", &i)) {
                        levelconfig_ldata->bg_green_bottom = i;
                    }
                    if (GetSettingI(body, "backb_bottom=", &i)) {
                        levelconfig_ldata->bg_blue_bottom = i;
                    }
                    *settings_end = saved;
                    settings = settings_end + NuStrLen(end);
                } else {
                    settings += NuStrLen(start);
                }
            }
        }
        group = (EQUIVALENT_GROUP *)world->giz_buffer.voidptr;
        world->equivalent_groups = group;
        NuStrCpy(start, "equivalentobject_start");
        NuStrCpy(end, "equivalentobject_end");
        object = g_unk03724420;
        while (world->equivalent_group_count != 64) {
            object = NuStrIStr(object, start);
            if (object == NULL) {
                break;
            }
            body = object + NuStrLen(start);
            next_object = NuStrIStr(body, start);
            section_end = NuStrIStr(body, end);
            if (section_end != NULL && (next_object == NULL || next_object >= section_end)) {
                saved = *section_end;
                *section_end = '\0';
                group->count = 0;
                NuStrCpy(key, "obj=\"");
                length = NuStrLen(key);
                while (group->count < 64) {
                    cursor = NuStrIStr(body, key);
                    if (cursor == NULL) {
                        break;
                    }
                    body = cursor + length;
                    index = ExtractConfigString(body, name, 31, 0, 0, 0);
                    if (index > 0) {
                        if (NuSpecialFind(world->current_gscn, &special, name, 1)) {
                            specials[group->count] = special;
                            group->count++;
                        }
                        body += index + 1;
                    } else {
                        body = cursor + index;
                    }
                }
                *section_end = saved;
                object = section_end + NuStrLen(end);
                group->size = group->count * sizeof(NUHSPECIAL) + 4;
                for (index = 0; index < group->count; index++) {
                    group->specials[index] = specials[index];
                }
                group = (EQUIVALENT_GROUP *)((char *)group + group->size);
                world->equivalent_group_count++;
            } else {
                object += NuStrLen(start);
            }
        }
        if (world->equivalent_group_count > 0) {
            world->giz_buffer.intaddr = ((int)group + 15) & ~15;
        } else {
            world->equivalent_groups = NULL;
        }

        teleport = (TELEPORT_CONFIG *)world->giz_buffer.voidptr;
        world->teleports = teleport;
        NuStrCpy(start, "teleport_start");
        NuStrCpy(end, "teleport_end");
        text = NuStrIStr(g_unk03724420, start);
        while (text != NULL) {
            body = text + NuStrLen(start);
            next_teleport = NuStrIStr(body, start);
            section_end = NuStrIStr(body, end);
            if (section_end != NULL && (next_teleport == NULL || next_teleport >= section_end)) {
                saved = *section_end;
                *section_end = '\0';
                NuStrCpy(key, "spline=\"");
                spline = NuStrIStr(body, key);
                if (spline != NULL && (i = ExtractConfigString(spline + NuStrLen(key), name, 31, 0, 0, 0)) > 0) {
                    teleport->path = NuSplineFind(world->current_gscn, name);
                    if (teleport->path != NULL && teleport->path->len == 4) {
                        teleport->duration = 5.0f;
                        teleport->flags = 0;
                        if (GetSettingF(body, "duration=", &fvalue) && fvalue > 0.0f) {
                            teleport->duration = fvalue;
                        }
                        if (GetSettingF(body, "range=", &fvalue)) {
                            teleport->range_squared = fvalue * fvalue;
                            teleport->flags |= 2;
                        }
                        if (NuStrIStr(body, "1_way")) {
                            teleport->flags |= 1;
                        }
                        if (NuStrIStr(body, "type=crawl")) {
                            teleport->flags |= 4;
                        }
                        if (NuStrIStr(body, "flip_flap")) {
                            teleport->flags |= 8;
                        }
                        memset(&teleport->blocking_special, 0, sizeof(teleport->blocking_special));
                        NuStrCpy(key, "obj=\"");
                        blocker = NuStrIStr(body, key);
                        if (blocker != NULL && (i = ExtractConfigString(blocker + NuStrLen(key), name, 31, 0, 0, 0)) > 0) {
                            NuSpecialFind(world->current_gscn, &teleport->blocking_special, name, 1);
                        }
                        teleport->chain = -1;
                        NuStrCpy(key, "trigger_chain=");
                        chain = NuStrIStr(body, key);
                        if (chain != NULL && ExtractMultipleInts(chain + NuStrLen(key), values, 2) == 2 && values[0] >= 1 &&
                            values[0] <= 64 && values[1] >= 1 && values[1] <= 127) {
                            teleport->chain = values[0] - 1;
                            teleport->chain_phase = values[1] - 1;
                        }
                        memset(teleport->flap_special, 0, sizeof(teleport->flap_special));
                        for (j = 0; j < 2; j++) {
                            sprintf(key, "flap%i=\"", j + 1);
                            flap = NuStrIStr(body, key);
                            if (flap != NULL && (i = ExtractConfigString(flap + NuStrLen(key), name, 31, 0, 0, 0)) > 0 &&
                                NuSpecialFind(world->current_gscn, &teleport->flap_special[j], name, 1)) {
                                teleport->flap_matrix[j] = *NuSpecialGetDrawMtx(&teleport->flap_special[j]);
                            }
                        }
                        teleport++;
                        world->teleport_count++;
                    }
                }
                *section_end = saved;
                text = section_end + NuStrLen(end);
            } else {
                text += NuStrLen(start);
            }
            text = NuStrIStr(text, start);
        }
        if (world->teleport_count > 0) {
            world->giz_buffer.intaddr = ((int)teleport + 15) & ~15;
        } else {
            world->teleports = NULL;
        }

        if (world->current_gscn != NULL) {
            world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
            door = (DOOR *)world->giz_buffer.voidptr;
            world->doors = door;
            NuStrCpy(start, "door_start");
            NuStrCpy(end, "door_end");
            text = NuStrIStr(g_unk03724420, start);
            while (text != NULL) {
                body = text + NuStrLen(start);
                next = NuStrIStr(body, start);
                section_end = NuStrIStr(body, end);
                if (section_end != NULL && (next == NULL || next >= section_end)) {
                    saved = *section_end;
                    *section_end = '\0';
                    NuStrCpy(key, "spline=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL && (i = ExtractConfigString(pos + NuStrLen(key), name, 63, 0, 0, 0)) > 0) {
                        NuStrCpy(door->name, name);
                        door->spline = NuSplineFind(world->current_gscn, door->name);
                        if (door->spline != NULL && door->spline->len >= 4) {
                            j = 0;
                            while (j < world->door_count) {
                                if (world->doors[j].spline == door->spline) {
                                    break;
                                }
                                j++;
                            }
                            if (j == world->door_count) {
                                NuStrCpy(key, "level=\"");
                                pos = NuStrIStr(body, key);
                                if (pos != NULL) {
                                    i = ExtractConfigString(pos + NuStrLen(key), name, 127, 0, 0, 0);
                                    if (i > 0) {
                                        door->level_index = -1;
                                        door->area_index = -1;
                                        door->episode_index = -1;
                                        door->unknown_84 = -1;
                                        if (NuStrICmp(name, "map") == 0) {
                                            door->level_index = LEVEL_MAP;
                                        } else {
                                            j = 0;
                                            while (j < LEVELCOUNT && door->level_index == -1) {
                                                if (NuStrICmp(LDataList[j].name, name) == 0) {
                                                    door->level_index = j;
                                                } else {
                                                    j++;
                                                }
                                            }
                                        }
                                        if (door->level_index != -1) {
                                            door->area_index = LDataList[door->level_index].area_index;
                                            door->episode_index = door->area_index != -1 ? AData[door->area_index].episode_index : -1;
                                            door->next_sock = -1;
                                            door->camera_spline = NULL;
                                            door->camera_spline_name[0] = '\0';
                                            door->camera_wait = 0.0f;
                                            door->camera_blend_time = 1.0f;
                                            door->flags = 0;
                                            door->characters = 0;
                                            door->chain = -1;
                                            NuStrCpy(key, "cam_spline=\"");
                                            pos = NuStrIStr(body, key);
                                            if (pos != NULL) {
                                                i = ExtractConfigString(pos + NuStrLen(key), name, 31, 0, 0, 0);
                                                if (i > 0) {
                                                    door->camera_spline = NuSplineFind(world->current_gscn, name);
                                                    if (door->camera_spline != NULL) {
                                                        if (door->camera_spline->len != 2) {
                                                            door->camera_spline = NULL;
                                                        }
                                                    } else {
                                                        NuStrCpy(door->camera_spline_name, name);
                                                    }
                                                }
                                            }
                                            if (GetSettingF(body, "cam_wait=", &fvalue) && fvalue > 0.0f) {
                                                door->camera_wait = fvalue;
                                            }
                                            if (GetSettingF(body, "cam_blend_time=", &fvalue) && fvalue > 0.0f) {
                                                door->camera_blend_time = fvalue;
                                            }
                                            if (GetSettingI(body, "next_sock=", &i) && i >= 0 && i < 32) {
                                                door->next_sock = i;
                                            }
                                            if (NuStrIStr(body, "1_way")) {
                                                door->flags |= 1;
                                            }
                                            if (NuStrIStr(body, "cam_lookatplayers")) {
                                                door->flags |= 2;
                                            }
                                            if (NuStrIStr(body, "do_not_use")) {
                                                door->flags |= 4;
                                            }
                                            if (NuStrIStr(body, "cam_once")) {
                                                door->flags |= 8;
                                            }
                                            NuStrCpy(key, "cut_scene=\"");
                                            pos = NuStrIStr(body, key);
                                            if (pos != NULL) {
                                                i = ExtractConfigString(pos + NuStrLen(key), name, 127, 0, 0, 0);
                                            }
                                            NuStrCpy(key, "trigger_chain=");
                                            pos = NuStrIStr(body, key);
                                            if (pos != NULL && ExtractMultipleInts(pos + NuStrLen(key), values, 2) == 2 && values[0] >= 1 &&
                                                values[0] <= 64 && values[1] >= 1 && values[1] <= 127) {
                                                door->chain = values[0] - 1;
                                                door->chain_phase = values[1] - 1;
                                            }
                                            if (LevelCharacterTypeIDFn != NULL) {
                                                NuStrCpy(key, "Vehicle=\"");
                                                length = NuStrLen(key);
                                                pos = NuStrIStr(body, key);
                                                while (pos != NULL) {
                                                    body = pos + length;
                                                    i = ExtractConfigString(body, name, 31, 0, 0, 0);
                                                    if (i > 0) {
                                                        if (NuStrICmp(name, "ALL") == 0) {
                                                            door->characters = 0xffff;
                                                        } else {
                                                            type = LevelCharacterTypeIDFn(name);
                                                            if (type < 63) {
                                                                door->characters |= 1u << type;
                                                            }
                                                        }
                                                    }
                                                    pos = NuStrIStr(body + i + 1, key);
                                                }
                                            }
                                            door++;
                                            world->door_count++;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    *section_end = saved;
                    text = section_end + NuStrLen(end);
                } else {
                    text += NuStrLen(start);
                }
                text = NuStrIStr(text, start);
            }
            if (world->door_count > 0) {
                world->giz_buffer.intaddr = ((int)door + 15) & ~15;
            } else {
                world->doors = NULL;
            }
        }

        for (j = 0; j < 4; j++) {
            world->default_sfx[j] = -1;
        }
        NuStrCpy(start, "default_sfx_start");
        NuStrCpy(end, "default_sfx_end");
        text = NuStrIStr(g_unk03724420, start);
        while (text != NULL) {
            body = text + NuStrLen(start);
            next = NuStrIStr(body, start);
            section_end = NuStrIStr(body, end);
            if (section_end != NULL && (next == NULL || next >= section_end)) {
                saved = *section_end;
                *section_end = '\0';
                for (j = 0; j < 4; j++) {
                    if (j != 3) {
                        NuStrCpy(key, sfx_keys[j]);
                        pos = NuStrIStr(body, key);
                        if (pos != NULL && (i = ExtractConfigString(pos + NuStrLen(key), name, 31, 0, 0, 0)) > 0) {
                            world->default_sfx[j] = GetSfxId(name);
                        }
                        if (world->default_sfx[j] != -1) {
                            AddLevelSfx(world, NULL, NULL, world->default_sfx[j]);
                        }
                    }
                }
                *section_end = saved;
                text = section_end + NuStrLen(end);
            } else {
                text += NuStrLen(start);
            }
            text = NuStrIStr(text, start);
        }
    }
    world->current_level->flags |= LEVEL_CONFIG_LOADED;
    for (i = 0; i < world->cutscene_count; i++) {
        if (world->current_level->blob_shadow_fade_near > world->current_level->blob_shadow_fade_far) {
            world->current_level->blob_shadow_fade_near = world->current_level->blob_shadow_fade_far;
        }
        if (world->cutscenes[i].blob_shadow_alpha == 0xff) {
            world->cutscenes[i].blob_shadow_alpha = world->current_level->blob_shadow_alpha;
        }
        if (world->cutscenes[i].blob_shadow_fade_near == 0xff) {
            world->cutscenes[i].blob_shadow_fade_near = world->current_level->blob_shadow_fade_near;
        }
        if (world->cutscenes[i].blob_shadow_fade_far == 0xff) {
            world->cutscenes[i].blob_shadow_fade_far = world->current_level->blob_shadow_fade_far;
        }
        if (world->cutscenes[i].reflection_range == 0xff) {
            world->cutscenes[i].reflection_range = world->current_level->reflection_range;
        }
    }
}

static void CC_mass(int value, float fvalue) {
    g_unk00660c84->scaled_radius = fvalue;
}

static void CC_radius(int value, float fvalue) {
    fvalue = NuFabs(fvalue);
    g_unk00660c84->collision_radius = fvalue;
}

static void CC_miny(int value, float fvalue) {
    g_unk00660c84->bottom = fvalue;
}

static void CC_maxy(int value, float fvalue) {
    g_unk00660c84->top = fvalue;
}

static void CC_scale(int value, float fvalue) {
    g_unk00660c84->model_scale = fvalue;
}

static void CC_collision_locator(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->collision_locator = value;
    }
}

static void CC_weapon_locator_1(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->weapon_joints[0] = value;
    }
}

static void CC_weapon_locator_2(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->weapon_joints[1] = value;
    }
}

static void CC_weapon_locator_3(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->weapon_joints[2] = value;
    }
}

static void CC_weapon_locator_4(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->weapon_joints[3] = value;
    }
}

static void CC_weapon_shoot_locator_1(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->weapon_shoot_joints[0] = value;
    }
}

static void CC_weapon_shoot_locator_2(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->weapon_shoot_joints[1] = value;
    }
}

static void CC_weapon_shoot_locator_3(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->weapon_shoot_joints[2] = value;
    }
}

static void CC_weapon_shoot_locator_4(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->weapon_shoot_joints[3] = value;
    }
}

static void CC_shield_locator(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->shield_locator = value;
    }
}

static void CC_throw_locator(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->throw_locator = value;
    }
}

static void CC_ride_locator(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->ride_locator = value;
    }
}

static void CC_poo_locator(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->poo_locator = value;
    }
}

static void CC_shield_hit_points(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0) {
        g_unk00660c9c->shield_hitpoints = value;
    }
}

static void CC_head_locator(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->head_locator = value;
    }
}

static void CC_head_joint(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->head_joint = value;
    }
}

static void CC_cloak_joint(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->cloak_joint = value;
    }
}

static void CC_cloak_joint2(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->cloak_joint_2 = value;
    }
}

static void CC_stop_speed(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->stop_speed = NuFabs(fvalue);
    }
}

static void CC_idle_speed(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->idle_speed = fvalue;
    }
}

static void CC_tiptoe_speed(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->tiptoe_speed = fvalue;
    }
}

static void CC_walk_speed(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->walk_speed = fvalue;
    }
}

static void CC_run_speed(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->run_speed = fvalue;
    }
}

static void CC_backwards_factor(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->backwards_factor = fvalue;
    }
}

static void CC_air_gravity(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->gravity = fvalue;
        g_unk00660c94 = 1;
    }
}

static void CC_lunge_gravity(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->lunge_gravity = fvalue;
        g_unk00660c80 = 1;
    }
}

static void CC_slam_gravity(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->slam_gravity = fvalue;
        g_unk00660c90 = 1;
    }
}

static void CC_jump_speed(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->jump_speed = fvalue;
    }
}

static void CC_jump_2_speed(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->second_jump_speed = fvalue;
    }
}

static void CC_acceleration(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->acceleration = fvalue;
    }
}

static void CC_bsa_default_on(int value, float fvalue) {
    g_unk00660c98 = 1;
}

static void CC_bsa_default_off(int value, float fvalue) {
    g_unk00660c98 = 0;
}

static void CC_streak_red(int value, float fvalue) {
    g_unk00660c9c->streak_color = 0;
}

static void CC_streak_green(int value, float fvalue) {
    g_unk00660c9c->streak_color = 1;
}

static void CC_streak_blue(int value, float fvalue) {
    g_unk00660c9c->streak_color = 2;
}

static void CC_streak_purple(int value, float fvalue) {
    g_unk00660c9c->streak_color = 3;
}

static void CC_hit_points(int value, float fvalue) {
    if (g_unk00660c78) {
        if (value > 255) {
            value = 255;
        } else if (value < 0) {
            value = 0;
        }
        g_unk00660c9c->hitpoints = value;
    }
}

static void CC_lunge_speed(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->lunge_speed = fvalue;
    }
}

static void CC_lunge_jumpspeed(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->lunge_jump_speed = fvalue;
    }
}

static void CC_slam_jumpspeed(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->slam_jump_speed = fvalue;
    }
}

static void CC_rocket_locator(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->rocket_locator = value;
    }
}

static void CC_thingy_locator(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->thingy_locator = value;
    }
}

static void CC_helmet_locator(int value, float fvalue) {
    if (g_unk00660c78 && value >= 0 && value < 16) {
        g_unk00660c9c->helmet_locator = value;
    }
}

static void CC_hair_layer(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->hair_layer = value;
    }
}

static void CC_turn_rate(int value, float fvalue) {
    if (g_unk00660c78 && fvalue > 0.0f) {
        g_unk00660c9c->turn_rate = fvalue;
        g_unk00660c8c = 1;
    }
}

static void CC_turn_rate_2(int value, float fvalue) {
    if (g_unk00660c78 && fvalue > 0.0f) {
        g_unk00660c9c->turn_rate_2 = fvalue;
        g_unk00660c88 = 1;
    }
}

static void CC_baddie(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_BADDIE;
}

static void CC_jedi(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_JEDI;
}

static void CC_droid(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_DROID;
}

static void CC_protocol(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_DROID | CHARACTER_MODEL_PROTOCOL;
}

static void CC_astromech(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_DROID | CHARACTER_MODEL_ASTROMECH;
}

static void CC_bounty_hunter(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_BOUNTY_HUNTER;
}

static void CC_blaster(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_BLASTER | CHARACTER_MODEL_CAN_FIRE;
}

static void CC_teleport(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_TELEPORT;
}

static void CC_zipup(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_ZIPUP;
}

static void CC_untargetable(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_UNTARGETABLE;
}

static void CC_orientate(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_ORIENTATE;
}

static void CC_neutral(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_NEUTRAL;
}

static void CC_complex_shadow(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_COMPLEX_SHADOW;
}

static void CC_can_open_doors(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_CAN_OPEN_DOORS;
}

static void CC_non_stick(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_NON_STICK;
}

static void CC_can_shoot_offscreen(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_CAN_SHOOT_OFFSCREEN;
}

static void CC_can_fire(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_CAN_FIRE;
}

static void CC_minikit(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_MINIKIT;
}

static void CC_respawn(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_RESPAWN;
}

static void CC_vehicle(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_VEHICLE;
}

static void CC_only_active_when_taken_over(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_ONLY_ACTIVE_WHEN_TAKEN_OVER;
}

static void CC_beast(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_BEAST;
}

static void CC_dontpush(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_DONT_PUSH;
}

static void CC_dont_move_out_of_way(int value, float fvalue) {
    g_unk00660c9c->flags |= CHARACTER_GAME_DONT_MOVE_OUT_OF_WAY;
}

static void CC_dontmove(int value, float fvalue) {
    g_unk00660c9c->flags |= CHARACTER_GAME_DONT_MOVE;
}

static void CC_jetpack(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_JETPACK;
}

static void CC_oldheadmovement(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_OLD_HEAD_MOVEMENT;
}

static void CC_cannotbigjump(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_CANNOT_BIG_JUMP;
}

static void CC_no_offpath_teleport(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_NO_OFFPATH_TELEPORT;
}

static void CC_no_kill_parts(int value, float fvalue) {
    g_unk00660c84->model_flags |= CHARACTER_MODEL_NO_KILL_PARTS;
}

static void CC_no_tiptoe(int value, float fvalue) {
    g_unk00660c9c->flags |= CHARACTER_GAME_NO_TIPTOE;
}

static void CC_already_got_hat(int value, float fvalue) {
    g_unk00660c9c->flags |= CHARACTER_GAME_ALREADY_GOT_HAT;
}

static void CC_not_got_hat(int value, float fvalue) {
    g_unk00660c9c->flags &= ~CHARACTER_GAME_ALREADY_GOT_HAT;
}

static void CC_punch_weapon_out(int value, float fvalue) {
    g_unk00660c9c->flags |= CHARACTER_GAME_PUNCH_WEAPON_OUT;
}

static void CC_can_take_over(int value, float fvalue) {
    g_unk00660c9c->flags |= CHARACTER_GAME_CAN_TAKE_OVER;
}

static void CC_turning_circle(int value, float fvalue) {
    g_unk00660c9c->flags |= CHARACTER_GAME_TURNING_CIRCLE;
}

static void CC_slide_orientation(int value, float fvalue) {
    g_unk00660c9c->flags |= CHARACTER_GAME_SLIDE_ORIENTATION;
}

static void CC_can_drag_bombs(int value, float fvalue) {
    g_unk00660c9c->flags |= CHARACTER_GAME_CAN_DRAG_BOMBS;
}

static void CC_extra_toggle(int value, float fvalue) {
    g_unk00660c9c->flags |= CHARACTER_GAME_EXTRA_TOGGLE;
}

static void CC_can_flatten(int value, float fvalue) {
    g_unk00660c9c->flags |= CHARACTER_GAME_CAN_FLATTEN;
}

static void CC_variant_stormtrooper(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_STORMTROOPER;
    }
}

static void CC_variant_fett(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_FETT;
    }
}

static void CC_variant_macewindu(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_MACEWINDU;
    }
}

static void CC_variant_battledroid(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_BATTLEDROID;
    }
}

static void CC_variant_wookiee(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_WOOKIEE;
    }
}

static void CC_variant_obiwankenobi(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_OBIWANKENOBI;
    }
}

static void CC_variant_leia(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_LEIA;
    }
}

static void CC_variant_clone(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_CLONE;
    }
}

static void CC_variant_rebel(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_REBEL;
    }
}

static void CC_variant_tie(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_TIE;
    }
}

static void CC_variant_lando(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_LANDO;
    }
}

static void CC_variant_weirdo(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_WEIRDO;
    }
}

static void CC_variant_luke(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_LUKE;
    }
}

static void CC_variant_padme(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->variant = CHARVARIANT_PADME;
    }
}

static void CC_jump_speed_double(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->double_jump_speed = fvalue;
    }
}

static void CC_blobshadow_size(int value, float fvalue) {
    if (g_unk00660c78 && fvalue > 0.0f) {
        g_unk00660c9c->shadow_radius = fvalue;
    }
}

static void CC_blobshadow_alpha(int value, float fvalue) {
    if (g_unk00660c78) {
        if (value > 255) {
            value = 255;
        } else if (value < 0) {
            value = 0;
        }
        g_unk00660c9c->blob_shadow_alpha = value;
    }
}

static void CC_hover_height(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->hover_height = fvalue;
    }
}

static void CC_hover_time(int value, float fvalue) {
    if (g_unk00660c78) {
        if (fvalue < 0.0f) {
            fvalue = 0.0f;
        }
        g_unk00660c9c->jump_hold_duration = fvalue;
    }
}

static void CC_maxheadturn(int value, float fvalue) {
    if (g_unk00660c78) {
        fvalue *= 3.1415927f;
        g_unk00660c9c->head_yaw_limit = fvalue / 180.0f;
    }
}

static void CC_maxheadtilt(int value, float fvalue) {
    if (g_unk00660c78) {
        fvalue *= 3.1415927f;
        g_unk00660c9c->head_pitch_limit = fvalue / 180.0f;
    }
}

static void CC_headrotrate(int value, float fvalue) {
    if (g_unk00660c78) {
        fvalue *= 3.1415927f;
        g_unk00660c9c->head_turn_rate = fvalue / 180.0f;
    }
}

static void CC_cloak_up_angle(int value, float fvalue) {
    if (g_unk00660c78) {
        fvalue *= 3.1415927f;
        g_unk00660c9c->lean_max = fvalue / 180.0f;
    }
}

static void CC_cloak_down_angle(int value, float fvalue) {
    if (g_unk00660c78) {
        fvalue *= 3.1415927f;
        g_unk00660c9c->lean_min = fvalue / 180.0f;
    }
}

static void CC_viewrange(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->viewdistance = fvalue;
    }
}

static void CC_heardistance(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->heardistance = fvalue;
    }
}

static void CC_max_viewheight(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->maxviewheight = fvalue;
    }
}

static void CC_min_viewheight(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->minviewheight = fvalue;
    }
}

static void CC_mediumres_swapdist(int value, float fvalue) {
    g_unk00660c9c->layer_distance_medium = NuFabs(fvalue);
}

static void CC_lowres_swapdist(int value, float fvalue) {
    g_unk00660c9c->layer_distance_low = NuFabs(fvalue);
}

static void CC_coin_value(int value, float fvalue) {
    if (g_unk00660c78) {
        if (value > 10000) {
            value = 10000;
        } else if (value < 0) {
            value = 0;
        }
        g_unk00660c9c->coin_value = value - value % 10;
    }
}

static void CC_shop_cost(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->shop_cost = value;
    }
}

void CC_sfx(char *text, i16 *sfx) {
    char name[32];

    if (*text == '"' && ExtractConfigString(text + 1, name, 31, 0, 0, 0) > 0) {
        *sfx = GetSfxId(name);
    }
}

static void CC_sfx_die(int value, float fvalue) {
    if (g_unk00660c78) {
        CC_sfx((char *)value, &g_unk00660c9c->sfx_die);
    }
}

static void CC_sfx_hurt(int value, float fvalue) {
    if (g_unk00660c78) {
        CC_sfx((char *)value, &g_unk00660c9c->sfx_hurt);
    }
}

static void CC_sfx_engine(int value, float fvalue) {
    if (g_unk00660c78) {
        CC_sfx((char *)value, &g_unk00660c9c->sfx_engine);
    }
}

static void CC_sfx_shoot(int value, float fvalue) {
    if (g_unk00660c78) {
        CC_sfx((char *)value, &g_unk00660c9c->sfx_shoot);
    }
}

static void CC_sfx_footstep(int value, float fvalue) {
    if (g_unk00660c78) {
        CC_sfx((char *)value, &g_unk00660c9c->sfx_footstep);
    }
}

static void CC_banking(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->flags |= CHARACTER_GAME_BANKING;
    }
}

static void CC_choke(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->flags |= CHARACTER_GAME_CHOKE;
    }
}

static void CC_lightning(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->flags |= CHARACTER_GAME_LIGHTNING;
    }
}

static void CC_resist_zap(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->flags |= CHARACTER_GAME_RESIST_ZAP;
    }
}

static void CC_has_no_turn(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->flags |= CHARACTER_GAME_HAS_NO_TURN;
    }
}

static void CC_ghost(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->flags |= CHARACTER_GAME_GHOST;
    }
}

static void CC_speed_up_time(int value, float fvalue) {
    if (g_unk00660c78 && fvalue > 0.0f) {
        g_unk00660c9c->speed_up_time = fvalue;
    }
}

static void CC_slow_down_time(int value, float fvalue) {
    if (g_unk00660c78 && fvalue > 0.0f) {
        g_unk00660c9c->slow_down_time = fvalue;
    }
}

static void CC_jump_move_speed_scale(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->jump_move_speed_scale = fvalue;
    }
}

static void CC_loop_height(int value, float fvalue) {
    if (g_unk00660c78) {
        g_unk00660c9c->loop_height = NuFabs(fvalue);
    }
}

static CONFIGENTRY g_unk0063c2f8[] = {
    {"mass=", CC_mass, CONFIG_FLOAT},
    {"radius=", CC_radius, CONFIG_FLOAT},
    {"miny=", CC_miny, CONFIG_FLOAT},
    {"maxy=", CC_maxy, CONFIG_FLOAT},
    {"scale=", CC_scale, CONFIG_FLOAT},
    {"collision_locator=", CC_collision_locator, CONFIG_INT},
    {"weapon_locator=", CC_weapon_locator_1, CONFIG_INT},
    {"weapon_locator_1=", CC_weapon_locator_1, CONFIG_INT},
    {"weapon_locator_2=", CC_weapon_locator_2, CONFIG_INT},
    {"weapon_locator_3=", CC_weapon_locator_3, CONFIG_INT},
    {"weapon_locator_4=", CC_weapon_locator_4, CONFIG_INT},
    {"weapon_shoot_locator=", CC_weapon_shoot_locator_1, CONFIG_INT},
    {"weapon_shoot_locator_1=", CC_weapon_shoot_locator_1, CONFIG_INT},
    {"weapon_shoot_locator_2=", CC_weapon_shoot_locator_2, CONFIG_INT},
    {"weapon_shoot_locator_3=", CC_weapon_shoot_locator_3, CONFIG_INT},
    {"weapon_shoot_locator_4=", CC_weapon_shoot_locator_4, CONFIG_INT},
    {"shield_locator=", CC_shield_locator, CONFIG_INT},
    {"throw_locator=", CC_throw_locator, CONFIG_INT},
    {"ride_locator=", CC_ride_locator, CONFIG_INT},
    {"poo_locator=", CC_poo_locator, CONFIG_INT},
    {"shield_hit_points=", CC_shield_hit_points, CONFIG_INT},
    {"head_locator=", CC_head_locator, CONFIG_INT},
    {"head_joint=", CC_head_joint, CONFIG_INT},
    {"cloak_joint=", CC_cloak_joint, CONFIG_INT},
    {"cloak_joint2=", CC_cloak_joint2, CONFIG_INT},
    {"stop_speed=", CC_stop_speed, CONFIG_FLOAT},
    {"idle_speed=", CC_idle_speed, CONFIG_FLOAT},
    {"tiptoe_speed=", CC_tiptoe_speed, CONFIG_FLOAT},
    {"walk_speed=", CC_walk_speed, CONFIG_FLOAT},
    {"run_speed=", CC_run_speed, CONFIG_FLOAT},
    {"backwards_factor=", CC_backwards_factor, CONFIG_FLOAT},
    {"air_gravity=", CC_air_gravity, CONFIG_FLOAT},
    {"lunge_gravity=", CC_lunge_gravity, CONFIG_FLOAT},
    {"slam_gravity=", CC_slam_gravity, CONFIG_FLOAT},
    {"jump_speed=", CC_jump_speed, CONFIG_FLOAT},
    {"jump_2_speed=", CC_jump_2_speed, CONFIG_FLOAT},
    {"acceleration=", CC_acceleration, CONFIG_FLOAT},
    {"bsa_default=on", CC_bsa_default_on, CONFIG_NONE},
    {"bsa_default=off", CC_bsa_default_off, CONFIG_NONE},
    {"streak=red", CC_streak_red, CONFIG_NONE},
    {"streak=green", CC_streak_green, CONFIG_NONE},
    {"streak=blue", CC_streak_blue, CONFIG_NONE},
    {"streak=purple", CC_streak_purple, CONFIG_NONE},
    {"hit_points=", CC_hit_points, CONFIG_INT},
    {"lunge_speed=", CC_lunge_speed, CONFIG_FLOAT},
    {"lunge_jumpspeed=", CC_lunge_jumpspeed, CONFIG_FLOAT},
    {"slam_jumpspeed=", CC_slam_jumpspeed, CONFIG_FLOAT},
    {"rocket_locator=", CC_rocket_locator, CONFIG_INT},
    {"baddie", CC_baddie, CONFIG_NONE},
    {"jedi", CC_jedi, CONFIG_NONE},
    {"droid", CC_droid, CONFIG_NONE},
    {"protocol", CC_protocol, CONFIG_NONE},
    {"astromech", CC_astromech, CONFIG_NONE},
    {"bounty_hunter", CC_bounty_hunter, CONFIG_NONE},
    {"blaster", CC_blaster, CONFIG_NONE},
    {"teleport", CC_teleport, CONFIG_NONE},
    {"zipup", CC_zipup, CONFIG_NONE},
    {"untargetable", CC_untargetable, CONFIG_NONE},
    {"orientate", CC_orientate, CONFIG_NONE},
    {"neutral", CC_neutral, CONFIG_NONE},
    {"complex_shadow", CC_complex_shadow, CONFIG_NONE},
    {"can_open_doors", CC_can_open_doors, CONFIG_NONE},
    {"no_kill_parts", CC_no_kill_parts, CONFIG_NONE},
    {"can_shoot_offscreen", CC_can_shoot_offscreen, CONFIG_NONE},
    {"can_fire", CC_can_fire, CONFIG_NONE},
    {"minikit", CC_minikit, CONFIG_NONE},
    {"respawn", CC_respawn, CONFIG_NONE},
    {"vehicle", CC_vehicle, CONFIG_NONE},
    {"only_active_when_taken_over", CC_only_active_when_taken_over, CONFIG_NONE},
    {"beast", CC_beast, CONFIG_NONE},
    {"dontpush", CC_dontpush, CONFIG_NONE},
    {"dont_move_out_of_way", CC_dont_move_out_of_way, CONFIG_NONE},
    {"dontmove", CC_dontmove, CONFIG_NONE},
    {"jetpack", CC_jetpack, CONFIG_NONE},
    {"non_stick", CC_non_stick, CONFIG_NONE},
    {"jump_speed_double=", CC_jump_speed_double, CONFIG_FLOAT},
    {"blobshadow_size=", CC_blobshadow_size, CONFIG_FLOAT},
    {"blobshadow_alpha=", CC_blobshadow_alpha, CONFIG_INT},
    {"hover_height=", CC_hover_height, CONFIG_FLOAT},
    {"hover_time=", CC_hover_time, CONFIG_FLOAT},
    {"coin_value=", CC_coin_value, CONFIG_INT},
    {"shop_cost=", CC_shop_cost, CONFIG_INT},
    {"maxheadturn=", CC_maxheadturn, CONFIG_FLOAT},
    {"maxheadtilt=", CC_maxheadtilt, CONFIG_FLOAT},
    {"headrotrate=", CC_headrotrate, CONFIG_FLOAT},
    {"oldheadmovement", CC_oldheadmovement, CONFIG_NONE},
    {"cannotbigjump", CC_cannotbigjump, CONFIG_NONE},
    {"no_offpath_teleport", CC_no_offpath_teleport, CONFIG_NONE},
    {"variant=stormtrooper", CC_variant_stormtrooper, CONFIG_NONE},
    {"variant=fett", CC_variant_fett, CONFIG_NONE},
    {"variant=macewindu", CC_variant_macewindu, CONFIG_NONE},
    {"variant=battledroid", CC_variant_battledroid, CONFIG_NONE},
    {"variant=wookiee", CC_variant_wookiee, CONFIG_NONE},
    {"variant=obiwankenobi", CC_variant_obiwankenobi, CONFIG_NONE},
    {"variant=leia", CC_variant_leia, CONFIG_NONE},
    {"variant=clone", CC_variant_clone, CONFIG_NONE},
    {"variant=rebel", CC_variant_rebel, CONFIG_NONE},
    {"variant=tie", CC_variant_tie, CONFIG_NONE},
    {"variant=lando", CC_variant_lando, CONFIG_NONE},
    {"variant=weirdo", CC_variant_weirdo, CONFIG_NONE},
    {"variant=luke", CC_variant_luke, CONFIG_NONE},
    {"variant=padme", CC_variant_padme, CONFIG_NONE},
    {"cloak_up_angle=", CC_cloak_up_angle, CONFIG_FLOAT},
    {"cloak_down_angle=", CC_cloak_down_angle, CONFIG_FLOAT},
    {"viewrange=", CC_viewrange, CONFIG_FLOAT},
    {"heardistance=", CC_heardistance, CONFIG_FLOAT},
    {"max_viewheight=", CC_max_viewheight, CONFIG_FLOAT},
    {"min_viewheight=", CC_min_viewheight, CONFIG_FLOAT},
    {"mediumres_swapdist=", CC_mediumres_swapdist, CONFIG_FLOAT},
    {"lowres_swapdist=", CC_lowres_swapdist, CONFIG_FLOAT},
    {"thingy_locator=", CC_thingy_locator, CONFIG_INT},
    {"helmet_locator=", CC_helmet_locator, CONFIG_INT},
    {"hair_layer=", CC_hair_layer, CONFIG_INT},
    {"turn_rate=", CC_turn_rate, CONFIG_FLOAT},
    {"turn_rate_2=", CC_turn_rate_2, CONFIG_FLOAT},
    {"sfx_die=", CC_sfx_die, CONFIG_TEXT},
    {"sfx_hurt=", CC_sfx_hurt, CONFIG_TEXT},
    {"sfx_engine=", CC_sfx_engine, CONFIG_TEXT},
    {"sfx_shoot=", CC_sfx_shoot, CONFIG_TEXT},
    {"sfx_footstep=", CC_sfx_footstep, CONFIG_TEXT},
    {"banking", CC_banking, CONFIG_NONE},
    {"choke", CC_choke, CONFIG_NONE},
    {"lightning", CC_lightning, CONFIG_NONE},
    {"resist_zap", CC_resist_zap, CONFIG_NONE},
    {"ghost", CC_ghost, CONFIG_NONE},
    {"has_no_turn", CC_has_no_turn, CONFIG_NONE},
    {"speed_up_time=", CC_speed_up_time, CONFIG_FLOAT},
    {"slow_down_time=", CC_slow_down_time, CONFIG_FLOAT},
    {"jump_move_speed_scale=", CC_jump_move_speed_scale, CONFIG_FLOAT},
    {"loop_height=", CC_loop_height, CONFIG_FLOAT},
    {"no_tiptoe", CC_no_tiptoe, CONFIG_NONE},
    {"already_got_hat", CC_already_got_hat, CONFIG_NONE},
    {"not_got_hat", CC_not_got_hat, CONFIG_NONE},
    {"punch_weapon_out", CC_punch_weapon_out, CONFIG_NONE},
    {"can_take_over", CC_can_take_over, CONFIG_NONE},
    {"turning_circle", CC_turning_circle, CONFIG_NONE},
    {"slide_orientation", CC_slide_orientation, CONFIG_NONE},
    {"can_drag_bombs", CC_can_drag_bombs, CONFIG_NONE},
    {"extra_toggle", CC_extra_toggle, CONFIG_NONE},
    {"can_flatten", CC_can_flatten, CONFIG_NONE},
    {NULL, NULL, CONFIG_NONE},
};
char *g_unk0063c994 = "txt_file=\"";
float g_unk0063c998[4] = {50.0f, 25.0f, 0.0f, 0.0f};
int g_unk0063c9a8[4] = {4, 2, 0, 0};
extern "C" {
    int g_unk0063c9b8 = 1;
}

/* Stand-ins for the config readers below, which are not written yet. */
extern "C" void Unk_InlineUser_0040f3d0(char *text, int value, float fvalue) {
    if (GetSettingI(text, "farclip=", &value)) {
        FUN_0040eee0(value);
    }
    if (GetSettingF(text, "nearclip=", &fvalue)) {
        FUN_0040ef10(fvalue);
    }
    if (GetSettingI(text, "farclip_pc=", &value)) {
        FUN_0040eee0(value);
    }
    if (GetSettingF(text, "nearclip_pc=", &fvalue)) {
        FUN_0040ef10(fvalue);
    }
}

static void FUN_00411c30(char *text, CHARACTERANIM_CONFIG *anim, int character_id, CHARACTER_EFFECT_CONFIG *effects, int *count) {
    char key[32];
    char name[32];
    char start[32];
    char end[32];

    union {
        int values[32];
        char c[128];
    };

    CHARACTER_EFFECT_CONFIG *effect;
    char *section;
    char *next;
    char *section_end;
    char *body;
    char *pos;
    float fvalue;
    int value;
    int found;
    char saved;

    NuStrCpy(start, "effect_start");
    NuStrCpy(end, "effect_end");
    section = NuStrIStr(text, start);
    while (section != NULL && *count < 0x20) {
        body = section + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            effect = &effects[*count];
            effect->character_id = character_id;
            effect->debris_id = -1;
            effect->action_id = anim->action_id;
            effect->frame[0] = 1.0f;
            effect->frame[1] = 1.0f;
            effect->flags = 0;
            effect->locators = 0;
            effect->random = 0;
            effect->particle_count = 0;
            effect->rumble = 0.0f;
            effect->shake = 0.0f;
            effect->judder = 0.0f;
            effect->sound_id = -1;
            effect->surfaces = 0xffff;
            effect->minimum = 0.0f;
            effect->maximum = 0.0f;
            effect->bits_on = 0;
            effect->bits_off = 0;
            NuStrCpy(key, "deb_name=\"");
            pos = NuStrIStr(body, key);
            if (pos != NULL) {
                value = ExtractConfigString(pos + NuStrLen(key), name, 15, 1, 0, 0);
                if (value > 0) {
                    if (perm_debrissys != NULL) {
                        effect->debris_id = FindGameDebris(perm_debrissys, name);
                    } else {
                        effect->debris_id = -1;
                    }
                }
            }
            if (NuStrIStr(body, "condition=on_ground")) {
                effect->flags |= CHAREFFECT_ON_GROUND;
            }
            if (NuStrIStr(body, "condition=under_water")) {
                effect->flags |= CHAREFFECT_UNDER_WATER;
            } else if (NuStrIStr(body, "condition=above_water")) {
                effect->flags |= CHAREFFECT_ABOVE_WATER;
            } else if (NuStrIStr(body, "condition=intersect_water")) {
                effect->flags |= CHAREFFECT_INTERSECT_WATER;
            }
            if (NuStrIStr(body, "in_only")) {
                effect->flags |= CHAREFFECT_IN_ONLY;
            } else if (NuStrIStr(body, "not_in")) {
                effect->flags |= CHAREFFECT_NOT_IN;
            }
            if (NuStrIStr(body, "player_only")) {
                effect->flags |= CHAREFFECT_PLAYER_ONLY;
            }
            if (GetSettingI(body, "num_particles=", &value) && value > 0) {
                effect->particle_count = value;
                effect->flags |= CHAREFFECT_PARTICLE_COUNT;
            }
            if (GetSettingF(body, "frame=", &fvalue) && fvalue > 1.0f) {
                effect->frame[0] = fvalue;
            }
            if (GetSettingF(body, "frame2=", &fvalue) && fvalue > 1.0f) {
                effect->frame[1] = fvalue;
            }
            if (GetSettingF(body, "random=", &fvalue)) {
                if (fvalue < 0.0f) {
                    fvalue = 0.0f;
                } else if (fvalue > 1.0f) {
                    fvalue = 1.0f;
                }
                effect->random = (int)(fvalue * 255.0f);
            }
            if (GetSettingF(body, "rumble=", &fvalue) && fvalue != 0.0f) {
                effect->rumble = NuFabs(fvalue);
                if (effect->rumble > 1.0f) {
                    effect->rumble = 1.0f;
                }
            }
            if (GetSettingF(body, "buzz=", &fvalue) && fvalue != 0.0f) {
                effect->shake = NuFabs(fvalue);
            }
            if (GetSettingF(body, "judder=", &fvalue) && fvalue != 0.0f) {
                effect->judder = fvalue;
            }
            if (NuStrIStr(body, "timing=constant")) {
                effect->flags |= CHAREFFECT_TIMING_CONSTANT;
            } else if (NuStrIStr(body, "timing=between")) {
                effect->flags |= CHAREFFECT_TIMING_BETWEEN;
            }
            if (GetSettingF(body, "particles_per_frame=", &fvalue) && fvalue > 0.0f) {
                effect->particle_rate = fvalue;
                effect->flags |= CHAREFFECT_PARTICLE_COUNT;
            }
            if (GetSettingF(body, "particles_per_second=", &fvalue) && fvalue > 0.0f) {
                effect->particle_rate = fvalue;
                effect->flags |= CHAREFFECT_PARTICLES_PER_SECOND | CHAREFFECT_PARTICLE_COUNT;
            }
            NuStrCpy(key, "locators=");
            pos = NuStrIStr(body, key);
            if (pos != NULL) {
                found = ExtractMultipleInts(pos + NuStrLen(key), values, 32);
                for (value = 0; value < found; value++) {
                    if (values[value] >= 0 && values[value] < 16) {
                        effect->locators |= 1 << values[value];
                    }
                }
            }
            NuStrCpy(key, "sfx=\"");
            pos = NuStrIStr(body, key);
            if (pos != NULL) {
                value = ExtractConfigString(pos + NuStrLen(key), name, 31, 1, 0, 0);
                if (value > 0) {
                    effect->sound_id = GetSfxId(name);
                    if (effect->sound_id != -1) {
                        if (!NuStrIStr(body, "sfx_2d")) {
                            effect->flags |= CHAREFFECT_SFX_3D;
                        }
                        if (GetSettingF(body, "volume=", &fvalue) && fvalue > 0.0f) {
                            effect->minimum = fvalue;
                            effect->flags |= CHAREFFECT_VOLUME;
                        }
                    }
                }
            }
            if (NuStrIStr(body, "surfaces=non_solid")) {
                effect->surfaces = ~g_unk0370fe44;
            }
            if (NuStrIStr(body, "at_ter_surface")) {
                effect->flags |= CHAREFFECT_AT_TER_SURFACE;
            } else if (NuStrIStr(body, "at_obj_bottom")) {
                effect->flags |= CHAREFFECT_AT_OBJ_BOTTOM;
            } else if (NuStrIStr(body, "at_locator_average")) {
                effect->flags |= CHAREFFECT_AT_LOCATOR_AVERAGE;
            } else if (NuStrIStr(body, "at_ter_layer")) {
                effect->flags |= CHAREFFECT_AT_TER_LAYER;
            }
            if (NuStrIStr(body, "min_mode=xz_speed")) {
                effect->flags |= CHAREFFECT_MIN_XZ_SPEED;
            } else if (NuStrIStr(body, "min_mode=xyz_speed")) {
                effect->flags |= CHAREFFECT_MIN_XYZ_SPEED;
            }
            if (NuStrIStr(body, "max_mode=xz_speed")) {
                effect->flags |= CHAREFFECT_MAX_XZ_SPEED;
            } else if (NuStrIStr(body, "max_mode=xyz_speed")) {
                effect->flags |= CHAREFFECT_MAX_XYZ_SPEED;
            }
            if (GetSettingF(body, "min_val=", &fvalue)) {
                effect->minimum = fvalue;
            }
            if (GetSettingF(body, "max_val=", &fvalue)) {
                effect->maximum = fvalue;
            }
            if (NuStrIStr(body, "at_obj_speed")) {
                effect->flags |= CHAREFFECT_AT_OBJ_SPEED;
            }
            if (NuStrIStr(body, "left_footprint")) {
                effect->flags |= CHAREFFECT_LEFT_FOOTPRINT;
            } else if (NuStrIStr(body, "right_footprint")) {
                effect->flags |= CHAREFFECT_RIGHT_FOOTPRINT;
            }
            if (NuStrIStr(body, "use_locator_matrix")) {
                effect->flags |= CHAREFFECT_USE_LOCATOR_MATRIX;
            }
            NuStrCpy(key, "bits_on=");
            pos = NuStrIStr(body, key);
            if (pos != NULL) {
                found = ExtractMultipleInts(pos + NuStrLen(key), values, 8);
                for (value = 0; value < found; value++) {
                    if (values[value] >= 0 && values[value] < 8) {
                        effect->bits_on |= 1 << values[value];
                    }
                }
            }
            NuStrCpy(key, "bits_off=");
            pos = NuStrIStr(body, key);
            if (pos != NULL) {
                found = ExtractMultipleInts(pos + NuStrLen(key), values, 8);
                for (value = 0; value < found; value++) {
                    if (values[value] >= 0 && values[value] < 8) {
                        effect->bits_off |= 1 << values[value];
                    }
                }
            }
            *section_end = saved;
            (*count)++;
            section = section_end + NuStrLen(end);
        } else {
            section += NuStrLen(start);
        }
        section = NuStrIStr(section, start);
    }
}

static int ConfigureModelLayers(char *text, char *key, unsigned int *mask) {
    int values[16];
    char *pos;
    int count;
    int i;

    pos = NuStrIStr(text, key);
    if (pos != NULL) {
        count = ExtractMultipleInts(pos + NuStrLen(key), values, 8);
        if (count > 0) {
            *mask = 0;
            for (i = 0; i < count; i++) {
                if (values[i] >= 0 && values[i] <= 31) {
                    *mask |= 1 << values[i];
                }
            }
            return 1;
        }
    }
    return 0;
}

/* Reads the name of the file that a config file is replaced by: 0 none, 1 nothing else in the file, 2 more follows. */
extern "C" int RedirectTextFile(char *text, char *dest, int max) {
    char *found;
    char *pos;
    int length;

    found = NuStrIStr(text, g_unk0063c994);
    if (found != NULL) {
        length = ExtractConfigString(found + NuStrLen(g_unk0063c994), dest, max, 0, 0, 0);
        if (length > 0) {
            pos = found;
            while (pos > text) {
                pos--;
                if (*pos != ' ') {
                    return 2;
                }
            }
            for (pos = found + NuStrLen(g_unk0063c994) + length + 1; *pos != '\0'; pos++) {
                if (*pos != ' ') {
                    return 2;
                }
            }
            return 1;
        }
    }
    return 0;
}

static int ReDirectDirectoryHack(int id, char *path) {
    switch (id) {
        case 0x4a:
            NuStrCpy(path, "chars\\padme\\");
            return 1;
        case 0x57:
            NuStrCpy(path, "chars\\clone\\");
            return 1;
    }
    return 0;
}

static __inline float CharConfigDivide(float value, float divisor) {
    if (value != 0.0f && divisor != 0.0f) {
        return value / divisor;
    }
    return 0.0f;
}

extern "C" int ConfigureCharacter(int id, char *dir, char *file, VARIPTR *buffer, VARIPTR *buffer_end, int read_effects, char *data,
                                  int data_size, int redirect) {
    char key[64];
    char start[32];
    char name[64];
    char end[32];
    char path[128];
    char action[64];
    char names[128][48];
    CHARACTER_EFFECT_CONFIG effects[33];
    int values[32];
    float fvalues[2];
    CHARACTERDATA *cdata;
    CHARACTERANIM_CONFIG *anim;
    CONFIGENTRY *entry;
    ACTIONALIAS *alias;
    NUFPAR *parser;
    char *text;
    char *pos;
    char *next;
    char file_data[0x8000];
    char *section_end;
    char *body;
    float fvalue;
    float time;
    int value;
    int reload;
    int size;
    int effect_count;
    int anim_count;
    int built;
    int in_anim;
    int length;
    int count;
    int i;
    int done;
    char saved;
    char section_saved;
    int redirected = 0;

    cdata = &apicharsys->char_data[id];
    memset(effects, 0, sizeof(effects));
    reload = (cdata->model_flags & 1) && g_unk00660d10 == 0;
    g_unk00660c78 = cdata->game_character != &g_unk0063c9d0;
    g_unk00660c98 = 0;
    g_unk00660c84 = NULL;
    g_unk00660c9c = NULL;
    if (data != NULL) {
        text = data;
        size = data_size;
    } else if (dir != NULL) {
        NuStrCpy(path, dir);
        NuStrCat(path, file);
        text = file_data;
        size = NuFileLoadBuffer(path, text, 0x8000);
        if (size > 0) {
            file_data[size] = '\0';
            if (redirect) {
                redirected = RedirectTextFile(file_data, name, 63);
                if (redirected) {
                    if (!ReDirectDirectoryHack(id, path)) {
                        NuStrCpy(path, dir);
                    }
                    NuStrCat(path, name);
                    NuStrCat(path, ".txt");
                    size = NuFileLoadBuffer(path, file_data, 0x8000);
                    if (size > 0) {
                        file_data[size] = '\0';
                    } else {
                        redirected = 0;
                    }
                }
            }
            if (size > 0) {
                size = StripComments(file_data, file_data);
            }
        }
    } else {
        size = 0;
    }
    if (size != 0) {
        g_unk00660c84 = cdata;
        g_unk00660c9c = cdata->game_character;
        saved = text[size];
        text[size] = '\0';
        effect_count = 0;
        if (!reload) {
            char *section;
            int j;
            if (g_unk00660d10 == 0) {
                g_unk00660c9c->flags = 0;
            }
            g_unk00660c94 = 0;
            g_unk00660c80 = 0;
            g_unk00660c90 = 0;
            g_unk00660c8c = 0;
            g_unk00660c88 = 0;
            parser = NuFParCreateMem("parse", text, 0xffff);
            if (parser != NULL) {
                in_anim = 0;
                while (NuFParGetLine(parser)) {
                    NuFParGetWord(parser);
                    if (parser->wbuff[0] == '\0') {
                        continue;
                    }
                    if (in_anim) {
                        if (NuStrIStr(parser->wbuff, "anim_end")) {
                            in_anim = 0;
                        }
                    } else if (NuStrIStr(parser->wbuff, "anim_start")) {
                        in_anim = 1;
                    } else {
                        parser->wbuff[0] = NuToLower(parser->wbuff[0]);
                        if (parser->wbuff[0] >= 'a' && parser->wbuff[0] <= 'z') {
                            entry = g_unk00660ca0[parser->wbuff[0] - 'a'];
                            if (entry != NULL) {
                                while (entry->name != NULL && entry->name[0] == parser->wbuff[0]) {
                                    pos = NuStrIStr(parser->lbuff, entry->name);
                                    if (pos != NULL && (entry->func != CC_blaster || FUN_0040ec70(entry->name, pos, text))) {
                                        pos += NuStrLen(entry->name);
                                        if (entry->type & CONFIG_TEXT) {
                                            entry->func((int)pos, 0.0f);
                                        } else if (entry->type & CONFIG_INT) {
                                            if (IntFromString(pos, &value)) {
                                                entry->func(value, 0.0f);
                                            }
                                        } else if (entry->type & CONFIG_FLOAT) {
                                            if (FloatFromString(pos, &fvalue)) {
                                                entry->func(0, fvalue);
                                            }
                                        } else {
                                            entry->func(0, 0.0f);
                                        }
                                    }
                                    entry++;
                                }
                            }
                        }
                    }
                }
                NuFParDestroy(parser);
            }
            if (g_unk00660c94) {
                if (!g_unk00660c80) {
                    g_unk00660c9c->lunge_gravity = g_unk00660c9c->gravity;
                }
                if (!g_unk00660c90) {
                    g_unk00660c9c->slam_gravity = g_unk00660c9c->gravity;
                }
            }
            if (g_unk00660c8c && !g_unk00660c88) {
                g_unk00660c9c->turn_rate_2 = g_unk00660c9c->turn_rate;
            }
            if (g_unk00660c9c->variant == 6 || g_unk00660c9c->variant == 13 || id == 0x4f || id == 0x50) {
                g_unk00660c9c->flags |= 0x20000;
            }
            j = 0;
            pos = text;
            NuStrCpy(key, "sfx_misc=\"");
            length = NuStrLen(key);
            while (j < 6) {
                pos = NuStrIStr(pos, key);
                if (pos == NULL) {
                    break;
                }
                if (j == 0) {
                    g_unk00660c9c->sfx_misc[0] = -1;
                }
                next = pos + length;
                i = ExtractConfigString(next, name, 63, 0, 0, 0);
                if (i > 0) {
                    g_unk00660c9c->sfx_misc[j] = GetSfxId(name);
                    if (g_unk00660c9c->sfx_misc[j] != -1) {
                        j++;
                    }
                    pos += length + i + 1;
                } else {
                    pos = next;
                }
            }
            if (j == 0) {
                g_unk00660c9c->sfx_misc[0] = -1;
            }
            if (ConfigureModelLayers(text, "layers_special=", &g_unk00660c9c->layer_mask_special)) {
                g_unk00660c9c->layer_mask = g_unk00660c9c->layer_mask_medium = g_unk00660c9c->layer_mask_low =
                    g_unk00660c9c->layer_mask_dead = g_unk00660c9c->layer_mask_special;
            }
            if (ConfigureModelLayers(text, "layers_high=", &g_unk00660c9c->layer_mask)) {
                g_unk00660c9c->layer_mask_medium = g_unk00660c9c->layer_mask_low = g_unk00660c9c->layer_mask;
            }
            if (ConfigureModelLayers(text, "layers_medium=", &g_unk00660c9c->layer_mask_medium)) {
                g_unk00660c9c->layer_mask_low = g_unk00660c9c->layer_mask_medium;
            }
            ConfigureModelLayers(text, "layers_low=", &g_unk00660c9c->layer_mask_low);
            ConfigureModelLayers(text, "layers_dead=", &g_unk00660c9c->layer_mask_dead);
            if (g_unk00660c84->model_flags & 0x2000) {
                i = 0;
                while (i < 4) {
                    g_unk00660c9c->ai_update_distances[i] = g_unk0063c998[i];
                    g_unk00660c9c->ai_update_intervals[i] = g_unk0063c9a8[i];
                    i++;
                }
            }
            for (i = 0; i < 4; i++) {
                sprintf(key, "timebaseupdate%d=", i + 1);
                pos = NuStrIStr(text, key);
                if (pos != NULL && ExtractMultipleFloats(pos + NuStrLen(key), fvalues, 2) == 2) {
                    if (i == 0) {
                        memset(g_unk00660c9c->ai_update_distances, 0, sizeof(g_unk00660c9c->ai_update_distances));
                        memset(g_unk00660c9c->ai_update_intervals, 0, sizeof(g_unk00660c9c->ai_update_intervals));
                    }
                    g_unk00660c9c->ai_update_distances[i] = fvalues[0];
                    g_unk00660c9c->ai_update_intervals[i] = (int)fvalues[1];
                } else {
                    break;
                }
            }
            NuStrCpy(key, "shadow_locators=");
            pos = NuStrIStr(text, key);
            if (pos != NULL) {
                count = ExtractMultipleInts(pos + NuStrLen(key), values, 5);
                if (count > 0) {
                    g_unk00660c9c->shadow_locators = 0;
                    for (i = 0; i < count; i++) {
                        if (values[i] >= 0 && values[i] < 16) {
                            g_unk00660c9c->shadow_locators |= 1 << values[i];
                        }
                    }
                }
            }
            if (g_unk00660d10 == 0) {
                g_unk00660c9c->hand_locators[0] = -1;
                g_unk00660c9c->hand_locators[1] = -1;
            }
            NuStrCpy(key, "hand_locators=");
            pos = NuStrIStr(text, key);
            if (pos != NULL) {
                count = ExtractMultipleInts(pos + NuStrLen(key), values, 2);
                if (count > 0) {
                    int hand = 0;
                    for (i = 0; i < count; i++) {
                        if (values[i] >= 0 && values[i] < 16) {
                            g_unk00660c9c->hand_locators[hand] = values[i];
                            hand++;
                        }
                    }
                }
            }
            if (g_unk00660d10 == 0) {
                g_unk00660c9c->thrust_locators = 0;
            }
            NuStrCpy(key, "thrust_locators=");
            pos = NuStrIStr(text, key);
            if (pos != NULL) {
                count = ExtractMultipleInts(pos + NuStrLen(key), values, 4);
                if (count > 0) {
                    for (i = 0; i < count; i++) {
                        if (values[i] >= 0 && values[i] < 16) {
                            g_unk00660c9c->thrust_locators |= 1 << values[i];
                        }
                    }
                }
            }
            if (g_unk00660c78) {
                for (i = 0; i < 4; i++) {
                    sprintf(key, "streak_%i_locators=", i + 1);
                    pos = NuStrIStr(text, key);
                    if (pos == NULL && i == 0) {
                        NuStrCpy(key, "streak_locators=");
                        pos = NuStrIStr(text, key);
                    }
                    if (pos != NULL && ExtractMultipleInts(pos + NuStrLen(key), values, 2) == 2) {
                        if (values[0] >= 0 && values[0] < 16) {
                            g_unk00660c9c->streak_joints[i][0] = values[0];
                        }
                        if (values[1] >= 0 && values[1] < 16) {
                            g_unk00660c9c->streak_joints[i][1] = values[1];
                        }
                    }
                }
            }
        }
        if (cdata->animations == NULL && buffer != NULL) {
            buffer->intaddr = (buffer->intaddr + 3) & ~3;
            cdata->animations = (CHARACTERANIM_CONFIG *)buffer->voidptr;
            built = 1;
        } else {
            built = 0;
        }
        anim_count = 0;
        if (cdata->animations != NULL) {
            char *section;
            int j;
            NuStrCpy(start, "anim_start=\"");
            NuStrCpy(end, "anim_end");
            value = 0;
            section = NuStrIStr(text, start);
            while (section != NULL) {
                body = section + NuStrLen(start);
                next = NuStrIStr(body, start);
                section_end = NuStrIStr(body, end);
                done = 0;
                if (section_end != NULL && (next == NULL || next >= section_end)) {
                    i = ExtractConfigString(body, name, 47, 0, 0, 0);
                    if (i > 0 && body[i] == '"') {
                        body += i + 1;
                        section_saved = *section_end;
                        *section_end = '\0';
                        if (built) {
                            anim = &cdata->animations[anim_count];
                            anim->action_id = -1;
                            NuStrCpy(key, "action=\"");
                            pos = NuStrIStr(body, key);
                            if (pos != NULL && ExtractConfigString(pos + NuStrLen(key), action, 31, 1, 0, 0) > 0) {
                                j = 0;
                                while (j < 142 && anim->action_id == -1) {
                                    if (NuStrICmp(g_unk0064cfd0[j], action) == 0) {
                                        anim->action_id = j;
                                    } else {
                                        j++;
                                    }
                                }
                                if (anim->action_id == -1) {
                                    alias = g_unk0064d208;
                                    while (anim->action_id == -1) {
                                        if (alias->name == NULL) {
                                            break;
                                        }
                                        if (NuStrICmp(alias->name, action) == 0) {
                                            anim->action_id = alias->action_id;
                                        } else {
                                            alias++;
                                        }
                                    }
                                }
                                if (anim->action_id != -1) {
                                    NuStrCpy(names[anim_count], name);
                                    anim->name = NULL;
                                    anim->flags = CHARANIM_CYCLE | CHARANIM_LOAD;
                                    anim->minimum_repetitions = 0;
                                    anim->maximum_repetitions = 0;
                                    anim->priority = 0;
                                    anim->blend_in_time = 0.2f;
                                    anim->blend_out_time = 0.2f;
                                    anim->playback_rate = 30.0f;
                                    anim->movement_speed = 0.0f;
                                    anim->movement_rate_cap = 0.0f;
                                    anim->action_speed = 0.0f;
                                    int frame = 0;
                                    while (frame < 4) {
                                        anim->event_frames[frame++] = 0.0f;
                                    }
                                    anim_count++;
                                    buffer->intaddr += sizeof(CHARACTERANIM_CONFIG);
                                } else {
                                    anim = NULL;
                                }
                            }
                        } else {
                            j = 0;
                            while (cdata->animations[j].name != NULL && NuStrICmp(cdata->animations[j].name, name) != 0) {
                                j++;
                            }
                            if (cdata->animations[j].name != NULL) {
                                anim = &cdata->animations[j];
                            } else {
                                anim = NULL;
                            }
                        }
                        if (anim != NULL) {
                            if (!reload) {
                                if (g_unk00660c98) {
                                    anim->flags |= CHARANIM_BSA;
                                } else {
                                    anim->flags &= ~CHARANIM_BSA;
                                }
                                if (NuStrIStr(body, "bsa=on")) {
                                    anim->flags |= CHARANIM_BSA;
                                }
                                if (NuStrIStr(body, "bsa=off")) {
                                    anim->flags |= CHARANIM_BSA;
                                    anim->flags ^= CHARANIM_BSA;
                                }
                                if (GetSettingF(body, "fpsec=", &fvalue)) {
                                    anim->playback_rate = fvalue;
                                }
                                if (GetSettingF(body, "blend_in=", &fvalue)) {
                                    anim->blend_in_time = NuFabs(fvalue);
                                }
                                if (GetSettingF(body, "blend_out=", &fvalue)) {
                                    anim->blend_out_time = NuFabs(fvalue);
                                }
                                /* "speed=" must not find the end of this word */
                                pos = NuStrIStr(body, "speedmul_speed=");
                                if (GetSettingF(body, "speedmul_speed=", &fvalue) && fvalue > 0.0f) {
                                    anim->movement_speed = fvalue;
                                }
                                if (pos != NULL) {
                                    pos[11] = 'x';
                                }
                                if (GetSettingF(body, "speedmul_maxfps=", &fvalue)) {
                                    anim->movement_rate_cap = fvalue;
                                }
                                if (NuStrIStr(body, "cycle=on")) {
                                    anim->flags |= CHARANIM_CYCLE;
                                }
                                if (NuStrIStr(body, "cycle=off")) {
                                    anim->flags |= CHARANIM_CYCLE;
                                    anim->flags ^= CHARANIM_CYCLE;
                                }
                                if (NuStrIStr(body, "type=normal")) {
                                    anim->flags |= CHARANIM_IDLE;
                                    anim->flags ^= CHARANIM_IDLE;
                                } else if (NuStrIStr(body, "type=idle")) {
                                    anim->flags |= CHARANIM_IDLE;
                                } else if (NuStrIStr(body, "translate")) {
                                    anim->flags |= CHARANIM_TRANSLATE;
                                }
                                if (NuStrIStr(body, "can_play_backwards")) {
                                    anim->flags |= CHARANIM_CAN_PLAY_BACKWARDS;
                                }
                                if (NuStrIStr(body, "footsteps")) {
                                    anim->flags |= CHARANIM_FOOTSTEPS;
                                }
                                if (GetSettingI(body, "minreps=", &i) && i > 0) {
                                    anim->minimum_repetitions = i;
                                }
                                if (GetSettingI(body, "maxreps=", &i) && i > 0) {
                                    anim->maximum_repetitions = i;
                                }
                                if (NuStrIStr(body, "no_headturn") || NuStrIStr(body, "headturn_off")) {
                                    anim->flags |= CHARANIM_NO_HEADTURN;
                                }
                                if (GetSettingF(body, "speed=", &fvalue)) {
                                    anim->action_speed = fvalue;
                                }
                                if (pos != NULL) {
                                    pos[11] = 'e';
                                }
                                if (GetSettingF(body, "frame=", &fvalue) &&
                                    !StringWithin(g_unk00660c7c, body, "effect_start", "effect_end")) {
                                    anim->event_frames[0] = fvalue;
                                } else if (GetSettingF(body, "frame1=", &fvalue) && fvalue >= 1.0f &&
                                           !StringWithin(g_unk00660c7c, body, "effect_start", "effect_end")) {
                                    anim->event_frames[0] = fvalue;
                                } else if (GetSettingF(body, "frame_hit=", &fvalue) && fvalue >= 1.0f &&
                                           !StringWithin(g_unk00660c7c, body, "effect_start", "effect_end")) {
                                    anim->event_frames[0] = fvalue;
                                }
                                if (GetSettingF(body, "frame2=", &fvalue) && fvalue >= 1.0f &&
                                    !StringWithin(g_unk00660c7c, body, "effect_start", "effect_end")) {
                                    anim->event_frames[1] = fvalue;
                                } else if (GetSettingF(body, "frame_end=", &fvalue) && fvalue >= 1.0f &&
                                           !StringWithin(g_unk00660c7c, body, "effect_start", "effect_end")) {
                                    anim->event_frames[1] = fvalue;
                                }
                                if (GetSettingF(body, "frame3=", &fvalue) && fvalue >= 1.0f &&
                                    !StringWithin(g_unk00660c7c, body, "effect_start", "effect_end")) {
                                    anim->event_frames[2] = fvalue;
                                }
                                if (GetSettingF(body, "frame4=", &fvalue) && fvalue >= 1.0f &&
                                    !StringWithin(g_unk00660c7c, body, "effect_start", "effect_end")) {
                                    anim->event_frames[3] = fvalue;
                                }
                                if (GetSettingF(body, "frame_stop=", &fvalue) && fvalue >= 1.0f &&
                                    !StringWithin(g_unk00660c7c, body, "effect_start", "effect_end")) {
                                    anim->stop_frame = fvalue;
                                }
                                if (GetSettingI(body, "priority=", &i)) {
                                    if (i > 255) {
                                        i = 255;
                                    } else if (i < 0) {
                                        i = 0;
                                    }
                                    anim->priority = i;
                                }
                                if (NuStrIStr(body, "gun_off")) {
                                    anim->flags |= CHARANIM_GUN_OFF;
                                }
                                if (NuStrIStr(body, "gun_on")) {
                                    anim->flags |= CHARANIM_GUN_ON;
                                }
                            }
                            if (read_effects && built && effect_count < 0x20) {
                                FUN_00411c30(body, anim, id, effects, &effect_count);
                            }
                            *section_end = section_saved;
                            value++;
                            section = section_end + NuStrLen(end);
                            done = 1;
                        } else {
                            *section_end = section_saved;
                        }
                    }
                }
                if (!done) {
                    section += NuStrLen(start);
                }
                section = NuStrIStr(section, start);
            }
        }
        if (built) {
            int j;
            cdata->animations[anim_count++].name = NULL;
            buffer->voidptr = &cdata->animations[anim_count];
            for (j = 0; j < anim_count - 1; j++) {
                NuStrCpy(buffer->s8, names[j]);
                cdata->animations[j].name = buffer->s8;
                buffer->s8 += NuStrLen(cdata->animations[j].name) + 1;
            }
        }
        if (effect_count > 0 && buffer != NULL && buffer_end != NULL) {
            effects[effect_count].character_id = -1;
            effect_count++;
            buffer->intaddr = (buffer->intaddr + 3) & ~3;
            g_unk00660c84->effects = (CHARACTER_EFFECT_CONFIG *)buffer->voidptr;
            NuMemMove(g_unk00660c84->effects, effects, effect_count * sizeof(CHARACTER_EFFECT_CONFIG));
            buffer->intaddr += effect_count * sizeof(CHARACTER_EFFECT_CONFIG);
        }
        text[size] = saved;
    }
    if (g_unk00660c84 != NULL) {
        g_unk00660c84->model_flags |= 1;
    }
    if (!reload && g_unk00660c78 && g_unk00660c9c != NULL) {
        time = CharConfigDivide(-g_unk00660c9c->jump_speed, g_unk00660c9c->gravity);
        g_unk00660c9c->jump_duration = time + time;
        g_unk00660c9c->jump_height = (time * g_unk00660c9c->jump_speed) + (time * g_unk00660c9c->gravity * time * 0.5f);
        time = CharConfigDivide(-g_unk00660c9c->second_jump_speed, g_unk00660c9c->gravity);
        g_unk00660c9c->second_jump_duration = time + time;
        g_unk00660c9c->second_jump_height = (time * g_unk00660c9c->second_jump_speed) + (time * g_unk00660c9c->gravity * time * 0.5f);
    }
    g_unk00660d10 = 0;
    return redirected;
}

/* Sorts the keywords by their first letter and notes the first one of each letter. */
static void FUN_004143c0(void) {
    CONFIGENTRY *entry;
    CONFIGENTRY temp;
    int swapped;

    do {
        swapped = 0;
        for (entry = g_unk0063c2f8; entry[1].name != NULL; entry++) {
            if (entry[0].name[0] > entry[1].name[0]) {
                temp = entry[0];
                swapped = 1;
                entry[0] = entry[1];
                entry[1] = temp;
            }
        }
    } while (swapped);
    for (entry = g_unk0063c2f8; entry->name != NULL; entry++) {
        if (g_unk00660ca0[entry->name[0] - 'a'] == NULL) {
            g_unk00660ca0[entry->name[0] - 'a'] = entry;
        }
    }
}

extern "C" void ConfigureAllCharacters(int all) {
    char path[256];
    char file[256];
    char dir[256];
    char first_path[256];
    VARIPTR pak_buffer;
    char *data;
    void *pak;
    CHARACTERDATA *cdata;
    int item;
    int size;
    int length;
    int redirected;
    int i;
    char saved;

    if (all) {
        FUN_004143c0();
    }
    if (g_unk0063c9b8) {
        if (all) {
            pak_buffer.intaddr = g_unk0066a3fc.intaddr - 0x100000;
            pak = NuFilePakLoad("chars\\charstxt.fpk", &pak_buffer, g_unk0066a3fc, 4);
        } else {
            pak = NULL;
        }
    } else {
        pak = NULL;
    }
    cdata = CDataList;
    for (i = 0; i < CHARCOUNT; i++, cdata++) {
        if (!all && apicharsys->playermodelids[i] == -1) {
            continue;
        }
        NuStrCpy(path, "chars\\");
        NuStrCat(path, cdata->dir);
        NuStrCat(path, "\\");
        NuStrCpy(dir, path);
        NuStrCat(path, cdata->name);
        NuStrCat(path, ".txt");
        NuStrCpy(file, cdata->name);
        NuStrCat(file, ".txt");
        NuStrCpy(first_path, path);
        if (pak != NULL) {
            item = NuFilePakGetItem(pak, path);
            if (item == 0 || !NuFilePakGetItemInfo(pak, item, (void **)&data, &size) || size <= 0) {
                continue;
            }
            length = size;
            saved = data[length];
            data[length] = '\0';
            redirected = RedirectTextFile(data, file, 63);
            if (redirected) {
                data[length] = saved;
                NuStrCat(file, ".txt");
                if (!ReDirectDirectoryHack(i, path)) {
                    NuStrCpy(path, dir);
                }
                NuStrCat(path, file);
                item = NuFilePakGetItem(pak, path);
                if (item != 0 && NuFilePakGetItemInfo(pak, item, (void **)&data, &size) && size > 0) {
                    length = size;
                    saved = data[length];
                    data[length] = '\0';
                } else {
                    redirected = 0;
                }
            }
            size = StripComments(data, g_unk03724420);
            data[length] = saved;
            if (size > 0) {
                ConfigureCharacter(i, NULL, NULL, &g_unk0066a3dc, &g_unk0066a3e0, 1, g_unk03724420, size, 0);
            }
        } else if (all) {
            redirected = ConfigureCharacter(i, dir, file, &g_unk0066a3dc, &g_unk0066a3e0, 1, NULL, 0, 1);
        } else {
            redirected = ConfigureCharacter(i, dir, file, NULL, NULL, 0, NULL, 0, 1);
        }
        if (redirected == 2) {
            if (pak != NULL) {
                item = NuFilePakGetItem(pak, first_path);
                if (item != 0 && NuFilePakGetItemInfo(pak, item, (void **)&data, &size) && size > 0) {
                    length = size;
                    saved = data[length];
                    data[length] = '\0';
                    size = StripComments(data, g_unk03724420);
                    data[length] = saved;
                    if (size > 0) {
                        g_unk00660d10 = 1;
                        ConfigureCharacter(i, NULL, NULL, &g_unk0066a3dc, &g_unk0066a3e0, 0, g_unk03724420, size, 0);
                    }
                }
            } else {
                g_unk00660d10 = 1;
                if (all) {
                    ConfigureCharacter(i, dir, file, &g_unk0066a3dc, &g_unk0066a3e0, 1, NULL, 0, 0);
                } else {
                    ConfigureCharacter(i, dir, file, NULL, NULL, 0, NULL, 0, 0);
                }
            }
        }
    }
}

/* A blow up that others in the file can use. */
typedef struct BLOWUPTYPE {
    char name[16];         /* 0x000 */
    GIZFORCEBLOWUP blowup; /* 0x010 */
    int part_count;        /* 0x07c */
    NUHSPECIAL parts[32];  /* 0x080 */
} BLOWUPTYPE;

static BLOWUPTYPE *FUN_004148b0(BLOWUPTYPE *types, int count, char *name) {
    int i;

    for (i = 0; i < count; i++, types++) {
        if (NuStrICmp(name, types->name) == 0) {
            return types;
        }
    }
    return NULL;
}

static void FUN_004148f0(BLOWUPTYPE *type, char *name, GIZFORCEBLOWUP *blowup) {
    int i;

    NuStrCpy(type->name, name);
    type->blowup = *blowup;
    type->blowup.size = sizeof(GIZFORCEBLOWUP) - sizeof(GIZFORCEBLOWUPPART);
    type->blowup.effect_after[0] = '\0';
    type->blowup.effect_before[0] = '\0';
    type->blowup.part_count = 0;
    type->part_count = 0;
    for (i = 0; i < blowup->part_count; i++) {
        if (type->part_count < 32 && blowup->parts[i].flags == 0) {
            type->parts[type->part_count] = blowup->parts[i].special;
            type->part_count++;
        }
    }
}

extern "C" int ConfigureBlowUps(WORLDINFO *world, char *text) {
    char start[64];
    char end[64];
    char key[64];
    char option[64];
    char name[64];
    BLOWUPTYPE types[24];
    BLOWUPTYPE *type;
    GIZFORCEBLOWUP *blowup;
    char *body;
    char *cursor;
    char *next;
    char *section_end;
    char *pos;
    float fvalue;
    int type_count = 0;
    int obstacle;
    int length;
    int value;
    int i;
    char saved;

    if (text == NULL) {
        return 0;
    }
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    blowup = (GIZFORCEBLOWUP *)world->giz_buffer.voidptr;
    world->blowup_buffer = blowup;
    NuStrCpy(start, "blowup_start");
    NuStrCpy(end, "blowup_end");
    text = NuStrIStr(text, start);
    while (text != NULL) {
        body = text + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            for (value = 0; value < 3; value++) {
                blowup->debris[value] = -1;
            }
            blowup->part_effect = -1;
            blowup->size = sizeof(GIZFORCEBLOWUP) - sizeof(GIZFORCEBLOWUPPART);
            blowup->part_count = 0;
            blowup->effect_after[0] = '\0';
            blowup->effect_before[0] = '\0';
            blowup->spread = 0.0f;
            blowup->part_bounce = 0.75f;
            blowup->explosion_radius = 0.75f;
            blowup->sfx_id = -1;
            blowup->respawn_seconds = 0;
            blowup->respawn_debris = -1;
            blowup->flags = 0;
            blowup->part_speed = 1.0f;
            blowup->user_momentum = 0.0f;
            blowup->part_gravity = -5.0f;
            blowup->part_life = 0.0f;
            blowup->unknown_55 = 1;
            blowup->unknown_54 = 1;
            blowup->obstacle_index = -1;
            NuStrCpy(key, "use_type=\"");
            pos = NuStrIStr(body, key);
            if (pos != NULL && ExtractConfigString(pos + NuStrLen(key), name, 15, 1, 0, 0) > 0) {
                type = FUN_004148b0(types, type_count, name);
                if (type != NULL) {
                    *blowup = type->blowup;
                    for (value = 0; value < type->part_count; value++) {
                        blowup->parts[blowup->part_count].special = type->parts[value];
                        blowup->parts[blowup->part_count].flags = 0;
                        blowup->part_count++;
                        blowup->size += sizeof(GIZFORCEBLOWUPPART);
                    }
                }
            }
            NuStrCpy(key, "force_name=\"");
            pos = NuStrIStr(body, key);
            if (pos != NULL && ExtractConfigString(pos + NuStrLen(key), name, 31, 0, 0, 0) > 0) {
                blowup->force = FindForceObject(world, name, NULL);
                if (blowup->force != NULL) {
                    cursor = body;
                    NuStrCpy(key, "obj=\"");
                    length = NuStrLen(key);
                    while (blowup->part_count < (0x10000 - sizeof(GIZFORCEBLOWUP)) / 4) {
                        cursor = NuStrIStr(cursor, key);
                        if (cursor == NULL) {
                            break;
                        }
                        next = cursor + length;
                        value = ExtractConfigString(next, name, 31, 0, 0, 0);
                        if (value > 0) {
                            memset(&blowup->parts[blowup->part_count].special, 0, sizeof(NUHSPECIAL));
                            blowup->parts[blowup->part_count].flags = 0;
                            cursor += length + value + 1;
                            for (;;) {
                                NuStrCpy(option, ",off");
                                if (NuStrIStr(cursor, option) == cursor) {
                                    blowup->parts[blowup->part_count].flags |= 1;
                                    cursor += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",on");
                                if (NuStrIStr(cursor, option) == cursor) {
                                    blowup->parts[blowup->part_count].flags |= 2;
                                    cursor += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",obstacle_trigger");
                                if (NuStrIStr(cursor, option) == cursor) {
                                    blowup->parts[blowup->part_count].flags |= 4;
                                    cursor += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",force_trigger");
                                if (NuStrIStr(cursor, option) == cursor) {
                                    blowup->parts[blowup->part_count].flags |= 8;
                                    cursor += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",always_back_on");
                                if (NuStrIStr(cursor, option) == cursor) {
                                    blowup->parts[blowup->part_count].flags |= 0x12;
                                    cursor += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",collide");
                                if (NuStrIStr(cursor, option) == cursor) {
                                    blowup->parts[blowup->part_count].flags |= 0x20;
                                    cursor += NuStrLen(option);
                                    continue;
                                }
                                NuStrCpy(option, ",damage");
                                if (NuStrIStr(cursor, option) == cursor) {
                                    blowup->parts[blowup->part_count].flags |= 0x60;
                                    cursor += NuStrLen(option);
                                    continue;
                                }
                                break;
                            }
                            if (blowup->parts[blowup->part_count].flags & 4) {
                                blowup->parts[blowup->part_count].obstacle = Obstacle_Find(world, name);
                            } else if (blowup->parts[blowup->part_count].flags & 8) {
                                blowup->parts[blowup->part_count].force = FindForceObject(world, name, NULL);
                            } else {
                                NuSpecialFind(world->current_gscn, &blowup->parts[blowup->part_count].special, name, 1);
                            }
                            if (NuSpecialExistsFn(&blowup->parts[blowup->part_count].special)) {
                                blowup->size += sizeof(GIZFORCEBLOWUPPART);
                                blowup->part_count++;
                            }
                            cursor = next + value + 1;
                        } else {
                            cursor += value;
                        }
                    }
                    blowup->sfx_id = GetSfxId("Explode1");
                    NuStrCpy(key, "sfx=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL && ExtractConfigString(pos + NuStrLen(key), name, 31, 1, 0, 0) > 0) {
                        blowup->sfx_id = GetSfxId(name);
                    }
                    cursor = body;
                    NuStrCpy(key, "deb_name=\"");
                    length = NuStrLen(key);
                    i = 0;
                    while (i < 3) {
                        cursor = NuStrIStr(cursor, key);
                        if (cursor == NULL) {
                            break;
                        }
                        value = ExtractConfigString(cursor + length, name, 31, 1, 0, 0);
                        if (value > 0) {
                            blowup->debris[i] = FindGameDebris(world->game_debris_sys, name);
                            if (blowup->debris[i] != -1) {
                                i++;
                            }
                            cursor += length + value + 1;
                        } else {
                            cursor += length;
                        }
                    }
                    NuStrCpy(key, "part_effect_name=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL && ExtractConfigString(pos + NuStrLen(key), name, 31, 1, 0, 0) > 0) {
                        blowup->part_effect = FindPartDebris(world->part_debris_sys, name);
                    }
                    NuStrCpy(key, "effect_on=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL && ExtractConfigString(pos + NuStrLen(key), name, 15, 1, 0, 0) > 0) {
                        NuStrCpy(blowup->effect_after, name);
                    }
                    NuStrCpy(key, "effect_off=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL && ExtractConfigString(pos + NuStrLen(key), name, 15, 1, 0, 0) > 0) {
                        NuStrCpy(blowup->effect_before, name);
                    }
                    if (GetSettingF(body, "player_speed=", &fvalue)) {
                        blowup->user_momentum = fvalue;
                    }
                    if (GetSettingF(body, "magnitude=", &fvalue) && fvalue > 0.0f) {
                        blowup->part_speed = fvalue;
                    }
                    if (GetSettingF(body, "gravity=", &fvalue)) {
                        blowup->part_gravity = fvalue;
                    }
                    if (GetSettingF(body, "lifetime=", &fvalue)) {
                        blowup->part_life = NuFabs(fvalue);
                    }
                    if (NuStrIStr(body, "no_terrain")) {
                        blowup->flags |= 1;
                    }
                    if (NuStrIStr(body, "sphere")) {
                        blowup->flags |= 2;
                    }
                    if (GetSettingF(body, "obj_bounce_mul=", &fvalue)) {
                        if (fvalue < 0.0f) {
                            fvalue = 0.0f;
                        }
                        blowup->part_bounce = fvalue;
                    }
                    if (GetSettingF(body, "add_within_bounds=", &fvalue)) {
                        blowup->spread = NuFabs(fvalue);
                    }
                    if (NuStrIStr(body, "add_explosion")) {
                        blowup->flags |= 4;
                    }
                    if (NuStrIStr(body, "add_push_explosion")) {
                        blowup->flags |= 4;
                        blowup->flags |= 0x10;
                    }
                    if (GetSettingF(body, "explode_radius=", &fvalue)) {
                        blowup->explosion_radius = NuFabs(fvalue);
                    }
                    if (NuStrIStr(body, "explosion_ignoredroids")) {
                        blowup->flags |= 0x40000;
                    }
                    if (NuStrIStr(body, "minikit") && BlowUpMiniKitArea) {
                        blowup->flags |= 8;
                    }
                    if (GetSettingI(body, "hit_points=", &value)) {
                        if (value < 0) {
                            value = 0;
                        } else if (value > 255) {
                            value = 255;
                        }
                        blowup->unknown_54 = blowup->unknown_55 = value;
                    }
                    if (NuStrIStr(body, "cam_shake") || NuStrIStr(body, "camshake_normal")) {
                        blowup->flags |= 0x40;
                    } else if (NuStrIStr(body, "camshake_half")) {
                        blowup->flags |= 0x20;
                    } else if (NuStrIStr(body, "camshake_double")) {
                        blowup->flags |= 0x80;
                    }
                    if (NuStrIStr(body, "rumble_full")) {
                        blowup->flags |= 0x100000;
                    } else if (NuStrIStr(body, "rumble_half")) {
                        blowup->flags |= 0x200000;
                    }
                    if (NuStrIStr(body, "vehicle_only")) {
                        blowup->flags |= 0x100;
                        blowup->flags |= 0x200;
                    }
                    if (NuStrIStr(body, "vehicle_shoot_only")) {
                        blowup->flags |= 0x100;
                    }
                    if (NuStrIStr(body, "vehicle_proximity_only")) {
                        blowup->flags |= 0x200;
                    }
                    if (NuStrIStr(body, "takeover_proximity_only")) {
                        blowup->flags |= 0x400;
                    }
                    if (NuStrIStr(body, "drag_bomb_only")) {
                        blowup->flags |= 0x800;
                    }
                    if (NuStrIStr(body, "thermal_detonator_only")) {
                        blowup->flags |= 0x1000;
                    }
                    if (NuStrIStr(body, "immune_to_slam")) {
                        blowup->flags |= 0x2000;
                    }
                    if (NuStrIStr(body, "active_player_shoot_only")) {
                        blowup->flags |= 0x10000;
                    }
                    if (NuStrIStr(body, "takeover_shoot_only")) {
                        blowup->flags |= 0x20000;
                    }
                    if (NuStrIStr(body, "no_judder")) {
                        blowup->flags |= 0x80000;
                    }
                    if (GetSettingF(body, "respawn_time=", &fvalue)) {
                        blowup->respawn_seconds = (int)NuFabs(fvalue);
                    }
                    NuStrCpy(key, "respawn_deb=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL && ExtractConfigString(pos + NuStrLen(key), name, 31, 1, 0, 0) > 0) {
                        blowup->respawn_debris = FindGameDebris(world->game_debris_sys, name);
                    }
                    if (blowup->sfx_id != -1) {
                        AddLevelSfx(world, blowup->force->origin, NULL, blowup->sfx_id);
                    }
                    if (blowup->flags & 8) {
                        world->blownup_minikit_count++;
                    }
                    NuStrCpy(key, "set_type=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL && type_count < 24) {
                        if (ExtractConfigString(pos + NuStrLen(key), name, 15, 1, 0, 0) > 0 &&
                            FUN_004148b0(types, type_count, name) == NULL) {
                            FUN_004148f0(&types[type_count], name, blowup);
                            type_count++;
                        }
                    }
                    Obstacle_FindFromHSpecial(world, &blowup->force->special, &obstacle);
                    blowup->obstacle_index = obstacle;
                    blowup = (GIZFORCEBLOWUP *)((char *)blowup + blowup->size);
                    world->blownup_count++;
                }
            }
            *section_end = saved;
            text = section_end + NuStrLen(end);
        } else {
            text += NuStrLen(start);
        }
        text = NuStrIStr(text, start);
    }
    if (world->blownup_count > 0) {
        world->giz_buffer.intaddr = ((int)blowup + 3) & ~3;
        world->blownups = (struct BLOWNUP **)world->giz_buffer.voidptr;
        blowup = world->blowup_buffer;
        for (i = 0; i < world->blownup_count; i++) {
            world->blownups[i] = (struct BLOWNUP *)blowup;
            blowup = (GIZFORCEBLOWUP *)((char *)blowup + blowup->size);
        }
        world->giz_buffer.voidptr = &world->blownups[i];
    } else {
        world->blowup_buffer = NULL;
    }
    CheckOverflow(world);
    return 1;
}

/* A turret that others in the file can use. */
typedef struct TURRETTYPE {
    char name[16];
    GIZTURRET turret;
} TURRETTYPE;

static TURRETTYPE *FUN_00415f90(TURRETTYPE *types, int count, char *name) {
    int i;

    for (i = 0; i < count; i++, types++) {
        if (NuStrICmp(name, types->name) == 0) {
            return types;
        }
    }
    return NULL;
}

static void FUN_00415fd0(TURRETTYPE *type, char *name, GIZTURRET *turret) {
    NuStrCpy(type->name, name);
    type->turret = *turret;
    type->turret.name[0] = '\0';
    memset(&type->turret.special, 0, sizeof(type->turret.special));
    memset(&type->turret.gun_special, 0, sizeof(type->turret.gun_special));
    type->turret.platform = -1;
    type->turret.gun_platform = -1;
}

extern "C" int ConfigureTurrets(WORLDINFO *world, char *text) {
    char start[64];
    char end[64];
    char key[64];
    char name[128];
    TURRETTYPE types[8];
    BOLTTYPE bolt;
    TURRETTYPE *type;
    GIZTURRET *turret;
    NUGSCN *scene;
    NUHSPECIAL special;
    NUMTX *matrix;
    char *section;
    char *body;
    char *next;
    char *section_end;
    char *pos;
    float fvalue;
    float half;
    int value;
    int type_count = 0;
    char saved;

    if (text == NULL) {
        return 0;
    }
    ResetBoltTypes(world);
    NuStrCpy(start, "bolttype_start");
    NuStrCpy(end, "bolttype_end");
    section = NuStrIStr(text, start);
    while (section != NULL) {
        body = section + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            NuStrCpy(key, "name=\"");
            pos = NuStrIStr(body, key);
            if (pos != NULL) {
                memset(&bolt, 0, sizeof(bolt));
                value = ExtractConfigString(pos + NuStrLen(key), name, 15, 0, 0, 0);
                if (value > 0 && value < 16) {
                    BOLTTYPE *defaults = &g_unk0063b060[0];

                    bolt = *defaults;
                    NuStrCpy(bolt.name, name);
                    if (GetSettingF(body, "speed=", &fvalue)) {
                        bolt.speed = fvalue;
                    }
                    if (GetSettingF(body, "duration=", &fvalue)) {
                        bolt.lifetime = fvalue;
                    }
                    if (GetSettingF(body, "radius=", &fvalue)) {
                        bolt.radius = fvalue;
                    }
                    if (GetSettingF(body, "scale=", &fvalue)) {
                        bolt.scale = fvalue;
                    }
                    if (GetSettingF(body, "rand_angle=", &fvalue)) {
                        bolt.random_angle = (int)(fvalue * 182.04445f);
                    }
                    scene = g_unk0066a3c4;
                    if (NuStrIStr(body, "scene=level") && world->current_gscn != NULL) {
                        scene = world->current_gscn;
                    } else if (NuStrIStr(body, "scene=vehicle") && vehicle_scene != NULL) {
                        scene = vehicle_scene;
                    }
                    NuStrCpy(key, "obj=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL) {
                        value = ExtractConfigString(pos + NuStrLen(key), name, 31, 0, 0, 0);
                        if (value > 0) {
                            NuSpecialFind(scene, &bolt.object_special, name, 1);
                            bolt.reflected_object_special = bolt.object_special;
                        }
                    }
                    NuStrCpy(key, "ref_obj=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL) {
                        value = ExtractConfigString(pos + NuStrLen(key), name, 31, 0, 0, 0);
                        if (value > 0) {
                            NuSpecialFind(scene, &bolt.reflected_object_special, name, 1);
                        }
                    }
                    NuStrCpy(key, "glow_obj=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL) {
                        value = ExtractConfigString(pos + NuStrLen(key), name, 31, 0, 0, 0);
                        if (value > 0) {
                            NuSpecialFind(scene, &bolt.glow_special, name, 1);
                            bolt.reflected_glow_special = bolt.glow_special;
                        }
                    }
                    NuStrCpy(key, "ref_glow_obj=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL) {
                        value = ExtractConfigString(pos + NuStrLen(key), name, 31, 0, 0, 0);
                        if (value > 0) {
                            NuSpecialFind(scene, &bolt.reflected_glow_special, name, 1);
                        }
                    }
                    NuStrCpy(key, "shadow_obj=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL) {
                        value = ExtractConfigString(pos + NuStrLen(key), name, 31, 0, 0, 0);
                        if (value > 0) {
                            NuSpecialFind(scene, &bolt.shadow_special, name, 1);
                        }
                    }
                    NuStrCpy(key, "debris=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL) {
                        value = ExtractConfigString(pos + NuStrLen(key), name, 15, 0, 0, 0);
                        if (value > 0) {
                            int debris_id = FindGameDebris(world->game_debris_sys, name);
                            if (debris_id >= 0) {
                                bolt.debris_id = debris_id;
                            }
                        }
                    }
                    NuStrCpy(key, "sfx=\"");
                    pos = NuStrIStr(body, key);
                    if (pos != NULL) {
                        value = ExtractConfigString(pos + NuStrLen(key), name, 15, 0, 0, 0);
                        if (value > 0 && value < 32) {
                            NuStrCpy(bolt.sfx_name, name);
                        }
                    }
                    if (GetSettingI(body, "damage=", &value)) {
                        bolt.damage = value;
                    }
                    bolt.flags = 0;
                    if (NuStrIStr(body, "NODEFLECT")) {
                        bolt.flags |= 0x80;
                    }
                    if (NuStrIStr(body, "CONVERGE")) {
                        bolt.flags |= 0x200;
                    }
                    if (NuStrIStr(body, "CANONLYHITPLAYERS")) {
                        bolt.flags |= 0x40;
                    }
                    if (NuStrIStr(body, "no_terrain")) {
                        bolt.flags |= 2;
                    }
                    if (NuStrIStr(body, "no_collide")) {
                        bolt.flags |= 0x8000;
                    }
                    if (NuStrIStr(body, "trooper_bolt")) {
                        bolt.flags |= 0x80000;
                    }
                    AddBoltType(&bolt, world);
                }
            }
            *section_end = saved;
            section = section_end + NuStrLen(end);
        } else {
            section += NuStrLen(start);
        }
        section = NuStrIStr(section, start);
    }
    NuStrCpy(start, "turret_start");
    NuStrCpy(end, "turret_end");
    section = NuStrIStr(text, start);
    while (section != NULL) {
        if (world->turret_sys == NULL) {
            world->turret_sys = CreateTurretSys(&world->giz_buffer, &world->buffer_end, world->current_gscn);
        }
        body = section + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            NuStrCpy(key, "obj=\"");
            pos = NuStrIStr(body, key);
            if (pos != NULL) {
                value = ExtractConfigString(pos + NuStrLen(key), name, 31, 0, 0, 0);
                if (value > 0) {
                    turret = CreateTurret(world->turret_sys, name, 0);
                    if (turret != NULL) {
                        turret->name[0] = '\0';
                        turret->flags = 0;
                        turret->sfx_fire = -1;
                        turret->sfx_move = -1;
                        NuStrCpy(key, "use_type=\"");
                        pos = NuStrIStr(body, key);
                        if (pos != NULL && ExtractConfigString(pos + NuStrLen(key), name, 15, 1, 0, 0) > 0) {
                            type = FUN_00415f90(types, type_count, name);
                            if (type != NULL) {
                                special = turret->special;
                                *turret = type->turret;
                                turret->special = special;
                            }
                        }
                        NuStrCpy(key, "name=\"");
                        pos = NuStrIStr(body, key);
                        if (pos != NULL) {
                            value = ExtractConfigString(pos + NuStrLen(key), name, 15, 0, 0, 0);
                            if (value > 0) {
                                NuStrCpy(turret->name, name);
                            }
                        }
                        NuStrCpy(key, "base=\"");
                        pos = NuStrIStr(body, key);
                        if (pos != NULL) {
                            value = ExtractConfigString(pos + NuStrLen(key), name, 15, 0, 0, 0);
                            if (value > 0 && NuSpecialFind(world->turret_sys->scene, &turret->gun_special, name, 1)) {
                                NUMTX *gun_matrix;

                                matrix = NuSpecialGetMtx(&turret->special);
                                gun_matrix = NuSpecialGetMtx(&turret->gun_special);
                                NuMtxInv(&turret->base_matrix, gun_matrix);
                                NuMtxMul(&turret->base_matrix, matrix, &turret->base_matrix);
                            }
                        }
                        if (GetSettingF(body, "view_range=", &fvalue)) {
                            turret->view_range = fvalue;
                        }
                        if (GetSettingF(body, "fire_range=", &fvalue)) {
                            turret->fire_range = fvalue;
                        }
                        if (GetSettingF(body, "fire_interval=", &fvalue)) {
                            turret->fire_interval = fvalue;
                        }
                        if (GetSettingI(body, "hitpoints=", &value)) {
                            turret->hitpoints = value;
                        }
                        if (GetSettingF(body, "fire_offset_x=", &fvalue)) {
                            turret->fire_offset[0].x = fvalue;
                        }
                        if (GetSettingF(body, "fire_offset_y=", &fvalue)) {
                            turret->fire_offset[0].y = fvalue;
                        }
                        if (GetSettingF(body, "fire_offset_z=", &fvalue)) {
                            turret->fire_offset[0].z = fvalue;
                        }
                        if (NuStrIStr(body, "can_hit_platforms")) {
                            turret->flags |= 0x10;
                        }
                        if (GetSettingF(body, "fire_offset2_x=", &fvalue)) {
                            turret->fire_offset[1].x = fvalue;
                            turret->flags |= 8;
                        }
                        if (GetSettingF(body, "fire_offset2_y=", &fvalue)) {
                            turret->fire_offset[1].y = fvalue;
                            turret->flags |= 8;
                        }
                        if (GetSettingF(body, "fire_offset2_z=", &fvalue)) {
                            turret->fire_offset[1].z = fvalue;
                            turret->flags |= 8;
                        }
                        if (NuStrIStr(body, "inactive")) {
                            turret->flags |= 1;
                        }
                        if (NuStrIStr(body, "predictive")) {
                            turret->flags |= 0x100;
                        }
                        if (NuStrIStr(body, "on_screen_check")) {
                            turret->flags |= 0x400;
                        }
                        if (NuStrIStr(body, "no_x_rot")) {
                            turret->flags |= 2;
                        }
                        if (NuStrIStr(body, "no_y_rot")) {
                            turret->flags |= 0x1000;
                        }
                        if (NuStrIStr(body, "snap_rot")) {
                            turret->flags |= 4;
                        }
                        if (NuStrIStr(body, "goodie")) {
                            turret->flags |= 0x2000;
                        }
                        if (GetSettingF(body, "range_x_rot=", &fvalue)) {
                            half = fvalue * 0.5f;
                            turret->max_x_rot = (int)(half * 182.04445f);
                            turret->min_x_rot = (int)(half * -182.04445f);
                        }
                        if (GetSettingF(body, "min_x_rot=", &fvalue)) {
                            turret->min_x_rot = (int)(fvalue * 182.04445f);
                        }
                        if (GetSettingF(body, "max_x_rot=", &fvalue)) {
                            turret->max_x_rot = (int)(fvalue * 182.04445f);
                        }
                        if (GetSettingF(body, "range_y_rot=", &fvalue)) {
                            half = fvalue * 0.5f;
                            turret->max_y_rot = (int)(half * 182.04445f);
                            turret->min_y_rot = (int)(half * -182.04445f);
                        }
                        if (GetSettingF(body, "min_y_rot=", &fvalue)) {
                            turret->min_y_rot = (int)(fvalue * 182.04445f);
                        }
                        if (GetSettingF(body, "max_y_rot=", &fvalue)) {
                            turret->max_y_rot = (int)(fvalue * 182.04445f);
                        }
                        if (GetSettingF(body, "disabled_rot_x=", &fvalue)) {
                            turret->disabled_rot_x = (int)(fvalue * 182.04445f);
                        }
                        if (GetSettingF(body, "disabled_rot_y=", &fvalue)) {
                            turret->disabled_rot_y = (int)(fvalue * 182.04445f);
                        }
                        if (GetSettingF(body, "x_turn_factor=", &fvalue)) {
                            turret->x_turn_factor = fvalue;
                        }
                        if (GetSettingF(body, "y_turn_factor=", &fvalue)) {
                            turret->y_turn_factor = fvalue;
                        }
                        if (NuStrIStr(body, "disables")) {
                            turret->flags |= 0x20;
                        }
                        if (NuStrIStr(body, "follow_player")) {
                            turret->flags |= 0x200;
                        } else if (NuStrIStr(body, "prefers_droids")) {
                            turret->flags |= 0x800;
                        }
                        if (NuStrIStr(body, "tgt_takeovers_only")) {
                            turret->flags |= 0x4000;
                        }
                        NuStrCpy(key, "bolttype=\"");
                        pos = NuStrIStr(body, key);
                        if (pos != NULL) {
                            if (ExtractConfigString(pos + NuStrLen(key), name, 15, 0, 0, 0) > 0) {
                                turret->bolt_type = GetBoltTypeIDByName(name, world);
                            }
                        } else if (NuStrIStr(body, "SPACESHIP")) {
                            turret->bolt_type = 5;
                        } else if (NuStrIStr(body, "BADGUY")) {
                            turret->bolt_type = 0;
                        }
                        NuStrCpy(key, "sfx_fire=\"");
                        pos = NuStrIStr(body, key);
                        if (pos != NULL && ExtractConfigString(pos + NuStrLen(key), name, 31, 1, 0, 0) > 0) {
                            turret->sfx_fire = GetSfxId(name);
                            if (turret->sfx_fire != -1) {
                                AddLevelSfx(world, NuSpecialGetDrawPos(&turret->special), NULL, turret->sfx_fire);
                            }
                        }
                        NuStrCpy(key, "sfx_move=\"");
                        pos = NuStrIStr(body, key);
                        if (pos != NULL && ExtractConfigString(pos + NuStrLen(key), name, 31, 1, 0, 0) > 0) {
                            turret->sfx_move = GetSfxId(name);
                            if (turret->sfx_move != -1) {
                                AddLevelSfx(world, NuSpecialGetDrawPos(&turret->special), NULL, turret->sfx_move);
                            }
                        }
                        NuStrCpy(key, "set_type=\"");
                        pos = NuStrIStr(body, key);
                        if (pos != NULL && type_count < 8) {
                            if (ExtractConfigString(pos + NuStrLen(key), name, 15, 1, 0, 0) > 0 &&
                                FUN_00415f90(types, type_count, name) == NULL) {
                                FUN_00415fd0(&types[type_count], name, turret);
                                type_count++;
                            }
                        }
                        turret->start_hitpoints = turret->hitpoints;
                        turret->start_flags = turret->flags;
                    }
                }
            }
            *section_end = saved;
            section = section_end + NuStrLen(end);
        } else {
            section += NuStrLen(start);
        }
        section = NuStrIStr(section, start);
    }
    CheckOverflow(world);
    return 1;
}

extern "C" int ConfigureBombGenerators(WORLDINFO *world, char *text) {
    char start[64];
    char key[64];
    char end[64];
    char name[32];
    char obstacle[32];
    BOMBGENERATOR *generator;
    char *body;
    char *next;
    char *section_end;
    char saved;

    if (text == NULL) {
        return 0;
    }
    NuStrCpy(start, "bombgenerator_start");
    NuStrCpy(end, "bombgenerator_end");
    text = NuStrIStr(text, start);
    while (text != NULL) {
        if (world->bomb_generators == NULL && !(world->current_level->flags & 0x60)) {
            world->bomb_generators = CreateBombGeneratorSys(&world->giz_buffer, &world->buffer_end, world->current_gscn);
        }
        body = text + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            NuStrCpy(key, "obj=\"");
            text = NuStrIStr(body, key);
            if (text != NULL && ExtractConfigString(text + NuStrLen(key), name, 31, 0, 0, 0) > 0) {
                NuStrCpy(key, "obstacle=\"");
                text = NuStrIStr(body, key);
                if (text != NULL && ExtractConfigString(text + NuStrLen(key), obstacle, 31, 0, 0, 0) > 0) {
                    generator = CreateBombGenerator(world, name, obstacle);
                    if (generator != NULL) {
                        generator->active = NuStrIStr(body, "inactive") == NULL;
                    }
                }
            }
            *section_end = saved;
            text = section_end + NuStrLen(end);
        } else {
            text += NuStrLen(start);
        }
        text = NuStrIStr(text, start);
    }
    CheckOverflow(world);
    return 1;
}

extern "C" int ConfigureZipUps(WORLDINFO *world, char *text) {
    char start[64];
    char key[64];
    char end[64];
    char name[64];
    int values[2];
    NUHSPECIAL special;
    NUINSTANIM *anim;
    ZIPUP *zipup;
    char *body;
    char *cursor;
    char *next;
    char *section_end;
    int value;
    char saved;

    if (text == NULL) {
        return 0;
    }
    if (world->current_gscn == NULL) {
        return 0;
    }
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    zipup = (ZIPUP *)world->giz_buffer.voidptr;
    world->zipups = zipup;
    NuStrCpy(start, "zipup_start");
    NuStrCpy(end, "zipup_end");
    text = NuStrIStr(text, start);
    while (text != NULL) {
        body = text + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            NuStrCpy(key, "spline=\"");
            cursor = NuStrIStr(body, key);
            if (cursor != NULL) {
                value = ExtractConfigString(cursor + NuStrLen(key), name, 31, 0, 0, 0);
                if (value > 0) {
                    zipup->path = NuSplineFind(world->current_gscn, name);
                    if (zipup->path != NULL && zipup->path->len == 3) {
                        zipup->active = 0;
                        zipup->swing = 0;
                        zipup->in_use = 0;
                        zipup->no_draw = 0;
                        zipup->hack = 0;
                        zipup->force = NULL;
                        NuStrCpy(key, "force=\"");
                        cursor = NuStrIStr(body, key);
                        if (cursor != NULL) {
                            value = ExtractConfigString(cursor + NuStrLen(key), name, 31, 0, 0, 0);
                            if (value > 0) {
                                zipup->force = FindForceObject(world, name, NULL);
                            }
                        }
                        if (NuStrIStr(body, "swing")) {
                            zipup->swing = 1;
                        }
                        if (NuStrIStr(body, "no_draw")) {
                            zipup->no_draw = 1;
                        }
                        if (GetSettingI(body, "hack=", &value)) {
                            zipup->hack = value;
                        }
                        zipup->chain = -1;
                        NuStrCpy(key, "trigger_chain=");
                        cursor = NuStrIStr(body, key);
                        if (cursor != NULL && ExtractMultipleInts(cursor + NuStrLen(key), values, 2) == 2 && values[0] >= 1 &&
                            values[0] <= 64 && values[1] >= 1 && values[1] <= 127) {
                            zipup->chain = values[0] - 1;
                            zipup->chain_phase = values[1] - 1;
                        }
                        memset(&zipup->special, 0, sizeof(zipup->special));
                        NuStrCpy(key, "trigger_objanim=\"");
                        cursor = NuStrIStr(body, key);
                        if (cursor != NULL && ExtractConfigString(cursor + NuStrLen(key), name, 63, 0, 0, 0) > 0) {
                            NuSpecialFind(world->current_gscn, &special, name, 1);
                            anim = NuSpecialGetInstAnim(&special);
                            if (anim != NULL && special.scene->instanimdata[anim->anim_ix] != NULL) {
                                zipup->special = special;
                            }
                        }
                        zipup->position = (NUVEC *)zipup->path->pts;
                        zipup++;
                        world->zipup_count++;
                    }
                }
            }
            *section_end = saved;
            text = section_end + NuStrLen(end);
        } else {
            text += NuStrLen(start);
        }
        text = NuStrIStr(text, start);
    }
    if (world->zipup_count > 0) {
        world->giz_buffer.intaddr = ((int)zipup + 15) & ~15;
    } else {
        world->zipups = NULL;
    }
    CheckOverflow(world);
    return 1;
}

extern "C" int ConfigureRippleEffects(WORLDINFO *world, char *text) {
    char start[64];
    char key[64];
    char type_key[64];
    char end[64];
    char name[64];
    RIPPLE_EFFECT *effect;
    char *body;
    char *next;
    char *section_end;
    char *cursor;
    float fvalue;
    int value;
    int length;
    int count;
    int index;
    int i;
    char saved;

    if (text == NULL) {
        return 0;
    }
    world->ripple_effects = (RIPPLE_EFFECT *)world->giz_buffer.voidptr;
    NuStrCpy(start, "rippleeffects_start");
    NuStrCpy(end, "rippleeffects_end");
    text = NuStrIStr(text, start);
    while (text != NULL) {
        body = text + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            world->ripple_effect_count = 0;
            cursor = body;
            while (world->ripple_effect_count < 2) {
                NuStrCpy(key, "texture_name=\"");
                length = NuStrLen(key);
                if (cursor == NULL) {
                    break;
                }
                cursor = NuStrIStr(cursor, key);
                count = ExtractConfigString(cursor + length, name, 15, 0, 0, 0);
                if (count > 0) {
                    effect = &world->ripple_effects[world->ripple_effect_count];
                    NuStrCpy(effect->name, name);
                    cursor += NuStrLen(name) + length;
                    next = NuStrIStr(cursor, key);
                    NuStrCpy(type_key, "effect_type=\"");
                    text = NuStrIStr(cursor, type_key);
                    if (text != NULL && ExtractConfigString(text + NuStrLen(type_key), name, 31, 1, 0, 0) > 0) {
                        index = LookupRippleEffectIndex(name);
                        if (index != -1) {
                            g_unk037007c4[index] = world->ripple_effect_count;
                        }
                    }
                    world->ripple_effect_count++;
                    if (GetSettingI(cursor, "start_colour_r=", &value)) {
                        effect->start_color.rgba[0] = value;
                    } else {
                        effect->start_color.rgba[0] = 0x40;
                    }
                    if (GetSettingI(cursor, "start_colour_g=", &value)) {
                        effect->start_color.rgba[1] = value;
                    } else {
                        effect->start_color.rgba[1] = 0x40;
                    }
                    if (GetSettingI(cursor, "start_colour_b=", &value)) {
                        effect->start_color.rgba[2] = value;
                    } else {
                        effect->start_color.rgba[2] = 0x40;
                    }
                    if (GetSettingI(cursor, "start_colour_a=", &value)) {
                        effect->start_color.rgba[3] = value;
                    } else {
                        effect->start_color.rgba[3] = 0xff;
                    }
                    if (GetSettingI(cursor, "end_colour_r=", &value)) {
                        effect->end_color.rgba[0] = value;
                    } else {
                        effect->end_color.rgba[0] = 0;
                    }
                    if (GetSettingI(cursor, "end_colour_g=", &value)) {
                        effect->end_color.rgba[1] = value;
                    } else {
                        effect->end_color.rgba[1] = 0;
                    }
                    if (GetSettingI(cursor, "end_colour_b=", &value)) {
                        effect->end_color.rgba[2] = value;
                    } else {
                        effect->end_color.rgba[2] = 0;
                    }
                    if (GetSettingI(cursor, "end_colour_a=", &value)) {
                        effect->end_color.rgba[3] = value;
                    } else {
                        effect->end_color.rgba[3] = 0;
                    }
                    if (GetSettingF(cursor, "life=", &fvalue)) {
                        effect->lifetime = fvalue;
                    } else {
                        effect->lifetime = 2.0f;
                    }
                    if (GetSettingF(cursor, "start_radius=", &fvalue)) {
                        effect->initial_size = fvalue;
                    } else {
                        effect->initial_size = 0.0f;
                    }
                    if (GetSettingF(cursor, "end_radius=", &fvalue)) {
                        effect->end_size = fvalue;
                    } else {
                        effect->end_size = 1.0f;
                    }
                    cursor = next;
                } else {
                    cursor += length + count + 1;
                }
            }
            *section_end = saved;
            text = section_end + NuStrLen(end);
        } else {
            text += NuStrLen(start);
        }
        text = NuStrIStr(text, start);
    }
    if (world->ripple_effect_count > 0) {
        world->giz_buffer.intaddr = ((int)&world->ripple_effects[world->ripple_effect_count] + 15) & ~15;
    } else {
        world->ripple_effects = NULL;
    }
    for (i = 0; i < world->ripple_effect_count; i++) {
        InitRippleMtl(world->ripple_effects[i].name, &world->ripple_effects[i].material, &world->giz_buffer, &world->buffer_end);
    }
    CheckOverflow(world);
    return 1;
}

extern "C" int ConfigurePickupIDs(WORLDINFO *world, char *text) {
    char start[64];
    char key[64];
    char end[64];
    char name[64];
    PICKUPLOCK *lock;
    PICKUPLOCK *last;
    GIZFORCE *force;
    char *body;
    char *cursor;
    char *next;
    char *next_id;
    char *next_force;
    char *section_end;
    int count = 0;
    int length;
    int name_length;
    int id;
    char saved;

    if (text == NULL) {
        return 0;
    }
    lock = (PICKUPLOCK *)world->giz_buffer.voidptr;
    world->pickup_locks = lock;
    NuStrCpy(start, "pickupids_start");
    NuStrCpy(end, "pickupids_end");
    text = NuStrIStr(text, start);
    while (text != NULL) {
        body = text + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            cursor = body;
            for (;;) {
                NuStrCpy(key, "pid=");
                length = NuStrLen(key);
                if (!GetSettingI(cursor, key, &id)) {
                    break;
                }
                memset(lock, 0, sizeof(PICKUPLOCK));
                count++;
                lock->id = id;
                lock->forces = (GIZFORCE **)(lock + 1);
                cursor += length;
                next_id = NuStrIStr(cursor, key);
                if (cursor == NULL) {
                    break;
                }
                for (;;) {
                    NuStrCpy(key, "forcename=\"");
                    cursor = NuStrIStr(cursor, key);
                    if (cursor == NULL) {
                        goto done;
                    }
                    next = cursor + NuStrLen(key);
                    next_force = NuStrIStr(next, key);
                    length = NuStrLen(key);
                    name_length = ExtractConfigString(cursor + length, name, 20, 0, 0, 0);
                    if (name_length <= 0) {
                        goto done;
                    }
                    force = FindForceObject(world, name, NULL);
                    if (force != NULL) {
                        lock->forces[lock->force_count] = force;
                        lock->force_count++;
                    }
                    cursor += name_length + length;
                    if (next_force != NULL && (next_id == NULL || next_force < next_id)) {
                        continue;
                    }
                    if ((next_force != NULL && next_force >= next_id) || (next_force == NULL && next_id != NULL)) {
                        cursor = next_id;
                    }
                    break;
                }
                last = lock;
                lock = (PICKUPLOCK *)&last->forces[last->force_count];
                last->next = lock;
            }
        done:
            *section_end = saved;
            text = section_end + NuStrLen(end);
        } else {
            text += NuStrLen(start);
        }
        text = NuStrIStr(text, start);
    }
    if (count > 0) {
        lock = world->pickup_locks;
        last = NULL;
        while (lock != NULL && lock->force_count > 0) {
            last = lock;
            lock = lock->next;
        }
        if (last != NULL) {
            last->next = NULL;
        }
        world->giz_buffer.intaddr = ((int)lock + 15) & ~15;
        CheckOverflow(world);
    } else {
        world->pickup_locks = NULL;
    }
    return 1;
}

extern "C" int ConfigurePortalDoors(WORLDINFO *world, char *text) {
    char start[32];
    char key[32];
    char end[32];
    char name[64];
    PORTALDOOR *door;
    char *body;
    char *next;
    char *section_end;
    int value;
    char saved;

    if (text == NULL) {
        return 0;
    }
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    door = (PORTALDOOR *)world->giz_buffer.voidptr;
    world->portal_doors = door;
    NuStrCpy(start, "portaldoor_start");
    NuStrCpy(end, "portaldoor_end");
    text = NuStrIStr(text, start);
    while (text != NULL && world->portal_door_count < 16) {
        body = text + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            memset(door, 0, sizeof(PORTALDOOR));
            NuStrCpy(key, "obj=\"");
            text = NuStrIStr(body, key);
            if (text != NULL && ExtractConfigString(text + NuStrLen(key), name, 63, 0, 0, 0) > 0 &&
                NuSpecialFind(world->current_gscn, &door->special, name, 1)) {
                if (GetSettingI(body, "p_id=", &value)) {
                    door->portal = value;
                }
                if (NuStrIStr(body, "trigger_at_end")) {
                    door->flags |= PORTALDOOR_OPEN_AT_END;
                }
                world->portal_door_count++;
                door++;
            }
            *section_end = saved;
            text = section_end + NuStrLen(end);
        } else {
            text += NuStrLen(start);
        }
        text = NuStrIStr(text, start);
    }
    if (world->portal_door_count > 0) {
        world->giz_buffer.intaddr = ((int)door + 3) & ~3;
    } else {
        world->portal_doors = NULL;
    }
    CheckOverflow(world);
    return 1;
}

extern "C" int ConfigureForceSfx(WORLDINFO *world, char *text) {
    int groups_done[208];
    char start[64];
    char key[64];
    char end[64];
    char name[64];
    GIZFORCE *force;
    GIZFORCE *other;
    char *body;
    char *next;
    char *pos;
    char *section_end;
    int length;
    int sfx_length;
    int count;
    int i;
    char saved;

    memset(groups_done, 0, sizeof(groups_done));
    if (text == NULL) {
        return 0;
    }
    NuStrCpy(start, "forcesfx_start");
    NuStrCpy(end, "forcesfx_end");
    for (i = 0; i < world->force_count; i++) {
        GIZFORCE *reset = &world->forces[i];
        reset->process_sfx = -1;
        reset->complete_sfx = -1;
        reset->return_sfx = -1;
    }
    text = NuStrIStr(text, start);
    while (text != NULL) {
        body = text + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            pos = body;
            while (1) {
                NuStrCpy(key, "forcename=\"");
                length = NuStrLen(key);
                if (pos == NULL) {
                    break;
                }

                pos = NuStrIStr(pos, key);
                if (pos == NULL) {
                    continue;
                }
                next = pos + length;
                count = ExtractConfigString(next, name, 21, 0, 0, 0);
                if (count > 0) {
                    force = FindForceObject(world, name, NULL);
                    pos += NuStrLen(name) + length;
                    if (force != NULL) {
                        NuStrCpy(key, "processsfx=\"");
                        sfx_length = NuStrLen(key);
                        if (pos != NULL) {
                            pos = NuStrIStr(pos, key);
                            if (pos != NULL && ExtractConfigString(pos + sfx_length, name, 31, 0, 0, 0) > 0) {
                                force->process_sfx = -1;
                                force->process_sfx = GetSfxId(name);
                                pos += NuStrLen(name) + sfx_length;
                            }
                        }
                        NuStrCpy(key, "completesfx=\"");
                        sfx_length = NuStrLen(key);
                        if (pos != NULL) {
                            pos = NuStrIStr(pos, key);
                            if (pos != NULL && ExtractConfigString(pos + sfx_length, name, 31, 0, 0, 0) > 0) {
                                force->complete_sfx = -1;
                                force->complete_sfx = GetSfxId(name);
                                pos += NuStrLen(name) + sfx_length;
                            }
                        }
                        NuStrCpy(key, "returnsfx=\"");
                        sfx_length = NuStrLen(key);
                        if (pos != NULL) {
                            pos = NuStrIStr(pos, key);
                            if (pos != NULL && ExtractConfigString(pos + sfx_length, name, 31, 0, 0, 0) > 0) {
                                force->return_sfx = -1;
                                force->return_sfx = GetSfxId(name);
                                pos += NuStrLen(name) + sfx_length;
                                name[0] = '\0';
                            }
                        }
                        if (force->process_sfx != -1) {
                            AddLevelSfx(world, force->origin, NULL, force->process_sfx);
                        }
                        if (force->complete_sfx != -1) {
                            AddLevelSfx(world, force->origin, NULL, force->complete_sfx);
                        }
                        if (force->return_sfx != -1) {
                            AddLevelSfx(world, force->origin, NULL, force->return_sfx);
                        }
                        if (force->process_sfx == -1 && force->complete_sfx == -1 && !force->return_sfx) {
                            continue;
                        }
                        if (force->config->type != 1 || groups_done[force->config->group_index]) {
                            continue;
                        }
                        for (i = 0; i < force->group->count; i++) {
                            other = force->group->forces[i];
                            if (other != force) {
                                if (other->process_sfx == -1 && force->process_sfx != -1) {
                                    other->process_sfx = force->process_sfx;
                                }
                                if (other->complete_sfx == -1 && force->complete_sfx != -1) {
                                    other->complete_sfx = force->complete_sfx;
                                }
                                if (other->return_sfx == -1 && force->return_sfx != -1) {
                                    other->return_sfx = force->return_sfx;
                                }
                            }
                        }
                        groups_done[force->config->group_index] = 1;
                    }
                } else {
                    pos = next + count + 1;
                }
            }
            *section_end = saved;
            text = section_end + NuStrLen(end);
        } else {
            text += NuStrLen(start);
        }
        text = NuStrIStr(text, start);
    }
    return 1;
}

extern "C" int ConfigureTubes(WORLDINFO *world, char *text) {
    char start[64];
    char key[64];
    char end[64];
    char name[64];
    int values[2];
    NUGSPLINE *spline;
    TUBE *tube;
    char *body;
    char *cursor;
    char *next;
    char *section_end;
    float speed;
    int length;
    int i;
    char saved;

    if (text == NULL) {
        return 0;
    }
    tube = (TUBE *)world->giz_buffer.voidptr;
    world->tubes = tube;
    NuStrCpy(start, "tube_start");
    NuStrCpy(end, "tube_end");
    text = NuStrIStr(text, start);
    while (text != NULL) {
        body = text + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            NuStrCpy(key, "spline=\"");
            text = NuStrIStr(body, key);
            if (text != NULL) {
                length = NuStrLen(key);
                if (ExtractConfigString(text + length, name, 127, 0, 0, 0) > 0) {
                    spline = NuSplineFind(world->current_gscn, name);
                    if (spline != NULL && (spline->len == 3 || spline->len == 5)) {
                        if (length < 15) {
                            NuStrCpy(tube->name, name);
                        }
                        tube->x = ((NUVEC *)spline->pts)[1].x;
                        tube->z = ((NUVEC *)spline->pts)[1].z;
                        tube->bottom = ((NUVEC *)spline->pts)[1].y;
                        tube->top = ((NUVEC *)spline->pts)[2].y;
                        tube->radius_squared = NuVecXZDistSqr(&((NUVEC *)spline->pts)[1], (NUVEC *)spline->pts, NULL);
                        tube->active = 0;
                        if (GetSettingF(body, "speed=", &speed)) {
                            tube->rise_speed = speed;
                        } else {
                            tube->rise_speed = 1.0f;
                        }
                        tube->force = NULL;
                        NuStrCpy(key, "trigger_force=\"");
                        text = NuStrIStr(body, key);
                        if (text != NULL && ExtractConfigString(text + NuStrLen(key), name, 63, 0, 0, 0) > 0) {
                            tube->force = FindForceObject(world, name, NULL);
                        }
                        tube->chain[0] = -1;
                        tube->chain[1] = -1;
                        cursor = body;
                        NuStrCpy(key, "trigger_chain=");
                        length = NuStrLen(key);
                        i = 0;
                        while (i < 2) {
                            text = NuStrIStr(cursor, key);
                            if (text == NULL) {
                                break;
                            }
                            next = text + length;
                            if (ExtractMultipleInts(next, values, 2) == 2 && values[0] >= 1 && values[0] <= 64 && values[1] >= 1 &&
                                values[1] <= 127) {
                                tube->chain[i] = values[0] - 1;
                                tube->chain_phase[i] = values[1] - 1;
                                i++;
                            }
                            cursor = next;
                        }
                        tube++;
                        world->tube_count++;
                    }
                }
            }
            *section_end = saved;
            text = section_end + NuStrLen(end);
        } else {
            text += NuStrLen(start);
        }
        text = NuStrIStr(text, start);
    }
    if (world->tube_count > 0) {
        world->giz_buffer.intaddr = ((int)tube + 15) & ~15;
    } else {
        world->tubes = NULL;
    }
    CheckOverflow(world);
    return 1;
}

extern "C" int ConfigureSfxRemove(WORLDINFO *world, char *text) {
    char start[64];
    char end[64];
    char name[64];
    char *body;
    char *next;
    char *section_end;
    int sfx;
    int i;
    char saved;

    if (text == NULL) {
        return 0;
    }
    NuStrCpy(start, "sfxremove_start");
    NuStrCpy(end, "sfxremove_end");
    SfxBitsSetAll(world->sfx_remove.bits);
    text = NuStrIStr(text, start);
    while (text != NULL) {
        body = text + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            while (*body != '\0') {
                while (*body == '\t' || *body == '\n' || *body == '\r' || *body == ' ') {
                    body++;
                }
                i = 0;
                while ((*body >= 'a' && *body <= 'z') || (*body >= 'A' && *body <= 'Z') || (*body >= '0' && *body <= '9') || *body == '_' ||
                       *body == '-') {
                    if (i >= 63) {
                        break;
                    }
                    name[i++] = *body++;
                }
                name[i] = '\0';
                sfx = GetSfxId(name);
                if (sfx != -1) {
                    SetSfxBitTab_Off(&world->sfx_remove, sfx);
                }
            }
            *section_end = saved;
            text = section_end + NuStrLen(end);
        } else {
            text += NuStrLen(start);
        }
        text = NuStrIStr(text, start);
    }
    return 1;
}

extern "C" void ConfigureAreaResidents(VARIPTR *buffer) {
    char name[64];
    char path[256];
    char start[64];
    char key[64];
    char end[64];
    AREA_DATA *area = AData;
    char *text;
    char *body;
    char *next;
    char *section_end;
    int value;
    int length;
    int name_length;
    int count;
    int id;
    int i;
    int j;
    char saved;

    buffer->intaddr = (buffer->intaddr + 3) & ~3;
    for (i = 0; i < AREA_COUNT; i++, area++) {
        area->free_play_characters = NULL;
        if (i == AREA_COUNT - 1) {
            continue;
        }
        if (area->flags & 2) {
            continue;
        }
        NuStrCpy(path, "levels\\");
        NuStrCat(path, area->dir);
        NuStrCat(path, "\\");
        NuStrCat(path, area->file);
        NuStrCat(path, ".txt");
        length = NuFileLoadBuffer(path, g_unk03724420, sizeof(g_unk03724420));
        if (length <= 0) {
            continue;
        }
        g_unk03724420[length] = '\0';
        length = StripComments(g_unk03724420, g_unk03724420);
        g_unk03724420[length] = '\0';
        count = 0;
        NuStrCpy(start, "characters_start");
        NuStrCpy(end, "characters_end");
        text = NuStrIStr(g_unk03724420, start);
        if (text != NULL) {
            body = text + NuStrLen(start);
            next = NuStrIStr(body, start);
            section_end = NuStrIStr(body, end);
            if (section_end != NULL && (next == NULL || next >= section_end)) {
                saved = *section_end;
                *section_end = '\0';
                area->free_play_characters = (i16 *)buffer->voidptr;
                NuStrCpy(key, "character=\"");
                length = NuStrLen(key);
                text = NuStrIStr(body, key);
                while (text != NULL) {
                    name_length = ExtractConfigString(text + length, name, 63, 0, 0, 0);
                    if (name_length > 0) {
                        id = CharIDFromName(name);
                        if (id != -1) {
                            body = text + name_length + length + 1;
                            if (NuStrIStr(body, ",resident") == body) {
                                area->free_play_characters[count] = id;
                                count++;
                                body += 9;
                            }
                        } else {
                            body = text + name_length + length + 1;
                        }
                    } else {
                        body += length;
                    }
                    text = NuStrIStr(body, key);
                }
                *section_end = saved;
            }
        }
        if (area->free_play_characters != NULL) {
            if (count > 0) {
                area->free_play_characters[count] = -1;
                buffer->voidptr = &area->free_play_characters[count + 1];
            } else {
                area->free_play_characters = NULL;
            }
        }
        if (GetSettingI(g_unk03724420, "story_coins=", &value)) {
            area->buildup_target[0] = value;
        }
        if (GetSettingI(g_unk03724420, "freeplay_coins=", &value)) {
            area->buildup_target[1] = value;
        }
        if (GetSettingI(g_unk03724420, "timetrial_time=", &value)) {
            area->challenge_trial_time = value;
        }
        NuStrCpy(key, "music=\"");
        text = NuStrIStr(g_unk03724420, key);
        if (text != NULL && ExtractConfigString(text + NuStrLen(key), name, 63, 0, 0, 0) > 0) {
            area->music_index = GetMusicIndex(name, g_unk03700444, -1);
            if (area->music_index != -1) {
                for (j = 0; j < area->level_count; j++) {
                    if ((LDataList[area->levels[j]].flags & (LEVEL_STATUS | 0x422)) == 2) {
                        LDataList[area->levels[j]].music_index = area->music_index;
                        LDataList[area->levels[j]].music_other_index = area->music_index;
                    }
                }
            }
        }
    }
    buffer->intaddr = (buffer->intaddr + 3) & ~3;
}

extern "C" void ConfigureArea(int area, int level) {
    char path[128];
    char start[64];
    char key[64];
    char end[64];
    char name[64];
    char *text;
    char *body;
    char *next;
    char *section_end;
    int length;
    int count;
    int id;
    int a;
    int b;
    int i;
    char saved;

    g_unk03707960[0].model_id = -1;
    g_unk03706580 = 0;
    g_unk037065a0[0].model_id = -1;
    g_unk0370b050 = 0;
    g_unk037075e0[0].model_id = -1;
    g_unk03707788 = 0;
    g_unk0370dfa0[0].model_id = -1;
    g_unk03707998 = 0;
    g_unk03706520[0].level = -1;
    g_unk03707990 = 0;
    g_unk03700448 = area != -1 ? AData[area].music_index : -1;
    {
        i16 hunters[8];

        NuMemMove(hunters, BountyHunterIDList, sizeof(hunters));
        if (BOUNTYHUNTERIDCOUNT > 2) {
            for (i = BOUNTYHUNTERIDCOUNT * 3; i > 0; i--) {
                a = qrand() / (0xffff / BOUNTYHUNTERIDCOUNT + 1);
                b = (qrand() / (0xffff / (BOUNTYHUNTERIDCOUNT - 1) + 1) + a) % BOUNTYHUNTERIDCOUNT;
                i16 hunter = hunters[a];
                hunters[a] = hunters[b];
                hunters[b] = hunter;
            }
        }
        for (i = 0; i < BOUNTYHUNTERIDCOUNT; i++) {
            if (g_unk03707998 < 48) {
                g_unk0370dfa0[g_unk03707998].model_id = hunters[i];
                g_unk0370dfa0[g_unk03707998].count = 1;
                g_unk03707998++;
            }
            if (MissionMode && g_unk03706580 < 8) {
                g_unk03707960[g_unk03706580].model_id = hunters[i];
                g_unk03707960[g_unk03706580].count = 1;
                g_unk03706580++;
            }
        }
    }
    if (MissionMode && CurrentMission != NULL && g_unk03707998 < 48) {
        g_unk0370dfa0[g_unk03707998].model_id = CurrentMission->find_character;
        g_unk0370dfa0[g_unk03707998].count = 1;
        g_unk03707998++;
    }
    if (area != -1 && AData[area].dir != NULL && AData[area].file != NULL) {
        NuStrCpy(path, "levels\\");
        NuStrCat(path, AData[area].dir);
        NuStrCat(path, "\\");
        NuStrCat(path, AData[area].file);
        NuStrCat(path, ".txt");
    } else {
        NuStrCpy(path, "levels\\");
        NuStrCat(path, LDataList[level].dir);
        NuStrCat(path, "\\");
        NuStrCat(path, LDataList[level].name);
        NuStrCat(path, ".txt");
    }
    length = NuFileLoadBuffer(path, g_unk03724420, sizeof(g_unk03724420));
    if (length <= 0) {
        return;
    }
    g_unk03724420[length] = '\0';
    length = StripComments(g_unk03724420, g_unk03724420);
    g_unk03724420[length] = '\0';
    NuStrCpy(start, "characters_start");
    NuStrCpy(end, "characters_end");
    text = NuStrIStr(g_unk03724420, start);
    if (text != NULL) {
        body = text + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            saved = *section_end;
            *section_end = '\0';
            NuStrCpy(key, "character=\"");
            length = NuStrLen(key);
            text = NuStrIStr(body, key);
            while (text != NULL) {
                count = ExtractConfigString(text + length, name, 63, 0, 0, 0);
                if (count > 0) {
                    id = CharIDFromName(name);
                    if (id != -1) {
                        body = text + count + length + 1;
                        if (NuStrIStr(body, ",player") == body) {
                            if (!MissionMode && g_unk03706580 < 8) {
                                g_unk03707960[g_unk03706580].model_id = id;
                                g_unk03707960[g_unk03706580].count = 1;
                                g_unk03706580++;
                            }
                            if (g_unk0370b050 < 48) {
                                g_unk037065a0[g_unk0370b050].model_id = id;
                                g_unk037065a0[g_unk0370b050].count = 1;
                                g_unk0370b050++;
                            }
                            body += 7;
                        } else if (NuStrIStr(body, ",resident") == body) {
                            if (g_unk0370b050 < 48) {
                                g_unk037065a0[g_unk0370b050].model_id = id;
                                g_unk037065a0[g_unk0370b050].count = 1;
                                g_unk0370b050++;
                            }
                            if (g_unk03707788 < 48) {
                                g_unk037075e0[g_unk03707788].model_id = id;
                                g_unk037075e0[g_unk03707788].count = 1;
                                g_unk03707788++;
                            }
                            if (g_unk03707998 < 48) {
                                g_unk0370dfa0[g_unk03707998].model_id = id;
                                g_unk0370dfa0[g_unk03707998].count = 1;
                                g_unk03707998++;
                            }
                            body += 9;
                        } else if (NuStrIStr(body, ",cutscene") == body) {
                            if (g_unk0370b050 < 48) {
                                g_unk037065a0[g_unk0370b050].model_id = id;
                                g_unk037065a0[g_unk0370b050].count = 0;
                                g_unk0370b050++;
                            }
                            body += 9;
                        }
                    } else {
                        body = text + count + length + 1;
                    }
                } else {
                    body += length;
                }
                text = NuStrIStr(body, key);
            }
            *section_end = saved;
        }
    }
    if (g_unk03706580 == 0) {
        id = g_unk037065a0[0].model_id != -1 ? g_unk037065a0[0].model_id : g_unk037075e0[0].model_id != -1 ? g_unk037075e0[0].model_id : -1;
        if (id != -1) {
            g_unk03707960[0].model_id = id;
            g_unk03707960[0].count = 0;
            g_unk03707960[1].model_id = id;
            g_unk03707960[1].count = 0;
            g_unk03707960[2].model_id = -1;
            g_unk03706580 = 2;
        }
    } else if (g_unk03706580 == 1) {
        g_unk03707960[1].model_id = g_unk03707960[0].model_id;
        g_unk03707960[1].count = 1;
        g_unk03706580 = 2;
    }
    g_unk037065a0[g_unk0370b050].model_id = -1;
    g_unk037075e0[g_unk03707788].model_id = -1;
    g_unk0370dfa0[g_unk03707998].model_id = -1;
    g_unk03707960[g_unk03706580].model_id = -1;
    for (i = 0; i < g_unk03706580; i++) {
        g_unk03706680[i] = g_unk03707960[i].model_id;
    }
    g_unk03706680[i] = -1;
    if (area == -1) {
        return;
    }
    NuStrCpy(start, "streaming_start");
    NuStrCpy(end, "streaming_end");
    text = NuStrIStr(g_unk03724420, start);
    if (text != NULL) {
        body = text + NuStrLen(start);
        next = NuStrIStr(body, start);
        section_end = NuStrIStr(body, end);
        if (section_end != NULL && (next == NULL || next >= section_end)) {
            char names[3][64];
            char *values[3];

            saved = *section_end;
            *section_end = '\0';
            NuStrCpy(key, "streaming=\"");
            length = NuStrLen(key);
            text = NuStrIStr(body, key);
            while (text != NULL) {
                values[0] = names[0];
                values[1] = names[1];
                values[2] = names[2];
                count = ExtractMultipleStrings(text + length, values, 63, 3, &text);
                if (count >= 2) {
                    g_unk03706520[g_unk03707990].level = FindLevel(names[0], area);
                    if (g_unk03706520[g_unk03707990].level != -1) {
                        g_unk03706520[g_unk03707990].unknown_2 = FindLevel(names[1], area);
                        if (g_unk03706520[g_unk03707990].unknown_2 != -1) {
                            g_unk03706520[g_unk03707990].unknown_4 = -1;
                            if (count >= 3) {
                                g_unk03706520[g_unk03707990].unknown_4 = FindLevel(names[2], area);
                            }
                            if (g_unk03706520[g_unk03707990].unknown_4 == -1) {
                                g_unk03706520[g_unk03707990].unknown_4 = g_unk03706520[g_unk03707990].unknown_2;
                            }
                            g_unk03707990++;
                        }
                    }
                    body = text;
                } else {
                    body += length;
                }
                text = NuStrIStr(body, key);
            }
            *section_end = saved;
        }
    }
    g_unk03706520[g_unk03707990].level = -1;
}
