// from saga-pc src/gameapi/apiobject.c
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/gameobject.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nuanim.h"
#include "nu2api/nu3d/nuanimbuffer.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nuhgobj.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nufilepak.h"
#include "nu2api/nucore/nuptrblock.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/numath/nutrig.h"

#include <string.h>

static float MINFORCEAPART = 0.333f;
static float MAXFORCEAPART = 0.666f;
static int AnimBlendMode = 1;

static float APIObjectFabs(float value) {
    float result;
    *(unsigned int *)&result = *(unsigned int *)&value & 0x7fffffff;
    return result;
}

int append = 0;
int nopakfile = 0;
int (*RedirectAnimFn)(CHARACTERANIM_CONFIG *, char *) = 0;
int drawcharactermodel_nobsa = 0;
int drawcharactermodel_noani = 0;
int drawcharactermodel_restpose = 0;
int drawcharactermodel_keepmergeaction = 0;
int drawcharactermodel_locatorsupdated = 0;
unsigned char TempNumJoints = 0;
float animduration_blendouttime;
NUHGOBJ *Temphgobj;
NUMTL *APITrans_Mtl[2];
void (*APIObjPlaySfxByIdFn)(int, NUVEC *);

void SetAnimBlendMode(int mode) {
    AnimBlendMode = mode;
}

struct APIOBJECTSYS *APIObjectSysInit(int object_size, VARIPTR *buffer, VARIPTR *end) {
    struct APIOBJECTSYS *system = AISysBufferAlloc(buffer, end, sizeof(*system));
    if (system != NULL) {
        memset(system, 0, sizeof(*system));
        if (object_size != 0) {
            unsigned int bytes = (unsigned int)object_size * 64u;
            system->objects = AISysBufferAlloc(buffer, end, bytes);
            if (system->objects != NULL) {
                system->object_size = (unsigned int)object_size;
                memset(system->objects, 0, bytes);
            }
        }
    }
    return system;
}

GAMEOBJECT *APIObjectCreate(APIOBJECTSYS *system) {
    GAMEOBJECT *object;
    int index;
    if (system != NULL && system->object_size != 0) {
        object = system->objects;
        for (index = 0; index < 64; ++index, object = (GAMEOBJECT *)((unsigned char *)object + system->object_size)) {
            if ((object->flags_1fc & 1) == 0) {
                memset(object, 0, system->object_size);
                object->flags_1fc_word |= 1;
                object->object_id = (unsigned char)index;
                return object;
            }
        }
    }
    return NULL;
}

void APIObjectRemoveFromLOSTable(APIOBJECTSYS *system, GAMEOBJECT *source, GAMEOBJECT *target) {
    if (source != NULL) {
        system->line_of_sight[source->object_id] &= ~((u64)1 << target->object_id);
    } else {
        system->line_of_sight[target->object_id] = 0;
    }
}

void APIObjectDestroy(APIOBJECTSYS *system, GAMEOBJECT *object) {
    int index;
    GAMEOBJECT *other;
    if (system != NULL && object != NULL && system->object_size != 0) {
        if (system->line_of_sight != NULL) {
            other = system->objects;
            for (index = 0; index < 64; ++index, other = (GAMEOBJECT *)((unsigned char *)other + system->object_size)) {
                if ((other->flags_1fc & 1) != 0) {
                    APIObjectRemoveFromLOSTable(system, other, object);
                }
            }
            APIObjectRemoveFromLOSTable(system, NULL, object);
        }
        memset(object, 0, system->object_size);
    }
}

void APIObjectDestroyAll(struct APIOBJECTSYS *system) {
    if (system != NULL) {
        memset(system->objects, 0, system->object_size * 64);
    }
}

int QuickNewRayCast(NUVEC *position, NUVEC *movement, float radius, int scan_flags, float max_distance, float step) {
    float distance;
    int hit;
    NUVEC direction;
    NUVEC travelled;
    NUVEC current;
    NUVEC segment;
    if (step > 0.0f) {
        distance = movement->x * movement->x + movement->y * movement->y + movement->z * movement->z;
        if (distance > max_distance * max_distance) {
            return 0;
        }
        if (distance < step * step) {
            return NewRayCast(position, movement, radius, scan_flags);
        }
        distance = NuFsqrt(distance);
        NuVecScale(&direction, movement, APIObjectSafeDivide(1.0f, distance));
        travelled.z = travelled.y = travelled.x = 0.0f;
        current = *position;
        while (distance > 0.0f) {
            if (distance >= step) {
                NuVecScale(&segment, &direction, step);
                distance -= step;
            } else {
                NuVecScale(&segment, &direction, distance);
                distance = 0.0f;
            }
            hit = NewRayCast(&current, &segment, radius, scan_flags);
            if (hit != 0) {
                NuVecAdd(movement, &travelled, &segment);
                return hit;
            }
            NuVecAdd(&current, &current, &segment);
            NuVecAdd(&travelled, &travelled, &segment);
        }
        return 0;
    } else {
        return NewRayCast(position, movement, radius, scan_flags);
    }
}

void APIObjectLOSChecks(APIOBJECTSYS *system, int checks, int source_count, GAMEOBJECT **sources, int target_count, GAMEOBJECT **targets,
                        float ray_step) {
    int source_visible;
    int target_visible;
    int initial_target;
    int initial_source;
    GAMEOBJECT *target;
    GAMEOBJECT *source;
    int target_index;
    int source_index;
    NUVEC difference;
    float distance_squared;
    float source_range;
    float target_range;
    if (system == NULL || checks == 0 || source_count == 0 || target_count == 0) {
        return;
    }
    if (system->los_cursor_208 >= source_count) {
        system->los_cursor_208 = 0;
        ++system->los_cursor_20c;
    }
    if (system->los_cursor_20c >= target_count) {
        system->los_cursor_20c = 0;
    }
    initial_target = system->los_cursor_20c;
    initial_source = system->los_cursor_208;
    do {
        target = targets[system->los_cursor_20c];
        target_index = target->object_id;
        do {
            source = sources[system->los_cursor_208];
            source_index = source->object_id;
            NuVecSub(&difference, &target->collision_position, &source->collision_position);
            distance_squared = difference.x * difference.x + difference.y * difference.y + difference.z * difference.z;
            source_range = source->view_distance + target->ai_visibility_extension;
            target_range = target->view_distance + source->ai_visibility_extension;
            if ((source->flags_1fc_word & 0x200)) {
                source_visible = 1;
            } else if (((source->flags_1fc_word & 0x4000) || (target->flags_1fc_word & 0x4000)) &&
                       (system->line_of_sight[source_index] & ((u64)1 << target->object_id)) != 0 &&
                       distance_squared < source_range * source_range) {
                source_visible = 1;
            } else if (distance_squared < source_range * source_range &&
                       difference.y - target->bounds_half_height < source->max_view_height &&
                       difference.y + target->bounds_half_height > source->min_view_height) {
                source_visible = 1;
            } else {
                source_visible = 0;
            }
            if ((target->flags_1fc_word & 0x200)) {
                target_visible = 1;
            } else if (((target->flags_1fc_word & 0x4000) || (source->flags_1fc_word & 0x4000)) &&
                       (system->line_of_sight[target_index] & ((u64)1 << source->object_id)) != 0 &&
                       distance_squared < target_range * target_range) {
                target_visible = 1;
            } else if (distance_squared < target_range * target_range &&
                       -difference.y - source->bounds_half_height < target->max_view_height &&
                       source->bounds_half_height - difference.y > target->min_view_height) {
                target_visible = 1;
            } else {
                target_visible = 0;
            }
            if ((source_visible | target_visible) != 0) {
                if ((system->flags & 1) || (target->flags_1fc_word & 0x400) || (source->flags_1fc_word & 0x400)) {
                    if (source_visible != 0) {
                        system->line_of_sight[source_index] |= (u64)1 << target_index;
                    } else {
                        system->line_of_sight[source_index] &= ~((u64)1 << target_index);
                    }
                    if (target_visible != 0) {
                        system->line_of_sight[target_index] |= (u64)1 << source_index;
                    } else {
                        system->line_of_sight[target_index] &= ~((u64)1 << source_index);
                    }
                } else if (QuickNewRayCast(&source->collision_position, &difference, 0.0f, 0, 100.0f, ray_step) == 0) {
                    if (source_visible != 0) {
                        system->line_of_sight[source_index] |= (u64)1 << target_index;
                    } else {
                        system->line_of_sight[source_index] &= ~((u64)1 << target_index);
                    }
                    if (target_visible != 0) {
                        system->line_of_sight[target_index] |= (u64)1 << source_index;
                    } else {
                        system->line_of_sight[target_index] &= ~((u64)1 << source_index);
                    }
                } else {
                    if (source_visible != 0 && (source->flags_1fc_word & 0x400)) {
                        system->line_of_sight[source_index] |= (u64)1 << target_index;
                    } else {
                        system->line_of_sight[source_index] &= ~((u64)1 << target_index);
                    }
                    if (target_visible != 0 && (target->flags_1fc_word & 0x400)) {
                        system->line_of_sight[target_index] |= (u64)1 << source_index;
                    } else {
                        system->line_of_sight[target_index] &= ~((u64)1 << source_index);
                    }
                }
            } else {
                system->line_of_sight[target_index] &= ~((u64)1 << source_index);
                system->line_of_sight[source_index] &= ~((u64)1 << target_index);
            }
            ++system->los_cursor_208;
            --checks;
            if (checks == 0) {
                return;
            }
            if (initial_source == system->los_cursor_208 && initial_target == system->los_cursor_20c) {
                return;
            }
        } while (system->los_cursor_208 < source_count);
        system->los_cursor_208 = 0;
        ++system->los_cursor_20c;
        if (system->los_cursor_20c >= target_count) {
            system->los_cursor_20c = 0;
        }
        if (system->los_cursor_208 == initial_source && initial_target == system->los_cursor_20c) {
            return;
        }
    } while (checks != 0);
}

void APIObjectVelocities(GAMEOBJECT *object) {
    float horizontal_squared;
    float absolute_velocity;
    unsigned int bits;

    if (object->velocity.x == 0.0f && object->velocity.z == 0.0f) {
        object->horizontal_velocity_magnitude = 0.0f;
        absolute_velocity = object->velocity.y;
        bits = *(unsigned int *)&absolute_velocity & 0x7fffffff;
        object->velocity_magnitude = *(float *)&bits;
        return;
    }

    horizontal_squared = object->velocity.x * object->velocity.x + object->velocity.z * object->velocity.z;
    object->horizontal_velocity_magnitude = NuFsqrt(horizontal_squared);
    if (object->velocity.y != 0.0f) {
        object->velocity_magnitude = NuFsqrt(object->velocity.y * object->velocity.y + horizontal_squared);
    } else {
        object->velocity_magnitude = object->horizontal_velocity_magnitude;
    }
}

static void GameObjectForceApart2D(GAMEOBJECT *first, GAMEOBJECT *second) {
    const u16 angle = (u16)(NuRandFloat() * 65536.0f);

    if (first->flags_1fc_bit_1 != 0 && second->flags_1fc_bit_1 == 0) {
        second->velocity.x = NuTrigTable[(u16)(angle >> 1)] * 4.0f;
        second->velocity.z = NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff] * 4.0f;
        second->movement_direction.x = second->velocity.x;
        second->movement_direction.z = second->velocity.z;
        first->movement_direction.x = first->velocity.x;
        first->movement_direction.z = first->velocity.z;
    } else if (first->flags_1fc_bit_1 == 0 && second->flags_1fc_bit_1 != 0) {
        first->velocity.x = NuTrigTable[(u16)(angle >> 1)] * 4.0f;
        first->velocity.z = NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff] * 4.0f;
        first->movement_direction.x = first->velocity.x;
        first->movement_direction.z = first->velocity.z;
        second->movement_direction.x = second->velocity.x;
        second->movement_direction.z = second->velocity.z;
    } else {
        first->velocity.x = NuTrigTable[(u16)(angle >> 1)] * 2.0f;
        first->velocity.z = NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff] * 2.0f;
        first->movement_direction.x = first->velocity.x;
        first->movement_direction.z = first->velocity.z;
        second->velocity.x = -first->velocity.x;
        second->velocity.z = -first->velocity.z;
        second->movement_direction.x = second->velocity.x;
        second->movement_direction.z = second->velocity.z;
    }
}

