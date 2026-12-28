// from saga-pc src/legogame/game_deb.cpp
#include "legogame/game_deb.h"

#include <stdio.h>
#include <string.h>

#include "legoapi/areas.h"
#include "legoapi/audio.h"
#include "legoapi/cheats.h"
#include "legoapi/cutscenes.h"
#include "legoapi/explosions.h"
#include "legoapi/fx.h"
#include "legoapi/gamepads.h"
#include "legoapi/levels.h"
#include "legoapi/surfaces.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legogame/creature.h"
#include "legogame/game.h"
#include "legogame/game_obj.h"
#include "legogame/gamecam.h"
#include "legogame/move.h"
#include "legogame/players.h"

extern "C" {
#include "gameapi/effects/objects/part.h"
#include "legoapi/ripples.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gamelib/edptl.h"
#include "gameapi/rtl/rtl.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"

    extern int Done_FirstTag;
    extern int Done_AnyTag;
    extern NUVEC g_unk038985b0;
    int DebrisPreCheckCollisions(NUVEC *position, float radius);
    int DebrisCollisionCheckScaleY(NUVEC *position, float radius, float y_scale);
    int DebrisTorusCollisionCheckScaleY(NUVEC *position, float radius, float y_scale);
    int DebrisFindAllOfType(int effect_index, NUVEC *positions, int *handles, int capacity, int skip, int active_only);
    void DebrisSetRenderGroup(int group);
    void edanimStartPage(int page);
    void edanimStopPage(int page);
    void NuBurnoutRender(int paused, float threshold, float intensity, float flare);
}

#define STREAK_COUNT 32
#define STREAK_NODE_COUNT 128

/* The names of the effects that AddGameDebris takes by number. */
int g_unk00644eb0 = -1; /* the page of the permanent effects */
int g_unk00644eb4 = -1;
int FalconDebKey[2] = {-1, -1};
char *debris_name[400] = {
    "SABER_RED",     "SABER_GREEN",   "SABER_BLUE",   "SABER_PURPLE",  "EXPLD_1A",     "JS_THRUST",      "S1_THRUST",   "COIN_BLUE",
    "COIN_GOLD",     "COIN_SILVER",   "R2D2THRUSTER", "SPLASH",        "RIPPLE",       "HEART",          "HEART_BIG",   "EXPLOSION",
    "MINI_01",       "MINI_02",       "MINI_03",      "TER_SPARK",     "TER_SPARK2",   "EXPOL_02",       "SPEEDERDUST", "POD_DUST",
    "CAVE_DUST",     "JANGOTHRUSTER", "EXPLO_DROID",  "EXPLO_NAB",     "NAB_SMOKE",    "NAB_BOOST",      "MIKESMOKE",   "EXPLO_05",
    "EXPLO_06",      "EXPLO_07",      "EXPLO_11",     "MIKESTALL",     "TRAINING_01",  "TAG_BLUE",       "TAG_GREEN",   "ZIP_TARGET",
    "DOOKU_BALL",    "WALKER_01",     "WALKER_02",    "ENG_BLOW",      "DogImpact",    "DogEngine",      "DogSmoke",    "DogTrail",
    "YODA_HOVER_01", "K_Bolt",        "DUK_P2",       "PodHaze",       "PodDust10",    "rock_pop1",      "BlueTrail",   "LavaDie",
    "ComboRed",      "ComboGreen",    "ComboBlue",    "ComboPurple",   "BeamHit",      "REPAIR",         "SABER_RED1",  "SABER_GREEN1",
    "SABER_BLUE1",   "SABER_PURPLE1", "XWING_1",      "MOUSE_POP",     "PHOTON",       "PHOTON_EXPLO",   "THERMO_POP1", "THERMO_POP2",
    "THERMO_POP4",   "BUILD_IT1",     "BUILD_IT2",    "BUILD_IT3",     "BUILD_IT4",    "BUILD_IT5",      "BUILD_IT6",   "DRAG_POP_1",
    "DRAG_POP_2",    "DRAG_POP_4",    "GenoGun",      "SNOW_SPEEDER1", "LEVER_SPARK",  "ZAPPER_1",       "V_BOLT_RED",  "V_BOLT_GREEN",
    "CHAR_SMOKE1",   "CHAR_SMOKE2",   "POWER_P_1",    "POWER_P_2",     "POWER_P_3",    "TIE_HIT1",       "BRICK_01",    "BRICK_02",
    "BRICK_03",      "BUMP_01",       "BUMP_02",      "LAND_S_DUST1",  "LAND_S_DUST2", "LAND_S_THRUST",  "LAND_S_HAZE", "EXPLO_06",
    "EXPLO_06b",     "BUMP_03",       "FORCE_BLUE",   "FORCE_RED",     "SCAN3",        "REPULSOR",       "WEE_POP",     "EXIT_FIRE_1",
    "EXIT_FIRE_2",   "EWOK_POP1",     "EXPLO_02",     "ATAT_POP_1",    "ATAT_POP_2",   "ATAT_POP_3",     "FIRE_1",      "RAIN_1",
    "CHAR_BUBBLE",   "CHAR_GHOST",    "DEATH_1",      "DEATH_2",       "BOULDER_2",    "DISH_1",         "DISH_2",      "SNOW_POP_1",
    "SNOW_POP_2",    "TREE_POP_1",    "TREE_POP_4",   "SPEEDER_HIT",   "FALCONGLOW",   "FALCONTHRUSTER", "SPEED_SPARK"};
