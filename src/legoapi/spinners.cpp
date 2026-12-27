// from saga-pc src/legoapi/gizspinner.cpp
extern "C" {
#include "gameapi/gamelib/NewTerrain.h"
#include "legoapi/gameanim.h"
#include "legoapi/spinners.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec.h"
}

extern "C" {

    void Spinners_Reset(WORLDINFO *world) {
        GIZSPINNER *spinner;
        int i;

        spinner = world->spinners;
        if (spinner == NULL) {
            return;
        }
        for (i = 0; i < world->spinner_count; ++i, ++spinner) {
            if (world->level_progress != NULL && (world->level_progress->flags & 2) != 0) {
                spinner->rotation = world->level_progress->spinners[i].rotation;
                if (world->level_progress->spinners[i].position == 1.0f) {
                    GameAnimSet_JumpToEnd(spinner->anim_set);
                } else {
                    GameAnimSet_JumpToAnimPos(spinner->anim_set, world->level_progress->spinners[i].position);
                }
            } else {
                spinner->rotation = spinner->reset_rotation;
                GameAnimSet_JumpToAnimPos(spinner->anim_set, 0.0f);
            }
            spinner->target_rotation = spinner->rotation;
            spinner->start_rotation = spinner->rotation;
            spinner->timer = 0.0f;
            spinner->player = -1;
            spinner->state = GameAnimSet_IsAnimationReset(spinner->anim_set) != 0         ? 0
                             : GameAnimSet_IsAnimationFinished(spinner->anim_set, 0) != 0 ? 2
                                                                                          : 1;
            spinner->flags = (spinner->flags & ~0x300) | SPINNER_UNKNOWN_10;
            NewTerrPlatformsOff();
            spinner->floor_height = GameShadow(NULL, (NUVEC *)&NuSpecialGetMtx(&spinner->special)->_30, 5.0f, -1);
            if (spinner->floor_height != 2000000.0f && ShadowInfo() == 2) {
                spinner->flags |= SPINNER_OVER_PLATFORM;
            }
        }
    }

    GIZSPINNER *Spinner_Find(WORLDINFO *world, NUVEC *position, int passive) {
        GIZSPINNER *spinner;
        GIZSPINNER *best;
        float best_distance;
        float distance;
        int i;

        spinner = world->spinners;
        if (spinner == NULL) {
            return NULL;
        }
        best = NULL;
        best_distance = 10000.0f;
        for (i = 0; i < world->spinner_count; ++i, ++spinner) {
            if (passive != 0) {
                if ((spinner->flags & SPINNER_PASSIVE) == 0) {
                    continue;
                }
            } else if ((spinner->flags & SPINNER_PASSIVE) != 0) {
                continue;
            }
            if (NuSpecialGetVisibilityFn(&spinner->special) != 0) {
                distance = NuVecDistSqr(position, NuSpecialGetPos(&spinner->special), NULL);
                if (distance < best_distance) {
                    best_distance = distance;
                    best = spinner;
                }
            }
        }
        return best;
    }

    GIZSPINNER *Spinner_FindBySpecialName(WORLDINFO *world, char *name) {
        int i;

        if (world == NULL || name == NULL) {
            return NULL;
        }
        for (i = 0; i < world->spinner_count; ++i) {
            GIZSPINNER *spinner = &world->spinners[i];

            if (spinner != NULL && NuStrCmp(NuSpecialGetName(&spinner->special), name) == 0) {
                return spinner;
            }
        }
        return NULL;
    }

    /* 0: it can't be pushed now, 1: it is hidden, 2: it is at its end, 3: it turns. */
    int Spinner_Spin(GIZSPINNER *spinner, int direction) {
        int step;

        if ((spinner->flags & SPINNER_ONLY_FORWARDS) != 0 && direction != SPINNER_PUSH_FORWARDS) {
            return 2;
        }
        if ((spinner->flags & SPINNER_ONLY_BACKWARDS) != 0 && direction != SPINNER_PUSH_BACKWARDS) {
            return 2;
        }
        if (spinner->rotation == spinner->target_rotation && !(spinner->timer > 0.0f) && spinner->anim_set != NULL &&
            spinner->player == -1) {
            if (GameAnimSet_GetVisibility(spinner->anim_set) != 2) {
                return 1;
            }
            if ((direction == SPINNER_PUSH_FORWARDS && (spinner->flags & SPINNER_ENDLESS) == 0) ||
                (direction != SPINNER_PUSH_FORWARDS && (spinner->flags & SPINNER_ENDLESS) != 0)) {
                if (GameAnimSet_IsAnimationFinished(spinner->anim_set, 0) != 0) {
                    return 2;
                }
                GameAnimSet_SetTFactor(spinner->anim_set, spinner->speed);
            } else {
                if (GameAnimSet_IsAnimationReset(spinner->anim_set) != 0) {
                    return 2;
                }
                GameAnimSet_SetTFactor(spinner->anim_set, -spinner->speed);
            }
            if ((direction == SPINNER_PUSH_BACKWARDS && (spinner->flags & SPINNER_REVERSED) == 0) ||
                (direction != SPINNER_PUSH_BACKWARDS && (spinner->flags & SPINNER_REVERSED) != 0)) {
                spinner->flags |= SPINNER_FORWARDS;
            } else {
                spinner->flags &= ~SPINNER_FORWARDS;
            }
            step = 0x10000 / spinner->steps;
            if ((spinner->flags & SPINNER_FORWARDS) != 0) {
                spinner->target_rotation = spinner->rotation + step;
            } else {
                spinner->target_rotation = spinner->rotation - step;
            }
            GameAnimSet_Play(spinner->anim_set);
            spinner->start_rotation = spinner->rotation;
            spinner->timer = 0.25f;
            return 3;
        }
        return 0;
    }
}
