// from saga-pc src/legogame/creature.cpp
#include "legoapi/cutscenes.h"
#include "legoapi/gameobject.h"
#include "legoapi/gamepads.h"
#include "legoapi/world.h"
#include "legogame/torpedo.h"

extern "C" {
#include "gameapi/gamelib/apiobject.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/nuportal.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
}

#include <string.h>

/* A pseudo random number from 0 to n - 1. */
#define RANDOM(n) (qrand() / (0xffff / (n) + 1))

#define MAX_CHARACTERS 240
#define MAX_PLAYERS 8
#define MAX_SHADOW_LOCATORS 5
#define MAX_LOCATORS 16
#define MAX_CHARACTER_ANIMS 0x8e

#define NO_TERRAIN 2000000.0f

#define CHARACTER_NAME_NONE (-1)

typedef struct ICONLIST_s {
    i16 character;
    i16 load;
} ICONLIST;

typedef struct ANIMREDIRECT_s {
    char *name;
    i16 action_id;
} ANIMREDIRECT;

typedef struct OBJTAB_s {
    char *name;
    int kind;
} OBJTAB;

typedef struct TERSURFACE_s {
    unsigned char unknown_00[6];
    unsigned char flags;
    unsigned char unknown_07;
} TERSURFACE;

#define TERSURFACE_REFLECTIVE 2

typedef struct player_coin_packet_s {
    int coins;
} PLAYERCOINPACKET;

extern "C" {
    extern CHARACTERDATA g_unk0063caf0[MAX_CHARACTERS];
    extern PLAYERCHARACTERCONFIG g_unk0063c9d0;
    extern OBJTAB g_unk00643d3c[];
    extern TERSURFACE g_unk00645630[];
    extern unsigned char g_unk00640fb8[5];
    extern unsigned char g_unk00640fc0[5];
    extern unsigned char g_unk00640fc8[3];
    extern unsigned char g_unk00640fcc[3];
    extern unsigned char g_unk00640fd0[3];
    extern unsigned char g_unk00640fd4[3];
    extern unsigned char g_unk00640fd8[3];
    extern unsigned char g_unk00640fdc[3];
    extern unsigned char g_unk00640fe0[3];
    extern unsigned char g_unk00640fe4[3];
    extern unsigned char g_unk00640fe8[3];
    extern unsigned char g_unk00640fec[3];
    extern unsigned char g_unk00640ff0[3];
    extern ANIMREDIRECT g_unk00640e70[];
    extern int g_unk0063c9b8;
    extern int g_unk0066cd10;
    extern VARIPTR g_unk0066a3ec;
    extern VARIPTR g_unk0066a3f0;
    extern VARIPTR g_unk0066a3dc;
    extern VARIPTR g_unk0066a3e0;
    extern int g_unk0066a24c;
    extern int g_unk03706254;
    extern int HIGHGAMEOBJECT;
    extern GAMEOBJECT *Obj;
    extern GAMEOBJECT *Player[MAX_PLAYERS];
    extern GAMEOBJECT *player;
    extern GAMEOBJECT *player2;
    extern int g_unk00661b84;
    extern int g_unk03707460[];
    extern NUVEC *g_unk037079a0[MAX_PLAYERS];
    extern u16 g_unk03707530[MAX_PLAYERS];
    extern NUMTX *g_unk03735f80;
    extern float FRAMETIME;
    extern float DEFAULTFPS;
    extern float g_unk037519cc;
    extern NUVEC g_unk03751a30;
    extern u16 g_unk0370fe08;
    extern u16 g_unk0370fe0a;
    extern NUVEC v000;
    extern NUVEC g_unk00643954;
    extern float g_unk037789e4;

    int qrand(void);
    float GameShadow(void *object, NUVEC *position, float height, int flags);
    int ShadowInfo(void);
    int EShadowInfo(void);
    void FindAnglesZX(NUVEC *normal, i16 *, i16 *);
    void NuRndrAddShadow(NUVEC *position, float radius, int alpha, int xrot, int yrot, int zrot);
    void ReleaseSpecialAttack(GAMEOBJECT *obj);
    void ReleaseForce(GAMEOBJECT *obj, int);
    void ReleaseEat(GAMEOBJECT *obj);
    void ReleaseBuildIt(GAMEOBJECT *obj, int);
    void ReleasePush(GAMEOBJECT *obj);
    void ReleaseTakeOver(GAMEOBJECT *obj);
    void ResetForceGlow(PLAYERPACKET *packet);
    void NewTerrPlatformsOff(void);
    void GetSurfaceInfo(GAMEOBJECT *obj, int, float height);
    unsigned char UnderWater(GAMEOBJECT *obj);
    unsigned char IntersectWater(GAMEOBJECT *obj);
    void KillGameObject(GAMEOBJECT *obj, int how);
    void RemoveGameObject(GAMEOBJECT *obj);
    void ScaleGameObject(GAMEOBJECT *obj);
    GAMEOBJECT *GetNamedGameObject(AISYS *aisys, char *name);
    void NuSound3AddRumble(void *pad, float duration, int strength, float, float buzz);
    void Move_DEFAULT(struct GameObject_s *obj);
    void Animate_DEFAULT(struct GameObject_s *obj);
}

NUGSCN *g_unk03713120[MAX_CHARACTERS];
PLAYERCHARACTERCONFIG g_unk037135c0[MAX_CHARACTERS];
NUVEC g_unk037135a0;
int g_unk03713500[MAX_PLAYERS];
unsigned char g_unk03713520[MAX_PLAYERS];
i16 g_unk03713530[MAX_PLAYERS];
unsigned char g_unk03713540[MAX_PLAYERS];
unsigned char g_unk03713560[MAX_PLAYERS];
unsigned char g_unk037134e8[MAX_PLAYERS];
unsigned char g_unk03713108[MAX_PLAYERS];
unsigned char g_unk037135b0[MAX_PLAYERS];
unsigned char g_unk036f6050[MAX_PLAYERS];