char *partdebris_name[64] = {"TRAINING_P", "PART_MOUSE",   "THERMO_PART", "DRAG_PART_1", "SMALL_PART_2",
                             "RAT_PART",   "BOULDER_PART", "POPCORN",     "PART_THROW"};

static float RipplePerturbation = 0.15f; /* how far from the middle the ripples of a character start */
static float RippleRandomRadius = 0.15f;
static float ForceFieldRippleRate = 100.0f;
static float RippleSfxCooldown = 0.5f;
float StreakAlphaScale = 2.0f;

STREAK_NODE StreakNodes[STREAK_NODE_COUNT];
STREAK_NODE *StreakNodesUsed;
static STREAK_NODE *streaks_free;
static STREAK_HEADER *streakhdrs_free;
static STREAK_HEADER *streakhdrs_used;
STREAK_HEADER StreakHeaders[STREAK_COUNT];
RIPPLE_SET *RippleSet;

NUMTL *streakmtl_ref;
TAG_TRANSFER TagTransfers[2];
NUMTL *streakmtl;

void LoadParticleFile(WORLDINFO *world) {
    char path[0x100];

    world->page_pp = -1;
    sprintf(path, "%s.ptl", world->config_file);
    if (NuFileExists(path)) {
        world->page_pp = edppLoadPage(path, 1, world->current_gscn);
    }
    world->game_debris_sys = InitGameDebris(&world->giz_buffer, &world->buffer_end, 400, 135, debris_name, world->page_pp);
}

int FindPartDebris(PARTDEBRISSYS *system, char *name) {
    int i;

    if (system != NULL) {
        for (i = system->named_count; i < system->capacity; i++) {
            if (NuStrICmp(name, system->entries[i].name) == 0) {
                return system->entries[i].id;
            }
        }
    }
    return -1;
}

PARTDEBRISSYS *InitPartDebris(VARIPTR *buffer, VARIPTR *end, int capacity, int named_count, char **names, int page) {
    PARTDEBRISSYS *system;
    int i;
    int type;

    system = (PARTDEBRISSYS *)((buffer->intaddr + 15) & ~15);
    buffer->intaddr = ((buffer->intaddr + 15) & ~15) + sizeof(PARTDEBRISSYS);
    if (system != NULL) {
        memset(system, 0, sizeof(PARTDEBRISSYS));
        system->capacity = capacity;
        system->named_count = named_count;
        system->entries = (PARTDEBRISENTRY *)((buffer->intaddr + 15) & ~15);
        buffer->intaddr = ((buffer->intaddr + 15) & ~15) + capacity * sizeof(PARTDEBRISENTRY);
        if (system->entries != NULL) {
            memset(system->entries, -1, capacity * sizeof(PARTDEBRISENTRY));
            for (i = 0; i < system->named_count; i++) {
                NuStrCpy(system->entries[i].name, names[i]);
                system->entries[i].id = -1;
                system->entries[i].id = PARTLookupTypePageOnly(system->entries[i].name, page);
            }
            for (type = 0; i < system->capacity && type < MAX_PART_TYPES; type++) {
                system->entries[i].id = -1;
                if (part_types[type].objectcount > 0) {
                    NuStrCpy(system->entries[i].name, part_types[type].id);
                    system->entries[i].id = PARTLookupTypePageOnly(system->entries[i].name, page);
                    i++;
                }
            }
            for (; i < system->capacity; i++) {
                system->entries[i].id = -1;
            }
            return system;
        }
    }
    return NULL;
}

void AddPartDebris(PARTDEBRISSYS *system, int type, NUVEC *position) {
    if (system != NULL && type >= 0 && type < 9 && system->entries[type].id != -1) {
        AddFiniteShotPART(system->entries[type].id, position, 1);
    }
}

void StartDebris(void) {
    if (WORLD->page_pp != -1) {
        edppStartPage(WORLD->page_pp);
    }
    if (WORLD->page_part != -1) {
        edpartStartPage((unsigned char)WORLD->page_part);
    }
    DebrisSetRenderGroup(1);
    if (WORLD->page_anim >= 0) {
        edanimStartPage(WORLD->page_anim);
    }
}

void StopDebris(void) {
    if (WORLD->page_anim != -1) {
        edanimStopPage(WORLD->page_anim);
    }
    if (WORLD->page_part != -1) {
        edpartStopPage(WORLD->page_part);
    }
    if (WORLD->page_pp != -1) {
        edppStopPage((unsigned char)WORLD->page_pp);
    }
    if (g_unk00644eb4 != -1) {
        edppStopPage(g_unk00644eb4);
    }
    if (g_unk00644eb0 != -1) {
        edppStopPage(g_unk00644eb0);
    }
    DebFreeAllCreatedEffects();
}

