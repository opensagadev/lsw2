// from saga-pc src/legogame/game_obj.cpp and src/legoapi/gameobjects.cpp
#include "legoapi/gameobject.h"
#include "legoapi/world.h"
#include "legoapi/areas.h"
#include "legoapi/audio.h"
#include "legoapi/bolts.h"
#include "legoapi/minikits.h"
#include "legoapi/edsplines.h"
#include "legoapi/explosions.h"
#include "legoapi/fx.h"
#include "legoapi/gamepads.h"
#include "legoapi/levels.h"
#include "legoapi/lighting.h"
#include "legoapi/parts.h"
#include "legoapi/snake.h"
#include "legoapi/surfaces.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/cheats.h"
#include "legoapi/doors.h"
#include "legoapi/gamemessages.h"
#include "legoapi/zipups.h"
#include "legogame/creature.h"
#include "legogame/customise.h"
#include "legogame/gizmopickup.h"
#include "legogame/panel.h"
#include "legogame/speederchase.h"
#include "legogame/game.h"
#include "legogame/game_deb.h"
#include "legogame/game_obj.h"
#include "legogame/gameai.h"
#include "legogame/gamecam.h"
#include "legogame/missions.h"
#include "legogame/motion.h"
#include "legogame/move.h"
#include "legogame/players.h"
#include "legogame/torpedo.h"

#include <string.h>

extern "C" {
#include "gameapi/gamelib/audio.h"
#include "gameapi/gamelib/NewTerrain.h"
#include "gameapi/rtl/rtl.h"
#include "gameapi/ai/aisys/socksys.h"
#include "nu2api/nu3d/nuportal.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nurand.h"

    void NuSoundClearLoopHold(NUVEC *position, int unknown);
    void SetPlayer(void);
    void PlayerRumble(GAMEOBJECT *object);
    void MovePlayerSpline(GAMEOBJECT *object);
    void MovePlayer(GAMEOBJECT *object);
    void AnimatePlayer(GAMEOBJECT *object);
    int TagCode(GAMEOBJECT *from, GAMEOBJECT *to, int silent);
    void RememberPlayerIDs(int force, int first, int second);
    int InDoubleScoreZone(GAMEOBJECT *object);
    extern float Hub_PadSpeed[2];
    extern GAMEOBJECT *CarWashHack;
    extern int g_unk037060b8;
    extern unsigned char *RoomVisible;
    extern NUVEC g_unk03735dfc;
    extern float g_unk0066b6e0[2];
    extern float Fade;
    extern int DoubleScore;
    extern int dagobah_training;
    extern GAMEOBJECT *player_tag_to;
    extern GAMEOBJECT *player_tag_from;
    extern float player_tag_timer;
    extern int do_player_tag;
}

float g_unk00645788 = 22.4f;
float g_unk0064578c = -22.4f;
static int g_unk00645790 = 200000;
static float g_unk00645794 = 0.1f;
static float g_unk00645798 = 2.0f;
static NUVEC g_unk0064579c = {0.0f, 0.0f, -0.05f};
int g_unk006457ac = 1; /* the adaptive difficulty: 0 easier, 2 harder */

/* A speeder bike that flies on after its rider was killed. */
typedef struct BIKEPART {
    SPLINEPOS position;   /* 0x00 */
    unsigned char active; /* 0x20 */
    GAMEOBJECT *rider;    /* 0x24 */
    NUVEC rider_position; /* 0x28 */
} BIKEPART;

BIKEPART KillPartsBikes[4];

/* What the next ObjHitObj is not to do, and the bolt that hits. */
extern "C" {
    int objhitobj_nohurtsfx;
    BOLT *objhitobj_bolt;
    int objhitobj_noimpactsfx;
}
int g_unk00669acc;
int KillPartsPreviousVariant;

float CombatNpcKillDifficultyAmount = 0.01f;
float CombatPlayerDeathDifficultyAmount = -0.025f;
static signed char g_unk00643980[9][4] = {
    {-1, -1, -1, -1}, {-1, -1, -1}, {-1, -1}, {-1}, {0}, {1}, {1, 1}, {1, 1, 1}, {1, 1, 1, 1},
};
extern "C" {
    signed char (*adtab)[4] = &g_unk00643980[4];
    int g_unk00645620 = 1;
    int timebase_updates = 1;
    int g_unk00645628 = 3;
    float InteractionArrowScale = 0.7f;
    TERSURFACE TerSurface[32] = {
        {1.0f, {255, 255}},       {1.0f, {255, 255}, 65},   {1.0f, {255, 255}, 2},    {1.0f, {255, 255}, 8},   {1.0f, {255, 255}},
        {1.0f, {255, 255}},       {1.0f, {255, 255}},       {1.0f, {255, 255}, 2048}, {1.0f, {255, 255}},      {1.0f, {255, 255}, 8192},
        {1.0f, {255, 255}, 10},   {1.0f, {255, 255}, 67},   {1.0f, {19}, 16},         {1.0f, {20}, 16},        {1.0f, {255, 255}, 8192},
        {1.0f, {255, 255}, 8192}, {0.1f, {255, 255}, 1088}, {0.2f, {255, 255}, 2},    {1.0f, {255, 255}, 81},  {1.0f, {255, 255}, 512},
        {1.0f, {255, 255}, 8192}, {1.0f, {255, 255}, 514},  {1.0f, {255, 255}, 64},   {1.0f, {255, 255}, 192}, {1.0f, {255, 255}, 8192},
        {1.0f, {255, 255}, 4160}, {1.0f, {255, 255}},       {1.0f, {255, 255}, 5184}, {1.0f, {255, 255}, 256}, {1.0f, {255, 255}, 320},
        {1.0f, {255, 255}, 64},   {1.0f, {255, 255}, 64},
    };
    TERSURFACE g_unk00645730[11] = {
        {1.0f, {255, 255}},    {2.0f, {255, 255}}, {2.0f, {255, 255}}, {1.0f, {255, 255}, 1}, {1.0f, {255, 255}}, {1.0f, {255, 255}, 32},
        {1.0f, {255, 255}, 1}, {1.0f, {255, 255}}, {1.0f, {255, 255}}, {1.0f, {255, 255}},    {1.0f, {255, 255}},
    };
}

u16 g_unk0370fe44;
u16 g_unk0370fe4c;

void ClearGameObjects(void) {
    memset(Obj, 0, sizeof(GAMEOBJECT) * 64);
    APIObjectDestroyAll(WORLD->object_sys);
    HIGHGAMEOBJECT = 0;
}

void CountGameObjects(void) {
    int i;
    HIGHGAMEOBJECT = 0;
    for (i = 0; i < 64; i++) {
        if ((Obj[i].flags_1fc & 1) != 0) {
            HIGHGAMEOBJECT = i + 1;
        }
    }
}

GAMEOBJECT *AddGameObject(void) {
    GAMEOBJECT *object = APIObjectCreate(WORLD->object_sys);
    if (object != NULL) {
        object->origin_scale = 1.0f;
        object->collision_scale = 1.0f;
        object->flags_1fc_word |= 0x1001;
        object->sock_index = -1;
        object->reflection_height = 2000000.0f;
        object->movement_mode = 2;
        object->collision_identity_mask = (u64)1 << object->object_id;
        object->layer_mask = 1;
        object->roof_height = 2000000.0f;
        object->water_height = 2000000.0f;
        object->floor_height = 2000000.0f;
        object->roof_surface_id = -1;
        object->ground_layer = -1;
        object->floor_surface = -1;
        CountGameObjects();
        object->objptr = object;
        object->ai_packet.apiobj = (APIOBJECT *)object;
        object->ai = &object->ai_packet;
        return object;
    }
    return NULL;
}

void RemoveGameObject(GAMEOBJECT *object) {
    GAMEOBJECT *other;

    int i;
    if (object == NULL) {
        return;
    }
    other = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; ++i, ++other) {
        other->collision_contact_mask &= ~object->collision_identity_mask;
        other->ai_packet.knows_about &= ~((u64)1 << object->object_id);
        other->seen_opponents &= ~((u64)1 << object->object_id);
        other->excluded_opponents &= ~((u64)1 << object->object_id);
    }
    if (object->player.pad != NULL) {
        object->player.pad->runtime_flags &= ~1u;
    }
    DestroySnakeBody(object);
    if (object->player.torpedo != NULL) {
        FreeTorpedoPacket(object->player.torpedo);
        object->player.torpedo = NULL;
    }
    if (WORLD->ai_sys != NULL) {
        for (i = 0; i < WORLD->ai_sys->nareas; i++) {
            if ((((u64)1 << object->object_id) & WORLD->ai_sys->areas[i].checks) != 0) {
                CheckAIArea(&WORLD->ai_sys->areas[i]);
            }
        }
    }
    APIObjectDestroy(WORLD->object_sys, object);
    CountGameObjects();
}

void GameObjectDimensions(GAMEOBJECT *object) {
    float radius;
    PLAYERCHARACTERCONFIG *config;
    if (object->use_model_origin > 0 && object->player.shield_scale == 1.0f) {
        config = object->character_data->game_character;
        if (config->shield_locator != -1 && object->character_model->points_of_interest[config->shield_locator] != NULL &&
            object->origin_joint_ready != 0) {
            object->bounds_radius = object->bounds_half_height =
                object->character_data->game_character->unknown_058 * object->collision_scale;
            return;
        }
    }
    radius = object->collision_radius;
    object->bounds_radius = radius;
    object->bounds_half_height = object->collision_half_height;
    if (object->id == 0x2a && object->player.character_context == 0x18 && object->player.context_animation == 0x43) {
        object->bounds_radius = radius * 2.0f;
    }
}

void ScaleGameObject(GAMEOBJECT *object) {
    CHARACTERDATA *character = object->character_data;
    object->scaled_radius = character->scaled_radius * object->origin_scale;
    object->collision_radius = object->collision_radius_unscaled * object->origin_scale;
    object->collision_half_height = object->collision_radius * object->collision_y_scale;
    object->scaled_height = (character->top - character->bottom) * object->collision_scale;
}

void GetTopBot(GAMEOBJECT *object) {
    object->character_bottom = object->character_data->bottom;
    object->character_top = object->character_data->top;
    object->collision_y_scale = (object->character_top - object->character_bottom) / (object->collision_radius_unscaled * 2.0f);
}

void CreatureCrate_Stop(PART *part) {
    GAMEOBJECT *object = (GAMEOBJECT *)part->owner;
    i16 debris;
    int type;
    if (object != NULL) {
        debris = FindGameDebris(WORLD->game_debris_sys, "CRATE_POP");
        if (debris != -1) {
            AddGameDebris(WORLD->game_debris_sys, debris, (NUVEC *)&part->mtx._30);
        }
        type = PARTLookupType("CRATE_PART");
        if (type != -1) {
            AddFiniteShotPART(type, (NUVEC *)&part->mtx._30, 1);
        }
        object->ai_packet.state = 2;
        object->flags_1fc_word |= 0x1000;
        PlaySfx("Explode1", (NUVEC *)&part->mtx._30);
        GameCam_Judder(GameCam, 0.1f, 0, NULL);
        NewRumbleAllPlayers(0.0f, 0.0f, 2);
    }
}

void CreatureCrate_MoveFn(PART *part, float time) {
    part->general_float -= time;
    if (part->general_float <= 0.0f) {
        part->MoveFn = NULL;
        part->DrawFn = NULL;
    }
}

int CreatureCrate_DrawFn(PART *part) {
    if (part->general_float > 0.0f) {
        return 0;
    }
    return 1;
}

void SetToLastSafePos(GAMEOBJECT *object) {
    object->start_position = object->last_safe_position;
    object->position = object->last_safe_position;
    object->ai_update_position = object->last_safe_position;
}

int NoLayerKill(GAMEOBJECT *object) {
    if (object->id == 10 && object->ground_layer == 6) {
        return 1;
    }
    return 0;
}

void UpdateLastSafePosition(GAMEOBJECT *object) {
    signed char context;
    GAMEOBJECT *vehicle;
    int unsafe;
    if (object->dead == 0 && (context = object->player.character_context) != 0x2c && (object->flags_1fc_word & 4) == 0) {
        object->previous_position = object->position;
        vehicle = object->player.takeover_source != NULL && context == 0x3d ? object->player.takeover_source : object;
        if ((vehicle->floor_surface != -1 && (TerSurface[vehicle->floor_surface].flags & 0xc041) != 0)) {
            unsafe = 1;
        } else if ((vehicle->ground_layer != -1 && ((g_unk00645730[vehicle->ground_layer].flags & 1) != 0 || vehicle->ground_layer == 9))) {
            unsafe = 1;
        } else {
            unsafe = 0;
        }
        if (!object->flags_ef0_bit_31 &&
            (object->ground_flags != 0 || context == 0x3d || context == 0x3b || (context == 0x3e && WORLD->level_idx != 0x8c) ||
             VehicleArea != 0 ||
             ((object->character_data->model_flags & 0x2000) != 0 && object->character_data->game_character->hover_height > 0.0f) ||
             ((object->character_data->model_flags & 0x8000) != 0 && object->player.jump_variant_state == 1)) &&
            object->floor_height != 2000000.0f &&
            (((object->terrain_platform_id == -1 || object->terrain_platform_id == LevSafePlatID[0] ||
               object->terrain_platform_id == LevSafePlatID[1]) &&
              (object->supporting_platform_id == -1 || object->supporting_platform_id == LevSafePlatID[0] ||
               object->supporting_platform_id == LevSafePlatID[1])) ||
             (WORLD->level_idx == 0xe && object->floor_surface == 0xe) ||
             (WORLD->level_idx == 0x62 && object->floor_surface == 0x18 && object->player_controlled && object->ground_layer == -1) ||
             (WORLD->level_idx == 0x2a && object->id == 0x9c)) &&
            object->floor_height - 0.1f < object->lower_position.y && !unsafe) {
            object->last_safe_position = object->position;
            object->player.fall_recovery_timer = 0.0f;
            if (object->ai_packet.pathinfo.onpath &&
                (object->ai_packet.pathinfo.cnx->flags[1] | object->ai_packet.pathinfo.cnx->flags[0]) == 0) {
                if (object->player.takeover_owner != NULL && context != 0x3e && context != 0x3d) {
                    object->player.takeover_owner = NULL;
                }
                object->respawn_position = object->position;
                object->flags_1fc_bit_13 = 1;
            }
            if ((object->player_index == 0 || object->player_index == 1) && object->player.keep_time <= 0.0f &&
                GameCam->blend_time >= GameCam->blend_duration && object->sock_index != -1) {
                if (object->player.takeover_owner != NULL && context != 0x3e && context != 0x3d) {
                    object->player.takeover_owner = NULL;
                }
                object->player.unknown_4b0 = object->position;
            }
        } else if (object->player_controlled && object->ground_layer != -1 && (g_unk00645730[object->ground_layer].flags & 1) != 0 &&
                   NoLayerKill(object) == 0) {
            if (object->player.fall_recovery_timer <= 0.0f) {
                object->player.fall_hover_height = object->position.y;
            }
            object->player.fall_recovery_timer += FRAMETIME;
        } else {
            object->player.fall_recovery_timer = 0.0f;
        }
    }
    if (!(WORLD->level_idx == 0x8c && disable_narrow_socks == 0 && object->id == 0x19 && object->player.takeover_source != NULL &&
          object->player.takeover_source->player_controlled) &&
        !object->player_controlled && object->player.character_context != 0x3b && object->flags_1fc_bit_13) {
        if (object->ai_packet.pathinfo.onpath && object->player.takeover_owner != NULL && object->player.character_context != 0x3e &&
            object->player.character_context != 0x3d) {
            object->player.takeover_owner = NULL;
        }
        object->last_safe_position = object->respawn_position;
    }
    object->flags_ef0_bit_31 = 0;
}

void LightGameObject(GAMEOBJECT *object) {
    float target;
    int i;
    rtlResetEx(&object->lighting_packet, 1);
    rtlApplySetScale(WORLD->rtl_set, &object->lighting_packet, &object->collision_position, 0, -1, 1.0f);
    target = object->floor_height != 2000000.0f && (TerSurface[object->floor_surface].flags & 8) != 0 ? 1.0f : 0.0f;
    if (object->flags_ef0 & 0x10) {
        object->player.surface_flag8_scale = target;
    } else {
        object->player.surface_flag8_scale = SeekLinearF(object->player.surface_flag8_scale, target, FRAMETIME * 3.0f);
    }
    if (object->flags_ef0 & 0x10) {
        object->lighting_state.ambient = *(NUVEC *)&object->lighting_packet.amb;
    } else {
        object->lighting_state.ambient.x = SeekValF(object->lighting_state.ambient.x, object->lighting_packet.amb.r, 5.0f);
        object->lighting_state.ambient.y = SeekValF(object->lighting_state.ambient.y, object->lighting_packet.amb.g, 5.0f);
        object->lighting_state.ambient.z = SeekValF(object->lighting_state.ambient.z, object->lighting_packet.amb.b, 5.0f);
    }
    for (i = 0; i < 3; i++) {
        if (object->flags_ef0 & 0x10) {
            object->lighting_state.intensity[i] = *(NUVEC *)&object->lighting_packet.cols[i];
            object->lighting_state.direction[i] = object->lighting_packet.dirs[i];
        } else {
            object->lighting_state.intensity[i].x =
                SeekValF(object->lighting_state.intensity[i].x, object->lighting_packet.cols[i].r, 5.0f);
            object->lighting_state.intensity[i].y =
                SeekValF(object->lighting_state.intensity[i].y, object->lighting_packet.cols[i].g, 5.0f);
            object->lighting_state.intensity[i].z =
                SeekValF(object->lighting_state.intensity[i].z, object->lighting_packet.cols[i].b, 5.0f);
            object->lighting_state.direction[i].x =
                SeekValF(object->lighting_state.direction[i].x, object->lighting_packet.dirs[i].x, 5.0f);
            object->lighting_state.direction[i].y =
                SeekValF(object->lighting_state.direction[i].y, object->lighting_packet.dirs[i].y, 5.0f);
            object->lighting_state.direction[i].z =
                SeekValF(object->lighting_state.direction[i].z, object->lighting_packet.dirs[i].z, 5.0f);
        }
        if (object->lighting_state.direction[i].x == 0.0f && object->lighting_state.direction[i].y == 0.0f &&
            object->lighting_state.direction[i].z == 0.0f) {
            object->lighting_state.direction[i] = object->lighting_packet.dirs[i];
        } else {
            NuVecNorm(&object->lighting_state.direction[i], &object->lighting_state.direction[i]);
        }
    }
    object->flags_ef0 &= ~0x10;
}

