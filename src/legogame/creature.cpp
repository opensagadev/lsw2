// from saga-pc src/legogame/creature.cpp
#include "legoapi/areas.h"
#include "legogame/game_deb.h"
#include "legoapi/cutscenes.h"
#include "legoapi/gameobject.h"
#include "legoapi/edsplines.h"
#include "legoapi/gamepads.h"
#include "legoapi/lighting.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/collection.h"
#include "legogame/game.h"
#include "legogame/game_obj.h"
#include "legogame/torpedo.h"
#include "legogame/players.h"
#include "legogame/shop.h"
#include "legogame/move.h"
#include "legogame/creature.h"
#include "legogame/gamecam.h"

extern "C" {
#include "gameapi/gamelib/apiobject.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/bgproc.h"
#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nu3d/nuportal.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
}

#include <stdio.h>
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

/* PLAYERPACKET.character_context */
#define CONTEXT_DOOMED 44
#define CONTEXT_SLIDE 52
#define CONTEXT_EATEN 59

#define MENU_MINIKIT 12

typedef struct ANIMREDIRECT_s {
    char *name;
    i16 action_id;
} ANIMREDIRECT;

typedef struct TERSURFACE_s {
    unsigned char unknown_00[6];
    unsigned char flags;
    unsigned char unknown_07;
} TERSURFACE;

#define TERSURFACE_REFLECTIVE 2

typedef struct ICONPOSITION_s {
    float x;
    float y;
} ICONPOSITION;

#define MAX_COLLECTED 128

typedef struct player_coin_packet_s {
    int coins;
    int unknown_4;
    i16 last_coin;
} PLAYERCOINPACKET;

typedef struct UNK661918_s {
    int blocked[12];
} UNK661918;

extern "C" {
    extern CHARACTERDATA CDataList[MAX_CHARACTERS];
    extern PLAYERCHARACTERCONFIG g_unk0063c9d0;
    extern TERSURFACE TerSurface[];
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
    extern int nopakfile;
    extern VARIPTR characterbuffer_ptr;
    extern VARIPTR characterbuffer_end;
    extern VARIPTR g_unk0066a3dc;
    extern VARIPTR g_unk0066a3e0;
    extern int MissionMode;
    extern int HIGHGAMEOBJECT;
    extern GAMEOBJECT *Obj;
    extern GAMEOBJECT *Player[MAX_PLAYERS];
    extern GAMEOBJECT *player;
    extern GAMEOBJECT *player2;
    extern int g_unk00661b84;
    extern APICHARACTERMODELLIST FreePlayCharacters[];
    extern NUVEC *g_unk037079a0[MAX_PLAYERS];
    extern u16 g_unk03707530[MAX_PLAYERS];
    extern struct nucamera_s *pNuCam;
    extern float FRAMETIME;
    extern float DEFAULTFPS;
    extern float g_unk037519cc;
    extern NUVEC ShadNorm;
    extern float TOGGLEHOLDTIME;
    extern float g_unk00641010;
    extern float g_unk00641014;
    extern float g_unk00641018;
    extern float g_unk0064101c;
    extern float g_unk00641030;
    extern int g_unk036f60ec;
    extern float g_unk036f60c8;
    extern APICHARACTERMODELLIST *g_unk0066a334;
    extern CHARSCENE g_unk00661ba8[3];
    extern OLDGAMESAVE Old_Game;
    extern COLLECT g_unk00641b98;
    extern unsigned char g_unk006439d2;
    extern unsigned char g_unk006439e6;
    extern float g_unk00641bbc;
    extern float g_unk00641bc0;
    extern float g_unk00641bc4;
    extern float g_unk00641bc8;
    extern float g_unk00641bcc;
    extern float g_unk00641bd4;
    extern float g_unk00641bd8;
    extern float g_unk00641bdc;
    extern float ICONSIZE;
    extern float Fade;

    extern int g_unk0066a394;
    extern int g_unk0064c8e0;
    extern int g_unk0064e2f0;
    extern int append;
    extern unsigned char (*LevelCharacterTypeIDFn)(char *name);

    extern float g_unk0064d4d4;
    extern float g_unk0064d534;
    extern float g_unk0063c9c0;
    extern float g_unk0063c9c4;
    extern int drawcharactermodel_locatorsupdated;
    extern int PLAYERCOUNT;
    extern i16 g_unk03706680[];
    extern int g_unk0066a380;
    extern int g_unk0370fed8[2];
    extern int Area;
    extern int g_unk03707784;
    extern int netclient;
    extern float g_unk00640ff8;
    extern int newgamecam;
    extern unsigned char g_unk03735f0c;
    extern float g_unk006457c4;
    extern float g_unk037063e0[2];
    extern u16 g_unk037063f4[2];
    extern int g_unk0066a384; /* a button lifts the player */
    extern int g_unk00661b8c;
    extern float g_unk00641000; /* the time between two changes while the button is held */
    extern i16 g_unk006439a8[3];
    extern int g_unk03710710;
    extern int Done_AnyToggle;

    void ResetKillMode(GAMEOBJECT *obj, int, int);
    void DestroySnakeBody(GAMEOBJECT *obj);
    void GetTopBot(GAMEOBJECT *obj);
    void GameObjectDimensions(GAMEOBJECT *obj);
    void ResetForceLineOfSight(GAMEOBJECT *obj);
    int FUN_00498850(GAMEOBJECT *obj, int);
    void ResetCode(GAMEOBJECT *obj);
    float BuildItMul(GAMEOBJECT *obj);
    void AutoWeaponOnOff(GAMEOBJECT *obj);
    void APIObjectVelocities(GAMEOBJECT *obj);
    void ShoveSystemCheckGameObject(GAMEOBJECT *object);
    float VehicleTurnOrLoopOffset(GAMEOBJECT *obj);
    void Draw3DObjectMtx(int object, NUMTX *mtx);
    int MatrixReflection(NUMTX *mtx, int mode, float height, NUMTX *reflection);
    void ComplexSockPosition(struct socksys_s *sys, NUVEC *position, int, int, SOCKPOSITION *sock);
    int AllMiniKitsDone(void);
    int bgGetProcActive(void);
    void DrawPlayerIcon(int id, float x, float y, float z, float size, int frame, float, float, int);
    CHARACTER_MODEL_LAYERS *APICharacterLoaded(int id);
    void SetAnimTimeRandom(CHARACTER_MODEL_LAYERS *model, ANIMPACKET *packet);
    void ResetCoinPacket(PLAYERCOINPACKET *packet);

    int ShadowInfo(void);
    int EShadowInfo(void);
    void NuRndrAddShadow(NUVEC *position, float radius, int alpha, int xrot, int yrot, int zrot);
    void ResetForceGlow(PLAYERPACKET *packet);
    void NewTerrPlatformsOff(void);
    void GetSurfaceInfo(GAMEOBJECT *obj, int, float height);
    unsigned char UnderWater(GAMEOBJECT *obj);
    unsigned char IntersectWater(GAMEOBJECT *obj);
    GAMEOBJECT *GetNamedGameObject(AISYS *aisys, char *name);
    void DrawForceGlowSprite(NUVEC *position, float radius, int model, float alpha);
    void DrawSnakeBody(GAMEOBJECT *obj);
    void AddToAIGroup(AIGROUP *group, APIOBJECT *obj);
    void NuSound3AddRumble(void *pad, float duration, int strength, float, float buzz);
    void Move_DEFAULT(struct GameObject_s *obj);
    void Animate_DEFAULT(struct GameObject_s *obj);
}

int GetMenuID(void);

NUGSCN *g_unk03713120[MAX_CHARACTERS];
PLAYERCHARACTERCONFIG g_unk037135c0[MAX_CHARACTERS];
NUVEC plr_lastpos;
int g_unk03713500[MAX_PLAYERS];
unsigned char g_unk03713520[MAX_PLAYERS];
i16 FreePlayPlayers[MAX_PLAYERS];
unsigned char g_unk03713540[MAX_PLAYERS];
extern "C" unsigned char PlayerActive[MAX_PLAYERS];
unsigned char g_unk037134e8[MAX_PLAYERS];
unsigned char g_unk03713108[MAX_PLAYERS];
unsigned char g_unk037135b0[MAX_PLAYERS];
unsigned char g_unk036f6050[MAX_PLAYERS];
int g_unk037135b8;
int g_unk00661b88;
int g_unk037134e0;
ICONLIST g_unk03713550[3];
ICONPOSITION g_unk03724000[MAX_COLLECTED];

extern "C" void InitGameCData(void) {
    int i;

    g_unk037135c0[0] = g_unk0063c9d0;
    memcpy(&g_unk037135c0[1], &g_unk037135c0[0], sizeof(g_unk037135c0) - sizeof(g_unk037135c0[0]));
    for (i = 0; i < MAX_CHARACTERS; i++) {
        CDataList[i].game_character = &g_unk037135c0[i];
        CDataList[i].extra_flags = 0;
        if (CDataList[i].name_id == CHARACTER_NAME_NONE) {
            CDataList[i].name_id = 1;
        }
        if (CDataList[i].game_character == NULL) {
            CDataList[i].game_character = &g_unk0063c9d0;
        }
        if (CDataList[i].move_fn == NULL) {
            CDataList[i].move_fn = Move_DEFAULT;
        }
        if (CDataList[i].animate_fn == NULL) {
            CDataList[i].animate_fn = Animate_DEFAULT;
        }
    }
}