void DebrisKillPlayers(void) {
    int i;
    GAMEOBJECT *object;

    DebrisPreCheckCollisions(&GameCam->position, 50.0f);
    for (i = 0; i < 8; i++) {
        object = Player[i];
        if (object != NULL && !object->dead && object->vehicle_hit_timer <= 0.0f && !(object->spawn_protection_timer > 0.0f) &&
            !(object->flags_ef0 & 0x80000) && !CannotKill(object) && !ExtrasCheats[11].on &&
            !(object->character_data->game_character->flags & 0x8000)) {
            if (DebrisCollisionCheckScaleY(&object->collision_position, object->collision_radius, object->collision_y_scale) != -1) {
                ObjHitObj(NULL, object, 1, 0);
            }
            if (DebrisTorusCollisionCheckScaleY(&object->collision_position, object->collision_radius, object->collision_y_scale) != -1) {
                ObjHitObj(NULL, object, 1, 0);
            }
        }
    }
}

void AddSurfaceDebris(GAMEOBJECT *object) {
    int effect;
    int count;
    float speed;
    float run_speed;
    float rate;
    float minimum;
    float height;
    float scale;
    double fraction;
    WORLDINFO *world;
    float dx;
    float dy;
    float dz;
    NUVEC current;
    NUVEC previous;
    NUVEC position;

    if (object->player.character_context == 0x2c) {
        return;
    }
    if (object->ground_layer != -1 && g_unk00645730[object->ground_layer].flags & 1) {
        return;
    }
    if (object->floor_height == 2000000.0f) {
        return;
    }
    world = WORLD;
    scale = 1.0f;
    height = 0.0f;
    if (object->id == 0xa) {
        effect = 0x63;
        speed = object->horizontal_velocity_magnitude;
        run_speed = object->character_data->game_character->run_speed;
        rate = 20.0f;
        minimum = 0.0f;
    } else if (world->area_index == 9) {
        effect = 0x53;
        speed = object->horizontal_velocity_magnitude;
        run_speed = object->character_data->game_character->run_speed;
        rate = 100.0f;
        minimum = 10.0f;
        height = 3.0f;
    } else {
        return;
    }
    if (world->game_debris_sys->entries[effect].effect == -1 || run_speed <= 0.0f) {
        return;
    }
    if (height > 0.0f) {
        scale = 1.0f - (object->collision_min.y - object->floor_height) * (1.0f / height);
        if (scale <= 0.0f) {
            return;
        }
        if (scale > 1.0f) {
            scale = 1.0f;
        }
    }
    speed = rate * (speed / run_speed);
    if (speed < minimum) {
        speed = minimum;
    }
    speed *= scale;
    current.x = object->position.x;
    current.y = object->floor_height;
    current.z = object->position.z;
    if (object->previous_floor_height != 2000000.0f) {
        previous.x = object->start_position.x;
        previous.y = object->previous_floor_height;
        previous.z = object->start_position.z;
    } else {
        previous = current;
    }
    count = ParticlesPerSecond(speed, FRAMETIME);
    if (count > 0) {
        dx = current.x - previous.x;
        dy = current.y - previous.y;
        dz = current.z - previous.z;
        for (; count; count--) {
            float random = qrand();
            fraction = random * (1.0f / 65535.0f);
            position.x = dx * fraction + previous.x;
            position.y = dy * fraction + previous.y;
            position.z = dz * fraction + previous.z;
            AddVariableShotDebrisEffect(WORLD->game_debris_sys->entries[effect].effect, &position, 1, 0, 0);
        }
    }
}

/* Unlinks a node from its streak and puts it back on the free list. */
static void streakFree(STREAK_HEADER *header, STREAK_NODE *node) {
    if (node->prev != NULL) {
        node->prev->next = node->next;
    } else {
        header->nodes = node->next;
    }
    if (node->next != NULL) {
        node->next->prev = node->prev;
    }
    node->next = streaks_free;
    streaks_free = node;
}

static void streakhdrFree(STREAK_HEADER *header) {
    if (header->prev != NULL) {
        header->prev->next = header->next;
    } else {
        streakhdrs_used = header->next;
    }
    if (header->next != NULL) {
        header->next->prev = header->prev;
    }
    header->next = streakhdrs_free;
    streakhdrs_free = header;
}

static STREAK_HEADER *streakhdrAlloc(void) {
    STREAK_HEADER *header;

    header = streakhdrs_free;
    if (header != NULL) {
        streakhdrs_free = header->next;
        header->next = streakhdrs_used;
        if (streakhdrs_used != NULL) {
            streakhdrs_used->prev = header;
        }
        header->prev = NULL;
        streakhdrs_used = header;
        header->nodes = NULL;
    }
    return header;
}

static STREAK_NODE *streakAlloc(STREAK_HEADER *header) {
    STREAK_NODE *node;
    STREAK_NODE *first;

    node = streaks_free;
    if (node != NULL) {
        streaks_free = node->next;
        first = header->nodes;
        node->next = first;
        if (first != NULL) {
            first->prev = node;
        }
        node->prev = NULL;
        header->nodes = node;
    }
    return node;
}

