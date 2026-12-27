// from saga-pc src/gameapi/apiobject.c
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/audio.h"

#include <string.h>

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

void APIObjectDestroyAll(struct APIOBJECTSYS *system) {
    if (system != NULL) {
        memset(system->objects, 0, system->object_size * 64);
    }
}

int NewRayCast(NUVEC *position, NUVEC *movement, float radius, int scan_flags);
float APIObjectSafeDivide(float a, float b);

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

typedef struct GAMEDEBRISENTRY {
    int effect;
    char name[16];
} GAMEDEBRISENTRY;

typedef struct APIDEBRISSYS {
    int named_count;
    int capacity;
    struct GAMEDEBRISENTRY *entries;
} APIDEBRISSYS;

void AddFiniteShotDebrisEffect2(int *handle, int effect, NUVEC *position, NUVEC *emitter_momentum, NUVEC *particle_momentum, int count);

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

void NuHGobjPOIMtx(NUHGOBJ *object, unsigned char index, NUMTX *world_matrix, NUMTX *joint_matrices, NUMTX *result);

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

void RootFnEx(NUMTX *matrix, void *data, NUVEC *sampled_root, NUVEC *unused_target, NUVEC *translation, float unused_blend, int include_y);

void RootFn(NUMTX *matrix, void *data, NUVEC *source_root, NUVEC *target_root, NUVEC *root_delta, float blend) {
    RootFnEx(matrix, data, source_root, target_root, root_delta, blend, 0);
}

void RootFnY(NUMTX *matrix, void *data, NUVEC *source_root, NUVEC *target_root, NUVEC *root_delta, float blend) {
    RootFnEx(matrix, data, source_root, target_root, root_delta, blend, 1);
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