int APIObjectCollision2D(APIOBJECT *first_input, APIOBJECT *second_input) {
    GAMEOBJECT *second = (GAMEOBJECT *)second_input;
    float value;
    float distance = 0.0f;
    int already_touching;
    GAMEOBJECT *first = (GAMEOBJECT *)first_input;
    float first_weight = 0.0f;
    NUVEC *first_position = &first->initial_position;
    NUVEC *second_position = &second->initial_position;
    float first_dot;
    float second_dot;

    NUVEC normal;
    NUVEC first_component;
    NUVEC second_component;
    NUVEC average;
    float second_speed;
    float first_speed;
    float second_weight;
    if ((first->collision_contact_mask & second->collision_identity_mask) != 0 ||
        (second->collision_contact_mask & first->collision_identity_mask) != 0) {
        already_touching = 1;
    } else {
        already_touching = 0;
    }
    first->collision_contact_mask |= second->collision_identity_mask;
    second->collision_contact_mask |= first->collision_identity_mask;
    value = first->scaled_radius + second->scaled_radius;
    if (value > 0.0f) {
        first_weight = first->scaled_radius / value * 2.0f;
        second_weight = 2.0f - first_weight;
    } else {
        first_weight = second_weight = 1.0f;
    }
    if (already_touching == 0) {
        if ((first->flags_1f8 & 0x80) != 0) {
            return 2;
        }
        if ((second->flags_1f8 & 0x80) != 0) {
            return 2;
        }
        if (first_position->x == second_position->x && first_position->z == second_position->z &&
            APIObjectFabs(first->previous_velocity.x) < 0.0001f && APIObjectFabs(first->previous_velocity.z) < 0.0001f &&
            APIObjectFabs(second->previous_velocity.x) < 0.0001f && APIObjectFabs(second->previous_velocity.z) < 0.0001f) {
            GameObjectForceApart2D(first, second);
            return 2;
        }
        normal.x = second_position->x - first_position->x;
        normal.z = second_position->z - first_position->z;
        distance = NuFsqrt(normal.x * normal.x + normal.z * normal.z);
        if (distance == 0.0f) {
            value = 0.0f;
        } else {
            value = 1.0f / distance;
        }
        normal.x *= value;
        normal.z *= value;
        first_speed =
            NuFsqrt(first->previous_velocity.x * first->previous_velocity.x + first->previous_velocity.z * first->previous_velocity.z);
        if (first_speed == 0.0f) {
            value = 0.0f;
        } else {
            value = 1.0f / first_speed;
        }
        first_component.x = first->previous_velocity.x * value;
        first_component.z = first->previous_velocity.z * value;
        second_speed =
            NuFsqrt(second->previous_velocity.x * second->previous_velocity.x + second->previous_velocity.z * second->previous_velocity.z);
        if (second_speed == 0.0f) {
            value = 0.0f;
        } else {
            value = 1.0f / second_speed;
        }
        second_component.x = second->previous_velocity.x * value;
        second_component.z = second->previous_velocity.z * value;
        first_dot = first_component.x * normal.x + first_component.z * normal.z;
        second_dot = second_component.x * normal.x + second_component.z * normal.z;
        value = first_dot * first_speed;
        first_component.x = normal.x * value;
        first_component.z = normal.z * value;
        value = second_dot * second_speed;
        second_component.x = normal.x * value;
        second_component.z = normal.z * value;
        if (first->flags_1fc_bit_1 != 0 && second->flags_1fc_bit_1 == 0) {
            second->velocity.x += (first_component.x - second_component.x) * first_weight * 2.0f;
            second->velocity.z += (first_component.z - second_component.z) * first_weight * 2.0f;
        } else if (first->flags_1fc_bit_1 == 0 && second->flags_1fc_bit_1 != 0) {
            first->velocity.x += (second_component.x - first_component.x) * second_weight * 2.0f;
            first->velocity.z += (second_component.z - first_component.z) * second_weight * 2.0f;
        } else {
            first->velocity.x += (second_component.x - first_component.x) * second_weight;
            first->velocity.z += (second_component.z - first_component.z) * second_weight;
            second->velocity.x += (first_component.x - second_component.x) * first_weight;
            second->velocity.z += (first_component.z - second_component.z) * first_weight;
        }
        first->movement_direction.x = first->velocity.x;
        first->movement_direction.z = first->velocity.z;
        second->movement_direction.x = second->velocity.x;
        second->movement_direction.z = second->velocity.z;
        return 2;
    }
    if ((first->flags_1f8 & 0x80) != 0) {
        return 1;
    }
    if ((second->flags_1f8 & 0x80) != 0) {
        return 1;
    }
    if (first_position->x == second_position->x && first_position->z == second_position->z &&
        APIObjectFabs(first->previous_velocity.x) < 0.0001f && APIObjectFabs(first->previous_velocity.z) < 0.0001f &&
        APIObjectFabs(second->previous_velocity.x) < 0.0001f && APIObjectFabs(second->previous_velocity.z) < 0.0001f) {
        GameObjectForceApart2D(first, second);
        return 1;
    }
    average.x = 0.5f * (first->previous_velocity.x + second->previous_velocity.x);
    average.z = 0.5f * (first->previous_velocity.z + second->previous_velocity.z);
    if (first_position->x != second_position->x || first_position->z != second_position->z) {
        normal.x = second_position->x - first_position->x;
        normal.z = second_position->z - first_position->z;
        value = APIObjectSafeDivide(1.0f, NuFsqrt(normal.x * normal.x + normal.z * normal.z));
        normal.x *= value;
        normal.z *= value;

        value = NuFsqrt(average.x * average.x + average.z * average.z);
        if (value < MINFORCEAPART) {
            value = MINFORCEAPART;
        } else if (value > MAXFORCEAPART) {
            value = MAXFORCEAPART;
        }
        value = value * (3.0f / 2.1f);
        normal.x *= value;
        normal.z *= value;
        if (first->flags_1fc_bit_1 != 0 && second->flags_1fc_bit_1 == 0) {
            second->velocity.x = average.x + normal.x * 2.0f;
            second->velocity.z = average.z + normal.z * 2.0f;
        } else if (first->flags_1fc_bit_1 == 0 && second->flags_1fc_bit_1 != 0) {
            first->velocity.x = average.x - normal.x * 2.0f;
            first->velocity.z = average.z - normal.z * 2.0f;
        } else {
            first->velocity.x = average.x - normal.x;
            first->velocity.z = average.z - normal.z;
            second->velocity.x = average.x + normal.x;
            second->velocity.z = average.z + normal.z;
        }
        first->movement_direction.x = first->velocity.x;
        first->movement_direction.z = first->velocity.z;
        second->movement_direction.x = second->velocity.x;
        second->movement_direction.z = second->velocity.z;
    }
    return 1;
}

void APIObjectCollisions(int count, APIOBJECT **objects, NUVEC *minimums, NUVEC *maximums, int (*collide)(APIOBJECT *, APIOBJECT *)) {
    int outer;
    int inner;
    GAMEOBJECT **first;
    GAMEOBJECT **second;
    NUVEC *first_min;
    NUVEC *first_max;
    NUVEC *second_min;
    NUVEC *second_max;
    NUVEC *first_position;
    GAMEOBJECT *first_object;
    GAMEOBJECT *second_object;
    NUVEC *second_position;
    float dx;
    float dy;
    float dz;
    float distance_squared;
    float radius;

    if (collide == NULL) {
        return;
    }
    for (outer = 1, second = (GAMEOBJECT **)objects + outer, second_min = minimums + outer, second_max = maximums + outer; outer < count;
         ++outer, ++second, ++second_min, ++second_max) {
        second_position = &(*second)->collision_position;
        for (inner = 0, first = (GAMEOBJECT **)objects + inner, first_min = minimums + inner, first_max = maximums + inner; inner < outer;
             ++inner, ++first, ++first_min, ++first_max) {
            if ((GAMEOBJECT *)(*first)->collision_link != *second && (GAMEOBJECT *)(*second)->collision_link != *first &&
                (((u64)1 << (*second)->object_id) & (*first)->collision_exclusion_mask) == 0 &&
                (((u64)1 << (*first)->object_id) & (*second)->collision_exclusion_mask) == 0 &&
                !(first_min->x > second_max->x || first_max->x < second_min->x || first_min->z > second_max->z ||
                  first_max->z < second_min->z || first_min->y > second_max->y || first_max->y < second_min->y)) {
                first_object = *first;
                second_object = *second;
                first_position = &(*first)->collision_position;
                dx = second_position->x - first_position->x;
                dy = second_position->y - first_position->y;
                dz = second_position->z - first_position->z;
                if (first_object->bounds_radius != first_object->bounds_half_height ||
                    second_object->bounds_radius != second_object->bounds_half_height) {
                    dy = ((*first)->bounds_radius + (*second)->bounds_radius) /
                         (second_object->bounds_half_height + first_object->bounds_half_height) * dy;
                }
                distance_squared = dx * dx + dy * dy + dz * dz;
                radius = (*first)->bounds_radius + (*second)->bounds_radius;
                if (radius * radius > distance_squared) {
                    collide((APIOBJECT *)*first, (APIOBJECT *)*second);
                    continue;
                }
            }
            (*first)->collision_contact_mask &= ~(*second)->collision_identity_mask;
            (*second)->collision_contact_mask &= ~(*first)->collision_identity_mask;
        }
    }
}

int ParticlesPerFrame(float rate, float frame_time) {
    int scaled = (int)((rate * 65536.0f) * (frame_time * 60.0f));
    int count = 0;
    if (scaled >= 65536) {
        int whole = (unsigned int)scaled >> 16;
        scaled -= whole * 65536;
        count = whole;
    }
    if ((NuRandInt() >> 16) < (unsigned int)scaled) {
        ++count;
    }
    return count;
}

int ParticlesPerSecond(float rate, float frame_time) {
    int scaled_count = (int)((rate / 60.0f * 65536.0f) * (frame_time * 60.0f));
    int count = 0;
    if (scaled_count >= 0x10000) {
        int whole = (unsigned int)scaled_count >> 16;
        scaled_count -= whole * 0x10000;
        count = whole;
    }
    if ((NuRandInt() >> 16) < (unsigned int)scaled_count) {
        ++count;
    }
    return count;
}

int FindGameDebris(APIDEBRISSYS *system, char *name) {
    int index;
    for (index = system->named_count; index < system->capacity; ++index) {
        if (NuStrICmp(name, system->entries[index].name) == 0) {
            return index;
        }
    }
    return -1;
}

APIDEBRISSYS *InitGameDebris(VARIPTR *cursor, VARIPTR *end, int count, int named_count, char **names, int page) {
    APIDEBRISSYS *system;
    int i;
    int j;
    system = (APIDEBRISSYS *)((cursor->intaddr + 15) & ~15u);
    cursor->intaddr = ((cursor->intaddr + 15) & ~15u) + sizeof(*system);
    if (system != NULL) {
        memset(system, 0, sizeof(*system));
        system->capacity = count;
        system->named_count = named_count;
        system->entries = (GAMEDEBRISENTRY *)((cursor->intaddr + 15) & ~15u);
        cursor->intaddr = ((cursor->intaddr + 15) & ~15u) + count * sizeof(*system->entries);
        if (system->entries != NULL) {
            memset(system->entries, -1, count * sizeof(*system->entries));
            for (i = 0; i < system->named_count; ++i) {
                NuStrCpy(system->entries[i].name, names[i]);
                system->entries[i].effect = -1;
                system->entries[i].effect = LookupDebrisEffectPageOnly(system->entries[i].name, page);
            }
            for (j = 1; i < system->capacity && j < EDPP_MAX_TYPES; ++j) {
                system->entries[i].effect = -1;
                if (debtab[j] != NULL) {
                    NuStrCpy(system->entries[i].name, debtab[j]->id);
                    system->entries[i].effect = LookupDebrisEffectPageOnly(system->entries[i].name, page);
                    ++i;
                }
            }
            for (; i < system->capacity; ++i) {
                system->entries[i].effect = -1;
            }
            return system;
        }
    }
    return NULL;
}

int AddGameDebris(APIDEBRISSYS *system, int type, NUVEC *position) {
    GAMEDEBRISENTRY *entry;
    int handle;
    if (type >= 0 && type < system->capacity) {
        entry = &system->entries[type];
        if (entry->effect != -1) {
            handle = -1;
            AddFiniteShotDebrisEffect(&handle, entry->effect, position, 1);
            return 1;
        }
    }
    return 0;
}

int AddGameDebrisMomentum(struct APIDEBRISSYS *system, int type, NUVEC *position, NUVEC *emitter_momentum, NUVEC *particle_momentum) {
    if (type >= 0 && type < system->capacity && system->entries[type].effect != -1) {
        int handle = -1;
        AddFiniteShotDebrisEffect2(&handle, system->entries[type].effect, position, emitter_momentum, particle_momentum, 1);
        return 1;
    }
    return 0;
}

int AddGameDebrisXYZ(struct APIDEBRISSYS *system, int type, float x, float y, float z) {
    if (type >= 0 && type < system->capacity && system->entries[type].effect != -1) {
        int handle = -1;
        NUVEC position = {x, y, z};
        AddFiniteShotDebrisEffect(&handle, system->entries[type].effect, &position, 1);
        return 1;
    }
    return 0;
}