/* A point of the curve between two points that leaves them along their tangents. */
void CalculateBezierPoint(NUVEC *result, NUVEC *start, NUVEC *end, NUVEC *start_tangent, NUVEC *end_tangent, int negate_start,
                          int negate_end, float amount) {
    NUVEC negative_start;
    NUVEC negative_end;
    NUVEC control_a;
    NUVEC control_b;
    float inverse;
    float start_weight;
    float end_weight;
    float control_a_weight;
    float control_b_weight;

    if (negate_start) {
        NuVecScale(&negative_start, start_tangent, -1.0f);
        start_tangent = &negative_start;
    }
    if (negate_end) {
        NuVecScale(&negative_end, end_tangent, -1.0f);
        end_tangent = &negative_end;
    }
    NuVecAdd(&control_a, start, start_tangent);
    NuVecAdd(&control_b, end, end_tangent);
    inverse = 1.0f - amount;
    start_weight = inverse * inverse * inverse;
    end_weight = amount * amount * amount;
    control_a_weight = inverse * inverse * amount * 3.0f;
    control_b_weight = inverse * amount * amount * 3.0f;
    result->x = (start->x * start_weight) + (end->x * end_weight) + (control_a.x * control_a_weight) + (control_b.x * control_b_weight);
    result->y = (end->y * end_weight) + (start->y * start_weight) + (control_a.y * control_a_weight) + (control_b.y * control_b_weight);
    result->z = (end->z * end_weight) + (start->z * start_weight) + (control_a.z * control_a_weight) + (control_b.z * control_b_weight);
}

extern "C" void AddStreakPoints(NUVEC *points, float duration, unsigned int colour, void **handle, int mode, GAMEOBJECT *owner) {
    NUVEC incoming;
    NUVEC outgoing;
    NUVEC edge_a;
    NUVEC edge_b;
    STREAK_HEADER *header;
    float count;
    int i;

    header = (STREAK_HEADER *)*handle;
    if (header == NULL) {
        header = streakhdrAlloc();
        if (header == NULL) {
            return;
        }
        header->owner_slot = handle;
        *handle = header;
        header->colour = colour;
        header->mode = mode;
        header->owner = owner;
    }
    header->has_new_node = 1;
    streakAlloc(header);
    if (header->nodes == NULL) {
        return;
    }
    header->nodes->position = points[0];
    header->nodes->previous_position = points[1];
    header->nodes->remaining_time = duration;
    if (header->nodes->next == NULL) {
        return;
    }
    NuVecSub(&header->nodes->start_tangent, &header->nodes->next->position, &header->nodes->position);
    NuVecSub(&header->nodes->end_tangent, &header->nodes->next->previous_position, &header->nodes->previous_position);
    NuVecScale(&header->nodes->start_tangent, &header->nodes->start_tangent, 1.0f / 3.0f);
    NuVecScale(&header->nodes->end_tangent, &header->nodes->end_tangent, 1.0f / 3.0f);
    if (header->nodes->next->next != NULL) {
        NUVEC *middle = &header->nodes->next->position;
        NUVEC *last = &header->nodes->next->next->position;
        NuVecSub(&incoming, middle, &header->nodes->position);
        NuVecSub(&outgoing, last, middle);
        NuVecAddScale(&header->nodes->next->start_tangent, &incoming, &outgoing, 0.5f);
        middle = &header->nodes->next->previous_position;
        last = &header->nodes->next->next->previous_position;
        NuVecSub(&incoming, middle, &header->nodes->previous_position);
        NuVecSub(&outgoing, last, middle);
        NuVecAddScale(&header->nodes->next->end_tangent, &incoming, &outgoing, 0.5f);
        NuVecScale(&header->nodes->next->start_tangent, &header->nodes->next->start_tangent, 1.0f / 3.0f);
        NuVecScale(&header->nodes->next->end_tangent, &header->nodes->next->end_tangent, 1.0f / 3.0f);
        for (i = 1; i < header->nodes->next->next->segment_count; i++) {
            CalculateBezierPoint(&header->nodes->next->next->positions[i - 1], &header->nodes->next->position,
                                 &header->nodes->next->next->position, &header->nodes->next->start_tangent,
                                 &header->nodes->next->next->start_tangent, 0, 1,
                                 (float)i * (1.0f / header->nodes->next->next->segment_count));
            CalculateBezierPoint(&header->nodes->next->next->tangents[i - 1], &header->nodes->next->previous_position,
                                 &header->nodes->next->next->previous_position, &header->nodes->next->end_tangent,
                                 &header->nodes->next->next->end_tangent, 0, 1,
                                 (float)i * (1.0f / header->nodes->next->next->segment_count));
        }
    } else {
        NuVecSub(&header->nodes->next->start_tangent, &header->nodes->next->position, &header->nodes->position);
        NuVecSub(&header->nodes->next->end_tangent, &header->nodes->next->previous_position, &header->nodes->previous_position);
        NuVecScale(&header->nodes->next->start_tangent, &header->nodes->next->start_tangent, 1.0f / 3.0f);
        NuVecScale(&header->nodes->next->end_tangent, &header->nodes->next->end_tangent, 1.0f / 3.0f);
    }
    NuVecSub(&edge_a, &header->nodes->previous_position, &header->nodes->position);
    NuVecSub(&edge_b, &header->nodes->next->previous_position, &header->nodes->next->position);
    NuVecNorm(&edge_a, &edge_a);
    NuVecNorm(&edge_b, &edge_b);
    count = FRAMETIME * 60.0f;
    count += count;
    header->nodes->next->segment_count = (int)(count < 8.0f ? count : 8.0f);
    for (i = 1; i < header->nodes->next->segment_count; i++) {
        CalculateBezierPoint(&header->nodes->next->positions[i - 1], &header->nodes->position, &header->nodes->next->position,
                             &header->nodes->start_tangent, &header->nodes->next->start_tangent, 0, 1,
                             (float)i * (1.0f / header->nodes->next->segment_count));
        CalculateBezierPoint(&header->nodes->next->tangents[i - 1], &header->nodes->previous_position,
                             &header->nodes->next->previous_position, &header->nodes->end_tangent, &header->nodes->next->end_tangent, 0, 1,
                             (float)i * (1.0f / header->nodes->next->segment_count));
    }
}