void DropOut(int player, int resume, int force) {
    GAMEOBJECT *object;
    GAMEOBJECT *other;
    NUVEC direction;
    int movement;
    int tertiary;
    int secondary;
    object = Player[player];
    if (players_cannot_exit_speeder == 0 || object->id != 0x19 || object->player.takeover_source == NULL || object->player_index == -1) {
        ReleaseTakeOver(object);
    }
    object = Player[player];
    secondary = object->player.secondary_lean_angle;
    movement = object->player.movement_lean_angle;
    tertiary = object->player.tertiary_lean_angle;
    ReleaseEat(object);
    if (VehicleArea != 0) {
        ResetPlayerPacket(&object->player, object->character_data);
        object->player.secondary_lean_angle = secondary;
        object->player.movement_lean_angle = movement;
        object->player.tertiary_lean_angle = tertiary;
    }
    object->player_controlled = 0;
    AICreatureResumeScript(object);
    if (VehicleArea != 0) {
        StartDropOut(object);
    }
    if (object->dead != 0) {
        g_unk03713108[player] = object->max_hitpoints;
    } else {
        g_unk03713108[player] = object->current_hp;
    }
    if (VehicleArea == 0) {
        GameCam_Blend(GameCam, 1.0f, 0.0f, 1);
    } else {
        GameCam_Blend(GameCam, 0.5f, 0.0f, 1);
    }
    if (resume != 0) {
        ResumeGame(1);
    }
    other = Player[player == 0];
    if (other != NULL) {
        NuVecSub(&direction, &other->collision_position, &GameCam->position);
        if (NewRayCast(&GameCam->position, &direction, 0.0f, 0) != 0) {
            GameCam_Reset(GameCam);
        }
    }
}

static int Collide2Objects(APIOBJECT *first, APIOBJECT *second) {
    float first_vertical_velocity = first->vel.y;
    float second_vertical_velocity = second->vel.y;
    GAMEOBJECT *first_object = (GAMEOBJECT *)first->objptr;
    GAMEOBJECT *second_object = (GAMEOBJECT *)second->objptr;
    float maximum_velocity;
    float velocity_squared;
    float maximum_squared;
    float scale;
    int collision_result = APIObjectCollision2D(first, second);
    if (collision_result == 2 && ((BonusArea == 0 || VehicleArea == 0) && VehicleArea == 0)) {
        if ((first_object->character_data->game_character->flags & 0x1000) &&
            first->xz_vel > first_object->character_data->game_character->run_speed * 0.5f) {
            StartFlatten(first_object, second_object);
        } else if ((second_object->character_data->game_character->flags & 0x1000) &&
                   second->xz_vel > second_object->character_data->game_character->run_speed * 0.5f) {
            StartFlatten(second_object, first_object);
        } else if (second_vertical_velocity < 0.0f && (first_object->character_data->game_character->flags & 0x40) &&
                   first_object->level_object_index == -1) {
            first->vel.y = first->vel.y + (second_vertical_velocity * 0.5f);
        } else if (first_vertical_velocity < 0.0f && (second_object->character_data->game_character->flags & 0x40) &&
                   second_object->level_object_index == -1) {
            second->vel.y += first_vertical_velocity * 0.5f;
        }
    }
    maximum_velocity = first->character_data->game_character->run_speed * 1.25f;
    if (maximum_velocity < 1.0f) {
        maximum_velocity = 1.0f;
    }
    velocity_squared = first->vel.x * first->vel.x + first->vel.z * first->vel.z;
    maximum_squared = maximum_velocity * maximum_velocity;
    if (velocity_squared > maximum_squared) {
        scale = maximum_velocity / NuFsqrt(velocity_squared);
        first->vel.x *= scale;
        first->vel.z *= scale;
    }
    maximum_velocity = second->character_data->game_character->run_speed * 1.25f;
    if (maximum_velocity < 1.0f) {
        maximum_velocity = 1.0f;
    }
    velocity_squared = second->vel.x * second->vel.x + second->vel.z * second->vel.z;
    maximum_squared = maximum_velocity * maximum_velocity;
    if (velocity_squared > maximum_squared) {
        scale = maximum_velocity / NuFsqrt(velocity_squared);
        second->vel.x *= scale;
        second->vel.z *= scale;
    }
    return collision_result;
}

void CollideGameObjects(void) {
    int count = 0;
    unsigned int player_slot_mask = 0;
    unsigned int hover_mask = 0;
    unsigned int no_hover_mask = 0;
    unsigned int player_mask = 0;
    unsigned int flattened_mask = 0;
    unsigned int narrow_mask = 0;
    GAMEOBJECT *object;
    GAMEOBJECT *other;
    APIOBJECT *objects[64];
    APIOBJECT **next_object;
    NUVEC minimums[64];
    NUVEC maximums[64];
    NUVEC *minimum;
    NUVEC *maximum;
    NUVEC direction;
    PLAYERCHARACTERCONFIG *config;
    u64 bit;
    int controlled;
    int i;
    int j;
    if (WORLD->area_index != -1 && (AData[WORLD->area_index].flags & 0x20) != 0) {
        return;
    }
    for (i = 0; i < HIGHGAMEOBJECT; i++) {
        object = &Obj[i];
        if ((object->flags_1fc_word & 1) != 0) {
            bit = (u64)1 << object->object_id;
            if (object->player_index != -1) {
                player_slot_mask |= (unsigned int)bit;
            }
            config = object->character_data->game_character;
            if (object->character_data->game_character->hover_height > 0.0f) {
                hover_mask |= (unsigned int)bit;
            } else {
                no_hover_mask |= (unsigned int)bit;
            }
            controlled = object->player_controlled;
            if ((controlled || (WORLD->level_idx == 0x4e && object->id == 7)) && (config->flags & 0x40) == 0) {
                player_mask |= (unsigned int)bit;
            }
            if (object->player.character_context == 0x3f && !controlled) {
                flattened_mask |= (unsigned int)bit;
            }
            if (WORLD->level_idx == 0x8c && disable_narrow_socks == 0 && object->id == 0x19 && object->player_index != -1) {
                narrow_mask |= (unsigned int)bit;
            }
        }
    }
    next_object = objects;
    minimum = minimums;
    maximum = maximums;
    for (i = 0, object = Obj; i < HIGHGAMEOBJECT; i++, object++) {
        if ((object->flags_1fc_word & 1) != 0 && (object->flags_1fc_word & 0x1000) != 0 && object->dead == 0 &&
            object->model_draw_result != 0 && object->use_model_origin >= 2 && object->player.character_context != 0x3d &&
            object->player.character_context != 0x3e && object->player.character_context != 0xf &&
            object->player.character_context != 0x3b &&
            (object->player.character_context != 0x27 || object->player.context_animation != 0x66) &&
            (object->player.character_context != 0x20 || object->player.context_phase != 1) &&
            (object->character_data->game_character->flags & 0x8000) == 0 && object->id != 0xcb && (object->player.flags_e20 & 0x40) == 0 &&
            (object->player.character_context != 0x11 || (object->player.attached_zipup->flags & 1) == 0)) {
            *minimum++ = object->collision_min;
            *maximum++ = object->collision_max;
            *next_object++ = (APIOBJECT *)object;
            count++;
            object->collision_exclusion_mask = 0;
            if ((object->character_data->game_character->flags & 0x1000) != 0) {
                object->collision_exclusion_mask = flattened_mask;
            }
            if (object->level_object_index != -1) {
                object->collision_exclusion_mask |= player_mask;
                for (j = 0; j < 8; j++) {
                    other = Player[j];
                    if (other != NULL && (other->flags_1fc_word & 1) != 0 && (other->flags_1fc_word & 0x1000) != 0 && object != other &&
                        other->player.platform_push_timer > 0.0f && other->supporting_platform_id == object->level_object_index) {
                        direction.x = object->collision_position.x - other->collision_position.x;
                        direction.y = 0.0f;
                        direction.z = object->collision_position.z - other->collision_position.z;
                        NuVecNorm(&direction, &direction);
                        object->movement_direction_x = direction.x;
                        object->movement_direction_z = direction.z;
                    }
                }
            }
            if (object->player.character_context == 0 && object->player.airborne_collision_target != NULL) {
                object->collision_exclusion_mask |= (u64)1 << object->player.airborne_collision_target->object_id;
            }
            if (WORLD->level_idx == 0x8c && disable_narrow_socks == 0 && object->id == 0x19 && object->player_index != -1) {
                object->collision_exclusion_mask |= narrow_mask;
            }
            if (VehicleArea != 0) {
                if (object->player_index != -1) {
                    if (object->character_data->game_character->hover_height != 0.0f) {
                        object->collision_exclusion_mask |= hover_mask;
                    } else {
                        object->collision_exclusion_mask |= hover_mask & ~player_slot_mask;
                    }
                } else {
                    if (object->character_data->game_character->hover_height != 0.0f) {
                        object->collision_exclusion_mask |= (hover_mask & player_slot_mask) | no_hover_mask;
                    } else {
                        object->collision_exclusion_mask |= hover_mask & ~player_slot_mask;
                    }
                }
            }
        }
    }
    APIObjectCollisions(count, objects, minimums, maximums, Collide2Objects);
}

void InitSurfaceInfo(void) {
    int i;
    g_unk0370fe44 = 0;
    g_unk0370fe4c = 0;
    for (i = 0; i < 32; i++) {
        int bit = 1 << i;
        if ((TerSurface[i].flags & 4) != 0) {
            g_unk0370fe44 |= bit;
        } else {
            g_unk0370fe4c |= bit;
        }
    }
}

void GetSurfaceInfo(GAMEOBJECT *object, int update_fields, float floor_height) {
    int surface;
    int raw_surface;

    if (floor_height != 2000000.0f) {
        surface = ShadowInfo();
        raw_surface = surface;
        if (surface < 0 || surface >= 32) {
            surface = 0;
        }
        object->reflection_enabled = 2;
        if ((object->character_data->game_character->flags & 0x8000) == 0 && (TerSurface[surface].flags & TERSURFACE_REFLECTIVE) != 0) {
            object->reflection_height = floor_height;
        } else {
            object->reflection_height = 2000000.0f;
        }
        object->terrain_platform_id = NewShadowOnPlatform();
    } else {
        surface = 0;
        raw_surface = 0;
        object->reflection_height = 2000000.0f;
        object->reflection_enabled = 0;
        object->terrain_platform_id = -1;
    }
    if (update_fields != 0) {
        object->player.raw_surface = raw_surface;
        object->floor_surface = surface;
        if (object->floor_height == 2000000.0f) {
            object->surface_normal = v010;
        } else {
            object->surface_normal = ShadNorm;
        }
    }
    object->water_height = EShadY;
    if (object->water_height != 2000000.0f) {
        object->ground_layer = EShadowInfo();
        if (VehicleArea != 0 && BonusArea != 0 && object->ground_layer == 7) {
            object->water_height = 2000000.0f;
            object->ground_layer = -1;
            object->tilt_target_pitch = 0;
            object->tilt_target_roll = 0;
        } else {
            if (object->ground_layer < 0 || object->ground_layer >= 11) {
                object->ground_layer = 0;
            }
            object->ground_layer &= ~0x60;
            FindAnglesZX(&GetSurfaceInfoWaterNormal, NULL, NULL);
            object->tilt_target_pitch = temp_zrot;
            object->tilt_target_roll = temp_xrot;
        }
    } else {
        object->ground_layer = -1;
        object->tilt_target_pitch = 0;
        object->tilt_target_roll = 0;
    }
    object->roof_height = GetSurfaceInfoRoofHeight;
    if (object->roof_height != 2000000.0f) {
        object->roof_surface_id = ShadowRoofInfo();
        if (object->roof_surface_id < 0 || object->roof_surface_id >= 32) {
            object->roof_surface_id = 0;
        }
    } else {
        object->roof_surface_id = -1;
    }
    if ((object->character_data->game_character->flags & 0x8000) == 0 && WORLD->level_idx == 0x23) {
        if (object->position.z > 21.75f) {
            object->reflection_height = g_unk00645788;
            object->reflection_enabled = 3;
        }
        if (object->position.x < -21.75f) {
            object->reflection_height = g_unk0064578c;
            object->reflection_enabled = 1;
        }
    }
}

void GameObjectRotation(GAMEOBJECT *object, int mode) {
    u16 x;
    u16 z;
    int surface;
    int sliding;
    float height;
    float distance;
    float limit;
    float rate;
    u16 pitch;
    u16 roll;
    if ((object->flags_1fc & 4) == 0) {
        if (object->surface_normal.x == 0.0f && object->surface_normal.y == 1.0f && object->surface_normal.z == 0.0f) {
            object->surface_roll = object->surface_pitch = 0;
        } else {
            FindAnglesZX(&object->surface_normal, NULL, NULL);
            object->surface_pitch = temp_zrot;
            object->surface_roll = temp_xrot;
        }
    }
    temp_zrot = object->surface_pitch;
    temp_xrot = object->surface_roll;
    z = temp_zrot;
    x = temp_xrot;
    surface = 0;
    if (object->movement_mode == 2 &&
        ((object->character_data->model_flags & 0x100) != 0 ||
         ((object->character_data->game_character->flags & 0x200) != 0 && object->player.character_context == 0x34))) {
        if ((object->character_data->model_flags & 0x2000) != 0) {
            height = GetVehicleHoverHeight(object, NULL);
        } else {
            height = object->character_data->game_character->hover_height;
        }
        if (height > 0.0f) {
            if (object->floor_height != 2000000.0f) {
                limit = height * 2.5f;
                distance = object->collision_min.y - object->floor_height;
                if (distance < height) {
                    distance = 1.0f;
                } else if (distance < limit) {
                    distance = 1.0f - (distance - height) / (limit - height);
                } else {
                    distance = 0.0f;
                }
                z = (int)(RotDiff(0, temp_zrot) * distance);
                x = (int)(RotDiff(0, temp_xrot) * distance);
            } else {
                z = 0;
                x = 0;
            }
            surface = 2;
        } else if (object->ground_flags != 0 ||
                   ((object->character_data->game_character->flags & 0x200) != 0 && object->player.character_context == 0x34) ||
                   ((object->character_data->model_flags & 0x100) != 0 && object->character_data->game_character->hover_height == 0.0f &&
                    (object->character_data->game_character->flags & 0x100) != 0 && object->floor_height != 2000000.0f &&
                    object->collision_min.y - object->floor_height < object->bounds_half_height)) {
            surface = 1;
        }
        if (object->id == 0xa0 && VehicleArea == 0) {
            z = (int)(RotDiff(0, temp_zrot) * 0.5f);
            x = (int)(RotDiff(0, temp_xrot) * 0.5f);
        }
    }
    if ((object->character_data->model_flags & 0x2000) != 0 && object->ground_layer == 7 && WORLD->area_index != 0x1b &&
        object->player_index == -1) {
        sliding = 1;
    } else {
        sliding = 0;
    }
    if (mode == 1) {
        object->shadow_pitch = z;
        object->shadow_roll = x;
        if (surface != 0) {
            if (sliding) {
                object->pitch_angle = object->tilt_target_pitch;
                object->roll_angle = object->tilt_target_roll;
            } else if (surface == 2 || object->surface_normal.y > g_unk038a7460) {
                object->pitch_angle = z;
                object->roll_angle = x;
            } else {
                object->pitch_angle = object->roll_angle = 0;
            }
        } else {
            object->pitch_angle = object->roll_angle = 0;
        }
    } else if (mode == 2) {
        if (object->shadow_pitch != object->surface_pitch) {
            object->shadow_pitch = SeekRot(object->shadow_pitch, z, 8.0f);
        }
        if (object->shadow_roll != object->surface_roll) {
            object->shadow_roll = SeekRot(object->shadow_roll, x, 8.0f);
        }
        if (object->movement_mode == 2) {
            if (sliding) {
                pitch = object->tilt_target_pitch;
                roll = object->tilt_target_roll;
            } else if (surface == 2 || (surface != 0 && object->surface_normal.y > g_unk038a7460)) {
                pitch = z;
                roll = x;
            } else {
                pitch = roll = 0;
            }
            if (object->id == 0xa0 && VehicleArea == 0) {
                rate = 3.0f;
            } else {
                rate = 8.0f;
            }
            if (object->pitch_angle != pitch) {
                object->pitch_angle = SeekRot(object->pitch_angle, pitch, rate);
            }
            if (object->roll_angle != roll) {
                object->roll_angle = SeekRot(object->roll_angle, roll, rate);
            }
        }
    }
}

void KillRumble(GAMEOBJECT *object) {
    NewRumble(object->player.pad->bound_pad, 0.7f);
    NewBuzz(object->player.pad->bound_pad, 0.1f);
}

void TakeHitRumble(GAMEOBJECT *object, float strength) {
    NewRumble(object->player.pad->bound_pad, strength);
    NewBuzz(object->player.pad->bound_pad, 0.1f);
}