int AddGameDebrisRot(struct APIDEBRISSYS *system, int type, NUVEC *position, int count, unsigned short z_rotation,
                     unsigned short y_rotation) {
    if (type >= 0 && type < system->capacity && system->entries[type].effect != -1 && count > 0) {
        AddVariableShotDebrisEffect(system->entries[type].effect, position, count, z_rotation, y_rotation);
        return 1;
    }
    return 0;
}

int AddGameDebrisMtx(struct APIDEBRISSYS *system, int type, NUVEC *position, int count, NUMTX *matrix) {
    if (type >= 0 && type < system->capacity && system->entries[type].effect != -1 && count > 0) {
        NUMTX orientation;
        NuMtxSetRotationX(&orientation, 0x4000);
        NuMtxMulR(&orientation, &orientation, matrix);
        AddVariableShotDebrisEffectMtx3(system->entries[type].effect, position, &nuvec_zero, count, &orientation, &numtx_identity);
        return 1;
    }
    return 0;
}

int AddGameDebrisMom(struct APIDEBRISSYS *system, int type, NUVEC *position, int count, NUVEC *momentum) {
    if (type >= 0 && type < system->capacity && system->entries[type].effect != -1 && count > 0) {
        NUVEC zero = {0.0f, 0.0f, 0.0f};
        if (momentum == NULL) {
            momentum = &zero;
        }
        AddVariableShotDebrisEffectMtx3(system->entries[type].effect, position, momentum, count, NULL, NULL);
        return 1;
    }
    return 0;
}

void SetAPIObjPlaySfxByIdFn(void (*play_sfx)(int, NUVEC *)) {
    APIObjPlaySfxByIdFn = play_sfx;
}

void AddAnimEffects(CHARACTER_MODEL_LAYERS *model, CHARACTERDATA *character_data, ANIMPACKET *packet, NUMTX *locator_matrices,
                    GAMEOBJECT *object, CHARACTER_EFFECT_CONFIG *effects, int paused, float frame_time,
                    void (*footprint_callback)(void *, GAMEOBJECT *, int, int), APIDEBRISSYS *debris_sys) {
    int in_time;
    int animation_id;
    float animation_time;
    int locator;
    int i;
    NUVEC position;
    NUVEC locator_positions[16];
    int locator_indices[16];
    int locator_count;
    int position_count;
    int count;
    NUVEC velocity;
    if (paused != 0 || effects == NULL) {
        return;
    }

    if (packet->blending != 0 && packet->blend_target_animation >= 0 && packet->blend_target_animation < apicharsys->model_id_capacity &&
        model->model_data_b[packet->blend_target_animation] != NULL) {
        animation_id = packet->blend_target_animation;
        animation_time = packet->blend_target_time;
    } else if (packet->blending != 0 && packet->blend_source_animation >= 0 &&
               packet->blend_source_animation < apicharsys->model_id_capacity &&
               model->model_data_b[packet->blend_source_animation] != NULL) {
        animation_id = packet->blend_source_animation;
        animation_time = packet->blend_source_time;
    } else if (packet->blending == 0 && packet->animation_index >= 0 && packet->animation_index < apicharsys->model_id_capacity &&
               model->model_data_b[packet->animation_index] != NULL) {
        animation_id = packet->animation_index;
        animation_time = packet->current_time;
    } else {
        return;
    }

    for (; effects->character_id != -1; ++effects) {
        if (model->model_id != effects->character_id || animation_id != effects->action_id) {
            continue;
        }

        if (object != NULL) {
            if ((effects->flags & CHAREFFECT_PLAYER_ONLY) != 0 && object->player_slot == 255) {
                continue;
            }
            if ((effects->flags & CHAREFFECT_ON_GROUND) != 0 && (object->ground_flags & 2) == 0) {
                continue;
            }
            if ((effects->flags & CHAREFFECT_ABOVE_WATER) != 0 && object->in_water != 0) {
                continue;
            }
            if ((effects->flags & CHAREFFECT_UNDER_WATER) != 0 && object->in_water == 0) {
                continue;
            }
            if ((effects->flags & CHAREFFECT_INTERSECT_WATER) != 0 && object->water_intersects == 0) {
                continue;
            }
            if ((effects->flags & (CHAREFFECT_LEFT_FOOTPRINT | CHAREFFECT_RIGHT_FOOTPRINT)) != 0 &&
                (object->model_draw_result == 0 || (object->ground_flags & 2) == 0)) {
                continue;
            }
        } else if ((effects->flags & (CHAREFFECT_LEFT_FOOTPRINT | CHAREFFECT_RIGHT_FOOTPRINT)) != 0) {
            continue;
        }

        in_time = 0;
        if ((effects->flags & CHAREFFECT_TIMING_CONSTANT) != 0) {
            in_time = 1;
        } else if ((effects->flags & CHAREFFECT_TIMING_BETWEEN) != 0) {
            if (effects->frame[1] > 1.0f && effects->frame[1] < effects->frame[0]) {
                if (animation_time >= effects->frame[0] || animation_time <= effects->frame[1]) {
                    in_time = 1;
                }
            } else if (animation_time >= effects->frame[0] &&
                       (effects->frame[1] <= 1.0f || (effects->frame[1] > effects->frame[0] && animation_time <= effects->frame[1]))) {
                in_time = 1;
            }
        } else if ((packet->flags & 8) == 0) {
            if (animation_time > effects->frame[0]) {
                if (packet->previous_time <= effects->frame[0] || ((packet->flags & 2) != 0 && packet->previous_time > animation_time)) {
                    in_time = 1;
                }
            } else if ((packet->flags & 2) != 0 && packet->previous_time > animation_time && packet->previous_time <= effects->frame[0]) {
                in_time = 1;
            }
        } else {
            if (animation_time < effects->frame[0]) {
                if (packet->previous_time >= effects->frame[0]) {
                    in_time = 1;
                }
            } else if ((packet->flags & 2) != 0 && packet->previous_time < animation_time && packet->previous_time >= effects->frame[0]) {
                in_time = 1;
            }
        }
        if (!in_time) {
            continue;
        }
        position.z = position.y = position.x = 0.0f;
        locator_count = 0;
        for (locator = 0; locator < 16; ++locator) {
            if ((effects->locators & (1 << locator)) == 0 || model->points_of_interest[locator] == NULL) {
                continue;
            }
            locator_indices[locator_count] = locator;
            locator_positions[locator_count] = *(NUVEC *)&locator_matrices[locator]._30;
            if (locator_count == 0 || (effects->flags & CHAREFFECT_AT_LOCATOR_AVERAGE) != 0) {
                NuVecAdd(&position, &position, (NUVEC *)&locator_matrices[locator]._30);
            }
            ++locator_count;
        }
        if (locator_count > 0 && (effects->flags & CHAREFFECT_AT_LOCATOR_AVERAGE) != 0) {
            NuVecScale(&position, &position, 1.0f / (float)locator_count);
        }
        position_count = locator_count;
        if ((effects->flags & CHAREFFECT_AT_OBJ_BOTTOM) != 0 && object != NULL) {
            position.x = object->position.x;
            position.y = object->collision_min.y;
            position.z = object->position.z;
            position_count = 1;
            locator_count = 0;
        } else if (locator_count == 0 && object != NULL) {
            locator_positions[0] = object->position;
            position = object->position;
            if ((effects->flags & CHAREFFECT_AT_TER_SURFACE) != 0 && object->floor_height != 2000000.0f) {
                position.y = object->floor_height;
            } else if ((effects->flags & CHAREFFECT_AT_TER_LAYER) != 0 && object->water_height != 2000000.0f) {
                position.y = object->water_height;
            }
            position_count = 1;
        }

        if (footprint_callback != NULL) {
            if (locator_count == 0 && (effects->flags & (CHAREFFECT_LEFT_FOOTPRINT | CHAREFFECT_RIGHT_FOOTPRINT)) != 0) {
                footprint_callback(&object->position, object, effects->flags & CHAREFFECT_LEFT_FOOTPRINT, 1);
            } else if (position_count > 0 && (effects->flags & (CHAREFFECT_LEFT_FOOTPRINT | CHAREFFECT_RIGHT_FOOTPRINT)) != 0) {
                for (i = 0; i < locator_count; ++i) {
                    if (object->character_model->points_of_interest[locator_indices[i]] != NULL) {
                        footprint_callback(&locator_matrices[locator_indices[i]], object, effects->flags & CHAREFFECT_LEFT_FOOTPRINT, 0);
                    }
                }
            }
        }

        if (object != NULL) {
            if (effects->bits_on != 0) {
                object->effect_flags |= effects->bits_on;
            }
            if (effects->bits_off != 0) {
                object->effect_flags &= ~effects->bits_off;
            }
        }
        if (position_count > 0 && object != NULL &&
            (((effects->flags & CHAREFFECT_ABOVE_WATER) != 0 && object->in_water != 0) ||
             ((effects->flags & CHAREFFECT_UNDER_WATER) != 0 && object->in_water == 0))) {
            continue;
        }

        if ((object == NULL ||
             (!((effects->flags & CHAREFFECT_MIN_XYZ_SPEED) != 0  ? object->velocity_magnitude < effects->minimum
                : (effects->flags & CHAREFFECT_MIN_XZ_SPEED) != 0 ? object->horizontal_velocity_magnitude < effects->minimum
                                                                  : 0) &&
              !((effects->flags & CHAREFFECT_MAX_XYZ_SPEED) != 0  ? object->velocity_magnitude > effects->maximum
                : (effects->flags & CHAREFFECT_MAX_XZ_SPEED) != 0 ? object->horizontal_velocity_magnitude > effects->maximum
                                                                  : 0))) &&
            position_count != 0 && effects->debris_id != -1 && effects->debris_id < debris_sys->capacity) {
            if ((effects->flags & CHAREFFECT_PARTICLE_COUNT) != 0) {
                count = effects->particle_rate > 0.0f ? ((effects->flags & CHAREFFECT_PARTICLES_PER_SECOND) != 0
                                                             ? ParticlesPerSecond(effects->particle_rate, frame_time)
                                                             : ParticlesPerFrame(effects->particle_rate, frame_time))
                                                      : effects->particle_count;
                if (count < 0) {
                    count = 1;
                }
                if (count > 0 && (effects->random == 0 || (NuRandInt() >> 16) <= (effects->random << 8))) {
                    if ((effects->flags & CHAREFFECT_AT_OBJ_BOTTOM) != 0) {
                        if ((effects->flags & CHAREFFECT_AT_OBJ_SPEED) != 0 && object != NULL) {
                            AddGameDebrisMom(debris_sys, effects->debris_id, &position, count, &object->velocity);
                        } else {
                            AddGameDebrisRot(debris_sys, effects->debris_id, &position, count, 0, 0);
                        }
                    } else if ((effects->flags & CHAREFFECT_AT_LOCATOR_AVERAGE) != 0) {
                        if ((effects->flags & CHAREFFECT_AT_OBJ_SPEED) != 0 && object != NULL) {
                            AddGameDebrisMom(debris_sys, effects->debris_id, &position, count, &object->velocity);
                        } else {
                            AddGameDebrisRot(debris_sys, effects->debris_id, &position, count, 0, 0);
                        }
                    } else if (locator_count != 0) {
                        for (i = 0; i < locator_count; ++i) {
                            if ((effects->flags & CHAREFFECT_AT_OBJ_SPEED) != 0 && object != NULL) {
                                NuVecSub(&velocity, &object->position, &object->start_position);
                                NuVecScale(&velocity, &velocity, 1.0f / frame_time);
                                AddGameDebrisMom(debris_sys, effects->debris_id, &locator_positions[i], count, &velocity);
                            } else if ((effects->flags & CHAREFFECT_USE_LOCATOR_MATRIX) != 0) {
                                AddGameDebrisMtx(debris_sys, effects->debris_id, &locator_positions[i], count, &locator_matrices[i]);
                            } else {
                                AddGameDebrisRot(debris_sys, effects->debris_id, &locator_positions[i], count, 0, 0);
                            }
                        }
                    } else {
                        if ((effects->flags & CHAREFFECT_AT_OBJ_SPEED) != 0 && object != NULL) {
                            AddGameDebrisMom(debris_sys, effects->debris_id, &position, count, &object->velocity);
                        } else {
                            AddGameDebrisRot(debris_sys, effects->debris_id, &position, count, 0, 0);
                        }
                    }
                }
            } else if ((effects->flags & CHAREFFECT_AT_OBJ_BOTTOM) != 0) {
                AddGameDebris(debris_sys, effects->debris_id, &position);
            } else if ((effects->flags & CHAREFFECT_AT_LOCATOR_AVERAGE) != 0) {
                AddGameDebris(debris_sys, effects->debris_id, &position);
            } else if (locator_count != 0) {
                for (i = 0; i < position_count; ++i) {
                    AddGameDebris(debris_sys, effects->debris_id, &locator_positions[i]);
                }
            } else {
                AddGameDebris(debris_sys, effects->debris_id, &position);
            }
        }
        dummyFunc();
        if (APIObjPlaySfxByIdFn != NULL && object != NULL && effects->sound_id != -1) {
            APIObjPlaySfxByIdFn(effects->sound_id, &object->collision_position);
        }
    }
}