extern "C" void UpdateStreaks(float elapsed) {
    STREAK_HEADER *header;
    STREAK_HEADER *next;
    STREAK_NODE *node;

    if (elapsed == 0.0f) {
        return;
    }
    for (header = streakhdrs_used; header != NULL; header = next) {
        next = header->next;
        if (!header->has_new_node && header->owner_slot != NULL && *header->owner_slot == header) {
            *header->owner_slot = NULL;
            header->owner_slot = NULL;
        }
        header->has_new_node = 0;
        for (node = header->nodes; node != NULL; node = node->next) {
            node->remaining_time -= elapsed;
            if (node->remaining_time <= 0.0f && node->next == NULL) {
                streakFree(header, node);
                break;
            }
        }
        if (header->nodes == NULL) {
            streakhdrFree(header);
        }
    }
}

#define STREAK_MAX(a, b) ((a) > (b) ? (a) : (b))
#define STREAK_MIN(a, b) ((a) < (b) ? (a) : (b))

extern "C" void DrawStreaks(void) {
    NUVTX_TC1 vertices[256];
    STREAK_HEADER *header;
    STREAK_NODE *node;
    unsigned int colour;
    int count;

    for (header = streakhdrs_used; header != NULL; header = header->next) {
        count = 0;
        for (node = header->nodes; node != NULL; node = node->next) {
            colour = header->colour;
            ((unsigned char *)&colour)[3] =
                (unsigned char)STREAK_MIN(255.0f, (int)(colour >> 24) * STREAK_MAX(0.0f, node->remaining_time) * StreakAlphaScale);
            vertices[count].pnt = node->position;
            vertices[count].tc[0] = 0.01f;
            vertices[count].diffuse = colour;
            vertices[count + 1].pnt = node->previous_position;
            vertices[count + 1].tc[0] = 0.99f;
            vertices[count + 1].diffuse = colour;
            count += 2;
            if (node->next != NULL) {
                for (int i = 1; i < node->next->segment_count; i++) {
                    colour = header->colour;
                    ((unsigned char *)&colour)[3] =
                        (unsigned char)STREAK_MIN(255.0f, (int)(colour >> 24) * STREAK_MAX(0.0f, node->remaining_time) * StreakAlphaScale);
                    vertices[count].pnt = node->next->positions[i - 1];
                    vertices[count].tc[0] = 0.01f;
                    vertices[count].diffuse = colour;
                    count++;
                    colour = header->colour;
                    ((unsigned char *)&colour)[3] =
                        (unsigned char)STREAK_MIN(255.0f, (int)(colour >> 24) * STREAK_MAX(0.0f, node->remaining_time) * StreakAlphaScale);
                    vertices[count].pnt = node->next->tangents[i - 1];
                    vertices[count].tc[0] = 1.01f;
                    vertices[count].diffuse = colour;
                    count++;
                }
            }
        }
        for (int i = 0; i < count; i += 2) {
            vertices[i + 1].tc[1] = vertices[i].tc[1] = (float)i / (float)count * 0.99f;
        }
        NuRndrTriStrip3dClip(vertices, count, NULL, header->mode ? streakmtl_ref : streakmtl);
    }
}

extern "C" void ResetStreaks(void) {
    while (streakhdrs_used != NULL) {
        while (streakhdrs_used->nodes != NULL) {
            streakFree(streakhdrs_used, streakhdrs_used->nodes);
        }
        streakhdrFree(streakhdrs_used);
    }
}

extern "C" void InitStreaks(VARIPTR *buffer, VARIPTR end, char *name) {
    int i;

    for (i = 0; i < STREAK_COUNT; i++) {
        StreakHeaders[i].index = i;
        StreakHeaders[i].next = &StreakHeaders[i + 1];
        StreakHeaders[i].prev = &StreakHeaders[i - 1];
    }
    StreakHeaders[i - 1].next = NULL;
    StreakHeaders[0].prev = NULL;
    streakhdrs_free = StreakHeaders;
    streakhdrs_used = NULL;
    for (i = 0; i < STREAK_NODE_COUNT; i++) {
        StreakNodes[i].next = &StreakNodes[i + 1];
        StreakNodes[i].prev = &StreakNodes[i - 1];
    }
    StreakNodes[i - 1].next = NULL;
    StreakNodes[0].prev = NULL;
    streaks_free = StreakNodes;
    StreakNodesUsed = NULL;
    streakmtl = NuMtlCreateEx(1, 15);
    streakmtl->attrib.utc = 0;
    streakmtl->attrib.vtc = 0;
    streakmtl->alpha = 1.0f;
    streakmtl->attrib.zmode = 0;
    streakmtl->attrib.alpha = 1;
    streakmtl->attrib.filter = 1;
    streakmtl->sort_pri = 500;
    streakmtl->attrib.lighting = 2;
    streakmtl->attrib.colour = 1;
    buffer->intaddr = (buffer->intaddr + 15) & ~15;
    streakmtl->fxid = 0x90;
    streakmtl->unknown_64f = 5.0f;
    streakmtl->tid = NuTexRead(name, buffer, end);
    NuMtlUpdate(streakmtl);
    streakmtl_ref = NuMtlCreate(1);
    streakmtl_ref->attrib.utc = 0;
    streakmtl_ref->attrib.vtc = 0;
    streakmtl_ref->alpha = 1.0f;
    streakmtl_ref->attrib.zmode = 0;
    streakmtl_ref->attrib.alpha = 1;
    streakmtl_ref->attrib.filter = 1;
    streakmtl_ref->attrib.lighting = 2;
    streakmtl_ref->attrib.colour = 1;
    streakmtl_ref->fxid = 0x90;
    streakmtl_ref->unknown_64f = 5.0f;
    streakmtl_ref->sort_pri = 1;
    streakmtl_ref->tid = streakmtl->tid;
    NuMtlUpdate(streakmtl_ref);
}

