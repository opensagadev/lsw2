#include "gameapi/edtools/edfile.h"
#include "gameapi/gamelib/edbits.h"
#include "legoapi/gizforce.h"
#include "legoapi/world.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define MAX_FORCE_CONFIGS 384

/* Loads what the editor saved about the force objects of a level. */
/* Exact, but this spelling is a guess: the (u16) casts of the flags. */
int edforLoadPage(char *file, WORLDINFO *world) {
    int version;
    int count;
    int slot;
    int i;

    EdFileSetMedia(1);
    if (EdFileOpen(file, NUFILE_READ)) {
        version = EdFileReadInt();
        if (version > 6) {
            EdFileClose();
            return 0;
        }
        count = EdFileReadInt();
        if (world->force_config_count + count > MAX_FORCE_CONFIGS) {
            count = MAX_FORCE_CONFIGS - world->force_config_count;
        }
        slot = 0;
        for (i = 0; i < count; i++) {
            while (world->force_configs[slot].index != -1 && slot < MAX_FORCE_CONFIGS) {
                slot++;
            }
            if (slot < MAX_FORCE_CONFIGS) {
                char name[20];

                EdFileRead(name, sizeof(name));
                world->force_configs[slot].index = edbitsLookupInstance(name, world->current_gscn);
                world->force_configs[slot].type = EdFileReadInt();
                world->force_configs[slot].group_index = EdFileReadInt();
                world->force_configs[slot].hit_points = EdFileReadFloat();
                world->force_configs[slot].time = EdFileReadFloat();
                world->force_configs[slot].coin_score = EdFileReadInt();
                world->force_configs[slot].heart_count = EdFileReadChar();
                world->force_configs[slot].light_side = (u16)(EdFileReadChar() == 1);
                world->force_configs[slot].unknown_1 = (u16)(EdFileReadChar() == 1);
                world->force_configs[slot].unknown_2 = (u16)(EdFileReadChar() == 1);
                world->force_configs[slot].dark_side = (u16)(EdFileReadChar() == 1);
                world->force_configs[slot].reflected = (u16)(EdFileReadChar() == 1);
                world->force_configs[slot].unknown_5 = (u16)(EdFileReadChar() == 1);
                world->force_configs[slot].unknown_6 = (u16)(EdFileReadChar() == 1);
                world->force_configs[slot].fixed_pickups = (u16)(EdFileReadChar() == 1);
                world->force_configs[slot].one_time = (u16)(EdFileReadChar() == 1);
                world->force_configs[slot].unknown_9 = (u16)(EdFileReadChar() == 1);
                world->force_configs[slot].unknown_10 = (u16)(EdFileReadChar() == 1);
                world->force_configs[slot].unknown_11 = (u16)(EdFileReadChar() == 1);
                world->force_configs[slot].unknown_12 = (u16)(EdFileReadChar() == 1);
                if (version <= 5) {
                    EdFileReadChar();
                }
                if (version >= 2) {
                    world->force_configs[slot].unknown_13 = (u16)(EdFileReadChar() == 1);
                }
                if (version >= 3) {
                    world->force_configs[slot].unknown_14 = (u16)(EdFileReadChar() == 1);
                }
                if (version >= 6) {
                    world->force_configs[slot].unknown_15 = (u16)(EdFileReadChar() == 1);
                } else {
                    world->force_configs[slot].unknown_15 = 0;
                }
                world->force_configs[slot].radius = EdFileReadFloat();
                world->force_configs[slot].unknown_28 = EdFileReadFloat();
                world->force_configs[slot].pickup_scale = EdFileReadFloat();
                world->force_configs[slot].pickup_direction.x = EdFileReadFloat();
                world->force_configs[slot].pickup_direction.y = EdFileReadFloat();
                world->force_configs[slot].pickup_direction.z = EdFileReadFloat();
                world->force_configs[slot].reflect_y = EdFileReadFloat();
                world->force_configs[slot].sfx = EdFileReadChar();
                if (version >= 4) {
                    world->force_configs[slot].random_time = EdFileReadFloat();
                } else {
                    world->force_configs[slot].random_time = 0.0f;
                }
                if (version >= 5) {
                    world->force_configs[slot].coin_count = EdFileReadChar();
                } else {
                    world->force_configs[slot].coin_count = 1;
                }
                world->force_config_count++;
            }
        }
        for (slot = 0; slot < count; slot++) {
            world->force_configs[slot].coin_score -= world->force_configs[slot].coin_score % 10;
            world->force_configs[slot].coin_score = MAX(0, MIN(world->force_configs[slot].coin_score, 10000));
        }
        EdFileClose();
        return 1;
    }
    return 0;
}

/* Marks all the settings as free. */
void edforForceObjectsReset(WORLDINFO *world) {
    int i;

    for (i = 0; i < MAX_FORCE_CONFIGS; i++) {
        world->force_configs[i].index = -1;
        world->force_configs[i].type = -1;
    }
    world->force_config_count = 0;
}