void PlayerTakeHit(GAMEOBJECT *object) {
    int variant;
    int animation;
    if (object->player_index == -1) {
        animation = -1;
        if (object->player.jump_variant_state == 1 && object->character_model->action_animations[0x40] != NULL) {
            animation = 0x40;
        } else if (object->player.jump_variant_state != 1 && object->character_model->action_animations[0x3f] != NULL) {
            animation = 0x3f;
        }
        if (animation != -1) {
            variant = object->player.jump_variant_state;
            object->player.context_animation = animation;
            if (object->id != 0x7a) {
                ResetAnimPacket(&object->anim_packet, -1);
            }
            ClearPlayerContext(object, 1);
            ResetPlayerContexts(&object->player);
            object->player.character_context = 0x16;
            object->player.context_timer = AnimDuration(object->id, object->player.context_animation, 0.0f, 0.0f, 1);
            if (object->player.context_timer <= 0.0f) {
                object->player.context_timer = 1.0f;
            }
            object->player.jump_variant_state = variant;
        } else if (object->unknown_dcc_24) {
            ResetAnimPacket(&object->anim_packet, -1);
            ClearPlayerContext(object, 1);
            ResetPlayerContexts(&object->player);
        }
        if (object->id == 0x7a) {
            NewRumbleAllPlayers(1.0f, 0.0f, 0);
            GameCam_NewShake(GameCam, 1.0f, 1.0f, 1.0f);
            GameCam_Judder(GameCam, qrand() < 0x8000 ? -0.5f : 0.5f, 2, &object->collision_position);
        }
    }
}

int DeactivatePlayer(GAMEOBJECT *object, float duration, GAMEOBJECT *source) {
    float model_state;
    if (object->player.character_context != 0x18 || object->player.context_timer < duration) {
        model_state = object->player.shield_scale;
        ClearPlayerContext(object, 1);
        if (object->player.character_context != 0x40) {
            ResetPlayerContexts(&object->player);
            object->player.shield_scale = model_state;
            object->player.character_context = 0x18;
            if (AIScriptSetBaseScriptStateByName(&object->ai_packet.processor, "BeenDeactivated") != 0) {
                AIScriptProcess(WORLD->ai_sys, (APIOBJECT *)object, &object->ai_packet, &object->ai_packet.processor, FRAMETIME);
            }
            if (source != NULL && (source->character_data->model_flags & 0x40) != 0 &&
                object->character_data->game_character->variant == 0 && object->character_model->action_animations[0x64] != NULL) {
                duration = 4.0f;
                object->player.context_animation = 0x64;
            } else if (object->character_model->action_animations[0x88] != NULL &&
                       (object->character_model->animation_configs[0x88]->flags & 2) == 0) {
                object->player.context_animation = 0x88;
            } else {
                object->player.context_animation = object->character_model->action_animations[0x43] != NULL ? 0x43 : 1;
            }
            object->player.context_timer = duration;
            object->player.context_duration = 0.0f;
            if ((object->character_data->model_flags & 0x20) != 0) {
                SetProtocolDroidDeactivatedAction(object);
            }
            NewBuzz(object->player.pad->bound_pad, 0.1f);
            return 1;
        }
    }
    return 0;
}

void ActivatePlayer(GAMEOBJECT *object) {
    object->player.character_context = CHARACTER_CONTEXT_NONE;
    if (object->character_model->action_animations[0x87] != NULL) {
        object->player.character_context = 0x43;
        object->player.context_animation = 0x87;
        object->player.context_timer = AnimDuration(object->id, 0x87, 0.0f, 0.0f, 1);
        object->player.context_duration = 0.0f;
    }
}

void GameObjectOrigin(GAMEOBJECT *object) {
    PLAYERCHARACTERCONFIG *config;
    int locator;
    object->flags_1f8 |= 0x100;
    if (object->use_model_origin > 0 && (locator = object->character_data->game_character->collision_locator) != -1 &&
        object->character_model != NULL && object->character_model->points_of_interest[locator] != NULL) {
        if ((object->player.flags_e24 & 0x2000) != 0) {
            object->collision_position.x = FRAMETIME * object->previous_velocity.x + object->player.locator_matrices[locator]._30;
            object->collision_position.y = ((object->character_top + object->character_bottom) * object->origin_scale * 0.5f) +
                                           (FRAMETIME * object->previous_velocity.y) + object->player.locator_matrices[locator]._31;
            object->collision_position.z = FRAMETIME * object->previous_velocity.z + object->player.locator_matrices[locator]._32;
        } else {
            object->collision_position.x = 0.0f;
            object->collision_position.y = -object->character_bottom;
            object->collision_position.z = 0.0f;
            NuVecMtxRotate(&object->collision_position, &object->collision_position, &object->transform);
            NuVecAdd(&object->collision_position, &object->collision_position, &object->position);
        }
        object->collision_position.x += FRAMETIME * object->previous_velocity.x;
        object->collision_position.y += FRAMETIME * object->previous_velocity.y;
        object->collision_position.z += FRAMETIME * object->previous_velocity.z;
    } else if (object->use_model_origin > 0 && object->player.shield_scale == 1.0f &&
               object->character_data->game_character->shield_locator != -1 &&
               object->character_model->points_of_interest[object->character_data->game_character->shield_locator] != NULL &&
               object->origin_joint_ready != 0) {
        object->collision_position = *(NUVEC *)&object->player.locator_matrices[object->character_data->game_character->shield_locator]._30;
    } else {
        object->flags_1f8 ^= 0x100;
        object->collision_position.x = FRAMETIME * object->previous_velocity.x + object->position.x;
        object->collision_position.y = (object->character_top + object->character_bottom) * object->origin_scale * 0.5f +
                                       FRAMETIME * object->previous_velocity.y + object->position.y;
        object->collision_position.z = FRAMETIME * object->previous_velocity.z + object->position.z;
    }
    object->collision_min.x = object->collision_position.x - object->bounds_radius;
    object->collision_max.x = object->bounds_radius + object->collision_position.x;
    object->collision_min.z = object->collision_position.z - object->bounds_radius;
    object->collision_max.z = object->bounds_radius + object->collision_position.z;
    object->collision_min.y = object->collision_position.y - object->bounds_half_height;
    object->collision_max.y = object->collision_position.y + object->bounds_half_height;
    object->upper_position.x = FRAMETIME * object->previous_velocity.x + object->position.x;
    object->upper_position.y = object->collision_max.y;
    object->upper_position.z = FRAMETIME * object->previous_velocity.z + object->position.z;
    object->lower_position.x = FRAMETIME * object->previous_velocity.x + object->position.x;
    object->lower_position.y = object->collision_min.y;
    object->lower_position.z = FRAMETIME * object->previous_velocity.z + object->position.z;
    object->collision_origin.x = FRAMETIME * object->previous_velocity.x + object->position.x;
    object->collision_origin.y =
        (object->character_bottom * object->origin_scale + object->position.y) + FRAMETIME * object->previous_velocity.y;
    object->collision_origin.z = FRAMETIME * object->previous_velocity.z + object->position.z;
    object->ai_packet.aipos = object->collision_origin;
    object->ai_packet.aipos.y -= object->player.terrain_origin_floor_offset;
    if (object->ai_packet.aipos.y < object->floor_height && object->scaled_height + object->collision_origin.y > object->floor_height) {
        object->ai_packet.aipos.y = object->floor_height;
    }
}

GAMEOBJECT *FindGameObject(int id, unsigned int flags, int alive, int character, int no_platform) {
    GAMEOBJECT *object = Obj;
    int i;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if ((object->flags_1fc_word & 1) != 0 && (character == 0 || (object->flags_1fc_word & 0x1000) != 0) &&
            (flags == 0 || (object->flags_1f8 & flags) == flags) && (id == -1 || object->id == id) && (alive == 0 || object->dead == 0) &&
            (no_platform == 0 || object->level_object_index == -1)) {
            return object;
        }
    }
    return NULL;
}

GAMEOBJECT *FindNearestGameObject(NUVEC *position, GAMEOBJECT *exclude, unsigned int required_flags, float radius, float extra_radius,
                                  int animation, int character_id, int player_index, float *distance_squared, int horizontal_only,
                                  int (*filter)(GAMEOBJECT *)) {
    float radius_squared = radius * radius;
    float nearest_distance = 100000000.0f;
    GAMEOBJECT *nearest = NULL;
    GAMEOBJECT *object = Obj;
    int i;
    for (i = 0; i < HIGHGAMEOBJECT; ++i, ++object) {
        float x;
        float y;
        float z;
        float distance;
        if ((object->flags_1fc_word & 1) == 0 || (object->flags_1fc_word & 0x1000) == 0 || object->dead != 0 ||
            (object->player.flags_e20 & 0x40)) {
            continue;
        }
        if (character_id != -1 && object->id != character_id) {
            continue;
        }
        if (player_index >= 0) {
            if (player_index < 2) {
                if ((object->player_index) != player_index) {
                    continue;
                }
            } else if (player_index == 99) {
                if ((object->player_index) == -1) {
                    continue;
                }
            } else if (player_index == 100) {
                if ((object->player_index) != -1) {
                    continue;
                }
            }
        }
        if (exclude && object == exclude) {
            continue;
        }
        if (required_flags && (object->character_data->model_flags & required_flags) != required_flags) {
            continue;
        }
        if (animation != -1 && object->character_model->action_animations[animation] == NULL) {
            continue;
        }
        if (filter && !filter(object)) {
            continue;
        }
        x = object->collision_position.x - position->x;
        y = object->collision_position.y - position->y;
        z = object->collision_position.z - position->z;
        if (horizontal_only) {
            distance = x * x + z * z;
        } else {
            distance = x * x + y * y + z * z;
        }
        if (exclude) {
            if (radius_squared <= 0.0f || distance < radius_squared) {
                float combined_radius = exclude->collision_radius + object->collision_radius + extra_radius;
                if (distance < combined_radius * combined_radius && distance < nearest_distance) {
                    nearest_distance = distance;
                    nearest = object;
                }
            }
        } else if ((radius_squared <= 0.0f || distance < radius_squared) && distance < nearest_distance) {
            nearest_distance = distance;
            nearest = object;
        }
    }
    if (nearest && distance_squared) {
        *distance_squared = nearest_distance;
    }
    return nearest;
}

int GameObjectNearFloor(GAMEOBJECT *object, float *distance) {
    float height;
    float floor_distance;

    if (object->floor_height != 2000000.0f) {
        height = 0.025f * (object->collision_radius / 0.225f);
        if (height < 0.025f) {
            height = 0.025f;
        }
        floor_distance = object->character_bottom * object->origin_scale + object->position.y - object->floor_height;
        if (distance != NULL) {
            *distance = floor_distance;
        }
        if (floor_distance < height) {
            return 1;
        }
    } else if (distance != NULL) {
        *distance = 2000000.0f;
    }
    return 0;
}

void GameObjectToCameraDistances(void) {
    int object_index;
    NUVEC camera_position = GameCam->position;
    GAMEOBJECT *object = Obj;
    for (object_index = 0; object_index < HIGHGAMEOBJECT; ++object_index, ++object) {
        float dx;
        float dy;
        float dz;
        if ((object->flags_1fc_word & 1) == 0) {
            continue;
        }
        if ((object->flags_1fc_word & 0x1000) == 0) {
            continue;
        }

        dx = camera_position.x - object->position.x;
        dy = camera_position.y - object->position.y;
        dz = camera_position.z - object->position.z;
        object->ai_update_distance = NuFsqrt(dx * dx + dy * dy + dz * dz);
    }
}

unsigned int AdjustLayerBits(unsigned int mask, GAMEOBJECT *object) {
    if (object->character_data->game_character->hair_layer != 0 && object->helmet != 0) {
        mask &= ~(1 << object->character_data->game_character->hair_layer);
    }
    switch (object->id) {
        case 0x3b:
            if (object->current_hp <= 1) {
                mask &= ~0x10;
            }
            break;
        case 0x5a:
            mask |= 0x40;
            break;
        case 0xa2:
            if (Game.customiser[0][2] != 0) {
                mask |= 2;
            }
            break;
        case 0xa3:
            if (Game.customiser[1][2] != 0) {
                mask |= 2;
            }
            break;
        case 0xb:
            if (ExtrasCheats[5].on != 0) {
                mask |= 0xc0;
            }
            break;
    }
    return mask;
}

void GameObjectToCameraCode(GAMEOBJECT *object) {
    unsigned int mask;

    if (g_unk036f60d0 != 0 && object->ai_update_distance < WORLD->current_level->blob_shadow_fade_far) {
        if (object->ai_update_distance > WORLD->current_level->blob_shadow_fade_near) {
            object->shadow_opacity = 1.0f - (object->ai_update_distance - WORLD->current_level->blob_shadow_fade_near) /
                                                (WORLD->current_level->blob_shadow_fade_far - WORLD->current_level->blob_shadow_fade_near);
        } else {
            object->shadow_opacity = 1.0f;
        }
    } else {
        object->shadow_opacity = 0.0f;
    }
    if (g_unk036f60d0 > 0 && object->id != 0xa4 && object->id != 0xc5 && object->id != 0xe8) {
        if (object->dead != 0 && (mask = apicharsys->char_data[object->character_model->model_id].game_character->layer_mask_dead) != 0) {
            object->layer_mask = mask;
        } else if (object->ai_update_distance > object->character_data->game_character->layer_distance_low) {
            object->layer_mask = object->character_data->game_character->layer_mask_low;
        } else if (object->ai_update_distance > object->character_data->game_character->layer_distance_medium) {
            object->layer_mask = object->character_data->game_character->layer_mask_medium;
        } else {
            object->layer_mask = object->character_data->game_character->layer_mask;
        }
    }
    object->layer_mask |= object->extra_layer_mask;
    object->layer_mask = AdjustLayerBits(object->layer_mask, object);
}

void TiePart_KillExplode(PART *part, int unused) {
    AddGameDebris(WORLD->game_debris_sys, 0x68, (NUVEC *)&part->mtx._30);
    AddPartDebris(WORLD->part_debris_sys, 3, (NUVEC *)&part->mtx._30);
}

void TiePart_Impact(PART *part) {
    AddGameDebris(WORLD->game_debris_sys, 0x67, (NUVEC *)&part->mtx._30);
}

static void SetTieFighterPosAndRotZ(PART *part, float time, u16 rotation) {
    NUVEC position;
    position.x = time * part->mom.x + part->mtx._30;
    position.y = time * part->mom.y + part->mtx._31;
    position.z = time * part->mom.z + part->mtx._32;
    NuMtxRotateZ(&part->mtx, part->zrot);
    part->mtx._30 = position.x;
    part->mtx._31 = position.y;
    part->mtx._32 = position.z;
    AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[97].effect, &position, 10, FRAMETIME, 0, 0, 0);
}

void AtatPark_Stop(PART *part) {
    PlaySfx("EXPLODE1", (NUVEC *)&part->mtx._30);
    PartStop_Flickerer(part);
}

void AtatPart_Update(PART *part) {
    float choice = NuFloatRand(&GAMERAND);
    choice = choice * 100.0f + 1.0f;
    if (part->life < 1.0f) {
        AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[115].effect, (NUVEC *)&part->mtx._30, ((int)(part->life * 20.0f)),
                                          FRAMETIME, 0, 0, 0);
    } else if (part->life < 2.0f) {
        if (choice < 10.0f) {
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[117].effect, (NUVEC *)&part->mtx._30,
                                              ((int)(part->life * 3.0f)), FRAMETIME, qrand(), qrand(), 0);
        } else if (choice > 90.0f) {
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[117].effect, (NUVEC *)&part->mtx._30,
                                              ((int)(part->life * 15.0f)), FRAMETIME, qrand(), qrand(), 0);
        }
    } else if (part->life < 5.0f) {
        if (choice < 10.0f) {
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[117].effect, (NUVEC *)&part->mtx._30, 15, FRAMETIME, qrand(),
                                              qrand(), NULL);
        } else if (choice > 70.0f) {
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[117].effect, (NUVEC *)&part->mtx._30, 30, FRAMETIME, qrand(),
                                              qrand(), NULL);
        }
        if (choice < 30.0f) {
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[116].effect, (NUVEC *)&part->mtx._30, 1, FRAMETIME, qrand(),
                                              qrand(), NULL);
        } else if (choice < 70.0f) {
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[116].effect, (NUVEC *)&part->mtx._30, 3, FRAMETIME, qrand(),
                                              qrand(), NULL);
        } else {
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[116].effect, (NUVEC *)&part->mtx._30, 20, FRAMETIME, qrand(),
                                              qrand(), NULL);
        }
    } else if (part->life < 10.0f) {
        if (choice < 30.0f) {
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[116].effect, (NUVEC *)&part->mtx._30, 1, FRAMETIME, qrand(),
                                              qrand(), NULL);
        } else if (choice < 70.0f) {
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[116].effect, (NUVEC *)&part->mtx._30, 3, FRAMETIME, qrand(),
                                              qrand(), NULL);
        } else {
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[116].effect, (NUVEC *)&part->mtx._30, 20, FRAMETIME, qrand(),
                                              qrand(), NULL);
        }
    }
}

void TieSpinZPart_Move(PART *part, float time) {
    NUVEC trail;
    u16 rotation;
    part->rotate_speed[0] = g_unk00645790;
    part->zrot = (int)(g_unk00645790 * FRAMETIME);
    rotation = part->zrot;
    float elapsed = GameTimer.time_elapsed_mod_seconds;
    rotation = (int)((1.0f - (NU_SIN_LUT((int)(g_unk00645798 * elapsed * 32768.0f + 16384.0f)) + 1.0f) * 0.5f + 1.0f) * rotation);
    NuMtxPreTranslate(&part->mtx, &g_unk0064579c);
    SetTieFighterPosAndRotZ(part, time, rotation);
    trail.x = part->mom.x * g_unk00645794;
    trail.y = part->mom.y * g_unk00645794;
    trail.z = part->mom.z * g_unk00645794;
    AddVariableShotDebrisEffectTimed3(WORLD->game_debris_sys->entries[93].effect, (NUVEC *)&part->mtx._30, &trail, 10, FRAMETIME, NULL, 0);
}

void TiePart_Move(PART *part, float time) {
    part->rotate_speed[0] = -32768;
    part->zrot = (int)(FRAMETIME * -32768.0f);
    SetTieFighterPosAndRotZ(part, time, part->zrot);
}

void SetKillPartMom(NUVEC *momentum) {
    momentum->x = 0.0f;
    momentum->y = 1.0f;
    momentum->z = 0.0f;
    NuVecRotateZ(momentum, momentum, qrand());
    NuVecRotateX(momentum, momentum, qrand());
}