void AddWaterSplash(GAMEOBJECT *object, NUVEC *position) {
    AddGameDebrisXYZ(WORLD->game_debris_sys, 11, position->x, object->water_height, position->z);
    PlaySfx((char *)"FS_WaterJump", &object->collision_position);
    NewRumble(object->player.pad->bound_pad, 0.5f);
    NewBuzzFrames(object->player.pad->bound_pad, 1);
}

void AddSlamDebris(GAMEOBJECT *object) {
    NUVEC position;

    FindSlamOrigin(object, &position, NULL);
    AddExplosion(&position, 0.6f, 0.4f, object, object->player.slam_effect,
                 EXPLOSION_HITS_CHARACTERS | EXPLOSION_HITS_BLOWUPS | EXPLOSION_HITS_PARTS | EXPLOSION_AS_BOLT);
    if ((object->id == 5 || object->id == 0xde) && object->ground_layer == 1 && position.y < object->water_height) {
        AddWaterSplash(object, &position);
    }
}

extern "C" void AddFootSteps(GAMEOBJECT *object) {
    ANIMPACKET *packet;
    CHARACTERANIM_CONFIG *config;
    int extra_frames[2];
    int step;
    int in_order;
    int index;
    int i;
    float frame;
    float current;
    float previous;

    packet = &object->anim_packet;
    if (packet->blending) {
        return;
    }
    index = packet->animation_index;
    if (index == -1 || object->character_model->action_animations[index] == NULL) {
        return;
    }
    config = object->character_model->animation_configs[index];
    if (!(config->flags & 0x100)) {
        return;
    }
    previous = packet->previous_time;
    current = packet->current_time;
    if (current == previous) {
        return;
    }
    step = 0;
    in_order = 0;
    if (packet->flags & 2) {
        if (current < previous) {
            in_order = 1;
        }
    } else if (current > previous) {
        in_order = 1;
    }
    if (object->id == 0x36 && index == 0x41) {
        extra_frames[0] = 0x52;
        extra_frames[1] = 0x62;
    } else {
        extra_frames[1] = -1;
        extra_frames[0] = -1;
    }
    for (i = 0; i < 6; i++) {
        if (i >= 4 && extra_frames[i - 4] == -1) {
            continue;
        }
        if (i < 2) {
            if (object->character_data->game_character->variant == 3 || object->id == 0x84 ||
                object->character_data->game_character->variant == 0 && index == 0x54 || object->id == 2) {
            } else if (object->id == 0x3c) {
                if (index != 0 && index != 4) {
                    continue;
                }
            } else if (object->id == 0x36) {
                if (index != 0x41) {
                    continue;
                }
            } else if (object->id != 0x2a && object->id != 0x8f || index != 0) {
                continue;
            }
        }
        if (i < 4) {
            frame = config->event_frames[i];
        } else {
            frame = (float)extra_frames[i - 4];
        }
        if (frame >= 1.0f && in_order) {
            if (current >= frame) {
                if (previous > current) {
                    step = 1;
                } else if (previous < frame) {
                    step = 1;
                }
            } else if (previous > current && previous < frame) {
                step = 1;
            }
        }
    }
    if (step) {
        PlayFootStepSfx(object);
    }
}

void InitRippleMtl(char *name, NUMTL **result, VARIPTR *buffer, VARIPTR *end) {
    char path[0x40] = "stuff\\";

    if (name != NULL) {
        *result = NuMtlCreate(1);
        (*result)->attrib.utc = 0;
        (*result)->attrib.vtc = 0;
        (*result)->alpha = 1.0f;
        (*result)->attrib.zmode = 1;
        (*result)->attrib.alpha = 2;
        (*result)->attrib.filter = 1;
        (*result)->attrib.lighting = 2;
        NuStrCat(path, name);
        buffer->intaddr = (buffer->intaddr + 15) & ~15;
        NuStrCat(path, ".dds");
        (*result)->tid = NuTexCreateFromDDS(path);
        if (NuTexGetD3DTexture((*result)->tid) == NULL) {
            NuMtlDestroy(*result);
            *result = NULL;
            return;
        }
        NuMtlUpdate(*result);
    } else {
        *result = NULL;
    }
}

extern "C" void BuildRippleMtx(NUMTX *matrix, NUVEC *normal, NUVEC *position, u16 unused_x, u16 unused_y) {
    FindAnglesXY(normal, NULL, NULL);
    NuMtxSetRotationX(matrix, temp_zrot);
    NuMtxRotateY(matrix, temp_yrot);
    NuMtxTranslate(matrix, position);
}

