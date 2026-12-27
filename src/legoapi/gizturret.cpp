// from saga-pc src/legoapi/gizturret.cpp
extern "C" {
#include <string.h>
#include "gameapi/gamelib/NewTerrain.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/gameobject.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizforce.h"
#include "legoapi/gizturret.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/gamecam.h"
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

    /* Each frame one turret chooses who it shoots at. */
    void TurretOpponentSelection(GIZTURRETSYS *system, int goody_count, GAMEOBJECT ***goodies, int baddy_count, GAMEOBJECT ***baddies) {
        GAMEOBJECT *selected = NULL;
        float selected_distance = 1000000000.0f;
        GAMEOBJECT ***candidates;
        GAMEOBJECT *candidate;
        GIZTURRET *turret;
        NUVEC *position;
        unsigned int flag;
        float distance;
        int count;
        int i;

        if (system == NULL) {
            return;
        }
        if (system->cursor >= system->count) {
            system->cursor = 0;
            return;
        }
        turret = &system->turrets[system->cursor];
        if (turret != NULL && !turret->destroyed && NuSpecialGetVisibilityFn(&turret->special) != 0) {
            position = GetTurretPos(turret);
            if ((turret->flags & 0x2000) != 0) {
                count = baddy_count;
                candidates = baddies;
            } else {
                count = goody_count;
                candidates = goodies;
            }
            if (count != 0 && candidates != NULL) {
                for (i = 0; i < count; ++i) {
                    candidate = *candidates[i];
                    if (turret->fire_range != 0.0f && (candidate->character_data->model_flags & 0x80000) != 0) {
                        continue;
                    }
                    if ((turret->flags & 0x4000) != 0 && candidate->player.rider == NULL) {
                        continue;
                    }
                    distance = NuVecDistSqr(&candidate->collision_position, position, NULL);
                    if ((turret->flags & 0x800) != 0) {
                        if (!(distance < turret->view_range * turret->view_range)) {
                            continue;
                        }
                        if (selected != NULL) {
                            flag = candidate->character_data->model_flags & 0x10;
                            if (flag == 0 || (selected->character_data->model_flags & 0x10) != 0) {
                                if (flag != (selected->character_data->model_flags & 0x10)) {
                                    continue;
                                }
                                if (!(distance < selected_distance)) {
                                    continue;
                                }
                            }
                        }
                    } else if ((turret->flags & 0x200) != 0) {
                        if (!(distance < turret->view_range * turret->view_range)) {
                            continue;
                        }
                        if (selected != NULL) {
                            flag = candidate->player_controlled;
                            if (flag == 0 || (selected->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) != 0) {
                                if (flag != selected->player_controlled) {
                                    continue;
                                }
                                if (!(distance < selected_distance)) {
                                    continue;
                                }
                            }
                        }
                    } else if (!(distance < turret->view_range * turret->view_range) || !(distance < selected_distance)) {
                        continue;
                    }
                    selected_distance = distance;
                    selected = candidate;
                }
            }
            if (selected != NULL) {
                turret->opponent = selected;
            } else {
                turret->opponent = NULL;
            }
        }
        if (++system->cursor >= system->count) {
            system->cursor = 0;
        }
    }

    GIZTURRET *CreateTurret(GIZTURRETSYS *system, char *name, int unknown) {
        GIZTURRET *turret = NULL;
        NUHSPECIAL special;

        if (system != NULL && system->count < MAX_TURRETS && NuSpecialFind(system->scene, &special, name, 1) != 0) {
            turret = &system->turrets[system->count++];
            if (turret != NULL) {
                turret->special = special;
                turret->unknown_d0 = unknown;
                turret->fire_interval = 1.0f;
                turret->view_range = 70.0f;
                turret->fire_range = 50.0f;
                turret->hitpoints = 1;
                turret->x_turn_factor = 8.0f;
                turret->y_turn_factor = 8.0f;
            }
        }
        return turret;
    }

    /* A bolt hits a turret. */
    void HitTurret(GIZTURRETSYS *system, GIZTURRET *turret, NUVEC *position, int player, int damage) {
        GIZFORCEBLOWUP *blowup;
        float judder;
        int found;
        int i;

        if (turret->disabled || (signed char)turret->hitpoints <= 0) {
            return;
        }
        if (damage == -1) {
            turret->hitpoints = 0;
        } else {
            turret->hitpoints -= damage;
        }
        found = 0;
        blowup = NULL;
        i = 0;
        while (!found && i < WORLD->blownup_count) {
            blowup = (GIZFORCEBLOWUP *)WORLD->blownups[i];
            if (NuSpecialCompare(&blowup->force->special, &turret->special) != 0 ||
                NuSpecialCompare(&blowup->force->special, &turret->gun_special) != 0) {
                found = 1;
            } else {
                ++i;
            }
        }
        if ((signed char)turret->hitpoints <= 0) {
            if (found) {
                BlowUpForceObject(blowup->force, 1, player);
                if (WORLD->level_idx == 0x56) {
                    PlaySfx("exp_asteroid", NULL);
                }
            }
            turret->hitpoints = 0;
            judder = qrand() < 0x8000 ? 0.4f : -0.4f;
            GameCam_Judder(GameCam, judder, 2, NULL);
            NewRumbleAllPlayers(1.0f, 0.0f, 0);
            if ((turret->flags & 0x20) != 0) {
                turret->flags |= 0x40;
                NuSpecialSetVisibility(&turret->special, 1);
            } else {
                if (!found) {
                    NuSpecialSetVisibility(&turret->special, 0);
                }
                turret->destroyed = 1;
            }
        } else {
            if (found) {
                AddBlowUpParts(blowup, NULL);
            }
            if (player != -1 && (Player[player]->flags_1fc & APIOBJECT_FLAG_PLAYER_ACTIVE) != 0) {
                NewBuzz(Player[player]->player.pad->bound_pad, 0.1f);
            }
        }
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