/* The same code as TiePart_Impact. */
void TiePart_Kill(PART *part, int reason);

void KillParts_TIEFIGHTER(ADDPART *params, int index, int variant, GAMEOBJECT *object, int mode, u16 y_rotation, u16 x_rotation,
                          NUVEC *velocity) {
    NUVEC spin;
    if (variant != 0) {
        params->flags = PART_FLAG_KEEP_OFF_SCREEN;
    } else {
        params->flags = 0x400;
    }
    if (object->horizontal_velocity_magnitude / object->character_data->game_character->run_speed <= 0.25f) {
        params->flags = PART_FLAG_KEEP_OFF_SCREEN | PART_FLAG_ROTATE_RANDOMLY;
        params->StopFn = PartStop_Flickerer;
        params->DrawFn = PartDraw_Flickerer;
        params->ImpactFn = PartImpact_Brick;
        params->gravity = -8.0f;
        params->mom = velocity;
        AddPart(params);
        return;
    }
    switch (mode) {
        case 0:
            params->flags = 0x111;
            params->KillFn = TiePart_KillExplode;
            params->lifeleft = FRAMETIME;
            params->mom = &v000;
            break;
        case 1:
            params->flags = 0x111;
            spin.y = spin.x = object->velocity.x * 0.5f;
            spin.z = object->velocity.z * 0.5f;
            if (index == 5) {
                NuVecRotateX(&spin, &spin, -x_rotation);
                NuVecRotateY(&spin, &spin, -y_rotation);
                params->MoveFn = TiePart_Move;
            } else {
                NuVecRotateX(&spin, &spin, x_rotation);
                NuVecRotateY(&spin, &spin, y_rotation);
                params->MoveFn = TieSpinZPart_Move;
            }
            params->KillFn = TiePart_Kill;
            params->ImpactFn = TiePart_Impact;
            params->lifeleft = 2.0f;
            params->mom = &spin;
            PlaySfx("Tie_Spins", &object->collision_position);
            break;
        default:
            params->flags = 0x91;
            params->KillFn = TiePart_Kill;
            params->DrawFn = PartDraw_Flickerer;
            params->ImpactFn = TiePart_Impact;
            params->bounce = 0.5f;
            params->mom = velocity;
            break;
    }
    AddPart(params);
}

void InitBikeParts(void) {
    memset(KillPartsBikes, 0, sizeof(KillPartsBikes));
}

/* Exact, but this spelling is a guess: the brackets round the call come from a macro. */
#define GAME_RANDF() (NuFloatRand(&GAMERAND))

void SpeederPart_Update(PART *part) {
    float distance = Player[0]->horizontal_velocity_magnitude * FRAMETIME * 1.1f;
    float time = part->lifeleft / part->maxlifeleft;
    BIKEPART *bike = &KillPartsBikes[(int)part->general_float];
    NUVEC previous_position;
    NUVEC position;
    NUVEC velocity;
    NUMTX matrix;
    if (bike->position.spline != NULL) {
        u16 tilt_angle;
        float tilt_magnitude;
        u16 spin;
        u16 yaw;
        u16 pitch;
        previous_position = bike->position.position;
        MoveSplinePosition(&bike->position, distance);
        PointAlongSpline(bike->position.spline, bike->position.along, &position, &yaw, &pitch, 1);
        yaw -= 0x8000;
        if (distance < 0.0f) {
            yaw += 0x8000;
            pitch = -pitch;
        }
        tilt_angle = (u16)(((int)(-((1.0f - ((NU_SIN_LUT((int)(time * 32768.0f + 16384.0f)) + 1.0f) * 0.5f)) * 5461.0f))));
        tilt_magnitude = NuFabs(NU_COS_LUT_F(time * 32768.0f));
        spin = (u16)(((int)((NU_COS_LUT_F((time * 16384.0f) + 32768.0f) + 1.0f) * 196608.0f)));
        part->xrot = SeekRot(part->xrot, tilt_angle - pitch, 10.0f);
        part->yrot = SeekRot(part->yrot, yaw - (int)(((1.0f - tilt_magnitude) * 5461.0f) - 2730.0f), 10.0f);
        part->zrot = SeekRot(part->zrot, spin + yaw, 10.0f);
        GameShadow(NULL, &bike->position.position, 3.0f, 0);
        NuMtxSetIdentity(&matrix);
        NuMtxPreRotateX(&matrix, part->xrot);
        NuMtxPreRotateY(&matrix, part->yrot);
        NuMtxPreRotateZ(&matrix, part->zrot);
        NuMtxTranslate(&matrix, &bike->position.position);
        part->mtx = matrix;
        NuVecSub(&velocity, &bike->position.position, &previous_position);
        NuVecScale(&velocity, &velocity, 1.0f / FRAMETIME);
        part->mom = velocity;
        AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[93].effect,
                                          &KillPartsBikes[(int)part->general_float].position.position, 5, FRAMETIME, pitch, yaw, 0);
    } else {
        u16 spin;
        u16 turn;

        float tilt;

        previous_position.x = part->mtx._30;
        previous_position.y = part->mtx._31;
        previous_position.z = part->mtx._32;
        tilt = NuFabs(NU_COS_LUT_F(time * 32768.0f));
        float angle = time * 16384.0f;
        spin = (u16)(((int)((NU_COS_LUT_F(angle + 32768.0f) + 1.0f) * 196608.0f)));
        part->xrot = SeekRot(part->xrot, 0xd556, 10.0f);
        part->yrot = SeekRot(part->yrot, Player[0]->movement_angle + 0x4000, 10.0f);
        part->zrot = SeekRot(part->zrot, spin, 10.0f);
        GameShadow(NULL, &previous_position, 3.0f, 0);
        velocity = v001;
        turn = (u16)(((int)(2730.0f - (1.0f - tilt) * 5461.0f)));
        NuVecRotateY(&velocity, &velocity, turn);
        NuVecScale(&velocity, &velocity, Player[0]->horizontal_velocity_magnitude / FRAMETIME);
        velocity.y = 1.0f / NU_COS_LUT(part->xrot);
        position.x = SeekLinearF(previous_position.x, GameCam->mtx._30, FRAMETIME * 1.8f);
        position.y = SeekLinearF(previous_position.y, GameCam->mtx._31, FRAMETIME * 1.8f);
        position.z = SeekLinearF(previous_position.z, GameCam->mtx._32, FRAMETIME * 1.8f);
        NuVecAdd(&position, &position, &velocity);
        NuMtxSetIdentity(&matrix);
        NuMtxPreRotateX(&matrix, part->xrot);
        NuMtxPreRotateY(&matrix, part->yrot);
        NuMtxPreRotateZ(&matrix, part->zrot);
        NuMtxTranslate(&matrix, &position);
        part->mtx = matrix;
        AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[93].effect, &position, 5, FRAMETIME, part->zrot, part->xrot, 0);
    }
    if (bike->rider != NULL && (bike->rider->flags_1fc_word & 1) != 0 && (bike->rider->flags_1fc_word & 0x1000) != 0) {
        bike->rider->flags_ef0 |= 0x80000;
        bike->rider->flags_1fc_word |= 0x20;
        bike->rider->flags_ef4 |= 4;
        bike->rider_position.x = SeekLinearF(bike->rider_position.x, GameCam->mtx._30, FRAMETIME);
        bike->rider_position.y = SeekLinearF(bike->rider_position.y, GameCam->mtx._31 - 2.0f, FRAMETIME * 1.5f);
        bike->rider_position.z = SeekLinearF(bike->rider_position.z, GameCam->mtx._32, FRAMETIME);
        bike->rider->position = bike->rider_position;
        bike->rider->ai_update_position = bike->rider->position;
        bike->rider->velocity = velocity;
        bike->rider->pitch_angle = (int)(GAME_RANDF() * 2730.0f + bike->rider->pitch_angle);
        bike->rider->movement_angle = (int)(GAME_RANDF() * 2730.0f + bike->rider->movement_angle);
        bike->rider->roll_angle = (int)(GAME_RANDF() * 2730.0f + bike->rider->roll_angle);
        bike->rider->lighting_state.intensity[0].x = 1.0f;
        bike->rider->lighting_state.intensity[0].y = 1.0f;
        bike->rider->lighting_state.intensity[0].z = 1.0f;
        bike->rider->lighting_state.intensity[1].x = 1.0f;
        bike->rider->lighting_state.intensity[1].y = 1.0f;
        bike->rider->lighting_state.intensity[1].z = 1.0f;
    } else if (bike->rider != NULL) {
        bike->rider = NULL;
    }
}

int SpeederPart_Draw(PART *part) {
    return 1;
}

void KillParts_ATAT(ADDPART *params, int unused, int variant, GAMEOBJECT *object) {
    PART *part;
    params->flags = variant != 0 ? 0x10 : 0x400;
    params->mom->z = 0.0f;
    params->mom->y = 0.0f;
    params->mom->x = 0.0f;
    params->UpdateFn = AtatPart_Update;
    params->StopFn = AtatPark_Stop;
    params->DrawFn = PartDraw_Flickerer;
    part = AddPart(params);
    if (part != NULL) {
        part->lifeleft = 10.0f;
    }
}

void LoseHelmet(GAMEOBJECT *object, int swapping, int silent) {
    int locator;
    NUVEC velocity;
    ADDPART params;
    if (object->helmet == 0) {
        return;
    }
    if (object->id == 0x7c && (FreePlay != 0 || WORLD->level_idx == 0xb0)) {
        if (silent != 0) {
            object->helmet = 0;
            return;
        }
        if (swapping == 0) {
            return;
        }
    }
    locator = object->character_data->game_character->helmet_locator;
    if (locator != -1 && object->character_model->points_of_interest[locator] != NULL) {
        velocity.x = velocity.z = 0.0f;
        velocity.y = 1.0f;
        NuVecRotateZ(&velocity, &velocity, qrand());
        NuVecRotateX(&velocity, &velocity, qrand());
        params = Default_ADDPART;
        params.mtx = &object->player.locator_matrices[locator];
        params.mom = &velocity;
        params.radius = 0.1f;
        params.collide_radius = 0.1f;
        params.gravity = -5.0f;
        params.hspecial = &WORLD->level_objects[object->helmet + 0x214].special;
        params.flags = PART_FLAG_KEEP_OFF_SCREEN | PART_FLAG_ROTATE_RANDOMLY;
        params.frametime = FRAMETIME;
        params.StopFn = PartStop_Flickerer;
        params.DrawFn = PartDraw_Flickerer;
        params.ImpactFn = PartImpact_Brick;
        AddPart(&params);
    }
    object->helmet = 0;
}

int CannotKill(GAMEOBJECT *object) {
    if (object->player.character_context == 0x20) {
        return 1;
    }
    return object->id == 0xa7;
}

GAMEOBJECT *GetRealObj(GAMEOBJECT *object) {
    if (object != NULL && (object->flags_1fc_word & 1) != 0 && (object->flags_1fc_word & 0x1000) != 0) {
        return object;
    }
    return NULL;
}

int UnderPlayerControl(GAMEOBJECT *object) {
    if ((object->flags_1fc_word & 0x80) != 0) {
        return 1;
    }
    if (object->player.takeover_source != NULL && (object->player.takeover_source->flags_1fc_word & 0x80) != 0) {
        return 1;
    }
    return 0;
}

void ObjHitShield(GAMEOBJECT *attacker, GAMEOBJECT *target, int damage) {
    GAMEOBJECT *hitter = GetRealObj(attacker);
    float first_rumble;
    float second_rumble;
    int health;
    g_unk00669acc = 0;
    if (attacker != NULL && (attacker->flags_1fc_word & 1) == 0) {
        attacker = NULL;
    }
    if (target->player.shield_scale == 1.0f && target->player.shield_timer > 0.0f && attacker != NULL && !attacker->player_controlled &&
        attacker->player.character_context != 0x3b) {
        damage = 0;
    }
    if (hitter != NULL && attacker->player_controlled) {
        AlertSurroundingCreatures(hitter, &attacker->collision_position);
    }
    if (attacker != NULL && attacker->id == 0x3b) {
        PlaySfx("Grv_GuardImpact", &target->collision_position);
    } else if (attacker != NULL && attacker->id == 0xbd) {
        PlaySfx("wpn_bib_stab", &target->collision_position);
    } else {
        PlaySfx("SaberSmack01", &target->collision_position);
    }
    if (MiniCutCam != 0 && target->player_controlled) {
        damage = 0;
    }
    if (target->player.shield_hitpoints > 0 && damage > 0) {
        if (target->player_controlled && ExtrasCheats[11].on != 0) {
            damage = 0;
        }
        health = target->player.shield_hitpoints - damage;
        if (health <= 0) {
            PlaySfx("DDekaFlicker", &target->collision_position);
            target->player.shield_timer = 0.5f;
            target->player.shield_hitpoints = 0;
            target->player.shield_scale = 0.0f;
            first_rumble = 0.8f;
            second_rumble = 0.3f;
        } else {
            PlaySfx("DDekaHit", &target->collision_position);
            target->player.shield_hitpoints = health;
            first_rumble = 0.5f;
            second_rumble = 0.0f;
            target->player.shield_timer = g_unk0064cedc;
        }
        if (hitter != NULL) {
            if (first_rumble > 0.0f) {
                NewRumble(hitter->player.pad->bound_pad, first_rumble);
            }
            if (second_rumble > 0.0f) {
                NewRumble(hitter->player.pad->bound_pad, second_rumble);
            }
        }
    } else if (hitter != NULL) {
        NewBuzz(hitter->player.pad->bound_pad, 0.1f);
    }
}

GAMEOBJECT *TargetGameObject(GAMEOBJECT *object, NUVEC *position, NUVEC *direction, float radius, float range_squared,
                             unsigned int model_mask, int directional, int require_drawn, int bolt_id) {
    GAMEOBJECT *previous = NULL;
    NUVEC aim = *direction;
    BOLTTYPE *bolt = GetBoltTypeByID(bolt_id, WORLD);
    u16 near_angle = TargetDeg_Near;
    u16 mid_angle = TargetDeg_Mid;
    u16 far_angle = TargetDeg_Far;
    float near_distance = TargetDist_Near2;
    float mid_distance = TargetDist_Mid2;
    NUVEC min;
    NUVEC max;
    NUVEC delta;
    GAMEOBJECT *target;
    GAMEOBJECT *best;
    float best_distance;
    float distance;
    float dot;
    u16 angle;
    int i;
    if (object->player_controlled) {
        if ((WORLD->level_idx == 0x98 || WORLD->level_idx == 0x56) && bolt_id != 9 && bolt_id != 0x14) {
            near_distance = 6.25f;
            mid_distance = 100.0f;
            near_angle = 0x2aaa;
            mid_angle = 0x2000;
            far_angle = 0x1555;
        } else if (object->id == 0x2a || object->id == 0xcd || (WORLD->level_idx == 0x8c && object->id == 0x19)) {
            near_angle = 0x1555;
            mid_angle = 0xe38;
            far_angle = 0x71c;
        }
    }
    best = NULL;
    best_distance = range_squared;
    min.x = position->x - radius;
    min.z = position->z - radius;
    max.x = radius + position->x;
    max.z = radius + position->z;
    if (directional != 0) {
        aim = *direction;
        if (bolt != NULL && (bolt->flags & 0x10000) != 0) {
            aim.y = 0.0f;
            NuVecNorm(&aim, &aim);
        }
    }
    target = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, target++) {
        if (target == object || (target->flags_1fc_word & 0x1000) == 0 || target->dead != 0 ||
            (require_drawn != 0 && target->model_draw_result == 0) || (target->flags_ef0 & 0x20000000) != 0 ||
            target->player.character_context == 0x3d || target->player.character_context == 0x3b ||
            target->player.character_context == 0x3e) {
            continue;
        }
        if (model_mask != 0) {
            if ((target->character_data->model_flags & model_mask) == 0) {
                continue;
            }
        } else if (((target->flags_1f8 ^ object->flags_1f8) & 0x10001) == 0) {
            continue;
        }
        if (object->player_controlled && !(WORLD->area_index == 9 && target->id == 0xe1 && target->player.character_context == 0x3f)) {
            if ((((u64)1 << target->object_id) & WORLD->object_sys->line_of_sight[object->object_id]) == 0) {
                continue;
            }
        }
        if (target->collision_position.x < min.x || target->collision_position.x > max.x || target->collision_position.z < min.z ||
            target->collision_position.z > max.z) {
            continue;
        }
        distance = NuVecDistSqr(&target->collision_position, position, &delta);
        if (distance < best_distance) {
            if (directional == 0) {
                NuVecRotateY(&aim, &v001, NuAtan2D(target->collision_position.x - position->x, target->collision_position.z - position->z));
            }
            if (bolt != NULL && (bolt->flags & 0x10000) != 0) {
                delta.y = 0.0f;
            }
            NuVecNorm(&delta, &delta);
            dot = NuVecDot(&delta, &aim);
            if (distance < near_distance && directional != 0) {
                angle = near_angle;
            } else if (distance < mid_distance) {
                angle = mid_angle;
            } else {
                angle = far_angle;
            }
            if (dot > NU_COS_LUT(angle)) {
                if (target == object->player.collision_target) {
                    previous = target;
                } else {
                    best = target;
                    best_distance = distance;
                }
            }
        }
    }
    if (best == NULL && previous != NULL) {
        best = previous;
    }
    return best;
}

void ClearLastSafeTakeOver(GAMEOBJECT *object) {
    int i;
    GAMEOBJECT *candidate;
    if (object == NULL || object->respawnable) {
        return;
    }
    for (i = 0; i < HIGHGAMEOBJECT; i++) {
        candidate = GetRealObj(&Obj[i]);
        if (candidate != NULL && candidate->player.takeover_owner == object) {
            candidate->player.takeover_owner = NULL;
        }
    }
}