void APICharacterModelReset(CHARACTER_MODEL_LAYERS *model) {
    model->model_id = 0;
    model->area = 0;
    model->state = 0;
    model->hierarchy = NULL;
    if (apicharsys->model_id_capacity != 0) {
        memset(model->animations, 0, apicharsys->model_id_capacity * sizeof(void *));
        memset(model->model_data_b, 0, apicharsys->model_id_capacity * sizeof(void *));
        memset(model->model_data_c, 0, apicharsys->model_id_capacity * sizeof(void *));
    }
    memset(model->points_of_interest, 0, sizeof(model->points_of_interest));
}

static void *LoadAnimFromPAK(char *path, int area_animation, void *data, int size) {
    API_ANIMATION_CACHE *entry = apicharsys->animations;
    int i;
    for (i = 0; i < apicharsys->loaded_animation_count; ++i, ++entry) {
        if (NuStrICmp(path, entry->path) == 0) {
            return entry->animation;
        }
    }
    if (i < apicharsys->animation_capacity) {
        NuStrCpy(entry->path, path);
        entry->animation = NuAnimData2LoadBuffFromPAK(data, size);
        if (entry->animation != NULL) {
            if (area_animation != 0) {
                ++apicharsys->area_animation_count;
            }
            ++apicharsys->loaded_animation_count;
            ++apicharsys->animation_load_attempts;
        }
        return entry->animation;
    }
    ++apicharsys->animation_load_attempts;
    return NULL;
}

static void *LoadAnim(char *path, int area_animation, VARIPTR *cursor, VARIPTR end) {
    API_ANIMATION_CACHE *entry = apicharsys->animations;
    int i;
    for (i = 0; i < apicharsys->loaded_animation_count; ++i, ++entry) {
        if (NuStrICmp(path, entry->path) == 0) {
            return entry->animation;
        }
    }
    if (i < apicharsys->animation_capacity) {
        NuStrCpy(entry->path, path);
        entry->animation = NuAnimData2LoadBuff(entry->path, cursor, &end);
        if (entry->animation != NULL) {
            if (area_animation != 0) {
                ++apicharsys->area_animation_count;
            }
            ++apicharsys->loaded_animation_count;
            ++apicharsys->animation_load_attempts;
        }
        return entry->animation;
    }
    ++apicharsys->animation_load_attempts;
    return NULL;
}

void APIObjectRegisterAnimRedirect(int (*callback)(CHARACTERANIM_CONFIG *, char *)) {
    RedirectAnimFn = callback;
}

void APILoadCharacterModels(APICHARACTERMODELLIST *list, int area_animation, VARIPTR *buffer, VARIPTR buffer_end, int area_models) {
    char animation_extension[10];
    char deformation_extension[10];
    char path[0x100];
    char directory[0x40];
    char directory_pack[0x100];
    char model_pack[0x100];
    char pak_path[0x100];
    CHARACTER_MODEL_LAYERS *model;
    CHARACTERDATA *character;
    CHARACTERANIM_CONFIG *animation;
    int model_index;
    int animation_id;
    int model_id;
    int loaded;
    int i;
    int item;
    void *pak;
    i16 player_model;
    APICHARSYS *system;
    strcpy(animation_extension, ".an3");
    strcpy(deformation_extension, ".bsa");
    if (append == 0) {
        for (i = 0; i < apicharsys->character_count; ++i) {
            if ((apicharsys->char_data[i].model_flags & 2) == 0) {
                apicharsys->playermodelids[i] = -1;
            }
        }
        model = apicharsys->models;
        for (model_index = 0; model_index < apicharsys->permanent_model_count; ++model_index, ++model) {
            for (animation_id = 0; animation_id < apicharsys->model_id_capacity; ++animation_id) {
                if ((model->model_data_b[animation_id] != NULL || model->model_data_c[animation_id] != NULL) &&
                    (model->animation_configs[animation_id]->flags & CHARANIM_AREA) == 0) {
                    model->animation_configs[animation_id] = NULL;
                    model->model_data_b[animation_id] = NULL;
                    model->model_data_c[animation_id] = NULL;
                }
            }
        }
        for (model_index = apicharsys->permanent_model_count; model_index < apicharsys->model_capacity; ++model_index, ++model) {
            model->hierarchy = NULL;
        }
        apicharsys->loaded_model_count = apicharsys->permanent_model_count;
    }
    append = 0;
    if (list == NULL) {
        return;
    }
    while ((model_id = list->model_id) != -1 && apicharsys->loaded_model_count < apicharsys->model_capacity) {
        character = (CHARACTERDATA *)&apicharsys->char_data[model_id];
        NuStrCpy(directory, "chars\\");
        NuStrCat(directory, character->dir);
        NuStrCat(directory, "\\");
        loaded = 0;
        player_model = apicharsys->playermodelids[model_id];
        system = apicharsys;
        if (player_model != -1) {
            model = &system->models[player_model];
        } else {
            model = &apicharsys->models[apicharsys->loaded_model_count];
            APICharacterModelReset(model);
            NuStrCpy(path, directory);
            NuStrCpy(directory_pack, directory);
            NuStrCat(path, character->name);
            NuStrCat(directory_pack, character->dir);
            NuStrCpy(model_pack, path);
            NuStrCat(model_pack, ".fpk");
            NuStrCat(directory_pack, ".fpk");
            NuStrCat(path, ".ghg");
            model->hierarchy = NuGHGRead(path, buffer, buffer_end);
            if (model->hierarchy == NULL) {
                ++list;
                continue;
            }
            for (i = 0; i < 16; ++i) {
                model->points_of_interest[i] = NuHGobjGetPOI(model->hierarchy, (unsigned char)i);
            }
            loaded = 1;
        }
        animation = area_models != 0 && list->count != 0 ? ((CHARACTERDATA *)&apicharsys->char_data[model_id])->animations : NULL;
        pak = NULL;
        if (nopakfile == 0) {
            NuStrCpy(pak_path, directory_pack);
            pak = NuFilePakLoad(pak_path, buffer, buffer_end, 16);
            if (pak == NULL) {
                NuStrCpy(pak_path, model_pack);
                pak = NuFilePakLoad(model_pack, buffer, buffer_end, 16);
            }
        }
        if (pak != NULL) {
            for (; animation != NULL && animation->name != NULL; ++animation) {
                if ((animation->flags & CHARANIM_NO_LOAD) == 0 && ((area_animation != 0 && (animation->flags & CHARANIM_AREA) != 0) ||
                                                                   (area_animation == 0 && (animation->flags & CHARANIM_AREA) == 0))) {
                    if ((animation->flags & CHARANIM_LOAD) != 0 && model->model_data_b[animation->action_id] == NULL) {
                        if (RedirectAnimFn == NULL || RedirectAnimFn(animation, path) == 0) {
                            NuStrCpy(path, directory);
                            NuStrCat(path, animation->name);
                        }
                        NuStrCat(path, animation_extension);
                        item = NuFilePakGetItem(pak, path);
                        if (item != 0) {
                            NuFilePakSetItemRequired(pak, item, 1);
                        }
                    }
                    if ((animation->flags & CHARANIM_BSA) != 0 && model->model_data_c[animation->action_id] == NULL) {
                        if (RedirectAnimFn == NULL || RedirectAnimFn(animation, path) == 0) {
                            NuStrCpy(path, directory);
                            NuStrCat(path, animation->name);
                        }
                        NuStrCat(path, deformation_extension);
                        item = NuFilePakGetItem(pak, path);
                        if (item != 0) {
                            NuFilePakSetItemRequired(pak, item, 1);
                        }
                    }
                }
            }
            buffer->intaddr -= NuFilePakCondense(pak);
            animation = area_models != 0 && list->count != 0 ? ((CHARACTERDATA *)&apicharsys->char_data[model_id])->animations : NULL;
            for (; animation != NULL && animation->name != NULL; ++animation) {
                if ((animation->flags & CHARANIM_NO_LOAD) == 0 && ((area_animation != 0 && (animation->flags & CHARANIM_AREA) != 0) ||
                                                                   (area_animation == 0 && (animation->flags & CHARANIM_AREA) == 0))) {
                    if ((animation->flags & CHARANIM_LOAD) != 0 && model->model_data_b[animation->action_id] == NULL) {
                        void *data;
                        int size;
                        if (RedirectAnimFn == NULL || RedirectAnimFn(animation, path) == 0) {
                            NuStrCpy(path, directory);
                            NuStrCat(path, animation->name);
                        }
                        NuStrCat(path, animation_extension);
                        item = NuFilePakGetItem(pak, path);
                        if (item != 0 && NuFilePakGetItemInfo(pak, item, &data, &size) != 0) {
                            int pointer_block = 0;
                            ANI3_ANIMHEADER *joint = (ANI3_ANIMHEADER *)((unsigned char *)data + 4);
                            API_ANIMATION_CACHE *entry;
                            if (joint->Version == 0x414e4935) {
                                pointer_block = 1;
                            } else {
                                joint = data;
                            }
                            if (joint->FixedUp == 0) {
                                if (pointer_block) {
                                    NuPtrBlockFix(data);
                                } else {
                                    NuAnimData2Fixup(size, (NUANIMDATAHDR **)&data);
                                }
                                joint->FixedUp = 1;
                            }
                            entry = &apicharsys->animations[apicharsys->loaded_animation_count];
                            if (apicharsys->loaded_animation_count < apicharsys->animation_capacity) {
                                NuStrCpy(entry->path, path);
                                entry->animation = joint;
                                if (area_animation != 0) {
                                    ++apicharsys->area_animation_count;
                                }
                                ++apicharsys->loaded_animation_count;
                                ++apicharsys->animation_load_attempts;
                            } else {
                                ++apicharsys->animation_load_attempts;
                                joint = NULL;
                            }
                            model->model_data_b[animation->action_id] = joint;
                            model->animation_configs[animation->action_id] = animation;
                        }
                    }
                    if ((animation->flags & CHARANIM_BSA) != 0 && model->model_data_c[animation->action_id] == NULL) {
                        void *data;
                        int size;
                        if (RedirectAnimFn == NULL || RedirectAnimFn(animation, path) == 0) {
                            NuStrCpy(path, directory);
                            NuStrCat(path, animation->name);
                        }
                        NuStrCat(path, deformation_extension);
                        item = NuFilePakGetItem(pak, path);
                        if (item != 0 && NuFilePakGetItemInfo(pak, item, &data, &size) != 0) {
                            model->model_data_c[animation->action_id] = LoadAnimFromPAK(path, area_animation, data, size);
                            if (model->model_data_c[animation->action_id] != NULL) {
                                model->animation_configs[animation->action_id] = animation;
                            }
                        }
                    }
                }
                if ((animation->flags & CHARANIM_BSA) != 0 && model->model_data_c[animation->action_id] == NULL) {
                    NuStrCpy(path, directory);
                    NuStrCat(path, animation->name);
                    NuStrCat(path, ".bsa");
                    model->model_data_c[animation->action_id] = LoadAnim(path, area_animation, buffer, buffer_end);
                    if (model->model_data_c[animation->action_id] != NULL) {
                        model->animation_configs[animation->action_id] = animation;
                    }
                }
            }
        } else {
            for (; animation != NULL && animation->name != NULL; ++animation) {
                if ((animation->flags & CHARANIM_NO_LOAD) == 0 && ((area_animation != 0 && (animation->flags & CHARANIM_AREA) != 0) ||
                                                                   (area_animation == 0 && (animation->flags & CHARANIM_AREA) == 0))) {
                    if ((animation->flags & CHARANIM_LOAD) != 0 && model->model_data_b[animation->action_id] == NULL) {
                        if (RedirectAnimFn == NULL || RedirectAnimFn(animation, path) == 0) {
                            NuStrCpy(path, directory);
                            NuStrCat(path, animation->name);
                        }
                        NuStrCat(path, animation_extension);
                        if (NuFileExists(path) != 0) {
                            model->model_data_b[animation->action_id] = LoadAnim(path, area_animation, buffer, buffer_end);
                        }
                        if (model->model_data_b[animation->action_id] != NULL) {
                            model->animation_configs[animation->action_id] = animation;
                        }
                    }
                    if ((animation->flags & CHARANIM_BSA) != 0 && model->model_data_c[animation->action_id] == NULL) {
                        NuStrCpy(path, directory);
                        NuStrCat(path, animation->name);
                        NuStrCat(path, ".bsa");
                        model->model_data_c[animation->action_id] = LoadAnim(path, area_animation, buffer, buffer_end);
                        if (model->model_data_c[animation->action_id] != NULL) {
                            model->animation_configs[animation->action_id] = animation;
                        }
                    }
                }
            }
        }
        if (loaded != 0) {
            model->model_id = (i16)model_id;
            model->area = area_models != 0 && list->count != 0;
            apicharsys->playermodelids[model_id] = (i16)apicharsys->loaded_model_count;
            if (area_animation != 0) {
                ++apicharsys->permanent_model_count;
                character->model_flags |= 2;
            }
            ++apicharsys->loaded_model_count;
        }
        ++list;
    }
}

