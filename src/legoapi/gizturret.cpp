// from saga-pc src/legoapi/gizturret.cpp
extern "C" {
#include <string.h>
#include "gameapi/gamelib/NewTerrain.h"
#include "legoapi/gameobject.h"
#include "legoapi/gizturret.h"
#include "legoapi/world.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"
}

extern "C" GIZTURRETSYS *CreateTurretSys(VARIPTR *buffer, VARIPTR *buffer_end, void *data) {
    GIZTURRETSYS *system;
    unsigned int end;

    buffer->intaddr = (buffer->intaddr + 3) & ~3;
    system = (GIZTURRETSYS *)buffer->voidptr;
    end = (unsigned int)(system + 1);
    if (end >= buffer_end->intaddr) {
        return NULL;
    }
    buffer->intaddr = end;
    if (system != NULL) {
        memset(system, 0, sizeof(GIZTURRETSYS));
        system->scene = (NUGSCN *)data;
    }
    return system;
}

/* The character that a turret shoots at: the nearest one in front of it. */
GAMEOBJECT *GetTurretTgt(GIZTURRET *turret, NUMTX *matrix) {
    GAMEOBJECT *best = NULL;
    float best_distance = 1000000000.0f;
    NUVEC forward = {0.0f, 0.0f, -1.0f};
    GAMEOBJECT *object;
    NUVEC direction;
    float distance;
    float scale;
    int i;

    NuVecMtxRotate(&forward, &forward, matrix);
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; ++i, ++object) {
        if ((object->flags_1fc_word & 1) != 0 && (object->flags_1fc_word & 0x1000) != 0 && object->dead == 0 &&
            (object->flags_1f8 & 1) != 0 && object->model_draw_result != 0) {
            distance = NuVecDistSqr(&object->collision_position, (NUVEC *)&matrix->_30, &direction);
            if (distance < best_distance) {
                scale = NuFsqrt(distance);
                if (scale > 0.0f) {
                    scale = 1.0f / scale;
                } else {
                    scale = 0.0f;
                }
                direction.x *= scale;
                direction.y *= scale;
                direction.z *= scale;
                if (NuVecDot(&direction, &forward) > NU_COS_LUT(g_unk0064f75c)) {
                    best_distance = distance;
                    best = object;
                }
            }
        }
    }
    return best;
}

extern "C" {

    NUVEC *GetTurretPos(GIZTURRET *turret) {
        NUMTX *matrix;

        if (turret != NULL && !turret->destroyed && NuSpecialGetVisibilityFn(&turret->special) != 0) {
            matrix = NuSpecialGetMtx(&turret->special);
            return (NUVEC *)&(NuSpecialExistsFn(&turret->gun_special) != 0 ? NuSpecialGetMtx(&turret->gun_special) : matrix)->_30;
        }
        return NULL;
    }

    void StoreProgressTurrets(WORLDINFO *world) {
        GIZTURRETSYS *system;
        int i;

        if (world == NULL || world->level_progress == NULL || world->turret_sys == NULL) {
            return;
        }
        system = world->turret_sys;
        world->level_progress->destroyed_turrets = 0;
        for (i = 0; i < system->count; ++i) {
            if (system->turrets[i].destroyed) {
                world->level_progress->destroyed_turrets |= 1 << i;
            }
        }
    }

    void ResetTurrets(WORLDINFO *world) {
        GIZTURRETSYS *system;
        GIZTURRET *turret;
        int i;

        if (world == NULL) {
            return;
        }
        system = world->turret_sys;
        if (system == NULL) {
            return;
        }
        turret = system->turrets;
        for (i = 0; i < system->count; ++i, ++turret) {
            NuSpecialSetDrawMtx(&turret->special, NuSpecialGetMtx(&turret->special));
            turret->unknown_44 = 0.0f;
            turret->unknown_38 = 0.0f;
            turret->unknown_d8 = 0;
            if (world->level_progress != NULL && (world->level_progress->destroyed_turrets & (1 << i)) != 0) {
                system->turrets[i].destroyed = 1;
                NuSpecialSetVisibility(&turret->special, 0);
            } else {
                turret->hitpoints = turret->start_hitpoints;
                turret->flags = turret->start_flags;
            }
        }
    }

    void FindTurretPlatIDs(GIZTURRETSYS *system) {
        GIZTURRET *turret;
        int i;

        if (system == NULL) {
            return;
        }
        turret = system->turrets;
        for (i = 0; i < system->count; ++i, ++turret) {
            turret->platform = FindPlatInst(NuSpecialGetInstanceix(&turret->special));
            if (NuSpecialExistsFn(&turret->gun_special) != 0) {
                turret->gun_platform = FindPlatInst(NuSpecialGetInstanceix(&turret->gun_special));
            } else {
                turret->gun_platform = -1;
            }
        }
    }

    GIZTURRET *FindTurretPlatID(GIZTURRETSYS *system, int platform) {
        GIZTURRET *turret;
        int i;

        if (system != NULL) {
            turret = system->turrets;
            for (i = 0; i < system->count; ++i, ++turret) {
                if (turret->platform == platform || (turret->gun_platform != -1 && turret->gun_platform == platform)) {
                    return turret;
                }
            }
        }
        return NULL;
    }

    GIZTURRET *FindTurret(GIZTURRETSYS *system, char *name) {
        GIZTURRET *turret;
        int i;

        if (system != NULL) {
            turret = system->turrets;
            for (i = 0; i < system->count; ++i, ++turret) {
                if (NuStrICmp(name, turret->name) == 0) {
                    return turret;
                }
            }
        }
        return NULL;
    }

    GIZTURRET *FindTurretByHSpecial(GIZTURRETSYS *system, NUHSPECIAL *special, int *index) {
        GIZTURRET *turret;
        int i;

        if (system != NULL && special != NULL && NuSpecialExistsFn(special) != 0) {
            turret = system->turrets;
            for (i = 0; i < system->count; ++i, ++turret) {
                if (NuSpecialCompare(special, &turret->special) != 0 || NuSpecialCompare(special, &turret->gun_special) != 0) {
                    if (index != NULL) {
                        *index = i;
                    }
                    return turret;
                }
            }
        }
        if (index != NULL) {
            *index = -1;
        }
        return NULL;
    }
}