/* Brings the creatures in and back, and takes away the ones that are done with. */
extern "C" void ManageGameObjects(void) {
    GAMEOBJECT *object;
    GAMEOBJECT *other;
    GAMEOBJECT *vehicle;
    AISYS *system;
    AICREATURE *creature;
    AIGROUP *group;
    AILOCATOR *locator;
    AILOCATOR *respawn_locator;
    unsigned int limit;
    int saved_bit;
    int respawnable;
    int at_origin;
    int alive;
    int i;
    int j;

    object = Obj;
    memset(aicreature_sets_alive, 0, sizeof(aicreature_sets_alive));
    i = 0;
    while (i < HIGHGAMEOBJECT) {
        if ((object[i].flags_1fc_word & 0x1000) && !object[i].dead && object[i].creature_set) {
            aicreature_sets_alive[object[i].creature_set - 1]++;
        }
        i++;
    }
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if (!(object->flags_1fc_word & 1)) {
            continue;
        }
        if (!(object->flags_1fc_word & 0x1000)) {
            if (object->ai_packet.creatdataix == 0xff) {
                if (object->ai_packet.state == 1) {
                    object->ai_packet.spawn_timer -= FRAMETIME;
                    if (object->ai_packet.spawn_timer <= 0.0f) {
                        object->flags_1fc_word |= 0x1000;
                        object->ai_packet.state = 2;
                        object->ai_packet.spawn_timer = 0.0f;
                    }
                } else if (object->ai_packet.state != 3) {
                    if (!(object->flags_1f8 & 0x4000)) {
                        group = object->ai_packet.group;
                        if (group != NULL) {
                            alive = 0;
                            for (j = 0; j < 4; j++) {
                                if (group->rows[j].alive) {
                                    alive = 1;
                                    break;
                                }
                            }
                            if (!alive) {
                                DestroyAIGroup(group);
                            } else {
                                for (j = 0; j < object->ai_packet.group->nmembers; j++) {
                                    if (object->ai_packet.group->members[j] == (APIOBJECT *)object) {
                                        object->ai_packet.group->members[j] = NULL;
                                    }
                                }
                            }
                        }
                        RemoveGameObject(object);
                    } else {
                        AIScriptProcess(WORLD->ai_sys, (APIOBJECT *)object, &object->ai_packet, &object->ai_packet.processor, FRAMETIME);
                    }
                }
            } else {
                system = WORLD->ai_sys;
                creature = &system->creatures[object->ai_packet.creatdataix];
                switch (object->ai_packet.state) {
                    case 0:
                        switch (creature->activate_type) {
                            case 0:
                                if (Game.difficulty >= creature->activate_difficulty) {
                                    ResetAICreature(object, system);
                                } else {
                                    object->ai_packet.state = 4;
                                }
                                break;
                            case 1:
                                if (creature->activate_area != NULL) {
                                    if (player != NULL && (creature->activate_area->checks & ((u64)1 << player->object_id))) {
                                        if (Game.difficulty >= creature->activate_difficulty) {
                                            if (creature->ngroup > 1 && creature->stagger_start > 0.0f && object->ai_packet.groupix) {
                                                object->ai_packet.spawn_timer = object->ai_packet.groupix * creature->stagger_start;
                                                object->ai_packet.state = 1;
                                            } else {
                                                ResetAICreature(object, system);
                                            }
                                        } else {
                                            object->ai_packet.state = 4;
                                        }
                                    }
                                } else {
                                    creature->activate_type = 0;
                                }
                                break;
                            case 2:
                                if (Game.difficulty >= creature->activate_difficulty) {
                                    AIScriptProcess(system, (APIOBJECT *)object, &object->ai_packet, &object->ai_packet.processor,
                                                    FRAMETIME);
                                }
                                break;
                        }
                        break;
                    case 1:
                        group = object->ai_packet.group;
                        if (group != NULL && !group->can_respawn) {
                            break;
                        }
                        alive = 1;
                        if (creature->activate_type == 1) {
                            if (player == NULL || !(creature->activate_area->checks & ((u64)1 << player->object_id)) ||
                                Game.difficulty < creature->activate_difficulty) {
                                alive = 0;
                            }
                        }
                        if (alive) {
                            object->ai_packet.spawn_timer -= FRAMETIME;
                            if (object->ai_packet.spawn_timer <= 0.0f) {
                                // Filler: the tests before the last one have no effect and make the function exact; nothing shows
                                // what the original had here
                                if ((group == (AIGROUP *)1 || group > (AIGROUP *)1 || group != NULL) && group != NULL) {
                                    locator = object->ai_packet.locator;
                                    respawn_locator = object->ai_packet.respawn_locator;
                                    for (j = 0; j < object->ai_packet.group->nmembers; j++) {
                                        if (object->ai_packet.group->members[j] != NULL) {
                                            other = (GAMEOBJECT *)object->ai_packet.group->members[j]->objptr;
                                            other->ai_packet.spawn_timer = 0.0f;
                                            other->ai_packet.locator = locator;
                                            other->ai_packet.respawn_locator = respawn_locator;
                                            ResetAICreature(other, WORLD->ai_sys);
                                            if (object->ai_packet.group->leader == NULL) {
                                                object->ai_packet.group->leader = object->ai_packet.group->members[j];
                                            }
                                        }
                                    }
                                    object->ai_packet.group->in_formation = 0;
                                    object->ai_packet.group->reversed = 0;
                                } else {
                                    object->ai_packet.spawn_timer = 0.0f;
                                    ResetAICreature(object, WORLD->ai_sys);
                                }
                            }
                        } else if (creature->ngroup > 1 && creature->stagger_start > 0.0f) {
                            object->ai_packet.spawn_timer = object->ai_packet.groupix * creature->stagger_start;
                        }
                        break;
                }
            }
        } else if (object->dead) {
            if (object->tag_object_callback != NULL) {
                object->tag_object_callback(object);
                object->tag_object_callback = NULL;
            }
            if (object->invulnerable_timer > 0.0f) {
                object->invulnerable_timer -= FRAMETIME;
                if (object->invulnerable_timer <= 0.0f) {
                    SetToLastSafePos(object);
                    GameObjectOrigin(object);
                    object->velocity.x = object->velocity.z = 0.0f;
                    object->velocity.y = -0.1f;
                    object->movement_angle = object->facing_angle = object->movement_facing_angle;
                    saved_bit = object->flags_1fc_bit_13;
                    ResetPlayerMoves(object);
                    object->flags_1fc_bit_13 = saved_bit;
                    object->current_hp = object->max_hitpoints;
                    object->dead = 0;
                    object->player.shield_hitpoints = object->character_data->game_character->shield_hitpoints;
                    object->player.saved_hitpoints = 4;
                    object->player.character_context = -1;
                    object->flags_ef0 |= 0x10;
                    if (object->player_index != -1) {
                        object->spawn_protection_timer = 2.5f;
                    }
                    AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)object, &object->ai_packet, 0xff, 1);
                    vehicle = object->player.takeover_owner;
                    if (vehicle != NULL && (vehicle->player.rider == NULL || vehicle->player.rider == object) &&
                        (vehicle->flags_1fc_word & 0x1000) && vehicle->player.character_context != 0x2c && !vehicle->dead) {
                        GetTakeOverPos(vehicle, &object->position);
                        TakeOverGameObject(object, object->player.takeover_owner, 0, 1);
                    }
                    if (object->player_controlled && WORLD->level_idx == 0x8c && !disable_narrow_socks) {
                        GameCam_Blend(GameCam, 0.5f, 0, 0);
                    }
                }
            } else {
                object->death_timer += FRAMETIME;
                if (object->death_timer >= object->death_delay) {
                    object->death_timer = object->death_delay;
                    other = Obj;
                    for (j = 0; j < HIGHGAMEOBJECT; j++, other++) {
                        other->collision_contact_mask &= ~object->collision_identity_mask;
                        other->ai_packet.knows_about &= ~((u64)1 << object->object_id);
                        other->seen_opponents &= ~((u64)1 << object->object_id);
                        other->excluded_opponents &= ~((u64)1 << object->object_id);
                    }
                    if (object->flags_1f8 & 0x4000) {
                        if (!(object->flags_1f8 & 0x400)) {
                            object->invulnerable_timer = 2.0f;
                        } else {
                            creature = &WORLD->ai_sys->creatures[object->ai_packet.creatdataix];
                            respawnable = object->respawnable;
                            at_origin = object->respawn_at_origin;
                            if (!respawnable) {
                                if (creature->max_n_respawns != -1 && object->ai_packet.respawn_locator == NULL) {
                                    limit = (creature->max_n_respawns - creature->min_n_respawns) * (Game.difficulty - 1) / 9 +
                                            creature->min_n_respawns + 1;
                                } else {
                                    limit = object->ai_packet.n_times_spawned + 1;
                                }
                                if (object->ai_packet.n_times_spawned < limit) {
                                    respawnable = 1;
                                    at_origin = 1;
                                }
                            }
                            if (!respawnable) {
                                object->flags_1fc_word &= ~0x1000;
                                object->ai_packet.state = 4;
                            } else if (at_origin) {
                                object->flags_1fc_word &= ~0x1000;
                                object->ai_packet.state = 1;
                                object->ai_packet.spawn_timer = 1.0f - (Game.difficulty - 1.0f) * (1.0f / 9.0f);
                                object->ai_packet.spawn_timer = object->ai_packet.spawn_timer * creature->max_t_respawn +
                                                                (1.0f - object->ai_packet.spawn_timer) * creature->min_t_respawn;
                            } else {
                                object->invulnerable_timer = 1.0f;
                            }
                        }
                    } else if (object->respawnable) {
                        object->invulnerable_timer = 1.0f;
                    } else {
                        group = object->ai_packet.group;
                        if (group != NULL) {
                            alive = 0;
                            for (j = 0; j < 4; j++) {
                                if (group->rows[j].alive) {
                                    alive = 1;
                                    break;
                                }
                            }
                            if (!alive) {
                                DestroyAIGroup(group);
                            } else {
                                for (j = 0; j < object->ai_packet.group->nmembers; j++) {
                                    if (object->ai_packet.group->members[j] == (APIOBJECT *)object) {
                                        object->ai_packet.group->members[j] = NULL;
                                    }
                                }
                            }
                        }
                        RemoveGameObject(object);
                    }
                }
            }
        }
    }
}

static float GameObjFdiv(float a, float b) {
    if (a == 0.0f || b == 0.0f) {
        return 0.0f;
    }
    return a / b;
}