CHARACTER_MODEL_LAYERS *APICharacterLoaded(int character_id) {
    i16 model_id;
    model_id = apicharsys->playermodelids[character_id];
    if (model_id != -1) {
        return &apicharsys->models[model_id];
    }
    return NULL;
}

void APIDumpCharacterModels(int mode) {
    int model_index;
    if (mode != 0) {
        model_index = 0;
    } else {
        model_index = apicharsys->permanent_model_count;
    }
    while (model_index < apicharsys->loaded_model_count) {
        if (apicharsys->models[model_index].hierarchy != NULL) {
            NuHGobjDestroy(apicharsys->models[model_index].hierarchy);
        }
        ++model_index;
    }
}

i16 FindAnimIX(CHARACTERDATA *character, char *name) {
    CHARACTERANIM_CONFIG *animation;
    if (character != NULL) {
        animation = character->animations;
        if (animation != NULL) {
            do {
                if (animation->name == NULL) {
                    break;
                }
                if (NuStrICmp(name, animation->name) == 0) {
                    return animation->action_id;
                }
                ++animation;
            } while (animation != NULL);
        }
    }
    return -1;
}

float AnimDuration(int character_id, int animation, float start_frame, float end_frame, int subtract_blend_out) {
    i16 model_id;
    CHARACTER_MODEL_LAYERS *model;
    CHARACTERANIM_CONFIG *animation_info;
    float duration;
    if (character_id < 0 || character_id >= apicharsys->character_count) {
        return 0.0f;
    }
    if (animation < 0 || animation >= apicharsys->model_id_capacity) {
        return 0.0f;
    }
    model_id = apicharsys->playermodelids[character_id];
    if (model_id == -1) {
        return 0.0f;
    }
    model = &apicharsys->models[model_id];
    if (model->model_data_b[animation] == NULL) {
        return 0.0f;
    }
    duration = NuAnimEndFrame(model->model_data_b[animation]);
    if (start_frame >= 1.0f && start_frame < duration) {
        if (end_frame >= 1.0f && end_frame < duration && end_frame > start_frame) {
            duration = end_frame - start_frame;
        } else {
            duration -= start_frame;
        }
    } else if (end_frame >= 1.0f && end_frame < duration && end_frame > start_frame) {
        duration = end_frame - 1.0f;
    } else {
        duration -= 1.0f;
    }
    animation_info = model->animations[animation];
    duration = 1.0f / (animation_info->playback_rate / 30.0f) * (1.0f / 30.0f) * duration;
    animduration_blendouttime = animation_info->blend_out_time;
    if (subtract_blend_out) {
        duration -= animduration_blendouttime;
    }
    return duration;
}

int PCBuildModelLayerList(CHARACTER_MODEL_LAYERS *model, i16 *indices, unsigned int mask) {
    int count;
    unsigned int bit;
    int index;
    if (model == NULL) {
        return 0;
    }
    count = 0;
    bit = 1;
    for (index = 0; index < 32 && model->hierarchy->num_layers > index; ++index, bit <<= 1) {
        if ((mask & bit) != 0) {
            *indices++ = (i16)index;
            ++count;
        }
    }
    return count;
}

void PCStoreModelLocatorCoordinates(struct CHARACTER_MODEL_LAYERS *model, NUMTX *world_matrix, NUMTX *joint_matrices, NUVEC *positions,
                                    NUMTX *matrices) {
    int index;
    NUMTX result;
    if (positions == NULL && matrices == NULL) {
        return;
    }
    for (index = 0; index < 16; ++index) {
        if (model->points_of_interest[index] != NULL) {
            NuHGobjPOIMtx(model->hierarchy, (unsigned char)index, world_matrix, joint_matrices, &result);
            if (positions != NULL) {
                memcpy(&positions[index], &result._30, sizeof(NUVEC));
            }
            if (matrices != NULL) {
                memcpy(&matrices[index], &result, sizeof(result));
            }
        }
    }
}

void EvalModelAnim(CHARACTER_MODEL_LAYERS *model, ANIMPACKET *packet, NUMTX *world_matrix, NUMTX *joint_matrices,
                   DEFORMERWEIGHTSARRAY ***dwa_output, NUVEC *locator_positions, NUMTX *locator_matrices, unsigned int layer_mask) {
    i16 render_indices[32];
    int render_count = PCBuildModelLayerList(model, render_indices, layer_mask);
    if (render_count < 1) {
        return;
    }
    if (dwa_output != NULL) {
        if (packet->blending != 0 && packet->blend_source_animation >= 0 &&
            packet->blend_source_animation < apicharsys->model_id_capacity && model->model_data_c[packet->blend_source_animation] != NULL &&
            packet->blend_target_animation >= 0 && packet->blend_target_animation < apicharsys->model_id_capacity &&
            model->model_data_c[packet->blend_target_animation] != NULL) {
            *dwa_output = NuHGobjEvalDwaBlend2(render_count, render_indices, model->model_data_c[packet->blend_source_animation],
                                               packet->blend_source_time, model->model_data_c[packet->blend_target_animation],
                                               packet->blend_target_time, packet->blend_elapsed / packet->blend_duration);
        } else if (packet->blending != 0 && packet->blend_target_animation >= 0 &&
                   packet->blend_target_animation < apicharsys->model_id_capacity &&
                   model->model_data_c[packet->blend_target_animation] != NULL) {
            *dwa_output = NuHGobjEvalDwa2(render_count, render_indices, model->model_data_c[packet->blend_target_animation],
                                          packet->blend_target_time);
        } else if (packet->blending != 0 && packet->blend_source_animation >= 0 &&
                   packet->blend_source_animation < apicharsys->model_id_capacity &&
                   model->model_data_c[packet->blend_source_animation] != NULL) {
            *dwa_output = NuHGobjEvalDwa2(render_count, render_indices, model->model_data_c[packet->blend_source_animation],
                                          packet->blend_source_time);
        } else if (packet->blending == 0 && packet->animation_index >= 0 && packet->animation_index < apicharsys->model_id_capacity &&
                   model->model_data_c[packet->animation_index] != NULL) {
            *dwa_output = NuHGobjEvalDwa2(render_count, render_indices, model->model_data_c[packet->animation_index], packet->current_time);
        } else {
            *dwa_output = NULL;
        }
    }
    if (packet->blending != 0 && packet->blend_source_animation >= 0 && packet->blend_source_animation < apicharsys->model_id_capacity &&
        model->model_data_b[packet->blend_source_animation] != NULL && packet->blend_target_animation >= 0 &&
        packet->blend_target_animation < apicharsys->model_id_capacity && model->model_data_b[packet->blend_target_animation] != NULL) {
        NuHGobjEvalAnimBlend2(model->hierarchy, model->model_data_b[packet->blend_source_animation], packet->blend_source_time,
                              model->model_data_b[packet->blend_target_animation], packet->blend_target_time,
                              packet->blend_elapsed / packet->blend_duration, 0, NULL, joint_matrices);
    } else if (packet->blending != 0 && packet->blend_target_animation >= 0 &&
               packet->blend_target_animation < apicharsys->model_id_capacity &&
               model->model_data_b[packet->blend_target_animation] != NULL) {
        NuHGobjEvalAnim2(model->hierarchy, model->model_data_b[packet->blend_target_animation], packet->blend_target_time, 0, NULL,
                         joint_matrices);
    } else if (packet->blending != 0 && packet->blend_source_animation >= 0 &&
               packet->blend_source_animation < apicharsys->model_id_capacity &&
               model->model_data_b[packet->blend_source_animation] != NULL) {
        NuHGobjEvalAnim2(model->hierarchy, model->model_data_b[packet->blend_source_animation], packet->blend_source_time, 0, NULL,
                         joint_matrices);
    } else if (packet->blending == 0 && packet->animation_index >= 0 && packet->animation_index < apicharsys->model_id_capacity &&
               model->model_data_b[packet->animation_index] != NULL) {
        NuHGobjEvalAnim2(model->hierarchy, model->model_data_b[packet->animation_index], packet->current_time, 0, NULL, joint_matrices);
    } else {
        NuHGobjEval(model->hierarchy, 0, NULL, joint_matrices);
    }
    PCStoreModelLocatorCoordinates(model, world_matrix, joint_matrices, locator_positions, locator_matrices);
}

float BlendTimeBetweenAnims(CHARACTER_MODEL_LAYERS *model, int source_animation, int target_animation) {
    float time;
    if (model->animation_configs[source_animation] == NULL) {
        return 0.0f;
    }
    if (model->animation_configs[target_animation] == NULL) {
        return 0.0f;
    }
    time = model->animation_configs[target_animation]->blend_in_time;
    if (model->animation_configs[source_animation]->blend_out_time < time) {
        time = model->animation_configs[source_animation]->blend_out_time;
    }
    return time;
}

void ResetAnimPacket(ANIMPACKET *packet, int animation) {
    if (packet == NULL) {
        return;
    }
    packet->animation_index = packet->previous_animation = packet->requested_animation = animation;
    packet->current_time = packet->blend_target_time = packet->previous_time = 1.0f;
    packet->blending = 0;
    packet->flags = 4;
    packet->overlay_animation = -1;
    packet->reversed_4e = 0;
    packet->reversed_4c = 0;
    packet->reversed_4d = 0;
}

void SetAnimTimeRandom(CHARACTER_MODEL_LAYERS *model, ANIMPACKET *packet) {
    float duration;
    if (model == NULL || packet == NULL) {
        return;
    }
    if (model->action_animations[packet->requested_animation] != NULL) {
        duration = NuAnimEndFrame(model->action_animations[packet->requested_animation]) - 1.0f;
        packet->current_time = NuRandFloat() * duration + 1.0f;
    }
}

static float UpdateAnimTimer(CHARACTER_MODEL_LAYERS *model, ANIMPACKET *packet, i16 animation, float time, float frame_step,
                             float movement_speed, int report_events, unsigned char *reversed, int backwards, float backwards_multiplier) {
    int looped = 0;
    float rate = model->animation_configs[animation]->playback_rate;
    float reference_speed = model->animation_configs[animation]->movement_speed;
    if (reference_speed > 0.0f) {
        float rate_cap;
        rate *= movement_speed / reference_speed;
        rate_cap = model->animation_configs[animation]->movement_rate_cap;
        if (rate < 0.0f) {
            if (rate_cap < 0.0f && rate < rate_cap) {
                rate = rate_cap;
            }
        } else if (rate_cap > 0.0f && rate > rate_cap) {
            rate = rate_cap;
        }
    }
    if (*reversed != 0) {
        rate *= -(frame_step * backwards_multiplier) / 30.0f;
    } else {
        rate *= frame_step / 30.0f;
    }
    time += rate;
    {
        const float end_frame = NuAnimEndFrame(model->model_data_b[animation]);

        if (rate < 0.0f) {
            if (report_events) {
                packet->flags |= 0x08;
            }
            if (time < 1.0f) {
                if ((model->animation_configs[animation]->flags & CHARANIM_CYCLE) != 0) {
                    if (end_frame > 1.0f) {
                        while (time < 1.0f) {
                            time += end_frame - 1.0f;
                        }
                    } else {
                        time = 1.0f;
                    }
                    if (report_events) {
                        packet->flags |= 0x02;
                    }
                    looped = 1;
                } else {
                    time = 1.0f;
                    if (report_events) {
                        packet->flags |= 0x01;
                    }
                }
            }
        } else {
            if (time > end_frame) {
                if ((model->animation_configs[animation]->flags & CHARANIM_CYCLE) != 0) {
                    if (end_frame > 1.0f) {
                        while (time > end_frame) {
                            time -= end_frame - 1.0f;
                        }
                    } else {
                        time = 1.0f;
                    }
                    if (report_events) {
                        packet->flags |= 0x02;
                    }
                    looped = 1;
                } else {
                    time = end_frame;
                    if (report_events) {
                        packet->flags |= 0x01;
                    }
                }
            }
        }
    }

    if (looped) {
        if (*reversed != 0 && backwards == 0) {
            *reversed = 0;
        } else if (*reversed == 0 && backwards != 0 && (model->animation_configs[animation]->flags & CHARANIM_CAN_PLAY_BACKWARDS) != 0) {
            *reversed = 1;
        }
    }
    return time;
}

