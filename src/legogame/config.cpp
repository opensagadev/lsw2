// from saga-pc src/legoapi/charconfig.cpp
#include "legoapi/characters.h"
#include "legoapi/world.h"

extern "C" {
#include "gameapi/ai/aisys/socksys.h"
#include "gameapi/gamelib/audio.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
}

#include <stdio.h>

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

extern float g_unk0063c0a4;
extern float g_unk0063c0a8;
extern struct nusound_filename_info_s *g_unk03700444;

char *g_unk00660d08;
char *g_unk00660c7c;

int g_unk00660c78;
int g_unk00660c80;
CHARACTERDATA *g_unk00660c84;
int g_unk00660c88;
int g_unk00660c8c;
int g_unk00660c90;
int g_unk00660c94;
int g_unk00660c98;
PLAYERCHARACTERCONFIG *g_unk00660c9c;

volatile WORLDINFO *g_unk03724400;
volatile LEVELDATA *levelconfig_ldata;
char g_unk03724420[0x11800];

extern "C" int GetMusicIndex(char *name, struct nusound_filename_info_s *music, int count);

static __inline float CharConfigAbsFloat(float value) {
    unsigned int bits = *(unsigned int *)&value & 0x7fffffff;
    return *(float *)&bits;
}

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

    g_unk00660d08 = NuStrIStr(text, name);
    found = g_unk00660d08;
    if (found) {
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
    if (found) {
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

    for (; i < max; i++) {
        char c = text[i];
        if (c == '"') {
            break;
        }
        if (!any && !(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9') && c != '_' && !(spaces && c == ' ') &&
            !(slashes && c == '\\')) {
            break;
        }
        dest[i] = text[i];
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
        length = IntFromString(text, values);
        if (length != 0) {
            text += length;
            count++;
            values++;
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
        length = FloatFromString(text, values);
        if (length != 0) {
            text += length;
            count++;
            values++;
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
            text -= 2;
        }
        *end = text;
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

extern "C" void ConfigureLevelBeforeLoad(volatile WORLDINFO *world) {
    int value;
    int loaded = world->current_level->flags & LEVEL_CONFIG_LOADED;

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
        for (i = 0; i < 0x20; i++) {
            g_unk03724400->sock_sys->socks[i].cam_pos_seek = levelconfig_ldata->cam_pos_seek;
        }
    }
}

static void LC_camang_seek(int value, float fvalue) {
    int i;

    levelconfig_ldata->cam_angle_seek = value;
    if (g_unk03724400->sock_sys != NULL) {
        for (i = 0; i < 0x20; i++) {
            g_unk03724400->sock_sys->socks[i].cam_angle_seek = levelconfig_ldata->cam_angle_seek;
        }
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
    levelconfig_ldata->flags = levelconfig_ldata->flags | LEVEL_METAL;
}

static void LC_double_score(int value, float fvalue) {
    levelconfig_ldata->flags = levelconfig_ldata->flags | LEVEL_DOUBLE_SCORE;
}

static void LC_flat_terrain(int value, float fvalue) {
    levelconfig_ldata->flags = levelconfig_ldata->flags | LEVEL_FLAT_TERRAIN;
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
    levelconfig_ldata->music_index = levelconfig_ldata->music_other_index = LC_getmusicid((char *)value);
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

static void CC_mass(int value, float fvalue) {
    g_unk00660c84->scaled_radius = fvalue;
}

static void CC_radius(int value, float fvalue) {
    fvalue = CharConfigAbsFloat(fvalue);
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
        g_unk00660c9c->stop_speed = CharConfigAbsFloat(fvalue);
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
    g_unk00660c9c->layer_distance_medium = CharConfigAbsFloat(fvalue);
}

static void CC_lowres_swapdist(int value, float fvalue) {
    g_unk00660c9c->layer_distance_low = CharConfigAbsFloat(fvalue);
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
        g_unk00660c9c->loop_height = CharConfigAbsFloat(fvalue);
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

extern "C" CONFIGENTRY *Unk_InlineUser_00412960(int which, char *text) {
    CONFIGENTRY *entry;
    char *pos;

    for (entry = which ? g_unk0063c168 : g_unk0063c2f8; entry->name != NULL; entry++) {
        pos = NuStrIStr(text, entry->name);
        if (pos != NULL && !StringWithin(pos, text, "sock_start", "sock_end") && !StringWithin(pos, text, "anim_start", "anim_end")) {
            if (entry->func != CC_blaster || FUN_0040ec70(entry->name, pos, text)) {
                return entry;
            }
        }
    }
    return NULL;
}