void UpdateGameObjects(void) {
    NUVEC position;
    NUVEC offset;
    char text[128];
    GAMEMESSAGE *message;
    GAMEOBJECT *object;
    GAMEOBJECT *luke;
    NUVEC *velocity;
    int near_luke;
    int i;
    int step;
    int joint;
    int lighting_start;
    int show[2];
    int green;
    int blue;
    unsigned int interval;
    float distance;
    float frame_time;
    float value;
    float arrow_offset;
    float base;
    float phase;
    if (WORLD->level_idx == 0xb0) {
        Hub_PadSpeed[1] = 0.0f;
        Hub_PadSpeed[0] = 0.0f;
    }
    SetPlayer();
    CarWashHack = NULL;
    g_unk006457ac = 1;
    if (ExtrasCheats[25].on != 0) {
        step = adtab[adaptivedifficulty.level][3];
        if (step == 1) {
            g_unk006457ac = 0;
        } else if (step == -1) {
            g_unk006457ac = 2;
        }
    }
    GhostLightMul = SeekLinearF(GhostLightMul, 0.5f * (qrand() * (1.0f / 65535.0f)) + 0.75f, FRAMETIME + FRAMETIME);
    if (GhostLightMul == GhostLightTargetMul) {
        GhostLightTargetMul = 0.5f * (qrand() * (1.0f / 65535.0f)) + 0.75f;
    }
    g_unk037060b8 = 0;
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if ((object->flags_1fc_word & 1) == 0 || (object->flags_1fc_word & 0x1000) == 0) {
            continue;
        }
        if ((object->flags_ef4 & 1) != 0) {
            object->ai_elapsed_time = 0.0f;
        }
        object->ai_elapsed_time += FRAMETIME;
        interval = 1;
        if (timebase_updates != 0 && object->creature) {
            if (object->unknown_dcc_24 || object->no_time_based_update || (CInfo[object->player.character_context].flags & 0x200) != 0 ||
                object->supporting_platform_id != -1) {
                interval = 1;
            } else if (object->player.rider != NULL && object->player.character_context == 0x3d) {
                interval = 1;
            } else if (RoomVisible[object->portal_room] == 0 || object->model_draw_result == 0) {
                interval = 10;
            } else if (object->ground_flags == 0) {
                interval = 1;
            } else {
                distance = NuVecDistSqr(&object->collision_position, &g_unk03735dfc, &offset);
                for (step = 0; step < 4; step++) {
                    if (object->character_data->game_character->ai_update_intervals[step] == 0) {
                        break;
                    }
                    if (distance > object->character_data->game_character->ai_update_distances[step] *
                                       object->character_data->game_character->ai_update_distances[step]) {
                        interval = object->character_data->game_character->ai_update_intervals[step];
                        break;
                    }
                }
            }
        }
        if (interval == 1) {
            object->flags_ef4 |= 2;
        } else {
            object->flags_ef4 &= ~2;
        }
        if ((object->object_id + GameTimer.update_count) % interval == 0) {
            object->flags_ef4 |= 1;
            if (object->creature) {
                object->position = object->ai_update_position;
            }
        } else {
            object->flags_ef4 &= ~1;
        }
    }
    GameAIProcess();
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if ((object->flags_1fc_word & 1) == 0 || (object->flags_1fc_word & 0x1000) == 0 || !object->creature) {
            continue;
        }
        if ((object->flags_ef4 & 1) != 0) {
            frame_time = FRAMETIME;
            FRAMETIME = object->ai_elapsed_time;
            object->player.flags_e20 &= ~0x40;
            if (object->spawn_protection_timer > 0.0f) {
                object->spawn_protection_timer -= FRAMETIME;
            }
            object->in_jump_context = object->player.character_context == 0;
            object->vehicle_hit_timer -= FRAMETIME;
            if (object->player.shield_timer > 0.0f) {
                object->player.shield_timer -= FRAMETIME;
            }
            if (object->move_override != NULL) {
                object->move_override(object);
            } else if (object->movement_spline_position.spline != NULL) {
                MovePlayerSpline(object);
            } else {
                MovePlayer(object);
            }
            if ((object->portal_flags & 0x40000) != 0 && (object->flags_1fc & 4) == 0) {
                object->portal_room = -1;
                if ((object->portal_flags & 0x80000) != 0 && WORLD->current_gscn != NULL) {
                    object->portal_room = NuPortalWhichRoom(WORLD->current_gscn, &object->collision_position);
                }
            }
            FRAMETIME = frame_time;
        }
        if (object->character_data->game_character->variant == 9) {
            if (object->model_draw_result != 0) {
                if ((object->flags_ef4 & 0x20) == 0 && g_unk0066b6e0[0] <= 0.0f) {
                    PlaySfx("veh_tie_by", &object->collision_position);
                    phase = qrand() * (1.0f / 65535.0f);
                    g_unk0066b6e0[0] = (phase * 0.5f) + 0.5f;
                }
            } else if ((object->flags_ef4 & 0x20) != 0 && g_unk0066b6e0[1] <= 0.0f) {
                PlaySfx("veh_tie_by", &object->collision_position);
                phase = qrand() * (1.0f / 65535.0f);
                g_unk0066b6e0[1] = (phase * 0.5f) + 0.5f;
            }
        }
    }
    for (i = 0; i < 8; i++) {
        object = Player[i];
        if (object == NULL || (object->flags_1fc_word & 1) == 0 || (object->flags_1fc_word & 0x1000) == 0) {
            continue;
        }
        object->player.update_skipped =
            VehicleArea != 0 && (object->player_slot == 0 || object->player_slot == 1) && !object->player_controlled;
        if (object->player.hud_icon_timer > 0.0f) {
            object->player.hud_icon_timer -= FRAMETIME;
        }
        if (object->player.unknown_5fc > 0.0f) {
            object->player.unknown_5fc -= FRAMETIME;
        }
        if (object->spawn_protection_timer > 0.0f) {
            object->spawn_protection_timer -= FRAMETIME;
        }
        if (object->player_controlled && ExtrasCheats[16].on != 0 && object->current_hp > 0 && object->current_hp < object->max_hitpoints &&
            object->vehicle_hit_timer <= 0.0f && object->spawn_protection_timer <= 0.0f && qrand() < 0x400) {
            object->current_hp++;
            PlaySfx("PickupHeart", &object->collision_position);
        }
        value = 1.0f;
        if (object->vehicle_hit_timer > 0.0f && object->player_controlled && ExtrasCheats[25].on != 0) {
            step = adtab[adaptivedifficulty.level][2];
            if (step == 1) {
                value = 2.0f;
            } else if (step == -1) {
                value = 0.5f;
            }
        }
        object->vehicle_hit_timer -= FRAMETIME * value;
        if (object->player.shield_timer > 0.0f) {
            object->player.shield_timer -= FRAMETIME;
        }
        object->in_jump_context = object->player.character_context == 0;
        if (object->player_controlled) {
            if (object->player.pad->bound_pad != NULL) {
                PlayerRumble(object);
                TogglePlayerCharacter(object, 0, 1);
            }
        } else if (FreePlay != 0) {
            TogglePlayerCharacter(object, 0, 0);
        }
        if (object->move_override != NULL) {
            object->move_override(object);
        } else if (object->movement_spline_position.spline != NULL) {
            MovePlayerSpline(object);
        } else {
            MovePlayer(object);
        }
        if ((object->portal_flags & 0x40000) != 0 && (object->flags_1fc & 4) == 0) {
            object->portal_room = -1;
            if ((object->portal_flags & 0x80000) != 0 && WORLD->current_gscn != NULL) {
                object->portal_room = NuPortalWhichRoom(WORLD->current_gscn, &object->collision_position);
            }
        }
    }
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if ((object->flags_1fc_word & 1) != 0 && (object->flags_1fc_word & 0x1000) != 0 && object->creature) {
            if ((object->flags_ef4 & 1) != 0) {
                frame_time = FRAMETIME;
                FRAMETIME = object->ai_elapsed_time;
                TerrainPlayer(object);
                FRAMETIME = frame_time;
                object->ai_update_position = object->position;
                object->ai_vertical_velocity = GameObjFdiv((object->position.y - object->start_position.y), object->ai_elapsed_time);
            } else {
                ResetCode(object);
                object->position.x += object->velocity.x * FRAMETIME;
                object->position.y += object->ai_vertical_velocity * FRAMETIME;
                object->position.z += object->velocity.z * FRAMETIME;
                GameObjectOrigin(object);
            }
            AnimatePlayer(object);
            if (WORLD->sock_sys != NULL && (object->portal_flags & APIOBJECT_UPDATE_SOCK_POS) != 0) {
                ComplexSockPosition(WORLD->sock_sys, &object->position, object->sock_position.sock_index, object->sock_position.segment,
                                    &object->sock_position);
                ComplexSockAngles(&object->player.sock_angles);
            } else {
                object->sock_position.segment = -1;
                object->sock_position.sock_index = -1;
            }
            if (WORLD->level_idx != 0x8c || disable_narrow_socks != 0 || object->id != ID_SPEEDERBIKE || object->dead == 0) {
                UpdateLastSafePosition(object);
            }
            if (object->dead == 1) {
                object->collision_scale = 1.0f - object->death_timer / object->death_delay;
            } else {
                object->collision_scale = 1.0f;
            }
            if (object->snake_body != NULL) {
                object->collision_scale *= object->snake_body->scale;
            }
            if (object->scale_override != 1000000000.0f) {
                object->collision_scale = object->scale_override;
            }
            object->origin_scale = object->character_data->model_scale * object->collision_scale;
            ScaleGameObject(object);
            GameObjectDimensions(object);
            AddSurfaceRipples(object);
            if (object->use_model_origin < 0xff) {
                object->use_model_origin++;
            }
            NuCameraTransformScreenClip(&object->player.camera_screen_position, &object->collision_position, 1, NULL);
            GameObjectToCameraCode(object);
        }
        object->portal_flags &= ~1;
        if (object->unknown_db0 > 0.0f) {
            object->unknown_db0 -= FRAMETIME;
        }
    }
    for (i = 0; i < 8; i++) {
        object = Player[i];
        if (object == NULL || (object->flags_1fc_word & 1) == 0 || (object->flags_1fc_word & 0x1000) == 0) {
            continue;
        }
        if (VehicleArea != 0 || (object->character_data->model_flags & CHARACTER_MODEL_VEHICLE) != 0) {
            object->player.reset_velocity = object->velocity;
            velocity = &object->velocity;
            object->player.pre_terrain_speed = NuFsqrt(velocity->x * velocity->x + velocity->y * velocity->y + velocity->z * velocity->z);
        }
        TerrainPlayer(object);
        object->ai_update_position = object->position;
        object->ai_vertical_velocity = GameObjFdiv((object->position.y - object->start_position.y), object->ai_elapsed_time);
        AnimatePlayer(object);
        if (VehicleArea != 0 || (object->character_data->model_flags & CHARACTER_MODEL_VEHICLE) != 0) {
            object->player.post_terrain_speed =
                NuFsqrt((object->velocity.y * object->velocity.y + object->velocity.z * object->velocity.z) +
                        object->velocity.x * object->velocity.x);
        }
        if (object->player.previous_sock_position != NULL) {
            *object->player.previous_sock_position = object->sock_position;
        }
        if (WORLD->sock_sys != NULL && (object->player_controlled || VehicleArea != 0)) {
            ComplexSockPosition(WORLD->sock_sys, &object->position, object->sock_position.sock_index, object->sock_position.segment,
                                &object->sock_position);
            ComplexSockAngles(&object->player.sock_angles);
        } else {
            object->sock_position.segment = -1;
            object->sock_position.sock_index = -1;
            if (object->player.previous_sock_position != NULL) {
                object->player.previous_sock_position->segment = -1;
                object->player.previous_sock_position->sock_index = -1;
            }
        }
        UpdateLastSafePosition(object);
        if (object->sock_position.sock_index != -1) {
            plr_lastpos = object->start_position;
            if (object->player.previous_sock_position != NULL && object->player.previous_sock_position->sock_index == -1) {
                *object->player.previous_sock_position = object->sock_position;
            }
        } else {
            plr_lastpos = object->position;
        }
        KeepOnScreen(object);
        CheckDoors(object);
        UpdateCoinPacket(object->player.coin_packet, object->player_controlled);
        if (object->player_controlled && object->dead == 0 && object->player.character_context != 0x2c &&
            !(object->player.character_context == 0xf && object->player.context_phase == 1)) {
            PickupCollide(object);
        } else {
            ResetCoinPacket(object->player.coin_packet);
        }
        if (object->dead == 1) {
            object->collision_scale = 1.0f - object->death_timer / object->death_delay;
        } else {
            object->collision_scale = 1.0f;
        }
        if (object->scale_override != 1000000000.0f) {
            object->collision_scale = object->scale_override;
        }
        object->origin_scale = object->character_data->model_scale * object->collision_scale;
        ScaleGameObject(object);
        GameObjectDimensions(object);
        AddSurfaceRipples(object);
        if ((object->character_data->model_flags & CHARACTER_MODEL_VEHICLE) != 0 && object->dead == 0 && object->model_draw_result != 0 &&
            !object->player.update_skipped) {
            AddSurfaceDebris(object);
        }
        if (object->use_model_origin < 0xff) {
            object->use_model_origin++;
        }
        NuCameraTransformScreenClip(&object->player.camera_screen_position, &object->collision_position, 1, NULL);
        GameObjectToCameraCode(object);
        if (object->player_controlled && Fade == -0.1f && InDoubleScoreZone(object) != 0) {
            DoubleScore |= 1 << object->player_slot;
        }
    }
    if (MainFrameCounters.third_frame == -1) {
        lighting_start = 0;
    } else {
        lighting_start = MainFrameCounters.third_frame * HIGHGAMEOBJECT / 3;
    }
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if (RoomVisible[object->portal_room] == 0 || (object->flags_1fc_word & 1) == 0 || (object->flags_1fc_word & 0x1000) == 0) {
            continue;
        }
        /* A character that can be carried and stands in front of the player's Luke, near him. */
        near_luke = 0;
        if (object->can_be_carried && dagobah_training != 0 && object->player.rider == NULL) {
            luke = FindGameObject(0x99, 0, 1, 1, 0);
            if (luke != NULL && (luke->flags_1fc & 0x80) != 0 && NuVecDistSqr(&object->position, &luke->position, &offset) < 0.7f * 0.7f) {
                NuVecRotateY(&offset, &offset, -luke->movement_angle);
                if (offset.z > 0.0f) {
                    near_luke = 1;
                }
            }
        }
        if ((object->player.flags_e24 & 0x40) != 0) {
            value = 1.0f;
        } else if (near_luke != 0) {
            value = 1.0f;
        } else {
            value = 0.0f;
        }
        object->player.arrow_blend = SeekLinearF(object->player.arrow_blend, value, FRAMETIME + FRAMETIME);
        if (object->model_draw_result == 0) {
            continue;
        }
        if (i >= lighting_start && i < HIGHGAMEOBJECT) {
            LightGameObject(object);
        }
        if (object->player.arrow_blend > 0.0f) {
            joint = object->character_data->game_character->ride_locator;
            if (joint != -1 && object->character_model->points_of_interest[joint] != NULL) {
                position = *(NUVEC *)&object->player.locator_matrices[joint]._30;
            } else {
                position = object->upper_position;
            }
            arrow_offset = object->bounds_half_height * (object->id == 0x2a ? 0.35f : 0.5f);
            if (arrow_offset < 0.21f) {
                arrow_offset = 0.21f;
            }
            position.y += arrow_offset;
            // Filler: the volatile read makes the function exact; nothing shows what the original had here.
            u16 angle = *(volatile unsigned char *)&object->object_id & 7; // filler, see above
            arrow_offset = object->bounds_radius * 0.05f;
            angle <<= 13;
            base = angle;
            position.x += (NU_SIN_LUT_F(((NuFmod(GameTimer.time_elapsed, 1.5f) / 1.5f) * 65536.0f) + base) * arrow_offset);
            position.y += (NU_SIN_LUT_F(((NuFmod(GameTimer.time_elapsed, 1.174f) / 1.174f) * 65536.0f) + base) * arrow_offset * 0.75f);
            position.z += (NU_SIN_LUT_F(((NuFmod(GameTimer.time_elapsed, 1.259f) / 1.259f) * 65536.0f) + base) * arrow_offset);
            NuStrCpy(text, "\xc2\xa3");
            gamemsg_align = 4;
            message = AddGameMessage(text, &position, InteractionArrowScale, NULL, 0.0f, 0xff, 0xff, 0xff,
                                     GAMEMSG_ONE_FRAME | GAMEMSG_KEEP | 3, 0.0f);
            if (message != NULL) {
                phase = NuFmod(GameTimer.time_elapsed_mod_seconds, 0.5f) / 0.5f;
                message->alpha = (int)((NU_SIN_LUT_F(phase * 65536.0f) * 24.0f + 104.0f) * object->player.arrow_blend);
            }
        }
    }
    CollideGameObjects();
    if (do_player_tag != 0) {
        if (player_tag_to != NULL && player_tag_from != NULL && player_tag_to != player_tag_from &&
            (player_tag_to->flags_1fc_word & 1) != 0 && (player_tag_to->flags_1fc_word & 0x1000) != 0 && player_tag_to->dead == 0 &&
            (player_tag_to->portal_flags & 0x200000) == 0 && (player_tag_from->flags_1fc_word & 1) != 0 &&
            (player_tag_from->flags_1fc_word & 0x1000) != 0 && player_tag_from->dead == 0 &&
            (player_tag_from->portal_flags & 0x200000) == 0 && TagCode(player_tag_to, player_tag_from, 0) != 0) {
            PlaySfx("SwChar", &player_tag_to->collision_position);
            GameCam_Blend(GameCam, 0.5f, 0.0f, 1);
            RememberPlayerIDs(0, Player[0] != NULL ? Player[0]->id : -1, Player[1] != NULL ? Player[1]->id : -1);
            NewTransfer(player_tag_to, player_tag_from);
            NewTransfer(player_tag_from, player_tag_to);
            player_tag_to->player.hud_icon_timer = 2.0f;
            player_tag_from->player.hud_icon_timer = 2.0f;
        }
        player_tag_to = NULL;
        player_tag_from = NULL;
        player_tag_timer = 0.0f;
        do_player_tag = 0;
    } else if (player_tag_timer > 0.0f) {
        player_tag_timer -= FRAMETIME;
        if (player_tag_timer < 0.0f || player_tag_to == NULL || player_tag_from == NULL || (player_tag_to->flags_1fc_word & 1) == 0 ||
            (player_tag_to->flags_1fc_word & 0x1000) == 0 || player_tag_to->dead != 0 || (player_tag_to->portal_flags & 0x200000) != 0 ||
            (player_tag_from->flags_1fc_word & 1) == 0 || (player_tag_from->flags_1fc_word & 0x1000) == 0 || player_tag_from->dead != 0 ||
            (player_tag_from->portal_flags & 0x200000) != 0) {
            player_tag_to = NULL;
            player_tag_from = NULL;
            player_tag_timer = 0.0f;
            do_player_tag = 0;
        }
    }
    show[0] = show[1] = 0;
    if ((VehicleArea != 0 || (BonusArea != 0 && WORLD->area_index != 0x1b) || (WORLD->level_idx == 0x8c && disable_narrow_socks == 0)) &&
        Player[0] != NULL && (Player[0]->flags_1fc & 0x80) != 0 && Player[1] != NULL && (Player[1]->flags_1fc & 0x80) != 0) {
        show[0] = show[1] = 1;
    } else {
        if (Player[0] != NULL && (Player[0]->flags_1fc & 0x80) != 0 && (Player[0]->player.flags_e24 & 0x2000) != 0 &&
            Player[0]->player.rider != NULL && (Player[0]->id == 0xa0 || Player[0]->id == 0xe1 || Player[0]->id == 0x2a)) {
            show[0] = 2;
        }
        // Filler: the volatile read makes the function exact; nothing shows what the original had here.
        object = *(GAMEOBJECT *volatile *)&Player[1]; // filler, see above
        if (object != NULL && (object->flags_1fc & 0x80) != 0 && (object->player.flags_e24 & 0x2000) != 0 && object->player.rider != NULL &&
            (object->id == 0xa0 || object->id == 0xe1 || object->id == 0x2a)) {
            show[1] = 2;
        }
    }
    for (i = 0; i < 2; i++) {
        object = Player[i];
        if (object == NULL || show[i] == 0 || object->dead != 0) {
            continue;
        }
        if (object->player.hud_icon_timer > 0.0f) {
            continue;
        }
        if (show[i] == 2) {
            joint = object->character_data->game_character->ride_locator;
            if (joint != -1 && object->character_model->points_of_interest[joint] != NULL) {
                position = *(NUVEC *)&object->player.locator_matrices[joint]._30;
            } else {
                position = object->upper_position;
            }
            position.y += (object->id == 0x2a ? 0.35f : 0.5f) * object->bounds_half_height;
        } else {
            position.x = object->collision_position.x;
            position.y = object->bounds_half_height * 1.5f + object->collision_position.y;
            position.z = object->collision_position.z;
        }
        gamemsg_align = 4;
        if (i == 0) {
            green = 0x7f;
            blue = 0xff;
        } else {
            green = 0xff;
            blue = 0;
        }
        message = AddGameMessage("\xc2\xa3", &position, 0.666f, NULL, 0.0f, 0, green, blue, GAMEMSG_ONE_FRAME | 3, 0.0f);
        if (message != NULL) {
            phase = NuFmod(GameTimer.time_elapsed_mod_seconds, 0.5f) / 0.5f;
            message->alpha = (int)(NU_SIN_LUT_F(phase * 65536.0f) * 48.0f + 80.0f);
        }
    }
    if (MissionMode != 0 && CurrentMission != NULL) {
        CheckMissionEnd();
    }
}