void UpdateAnimPacket(CHARACTER_MODEL_LAYERS *model, ANIMPACKET *packet, float frame_step, float movement_speed, float blend_step,
                      float backwards_multiplier) {
    int backwards = 0;
    int interrupted_reversed = 0;
    int interrupted = 0;
    int paused;
    int force_restart;
    if (movement_speed < 0.0f) {
        backwards = 1;
        movement_speed = -movement_speed;
    }

    if (model == NULL || packet == NULL) {
        return;
    }

    paused = packet->flags & 0x10;
    force_restart = packet->flags & 0x80;
    packet->flags = 0;
    if (packet->blending != 0) {
        packet->previous_time = packet->blend_target_time;
    } else {
        packet->previous_time = packet->current_time;
    }
    if (frame_step == 0.0f) {
        packet->flags |= 0x20;
        return;
    }

    if (packet->overlay_animation == -1) {
        int transition; // 0: keep playing, 1: start the requested animation, 2: only adopt its index
        if (packet->blending != 0) {
            if (packet->requested_animation != -1 && packet->requested_animation != packet->blend_target_animation &&
                model->model_data_b[packet->requested_animation] != NULL &&
                model->animation_configs[packet->requested_animation]->blend_in_time == 0.0f) {
                packet->animation_index = packet->requested_animation;
                if (backwards != 0 && model->model_data_b[packet->animation_index] != NULL &&
                    (model->animation_configs[packet->animation_index]->flags & CHARANIM_CAN_PLAY_BACKWARDS) != 0) {
                    packet->reversed_4e = 1;
                    packet->current_time = NuAnimEndFrame(model->model_data_b[packet->animation_index]);
                } else {
                    packet->reversed_4e = 0;
                    packet->current_time = 1.0f;
                }
                packet->blending = 0;
                packet->previous_time = packet->current_time;
                packet->flags |= 0x04;
                transition = 0;
            } else {
                packet->blend_elapsed += blend_step;
                if (packet->blend_elapsed >= packet->blend_duration) {
                    packet->blending = 0;
                    packet->animation_index = packet->blend_target_animation;
                    packet->current_time = packet->blend_target_time;
                    packet->reversed_4e = packet->reversed_4d;
                    packet->flags |= 0x40;
                    transition = 0;
                } else if (AnimBlendMode == 1 && packet->requested_animation != packet->blend_target_animation) {
                    if (model->model_data_b[packet->requested_animation] != NULL) {
                        if (packet->blend_elapsed < packet->blend_duration * 0.5f) {
                            packet->previous_animation = packet->blend_source_animation;
                            interrupted_reversed = (signed char)packet->reversed_4c;
                            interrupted = 1;
                        } else {
                            packet->previous_animation = packet->blend_target_animation;
                            interrupted_reversed = (signed char)packet->reversed_4d;
                            packet->blend_source_time = packet->blend_target_time;
                            interrupted = 1;
                        }
                        transition = 1;
                    } else {
                        transition = 0;
                    }
                } else {
                    transition = 0;
                }
            }
        } else if (packet->requested_animation != packet->previous_animation) {
            transition = 1;
        } else if (force_restart != 0 && packet->requested_animation == packet->animation_index &&
                   model->model_data_b[packet->animation_index] != NULL) {
            transition = 1;
        } else {
            transition = 2;
        }
        if (transition == 1) {
            if (packet->previous_animation != -1 && packet->requested_animation != -1 &&
                model->model_data_b[packet->previous_animation] != NULL && model->model_data_b[packet->requested_animation] != NULL &&
                model->animation_configs[packet->previous_animation]->blend_out_time > blend_step &&
                model->animation_configs[packet->requested_animation]->blend_in_time > blend_step) {
                packet->blending = 1;
                packet->blend_source_animation = packet->previous_animation;
                packet->reversed_4c = (unsigned char)interrupted_reversed;
                packet->blend_target_animation = packet->requested_animation;
                if (interrupted == 0) {
                    packet->blend_source_time = packet->current_time;
                }
                packet->reversed_4c = packet->reversed_4e;

                // End-frame callbacks can change the animation entries and packet indices.
                if ((model->animation_configs[packet->blend_source_animation]->flags & CHARANIM_CYCLE) != 0 &&
                    (model->animation_configs[packet->blend_target_animation]->flags & CHARANIM_CYCLE) != 0 &&
                    model->animation_configs[packet->blend_source_animation]->playback_rate ==
                        model->animation_configs[packet->blend_target_animation]->playback_rate &&
                    NuAnimEndFrame(model->model_data_b[packet->blend_source_animation]) ==
                        NuAnimEndFrame(model->model_data_b[packet->blend_target_animation])) {
                    packet->blend_target_time = packet->blend_source_time;
                    if (backwards != 0 && model->model_data_b[packet->blend_target_animation] != NULL &&
                        (model->animation_configs[packet->blend_target_animation]->flags & CHARANIM_CAN_PLAY_BACKWARDS) != 0) {
                        packet->reversed_4d = 1;
                    } else {
                        packet->reversed_4d = 0;
                    }
                } else if (backwards != 0 && model->model_data_b[packet->blend_target_animation] != NULL &&
                           (model->animation_configs[packet->blend_target_animation]->flags & CHARANIM_CAN_PLAY_BACKWARDS) != 0) {
                    packet->reversed_4d = 1;
                    packet->blend_target_time = NuAnimEndFrame(model->model_data_b[packet->blend_target_animation]);
                } else {
                    packet->reversed_4d = 0;
                    packet->blend_target_time = 1.0f;
                }
                packet->blend_elapsed = 0.0f;
                packet->blend_duration = model->animation_configs[packet->blend_target_animation]->blend_in_time;
                if (model->animation_configs[packet->blend_source_animation]->blend_out_time < packet->blend_duration) {
                    packet->blend_duration = model->animation_configs[packet->blend_source_animation]->blend_out_time;
                }
            } else {
                packet->animation_index = packet->requested_animation;
                if (backwards != 0 && model->model_data_b[packet->animation_index] != NULL &&
                    (model->animation_configs[packet->animation_index]->flags & CHARANIM_CAN_PLAY_BACKWARDS) != 0) {
                    packet->reversed_4e = 1;
                    packet->current_time = NuAnimEndFrame(model->model_data_b[packet->animation_index]);
                } else {
                    packet->reversed_4e = 0;
                    packet->current_time = 1.0f;
                }
                packet->blending = 0;
                packet->previous_time = packet->current_time;
            }
            packet->flags |= 0x04;
        } else if (transition == 2) {
            packet->animation_index = packet->requested_animation;
            packet->blending = 0;
        }
    }

    // End-frame services can change overlay state; it is reloaded here.
    if (packet->overlay_animation != -1) {
        if (model->model_data_b[packet->requested_animation] != NULL && model->model_data_b[packet->overlay_animation] != NULL) {
            packet->blend_source_time = UpdateAnimTimer(model, packet, packet->requested_animation, packet->blend_source_time, frame_step,
                                                        movement_speed, 0, &packet->reversed_4c, backwards, backwards_multiplier);
            packet->blend_target_time = UpdateAnimTimer(model, packet, packet->overlay_animation, packet->blend_target_time, frame_step,
                                                        movement_speed, 1, &packet->reversed_4d, backwards, backwards_multiplier);
        }
    } else if (packet->blending != 0) {
        if (model->model_data_b[packet->blend_source_animation] != NULL && model->model_data_b[packet->blend_target_animation] != NULL) {
            packet->blend_source_time =
                UpdateAnimTimer(model, packet, packet->blend_source_animation, packet->blend_source_time, frame_step, movement_speed, 0,
                                &packet->reversed_4c, backwards, backwards_multiplier);
            packet->blend_target_time =
                UpdateAnimTimer(model, packet, packet->blend_target_animation, packet->blend_target_time, frame_step, movement_speed, 1,
                                &packet->reversed_4d, backwards, backwards_multiplier);
        }
    } else if (packet->animation_index != -1 && model->model_data_b[packet->animation_index] != NULL) {
        if (paused != 0) {
            frame_step = 0.0f;
        }
        packet->current_time = UpdateAnimTimer(model, packet, packet->animation_index, packet->current_time, frame_step, movement_speed, 1,
                                               &packet->reversed_4e, backwards, backwards_multiplier);
    } else {
        ResetAnimPacket(packet, -1);
    }
}

float *AnimPlaying(ANIMPACKET *packet, int animation, int target, int source) {
    if (packet->blending != 0) {
        if (target != 0 && packet->blend_target_animation == animation) {
            return &packet->blend_target_time;
        }
        if (source != 0 && packet->blend_source_animation == animation) {
            return &packet->blend_source_time;
        }
    } else if (packet->animation_index == animation) {
        return &packet->current_time;
    }
    return NULL;
}

int CurrentAnim(ANIMPACKET *packet) {
    if (packet->blending != 0) {
        return packet->blend_target_animation;
    }
    return packet->animation_index;
}

float AnimSpeed(CHARACTER_MODEL_LAYERS *model, int animation) {
    if (animation != -1 && model->model_data_b[animation] != NULL) {
        return model->animations[animation]->action_speed;
    }
    return 0.0f;
}

float AnimListFrame(CHARACTER_MODEL_LAYERS *model, int animation, int frame) {
    if (model->model_data_b[animation] != NULL && frame >= 0 && frame < 4) {
        return model->animation_configs[animation]->event_frames[frame];
    }
    return 0.0f;
}

float AnimStopFrame(CHARACTER_MODEL_LAYERS *model, int animation) {
    if (model->model_data_b[animation] != NULL) {
        return model->animation_configs[animation]->stop_frame;
    }
    return 0.0f;
}

float *AnimListFrameArray(CHARACTER_MODEL_LAYERS *model, int animation) {
    if (model->model_data_b[animation] != NULL) {
        return model->animation_configs[animation]->event_frames;
    }
    return NULL;
}

void RootFnEx(NUMTX *matrix, void *data, NUVEC *sampled_root, NUVEC *unused_target, NUVEC *translation, float unused_blend, int include_y) {
    GAMEOBJECT *object;

    object = data;

    if (object->previous_animation_root_time > object->anim_packet.current_time) {
        object->previous_animation_root = *sampled_root;
    }

    object->animation_root_delta.x = sampled_root->x - object->previous_animation_root.x;
    if (include_y) {
        object->animation_root_delta.y = sampled_root->y - object->previous_animation_root.y;
    } else {
        object->animation_root_delta.y = 0.0f;
    }
    object->animation_root_delta.z = sampled_root->z - object->previous_animation_root.z;
    NuVecMtxRotate(&object->animation_root_delta, &object->animation_root_delta, &object->transform);
    if (!include_y) {
        object->animation_root_delta.y = 0.0f;
    }

    object->previous_animation_root = *sampled_root;
    object->previous_animation_root_time = object->anim_packet.current_time;

    if (object->anim_packet.requested_animation != -1) {
        CHARACTERANIM_CONFIG *animation;
        NUVEC root_translation;

        animation = object->character_model->animation_configs[object->anim_packet.requested_animation];
        root_translation.x = animation->root_translation.x;
        root_translation.z = animation->root_translation.z;
        matrix->_30 = translation->x + root_translation.x;
        matrix->_32 = translation->z + root_translation.z;
        if (include_y) {
            root_translation.y = object->character_model->animation_configs[object->anim_packet.requested_animation]->root_translation.y;
            matrix->_31 = translation->y + root_translation.y;
        }
    } else {
        matrix->_30 = translation->x;
        if (include_y) {
            matrix->_31 = translation->y;
        }
        matrix->_32 = translation->z;
    }

    if (include_y && object->animation_root_delta.y == 0.0f) {
        object->animation_root_delta.y = 1.0e-11f;
    } else if (object->animation_root_delta.x == 0.0f && object->animation_root_delta.z == 0.0f) {
        object->animation_root_delta.x = 1.0e-11f;
    }
}

void RootFn(NUMTX *matrix, void *data, NUVEC *source_root, NUVEC *target_root, NUVEC *root_delta, float blend) {
    RootFnEx(matrix, data, source_root, target_root, root_delta, blend, 0);
}

void RootFnY(NUMTX *matrix, void *data, NUVEC *source_root, NUVEC *target_root, NUVEC *root_delta, float blend) {
    RootFnEx(matrix, data, source_root, target_root, root_delta, blend, 1);
}