extern "C" void LoadIconScenes(ICONLIST *list, int area) {
    char path[0x100];
    int icon;
    int id;

    if (list) {
        for (; (id = list->character) != -1; list++) {
            if (g_unk03713120[id] == NULL && list->load) {
                icon = CDataList[id].icon_model;
                if (icon != -1) {
                    NuStrCpy(path, "stuff\\icons\\");
                    NuStrCat(path, ObjectTable[icon].name);
                    NuStrCat(path, ".gsc");
                    g_unk03713120[id] = NuGScnRead(&characterbuffer_ptr, characterbuffer_end, path);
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

extern "C" void GameLoadCharacterModels(APICHARACTERMODELLIST *list, int area, int unknown) {
    int all;

    if (CutScenePlayer == NULL || area == 0x1c) {
        all = 1;
    } else {
        all = 0;
    }
    APIObjectRegisterAnimRedirect(RedirectAnim);
    nopakfile = g_unk0063c9b8 == 0;
    if (area) {
        APILoadCharacterModels(list, area, &g_unk0066a3dc, g_unk0066a3e0, all);
    } else {
        APILoadCharacterModels(list, 0, &characterbuffer_ptr, characterbuffer_end, all);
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
                            if (height != NO_TERRAIN && surface >= 0 && surface < 11 && (TerSurface[surface + 32].flags & 1) &&
                                (ground < height || locator->_31 + 0.075f < ground)) {
                                shadow->position.y = NO_TERRAIN;
                            } else {
                                shadow->opacity = ShadNorm.y;
                                FindAnglesZX(&ShadNorm, 0, 0);
                                shadow->x_rotation = temp_zrot;
                                shadow->z_rotation = temp_xrot;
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
        NuVecSub(&delta, position, (NUVEC *)&pNuCam->mtx._30);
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

extern "C" void ResetPlayerPacket(PLAYERPACKET *packet, CHARACTERDATA *character) {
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
    packet->force_in_reach = NULL;
    packet->throw_highlight = NULL;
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
        if (surface >= 0 && surface < 32 && (TerSurface[surface].flags & TERSURFACE_REFLECTIVE)) {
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
        if (TerSurface[obj->floor_surface].flags & 8) {
            obj->player.surface_flag8_scale = 1.0f;
        } else {
            obj->player.surface_flag8_scale = 0.0f;
        }
        FindAnglesZX(&obj->surface_normal, 0, 0);
        obj->shadow_pitch = obj->surface_pitch = temp_zrot;
        obj->shadow_roll = obj->surface_roll = temp_xrot;
    } else {
        GetSurfaceInfo(obj, 0, height);
        obj->player.surface_flag8_scale = 0.0f;
        obj->floor_surface = 0;
        obj->player.raw_surface = 0;
        obj->surface_normal = v010;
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
    if (CDataList[id].model_flags & (CHARACTER_MODEL_JEDI | CHARACTER_MODEL_BLASTER | CHARACTER_MODEL_TELEPORT)) {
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
        if (obj && !MissionMode && (!FreePlay || (obj->flags_1f8 & 0x400))) {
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
                FreePlayPlayers[count] = FreePlayCharacters[i].model_id;
            } else if (g_unk00661b84 != 2) {
                FreePlayPlayers[count] = obj->id;
            }
            PlayerActive[count] = obj->player_controlled;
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
            g_unk037135b0[count] = obj->helmet;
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
        FreePlayPlayers[i] = -1;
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
    plr_lastpos = obj->collision_position;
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
            AnimDuration(obj->id, obj->anim_packet.idle_animation, 0.0f, 0.0f, 0) * repetitions - animduration_blendouttime;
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
            AnimDuration(obj->id, obj->anim_packet.idle_animation, 0.0f, 0.0f, 0) * repetitions - animduration_blendouttime;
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

extern "C" void NewBuzz(void *pad, float duration) {
    if (pad != NULL) {
        NuSound3AddRumble(pad, duration, 0, 0.0f, 0.0f);
    }
}

extern "C" void NewBuzzFrames(void *pad, int frames) {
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

extern "C" void MovePlayerSpline(GAMEOBJECT *obj) {
    GAMEPAD *pad = obj->player.pad;
    NUVEC offset;
    NUVEC position;
    u16 yaw;
    u16 pitch;
    float distance;
    float hover;
    float speed;
    int lean;

    obj->start_position = obj->position;
    obj->initial_position = obj->collision_position;
    obj->previous_ground_flags = obj->ground_flags;
    obj->previous_floor_height = obj->floor_height;
    pad->previous_input_magnitude = pad->input_magnitude;
    pad->previous_input_angle = pad->input_angle;
    obj->previous_movement_angle = obj->movement_angle;
    obj->flags_ef0 &= ~0x800;
    if (obj->model_draw_result) {
        obj->offscreen_time = 0.0f;
    } else {
        obj->offscreen_time += FRAMETIME;
    }
    if (obj->player.character_context == 0x2c) {
        obj->player.turn_braking += FRAMETIME;
    }
    speed = obj->run_speed_override != 1000000000.0f ? obj->run_speed_override : obj->character_data->game_character->run_speed;
    distance = speed * FRAMETIME;
    MoveSplinePosition(&obj->movement_spline_position, distance);
    PointAlongSpline(obj->movement_spline_position.spline, obj->movement_spline_position.along, &position, &yaw, &pitch,
                     obj->movement_spline_position.looping);
    if (distance < 0.0f) {
        yaw += 0x8000;
        pitch = -pitch;
    }
    obj->movement_facing_angle = yaw;
    obj->movement_angle = obj->facing_angle = SeekRot(obj->facing_angle, yaw, g_unk00641014);
    obj->pitch_angle = SeekRot(obj->pitch_angle, -pitch, g_unk00641014);
    obj->movement_spline_lateral_speed = SeekValF(obj->movement_spline_lateral_speed, -obj->movement_spline_offset.x, g_unk00641018);
    obj->movement_spline_offset.x += obj->movement_spline_lateral_speed * FRAMETIME;
    if (obj->movement_spline_offset.x != 0.0f || obj->movement_spline_offset.y != 0.0f || obj->movement_spline_offset.z != 0.0f) {
        NuVecRotateX(&offset, &obj->movement_spline_offset, obj->pitch_angle);
        NuVecRotateY(&offset, &offset, obj->movement_angle);
        NuVecAdd(&position, &position, &offset);
    }
    if (obj->spline_follow_terrain) {
        hover = GetVehicleHoverHeight(obj, 0);
        obj->floor_height = GameShadow(obj, &position, 5.0f, 0x1f);
        position.y = obj->floor_height + hover;
        position.y = SeekValF(obj->position.y, position.y, 5.0f);
    }
    if (obj->player.delayed_turn_timer > 0.0f && obj->player.character_context != 0x2b && obj->player.character_context != 0x37 &&
        obj->player.character_context != 0x3c) {
        obj->player.delayed_turn_timer -= FRAMETIME;
    }
    if (WORLD->level_idx == 0x8c) {
        position.y += VehicleTurnOrLoopOffset(obj);
    }
    SeekVec(&obj->position, &obj->position, &position, g_unk00641010);
    NuVecSub(&obj->velocity, &obj->position, &obj->start_position);
    NuVecScale(&obj->velocity, &obj->velocity, 1.0f / FRAMETIME);
    obj->movement_mode = 0;
    if (obj->character_data->game_character->flags & 1) {
        if (obj->player.character_context != 0x2b && obj->player.character_context != 0x37 && obj->player.character_context != 0x3c) {
            lean = (int)(RotDiff(obj->previous_movement_angle, obj->movement_angle) / FRAMETIME) +
                   (int)(g_unk0064101c * obj->movement_spline_lateral_speed);
            if (lean < -0x10000) {
                lean = -0x10000;
            } else if (lean > 0x10000) {
                lean = 0x10000;
            }
        } else {
            lean = 0;
        }
        lean /= 4;
        if (lean < -0x2000) {
            lean = -0x2000;
        } else if (lean > 0x2000) {
            lean = 0x2000;
        }
        obj->player.movement_lean_angle = SeekRot(obj->player.movement_lean_angle, lean, 8.0f);
    }
    APIObjectVelocities(obj);
    GameObjectOrigin(obj);
}

extern "C" void MovePlayer(GAMEOBJECT *obj) {
    GAMEPAD *pad = obj->player.pad;
    NUPAD *bound_pad = pad->bound_pad;
    int analogue_x;
    int analogue_y;
    int menu;
    int index;
    float x;
    float z;
    float magnitude;
    float run_speed;
    float walk_speed;
    NUVEC input;
    NUVEC axis;
    NUVEC delta;
    int angle;

    obj->player.flags_e20 &= ~0x40000000;
    if (bound_pad != NULL) {
        analogue_x = bound_pad->l_alg_x;
        analogue_y = bound_pad->l_alg_y;
    } else {
        analogue_x = analogue_y = 0;
    }
    obj->start_position = obj->position;
    obj->initial_position = obj->collision_position;
    obj->previous_floor_height = obj->floor_height;
    obj->previous_ground_flags = obj->ground_flags;
    pad->previous_input_angle = pad->input_angle;
    pad->previous_input_magnitude = pad->input_magnitude;
    obj->previous_movement_angle = obj->movement_angle;
    obj->flags_ef0 &= ~0x800;
    if (obj->model_draw_result != 0) {
        obj->offscreen_time = 0.0f;
    } else {
        obj->offscreen_time += FRAMETIME;
    }
    if (obj->player.character_context == CONTEXT_DOOMED) {
        obj->player.turn_braking += FRAMETIME;
    }
    if (obj->dead) {
        return;
    }
    pad->runtime_flags &= ~8;
    pad->waggle_magnitude = 0.0f;
    obj->flags_ef0 &= ~0x80;
    obj->excluded_platform_id = -1;
    menu = GetMenuID();
    if ((obj->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE) && !(obj->flags_1fc_word & 0x100)) {
        if (Fade > -0.1f || newgamecam != 0 || (WORLD->area_index == 0x1c && g_unk03735f0c == 4) || MiniCutCam == 2 ||
            (menu != -1 && menu != MENU_MINIKIT)) {
            input.x = input.z = 0.0f;
            pad->input_direction_x = pad->input_direction_z = pad->input_magnitude = 0.0f;
            pad->input_mode = 1;
        } else if (obj->player.pad == ViewCamGetGamePad()) {
            pad->input_magnitude = 0.0f;
        } else {
            if (pad->buttons_held & 0xf000) {
                x = (pad->buttons_held & 0x8000) ? -127.5f : (pad->buttons_held & 0x2000) ? 127.5f : 0.0f;
                z = (pad->buttons_held & 0x4000) ? -127.5f : (pad->buttons_held & 0x1000) ? 127.5f : 0.0f;
                if (x != 0.0f || z != 0.0f) {
                    pad->input_mode = 1;
                }
            } else {
                x = analogue_x - 127.5f;
                z = -(analogue_y - 127.5f);
                if (x * x + z * z < 1806.25f) {
                    z = x = 0.0f;
                } else if (x != 0.0f || z != 0.0f) {
                    pad->input_mode = 2;
                }
            }
            input.x = x * (1.0f / 127.5f);
            input.z = z * (1.0f / 127.5f);
            angle = NuAtan2D(input.x, input.z);
            axis.x = axis.y = 0.0f;
            axis.z = NuFabs(input.x) > NuFabs(input.z) ? NuFabs(input.x) : NuFabs(input.z);
            NuVecRotateY(&input, &axis, angle);
            magnitude = NuFsqrt(input.x * input.x + input.z * input.z);
            index = -1;
            if (obj == Player[0]) {
                index = 0;
            } else if (obj == Player[1]) {
                index = 1;
            }
            if (index != -1) {
                g_unk0370fd00[index] = g_unk0370fd10[index];
                g_unk0370fd08[index] = g_unk0370e4e8[index];
                g_unk0370fd10[index] = pad->input_magnitude;
                g_unk0370e4e8[index] = pad->input_angle;
            }
            if (magnitude < 0.2f) {
                pad->input_magnitude = 0.0f;
            } else if ((obj->character_data->model_flags & CHARACTER_MODEL_PROTOCOL) &&
                       ((obj->player_slot != 0xff && obj->player.saved_hitpoints < 3) ||
                        (obj->player_slot == 0xff && obj->current_hp < 3))) {
                pad->input_magnitude = obj->character_data->game_character->walk_speed;
            } else if (magnitude < 0.5f && !(obj->character_data->game_character->flags & CHARACTER_GAME_NO_TIPTOE)) {
                pad->input_magnitude = obj->character_data->game_character->tiptoe_speed;
            } else if (magnitude < 0.8f) {
                pad->input_magnitude = obj->character_data->game_character->walk_speed;
            } else {
                pad->input_magnitude = obj->character_data->game_character->run_speed;
            }
            pad->input_direction_z = input.x;
            pad->input_direction_x = input.z;
            if (pad->input_magnitude > 0.0f) {
                pad->input_angle = NuAtan2D(pad->input_direction_z, pad->input_direction_x);
            }
            pad->waggle_magnitude = obj == Player[0] || obj == Player[1] ? PadRotate(obj) : 0.0f;
        }
    } else {
        if (obj->dont_move) {
            pad->input_magnitude = 0.0f;
            obj->player.pad->buttons_held = 0;
            obj->player.pad->buttons_pressed = 0;
        } else {
            if (obj->ai_packet.control_system == 1) {
                pad->input_direction_x = pad->input_direction_z = pad->input_magnitude = 0.0f;
            } else {
                delta.x = obj->ai_packet.movep.x - obj->position.x;
                delta.z = obj->ai_packet.movep.z - obj->position.z;
                if (delta.x == 0.0f && delta.z == 0.0f) {
                    pad->input_direction_x = pad->input_direction_z = pad->input_magnitude = 0.0f;
                } else {
                    magnitude = NuFsqrt(delta.x * delta.x + delta.z * delta.z);
                    pad->input_magnitude = magnitude / ai_moveradius;
                    if (pad->input_magnitude > 1.0f) {
                        pad->input_magnitude = 1.0f;
                    }
                    magnitude = 1.0f / magnitude;
                    pad->input_direction_x = delta.x * magnitude;
                    pad->input_direction_z = delta.z * magnitude;
                    pad->input_angle = NuAtan2D(pad->input_direction_x, pad->input_direction_z);
                    pad->input_angle = NuAngSub(pad->input_angle, GameCam->heading);
                }
            }
            pad->input_mode = 1;
        }
        if (obj->context_target_position != NULL) {
            pad->input_magnitude = 0.0f;
        } else {
            run_speed = obj->run_speed_override != 1000000000.0f ? obj->run_speed_override : obj->character_data->game_character->run_speed;
            walk_speed =
                obj->walk_speed_override != 1000000000.0f ? obj->walk_speed_override : obj->character_data->game_character->walk_speed;
            if (obj->ai_packet.flags & AIPACKET_ZERO_ACCELERATION) {
                pad->input_magnitude = 0.0f;
            } else {
                pad->input_magnitude *= run_speed;
            }
            if (!(obj->ai_packet.flags & 0x80000) && pad->input_magnitude < obj->character_data->game_character->tiptoe_speed * 0.5f) {
                pad->input_magnitude = 0.0f;
            }
            if (!obj->ai_packet.ignore_speed && obj->ai_packet.speed != 0) {
                if (obj->ai_packet.speed == 1) {
                    if (pad->input_magnitude > walk_speed) {
                        pad->input_magnitude = walk_speed;
                    }
                } else if (obj->ai_packet.speed == 2 && pad->input_magnitude > obj->character_data->game_character->tiptoe_speed) {
                    pad->input_magnitude = obj->character_data->game_character->tiptoe_speed;
                }
            }
            if (!obj->creature && !(obj->portal_flags & 0x400000) &&
                (obj->offscreen_time >= g_unk006457c4 ||
                 (obj->model_draw_result == 0 && !(obj->portal_flags & 0x200000) && drop_back_in_timer > 0.0f)) &&
                (pad->input_magnitude + 0.001f >= walk_speed || obj->id == 0x19)) {
                obj->flags_ef0 |= 0x80;
            }
        }
        obj->player.pad->operator_data = obj->ai_packet.facepos;
    }
    if ((obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && menu == MENU_MINIKIT && (obj == Player[0] || obj == Player[1])) {
        index = obj != Player[0];
        g_unk037063e0[index] = pad->input_magnitude;
        g_unk037063f4[index] = pad->input_angle;
        pad->input_direction_x = pad->input_direction_z = pad->input_magnitude = 0.0f;
        pad->input_mode = 1;
    }
    if (pad->input_magnitude > 0.0f) {
        pad->animation_input_magnitude = pad->input_magnitude;
    }
    if (obj->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER || obj->player.character_context == CONTEXT_EATEN) {
        return;
    }
    obj->movement_mode = 2;
    ShoveSystemCheckGameObject(obj);
    if (obj->id == 0x31) {
        MovePlayer_ROLLING(obj);
    } else if (obj->character_data->model_flags & CHARACTER_MODEL_VEHICLE) {
        MovePlayer_VEHICLEDIRECTIONAL(obj);
    } else {
        MovePlayer_DIRECTIONAL(obj);
    }
    if (g_unk0066a384 != 0 && menu == -1 && !obj->dead && obj->player.character_context != CONTEXT_DOOMED &&
        !(obj->character_data->game_character->flags & CHARACTER_GAME_DONT_MOVE) && (obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) &&
        (pad->buttons_held & 8) && pad != ViewCamGetGamePad()) {
        obj->position.y += FRAMETIME * 1.5f;
        obj->velocity.y = 0.0f;
        obj->ground_flags = 0;
        obj->terrain_contact_mask = 0;
        if (obj->player.character_context == CONTEXT_SLIDE) {
            obj->player.character_context = CHARACTER_CONTEXT_NONE;
        }
    }
    obj->flags_1fc_word |= 0x10000;
    obj->previous_velocity.x = obj->velocity.x;
    obj->previous_velocity.y = obj->velocity.y;
    obj->previous_velocity.z = obj->velocity.z;
    APIObjectVelocities(obj);
    GameObjectOrigin(obj);
}

static void FUN_0041e6c0(GAMEOBJECT *obj) {
    obj->floor_surface = 0;
    obj->player.raw_surface = 0;
    obj->surface_normal = v010;
    obj->water_height = NO_TERRAIN;
    obj->ground_layer = -1;
    obj->roof_height = NO_TERRAIN;
    obj->roof_surface_id = -1;
    obj->terrain_platform_id = -1;
}

/* Stands in for the function at 0x0041e720, which moves a character over the terrain. */
extern "C" void Unk_InlineUser_0041e720(GAMEOBJECT *obj) {
    FUN_0041e6c0(obj);
}

extern "C" void AnimatePlayer(GAMEOBJECT *obj) {
    CHARACTER_MODEL_LAYERS *model = obj->character_model;
    GAMEPAD *pad = obj->player.pad;
    float *time;
    float direction;
    float speed;
    float rate;
    float frame;
    float duration;
    int count;
    int step;

    obj->anim_packet.previous_animation = obj->anim_packet.animation_index;
    obj->character_data->animate_fn(obj);
    if (obj->ai_packet.anim_override[0] != -1 && (obj->ai_packet.anim_override[0] == MAX_CHARACTER_ANIMS ||
                                                  obj->anim_packet.requested_animation == obj->ai_packet.anim_override[0])) {
        obj->anim_packet.requested_animation = obj->ai_packet.anim_override[1];
    }
    if (model && (!obj->dead || obj->death_delay != 0.0f) && obj->dead != 1) {
        direction = 1.0f;
        if (obj->flags_ef0 & 0x800) {
            direction = -1.0f;
        }
        if (obj->character_model->action_animations[1] == NULL) {
            if (obj->id == 0xb6 || obj->id == 0xb7 || obj->id == 0xb8 || obj->id == 0xba || obj->id == 0xc6) {
                speed = obj->facing_direction.x * obj->velocity.x + obj->facing_direction.z * obj->velocity.z;
                if (speed < 0.0f) {
                    speed = 0.0f;
                }
            } else {
                speed = pad->input_magnitude;
            }
        } else {
            speed = pad->animation_input_magnitude;
        }
        rate = obj->player.character_context == 0x2e ? BuildItMul(obj) : 1.0f;
        UpdateAnimPacket(model, &obj->anim_packet, rate * (FRAMETIME * 30.0f), speed * direction, rate * FRAMETIME,
                         obj->character_data->game_character->backwards_factor);
        if (obj->anim_packet.flags & 4) {
            time = NULL;
            if (obj->anim_packet.blending) {
                if (obj->anim_packet.blend_target_animation == 0x61) {
                    time = &obj->anim_packet.blend_target_time;
                }
            } else if (obj->anim_packet.animation_index == 0x61) {
                time = &obj->anim_packet.current_time;
            }
            if (time) {
                duration = AnimDuration(obj->id, 0x61, 0.0f, 0.0f, 0);
                count = (int)(duration * 3.3333333f);
                if (NuFmod(duration, 3.0f) > 0.15f) {
                    count++;
                }
                step = RANDOM(count);
                frame = step * (obj->character_model->animations[0x61]->playback_rate * 0.3f) + 1.0f;
                if (NuAnimEndFrame((NUANIMDATA2 *)obj->character_model->action_animations[0x61]) > frame) {
                    *time = frame;
                }
                obj->player.flags_e20_bit_16 = step;
            }
        }
        AutoWeaponOnOff(obj);
        AddFootSteps(obj);
    }
}

static float FUN_00420ba0(GAMEOBJECT *obj) {
    float *time;

    if (obj->character_data->game_character->variant == CHARVARIANT_REBEL && (time = AnimPlaying(&obj->anim_packet, 0x60, 1, 0)) != NULL &&
        *time >= 18.0f && *time <= 65.0f) {
        if (*time <= 27.0f) {
            return (*time - 18.0f) * (1.0f / 9.0f);
        }
        if (*time < 55.0f) {
            return 1.0f;
        }
        return 1.0f - (*time - 55.0f) * 0.1f;
    }
    return 0.0f;
}

static void FUN_00420c40(GAMEOBJECT *obj, int reflect) {
    NUVEC scale;
    NUMTX mtx;
    NUMTX reflection;
    int locator;
    float size;

    locator = obj->character_data->game_character->shield_locator;
    if (locator == -1 || obj->character_model->points_of_interest[locator] == NULL) {
        return;
    }
    if (!obj->player.shield_hitpoints && obj->character_data->game_character->shield_hitpoints > 0 && obj->player.shield_timer > 0.0f) {
        if ((g_unk036f60ec & 3) >= 2u) {
            return;
        }
        size = 1.0f;
    } else {
        if (obj->player.shield_scale <= 0.0f) {
            return;
        }
        size = obj->player.shield_scale;
    }
    scale.y = scale.z = scale.x = size;
    NuMtxSetScale(&mtx, &scale);
    NuMtxTranslate(&mtx, (NUVEC *)&obj->player.locator_matrices[locator]._30);
    Draw3DObjectMtx(obj->player.shield_timer > 0.0f ? 0x2c : 0x2b, &mtx);
    if (reflect && MatrixReflection(&mtx, obj->reflection_enabled, obj->reflection_height, &reflection)) {
        NuRndrStartReflectionRender(0);
        Draw3DObjectMtx(obj->player.shield_timer > 0.0f ? 0x4d : 0x4c, &reflection);
        NuRndrEndReflectionRender();
    }
}

static void FUN_00420da0(GAMEOBJECT *obj, int reflect) {
    NUVEC scale;
    NUMTX mtx;
    NUMTX reflection;
    int object1;
    int object2;
    int count;
    int i;

    if (WORLD->level_objects[0x33].active && WORLD->level_objects[0x34].active) {
        count = 0;
        for (i = 0; i < MAX_LOCATORS; i++) {
            if ((obj->character_data->game_character->thrust_locators & (1 << i)) && obj->character_model->points_of_interest[i]) {
                scale.x = obj->player.thrust_effect_scale +
                          0.5f * ((obj->player.effect_noise[count++] * (1.0f / 255.0f) - 0.5f) * obj->player.thrust_effect_scale);
                if (!(scale.x <= 0.0f)) {
                    mtx = obj->player.locator_matrices[i];
                    scale.y = scale.z = scale.x;
                    NuMtxPreScale(&mtx, &scale);
                    Draw3DObjectMtx(0x33, &mtx);
                    Draw3DObjectMtx(0x34, &mtx);
                    if (reflect && MatrixReflection(&mtx, obj->reflection_enabled, obj->reflection_height, &reflection)) {
                        object1 = 0x54;
                        if (!WORLD->level_objects[0x54].active) {
                            object1 = 0x33;
                        }
                        object2 = 0x55;
                        if (!WORLD->level_objects[0x55].active) {
                            object2 = 0x33;
                        }
                        NuRndrStartReflectionRender(0);
                        Draw3DObjectMtx(object1, &mtx);
                        Draw3DObjectMtx(object2, &mtx);
                        NuRndrEndReflectionRender();
                    }
                }
            }
        }
    }
}

/* Stands in for the function at 0x00425490, which draws what a character carries. */
extern "C" float Unk_InlineUser_00425490(GAMEOBJECT *obj, int reflect) {
    FUN_00420c40(obj, reflect);
    FUN_00420da0(obj, reflect);
    return FUN_00420ba0(obj);
}

extern "C" void ConfigureComplexShadow(GAMEOBJECT *obj) {
    NUVEC direction;
    float distance;
    int alpha;

    if (obj) {
        direction.x = 65536.0f;
        direction.y = obj->collision_position.y;
        direction.z = obj->floor_height - 0.1f;
    } else {
        direction.x = 0.0f;
        direction.y = g_unk00641030;
        if (WORLD->level_idx == 0x98 || WORLD->area_index == 0xb) {
            direction.y = g_unk00641030 * 3.0f;
        }
        direction.z = 0.0f;
        direction.y *= -0.25f;
    }
    alpha = WORLD->area_index == 5 ? 0x3f : 0x17;
    distance = 150.0f;
    if (!VehicleArea) {
        distance = 30.0f;
    }
    NuRndrShadowDirCol(&direction, alpha << 24, distance, distance);
}

static void LoadCharacterScene(int id, CHARSCENE *scene, VARIPTR *buffer, VARIPTR end) {
    char path[0x80];

    sprintf(path, "chars\\%s\\%s.gsc", CDataList[id].name, CDataList[id].name);
    scene->scene = NuGScnRead(buffer, end, path);
    if (scene->scene) {
        NuSpecialFind(scene->scene, &scene->special, CDataList[id].name, 1);
    }
}

extern "C" void LoadCharacterScene_Level(int id, CHARSCENE *scene, WORLDINFO *world) {
    if (world->cutscene_characters[id / 32] & (1 << (id & 31))) {
        LoadCharacterScene(id, scene, &world->giz_buffer, world->buffer_end);
    }
}

extern "C" void LoadCharacterScene_Area(int id, CHARSCENE *scene) {
    int index;

    memset(scene, 0, sizeof(CHARSCENE));
    if (apicharsys->playermodelids[id] != -1 && InModelList(g_unk0066a334, id, &index) && g_unk0066a334[index].count) {
        LoadCharacterScene(id, scene, &characterbuffer_ptr, characterbuffer_end);
    }
}

extern "C" void DrawCharacterScene(WORLDINFO *world, int id, NUMTX *mtx, NUMTX *reflection) {
    NUHSPECIAL *special;

    switch (id) {
        case 0x21:
            special = g_unk00661ba8[0].scene ? &g_unk00661ba8[0].special : &world->character_scenes[0].special;
            break;
        case 0x6:
            special = g_unk00661ba8[1].scene ? &g_unk00661ba8[1].special : &world->character_scenes[1].special;
            break;
        case 0xc1:
            special = g_unk00661ba8[2].scene ? &g_unk00661ba8[2].special : &world->character_scenes[2].special;
            break;
        default:
            return;
    }
    if (special && NuSpecialExistsFn(special)) {
        if (mtx) {
            NuSpecialDrawAt(special, mtx);
        }
        if (reflection) {
            NuSpecialDrawAt(special, reflection);
        }
    }
}

extern "C" void DumpCharacterScenes_Level(WORLDINFO *world) {
    if (world->character_scenes[0].scene) {
        NuGScnRemove(world->character_scenes[0].scene);
    }
    world->character_scenes[0].scene = NULL;
    if (world->character_scenes[1].scene) {
        NuGScnRemove(world->character_scenes[1].scene);
    }
    world->character_scenes[1].scene = NULL;
    if (world->character_scenes[2].scene) {
        NuGScnRemove(world->character_scenes[2].scene);
    }
    world->character_scenes[2].scene = NULL;
}

extern "C" void DumpCharacterScenes_Area(void) {
    if (g_unk00661ba8[0].scene) {
        NuGScnRemove(g_unk00661ba8[0].scene);
    }
    g_unk00661ba8[0].scene = NULL;
    if (g_unk00661ba8[1].scene) {
        NuGScnRemove(g_unk00661ba8[1].scene);
    }
    g_unk00661ba8[1].scene = NULL;
    if (g_unk00661ba8[2].scene) {
        NuGScnRemove(g_unk00661ba8[2].scene);
    }
    g_unk00661ba8[2].scene = NULL;
}

extern "C" int AveragePlayerPos(NUVEC *position, SOCKPOSITION *sock) {
    NUVEC total;
    float count;
    int i;

    total.x = 0.0f;
    total.y = 0.0f;
    total.z = 0.0f;
    count = 0.0f;
    for (i = 0; i < 2; i++) {
        if (Player[i] && (Player[i]->flags_1fc & 0x80)) {
            NuVecAdd(&total, &total, &Player[i]->position);
            count += 1.0f;
        }
    }
    if (count > 0.0f) {
        NuVecScale(position, &total, 1.0f / count);
        if (sock) {
            ComplexSockPosition(WORLD->sock_sys, position, -1, -1, sock);
        }
        return 1;
    }
    if (sock) {
        sock->sock_index = -1;
    }
    return 0;
}

extern "C" COLLECT_ITEM *CollectIDUnlocked(int id) {
    int index = g_unk037135c0[id].collect_index;
    int area;

    if (index == -1) {
        return NULL;
    }
    if (!(Game.character_unlocked_bits[id / 32] & (1 << (id & 31)))) {
        switch (MasterCollection.items[index].kind) {
            case COLLECT_ALWAYS:
                break;
            case COLLECT_AREA:
                area = MasterCollection.items[index].area;
                if (area == -1 || !Game.area_save[area].complete) {
                    return NULL;
                }
                break;
            case COLLECT_EPISODES:
                if (!EpisodeComplete(0, NULL) || !EpisodeComplete(1, NULL) || !EpisodeComplete(2, NULL)) {
                    return NULL;
                }
                break;
            default:
                return NULL;
            case COLLECT_MINIKITS:
                if (!AllMiniKitsDone()) {
                    return NULL;
                }
                break;
        }
    }
    return &MasterCollection.items[index];
}

extern i16 g_unk00641a88[MAX_COLLECTED + 2];
int g_unk00641be0[2] = {0x12, 0xca};
int g_unk00641be8 = -1;
int g_unk00641bec = -1;
/* The character of each character number of the first game, 255 for none. */
unsigned char g_unk00641bf0[] = {
    81,  60,  62,  99,  0,   70,  255, 54,  56,  94,  255, 255, 255, 92,  98,  255, 255, 255, 96,  255, 88,  71,  73,  72,  74,  75,  255,
    255, 93,  255, 66,  255, 255, 255, 255, 57,  255, 255, 255, 255, 255, 255, 255, 95,  61,  255, 255, 255, 255, 255, 255, 255, 255, 89,
    255, 255, 255, 255, 255, 255, 255, 255, 76,  63,  65,  64,  255, 90,  255, 255, 255, 255, 255, 255, 55,  255, 255, 255, 255, 255, 255,
    255, 255, 58,  255, 255, 255, 255, 255, 255, 255, 91,  255, 255, 255, 255, 255, 69,  87,  67,  68,  82,  83,  84,  85,  86,  255, 255,
    255, 79,  80,  77,  78,  59,  255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
};
i16 g_unk00641c78[] = {51, 23, 166, 165, 161, 17, 11, 28, 7, 3, 12, 1, 46, -1};

extern "C" int Collected(int id) {
    int area;
    int i;
    i16 *list;

    area = AreaFromMiniKitID(id);
    if (area != -1) {
        if (Game.area_save[area].minikit_complete) {
            return 1;
        }
    } else {
        area = Old_AreaFromMiniKitID(id);
        if (area != -1) {
            if (!Old_Game.missing && Old_Game.characters[area][0]) {
                return 2;
            }
        } else {
            for (list = g_unk00641a88; *list != -1; list++) {
                if (*list == id) {
                    return 3;
                }
            }
            for (i = 0; i < 0x85; i++) {
                if (g_unk00641bf0[i] == id) {
                    if (!Old_Game.missing && (Old_Game.purchased[i / 32] & (1 << (i & 31)))) {
                        return 4;
                    }
                    return 0;
                }
            }
        }
    }
    return 0;
}

extern "C" int CollectIndex(COLLECT *collect, int id) {
    COLLECT_ITEM *item = collect->items;
    int i;

    for (i = 0; item->id != -1; i++, item++) {
        if (item->id == id) {
            return i;
        }
    }
    return -1;
}

extern "C" int AddToCollection(int id) {
    if (g_unk037135c0[id].collect_index == -1) {
        return 0;
    }
    if (Collected(id)) {
        return 0;
    }
    if (g_unk037135b8 == MAX_COLLECTED) {
        return 0;
    }
    g_unk00641a88[g_unk037135b8] = id;
    g_unk037135b8++;
    g_unk00641a88[g_unk037135b8] = -1;
    Game.character_unlocked_bits[id / 32] |= 1 << (id & 31);
    Game.character_purchased_bits[id / 32] |= 1 << (id & 31);
    return 1;
}

extern "C" void SetCollectionFromGameState(void) {
    unsigned int i;
    int count;

    g_unk037135b8 = 0;
    g_unk00641a88[0] = -1;
    for (i = 0; (int)i < MAX_CHARACTERS; i++) {
        if (Game.character_purchased_bits[i / 32] & (1 << (i & 31))) {
            AddToCollection(i);
        }
    }
    for (g_unk037135b8 = 0; g_unk037135b8 < MAX_COLLECTED; g_unk037135b8++) {
        if (g_unk00641a88[g_unk037135b8] == -1) {
            break;
        }
    }
}

extern "C" void SetCollectionGrid(COLLECT *collect) {
    g_unk00641bd4 = g_unk00641bd8;
    g_unk00641bbc = g_unk00641bc0;
    if (collect == &g_unk00641b98 && !Old_Game.missing && g_unk006439d2) {
        g_unk00641bd4 = g_unk00641bdc;
        g_unk00641bbc = g_unk00641bc4;
    }
}

extern "C" void DrawCollection(COLLECT *collect, float x, float y, float size, APICHARACTERMODELLIST *list, float alpha, int not_loaded) {
    float step_x = g_unk00641bc8 * size;
    float step_y = g_unk00641bcc * size;
    float icon_size = ICONSIZE * size;
    float left;
    float icon_x;
    float icon_y;
    float icon_alpha;
    int count;
    int columns;
    int rows;
    int row;
    int column;
    int index;
    int icon;
    int id;
    int listed;

    if (collect->items && !(Fade > -0.1f)) {
        if (!Old_Game.missing && g_unk006439d2) {
            count = collect->extra_count;
            columns = collect->extra_columns;
        } else {
            count = collect->grid_count;
            columns = collect->columns;
        }
        if (columns > 0 && count > 0) {
            if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            rows = count / columns + 1;
            icon_y = y - (rows - 1) * step_y * 0.5f;
            left = x - (columns - 1) * step_x * 0.5f;
            for (row = 0; row < rows; row++) {
                icon_x = left;
                for (column = 0; column < columns; column++) {
                    index = row * columns + column;
                    if (index < count) {
                        id = collect->items[index].id;
                        g_unk03724000[index].x = icon_x;
                        g_unk03724000[index].y = icon_y;
                        if (!(alpha <= 0.0f)) {
                            icon = 0x1c9;
                            icon_alpha = 1.0f;
                            if (list && InModelList(list, id, &listed)) {
                                if (not_loaded) {
                                    icon_x += step_x;
                                    continue;
                                }
                                if (listed == 0) {
                                    icon = 0x1c7;
                                    icon_alpha = NU_SIN_LUT((int)(g_unk036f60c8 * 65536.0f)) * 0.125f + 0.375f;
                                } else if (listed == 1) {
                                    icon = 0x1c5;
                                    icon_alpha = NU_SIN_LUT((int)(g_unk036f60c8 * 65536.0f)) * 0.125f + 0.375f;
                                } else {
                                    icon_alpha = 0.25f;
                                }
                            }
                            if (!Collected(id)) {
                                icon_alpha = 0.25f;
                                id = -1;
                            }
                            icon_alpha *= alpha;
                            if (icon_alpha > 0.0f) {
                                DrawPlayerIcon(id, icon_x, icon_y, 0.002f, icon_size, icon, icon_alpha, icon_alpha, 1);
                            }
                        }
                    }
                    icon_x += step_x;
                }
                icon_y += step_y;
            }
        }
    }
}

extern "C" void CollectAllCharacters(int first, int count) {
    COLLECT_ITEM *item = &MasterCollection.items[first];
    unsigned int bits = 32;
    int j;
    int i;

    for (i = 0; i < count; item++, i++) {
        if (item->id == -1) {
            break;
        }
        if (item->kind != 4 && !Collected(item->id)) {
            AddToCollection(item->id);
            Game.character_purchased_bits[item->id / 32] |= 1 << (item->id & 31);
        }
    }
    if (first + count > MasterCollection.count) {
        for (j = 0; j < 64; j++) {
            Game.character_shop_bits[(unsigned int)j / bits] |= (u64)1 << ((unsigned int)j % bits);
            if (WORLD->level_idx == 0xb0) {
                CharItems[j].unlocked = 1;
            }
        }
    }
    ReCalculateCompletionPoints();
}

extern "C" void RememberPlayerIDs(int force, int id1, int id2) {
    int ids[2];
    int collected;
    int i;

    if (VehicleArea || GAMEDEMO) {
        return;
    }
    if (!force && (!(WORLD->current_level->flags & 2) || (WORLD->current_level->flags & 0x60))) {
        return;
    }
    ids[0] = id1;
    ids[1] = id2;
    for (i = 0; i < 2; i++) {
        if (ids[i] != -1 && !(CDataList[ids[i]].model_flags & CHARACTER_MODEL_VEHICLE) && ids[i] != g_unk00641be0[i] &&
            (collected = Collected(ids[i])) != 0 && collected == 3 && ids[i] != 0xa2 && ids[i] != 0xa3 &&
            ids[i] != g_unk00641be0[(i - 1) & 1]) {
            g_unk00641be0[i] = ids[i];
        }
    }
    if (id1 != id2 && id1 == g_unk00641be0[1] && id2 == g_unk00641be0[0]) {
        i = g_unk00641be0[0];
        g_unk00641be0[0] = g_unk00641be0[1];
        g_unk00641be0[1] = i;
    }
}

extern "C" void MakeMapModelList(void) {
    g_unk03713550[0].character = g_unk00641be0[0];
    g_unk03713550[0].load = 1;
    g_unk03713550[1].character = g_unk00641be0[1];
    g_unk03713550[1].load = 1;
    g_unk03713550[2].character = -1;
    FreePlayPlayers[0] = g_unk00641be0[0];
    FreePlayPlayers[1] = g_unk00641be0[1];
    FreePlayPlayers[2] = -1;
}

static void LoadSingleCharacter(BGPROCINFO *proc) {
    APICHARACTERMODELLIST list[2];
    NUGSCN *scene;
    int i;

    list[0].model_id = g_unk00641be8;
    list[0].count = 1;
    list[1].model_id = -1;
    list[1].count = 0;
    append = 1;
    nopakfile = g_unk0063c9b8 == 0;
    APILoadCharacterModels(list, 0, &characterbuffer_ptr, characterbuffer_end, 1);
    LoadIconScenes((ICONLIST *)list, 0);
    scene = g_unk03713120[list[0].model_id];
    if (scene) {
        for (i = 0; i < 0x220; i++) {
            if (ObjectTable[i].scene == 2 && !NuSpecialExistsFn(&WORLD->level_objects[i].special)) {
                NuSpecialFind(g_unk03713120[list[0].model_id], &WORLD->level_objects[i].special, ObjectTable[i].name, 1);
            }
        }
    }
    g_unk00641bec = g_unk00641be8;
    g_unk00641be8 = -1;
}

extern "C" void UpdateCharacterLoad(void) {
    int ids[MAX_CHARACTERS];
    int menu = GetMenuID();
    int size;
    int index;
    int count;
    int i;

    if (WORLD->level_idx == 0xb0 && !GAMEDEMO && menu != 0xb && menu != 0x9 && menu != 0xd && menu != 0xe && menu != 0xf &&
        !g_unk0066a394 && g_unk0064c8e0 && g_unk00641be8 == -1 && g_unk00641bec == -1 && !bgGetProcActive()) {
        size = (0x3ff - (int)(-1048576.0f * (g_unk0064e2f0 * (1.0f / 7077888.0f)))) & ~0x3ff;
        if ((unsigned int)(characterbuffer_end.intaddr - characterbuffer_ptr.intaddr) >= (unsigned int)size) {
            count = 0;
            if (!APICharacterLoaded(0x10)) {
                ids[0] = 0x10;
                count = 1;
            } else if (!APICharacterLoaded(0xb2)) {
                ids[0] = 0xb2;
                count = 1;
            } else if (!APICharacterLoaded(0xa4)) {
                ids[0] = 0xa4;
                count = 1;
            } else if (!APICharacterLoaded(0xc5)) {
                ids[0] = 0xc5;
                count = 1;
            } else if (!APICharacterLoaded(0xa1)) {
                ids[0] = 0xa1;
                count = 1;
            } else {
                for (i = 0; i < MAX_CHARACTERS; i++) {
                    if (!(CDataList[i].model_flags & CHARACTER_MODEL_VEHICLE) && !APICharacterLoaded(i) && i != 0xa2 && i != 0xa3 &&
                        (index = g_unk037135c0[i].collect_index) != -1 && MasterCollection.items[index].kind != 4 && Collected(i)) {
                        ids[count++] = i;
                    }
                }
            }
            if (count > 0) {
                g_unk00641be8 = ids[count > 1 ? RANDOM(count) : 0];
                g_unk037134e0 = 0;
                bgPostRequest(LoadSingleCharacter, NULL, NULL, NULL);
            }
        }
    }
}

extern "C" int CompletionCharacter(COLLECT_ITEM *item) {
    if (item->id == 0x12 || item->id == 0xca || item->id == 0xa2 || item->id == 0xa3) {
        return 0;
    }
    return item->kind != 4;
}

extern "C" int FindPlayerID(GAMEOBJECT *obj) {
    return obj->player_index;
}

extern "C" void CollectDemoCharacters(void) {
    i16 *id;

    for (id = g_unk00641c78; *id != -1; id++) {
        AddToCollection(*id);
    }
}

extern "C" int ActivePlayerInRange(NUVEC *position, float range, float *distance) {
    float dist;
    int i;

    for (i = 0; i < MAX_PLAYERS; i++) {
        if (Player[i] && (Player[i]->flags_1fc & 0x80)) {
            dist = NuVecDistSqr(&Player[i]->collision_position, position, NULL);
            if (dist < range) {
                if (distance) {
                    *distance = dist;
                }
                return 1;
            }
        }
    }
    return 0;
}

extern "C" int AvailableToPlayer(unsigned int flags, int variant, int unknown, int all) {
    int i;

    for (i = 0; i < MAX_PLAYERS; i++) {
        if (Player[i]) {
            if (flags) {
                if ((Player[i]->character_data->model_flags & flags) != flags) {
                    continue;
                }
                if (!all) {
                    return 1;
                }
            }
            if (variant != -1) {
                if (Player[i]->character_data->game_character->variant != variant) {
                    continue;
                }
                if (!all) {
                    return 1;
                }
            }
            if (unknown == 0 || Player[i]->helmet == unknown) {
                return 1;
            }
        }
    }
    if (FreePlay || WORLD->level_idx == 0xb0) {
        for (i = 0; i < apicharsys->character_count; i++) {
            if (apicharsys->playermodelids[i] != -1 && ((g_unk037135c0[i].collect_index != -1 && Collected(i)) ||
                                                        (FreePlay && (g_unk037135c0[i].flags & 0x800) && g_unk006439e6))) {
                if (flags) {
                    if ((CDataList[i].model_flags & flags) != flags) {
                        continue;
                    }
                    if (!all) {
                        return 1;
                    }
                }
                if (variant != -1) {
                    if (g_unk037135c0[i].variant != variant) {
                        continue;
                    }
                    if (!all) {
                        return 1;
                    }
                }
                return 1;
            }
        }
    }
    return 0;
}

extern "C" GAMEOBJECT *GetOtherActivePlayer(GAMEOBJECT *obj) {
    GAMEOBJECT *other;

    if (obj == Player[0]) {
        other = Player[1];
    } else if (obj == Player[1]) {
        other = Player[0];
    } else {
        return NULL;
    }
    if (other && (other->flags_1fc & 0x80)) {
        return other;
    }
    return NULL;
}

extern "C" char *GetCharacterName(int id, GAMEOBJECT *obj) {
    if (obj) {
        if (obj->player.rider && obj->player.rider->character_data->name_id != -1) {
            id = obj->player.rider->id;
        } else {
            id = obj->id;
        }
    } else if (id == -1) {
        return TTab[1];
    }
    if (id == 0xa2 && Game.weirdo_named[0]) {
        return Game.weirdo_names[0];
    }
    if (id == 0xa3 && Game.weirdo_named[1]) {
        return Game.weirdo_names[1];
    }
    return TTab[CDataList[id].name_id];
}

extern "C" void ResetPlayerMoves(GAMEOBJECT *obj) {
    ResetPlayerPacket(&obj->player, obj->character_data);
    obj->movement_direction = v000;
    obj->player.hud_icon_timer = 0.0f;
    obj->player.input_toggle_hold_time = TOGGLEHOLDTIME;
    obj->flags_ef0 |= 0x10;
    ResetCharacterIdle(obj, 2, GetDefaultIdle(obj));
    if (obj->character_model->action_animations[1]) {
        ResetAnimPacket(&obj->anim_packet, 1);
        SetAnimTimeRandom(obj->character_model, &obj->anim_packet);
    } else {
        ResetAnimPacket(&obj->anim_packet, -1);
    }
    obj->previous_ground_flags = 0;
    obj->ground_flags = 0;
    SetGameObjectCharacterData(obj);
    obj->spawn_protection_timer = 0.0f;
    obj->vehicle_hit_timer = 0.0f;
    ResetCoinPacket(obj->player.coin_packet);
    obj->respawn_timer = 0.0f;
    obj->flags_1fc_word &= ~0x2000;
}

extern "C" void InitPlayerAI(GAMEOBJECT *obj) {
    unsigned char type;

    AutoSetAICapabilities(obj);
    obj->can_pull_levers = CanPullLevers(obj->id);
    obj->ai_packet.typemask = 0;
    obj->ai_packet.started_processing = 0;
    if (FreePlay && !(obj->flags_1f8 & 0x400)) {
        obj->ai_packet.typemask = ~(u64)0;
    } else if (LevelCharacterTypeIDFn) {
        type = LevelCharacterTypeIDFn(obj->character_data->name);
        if (type != 0xff) {
            if (type < 0x40) {
                obj->ai_packet.typemask = (u64)1 << type;
            } else {
                obj->ai_packet.typemask = ~(u64)0;
            }
        }
    }
    obj->flags_ef4 &= ~0x2d4;
    obj->run_speed_override = 1000000000.0f;
    obj->walk_speed_override = 1000000000.0f;
    obj->creature_set = 0;
    obj->doomed_escape_locator = NULL;
    obj->flags_ef0 &= ~0x63000327;
    obj->portal_flags &= ~0xff400076;
    obj->portal_flags |= 2;
    obj->gravity_height = 1000000000.0f;
    obj->scale_override = 1000000000.0f;
    obj->extra_layer_mask = 0;
    obj->ai_packet.move_range = DEFAULT_MOVE_RANGE;
    obj->ai_packet.move_range_returning = 0;
    if (obj->ai_packet.move_range > 0.0f) {
        obj->ai_packet.move_range_type = 1;
    } else {
        obj->ai_packet.move_range_type = 0;
    }
    obj->portal_flags &= ~0x8000;
    if (obj->character_data->model_flags & CHARACTER_MODEL_RESPAWN) {
        obj->portal_flags |= 0x10000;
    } else {
        obj->portal_flags &= ~0x10000;
    }
    obj->not_with_party = 0;
    obj->ai_packet.working_opponent_is_threat = 0;
    obj->ai_packet.been_spotted = 0;
    obj->portal_flags &= ~0xb20101;
    obj->ai_packet.working_nearest_opponent_range = 1000000000.0f;
    obj->ai_packet.working_opponent_rng = 1000000000.0f;
    obj->alert_target = NULL;
    obj->alert_timer = 0.0f;
    obj->ai_packet.nearest_opponent = NULL;
    obj->ai_packet.working_nearest_opponent = NULL;
    obj->ai_packet.opponent = NULL;
    obj->ai_packet.working_opponent = NULL;
    obj->ai_packet.knows_about = 0;
    obj->seen_opponents = 0;
    obj->opponent = 0;
    obj->last_attacker = NULL;
    obj->ai_packet.antinode_timer = 0.0f;
    obj->excluded_opponents = 0;
    obj->unknown_db0 = 0.0f;
    memset(obj->joint_overrides, 0, 2 * sizeof(obj->joint_overrides[0]));
    obj->joint_override_count = 0;
    obj->head_target = NULL;
    obj->ai_packet.dont_avoid_mask = 0;
    obj->collision_link = NULL;
    obj->collision_exclusion_mask = 0;
    if ((obj->character_data->model_flags & CHARACTER_MODEL_DONT_PUSH) && (obj->player_index == -1 || obj->player.rider)) {
        obj->flags_1fc_word |= 2;
    } else {
        obj->flags_1fc_word &= ~2;
    }
    if (obj->character_data->game_character->flags & 0x2000) {
        obj->flags_ef0 |= 0x10000000;
    } else {
        obj->flags_ef0 &= ~0x10000000;
    }
    obj->flags_1fc_word &= ~0x80800;
    obj->flags_ef0 &= ~0x80800000;
    if (WORLD->level_idx == 0x70 && obj->id == 0x82) {
        obj->flags_ef0 |= 0x80000;
    } else {
        obj->flags_ef0 &= ~0x80000;
    }
    ResetPlayerAI(obj);
}

extern "C" int NewPlayerCharacter(GAMEOBJECT *obj, int id, int old_id) {
    AIPATHINFO pathinfo;
    NUVEC velocity;
    AILOCATOR *escape_locator;
    int stuck_cnx_flags;
    int route_frame_state;
    int context;
    int vehicle;
    int lean;
    int hitpoints;
    int max_hitpoints;
    unsigned int flag;
    unsigned int keep;
    unsigned char current_route;
    unsigned char next_route;
    int moved;

    if (id == old_id || id < 0 || id >= MAX_CHARACTERS || apicharsys->playermodelids[id] == -1) {
        return 0;
    }
    if (!VehicleArea) {
        AddGameDebris(WORLD->game_debris_sys, 0x59, &obj->collision_position);
    }
    context = obj->player.character_context;
    lean = obj->player.movement_lean_angle;
    vehicle = obj->character_data->model_flags & CHARACTER_MODEL_VEHICLE;
    ResetKillMode(obj, 0, 1);
    DestroySnakeBody(obj);
    obj->id = id;
    obj->character_model = &apicharsys->models[apicharsys->playermodelids[id]];
    obj->character_data = &apicharsys->char_data[id];
    velocity = obj->velocity;
    hitpoints = obj->current_hp;
    escape_locator = obj->doomed_escape_locator;
    max_hitpoints = obj->max_hitpoints;
    flag = obj->flags_1fc_bit_13;
    keep = obj->flags_ef0_bit_18;
    current_route = obj->ai_packet.current_route;
    next_route = obj->ai_packet.next_route;
    pathinfo = obj->ai_packet.pathinfo;
    route_frame_state = obj->route_frame_state;
    stuck_cnx_flags = obj->ai_packet.stuck_cnx_flags;
    InitPlayerAI(obj);
    obj->flags_ef0_bit_18 = keep;
    obj->doomed_escape_locator = escape_locator;
    obj->ai_packet.current_route = current_route;
    obj->ai_packet.next_route = next_route;
    obj->ai_packet.pathinfo = pathinfo;
    obj->route_frame_state = route_frame_state;
    obj->ai_packet.stuck_cnx_flags = stuck_cnx_flags;
    obj->collision_scale = 1.0f;
    obj->layer_mask = obj->character_data->game_character->layer_mask;
    obj->player.shield_hitpoints = obj->character_data->game_character->shield_hitpoints;
    obj->player.saved_hitpoints = 4;
    ClearPlayerContext(obj, 1);
    ResetPlayerMoves(obj);
    SetGameObjectCharacterData(obj);
    ResetAnimPacket(&obj->anim_packet, -1);
    ResetPlayerContexts(&obj->player);
    GetTopBot(obj);
    GameObjectDimensions(obj);
    obj->player.hud_icon_timer = 2.0f;
    obj->player.input_toggle_hold_time = TOGGLEHOLDTIME;
    obj->flags_ef0 |= 0x10;
    InitPlayerShadow(obj);
    moved = SetPlayerOnSurface(obj, id == 0x5 || id == 0xde ? 2 : 1);
    ResetForceLineOfSight(obj);
    obj->flags_ef0 &= ~0x10000;
    obj->current_hp = hitpoints;
    obj->max_hitpoints = max_hitpoints;
    obj->flags_1fc_bit_13 = flag;
    obj->camera_blocked_time = 0.0f;
    if (obj->player.flags_e20 & 0x80000) {
        obj->player.weapon_scale = 1.0f;
    } else {
        obj->player.weapon_scale = 0.0f;
    }
    obj->player.weapon_draw_state = 0;
    if (!moved) {
        obj->velocity.y = velocity.y;
    } else {
        obj->player.ground_contact_grace_timer = g_unk0064d4d4;
    }
    if (context == 0x34 && FUN_00498850(obj, 0)) {
        obj->velocity.x = velocity.x;
        obj->velocity.z = velocity.z;
    }
    if (obj->velocity.y == 0.0f) {
        obj->velocity.y = -0.1f;
    }
    if (vehicle && (obj->character_data->model_flags & CHARACTER_MODEL_VEHICLE)) {
        obj->player.movement_lean_angle = lean;
    }
    obj->view_distance = apicharsys->char_data[obj->id].game_character->viewdistance;
    obj->hear_distance = apicharsys->char_data[obj->id].game_character->heardistance;
    obj->max_view_height = apicharsys->char_data[obj->id].game_character->maxviewheight;
    obj->min_view_height = apicharsys->char_data[obj->id].game_character->minviewheight;
    obj->flags_ef4_bit_8 = obj->character_data->game_character->flags >> 17;
    if (obj->id == 0xa4) {
        MOSEISLEYCITIZEN_Set(obj);
    } else if (obj->id == 0xc5) {
        CANTINAALIEN_Set(obj);
    } else if (obj->id == 0xe8) {
        CLOUDCITYCITIZEN_Set(obj);
    }
    SetTransparentFlag(obj);
    return 1;
}

extern "C" void ResetAICreature(GAMEOBJECT *obj, AISYS *aisys) {
    AICREATURE *creature;
    AIPATHINFO *pathinfo;
    AIROW *row;
    NUVEC offset;
    int yrot;

    if (!obj) {
        return;
    }
    ResetCode(obj);
    if (!aisys) {
        return;
    }
    InitPlayerAI(obj);
    ResetPlayerMoves(obj);
    ClearPlayerContext(obj, 1);
    ResetPlayerContexts(&obj->player);
    obj->current_hp = obj->max_hitpoints = obj->character_data->game_character->hitpoints;
    obj->player.shield_hitpoints = obj->character_data->game_character->shield_hitpoints;
    obj->player.saved_hitpoints = 4;
    creature = &aisys->creatures[obj->ai_packet.creatdataix];
    obj->creature_set = creature->set;
    if (creature->flags & 1) {
        obj->ai_packet.flags |= 0x80;
    } else {
        obj->ai_packet.flags &= ~0x80;
    }
    obj->ai_packet.flags &= ~0x40000;
    obj->view_distance = creature->viewdistance;
    obj->hear_distance = creature->heardistance;
    obj->max_view_height = creature->maxviewheight;
    obj->min_view_height = creature->minviewheight;
    offset.x = (obj->ai_packet.column + 1) / 2 * creature->xspacing;
    if (obj->ai_packet.column & 1) {
        offset.x = -offset.x;
    }
    offset.y = 0.0f;
    offset.z = -(obj->ai_packet.row * creature->zspacing);
    if (obj->ai_packet.n_times_spawned && obj->ai_packet.respawn_locator) {
        yrot = obj->ai_packet.respawn_locator->roty;
        NuVecRotateY(&offset, &offset, yrot);
        NuVecAdd(&obj->position, &offset, &obj->ai_packet.respawn_locator->pos);
        pathinfo = &obj->ai_packet.respawn_locator->pathinfo;
        obj->ai_packet.respawn_locator = NULL;
    } else {
        yrot = creature->roty;
        NuVecRotateY(&offset, &offset, yrot);
        NuVecAdd(&obj->position, &offset, &creature->pos);
        pathinfo = &creature->pathinfo;
    }
    obj->initial_position = obj->position;
    obj->collision_position = obj->position;
    plr_lastpos = obj->collision_position;
    obj->start_position = obj->collision_position;
    obj->velocity = v000;
    InitPlayerShadow(obj);
    SetPlayerOnSurface(obj, 0);
    obj->movement_facing_angle = obj->facing_angle = obj->movement_angle = yrot;
    NuVecRotateYValZ(&obj->facing_direction, 1.0f, (u16)yrot);
    AISysCharacterSetPath(&obj->ai_packet, pathinfo->path);
    AISysCharacterSetPathCnx(&obj->ai_packet, &obj->position, pathinfo->cnx, pathinfo->dir);
    obj->dead = 0;
    AIScriptProcessorInit(WORLD->ai_sys, &obj->ai_packet, &obj->ai_packet.processor, creature, creature->scriptname, NULL, 1, NULL, NULL);
    obj->ai_packet.insidenodeix = -1;
    obj->ai_packet.current_route = 0xff;
    obj->ai_packet.next_route = 0;
    AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)obj, &obj->ai_packet, 0xff, (signed char)obj->ground_flags);
    ResetAnimPacket(&obj->anim_packet, 1);
    SetAnimTimeRandom(obj->character_model, &obj->anim_packet);
    obj->ai_packet.goalp = obj->position;
    obj->ai_packet.goalr = 0.0f;
    obj->ai_packet.jumptonode = NULL;
    obj->helper_type = 0;
    obj->helper_wait = 0;
    obj->special_move_timer = 0.0f;
    obj->ai_packet.commander = 0;
    PortalCreature(obj, 1, 1, -1);
    obj->flags_1fc_word |= 0x1000;
    obj->ai_packet.n_times_spawned++;
    obj->ai_packet.state = 2;
    if (obj->ai_packet.group) {
        obj->ai_packet.group->alive |= (u64)1 << obj->ai_packet.groupix;
        row = &obj->ai_packet.group->rows[obj->ai_packet.row];
        row->alive |= (u64)1 << (obj->ai_packet.groupix - creature->nacross * obj->ai_packet.row);
        if (obj->ai_packet.column == 0) {
            row->p = obj->position;
            row->pathinfo = obj->ai_packet.pathinfo;
            row->roty = obj->movement_angle;
            row->turning = 0;
            row->nextcnx = NULL;
        }
    }
    obj->last_safe_position = obj->position;
    obj->ai_update_position = obj->position;
    if ((obj->character_data->model_flags & CHARACTER_MODEL_ONLY_ACTIVE_WHEN_TAKEN_OVER) && obj->character_model->action_animations[0x43]) {
        obj->player.character_context = 0x18;
        obj->player.context_animation = 0x43;
        obj->player.context_timer = 1000000000.0f;
        ResetAnimPacket(&obj->anim_packet, 0x43);
    }
}

extern "C" void ResetAICreatures(AISYS *aisys) {
    AICREATURE *creature;
    GAMEOBJECT *obj;
    int i;

    if (aisys && !aisys->done_reset) {
        aisys->done_reset = 1;
        obj = Obj;
        for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
            if ((obj->flags_1fc_word & 1) && (obj->flags_1f8 & 0x400)) {
                obj->flags_1fc_word &= ~0x1000;
                if (WORLD->level_progress && (WORLD->level_progress->disabled_ai_objects & ((u64)1 << i))) {
                    obj->dead = 1;
                } else {
                    creature = &aisys->creatures[obj->ai_packet.creatdataix];
                    obj->ai_packet.n_times_spawned = 0;
                    obj->ai_packet.state = 0;
                    AIScriptProcessorInit(WORLD->ai_sys, &obj->ai_packet, &obj->ai_packet.processor, creature, creature->scriptname,
                                          "InActive", 1, NULL, NULL);
                    if (obj->ai_packet.processor.aistate && obj->ai_packet.processor.aistate->name &&
                        NuStrICmp(obj->ai_packet.processor.aistate->name, "InActive") == 0) {
                        creature->activate_type = 2;
                    }
                    if (creature->activate_type != 0) {
                        continue;
                    }
                    if (Game.difficulty >= creature->activate_difficulty) {
                        if (creature->ngroup > 1 && creature->stagger_start > 0.0f && obj->ai_packet.groupix) {
                            obj->ai_packet.spawn_timer = obj->ai_packet.groupix * creature->stagger_start;
                            obj->ai_packet.state = 1;
                        } else {
                            ResetAICreature(obj, aisys);
                        }
                        continue;
                    }
                }
                obj->ai_packet.state = 4;
            }
        }
    }
}

extern "C" GAMEOBJECT *AddCreature(int id, int takeover) {
    GAMEOBJECT *obj;
    NUVEC position;
    float mover;
    int i;

    g_unk00661b88 = 0;
    if (id < 0) {
        return NULL;
    }
    if (id >= MAX_CHARACTERS) {
        return NULL;
    }
    if (apicharsys->playermodelids[id] == -1) {
        return NULL;
    }
    obj = AddGameObject();
    if (!obj) {
        return NULL;
    }
    obj->character_data = &apicharsys->char_data[id];
    obj->layer_mask = obj->character_data->game_character->layer_mask;
    obj->flags_1f8 = 0;
    obj->level_object_index = -1;
    memset(&obj->player, 0, sizeof(obj->player));
    obj->player_index = -1;
    position = *PlayerStartPos(obj);
    obj->flags_1f8 |= 2;
    if (takeover) {
        obj->flags_1f8 |= 0x4000;
    }
    obj->flags_1f8 |= 0x40;
    obj->player.pad = NULL;
    for (i = 0; i < 64; i++) {
        if (!(GamePad[i].runtime_flags & 1)) {
            obj->player.pad = &GamePad[i];
            GamePad[i].runtime_flags |= 1;
            break;
        }
    }
    obj->player.pad->input_mode = 1;
    if (WORLD->level_idx == 0xb0 && !obj->character_data->game_character->hitpoints) {
        obj->max_hitpoints = 1;
    } else {
        obj->max_hitpoints = obj->character_data->game_character->hitpoints;
    }
    obj->current_hp = obj->max_hitpoints;
    ResetPlayerPacket(&obj->player, obj->character_data);
    obj->movement_direction = v000;
    obj->player.shield_hitpoints = obj->character_data->game_character->shield_hitpoints;
    obj->player.saved_hitpoints = 4;
    obj->id = id;
    obj->character_model = &apicharsys->models[apicharsys->playermodelids[id]];
    obj->ai_packet.creatdataix = 0xff;
    SetGameObjectCharacterData(obj);
    obj->position = position;
    obj->collision_position = obj->initial_position = obj->start_position = position;
    obj->death_delay = 0.5f;
    GetTopBot(obj);
    GameObjectDimensions(obj);
    obj->anim_packet.animation_index = 1;
    if (obj->character_model && !obj->character_model->action_animations[1]) {
        for (i = 0; i < MAX_CHARACTER_ANIMS; i++) {
            if (obj->character_model->action_animations[i]) {
                break;
            }
        }
        if (i < MAX_CHARACTER_ANIMS) {
            obj->anim_packet.animation_index = i;
        }
    }
    ResetAnimPacket(&obj->anim_packet, obj->anim_packet.animation_index);
    ResetCharacterIdle(obj, 2, GetDefaultIdle(obj));
    ResetLights(&obj->position, &obj->lighting_packet);
    mover = g_unk00640ff8;
    if (id == 0x3c) {
        mover += obj->character_data->game_character->unknown_058;
    } else {
        mover += obj->bounds_radius;
    }
    obj->ai_packet.mover = mover;
    GameObjectOrigin(obj);
    obj->last_safe_position = obj->position;
    obj->ai_update_position = obj->position;
    obj->flags_ef4_bit_8 = obj->character_data->game_character->flags >> 17;
    if (obj->id == 0xa4) {
        MOSEISLEYCITIZEN_Set(obj);
    } else if (obj->id == 0xc5) {
        CANTINAALIEN_Set(obj);
    } else if (obj->id == 0xe8) {
        CLOUDCITYCITIZEN_Set(obj);
    }
    SetTransparentFlag(obj);
    return obj;
}

/* Changes the character of a player in free play: the next or the last one of the list that it may be. */
extern "C" void TogglePlayerCharacter(GAMEOBJECT *obj, int direction, int sound) {
    float hold_time = obj->player.input_toggle_hold_time;
    GAMEPAD *pad;
    int old_id;
    int left;
    int right;
    int right_mask;
    int index;
    int attempts;
    int allowed;
    int id;
    int area;
    int i;

    g_unk00661b8c = 0;
    if (Fade != -0.1f || (CInfo[obj->player.character_context].flags & 0x100) || obj->player.takeover_source != NULL ||
        WORLD->area_index == 0x1c || !FreePlay) {
        return;
    }
    pad = obj->player.pad;
    if ((MiniCutCam && (obj->flags_1fc_word & APIOBJECT_FLAG_PLAYER_ACTIVE) && !(obj->flags_1fc_word & 0x100)) || obj->dead ||
        pad == ViewCamGetGamePad() || obj->player.character_context == 15 || obj->player.character_context == 32 ||
        obj->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER || obj->player.character_context == CONTEXT_EATEN ||
        obj->player.takeover_source != NULL || obj->player.character_context == 62) {
        obj->player.input_toggle_hold_time = TOGGLEHOLDTIME;
        return;
    }
    old_id = obj->id;
    if (direction != 0) {
        left = direction <= 1;
    } else {
        right_mask = g_unk0066a384 ? 2 : 10;
        left = pad->buttons_pressed & 5;
        right = pad->buttons_pressed & right_mask;
        if (left && right) {
            left = right = 0;
        }
        if (!left && !right && (obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE)) {
            left = pad->buttons_held & 5;
            right = pad->buttons_held & right_mask;
            if (left && right) {
                left = right = 0;
            }
            if (!left && !right) {
                obj->player.input_toggle_hold_time = TOGGLEHOLDTIME;
            } else {
                obj->player.input_toggle_hold_time -= FRAMETIME;
                if (obj->player.input_toggle_hold_time <= 0.0f) {
                    obj->player.input_toggle_hold_time = g_unk00641000;
                } else {
                    left = right = 0;
                }
            }
        }
        hold_time = obj->player.input_toggle_hold_time;
        if (!left && !right) {
            return;
        }
    }
    for (index = 0; index < apicharsys->loaded_model_count; index++) {
        if (obj->id == apicharsys->models[index].model_id) {
            break;
        }
    }
    if (index >= apicharsys->loaded_model_count) {
        return;
    }
    allowed = 0;
    attempts = 0;
    do {
        if (left) {
            index--;
            if (index == -1) {
                index = apicharsys->loaded_model_count - 1;
            }
        } else {
            index++;
            if (index == apicharsys->loaded_model_count) {
                index = 0;
            }
        }
        id = apicharsys->models[index].model_id;
        attempts++;
        if (CDataList[id].move_fn == Move_DEFAULT) {
            continue;
        }
        if (VehicleArea) {
            if (!(CDataList[id].model_flags & CHARACTER_MODEL_VEHICLE) &&
                (!BonusArea || !(CDataList[id].model_flags & CHARACTER_MODEL_MINIKIT))) {
                continue;
            }
            if (BonusArea) {
                area = AreaFromMiniKitID(id);
                if (area != -1) {
                    if (!Game.area_save[area].minikit_complete) {
                        continue;
                    }
                } else {
                    if (id < 0x69 || id > 0x79) {
                        continue;
                    }
                    area = Old_AreaFromMiniKitID(id);
                    if (area == -1 || !Old_Game.characters[area][0]) {
                        continue;
                    }
                }
            }
        } else if ((CDataList[id].model_flags & CHARACTER_MODEL_VEHICLE) || (g_unk037135c0[id].flags & CHARACTER_GAME_CAN_TAKE_OVER)) {
            continue;
        }
        if (!BonusArea || !VehicleArea) {
            if (g_unk037135c0[id].flags & CHARACTER_GAME_EXTRA_TOGGLE) {
                if (!(obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) || (!g_unk006439e6 && (!GAMEDEMO || id != 0xa1))) {
                    continue;
                }
            } else if (g_unk037135c0[id].collect_index == -1 || !Collected(id)) {
                continue;
            }
        }
        if (GAMEDEMO) {
            for (i = 0; i < 3; i++) {
                if (id == g_unk006439a8[i]) {
                    break;
                }
            }
            if (i < 3 && g_unk03710710 <= i) {
                continue;
            }
        }
        if (obj->floor_height != NO_TERRAIN && obj->roof_height != NO_TERRAIN && obj->character_data->move_fn != Move_DEFAULT &&
            obj->roof_height - obj->floor_height <= CDataList[id].top - CDataList[id].bottom) {
            PlaySfx("MenuNoEntry", &obj->collision_position);
            continue;
        }
        if (!(obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) && id == 0x3c) {
            continue;
        }
        allowed = 1;
    } while (attempts <= apicharsys->loaded_model_count && !allowed && id != obj->id);
    if (attempts >= apicharsys->loaded_model_count) {
        return;
    }
    if (obj->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) {
        Done_AnyToggle = 1;
        if (!VehicleArea) {
            GameCam_Blend(GameCam, 1.0f, 0.0f, 1);
        }
    }
    NewPlayerCharacter(obj, id, old_id);
    RememberPlayerIDs(0, Player[0] ? Player[0]->id : -1, Player[1] ? Player[1]->id : -1);
    obj->player.input_toggle_hold_time = hold_time;
    if (sound) {
        PlaySfx("ToggleChar", &obj->collision_position);
    }
}

unsigned char DrawCharacterModel(CHARACTER_MODEL_LAYERS *model, ANIMPACKET *packet, NUMTX *mtx, NUMTX *secondary, NUMTX *tertiary,
                                 NUMTX *locators, GAMEOBJECT *obj, unsigned int layers);
void DrawParaphernalia(GAMEOBJECT *obj);

void DrawGameObjectsDraw() {
    GAMEOBJECT *obj;
    CHARACTER_MODEL_LAYERS *model;
    NUMTX *tertiary;
    NUMTX *secondary;
    int i;

    obj = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, obj++) {
        if (obj->flags_1f8 & 0x800) {
            if (obj->player.rider && obj->player.character_context == CHARACTER_CONTEXT_BEEN_TAKEN_OVER) {
                obj->model_draw_result = obj->player.rider->model_draw_result;
            }
            continue;
        }
        model = obj->character_model;
        tertiary = obj->reflection_active ? &obj->draw_tertiary_mtx : NULL;
        secondary = obj->flags_ef0 & 0x4000 ? &obj->draw_secondary_mtx : NULL;
        obj->model_draw_result = DrawCharacterModel(model, &obj->anim_packet, &obj->transform, secondary, tertiary,
                                                    obj->player.locator_matrices, obj, obj->layer_mask);
        obj->player.locators_updated = drawcharactermodel_locatorsupdated;
        if (obj->model_draw_result) {
            DrawParaphernalia(obj);
        } else if (obj->player.force_highlight_only && obj->player.glow_alpha > 0.0f && obj->player.glow_radius > 0.0f &&
                   WORLD->level_objects[obj->player.glow_model].active && !(obj->character_data->game_character->flags & 0x400)) {
            DrawForceGlowSprite(&obj->player.glow_position, obj->player.glow_radius, obj->player.glow_model,
                                obj->player.glow_alpha / g_unk0064d534);
        }
        if (obj->snake_body) {
            DrawSnakeBody(obj);
        }
        obj->origin_joint_ready = 1;
        if (obj->model_draw_result) {
            obj->flags_ef0 |= 0x8000;
        }
        if (!Paused && obj->character_data->post_animate_fn) {
            obj->character_data->post_animate_fn(obj);
        }
    }
}

void DrawGameObjects() {
    float farclip;

    farclip = global_camera.cfarclip;
    global_camera.cfarclip = VehicleArea ? g_unk0063c9c4 : g_unk0063c9c0;
    if (global_camera.cfarclip > farclip) {
        global_camera.cfarclip = farclip;
    }
    NuCameraSet(&global_camera);
    DrawGameObjectsDraw();
    global_camera.cfarclip = farclip;
    NuCameraSet(&global_camera);
}

extern "C" GAMEOBJECT *ActivateCharacter(char *name, NUVEC *position, int angle) {
    GAMEOBJECT *obj;

    if (name && (obj = GetNamedGameObject(WORLD->ai_sys, name)) && !(obj->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) && !MissionMode &&
        (!FreePlay || obj->creature)) {
        if (obj->ai_packet.creatdataix == AIPACKET_NO_CREATURE) {
            obj->flags_1fc_word |= APIOBJECT_FLAG_CHARACTER;
            AIScriptSetBaseScriptStateByName(&obj->ai_packet.processor, "Base");
            if (position) {
                obj->position = *position;
                obj->movement_facing_angle = obj->facing_angle = obj->movement_angle = angle;
                AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)obj, &obj->ai_packet, 0xff, 1);
                obj->initial_position = obj->position;
                obj->collision_position = obj->position;
                plr_lastpos = obj->collision_position;
                obj->start_position = obj->collision_position;
                obj->respawn_position = obj->position;
                obj->last_safe_position = obj->position;
                obj->ai_update_position = obj->position;
                obj->velocity = v000;
                InitPlayerShadow(obj);
                SetPlayerOnSurface(obj, 0);
            }
        } else {
            ResetAICreature(obj, WORLD->ai_sys);
        }
        LightGameObject(obj);
        return obj;
    }
    return NULL;
}

static UNK661918 g_unk00661918[2];
static PLAYERCOINPACKET g_unk00661978[2];
static SOCKPOSITION g_unk00661990[MAX_PLAYERS];
static FORCELOSSLOT g_unk00660d18[2];

extern "C" void InitPlayers(void) {
    GAMEOBJECT *obj;
    i16 *list;
    int i;

    memset(Player, 0, sizeof(Player));
    PLAYERCOUNT = 0;
    if (WORLD->current_level->flags & 2) {
        if (WORLD->area_index != 0x1c && !FreePlay) {
            if (UsePlayerList == 1) {
                list = FreePlayPlayers;
                if (FreePlayPlayers[0] != -1) {
                    if (apicharsys->playermodelids[FreePlayPlayers[0]] == -1) {
                        list = g_unk03706680;
                    } else if (FreePlayPlayers[1] != -1 && apicharsys->playermodelids[FreePlayPlayers[1]] == -1) {
                        list = g_unk03706680;
                    }
                }
            } else {
                list = g_unk03706680;
            }
        } else {
            list = FreePlayPlayers;
        }
        for (i = 0; list[i] != -1 && i < MAX_PLAYERS; i++) {
            obj = AddCreature(list[i], 1);
            if (!obj) {
                continue;
            }
            ResetCode(obj);
            Player[PLAYERCOUNT] = obj;
            obj->player.previous_sock_position = &g_unk00661990[PLAYERCOUNT];
            Player[PLAYERCOUNT]->player.torpedo = GetTorpedoPacket();
            Player[PLAYERCOUNT]->player_slot = PLAYERCOUNT;
            PLAYERCOUNT++;
            obj->flags_1044 |= 1;
            obj->max_hitpoints = 4;
            obj->helmet = 0;
            if (UsePlayerList) {
                obj->player_controlled = PlayerActive[obj->player_index];
                if (Area != g_unk03707784) {
                    obj->player.weapon_out = 0;
                } else if (UsePlayerList == 1) {
                    obj->player.weapon_out = g_unk03713520[obj->player_index];
                    obj->current_hp = g_unk03713108[obj->player_index];
                    if (obj->current_hp > 4) {
                        obj->current_hp = 4;
                    }
                    obj->helmet = g_unk037135b0[obj->player_index];
                    if (obj->player.torpedo) {
                        obj->player.torpedo->count = g_unk036f6050[obj->player_index];
                    }
                }
            } else {
                if (obj->object_id == 0) {
                    obj->flags_1fc_word |= APIOBJECT_FLAG_PLAYER_ACTIVE;
                } else {
                    obj->flags_1fc_word &= ~APIOBJECT_FLAG_PLAYER_ACTIVE;
                }
                g_unk03713108[obj->object_id] = obj->current_hp;
            }
            obj->view_distance = apicharsys->char_data[obj->id].game_character->viewdistance;
            obj->hear_distance = apicharsys->char_data[obj->id].game_character->heardistance;
            obj->max_view_height = apicharsys->char_data[obj->id].game_character->maxviewheight;
            obj->min_view_height = apicharsys->char_data[obj->id].game_character->minviewheight;
            obj->ai_packet.working_nearest_opponent_range = 1.0e9f;
            obj->ai_packet.working_opponent_rng = 1.0e9f;
            obj->ai_packet.nearest_opponent = NULL;
            obj->ai_packet.working_nearest_opponent = NULL;
            obj->ai_packet.opponent = NULL;
            obj->ai_packet.working_opponent = NULL;
            obj->ai_packet.knows_about = 0;
            obj->seen_opponents = 0;
            obj->opponent = NULL;
            obj->last_attacker = NULL;
            obj->alert_target = NULL;
            obj->alert_timer = 0.0f;
            obj->ai_packet.antinode_timer = 0.0f;
            obj->ai_packet.flags &= ~0x5000;
            obj->excluded_opponents = 0;
            obj->unknown_db0 = 0.0f;
            obj->portal_flags &= ~0x101;
        }
    }
    UsePlayerList = 0;
    for (i = 0; i < 2; i++) {
        if (Player[i]) {
            Player[i]->player.coin_packet = &g_unk00661978[i];
            Player[i]->player.coin_packet->last_coin = -1;
            if (Area == g_unk03707784) {
                Player[i]->player.coin_packet->coins = g_unk03713500[i];
            } else {
                Player[i]->player.coin_packet->coins = 0;
            }
            if (GAMEDEMO) {
                g_unk03713500[i] = g_unk0370fed8[i];
                Player[i]->player.coin_packet->coins = g_unk03713500[i];
            }
            Player[i]->player.gizforce_los_info = &g_unk00660d18[i];
            Player[i]->player.gizforce_blocked = g_unk00661918[i].blocked;
        }
    }
    RememberPlayerIDs(0, Player[0] ? Player[0]->id : -1, Player[1] ? Player[1]->id : -1);
}

extern "C" void InitAICreatures(AISYS *aisys) {
    AICREATURE *creature;
    AIGROUP *group;
    GAMEOBJECT *obj;
    int i;
    int j;

    if (g_unk0066a380 || MissionMode || !aisys) {
        return;
    }
    for (i = 0; i < aisys->ncreatures; i++) {
        creature = &aisys->creatures[i];
        group = NULL;
        for (j = 0; j < creature->ngroup; j++) {
            if (!(creature->validpos & ((u64)1 << j))) {
                continue;
            }
            obj = AddCreature(creature->aitype, 1);
            if (!obj) {
                continue;
            }
            obj->flags_1fc_word &= ~APIOBJECT_FLAG_CHARACTER;
            obj->flags_1f8 |= 0x400;
            if (apicharsys->char_data[creature->aitype].model_flags & 0x200) {
                obj->flags_1f8 |= APIOBJECT_SIDE_NEUTRAL;
            } else if (apicharsys->char_data[creature->aitype].model_flags & 4) {
                obj->flags_1f8 |= APIOBJECT_SIDE_BADDIE;
            }
            obj->flags_1044 |= 1;
            if (apicharsys->char_data[creature->aitype].model_flags & 0x1000) {
                obj->flags_1044 |= 4;
            }
            obj->ai_packet.creatdataix = i;
            if (j == 0 && creature->ngroup > 1 && creature->stagger_start == 0.0f) {
                group = CreateAIGroup(aisys, creature->nacross, creature->xspacing, creature->zspacing,
                                      obj->character_data->game_character->run_speed);
            }
            if (group) {
                AddToAIGroup(group, (APIOBJECT *)obj);
            }
            obj->ai_packet.area = creature->area;
            obj->ai_packet.locator = creature->locator;
            obj->ai_packet.respawn_locator = creature->respawn_locator;
            obj->creature_set = creature->set;
        }
    }
    aisys->done_reset = 0;
}

/* The characters the player owns, ended by -1. */
i16 g_unk00641a88[MAX_COLLECTED + 2] = {0x12, 0xca, 0xa2, 0xa3, -1};