void BurnoutApply(int paused) {
    float threshold;
    float intensity;
    float flare;

    if (CutStopInfo != NULL && CutStopInfo->flags & 0x200) {
        threshold = CutStopInfo->burnout_threshold;
        intensity = CutStopInfo->burnout_intensity;
        flare = CutStopInfo->burnout_flare;
    } else {
        edrtlCalculateBurnout(WORLD->burnset, &threshold, &intensity, &flare, &g_unk038985b0, FRAMETIME);
    }
    if (intensity > 0.0f) {
        NuBurnoutRender(paused, threshold, intensity, flare);
    }
}

void SetEffectVisiblity(char *name, int visible) {
    int handles[10];
    int effect;
    int count;
    int i;

    effect = LookupDebrisEffect(name);
    if (effect != -1) {
        count = DebrisFindAllOfType(effect, NULL, handles, 10, 0, 0);
        for (i = 0; i < count; i++) {
            if (visible) {
                DebrisStatusNormal(&handles[i]);
            } else {
                DebrisStatusAlwaysOff(&handles[i]);
            }
        }
    }
}

extern "C" void ResetTransfers(void) {
    TagTransfers[0].elapsed = 0.5f;
    TagTransfers[1].elapsed = 0.5f;
}

static void GetTransferPosition(GAMEOBJECT *object, float height_fraction, NUVEC *position) {
    float bottom;

    position->x = object->collision_position.x;
    position->z = object->collision_position.z;
    bottom = object->collision_min.y;
    position->y = (object->collision_max.y - bottom) * height_fraction + bottom;
}

extern "C" void NewTransfer(GAMEOBJECT *from, GAMEOBJECT *to) {
    int i;
    float random;

    TagTransfers[to->player_index].source = from;
    TagTransfers[to->player_index].elapsed = 0.0f;
    for (i = 0; i < 3; i++) {
        random = qrand();
        random /= 65535.0f;
        TagTransfers[to->player_index].height_fraction[i] = (random * 0.4f) + 0.4f;
        float fraction = TagTransfers[to->player_index].height_fraction[i];
        GetTransferPosition(from, fraction, &TagTransfers[to->player_index].previous[i]);
    }
    if (to->player_controlled && (WORLD->area_index != 0 || FreePlay || to->id == 7)) {
        Done_AnyTag = Done_FirstTag = 1;
    }
}

void UpdateTransfers(void) {
    TAG_TRANSFER *transfer;
    int player;
    int i;
    float blend;
    NUVEC from;
    NUVEC position;

    transfer = TagTransfers;
    for (player = 0; player < 2; player++, transfer++) {
        if (Player[player] == NULL) {
            transfer->elapsed = 0.5f;
        } else if (transfer->elapsed < 0.5f) {
            transfer->elapsed += FRAMETIME;
            if (transfer->elapsed > 0.5f) {
                transfer->elapsed = 0.5f;
            } else {
                blend = transfer->elapsed;
                blend += blend;

                for (i = 0; i < 3; i++) {
                    GetTransferPosition(transfer->source, transfer->height_fraction[i], &from);
                    GetTransferPosition(Player[player], transfer->height_fraction[i], &position);
                    if (i == 1) {
                        blend = NU_SIN_LUT_F(blend * 16384.0f);
                    } else if (i == 2) {
                        blend = 1.0f - NU_COS_LUT_F(blend * 16384.0f);
                    }
                    position.x = (position.x - from.x) * blend + from.x;
                    position.y = (position.y - from.y) * blend + from.y;
                    position.z = (position.z - from.z) * blend + from.z;
                    if (i == 1) {
                        position.y += NU_SIN_LUT_F(blend * 65536.0f) * 0.005f;
                    } else if (i == 2) {
                        position.y += NU_COS_LUT_F(blend * 32768.0f) * 0.01f;
                    }
                    AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[(player != 0) + 0x25].effect, &position, 180,
                                                      FRAMETIME, 0, 0, 0);
                    transfer->previous[i] = position;
                }
            }
        }
    }
}

void LoadPARTFile(WORLDINFO *world) {
    char path[0x100];

    world->page_part = -1;
    if (!(world->current_level->flags & 0x60)) {
        sprintf(path, "%s.par", world->config_file);
        if (NuFileExists(path) > 0) {
            world->page_part = edpartLoadPage(path, 1, world->current_gscn);
        }
        world->part_debris_sys = InitPartDebris(&world->giz_buffer, &world->buffer_end, 64, 9, partdebris_name, world->page_part);
    }
}