void BlendRootFn(NUMTX *matrix, void *data, NUVEC *source_root, NUVEC *target_root, NUVEC *root_delta, float blend) {
    GAMEOBJECT *object;
    NUVEC blended_offset;
    NUVEC root_motion[2];
    NUVEC root_position[2];
    NUVEC root_offsets[2];

    object = data;

    if ((object->character_model->animation_configs[object->anim_packet.blend_source_animation]->flags & CHARANIM_TRANSLATE) != 0) {
        if (object->previous_animation_root_time > object->anim_packet.blend_source_time ||
            object->character_model->animation_configs[object->anim_packet.blend_source_animation] !=
                object->previous_animation_root_info) {
            object->previous_animation_root = *source_root;
            object->previous_animation_root_info = object->character_model->animation_configs[object->anim_packet.blend_source_animation];
        }

        root_motion[0].x = source_root->x - object->previous_animation_root.x;
        if ((object->character_model->animation_configs[object->anim_packet.blend_source_animation]->flags & 0x200) != 0) {
            root_motion[0].y = source_root->y - object->previous_animation_root.y;
        } else {
            root_motion[0].y = 0.0f;
        }
        root_motion[0].z = source_root->z - object->previous_animation_root.z;
        object->previous_animation_root = *source_root;

        root_position[0].x = 0.0f;
        if ((object->character_model->animation_configs[object->anim_packet.blend_source_animation]->flags & 0x200) != 0) {
            root_position[0].y = 0.0f;
        } else {
            root_position[0].y = source_root->y;
        }
        root_position[0].z = 0.0f;
        object->previous_animation_root_time = object->anim_packet.blend_source_time;
    } else {
        root_motion[0].x = root_motion[0].y = root_motion[0].z = 0.0f;
        root_position[0] = *source_root;
        object->previous_animation_root_time = 3.4028235e38f;
    }

    root_offsets[0].x = object->character_model->animation_configs[object->anim_packet.blend_source_animation]->root_translation.x;
    root_offsets[0].y = object->character_model->animation_configs[object->anim_packet.blend_source_animation]->root_translation.y;
    root_offsets[0].z = object->character_model->animation_configs[object->anim_packet.blend_source_animation]->root_translation.z;

    if ((object->character_model->animation_configs[object->anim_packet.blend_target_animation]->flags & CHARANIM_TRANSLATE) != 0) {
        if (object->previous_blend_target_root_time > object->anim_packet.blend_target_time ||
            object->character_model->animation_configs[object->anim_packet.blend_target_animation] !=
                object->previous_blend_target_root_info) {
            object->previous_blend_target_root = *target_root;
            object->previous_blend_target_root_info =
                object->character_model->animation_configs[object->anim_packet.blend_target_animation];
        }

        root_motion[1].x = target_root->x - object->previous_blend_target_root.x;
        if ((object->character_model->animation_configs[object->anim_packet.blend_target_animation]->flags & 0x200) != 0) {
            root_motion[1].y = target_root->y - object->previous_blend_target_root.y;
        } else {
            root_motion[1].y = 0.0f;
        }
        root_motion[1].z = target_root->z - object->previous_blend_target_root.z;
        object->previous_blend_target_root = *target_root;

        root_position[1].x = 0.0f;
        if ((object->character_model->animation_configs[object->anim_packet.blend_target_animation]->flags & 0x200) != 0) {
            root_position[1].y = 0.0f;
        } else {
            root_position[1].y = target_root->y;
        }
        root_position[1].z = 0.0f;
        object->previous_blend_target_root_time = object->anim_packet.blend_target_time;
    } else {
        root_motion[1].x = root_motion[1].y = root_motion[1].z = 0.0f;
        root_position[1] = *target_root;
        object->previous_blend_target_root_time = 3.4028235e38f;
    }

    root_offsets[1].x = object->character_model->animation_configs[object->anim_packet.blend_target_animation]->root_translation.x;
    root_offsets[1].y = object->character_model->animation_configs[object->anim_packet.blend_target_animation]->root_translation.y;
    root_offsets[1].z = object->character_model->animation_configs[object->anim_packet.blend_target_animation]->root_translation.z;
    NuVecLerp((NUVEC *)&matrix->_30, &root_position[1], &root_position[0], blend);

    NuVecLerp(&blended_offset, &root_offsets[1], &root_offsets[0], blend);
    root_delta->x += blended_offset.x;
    root_delta->y += blended_offset.y;
    root_delta->z += blended_offset.z;
    NuMtxTranslate(matrix, root_delta);

    NuVecMtxRotate(&root_motion[0], &root_motion[0], &object->transform);
    if ((object->character_model->animation_configs[object->anim_packet.blend_source_animation]->flags & 0x200) == 0) {
        root_motion[0].y = 0.0f;
    }
    NuVecMtxRotate(&root_motion[1], &root_motion[1], &object->transform);
    if ((object->character_model->animation_configs[object->anim_packet.blend_target_animation]->flags & 0x200) == 0) {
        root_motion[1].y = 0.0f;
    }
    NuVecLerp(&object->animation_root_delta, &root_motion[1], &root_motion[0], blend);

    if (((object->character_model->animation_configs[object->anim_packet.blend_source_animation]->flags & 0x200) != 0 ||
         (object->character_model->animation_configs[object->anim_packet.blend_target_animation]->flags & 0x200) != 0) &&
        object->animation_root_delta.y == 0.0f) {
        object->animation_root_delta.y = 1.0e-11f;
    } else if (object->animation_root_delta.x == 0.0f && object->animation_root_delta.y == 0.0f && object->animation_root_delta.z == 0.0f) {
        object->animation_root_delta.x = 1.0e-11f;
    }
}

void NuHGobjRestoreEvaluation(void) {
    if (Temphgobj != NULL) {
        Temphgobj->num_joints = TempNumJoints;
        Temphgobj = NULL;
    }
}

void APITransparentInit(void) {
    APITrans_Mtl[0] = NuMtlCreate(1);
    APITrans_Mtl[0]->attrib.utc = 1;
    APITrans_Mtl[0]->attrib.vtc = 1;
    APITrans_Mtl[0]->diffuse.r = 0.0f;
    APITrans_Mtl[0]->diffuse.g = 0.0f;
    APITrans_Mtl[0]->diffuse.b = 0.0f;
    APITrans_Mtl[0]->alpha = 1.0f;
    APITrans_Mtl[0]->attrib.alpha = 2;
    APITrans_Mtl[0]->attrib.zmode = 0;
    APITrans_Mtl[0]->attrib.aref = 0;
    APITrans_Mtl[0]->sort_pri = 0x24;
    NuMtlUpdate(APITrans_Mtl[0]);

    APITrans_Mtl[1] = NuMtlCreate(1);
    APITrans_Mtl[1]->attrib.utc = 1;
    APITrans_Mtl[1]->attrib.vtc = 1;
    APITrans_Mtl[1]->diffuse.r = 0.0f;
    APITrans_Mtl[1]->diffuse.g = 0.0f;
    APITrans_Mtl[1]->diffuse.b = 0.0f;
    APITrans_Mtl[1]->alpha = 1.0f;
    APITrans_Mtl[1]->attrib.alpha = 2;
    APITrans_Mtl[1]->attrib.zmode = 1;
    APITrans_Mtl[1]->attrib.aref = 0;
    APITrans_Mtl[1]->sort_pri = 0x24;
    NuMtlUpdate(APITrans_Mtl[1]);
}

void APITransparentCharDraw(NUHGOBJ *hierarchy, NUMTX *world, int render_count, i16 *indices, NUMTX *joints, DEFORMERWEIGHTSARRAY **weights,
                            int render_flags) {
    int six = 0;
    int i;
    int old;

    if (APITrans_Mtl[0] == NULL) {
        return;
    }
    if (render_count > 1) {
        for (i = 0; i < render_count; ++i) {
            if (indices[i] == 6) {
                indices[i] = indices[render_count - 1];
                --render_count;
                six = 1;
                break;
            }
        }
    }
    nurndr_forced_mtl = APITrans_Mtl[0];
    NuSpecialMtlMap(2, APITrans_Mtl);
    old = hierarchy->shadowoff;
    hierarchy->shadowoff = 0;
    NuHGobjRndrMtxDwa(hierarchy, world, render_count, indices, joints, weights, render_flags);
    hierarchy->shadowoff = old;
    NuSpecialMtlMap(0, NULL);
    nurndr_forced_mtl = NULL;
    if (six != 0) {
        indices[render_count] = 6;
    }
}