extern "C" void InitGameCData(void) {
    int i;

    g_unk037135c0[0] = g_unk0063c9d0;
    memcpy(&g_unk037135c0[1], &g_unk037135c0[0], sizeof(g_unk037135c0) - sizeof(g_unk037135c0[0]));
    for (i = 0; i < MAX_CHARACTERS; i++) {
        g_unk0063caf0[i].game_character = &g_unk037135c0[i];
        g_unk0063caf0[i].extra_flags = 0;
        if (g_unk0063caf0[i].name_id == CHARACTER_NAME_NONE) {
            g_unk0063caf0[i].name_id = 1;
        }
        if (g_unk0063caf0[i].game_character == NULL) {
            g_unk0063caf0[i].game_character = &g_unk0063c9d0;
        }
        if (g_unk0063caf0[i].move_fn == NULL) {
            g_unk0063caf0[i].move_fn = Move_DEFAULT;
        }
        if (g_unk0063caf0[i].animate_fn == NULL) {
            g_unk0063caf0[i].animate_fn = Animate_DEFAULT;
        }
    }
}

extern "C" void LoadIconScenes(ICONLIST *list) {
    char path[0x100];
    int icon;
    int id;

    if (list) {
        for (; (id = list->character) != -1; list++) {
            if (g_unk03713120[id] == NULL && list->load) {
                icon = g_unk0063caf0[id].icon_model;
                if (icon != -1) {
                    NuStrCpy(path, "stuff\\icons\\");
                    NuStrCat(path, g_unk00643d3c[icon].name);
                    NuStrCat(path, ".gsc");
                    g_unk03713120[id] = NuGScnRead(&g_unk0066a3ec, g_unk0066a3f0, path);
                }
            }
        }
    }
}

extern "C" void DumpIconScenes(void) {
    int i;

    for (i = 0; i < MAX_CHARACTERS; i++) {
        if (g_unk03713120[i]) {
            NuGScnRemove(g_unk03713120[i]);
            g_unk03713120[i] = NULL;
        }
    }
}

static int RedirectAnim(CHARACTERANIM_CONFIG *anim, char *path) {
    int i;

    for (i = 0; g_unk00640e70[i].name; i++) {
        if (g_unk00640e70[i].action_id == anim->action_id && NuStrICmp(g_unk00640e70[i].name, anim->name) == 0) {
            NuStrCpy(path, "chars\\commonanims\\");
            NuStrCat(path, anim->name);
            anim->flags &= ~8;
            return 1;
        }
    }
    return 0;
}

extern "C" void GameLoadCharacterModels(APICHARACTERMODELLIST *list, int area) {
    int all;

    if (CutScenePlayer == NULL || area == 0x1c) {
        all = 1;
    } else {
        all = 0;
    }
    APIObjectRegisterAnimRedirect(RedirectAnim);
    g_unk0066cd10 = g_unk0063c9b8 == 0;
    if (area) {
        APILoadCharacterModels(list, area, &g_unk0066a3dc, g_unk0066a3e0, all);
    } else {
        APILoadCharacterModels(list, 0, &g_unk0066a3ec, g_unk0066a3f0, all);
    }
}

static float DropInOutScale(GAMEOBJECT *obj) {
    float angle;

    if (obj->player.character_context == 0x24) {
        angle = obj->player.context_timer / obj->player.context_duration * 16384.0f;
    } else if (obj->player.character_context == 0x25) {
        angle = obj->player.context_timer / obj->player.context_duration * 16384.0f + 16384.0f;
    } else {
        return 1.0f;
    }
    return NU_SIN_LUT((int)angle);
}

static int LocatorSkip(GAMEOBJECT *obj, int locator) {
    switch (obj->id) {
        case 0x5:
        case 0xde:
            if (locator == 6 && !AnimPlaying(&obj->anim_packet, 1, 1, 0) && !AnimPlaying(&obj->anim_packet, 4, 1, 0) &&
                !AnimPlaying(&obj->anim_packet, 0xb, 1, 0) && !AnimPlaying(&obj->anim_packet, 0x41, 1, 0)) {
                return 1;
            }
            break;
        case 0x7:
        case 0x42:
            if (locator == 5 && obj->player.saved_hitpoints < 3) {
                return 1;
            }
            break;
    }
    return 0;
}

