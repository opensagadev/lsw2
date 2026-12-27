// from saga-pc src/legogame/game_obj.cpp and src/legoapi/gameobjects.cpp
#include "legoapi/gameobject.h"
#include "legoapi/world.h"
#include "legoapi/areas.h"
#include "legoapi/edsplines.h"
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
#include "legoapi/zipups.h"
#include "legogame/creature.h"
#include "legogame/game.h"
#include "legogame/game_obj.h"
#include "legogame/gameai.h"
#include "legogame/gamecam.h"
#include "legogame/motion.h"
#include "legogame/move.h"
#include "legogame/players.h"
#include "legogame/torpedo.h"

#include <string.h>

extern "C" {
#include "gameapi/gamelib/audio.h"
#include "gameapi/gamelib/NewTerrain.h"
#include "gameapi/rtl/rtl.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nurand.h"
}

float g_unk00645788 = 0.0f;
float g_unk0064578c = 0.0f;
int g_unk00645790 = 0;
float g_unk00645794 = 0.1f;
float g_unk00645798 = 1.0f;
NUVEC g_unk0064579c = {0.0f, 0.0f, 0.0f};

/* A speeder bike that flies on after its rider was killed. */
typedef struct BIKEPART {
    SPLINEPOS position; /* 0x00 */
    unsigned int unknown_20;
    GAMEOBJECT *rider;    /* 0x24 */
    NUVEC rider_position; /* 0x28 */
} BIKEPART;

BIKEPART KillPartsBikes[4];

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
    AIAREA *area;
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
            area = &WORLD->ai_sys->areas[i];
            if ((((u64)1 << object->object_id) & area->checks) != 0) {
                CheckAIArea(area);
            }
        }
    }
    APIObjectDestroy(WORLD->object_sys, object);
    CountGameObjects();
}