int KillGameObject(GAMEOBJECT *object, int reason) {
    NUVEC momentum;
    NUVEC position;
    int debris[4];
    int part_debris;
    int terminal_kill;
    GAMEOBJECT *rider;
    GAMEOBJECT *candidate;
    AIGROUP *group;
    AIROW *row;
    AIMESSAGE *message;
    PART *part;
    BOLT *bolt;
    int i;

    terminal_kill = 0;
    if (object->player_controlled) {
        g_unk0066a2b8++;
        g_unk0066a2c0++;
    }
    NuSoundClearLoopHold(&object->upper_position, 0);
    NuSoundClearLoopHold(&object->collision_position, 0);
    NuSoundClearLoopHold(&object->lower_position, 0);
    part_debris = -1;
    debris[0] = -1;
    debris[1] = -1;
    debris[2] = -1;
    debris[3] = -1;
    if (reason != KILL_REASON_REMOVED) {
        if (object->character_data->model_flags & 0x4000000) {
            debris[0] = 0x46;
            debris[1] = 0x47;
            debris[2] = 0x48;
        } else if (object->character_data->move_fn == Move_CANNON) {
            debris[0] = 0x48;
            debris[1] = 0x72;
        } else {
            switch (object->id) {
                case 0xe:
                    debris[0] = 0x24;
                    part_debris = 0;
                    break;
                case 0xd:
                case 0xe1:
                    debris[1] = 0x7f;
                    debris[2] = 0x82;
                    debris[3] = 0x81;
                    /* fall through */
                case 0xa0:
                    debris[0] = 0x2a;
                    break;
                case 0x2a:
                    GameCam_NewShake(GameCam, 1.0f, 1.0f, 1.0f);
                    NewRumbleAllPlayers(0.7f, 0.0f, 0);
                    break;
                case 6:
                case 0x1b:
                case 0x1f:
                case 0x20:
                case 0x21:
                case 0x22:
                case 0x7b:
                case 0xb1:
                case 0xc1:
                case 0xcc:
                    debris[0] = 0x20;
                    if (WORLD->level_idx == 0x24 && object->player_index == -1) {
                        GameCam_Judder(GameCam, qrand() < 0x8000 ? -0.75f : 0.75f, 2, NULL);
                        NewRumbleAllPlayers(1.0f, 0.1f, 0);
                    }
                    break;
                case 0x1a:
                    debris[0] = 0x20;
                    break;
                case 0x27:
                    debris[0] = 0x43;
                    part_debris = 1;
                    break;
                case 0x31:
                    GameCam_NewShake(GameCam, 1.0f, 1.0f, 1.0f);
                    NewRumbleAllPlayers(1.0f, 0.1f, 0);
                    AddExplosion(&object->collision_position, g_unk037007d0 * 0.6f, 0.5f, NULL, -1,
                                 EXPLOSION_HITS_CHARACTERS | EXPLOSION_HITS_BLOWUPS | EXPLOSION_HITS_PARTS | EXPLOSION_KILLS_NON_BOSS |
                                     0x80);
                    if (ExtrasCheats[6].on) {
                        debris[0] = 0x7a;
                        debris[1] = 0x7b;
                        PlaySfx((char *)"exp_thermalDet", &object->collision_position);
                    } else {
                        debris[0] = 0x4f;
                        debris[1] = 0x50;
                        debris[2] = 0x51;
                        part_debris = 3;
                        PlaySfx((char *)"exp_thermalDet", &object->collision_position);
                    }
                    break;
                case 0xa1:
                    part_debris = 5;
                    break;
                case 0x29:
                    debris[0] = 0x7f;
                    debris[1] = 0x82;
                    break;
            }
        }
        if (object->player.character_context != 0x2c) {
            PlayDieSfx(object);
        }
        if (object->player_controlled) {
            NewRumble(object->player.pad->bound_pad, 1.0f);
            NewBuzz(object->player.pad->bound_pad, 0.5f);
        }
        if (object->character_data->model_flags & 0x2000) {
            momentum.x = object->velocity.x * 0.5f;
            momentum.y = object->velocity.y * 0.5f;
            momentum.z = object->velocity.z * 0.5f;
        } else {
            momentum = v000;
        }
        for (i = 0; i < 4; i++) {
            if (debris[i] != -1) {
                if (object->character_data->model_flags & 0x2000) {
                    AddGameDebrisMomentum(WORLD->game_debris_sys, debris[i], &object->collision_position, &momentum, &momentum);
                } else {
                    AddGameDebris(WORLD->game_debris_sys, debris[i], &object->collision_position);
                }
            }
        }
        if (part_debris != -1) {
            AddPartDebris(WORLD->part_debris_sys, part_debris, &object->collision_position);
        }
        BlowUpSnakeBody(object);
    } else {
        DestroySnakeBody(object);
    }
    if (object->player.character_context == 0x2c) {
        object->player.character_context = -1;
    }
    if (reason == KILL_REASON_REMOVED) {
        reason = KILL_REASON_KILLED;
        terminal_kill = 1;
    } else if (WORLD->level_idx == 0x8c && object->creature_set == 2) {
        message = CheckAIMessage(gizaimessagesys, (char *)"SpeedersKilled", NULL);
        if (message != NULL) {
            message->val += 1.0f;
        }
        speeder_hitpoints_lost++;
    }
    if (!(object->character_data->model_flags & 0x2000)) {
        object->velocity.x = 0.0f;
        object->velocity.z = 0.0f;
    } else {
        object->velocity.x *= 0.5f;
        object->velocity.y *= 0.5f;
        object->velocity.z *= 0.5f;
    }
    if (reason == 3) {
        reason = KILL_REASON_KILLED;
    }
    object->dead = reason;
    object->current_hp = 0;
    if (object->player.character_context == 7 || object->player.weapon_draw_state == 1) {
        object->player.flags_e20 |= 0x80000;
    } else if (object->player.character_context == 6 || object->player.weapon_draw_state == 2) {
        object->player.flags_e20 &= ~0x80000;
    }
    if (object->helmet) {
        LoseHelmet(object, 1, 0);
    }
    rider = object->player.takeover_source;
    ClearPlayerContext(object, 1);
    if (rider != NULL && terminal_kill) {
        KillGameObject(rider, KILL_REASON_REMOVED);
    }
    ResetPlayerContexts(&object->player);
    if (object->player_controlled) {
        if (object->player.torpedo != NULL) {
            object->player.torpedo->count = 0;
        }
        if (!object->dead || !object->player_controlled || !(object->character_data->model_flags & 0x2000) ||
            WORLD->level_idx == 0x8c && !disable_narrow_socks) {
            GameCam_Blend(GameCam, 1.0f, 0, 1);
        }
        if (object->player.takeover_owner != NULL && (object->player.takeover_owner->player.takeover_source == NULL ||
                                                      object->player.takeover_owner->player.takeover_source == object)) {
            GetTakeOverPos(object->player.takeover_owner, &position);
            object->start_position = position;
            object->position = position;
            object->ai_update_position = position;
        } else {
            object->start_position = object->last_safe_position;
            object->position = object->last_safe_position;
            object->ai_update_position = object->last_safe_position;
        }
        GameObjectOrigin(object);
        AISysGetCharacterPathPos(WORLD->ai_sys, (APIOBJECT *)object, &object->ai_packet, 0xff, 1);
    }
    object->death_timer = 0.0f;
    if (object->dead != 2) {
        object->dead = 1;
    }
    if (object->dead != 2) {
        object->dead = 1;
    }
    if (object->dead == 1) {
        object->start_position = object->position;
    }
    switch ((signed char)object->dead) {
        case 2:
            object->death_delay = 0.0f;
            break;
        default:
            object->death_delay = 0.5f;
            break;
    }
    if (object->death_delay <= 0.0f) {
        object->player.movement_lean_angle = 0;
    }
    if (!terminal_kill && AIScriptSetBaseScriptStateByName(&object->ai_packet.processor, (char *)"BeenKilled")) {
        AIScriptProcess(WORLD->ai_sys, (APIOBJECT *)object, &object->ai_packet, &object->ai_packet.processor, FRAMETIME);
    }
    group = object->ai_packet.group;
    if (group != NULL) {
        group->alive &= ~((u64)1 << object->ai_packet.groupix);
        row = &object->ai_packet.group->rows[object->ai_packet.row];
        row->alive &= ~((u64)1 << (object->ai_packet.groupix - object->ai_packet.row * object->ai_packet.group->nacross));
        if (object->ai_packet.group->leader == (APIOBJECT *)object) {
            object->ai_packet.group->leader = NULL;
            if (object->ai_packet.group->reversed) {
                for (i = object->ai_packet.group->nmembers - 1; i >= 0; i--) {
                    if (object->ai_packet.group->members[i] != NULL) {
                        candidate = (GAMEOBJECT *)object->ai_packet.group->members[i]->objptr;
                        if (object != candidate && candidate->flags_1fc_word & 1 && candidate->flags_1fc_word & 0x1000 &&
                            !candidate->dead) {
                            object->ai_packet.group->leader = (APIOBJECT *)candidate;
                            break;
                        }
                    }
                }
            } else {
                for (i = 0; i < object->ai_packet.group->nmembers; i++) {
                    if (object->ai_packet.group->members[i] != NULL) {
                        candidate = (GAMEOBJECT *)object->ai_packet.group->members[i]->objptr;
                        if (object != candidate && candidate->flags_1fc_word & 1 && candidate->flags_1fc_word & 0x1000 &&
                            !candidate->dead) {
                            object->ai_packet.group->leader = (APIOBJECT *)candidate;
                            break;
                        }
                    }
                }
            }
        }
    }
    object->ai_packet.nearest_opponent = NULL;
    object->ai_packet.working_nearest_opponent = NULL;
    object->ai_packet.working_opponent = NULL;
    object->ai_packet.working_nearest_opponent_range = 1000000000.0f;
    object->ai_packet.working_opponent_rng = 1000000000.0f;
    object->ai_packet.knows_about = 0;
    object->seen_opponents = 0;
    object->opponent = NULL;
    object->ai_packet.opponent = NULL;
    object->ai_packet.flags &= ~0x5000;
    object->alert_target = NULL;
    object->alert_timer = 0.0f;
    if (object->reciprocal_target != NULL) {
        object->reciprocal_target->reciprocal_target = NULL;
        object->reciprocal_target = NULL;
    }
    if (object->player.attached_zipup != NULL) {
        object->player.attached_zipup->flags &= ~2;
        object->player.attached_zipup = NULL;
    }
    ReleaseSpecialAttack(object);
    ReleaseEat(object);
    ReleaseBuildIt(object, 0);
    ReleasePush(object);
    candidate = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, candidate++) {
        if (candidate->flags_1fc_word & 1 && candidate->flags_1fc_word & 0x1000 && candidate != object) {
            if (candidate->player.character_context == 0x1c && candidate->player.force_target == object) {
                ReleaseForce(candidate, 0);
            }
            if (candidate->player.force_target == object) {
                candidate->player.force_target = NULL;
            }
            if (candidate->player.airborne_collision_target == object) {
                candidate->player.airborne_collision_target = NULL;
            }
        }
    }
    ReleaseForce(object, 0);
    if (object->player_index == -1) {
        bolt = Bolt;
        for (i = 0; i < 32; i++, bolt++) {
            if (bolt->active && bolt->owner == object) {
                bolt->owner = NULL;
            }
        }
        part = Part;
        for (i = 0; i < MAXPARTS; i++, part++) {
            if (part->active && part->owner == object) {
                part->owner = NULL;
            }
        }
        if (Explosions[0].time < Explosions[0].duration && Explosions[0].owner == object) {
            Explosions[0].owner = NULL;
        }
        if (Explosions[1].time < Explosions[1].duration && Explosions[1].owner == object) {
            Explosions[1].owner = NULL;
        }
        if (Explosions[2].time < Explosions[2].duration && Explosions[2].owner == object) {
            Explosions[2].owner = NULL;
        }
        if (Explosions[3].time < Explosions[3].duration && Explosions[3].owner == object) {
            Explosions[3].owner = NULL;
        }
        if (Explosions[4].time < Explosions[4].duration && Explosions[4].owner == object) {
            Explosions[4].owner = NULL;
        }
        if (Explosions[5].time < Explosions[5].duration && Explosions[5].owner == object) {
            Explosions[5].owner = NULL;
        }
        if (Explosions[6].time < Explosions[6].duration && Explosions[6].owner == object) {
            Explosions[6].owner = NULL;
        }
        if (Explosions[7].time < Explosions[7].duration && Explosions[7].owner == object) {
            Explosions[7].owner = NULL;
        }
    }
    if (terminal_kill) {
        object->character = 0;
        object->ai_packet.state = 4;
    }
    if (object->player.torpedo != NULL && object->player_index == -1) {
        FreeTorpedoPacket(object->player.torpedo);
        object->player.torpedo = NULL;
    }
    if (VehicleArea && (object->player_index == 0 || object->player_index == 1)) {
        DebFreeInstantly(&FalconDebKey[object->player_index]);
    }
    return 1;
}

int KillPlayer(GAMEOBJECT *object, int reason, int ignore_protection, int unused) {
    if (object->dead != 0) {
        return 0;
    }
    if (ignore_protection != 0) {
        object->spawn_protection_timer = 0.0f;
    } else if (object->spawn_protection_timer > 0.0f) {
        return 0;
    }
    return KillGameObject(object, reason);
}

void SpeederPart_Kill(PART *part, int unused) {
    AddGameDebris(WORLD->game_debris_sys, 0x67, (NUVEC *)&part->mtx._30);
    if (part->general_float != -1.0f) {
        GAMEOBJECT *rider = KillPartsBikes[(int)part->general_float].rider;
        if (rider != NULL && (rider->flags_1fc_word & 1) != 0 && (rider->flags_1fc_word & 0x1000) != 0) {
            KillPartsBikes[(int)part->general_float].rider->flags_ef0 &= ~0x80000;
            KillParts(KillPartsBikes[(int)part->general_float].rider, -1, -1, 1, 0.0f);
            KillGameObject(KillPartsBikes[(int)part->general_float].rider, 2);
        }
        memset(&KillPartsBikes[(int)part->general_float], 0, sizeof(BIKEPART));
    }
}

static int FindFreeBikePart(void) {
    int i;
    for (i = 0; i < 4; i++) {
        if (KillPartsBikes[i].active == 0) {
            return i;
        }
    }
    return -1;
}

void KillParts_SpeederBike(ADDPART *params, int unused1, int unused2, GAMEOBJECT *object) {
    PART *part;
    NUVEC velocity;
    params->flags = 0x400;
    velocity.x = object->velocity.x * 1.5f;
    velocity.y = 0.0f;
    velocity.z = object->velocity.z * 1.5f;
    params->KillFn = SpeederPart_Kill;
    params->UpdateFn = SpeederPart_Update;
    params->DrawFn = SpeederPart_Draw;
    params->mom = &velocity;
    part = AddPart(params);
    if (part != NULL) {
        part->maxlifeleft = part->lifeleft = 1.5f;
        part->general_float = (float)FindFreeBikePart();
        if (part->general_float != -1.0f && object->movement_spline_position.spline != NULL) {
            float distance;
            NUVEC position;
            int yaw;
            int pitch;
            distance = NuVecMag(&part->mom) * FRAMETIME;
            KillPartsBikes[(int)part->general_float].active = 1;
            KillPartsBikes[(int)part->general_float].position = object->movement_spline_position;
            if (object->player.rider != NULL) {
                KillPartsBikes[(int)part->general_float].rider = object->player.rider;
                KillPartsBikes[(int)part->general_float].rider->velocity = velocity;
                KillPartsBikes[(int)part->general_float].rider->velocity.y += 1.5f;
                KillPartsBikes[(int)part->general_float].rider_position = object->position;
            } else {
                KillPartsBikes[(int)part->general_float].rider = NULL;
            }
            PointAlongSpline(KillPartsBikes[(int)part->general_float].position.spline,
                             KillPartsBikes[(int)part->general_float].position.along, &position, (u16 *)&yaw, (u16 *)&pitch, 1);
            yaw += 0x8000;
            if (distance < 0.0f) {
                yaw += 0x8000;
                pitch = -pitch;
            }
            part->xrot = -pitch;
            part->yrot = yaw;
            part->zrot = 0;
        } else {
            KillPart(part, 0);
        }
    }
}

void KillParts(GAMEOBJECT *object, int animation, int excluded_layer, int mode, float vertical_scale) {
    int retry = 0;
    int part_index;
    int render_count;
    int rotation_a;
    int rotation_b;
    int variant;
    int i;
    int joint;
    float random;
    unsigned int layers;
    MINIKIT *kit;
    NULAYERDATA *render;
    PART *part;
    NUVEC velocity;
    ADDPART params;
    NUMTX matrix;
    NUMTX joint_matrices[256];
    i16 render_indices[32];
    if ((object->character_data->model_flags & 0x2000000) != 0 || object->id == 0xe || object->id == 0x27 ||
        (object->character_data->game_character->flags & 0x8000) != 0) {
        return;
    }
    if (object->id == 2 && WORLD->level_idx == 0x86 && FreePlay == 0 && object->player_index == -1) {
        return;
    }
    if ((object->character_data->model_flags & 0x4000000) != 0) {
        kit = Bonus_MiniKit[object->id];
        if (kit == NULL) {
            return;
        }
        for (i = 0; i < kit->piece_count; i++) {
            if (NuSpecialExistsFn(&kit->pieces[i].special)) {
                matrix = kit->pieces[i].matrix;
                NuMtxMul(&matrix, &matrix, &object->transform);
                SetKillPartMom(&velocity);
                NuVecScale(&velocity, &velocity, 3.0f);
                velocity.y += 5.0f;
                params = Default_ADDPART;
                velocity.x = velocity.x + (object->velocity.x * 0.5f);
                velocity.y = velocity.y + (object->velocity.y * 0.5f);
                velocity.z = velocity.z + (object->velocity.z * 0.5f);
                params.mtx = &matrix;
                params.mom = &velocity;
                params.radius = 0.2f;
                params.collide_radius = 0.2f;
                params.gravity = -10.0f;
                params.hspecial = &kit->pieces[i].special;
                params.rtl = &object->lighting_packet;
                params.flags = mode != 0 ? 0x90 : 0x480;
                params.frametime = FRAMETIME;
                params.StopFn = PartStop_Flickerer;
                params.DrawFn = PartDraw_Flickerer;
                params.ImpactFn = PartImpact_Brick;
                part = AddPart(&params);
                if (part != NULL) {
                    random = qrand() / 65535.0f;
                    part->lifeleft = random * 2.0f + 7.0f;
                }
            }
        }
        return;
    }
    part_index = 0;
    random = qrand() / 65535.0f;
    rotation_a = (int)(random * 25486.0f - 12743.0f);
    random = qrand() / 65535.0f;
    rotation_b = (int)(random * 16384.0f - 8192.0f);
    do {
        variant = qrand() / 21846;
    } while (variant == KillPartsPreviousVariant && retry++ < 8);
    KillPartsPreviousVariant = variant;
    if (object->id == 0xa2 || object->id == 0xa3 || object->id == 0xa4 || object->id == 0xc5 || object->id == 0xe8) {
        layers = object->layer_mask;
    } else {
        layers = AdjustLayerBits(object->character_data->game_character->layer_mask_dead, object);
    }
    EvalModelAnim(object->character_model, &object->anim_packet, &object->transform, joint_matrices, NULL, NULL, NULL, layers);
    render_count = PCBuildModelLayerList(object->character_model, render_indices, layers);
    for (i = 0; i < render_count; i++) {
        render = &object->character_model->hierarchy->layers[render_indices[i]];
        if (render->gobjs == NULL) {
            continue;
        }
        for (joint = 0; joint < object->character_model->hierarchy->num_joints; joint++, part_index++) {
            if (render->gobjs[joint] == NULL || (animation != -1 && part_index != animation) ||
                (excluded_layer != -1 && part_index == excluded_layer)) {
                continue;
            }
            if (VehicleArea != 0 && (object->character_data->model_flags & 0x2000) != 0 &&
                object->character_data->game_character->hover_height > 0.0f) {
                NuMtxMul(&matrix, &joint_matrices[joint], &object->transform);
                SetKillPartMom(&velocity);
                NuVecScale(&velocity, &velocity, 4.0f);
                velocity.y += 6.0f;
                params = Default_ADDPART;
                velocity.x = velocity.x + (object->velocity.x * 0.5f);
                velocity.y = velocity.y + (object->velocity.y * 0.5f);
                velocity.z = velocity.z + (object->velocity.z * 0.5f);
                params.mtx = &matrix;
                params.mom = &velocity;
                params.radius = 0.4f;
                params.collide_radius = 0.4f;
                params.gravity = -10.0f;
            } else {
                SetKillPartMom(&velocity);
                velocity.y += vertical_scale;
                if (animation != -1) {
                    velocity.y += 1.0f;
                }
                if ((object->character_data->model_flags & 0x2000) != 0) {
                    velocity.x += object->velocity.x * 0.5f;
                    velocity.y += object->velocity.y * 0.5f;
                    velocity.z += object->velocity.z * 0.5f;
                }
                NuMtxMul(&matrix, &joint_matrices[joint], &object->transform);
                params = Default_ADDPART;
                params.mtx = &matrix;
                params.mom = &velocity;
                params.radius = 0.1f;
                params.collide_radius = 0.1f;
                params.gravity = -5.0f;
            }
            if (NuPlatformUsesDisplayListsPS()) {
                params.hspecial = (NUHSPECIAL *)render->gobjs[joint];
            } else {
                params.gobj = (NUGOBJ *)render->gobjs[joint];
            }
            params.rtl = &object->lighting_packet;
            switch (object->id) {
                case 0x20:
                    KillParts_TIEFIGHTER(&params, part_index, mode, object, variant, rotation_a, rotation_b, &velocity);
                    break;
                case 0x2a:
                    KillParts_ATAT(&params, part_index, mode, object);
                    break;
                case 0x19:
                    KillParts_SpeederBike(&params, part_index, mode, object);
                    break;
                default:
                    params.flags = mode != 0 ? 0x90 : 0x480;
                    params.frametime = FRAMETIME;
                    params.StopFn = PartStop_Flickerer;
                    params.DrawFn = PartDraw_Flickerer;
                    params.ImpactFn = PartImpact_Brick;
                    part = AddPart(&params);
                    if (part != NULL) {
                        random = qrand() / 65535.0f;
                        part->lifeleft = random * 2.0f + 7.0f;
                    }
                    break;
            }
        }
    }
    if (object->character_data->game_character->variant == 0xb) {
        Customise_AddPartAccessories(object, animation, mode, vertical_scale);
    }
}

