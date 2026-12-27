// from saga-pc src/legogame/game_obj.cpp and src/legoapi/gameobjects.cpp
extern "C" {
#include "legoapi/gameobject.h"
#include "gameapi/gamelib/audio.h"
}

extern "C" {
    int qrand(void);

    void ScaleGameObject(GAMEOBJECT *object) {
        CHARACTERDATA *character = object->character_data;
        object->scaled_radius = character->scaled_radius * object->origin_scale;
        object->collision_radius = object->collision_radius_unscaled * object->origin_scale;
        object->collision_half_height = object->collision_radius * object->collision_y_scale;
        object->scaled_height = (character->top - character->bottom) * object->collision_scale;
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

    void SetKillPartMom(NUVEC *momentum) {
        momentum->x = 0.0f;
        momentum->y = 1.0f;
        momentum->z = 0.0f;
        NuVecRotateZ(momentum, momentum, qrand());
        NuVecRotateX(momentum, momentum, qrand());
    }
}