void GameObjectDimensions(GAMEOBJECT *object) {
    PLAYERCHARACTERCONFIG *config;
    if (object->use_model_origin > 0 && object->player.shield_scale == 1.0f) {
        config = object->character_data->game_character;
        if (config->shield_locator != -1 && object->character_model->points_of_interest[config->shield_locator] != NULL &&
            object->origin_joint_ready != 0) {
            object->bounds_radius = object->bounds_half_height = config->unknown_058 * object->collision_scale;
            return;
        }
    }
    object->bounds_radius = object->collision_radius;
    object->bounds_half_height = object->collision_half_height;
    if (object->id == 0x2a && object->player.character_context == 0x18 && object->player.context_animation == 0x43) {
        object->bounds_radius = object->collision_radius * 2.0f;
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
    int secondary;
    int movement;
    int tertiary;
    if (g_unk0066b91c == 0 || Player[player]->id != 0x19 || Player[player]->player.takeover_source == NULL ||
        Player[player]->player_index == -1) {
        ReleaseTakeOver(Player[player]);
    }
    object = Player[player];
    movement = object->player.movement_lean_angle;
    tertiary = object->player.tertiary_lean_angle;
    secondary = object->player.secondary_lean_angle;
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
    unsigned int flattened_mask = 0;
    unsigned int hover_mask = 0;
    unsigned int no_hover_mask = 0;
    unsigned int player_mask = 0;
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
    unsigned int bit;
    int controlled;
    int i;
    int j;
    if (WORLD->area_index != -1 && (AData[WORLD->area_index].flags & 0x20) != 0) {
        return;
    }
    for (i = 0; i < HIGHGAMEOBJECT; i++) {
        object = &Obj[i];
        if ((object->flags_1fc_word & 1) != 0) {
            bit = (unsigned int)((u64)1 << object->object_id);
            if (object->player_index != -1) {
                player_slot_mask |= bit;
            }
            config = object->character_data->game_character;
            if (config->hover_height > 0.0f) {
                hover_mask |= bit;
            } else {
                no_hover_mask |= bit;
            }
            controlled = object->player_controlled;
            if ((controlled || (WORLD->level_idx == 0x4e && object->id == 7)) && (config->flags & 0x40) == 0) {
                player_mask |= bit;
            }
            if (object->player.character_context == 0x3f && !controlled) {
                flattened_mask |= bit;
            }
            if (WORLD->level_idx == 0x8c && disable_narrow_socks == 0 && object->id == 0x19 && object->player_index != -1) {
                narrow_mask |= bit;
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
    int raw_surface;
    int surface;
    if (floor_height != 2000000.0f) {
        surface = raw_surface = ShadowInfo();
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
            FindAnglesZX(&EShadNorm, NULL, NULL);
            object->tilt_target_pitch = temp_zrot;
            object->tilt_target_roll = temp_xrot;
        }
    } else {
        object->ground_layer = -1;
        object->tilt_target_pitch = 0;
        object->tilt_target_roll = 0;
    }
    object->roof_height = TerrainShadowHeight;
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
                return;
            }
            if (surface == 2 || object->surface_normal.y > g_unk038a7460) {
                object->pitch_angle = z;
                object->roll_angle = x;
                return;
            }
        }
        object->pitch_angle = object->roll_angle = 0;
    } else if (mode == 2) {
        if (object->shadow_pitch != object->surface_pitch) {
            object->shadow_pitch = SeekRot(object->shadow_pitch, z, 8.0f);
        }
        if (object->shadow_roll != object->surface_roll) {
            object->shadow_roll = SeekRot(object->shadow_roll, x, 8.0f);
        }
        if (object->movement_mode == 2) {
            if (sliding) {
                z = object->tilt_target_pitch;
                x = object->tilt_target_roll;
            } else if (surface != 2 && !(surface != 0 && object->surface_normal.y > g_unk038a7460)) {
                z = x = 0;
            }
            if (object->id == 0xa0 && VehicleArea == 0) {
                rate = 3.0f;
            } else {
                rate = 8.0f;
            }
            if (object->pitch_angle != z) {
                object->pitch_angle = SeekRot(object->pitch_angle, z, rate);
            }
            if (object->roll_angle != x) {
                object->roll_angle = SeekRot(object->roll_angle, x, rate);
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
            object->collision_position.y = (object->character_top + object->character_bottom) * object->origin_scale * 0.5f +
                                           FRAMETIME * object->previous_velocity.y + object->player.locator_matrices[locator]._31;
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
               (locator = object->character_data->game_character->shield_locator) != -1 &&
               object->character_model->points_of_interest[locator] != NULL && object->origin_joint_ready != 0) {
        object->collision_position = *(NUVEC *)&object->player.locator_matrices[locator]._30;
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
    object->collision_max.y = object->bounds_half_height + object->collision_position.y;
    object->upper_position.x = FRAMETIME * object->previous_velocity.x + object->position.x;
    object->upper_position.y = object->collision_max.y;
    object->upper_position.z = FRAMETIME * object->previous_velocity.z + object->position.z;
    object->lower_position.x = FRAMETIME * object->previous_velocity.x + object->position.x;
    object->lower_position.y = object->collision_min.y;
    object->lower_position.z = FRAMETIME * object->previous_velocity.z + object->position.z;
    object->collision_origin.x = FRAMETIME * object->previous_velocity.x + object->position.x;
    object->collision_origin.y =
        object->character_bottom * object->origin_scale + object->position.y + FRAMETIME * object->previous_velocity.y;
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
    GAMEOBJECT *nearest = NULL;
    float nearest_distance = 100000000.0f;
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
    float choice = NuFloatRand(&GAMERAND) * 100 + 1;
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
    rotation = (int)(g_unk00645790 * FRAMETIME);
    part->zrot = rotation;
    rotation =
        (int)((1.0f - (NU_SIN_LUT((int)(g_unk00645798 * GameTimer.time_elapsed_mod_seconds * 32768.0f + 16384.0f)) + 1.0f) * 0.5f + 1.0f) *
              rotation);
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
            params->KillFn = (PartFn_Kill *)TiePart_Impact;
            params->ImpactFn = TiePart_Impact;
            params->lifeleft = 2.0f;
            params->mom = &spin;
            PlaySfx("Tie_Spins", &object->collision_position);
            break;
        default:
            params->flags = 0x91;
            params->KillFn = (PartFn_Kill *)TiePart_Impact;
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
        float tilt;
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
        tilt_angle = (u16)(((int)(-((1.0f - (NU_COS_LUT_F(time * 32768.0f) + 1.0f) * 0.5f) * 5461.0f))));
        tilt = NU_COS_LUT_F(time * 32768.0f);
        tilt_magnitude = NuFabs(tilt);
        spin = (u16)(((int)((NU_COS_LUT_F(time * 16384.0f + 32768.0f) + 1.0f) * 196608.0f)));
        part->xrot = SeekRot(part->xrot, tilt_angle - pitch, 10.0f);
        part->yrot = SeekRot(part->yrot, yaw + ((int)(2730.0f - (1.0f - tilt_magnitude) * 5461.0f)), 10.0f);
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

        previous_position = *(NUVEC *)&part->mtx._30;
        tilt = NuFabs(NU_COS_LUT_F(time * 32768.0f));
        spin = (u16)(((int)((NU_COS_LUT_F(time * 16384.0f + 32768.0f) + 1.0f) * 196608.0f)));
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
        bike->rider->pitch_angle += (int)(NuFloatRand(&GAMERAND) * 2730.0f);
        bike->rider->movement_angle += (int)(NuFloatRand(&GAMERAND) * 2730.0f);
        bike->rider->roll_angle += (int)(NuFloatRand(&GAMERAND) * 2730.0f);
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