extern "C" void UpdateLocatorShadows(void) {
    GAMEOBJECT *obj = Obj;
    CHARACTER_SHADOW_RESET_SLOT *shadow;
    NUMTX *locator;
    NUVEC position;
    float height;
    float ground;
    int animation;
    int surface;
    int count;
    int i;
    int j;

    for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
        if ((obj->flags_1fc_word & 1) && (obj->flags_1fc_word & 0x1000) && !obj->dead &&
            !(obj->character_data->model_flags & CHARACTER_MODEL_COMPLEX_SHADOW) && obj->use_model_origin &&
            obj->character_data->game_character->shadow_locators && obj->model_draw_result && obj->player.character_context != 0x3d &&
            obj->player.character_context != 0x3b && !(obj->shadow_opacity <= 0.0f)) {
            obj->shadow_joint_mask = obj->character_data->game_character->shadow_locators;
            if (obj->character_data->game_character->shadow_radius < 99.0f) {
                obj->shadow_radius = obj->character_data->game_character->shadow_radius;
            } else {
                obj->shadow_radius = obj->character_data->collision_radius;
            }
            if (obj->id == 0x3c && ((animation = CurrentAnim(&obj->anim_packet)) == 3 || animation == 5)) {
                obj->shadow_joint_mask = 0x20;
                obj->shadow_radius = obj->character_data->collision_radius;
            }
            count = 0;
            shadow = obj->player.shadows.shadows;
            locator = obj->player.locator_matrices;
            for (j = 0; j < MAX_LOCATORS && count < MAX_SHADOW_LOCATORS; j++, locator++) {
                if ((obj->shadow_joint_mask & (1 << j)) && obj->character_model->points_of_interest[j] && !LocatorSkip(obj, j)) {
                    shadow->position.x = locator->_30;
                    shadow->position.z = locator->_32;
                    if (obj->flags_1fc & 0x10) {
                        shadow->position.y = obj->floor_height;
                        shadow->opacity = 1.0f;
                        shadow->x_rotation = 0;
                        shadow->z_rotation = 0;
                    } else {
                        position = *(NUVEC *)&locator->_30;
                        ground = GameShadow(obj, &position, 5.0f, -1);
                        shadow->position.y = ground;
                        if (ground != NO_TERRAIN) {
                            surface = EShadowInfo();
                            height = g_unk037519cc;
                            if (height != NO_TERRAIN && surface >= 0 && surface < 11 && (g_unk00645630[surface + 32].flags & 1) &&
                                (ground < height || locator->_31 + 0.075f < ground)) {
                                shadow->position.y = NO_TERRAIN;
                            } else {
                                shadow->opacity = g_unk03751a30.y;
                                FindAnglesZX(&g_unk03751a30, 0, 0);
                                shadow->x_rotation = g_unk0370fe0a;
                                shadow->z_rotation = g_unk0370fe08;
                            }
                        }
                    }
                    count++;
                    shadow++;
                }
            }
            for (; count < MAX_SHADOW_LOCATORS; count++) {
                obj->player.shadows.shadows[count].position.y = NO_TERRAIN;
            }
        }
    }
}

extern "C" float BlobShadowFade(NUVEC *position, float fade_near, float fade_far, float alpha) {
    NUVEC delta;
    float dist;

    if (!(alpha <= 0.0f)) {
        NuVecSub(&delta, position, (NUVEC *)&g_unk03735f80->_30);
        dist = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
        if (fade_far * fade_far > dist) {
            if (fade_near * fade_near < dist) {
                return (1.0f - (NuFsqrt(dist) - fade_near) / (fade_far - fade_near)) * alpha;
            }
            return alpha;
        }
    }
    return 0.0f;
}

extern "C" void DrawLocatorShadows(void) {
    GAMEOBJECT *obj = Obj;
    CHARACTER_SHADOW_RESET_SLOT *shadow;
    NUMTX *locator;
    NUVEC position;
    float opacity;
    float radius;
    int alpha;
    int count;
    int i;
    int j;

    for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
        if ((obj->flags_1fc_word & 1) && (obj->flags_1fc_word & 0x1000) && !obj->dead &&
            (!(obj->player.flags_e20 & 0x40) || obj->player.character_context == 0x24 || obj->player.character_context == 0x25) &&
            !(obj->character_data->model_flags & CHARACTER_MODEL_COMPLEX_SHADOW) && obj->shadow_opacity > 0.0f && obj->model_draw_result &&
            obj->shadow_joint_mask && !(obj->flags_ef0 & 0x800000) && obj->player.character_context != 0x3d &&
            obj->player.character_context != 0x3b) {
            if (obj->character_data->game_character->blob_shadow_alpha < 0xff) {
                alpha = obj->character_data->game_character->blob_shadow_alpha;
            } else {
                alpha = WORLD->current_level->blob_shadow_alpha;
            }
            if (alpha > 0) {
                radius = obj->shadow_radius;
                if (radius > 0.0f) {
                    opacity = alpha * obj->shadow_opacity;
                    radius = DropInOutScale(obj) * (radius * obj->origin_scale);
                    count = 0;
                    shadow = obj->player.shadows.shadows;
                    locator = obj->player.locator_matrices;
                    for (j = 0; j < MAX_LOCATORS && count < MAX_SHADOW_LOCATORS; j++, locator++) {
                        if ((obj->shadow_joint_mask & (1 << j)) && obj->character_model->points_of_interest[j] && !LocatorSkip(obj, j)) {
                            if (shadow->position.y != NO_TERRAIN && shadow->opacity > 0.0f && locator->_31 + 0.025f >= shadow->position.y) {
                                position.x = shadow->position.x;
                                position.y = shadow->position.y + 0.005f;
                                position.z = shadow->position.z;
                                NuRndrAddShadow(&position, radius, (int)(shadow->opacity * opacity), shadow->x_rotation, 0,
                                                shadow->z_rotation);
                            }
                            count++;
                            shadow++;
                        }
                    }
                }
            }
        }
    }
}