void InstantKillParts(GAMEOBJECT *object, int mode, float vertical_scale) {
    KillParts(object, -1, object->id == 0x3b && object->current_hp <= 1 ? 0x3c : -1, mode, vertical_scale);
}

unsigned char ObjHitObj_Flags(GAMEOBJECT *object) {
    unsigned char flags = 0;
    if (object != NULL && (object->flags_1fc_word & 1) != 0 && (object->flags_1fc_word & 0x1000) != 0) {
        if (!object->player_controlled) {
            flags = 2;
        }
        if (object->player_controlled) {
            flags |= 4;
        }
        if ((object->flags_1f8 & 0x10001) != 0) {
            flags |= 0x10;
        } else if ((object->flags_1f8 & 4) != 0) {
            flags |= 0x20;
        } else {
            flags |= 8;
        }
    }
    return flags;
}

int ObjHitObj(GAMEOBJECT *attacker, GAMEOBJECT *target, int damage, unsigned char flags) {
    static unsigned char damage_joints[3] = {6, 8, 7};
    int result = 0;
    int no_hurt = objhitobj_nohurtsfx;
    int no_impact = objhitobj_noimpactsfx;
    float random = qrand();
    random /= 65535.0f;
    BOLT *bolt = objhitobj_bolt;
    GAMEOBJECT *hitter;
    GAMEOBJECT *victim;
    int health;
    int kill_rider;
    int coins;
    int hearts;
    int index;
    objhitobj_nohurtsfx = 0;
    objhitobj_noimpactsfx = 0;
    objhitobj_bolt = NULL;
    if ((target->character_data->game_character->flags & 0x8000) != 0) {
        return 0;
    }
    if (attacker != NULL) {
        if (attacker->id == 0x7f && target->player_controlled) {
            if ((target->player.character_context == 0 &&
                 (target->player.action_movement_state == 4 || target->player.action_movement_state == 3)) ||
                target->player.character_context == 0xe || target->player.character_context == 0xd ||
                target->player.character_context == 5 || target->player.character_context == 0x10 ||
                target->player.character_context == 0x18 || target->player.character_context == 0x27) {
                return 0;
            }
            if (target->player.character_context == 0xc || target->player.character_context == 0x19) {
                if (NewBlockAction(target) != 0) {
                    PlaySfx((char *)(target->id == 0x61 || target->id == 0xbd ? "wpn_axe_swing" : "SaberMove01"),
                            &target->collision_position);
                    target->movement_facing_angle =
                        NuAtan2D(attacker->position.x - target->position.x, attacker->position.z - target->position.z);
                }
                return 0;
            }
        }
        if ((attacker->flags_1fc_word & 1) == 0) {
            attacker = NULL;
        }
    }
    hitter = GetRealObj(attacker);
    victim = GetRealObj(target);
    if (victim != NULL && victim->player_index != -1) {
        g_unk03735fbc = 0;
    }
    if (hitter != NULL && hitter->player_controlled) {
        if (victim != NULL) {
            AlertSurroundingCreatures(hitter, &victim->collision_position);
        } else {
            AlertSurroundingCreatures(hitter, &hitter->collision_position);
        }
    }
    if (damage > 0 || damage == -1) {
        target->portal_flags |= APIOBJECT_BEEN_HIT;
    }
    if (flags == 0) {
        flags = ObjHitObj_Flags(attacker);
    }
    if (target->unknown_dcc_24 && damage > 1) {
        damage = 1;
    }
    if (WORLD->level_idx == 0x8c && disable_narrow_socks == 0 && (flags & 4) != 0 && target->player_controlled) {
        damage = 0;
    } else if (WORLD->level_idx == 0x8c && target->id == 0x19 && !target->player_controlled) {
        if (attacker != NULL && (attacker->character_data->model_flags & 0x2000) == 0) {
            damage = 0;
        } else if (target->creature_set != 2) {
            damage = 0;
        }
    } else if (WORLD->area_index == 9 && (target->id == 0x2a || (attacker != NULL && attacker->id == 0x2a)) && !target->player_controlled &&
               (attacker == NULL || !attacker->player_controlled)) {
        if (damage == -1 && target->id == 0x2a && target->player.character_context != 0x18) {
            damage = 0;
        } else if (damage == -1 && target->id == 0x2a && target->player.character_context == 0x18) {
            damage = -1;
        } else if (attacker != NULL && attacker->id == 0x2a && target->id == 0x31) {
            damage = -1;
        } else {
            damage = 0;
        }
    } else if ((flags & 1) == 0) {
        if ((flags & 2) != 0 && !victim->player_controlled && WORLD->level_idx != 0xb0) {
            damage = 0;
        } else if ((flags & 4) != 0 && (target->flags_1f8 & 0x400) != 0 && (target->flags_1f8 & 0x10005) == 0 && WORLD->level_idx != 0xb0) {
            damage = 0;
        } else if ((flags & 8) != 0 && (flags & 4) == 0 && victim->player_controlled && WORLD->level_idx != 0xb0) {
            damage = 0;
        } else if (MiniCutCam != 0 && victim->player_controlled) {
            damage = 0;
        } else if (target->player.pad == ViewCamGetGamePad()) {
            damage = 0;
        } else if ((target->character_data->model_flags & 0x20000000) != 0 && target->player.takeover_source == NULL) {
            damage = 0;
        }
    }
    if (hitter != NULL) {
        target->last_attacker = hitter;
    }
    if ((WORLD->level_idx == 0xb0 && attacker != NULL && attacker->player_controlled &&
         AIScriptSetBaseScriptStateByName(&target->ai_packet.processor, "TakenHitFromPlayer") != 0) ||
        AIScriptSetBaseScriptStateByName(&target->ai_packet.processor, "TakenHit") != 0) {
        AIScriptProcess(WORLD->ai_sys, (APIOBJECT *)target, &target->ai_packet, &target->ai_packet.processor, FRAMETIME);
    }
    if (no_impact == 0) {
        if (attacker != NULL && attacker->id == 0x3b) {
            PlaySfx("Grv_GuardImpact", &target->collision_position);
        } else if (attacker != NULL && attacker->id == 0xbd) {
            PlaySfx("wpn_bib_stab", &target->collision_position);
        } else if (bolt == NULL || (bolt->type_id != 0x18 && bolt->type_id != 0x19 && bolt->type_id != 0x1a)) {
            PlaySfx("SaberSmack01", &target->collision_position);
        }
    }
    if (!(target->spawn_protection_timer > 0.0f) && (target->flags_ef0 & 0x80000) == 0) {
        if (target->player.character_context == 0x16) {
            target->spawn_protection_timer = 2.0f;
        } else if ((target->character_data->model_flags & 0x10) != 0 && target->current_hp == 0 && (flags & 0x40) != 0 && random > 0.75f) {
            DeactivatePlayer(target, 5.0f, NULL);
        } else if (damage == -1 || target->vehicle_hit_timer <= 0.0f || (hitter != NULL && hitter->player_controlled)) {
            if (target->player.character_context == 0x2e && ExtrasCheats[14].on == 0) {
                BuildIt_SetToStart(target->player.buildit, 1, 1);
            }
            ClearPlayerContext(target, 0);
            LoseHelmet(target, 0, 0);
            if (damage != -1 && (target->current_hp == 0 || (victim->player_controlled && ExtrasCheats[11].on != 0))) {
                PlayerTakeHit(target);
                if (target->player_controlled) {
                    TakeHitRumble(target, 0.666f);
                }
                goto done;
            }
            health = damage == -1 ? 0 : target->current_hp - damage;
            if (health <= 0 && players_cannot_exit_speeder != 0 && target->id == 0x19 && target->player.takeover_source != NULL &&
                target->player_index != -1) {
                kill_rider = 1;
            } else {
                kill_rider = 0;
            }
            if (health <= 0 && (target->character_data->model_flags & 0x20000000) != 0 && (coins = ObjIsTargetSpeeder(target)) == 0 &&
                kill_rider == 0) {
                if (target->player_controlled && target->player.coin_packet != NULL && target->player.coin_packet->coins > 0 &&
                    BonusWinner == -1 && WORLD->area_index != 0x1b) {
                    coins = LoseCoins(target, 1);
                }
                AddPickups(coins, 0, 0, &target->collision_position, NULL, 2.0f, attacker != NULL ? attacker->player_index : -1, 1.0f,
                           2000000.0f, attacker, 1, 0);
                DeactivatePlayer(target, 1e9f, NULL);
                target->current_hp = target->max_hitpoints;
                target->vehicle_hit_timer = 0.4f;
            } else if ((target->character_data->model_flags & 0x40000000) != 0 &&
                       (health <= 0 || target->player.character_context == 0x18) &&
                       !(target->id == 0xe1 && target->player.character_context == 0x3f)) {
                coins = 0;
                if (target->player_controlled && target->player.coin_packet != NULL && target->player.coin_packet->coins > 0 &&
                    BonusWinner == -1 && WORLD->area_index != 0x1b) {
                    coins = LoseCoins(target, 1);
                }
                AddPickups(coins, 0, 0, &target->collision_position, NULL, 2.0f, attacker != NULL ? attacker->player_index : -1, 1.0f,
                           2000000.0f, attacker, 1, 0);
                if (target->player.character_context != 0x18) {
                    target->vehicle_hit_timer = 0.4f;
                }
                ClearPlayerContext(target, 1);
                target->current_hp = target->max_hitpoints;
            } else if (health <= 0 && !target->unknown_dcc_24) {
                hearts = 0;
                coins = 0;
                target->current_hp = 0;
                if (target->player_index != -1) {
                    if (target->player_controlled && target->player.coin_packet != NULL && target->player.coin_packet->coins > 0 &&
                        BonusWinner == -1 && WORLD->area_index != 0x1b) {
                        coins = LoseCoins(target, 1);
                    }
                    if (target->player_controlled) {
                        if (BuildUpDone == 0) {
                            BuildUpScale = 1.5f;
                        }
                        DrawBuildUpTime = 1.0f;
                        builduptime = 1.0f;
                    }
                } else if (!victim->player_controlled) {
                    if (BonusArea != 0 && WORLD->area_index != 0x1b) {
                        coins = (u16)target->character_data->game_character->coin_value;
                    } else {
                        coins = 0;
                    }
                    hearts = ReleaseHearts();
                }
                if (coins > 0 || hearts != 0) {
                    AddPickups(coins, hearts, 0, &target->collision_position, NULL, 2.0f, -1, 1.0f, 2000000.0f, attacker,
                               BonusArea == 0 && coins < 2500, BonusArea != 0);
                }
                if (target->player.torpedo != NULL && WORLD->area_index != 0x14 && (WORLD->area == NULL || (WORLD->area->flags & 4) == 0)) {
                    DropTorpedoPickups(target->player.torpedo, target->player.torpedo->count);
                }
                if (kill_rider != 0 && target->player.takeover_source != NULL) {
                    KillParts(target->player.takeover_source, -1, target->player.takeover_source->id == 0x3b ? 0x3c : -1, 1, 0.0f);
                    KillGameObject(target->player.takeover_source, 2);
                }
                KillParts(target, -1, target->id == 0x3b ? 0x3c : -1, 1, 0.0f);
                KillGameObject(target, 2);
                if (victim->player_controlled) {
                    GameCam_Judder(GameCam, 0.2f, 0, NULL);
                }
                if (attacker != NULL && attacker->player_controlled && (target->flags_1f8 & 1) != 0 &&
                    (target->character_data->model_flags & 0x80000) == 0 && (flags & 4) != 0) {
                    AdaptiveDifficultyChange(&adaptivedifficulty, CombatNpcKillDifficultyAmount);
                } else if (target->player_controlled && (flags & 2) != 0) {
                    AdaptiveDifficultyChange(&adaptivedifficulty, CombatPlayerDeathDifficultyAmount);
                }
                result = 2;
            } else {
                if (victim->player_controlled) {
                    TakeHitRumble(target, 0.666f);
                }
                target->current_hp = health;
                if (damage != 0) {
                    if (AIScriptSetBaseScriptStateByName(&target->ai_packet.processor, "LostHitPoints") != 0) {
                        AIScriptProcess(WORLD->ai_sys, (APIOBJECT *)target, &target->ai_packet, &target->ai_packet.processor, FRAMETIME);
                    }
                    target->vehicle_hit_timer = 0.4f;
                    if (target->id == 0x80) {
                        SnakeBeenHit(target);
                    }
                }
                result = 1;
                PlayerTakeHit(target);
                if (target->player_index != -1 && damage > 0) {
                    target->player.saved_hitpoints -= damage;
                    if (target->player.saved_hitpoints < 1) {
                        target->player.saved_hitpoints = 1;
                    }
                    if ((target->character_data->model_flags & 0x20) != 0 && target->origin_joint_ready != 0) {
                        index = target->player.saved_hitpoints - 1;
                        if (index > 2) {
                            index = 2;
                        }
                        index = damage_joints[2 - index];
                        if (target->character_model->points_of_interest[index] != NULL) {
                            AddGameDebris(WORLD->game_debris_sys, 0x6e, (NUVEC *)&target->player.locator_matrices[index]._30);
                        }
                    }
                }
                if (target->id == 0x3b && target->current_hp == 1) {
                    KillParts(target, 0x3c, -1, 1, 0.0f);
                }
            }
        done:
            if (no_hurt == 0 && result != 2) {
                if (target->character_data->game_character->sfx_hurt != -1) {
                    PlaySfxById(target->character_data->game_character->sfx_hurt, &target->collision_position);
                }
                if (target->id == 0xb && ExtrasCheats[5].on != 0) {
                    PlaySfx("C3_Death", &target->collision_position);
                }
            }
            if (!(target->spawn_protection_timer > 0.0f) && (target->flags_ef0 & 0x80000) == 0 &&
                (target->id == 0x82 || target->id == 0x9f)) {
                ReleaseTakeOver(target);
            }
        }
    } else if ((target->flags_ef0 & 0x200) != 0) {
        PlayerTakeHit(target);
    }
    return result;
}

void DamageGameObject(GAMEOBJECT *attacker, GAMEOBJECT *target, int kind) {
    int damage;
    int shield_damage;
    unsigned char flags;
    if (kind == 0 && ExtrasCheats[9].on != 0) {
        attacker->player.sabre_damage *= 2;
    }
    damage = kind == 0 && !target->unknown_dcc_24 ? attacker->player.sabre_damage : 1;
    shield_damage = kind == 0 ? attacker->player.sabre_damage : 1;
    NewRumble(attacker->player.pad->bound_pad, 0.75f);
    if ((target->flags_1fc_word & 1) == 0 || (target->flags_1fc_word & 0x1000) == 0 || target->dead != 0) {
        return;
    }
    NewRumble(target->player.pad->bound_pad, 0.75f);
    if (kind == 0 &&
        (target->player.character_context == 0xc || target->player.character_context == 0x19 || target->player.character_context == 0xe ||
         target->player.character_context == 0xd) &&
        abs(RotDiff(attacker->movement_facing_angle, target->movement_facing_angle)) > 0x4000 &&
        !(attacker->player.character_context == 5 && attacker->player.combo_branch == 7)) {
        if (target->player.character_context == 0x19) {
            NewBlockAction(target);
        }
        return;
    }
    if (target->player.shield_scale == 1.0f) {
        ObjHitShield(attacker, target,
                     kind == 0
                         ? (attacker->player.character_context == 5 && attacker->player.combo_branch == 7 ? target->player.shield_hitpoints
                                                                                                          : shield_damage)
                         : 0);
        return;
    }
    flags = ObjHitObj_Flags(attacker) | 0x40;
    if (kind == 3) {
        PlaySfx("wpn_punch", &target->collision_position);
        objhitobj_noimpactsfx = 1;
    }
    if (ObjHitObj(attacker, target, damage, flags) == 2) {
        KillRumble(attacker);
    }
}

void SpawnCreatureFromCrate(GAMEOBJECT *object, float height, float delay) {
    NUVEC velocity = {0.0f, 0.0f, 0.0f};
    NUMTX matrix;
    ADDPART params;
    PART *part;
    if (NuSpecialExistsFn(&WORLD->level_objects[0x206].special)) {
        NuMtxSetTranslation(&matrix, &object->collision_position);
        matrix._31 += height;
        params = Default_ADDPART;
        params.mtx = &matrix;
        params.mom = &velocity;
        params.radius = 0.1f;
        params.collide_radius = 0.1f;
        params.hspecial = &WORLD->level_objects[0x206].special;
        params.flags = 0x313;
        params.owner = object;
        params.owner_flags = ObjHitObj_Flags(object);
        params.DrawFn = CreatureCrate_DrawFn;
        params.MoveFn = CreatureCrate_MoveFn;
        params.StopFn = CreatureCrate_Stop;
        params.frametime = FRAMETIME;
        params.gravity = -2.0f;
        part = AddPart(&params);
        if (part != NULL) {
            if (delay > 0.0f) {
                part->general_float = delay;
            } else {
                part->MoveFn = NULL;
                part->DrawFn = NULL;
                part->general_float = 0.0f;
            }
            object->ai_packet.state = 3;
            object->flags_1fc_word &= ~0x1000;
        }
    }
}