int APIDrawCharacterModel(CHARACTER_MODEL_LAYERS *model, CHARACTERDATA *character_data, ANIMPACKET *animation, NUMTX *matrix,
                          NUMTX *unused_matrix, NUMTX *reflection_matrix, NUVEC *locator_positions, NUMTX *locator_matrices,
                          GAMEOBJECT *object, unsigned int flags, NUJOINTANIM *joint_overrides, int joint_override_count, int paused,
                          float frame_time, NUMTX *output_matrices, void (*footprint_callback)(void *, GAMEOBJECT *, int, int),
                          APIDEBRISSYS *debris_sys) {
    int result;
    DEFORMERWEIGHTSARRAY **dwa = NULL;
    int evaluate_only = 0;

    drawcharactermodel_locatorsupdated = 0;
    if (model == NULL) {
        return 0;
    }

    if (animation->overlay_animation != -1) {
        if (animation->requested_animation >= 0 && animation->requested_animation < apicharsys->model_id_capacity &&
            model->model_data_b[animation->requested_animation] != NULL && animation->overlay_animation >= 0 &&
            animation->overlay_animation < apicharsys->model_id_capacity && model->model_data_b[animation->overlay_animation] != NULL) {
            if ((model->animation_configs[animation->requested_animation]->flags & 0x220) != 0 ||
                (model->animation_configs[animation->overlay_animation]->flags & 0x220) != 0) {
                evaluate_only = 1;
            }
        }
    } else if (animation->blending != 0 && animation->blend_source_animation >= 0 &&
               animation->blend_source_animation < apicharsys->model_id_capacity &&
               model->model_data_b[animation->blend_source_animation] != NULL && animation->blend_target_animation >= 0 &&
               animation->blend_target_animation < apicharsys->model_id_capacity &&
               model->model_data_b[animation->blend_target_animation] != NULL) {
        if ((model->animation_configs[animation->blend_source_animation]->flags & 0x220) != 0 ||
            (model->animation_configs[animation->blend_target_animation]->flags & 0x220) != 0) {
            evaluate_only = 1;
        }
    } else if (animation->blending != 0 && animation->blend_target_animation >= 0 &&
               animation->blend_target_animation < apicharsys->model_id_capacity &&
               model->model_data_b[animation->blend_target_animation] != NULL) {
        if ((model->animation_configs[animation->blend_target_animation]->flags & 0x220) != 0) {
            evaluate_only = 1;
        }
    } else if (animation->blending != 0 && animation->blend_source_animation >= 0 &&
               animation->blend_source_animation < apicharsys->model_id_capacity &&
               model->model_data_b[animation->blend_source_animation] != NULL) {
        if ((model->animation_configs[animation->blend_source_animation]->flags & 0x220) != 0) {
            evaluate_only = 1;
        }
    } else if (animation->blending == 0 && animation->animation_index >= 0 && animation->animation_index < apicharsys->model_id_capacity &&
               model->model_data_b[animation->animation_index] != NULL) {
        if ((model->animation_configs[animation->animation_index]->flags & 0x220) != 0) {
            evaluate_only = 1;
        }
    }
    result = 0;
    if (matrix == NULL) {
        goto cleanup;
    }

    {
        i16 render_indices[32];
        int render_count;
        int rest_pose;
        int render_flags;

        if ((object == NULL || (object->flags_1f8 & 0x200) == 0) &&
            NuCameraClipTestExtents(&model->hierarchy->min, &model->hierarchy->max, matrix, 0.0f, 0) == 0) {
            if (evaluate_only == 0) {
                goto cleanup;
            }
            evaluate_only = 1;
        } else {
            evaluate_only = 0;
        }
        if (evaluate_only != 0) {
            Temphgobj = model->hierarchy;
            if (Temphgobj != NULL) {
                TempNumJoints = Temphgobj->num_joints;
                Temphgobj->num_joints = 1;
            }
        }

        render_count = PCBuildModelLayerList(model, render_indices, flags);
        if (render_count < 1) {
            goto cleanup;
        }

        if (evaluate_only == 0) {
            if (drawcharactermodel_nobsa == 0 && drawcharactermodel_restpose == 0 && animation->blending != 0 &&
                animation->blend_source_animation >= 0 && animation->blend_source_animation < apicharsys->model_id_capacity &&
                model->model_data_c[animation->blend_source_animation] != NULL && animation->blend_target_animation >= 0 &&
                animation->blend_target_animation < apicharsys->model_id_capacity &&
                model->model_data_c[animation->blend_target_animation] != NULL) {
                dwa = NuHGobjEvalDwaBlend2(render_count, render_indices, model->model_data_c[animation->blend_source_animation],
                                           animation->blend_source_time, model->model_data_c[animation->blend_target_animation],
                                           animation->blend_target_time, animation->blend_elapsed / animation->blend_duration);
            } else if (drawcharactermodel_nobsa == 0 && drawcharactermodel_restpose == 0 && animation->blending != 0 &&
                       animation->blend_target_animation >= 0 && animation->blend_target_animation < apicharsys->model_id_capacity &&
                       model->model_data_c[animation->blend_target_animation] != NULL) {
                dwa = NuHGobjEvalDwa2(render_count, render_indices, model->model_data_c[animation->blend_target_animation],
                                      animation->blend_target_time);
            } else if (drawcharactermodel_nobsa == 0 && drawcharactermodel_restpose == 0 && animation->blending != 0 &&
                       animation->blend_source_animation >= 0 && animation->blend_source_animation < apicharsys->model_id_capacity &&
                       model->model_data_c[animation->blend_source_animation] != NULL) {
                dwa = NuHGobjEvalDwa2(render_count, render_indices, model->model_data_c[animation->blend_source_animation],
                                      animation->blend_source_time);
            } else if (drawcharactermodel_nobsa == 0 && drawcharactermodel_restpose == 0 && animation->blending == 0 &&
                       animation->animation_index >= 0 && animation->animation_index < apicharsys->model_id_capacity &&
                       model->model_data_c[animation->animation_index] != NULL) {
                dwa =
                    NuHGobjEvalDwa2(render_count, render_indices, model->model_data_c[animation->animation_index], animation->current_time);
            } else {
                dwa = NULL;
            }
        }

        // Exact, but this spelling is a guess: every path without an animation evaluates the skeleton once, below.
        rest_pose = 0;
        if (drawcharactermodel_noani == 0 && drawcharactermodel_restpose == 0 && animation->overlay_animation != -1) {
            if (animation->requested_animation >= 0 && animation->requested_animation < apicharsys->model_id_capacity &&
                model->model_data_b[animation->requested_animation] != NULL && animation->overlay_animation >= 0 &&
                animation->overlay_animation < apicharsys->model_id_capacity && model->model_data_b[animation->overlay_animation] != NULL) {
                NuHGobjEvalAnimBlend2(model->hierarchy, model->model_data_b[animation->requested_animation], animation->blend_source_time,
                                      model->model_data_b[animation->overlay_animation], animation->blend_source_time,
                                      *(float *)(animation + 1), joint_override_count, joint_overrides, output_matrices);
            } else {
                rest_pose = 1;
            }
        } else if (drawcharactermodel_noani == 0 && drawcharactermodel_restpose == 0 && animation->blending != 0 &&
                   animation->blend_source_animation >= 0 && animation->blend_source_animation < apicharsys->model_id_capacity &&
                   model->model_data_b[animation->blend_source_animation] != NULL && animation->blend_target_animation >= 0 &&
                   animation->blend_target_animation < apicharsys->model_id_capacity &&
                   model->model_data_b[animation->blend_target_animation] != NULL) {
            if ((model->animation_configs[animation->blend_source_animation]->flags & CHARANIM_TRANSLATE) != 0 ||
                (model->animation_configs[animation->blend_target_animation]->flags & CHARANIM_TRANSLATE) != 0) {
                NuHGobjEvalAnimBlend2Root(model->hierarchy, model->model_data_b[animation->blend_source_animation],
                                          animation->blend_source_time, model->model_data_b[animation->blend_target_animation],
                                          animation->blend_target_time, animation->blend_elapsed / animation->blend_duration,
                                          joint_override_count, joint_overrides, output_matrices, BlendRootFn, object);
            } else {
                NuHGobjEvalAnimBlend2(model->hierarchy, model->model_data_b[animation->blend_source_animation],
                                      animation->blend_source_time, model->model_data_b[animation->blend_target_animation],
                                      animation->blend_target_time, animation->blend_elapsed / animation->blend_duration,
                                      joint_override_count, joint_overrides, output_matrices);
            }
        } else if (drawcharactermodel_noani == 0 && drawcharactermodel_restpose == 0 && animation->blending != 0 &&
                   animation->blend_target_animation >= 0 && animation->blend_target_animation < apicharsys->model_id_capacity &&
                   model->model_data_b[animation->blend_target_animation] != NULL) {
            if ((model->animation_configs[animation->blend_target_animation]->flags & CHARANIM_TRANSLATE) != 0) {
                NuHGobjEvalAnim2Root(model->hierarchy, model->model_data_b[animation->blend_target_animation], animation->blend_target_time,
                                     joint_override_count, joint_overrides, output_matrices,
                                     (model->animation_configs[animation->blend_target_animation]->flags & 0x200) != 0 ? RootFnY : RootFn,
                                     object);
            } else {
                NuHGobjEvalAnim2(model->hierarchy, model->model_data_b[animation->blend_target_animation], animation->blend_target_time,
                                 joint_override_count, joint_overrides, output_matrices);
            }
        } else if (drawcharactermodel_noani == 0 && drawcharactermodel_restpose == 0 && animation->blending != 0 &&
                   animation->blend_source_animation >= 0 && animation->blend_source_animation < apicharsys->model_id_capacity &&
                   model->model_data_b[animation->blend_source_animation] != NULL) {
            if ((model->animation_configs[animation->blend_source_animation]->flags & CHARANIM_TRANSLATE) != 0) {
                NuHGobjEvalAnim2Root(model->hierarchy, model->model_data_b[animation->blend_source_animation], animation->blend_source_time,
                                     joint_override_count, joint_overrides, output_matrices,
                                     (model->animation_configs[animation->blend_source_animation]->flags & 0x200) != 0 ? RootFnY : RootFn,
                                     object);
            } else {
                NuHGobjEvalAnim2(model->hierarchy, model->model_data_b[animation->blend_source_animation], animation->blend_source_time,
                                 joint_override_count, joint_overrides, output_matrices);
            }
        } else if (drawcharactermodel_noani == 0 && drawcharactermodel_restpose == 0 && animation->blending == 0 &&
                   animation->animation_index >= 0 && animation->animation_index < apicharsys->model_id_capacity &&
                   model->model_data_b[animation->animation_index] != NULL) {
            if ((model->animation_configs[animation->animation_index]->flags & CHARANIM_TRANSLATE) != 0) {
                NuHGobjEvalAnim2Root(model->hierarchy, model->model_data_b[animation->animation_index], animation->current_time,
                                     joint_override_count, joint_overrides, output_matrices,
                                     (model->animation_configs[animation->animation_index]->flags & 0x200) != 0 ? RootFnY : RootFn, object);
            } else {
                NuHGobjEvalAnim2(model->hierarchy, model->model_data_b[animation->animation_index], animation->current_time,
                                 joint_override_count, joint_overrides, output_matrices);
            }
        } else {
            rest_pose = 1;
        }
        if (rest_pose) {
            NuHGobjEval(model->hierarchy, joint_override_count, joint_overrides, output_matrices);
        }
        PCStoreModelLocatorCoordinates(model, matrix, output_matrices, locator_positions, locator_matrices);
        drawcharactermodel_locatorsupdated = 1;

        if (locator_matrices != NULL && paused == 0 && character_data != NULL && character_data->effects != NULL) {
            AddAnimEffects(model, character_data, animation, locator_matrices, object, apicharsys->char_data[model->model_id].effects, 0,
                           frame_time, footprint_callback, debris_sys);
        }

        render_flags = object == NULL || (object->flags_1f8 & 0x200) == 0;
        if (object != NULL && apicharsys->set_creature_lights != NULL) {
            apicharsys->set_creature_lights(((APIOBJECT *)(object)));
        }

        if (!evaluate_only) {
            if (object != NULL && (object->flags_1f8 & 0x20000) != 0) {
                APITransparentCharDraw(model->hierarchy, matrix, render_count, render_indices, output_matrices, dwa, render_flags);
            }
            result = NuHGobjRndrMtxDwa(model->hierarchy, matrix, render_count, render_indices, output_matrices, dwa, render_flags);
            if (object != NULL && object->surface_effect_count != 0) {
                int i;
                NUVEC points[16];

                if (object->surface_effect_count > 16) {
                    object->surface_effect_count = 16;
                }

                NuHGobjRndrRandShadowSurfacePoints(model->hierarchy, matrix, output_matrices, object->surface_effect_count, points, 0);
                for (i = 0; i < object->surface_effect_count; ++i) {
                    AddVariableShotDebrisEffect(object->surface_effect_id, &points[i], 1, 0, 0);
                }
                object->surface_effect_count = 0;
            }
            if (reflection_matrix != NULL && pc_hw_feature_10 != 0 && NuRndrFxItemsDisabled() == 0) {
                model->hierarchy->shadowoff = 1;
                if (object == NULL || (object->flags_1f8 & 0x1000) == 0) {
                    g_unk008f8880 = 1;
                }
                NuRndrStartReflectionRender(result);
                NuHGobjRndrMtxDwa(model->hierarchy, reflection_matrix, render_count, render_indices, output_matrices, dwa, render_flags);
                NuRndrEndReflectionRender();
                if (object == NULL || (object->flags_1f8 & 0x1000) == 0) {
                    g_unk008f8880 = 0;
                }
            }
        }

        if (evaluate_only != 0) {
            NuHGobjRestoreEvaluation();
        }
    }
cleanup:
    drawcharactermodel_nobsa = 0;
    drawcharactermodel_noani = 0;
    drawcharactermodel_restpose = 0;
    if (drawcharactermodel_keepmergeaction == 0) {
        animation->overlay_animation = -1;
    }
    drawcharactermodel_keepmergeaction = 0;
    return result;
}

int InModelList(APICHARACTERMODELLIST *list, int id, int *out_index) {
    if (list != NULL) {
        int i = 0;
        for (; list->model_id != -1; ++list, ++i) {
            if (list->model_id == id) {
                if (out_index != NULL) {
                    *out_index = i;
                }
                return 1;
            }
        }
    }
    if (out_index != NULL) {
        *out_index = -1;
    }
    return 0;
}

void APICharacterSysInit(VARIPTR *cursor, VARIPTR end, int character_count, int model_capacity, int model_id_capacity,
                         int animation_capacity, CHARACTERDATA *characters, void (*lights)(APIOBJECT *)) {
    int i;
    CHARACTER_MODEL_LAYERS *model;
    apicharsys = (APICHARSYS *)((cursor->intaddr + 15) & ~15u);
    cursor->intaddr = ((cursor->intaddr + 15) & ~15u) + sizeof(*apicharsys);
    memset(apicharsys, 0, sizeof(*apicharsys));
    apicharsys->character_count = character_count;
    apicharsys->model_capacity = model_capacity;
    apicharsys->model_id_capacity = model_id_capacity;
    apicharsys->animation_capacity = animation_capacity;
    if (apicharsys->model_capacity != 0) {
        apicharsys->models = (CHARACTER_MODEL_LAYERS *)((cursor->intaddr + 3) & ~3u);
        cursor->intaddr = (cursor->intaddr + 3) & ~3u;
        cursor->intaddr += apicharsys->model_capacity * sizeof(*apicharsys->models);
        memset(apicharsys->models, 0, apicharsys->model_capacity * sizeof(*apicharsys->models));
        for (i = 0; i < apicharsys->model_capacity; ++i) {
            model = &apicharsys->models[i];
            if (apicharsys->model_id_capacity != 0) {
                model->animations = (CHARACTERANIM_CONFIG **)((cursor->intaddr + 3) & ~3u);
                cursor->intaddr = (cursor->intaddr + 3) & ~3u;
                cursor->intaddr += apicharsys->model_id_capacity * sizeof(void *);
                model->model_data_b = (void **)((cursor->intaddr + 3) & ~3u);
                cursor->intaddr = (cursor->intaddr + 3) & ~3u;
                cursor->intaddr += apicharsys->model_id_capacity * sizeof(void *);
                model->model_data_c = (NUANIMDATA2 **)((cursor->intaddr + 3) & ~3u);
                cursor->intaddr = (cursor->intaddr + 3) & ~3u;
                cursor->intaddr += apicharsys->model_id_capacity * sizeof(void *);
            }
            APICharacterModelReset(model);
        }
    }
    if (apicharsys->character_count != 0) {
        apicharsys->playermodelids = (i16 *)((cursor->intaddr + 3) & ~3u);
        cursor->intaddr = (cursor->intaddr + 3) & ~3u;
        cursor->intaddr += apicharsys->character_count * sizeof(i16);
        memset(apicharsys->playermodelids, 0, apicharsys->character_count * sizeof(i16));
    }
    if (apicharsys->animation_capacity != 0) {
        apicharsys->animations = (API_ANIMATION_CACHE *)((cursor->intaddr + 3) & ~3u);
        cursor->intaddr = (cursor->intaddr + 3) & ~3u;
        cursor->intaddr += apicharsys->animation_capacity * sizeof(*apicharsys->animations);
        memset(apicharsys->animations, 0, apicharsys->animation_capacity * sizeof(*apicharsys->animations));
    }
    apicharsys->char_data = characters;
    apicharsys->set_creature_lights = lights;
}

/* Division that yields 0 when either operand is 0. The linker folded it into the same code as NuFdiv. */
float APIObjectSafeDivide(float a, float b) {
    if (a != 0.0f && b != 0.0f) {
        return a / b;
    }
    return 0.0f;
}