static void MOSEISLEYCITIZEN_Set(GAMEOBJECT *obj) {
    obj->layer_mask = 0;
    obj->layer_mask |= 1 << g_unk00640fb8[RANDOM(5)];
    obj->layer_mask |= 1 << g_unk00640fc0[RANDOM(5)];
    obj->layer_mask |= 1 << g_unk00640fc8[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fcc[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fd0[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fd4[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fd8[RANDOM(3)];
}

static void CANTINAALIEN_Set(GAMEOBJECT *obj) {
    obj->layer_mask = 0;
    obj->layer_mask |= 1 << g_unk00640fdc[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fe0[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fe4[RANDOM(3)];
}

static void CLOUDCITYCITIZEN_Set(GAMEOBJECT *obj) {
    obj->layer_mask = 0;
    obj->layer_mask |= 1 << g_unk00640fe8[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640fec[RANDOM(3)];
    obj->layer_mask |= 1 << g_unk00640ff0[RANDOM(3)];
    obj->flags_ef4_bit_8 = obj->layer_mask >> 7;
}

extern "C" NUVEC *PlayerStartPos(GAMEOBJECT *obj) {
    int i;

    if (obj->player_index >= 0 && obj->player_index < MAX_PLAYERS) {
        i = obj->player_index;
    } else {
        i = obj->object_id;
    }
    if (obj->player_index != -1) {
        obj->flags_ef4 |= 8;
    }
    i %= MAX_PLAYERS;
    if (g_unk037079a0[i]) {
        return g_unk037079a0[i];
    }
    return g_unk037079a0[0];
}

extern "C" int PlayerStartYRot(GAMEOBJECT *obj) {
    int i;

    if (WORLD->player_starts) {
        if (obj->player_index >= 0 && obj->player_index < MAX_PLAYERS) {
            i = obj->player_index;
        } else {
            i = obj->object_id;
        }
        obj->pitch_angle = 0;
        obj->movement_angle = obj->facing_angle = obj->movement_facing_angle = g_unk03707530[i];
        obj->roll_angle = 0;
        return 1;
    }
    return 0;
}

extern "C" void ClearPlayerContext(GAMEOBJECT *obj, int release_takeover) {
    ReleaseSpecialAttack(obj);
    ReleaseForce(obj, 0);
    ReleaseEat(obj);
    ReleaseBuildIt(obj, 0);
    ReleasePush(obj);
    if (release_takeover) {
        ReleaseTakeOver(obj);
    }
    obj->player.tag_flags &= ~6;
}

extern "C" void ResetPlayerContexts(PLAYERPACKET *packet) {
    packet->unknown_5b8[2] = 0.0f;
    packet->tag_player_index = -1;
    packet->unknown_5fc = 0.0f;
    if (packet->flags_e20 & 0x80000) {
        packet->weapon_scale = 1.0f;
    } else {
        packet->weapon_scale = 0.0f;
    }
    packet->weapon_draw_state = 0;
    packet->weapon_scale_rate = 5.0f;
    packet->shield_scale = 0.0f;
    packet->communicate_blend = 0.0f;
    packet->character_context = CHARACTER_CONTEXT_NONE;
    packet->jump_sequence = 0;
    packet->jump_reentry_timer = 0.0f;
    packet->action_movement_state = 0;
    packet->gizforce_target = NULL;
    packet->pad->runtime_flags &= ~4;
    packet->pad->runtime_flags &= ~0x10;
    packet->flags_e20 &= ~0x800;
    packet->force_action_target = 0;
    packet->spawn_state = 0;
    packet->combo_style = qrand() / 0x8000;
    packet->queued_context_animation = 0;
    packet->quick_shoot_timer = 0.0f;
    packet->torpedo_fire_cooldown = 0.0f;
    packet->combo_stage = 0;
    packet->jump_variant_state = 0;
    packet->shield_timer = 0.0f;
    packet->engine_level = 0.0f;
    packet->fall_animation_timer = 0.0f;
    packet->rider = NULL;
    packet->platform_push_timer = 0.0f;
    packet->block_cooldown = 0.0f;
    packet->previous_block_animation = -1;
    packet->held_movement_animation = -1;
    packet->released_movement_animation = -1;
}

extern "C" void ResetPlayerPacket(PLAYERPACKET *packet) {
    int i;

    packet->movement_lean_angle = 0;
    packet->secondary_lean_angle = 0;
    packet->tertiary_lean_angle = 0;
    packet->ground_contact_grace_timer = 0.0f;
    packet->delayed_turn_timer = 0.0f;
    ResetPlayerContexts(packet);
    packet->pad->buttons_held = 0;
    packet->pad->buttons_pressed = 0;
    packet->pad->left_held = 0;
    packet->pad->left_pressed = 0;
    packet->pad->left_previous = 0;
    packet->pad->right_held = 0;
    packet->pad->right_pressed = 0;
    packet->pad->right_previous = 0;
    packet->pad->rumble.intensity = 0.0f;
    packet->pad->rumble.amount = 0.0f;
    packet->pad->rumble.decay_duration = 0.0f;
    packet->pad->rumble.duration = 0.0f;
    packet->pad->runtime_flags &= ~2;
    packet->pad->runtime_flags &= ~4;
    packet->pad->runtime_flags &= ~0x10;
    packet->force_action_target = 0;
    packet->flags_e20 &= ~0x800;
    packet->pad->operator_data = NULL;
    for (i = 0; i < MAX_SHADOW_LOCATORS; i++) {
        packet->shadows.shadows[i].position.y = NO_TERRAIN;
    }
    for (i = 0; i < 4; i++) {
        packet->sabre_streaks[i][0] = NULL;
        packet->sabre_streaks[i][1] = NULL;
    }
    packet->unknown_68f = -1;
    packet->unknown_554[0] = 0;
    packet->unknown_554[1] = 0;
    packet->terrain_origin_floor_offset = 0.0f;
    packet->fall_recovery_timer = 0.0f;
    ResetForceGlow(packet);
    packet->nearby_floor_distance = NO_TERRAIN;
    packet->flags_e20 &= ~1;
    packet->pre_terrain_speed = 0.0f;
    packet->use_cooldown = 0.0f;
    packet->previous_block_animation = -1;
    packet->alternate_animation = qrand() < 0x8000 ? 0x26 : 0x51;
    packet->thrust_effect_scale = 0.0f;
    for (i = 0; i < 4; i++) {
        packet->effect_noise[i] = qrand() >> 8;
    }
    packet->flags_e24 &= ~0x280;
    packet->collision_target = NULL;
    packet->takeover_timer = 0.0f;
    packet->arrow_blend = 0.0f;
    packet->boundary_turn_timer = 0.0f;
    if (packet->torpedo) {
        packet->torpedo->pickup_timer = 0.8f;
    }
    packet->tag_flags &= ~6;
    packet->blade_index = -1;
}

extern "C" float FindReflectionNoPlatforms(NUVEC *position) {
    float height;
    int surface;

    NewTerrPlatformsOff();
    height = GameShadow(NULL, position, 5.0f, -1);
    if (height != NO_TERRAIN) {
        surface = ShadowInfo();
        if (surface >= 0 && surface < 32 && (g_unk00645630[surface].flags & TERSURFACE_REFLECTIVE)) {
            return height;
        }
    }
    return NO_TERRAIN;
}

extern "C" void InitPlayerShadow(GAMEOBJECT *obj) {
    float height;

    height = GameShadow(obj, &obj->position, 5.0f, -1);
    obj->floor_height = height;
    if (height != NO_TERRAIN) {
        GetSurfaceInfo(obj, 1, height);
        if (g_unk00645630[obj->floor_surface].flags & 8) {
            obj->player.surface_flag8_scale = 1.0f;
        } else {
            obj->player.surface_flag8_scale = 0.0f;
        }
        FindAnglesZX(&obj->surface_normal, 0, 0);
        obj->shadow_pitch = obj->surface_pitch = g_unk0370fe0a;
        obj->shadow_roll = obj->surface_roll = g_unk0370fe08;
    } else {
        GetSurfaceInfo(obj, 0, height);
        obj->player.surface_flag8_scale = 0.0f;
        obj->floor_surface = 0;
        obj->player.unknown_6a5[0] = 0;
        obj->surface_normal = g_unk00643954;
    }
    obj->in_water = UnderWater(obj);
    obj->water_intersects = IntersectWater(obj);
    obj->water_height = NO_TERRAIN;
    obj->ground_layer = -1;
    obj->roof_height = NO_TERRAIN;
    obj->roof_surface_id = -1;
    GetSurfaceInfo(obj, 1, obj->floor_height);
    if (!(obj->character_data->game_character->flags & CHARACTER_GAME_GHOST) && obj->reflection_height == NO_TERRAIN &&
        obj->terrain_platform_id != -1) {
        height = FindReflectionNoPlatforms(&obj->position);
        if (height != NO_TERRAIN) {
            obj->reflection_height = height;
            obj->reflection_enabled = 2;
        }
    }
}

extern "C" int SetPlayerOnSurface(GAMEOBJECT *obj, int mode) {
    int moved = 0;

    if (obj->floor_height != NO_TERRAIN) {
        if (obj->id == 0x5 || obj->id == 0xde) {
            obj->position.y -= obj->character_bottom * obj->origin_scale;
            obj->collision_position.y -= obj->character_bottom * obj->origin_scale;
        }
        if (mode == 2) {
            obj->collision_position.y = obj->initial_position.y = obj->position.y =
                obj->collision_min.y - obj->character_bottom * obj->origin_scale + 0.1f;
        }
        if (mode == 0 || !(obj->character_bottom * obj->origin_scale + obj->position.y > obj->floor_height + 0.1f)) {
            obj->collision_position.y = obj->initial_position.y = obj->position.y =
                obj->floor_height - obj->character_bottom * obj->origin_scale + 0.1f;
            moved = 1;
        }
        obj->velocity.y = -1.0f;
    }
    return moved;
}

extern "C" int CanPullLevers(int id) {
    if (id == 0x37 || id == 0x3b) {
        return 0;
    }
    if (g_unk0063caf0[id].model_flags & (CHARACTER_MODEL_JEDI | CHARACTER_MODEL_BLASTER | CHARACTER_MODEL_TELEPORT)) {
        if (id == 0xc0 || id == 0xdc) {
            return 0;
        }
    } else if (id != 0x61 && id != 0xb4 && id != 0xbd && id != 0xbb && id != 0x44 && id != 0x58 && id != 0x59) {
        return 0;
    }
    return 1;
}

extern "C" void AutoSetAICapabilities(GAMEOBJECT *obj) {
    obj->ai_packet.capabilities = obj->character_data->ai_path_capabilities | 0x20000040;
    if (obj->flags_1f8 & 1) {
        obj->ai_packet.capabilities |= 0x100;
    } else if (!(obj->flags_1f8 & 4)) {
        obj->ai_packet.capabilities |= 0x80;
    }
    if (!(obj->character_data->model_flags & CHARACTER_MODEL_CANNOT_BIG_JUMP) &&
        (obj->character_data->model_flags & CHARACTER_MODEL_JEDI)) {
        obj->ai_packet.capabilities |= 0x1000;
    }
    if (obj->character_data->model_flags & CHARACTER_MODEL_JEDI) {
        obj->ai_packet.capabilities |= 3;
    }
    if (obj->character_data->model_flags & CHARACTER_MODEL_TELEPORT) {
        obj->ai_packet.capabilities |= 0x10;
    }
    if (obj->character_data->model_flags & CHARACTER_MODEL_ASTROMECH) {
        obj->ai_packet.capabilities |= 4;
    }
    if (obj->character_data->model_flags & CHARACTER_MODEL_ZIPUP) {
        obj->ai_packet.capabilities |= 8;
    }
    if (obj->character_data->model_flags & CHARACTER_MODEL_BLASTER) {
        obj->ai_packet.capabilities |= 1;
    }
    if (obj->character_data->model_flags & CHARACTER_MODEL_VEHICLE) {
        obj->ai_packet.capabilities |= 0x10000;
    }
    if ((obj->character_data->model_flags & (CHARACTER_MODEL_JEDI | CHARACTER_MODEL_BLASTER)) ||
        (obj->character_data->game_character->flags & CHARACTER_GAME_CAN_TAKE_OVER)) {
        obj->ai_packet.capabilities |= 0x8000;
    }
    if (obj->player_index != -1) {
        obj->ai_packet.capabilities |= 0x20000;
    }
}

extern "C" void ResetPlayerAI(GAMEOBJECT *obj) {
    obj->ai_packet.icnx_from = NULL;
    obj->ai_packet.icnx_to = NULL;
    obj->ai_packet.anim_override[0] = -1;
    obj->ai_packet.anim_override[1] = -1;
    obj->ai_packet.jumptonode = NULL;
    obj->helper_type = 0;
    obj->helper_wait = 0;
    obj->special_move_timer = 0.0f;
    obj->flags_ef0 &= ~0x40000;
    obj->ai_packet.flags &= ~0x260;
    obj->ai_packet.stuck_cnx_flags = 0;
    obj->route_frame_state = 0;
    if (obj->id == 0x9c) {
        obj->flags_1fc_word |= 0x20000;
    }
    memset(&obj->ai_packet.pathinfo, 0, sizeof(obj->ai_packet.pathinfo));
    obj->ai_packet.insidenodeix = -1;
    obj->ai_packet.current_route = 0xff;
    obj->ai_packet.next_route = 0;
    AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)obj, &obj->ai_packet, 0xff, 1);
}

extern "C" void DeactivateGameObject(GAMEOBJECT *obj) {
    if (obj) {
        if (obj->player.rider) {
            if (obj->flags_1f8 & 0x4000) {
                ReleaseTakeOver(obj);
            } else {
                KillGameObject(obj->player.rider, 4);
            }
        }
        obj->flags_1fc_word &= ~0x1000;
        if (obj->ai_packet.creatdataix != 0xff && AIScriptSetBaseScriptStateByName(&obj->ai_packet.processor, "InActive")) {
            obj->ai_packet.state = 0;
            WORLD->ai_sys->creatures[obj->ai_packet.creatdataix].activate_type = 2;
        } else {
            obj->ai_packet.state = 4;
        }
    }
}

extern "C" void DeactivateCharacter(char *name) {
    GAMEOBJECT *obj;

    if (name) {
        obj = GetNamedGameObject(WORLD->ai_sys, name);
        if (obj && !g_unk03706254 && (!g_unk0066a24c || (obj->flags_1f8 & 0x400))) {
            DeactivateGameObject(obj);
        }
    }
}

extern "C" void SetGameObjectCharacterData(GAMEOBJECT *obj) {
    obj->origin_scale = obj->character_data->model_scale;
    obj->collision_radius_unscaled = obj->character_data->collision_radius;
    obj->character_bottom = obj->character_data->bottom;
    obj->character_top = obj->character_data->top;
    ScaleGameObject(obj);
}

extern "C" void SetTransparentFlag(GAMEOBJECT *obj) {
    if (obj->character_data->game_character->flags & CHARACTER_GAME_GHOST) {
        obj->flags_1f8 |= 0x20000;
    } else {
        obj->flags_1f8 &= ~0x20000;
    }
}

extern "C" void SetHitPoints(GAMEOBJECT *obj, int hitpoints) {
    obj->current_hp = hitpoints;
    if (obj->current_hp > obj->max_hitpoints) {
        obj->current_hp = obj->max_hitpoints;
    }
}

extern "C" int MakePlayerList(int nplayers) {
    GAMEOBJECT *obj;
    int count = 0;
    int i;

    for (i = 0; i < nplayers; i++) {
        obj = Player[i];
        if (obj) {
            if (g_unk00661b84 == 1) {
                g_unk03713530[count] = g_unk03707460[i];
            } else if (g_unk00661b84 != 2) {
                g_unk03713530[count] = obj->id;
            }
            g_unk03713560[count] = obj->player_controlled;
            if (obj->player.character_context != 6 && obj->player.weapon_draw_state != 2 &&
                ((obj->player.flags_e20 & 0x80000) || obj->player.weapon_draw_state != 0)) {
                g_unk03713520[count] = 1;
            } else {
                g_unk03713520[count] = 0;
            }
            if (obj->player.coin_packet) {
                g_unk03713500[count] = obj->player.coin_packet->coins;
            } else {
                g_unk03713500[count] = 0;
            }
            g_unk037134e8[count] = obj->player.jump_variant_state == 1;
            if (obj->dead) {
                g_unk03713108[count] = obj->max_hitpoints;
                g_unk03713540[count] = 4;
            } else {
                g_unk03713108[count] = obj->current_hp;
                g_unk03713540[count] = obj->player.saved_hitpoints;
            }
            g_unk037135b0[count] = obj->unknown_f38;
            if (obj->player.torpedo) {
                g_unk036f6050[count] = obj->player.torpedo->count;
            } else {
                g_unk036f6050[count] = 0;
            }
            count++;
        }
    }
    g_unk00661b84 = 0;
    for (i = count; i < MAX_PLAYERS; i++) {
        g_unk03713530[i] = -1;
    }
    return count;
}

extern "C" void PortalCreature(GAMEOBJECT *obj, int on, int flag, i16 room) {
    if (on) {
        obj->in_portal_flag = flag;
        obj->in_portal = 1;
        if (room == -1) {
            obj->portal_room = WORLD->current_gscn ? NuPortalWhichRoom(WORLD->current_gscn, &obj->collision_position) : -1;
        } else {
            obj->portal_room = room;
        }
    } else {
        obj->in_portal = 0;
    }
}

extern "C" void ClearAICreatures(void) {
    GAMEOBJECT *obj = Obj;
    int i;

    for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
        if ((obj->flags_1fc & 1) && (obj->flags_1f8 & 0x400)) {
            RemoveGameObject(obj);
        }
    }
}

extern "C" void SnapCreaturePos(GAMEOBJECT *obj, NUVEC *position, int yrot, AIPATHINFO *pathinfo, int on_surface) {
    obj->position = *position;
    obj->movement_facing_angle = obj->facing_angle = obj->movement_angle = yrot;
    obj->initial_position = obj->position;
    obj->collision_position = obj->position;
    g_unk037135a0 = obj->collision_position;
    obj->start_position = obj->collision_position;
    obj->respawn_position = obj->position;
    obj->last_safe_position = obj->position;
    obj->ai_update_position = obj->position;
    obj->velocity = v000;
    InitPlayerShadow(obj);
    if (on_surface) {
        SetPlayerOnSurface(obj, 0);
    }
    if (pathinfo) {
        obj->ai_packet.pathinfo = *pathinfo;
    } else {
        AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)obj, &obj->ai_packet, 0xff, 1);
    }
}

extern "C" void StoreProgressAICharacter(void) {
    GAMEOBJECT *obj;
    int i;

    if (WORLD->level_progress) {
        obj = Obj;
        WORLD->level_progress->disabled_ai_objects = 0;
        for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
            if ((obj->flags_1fc & 1) && (obj->flags_1f8 & 0x400) && obj->ai_packet.state == 4) {
                WORLD->level_progress->disabled_ai_objects |= (u64)1 << i;
            }
        }
    }
}

extern "C" void AICreatureResumeScript(GAMEOBJECT *obj) {
    if (obj->ai_packet.processor.base_aiscript) {
        AIScriptProcessorInit(WORLD->ai_sys, &obj->ai_packet, &obj->ai_packet.processor, NULL, NULL, NULL, 0,
                              obj->ai_packet.processor.base_aiscript, obj->ai_packet.processor.base_aiscript->base);
        obj->ai_packet.processor.nactive_refscripts = 0;
    }
}

#define IDLE_ANIMATION(obj)                                                                                                                \
    ((obj)->character_data->game_character->variant == CHARVARIANT_WEIRDO &&                                                               \
             ((obj)->character_data->model_flags & CHARACTER_MODEL_BLASTER)                                                                \
         ? 0x7d                                                                                                                            \
         : 0x19)

extern "C" int GetDefaultIdle(GAMEOBJECT *obj) {
    int gun_idle = IDLE_ANIMATION(obj);
    void **animations = obj->character_model->action_animations;

    if (animations[1] && !animations[gun_idle]) {
        return 1;
    }
    if (animations[gun_idle] && !animations[1]) {
        return gun_idle;
    }
    if (((obj->player.flags_e20 & 0x80000) || obj->player.weapon_draw_state == 1) && animations[gun_idle]) {
        return gun_idle;
    }
    return 1;
}

/* A pseudo random number from 0 to 1. */
static __inline float RandomFloat(void) {
    return qrand() * (1.0f / 65535.0f);
}

extern "C" void ResetCharacterIdle(GAMEOBJECT *obj, int reset, int animation) {
    CHARACTERANIM_CONFIG *config;
    int repetitions;
    int maximum;

    obj->anim_packet.idle_animation = animation;
    obj->anim_packet.idle_animation_time = 0.0f;
    if (obj->character_model->action_animations[obj->anim_packet.idle_animation] &&
        (repetitions = (config = obj->character_model->animations[obj->anim_packet.idle_animation])->minimum_repetitions) > 0) {
        maximum = config->maximum_repetitions;
        if (maximum > repetitions) {
            repetitions += RANDOM(maximum - repetitions);
        }
        obj->anim_packet.idle_animation_limit =
            AnimDuration(obj->id, obj->anim_packet.idle_animation, 0.0f, 0.0f, 0) * repetitions - g_unk037789e4;
    } else {
        obj->anim_packet.idle_animation_limit = 7.0f * (qrand() * (1.0f / 65535.0f)) + 8.0f;
    }
    if (reset > 0) {
        obj->anim_packet.idle_total_time = 0.0f;
        if (reset > 1) {
            obj->anim_packet.previous_idle_animation = -1;
        }
    }
}

static void NewCharacterIdle(GAMEOBJECT *obj, int idle) {
    CHARACTERANIM_CONFIG *config;
    int animations[MAX_CHARACTER_ANIMS];
    int minimum;
    int maximum;
    int gun_idle = IDLE_ANIMATION(obj);
    int count = 0;
    int repetitions;
    int i;

    for (i = 0; i < MAX_CHARACTER_ANIMS; i++) {
        if (obj->character_model->action_animations[i] && (obj->character_model->animations[i]->flags & CHARANIM_IDLE)) {
            if (idle == gun_idle) {
                if (obj->character_model->animations[i]->flags & CHARANIM_GUN_ON) {
                    animations[count++] = i;
                }
            } else if (!(obj->character_model->animations[i]->flags & CHARANIM_GUN_ON)) {
                animations[count++] = i;
            }
        }
    }
    if (count > 0) {
        do {
            obj->anim_packet.idle_animation = animations[count > 1 ? RANDOM(count) : 0];
        } while (count > 1 && obj->anim_packet.idle_animation == obj->anim_packet.previous_idle_animation);
        config = obj->character_model->animations[obj->anim_packet.idle_animation];
        minimum = config->minimum_repetitions;
        repetitions = 1;
        if (minimum > 0) {
            repetitions = minimum;
            maximum = config->maximum_repetitions;
            if (maximum > 0 && maximum > minimum) {
                repetitions += RANDOM(maximum - minimum);
            }
        }
        obj->anim_packet.previous_idle_animation = obj->anim_packet.idle_animation;
        if (repetitions > 1 && !(obj->character_model->animations[obj->anim_packet.idle_animation]->flags & CHARANIM_CYCLE)) {
            repetitions = 1;
        }
        obj->anim_packet.idle_animation_time = 0.0f;
        obj->anim_packet.idle_animation_limit =
            AnimDuration(obj->id, obj->anim_packet.idle_animation, 0.0f, 0.0f, 0) * repetitions - g_unk037789e4;
    } else {
        ResetCharacterIdle(obj, 0, idle);
    }
}

extern "C" void UpdateCharacterIdle(GAMEOBJECT *obj) {
    int gun_idle;
    int idle;

    if (obj->character_model) {
        gun_idle = IDLE_ANIMATION(obj);
        idle = -1;
        if (obj->anim_packet.requested_animation != 1 && obj->anim_packet.requested_animation != gun_idle) {
            idle = GetDefaultIdle(obj);
        } else if (obj->anim_packet.requested_animation == 1 && obj->anim_packet.previous_animation == gun_idle) {
            idle = 1;
        } else if (obj->anim_packet.requested_animation == gun_idle && obj->anim_packet.previous_animation == 1) {
            idle = gun_idle;
        }
        if (idle != -1) {
            ResetCharacterIdle(obj, 1, idle);
        } else if (obj->anim_packet.requested_animation == 1) {
            obj->anim_packet.idle_total_time += FRAMETIME;
            obj->anim_packet.idle_animation_time += FRAMETIME;
            if (obj->anim_packet.idle_animation_time >= obj->anim_packet.idle_animation_limit) {
                if (obj->anim_packet.idle_animation == 1) {
                    NewCharacterIdle(obj, 1);
                } else {
                    ResetCharacterIdle(obj, 1, 1);
                }
            }
            obj->anim_packet.requested_animation = obj->anim_packet.idle_animation;
        } else if (obj->anim_packet.requested_animation == gun_idle) {
            obj->anim_packet.idle_total_time += FRAMETIME;
            obj->anim_packet.idle_animation_time += FRAMETIME;
            if (obj->anim_packet.idle_animation_time >= obj->anim_packet.idle_animation_limit) {
                if (obj->anim_packet.idle_animation == gun_idle) {
                    NewCharacterIdle(obj, gun_idle);
                } else {
                    ResetCharacterIdle(obj, 1, gun_idle);
                }
            }
            obj->anim_packet.requested_animation = obj->anim_packet.idle_animation;
        } else {
            ResetCharacterIdle(obj, 1, GetDefaultIdle(obj));
        }
    }
}

extern "C" void ResetRumble(RUMBLE_PACKET_RESOURCE *rumble) {
    rumble->duration = 0.0f;
    rumble->amount = 0.0f;
    rumble->active = 0;
}

extern "C" void UpdateRumble(RUMBLE_PACKET_RESOURCE *rumble) {
    if (rumble->duration > 0.0f) {
        rumble->duration -= FRAMETIME;
    }
    if (rumble->amount > 0.0f) {
        rumble->amount -= FRAMETIME;
    }
    if (rumble->active > 0) {
        rumble->active--;
    }
}

extern "C" void NewRumble(void *pad, float strength) {
    if (pad) {
        NuSound3AddRumble(pad, 0.0f, (int)(strength * 255.0f), 0.0f, strength);
    }
}

extern "C" void NewBuzz(void *pad, float duration, int ignored) {
    if (pad != NULL) {
        NuSound3AddRumble(pad, duration, 0, 0.0f, 0.0f);
    }
}

extern "C" void NewBuzzFrames(void *pad, int frames, int ignored) {
    if (pad != NULL) {
        NuSound3AddRumble(pad, (float)frames / DEFAULTFPS, 0, 0.0f, 0.0f);
    }
}

extern "C" void PlayerRumble(GAMEOBJECT *obj) {
    UpdateRumble(&obj->player.pad->rumble);
}

extern "C" void NewRumbleAllPlayers(float strength, float duration, int frames) {
    int i;

    if (frames > 0) {
        if (frames / DEFAULTFPS > duration) {
            duration = frames / DEFAULTFPS;
        }
    }
    for (i = 0; i < MAX_PLAYERS; i++) {
        if (Player[i] && (Player[i]->flags_1fc & 0x80) && Player[i]->player.pad->bound_pad) {
            NuSound3AddRumble(Player[i]->player.pad->bound_pad, duration, (int)(strength * 255.0f), 0.0f, strength);
        }
    }
}

extern "C" void SetPlayer(void) {
    if (Player[0] && (Player[0]->flags_1fc & 0x80)) {
        player = Player[0];
        if (Player[1] && (Player[1]->flags_1fc & 0x80)) {
            player2 = Player[1];
        } else {
            player2 = NULL;
        }
    } else if (Player[1] && (Player[1]->flags_1fc & 0x80)) {
        player = Player[1];
        player2 = NULL;
    } else {
        player = NULL;
    }
}

extern "C" void DeflectPlayer(NUVEC *normal, NUVEC *velocity, NUVEC *result, int mode) {
    float dot;

    dot = (-(normal->x * velocity->x) + -(normal->z * velocity->z)) + -(normal->y * velocity->y);
    if (mode == 2) {
        dot += FRAMETIME * 0.015f;
    } else if (mode == 1) {
        dot -= FRAMETIME * 0.006f;
    }
    result->x = normal->x * dot + velocity->x;
    result->y = normal->y * dot + velocity->y;
    result->z = normal->z * dot + velocity->z;
}

/* Stands in for the function at 0x004233e0, which picks what a citizen looks like. */
extern "C" void Unk_InlineUser_004233e0(GAMEOBJECT *obj) {
    if (obj->character_data->game_character->variant == 1) {
        MOSEISLEYCITIZEN_Set(obj);
    } else if (obj->character_data->game_character->variant == 2) {
        CANTINAALIEN_Set(obj);
    } else {
        CLOUDCITYCITIZEN_Set(obj);
    }
}