void AddSurfaceRipples(GAMEOBJECT *object) {
    float rate;
    float size;
    float swap_x;
    float swap_y;
    int count;
    int i;
    u16 angle;
    NUVEC position;
    NUVEC normal;
    NUVEC seed;
    NUVEC velocity;
    NUVEC offset;
    NUMTX matrix;

    if (WORLD->ripple_effects == NULL || object->dead) {
        return;
    }
    if (object->contact_count == 1) {
        if (object->contact_material[0] == 13 || object->contact_material[0] == 12) {
            rate = object->player.pad->input_magnitude / object->character_data->game_character->run_speed * ForceFieldRippleRate;
            if (rate < 0.5f) {
                rate = 0.5f;
            }
            count = ParticlesPerSecond(rate, FRAMETIME);
            if (count > 0) {
                position = object->contact_position;
                normal = object->contact_normal;
                BuildRippleMtx(&matrix, &normal, &position, 0, 0);
                seed = normal;
                seed.x *= FRAMETIME;
                seed.y *= FRAMETIME;
                seed.z *= FRAMETIME;
                swap_y = seed.y;
                seed.y = -seed.z;
                swap_x = seed.x;
                seed.x = swap_y;
                seed.z = -swap_x;
                for (i = 0; i < count; i++) {
                    angle = qrand();
                    velocity = seed;
                    VecRotateAxis(&velocity, angle, &normal);
                    WORLDINFO *world = WORLD;
                    AddRipple(RippleSet, &matrix, WORLD->ripple_effects[g_unk037007c5].initial_size,
                              WORLD->ripple_effects[g_unk037007c5].end_size, WORLD->ripple_effects[g_unk037007c5].lifetime, 0.0f,
                              world->ripple_effects[g_unk037007c5].start_color, world->ripple_effects[g_unk037007c5].end_color, 15,
                              WORLD->ripple_effects[g_unk037007c5].material, &velocity);
                }
            }
            if (object->player.sabre_contact_sfx_timer <= 0.0f) {
                PlaySfx((char *)"SabFField", &position);
                object->player.sabre_contact_sfx_timer = RippleSfxCooldown;
            }
        }
        if (object->player.sabre_contact_sfx_timer > 0.0f) {
            object->player.sabre_contact_sfx_timer -= FRAMETIME;
        }
        return;
    }
    if (!object->water_intersects && (object->id != 3 || !object->in_water) || !object->model_draw_result) {
        return;
    }
    if (Level != 0x91 && Area != 0xc) {
        rate = object->player.pad->input_magnitude / object->character_data->game_character->run_speed * 20.0f;
        if (rate < 1.0f) {
            rate = 1.0f;
        }
        count = ParticlesPerSecond(rate, FRAMETIME);
        if (count > 0) {
            position.x = 0.0f;
            position.y = 0.0f;
            position.z = 0.0f;
            BuildRippleMtx(&matrix, &v010, &position, 0, 0);
            size = object->bounds_radius * 0.5f;
            for (i = 0; i < count; i++) {
                matrix._30 = (qrand() * (1.0f / 65535.0f) - 0.5f) * RipplePerturbation + object->collision_position.x;
                matrix._31 = object->water_height;
                matrix._32 = (qrand() * (1.0f / 65535.0f) - 0.5f) * RipplePerturbation + object->collision_position.z;
                RippleRandomRadius = (float)(object->bounds_radius + object->bounds_radius) + object->bounds_radius;
                WORLDINFO *world = WORLD;
                AddRipple(RippleSet, &matrix, size, RippleRandomRadius, world->ripple_effects[g_unk037007c4[0]].lifetime, 0.0f,
                          world->ripple_effects[g_unk037007c4[0]].start_color, WORLD->ripple_effects[g_unk037007c4[0]].end_color, 7,
                          WORLD->ripple_effects[g_unk037007c4[0]].material, NULL);
            }
        }
    } else {
        rate = object->player.pad->input_magnitude / object->character_data->game_character->run_speed * 20.0f;
        if (rate < 1.0f) {
            rate = 1.0f;
        }
        count = ParticlesPerSecond(rate, FRAMETIME);
        if (count > 0) {
            u16 pitch = object->tilt_target_pitch;
            u16 roll = object->tilt_target_roll;
            normal = v010;
            position.x = 0.0f;
            position.y = 0.0f;
            position.z = 0.0f;
            NuVecRotateZ(&normal, &normal, roll);
            NuVecRotateX(&normal, &normal, pitch);
            BuildRippleMtx(&matrix, &normal, &position, 0, 0);
            size = object->bounds_radius * 0.5f;
            for (i = 0; i < count; i++) {
                matrix._30 = object->collision_position.x;
                matrix._31 = object->water_height;
                matrix._32 = object->collision_position.z;
                if (object->id == 3 && object->in_water) {
                    offset = v000;
                    offset.z = 0.1f;
                    NuVecRotateY(&offset, &offset, qrand() / 37 + object->facing_angle + 0x7c71);
                    matrix._30 += offset.x;
                    matrix._32 += offset.z;
                } else {
                    matrix._30 += (qrand() * (1.0f / 65535.0f) - 0.5f) * RipplePerturbation;
                    matrix._32 += (qrand() * (1.0f / 65535.0f) - 0.5f) * RipplePerturbation;
                }
                matrix._30 += normal.x * 0.03f;
                matrix._31 += normal.y * 0.03f;
                matrix._32 += normal.z * 0.03f;
                RippleRandomRadius = (float)(object->bounds_radius + object->bounds_radius) + object->bounds_radius;
                WORLDINFO *world = WORLD;
                AddRipple(RippleSet, &matrix, size, RippleRandomRadius, world->ripple_effects[g_unk037007c4[0]].lifetime, 0.0f,
                          world->ripple_effects[g_unk037007c4[0]].start_color, WORLD->ripple_effects[g_unk037007c4[0]].end_color, 7,
                          WORLD->ripple_effects[g_unk037007c4[0]].material, NULL);
            }
        }
    }
}
