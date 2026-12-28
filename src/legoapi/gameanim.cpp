// from saga-pc src/legoapi/gameanim.cpp
#include "legoapi/gameanim.h"

extern "C" {
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nuspecial.h"

    void *GameBufferAlloc(VARIPTR *buf, VARIPTR *end, int size);
}
void EvalAnim2(NUHSPECIAL *special, float frame);

GAMEANIMSET *GameAnimSet_Create(GAMEANIMSYS *sys, VARIPTR *buf, VARIPTR *end, int data_size, int max_objects) {
    GAMEANIMSET *set = NULL;

    if (sys != NULL) {
        set = (GAMEANIMSET *)GameBufferAlloc(buf, end, sizeof(GAMEANIMSET));
        if (set != NULL) {
            set->data_size = data_size;
            set->max_objects = max_objects;
            set->objects = (GAMEANIMOBJ *)GameBufferAlloc(buf, end, set->max_objects * sizeof(GAMEANIMOBJ));
            if (data_size != 0) {
                set->data = GameBufferAlloc(buf, end, set->data_size * set->max_objects);
            }
            if (set->objects != NULL) {
                NuListAppend(&sys->sets, &set->link);
            }
        }
    }
    return set;
}

int GameAnimSet_AddSpecialByName(GAMEANIMSET *set, NUGSCN *scene, char *name) {
    NUHSPECIAL special;
    GAMEANIMOBJ *object;

    if (set != NULL && set->num_objects < set->max_objects && NuSpecialFind(scene, &special, name, 1) != 0) {
        object = &set->objects[set->num_objects];
        if (set->data != NULL) {
            object->data = (char *)set->data + set->num_objects * set->data_size;
        }
        set->num_objects++;
        object->special = special;
        object->instanim = NuSpecialGetInstAnim(&object->special);
        if (object->instanim != NULL) {
            object->anim = object->special.scene->instanimdata[object->instanim->anim_ix];
            if (object->anim != NULL) {
                object->end_frame = NuAnimEndFrameOld(object->anim);
                set->num_animated++;
                if (object->end_frame > set->end_frame) {
                    set->end_frame = object->end_frame;
                }
            }
        }
        return 1;
    }
    return 0;
}

int GameAnimSet_AddSpecial(GAMEANIMSET *set, NUHSPECIAL *special) {
    GAMEANIMOBJ *object;

    if (set != NULL && set->num_objects < set->max_objects && special != NULL && NuSpecialExistsFn(special) != 0) {
        object = &set->objects[set->num_objects];
        object->data = (char *)set->data + set->num_objects * set->data_size;
        set->num_objects++;
        object->special = *special;
        object->instanim = NuSpecialGetInstAnim(&object->special);
        if (object->instanim != NULL) {
            object->anim = object->special.scene->instanimdata[object->instanim->anim_ix];
            object->end_frame = NuAnimEndFrameOld(object->anim);
            set->num_animated++;
            if (object->end_frame > set->end_frame) {
                set->end_frame = object->end_frame;
            }
        }
        return 1;
    }
    return 0;
}

void GameAnimSet_SetTFactor(GAMEANIMSET *set, float tfactor) {
    int i;

    if (set != NULL) {
        for (i = 0; i < set->num_objects; i++) {
            if (set->objects[i].instanim != NULL) {
                if (set->objects[i].instanim->fparam1 != 0.0f) {
                    set->objects[i].instanim->tfactor = set->objects[i].instanim->fparam1 * tfactor;
                } else {
                    set->objects[i].instanim->tfactor = tfactor;
                }
            }
        }
    }
}

void GameAnimSet_ScaleFParam1(GAMEANIMSET *set, float scale) {
    int i;

    if (set != NULL) {
        for (i = 0; i < set->num_objects; i++) {
            if (set->objects[i].instanim != NULL) {
                set->objects[i].instanim->fparam1 *= scale;
            }
        }
    }
}

int GameAnimSet_IsAnimationFinished(GAMEANIMSET *set, int all) {
    int i;
    GAMEANIMOBJ *object;
    int animated_count;
    int repeating_count;
    int visible_count;

    if (set != NULL) {
        object = set->objects;
        animated_count = 0;
        repeating_count = 0;
        visible_count = 0;
        for (i = 0; i < set->num_objects; i++, object++) {
            if (object->instanim != NULL) {
                animated_count++;
                if (object->instanim->repeating) {
                    repeating_count++;
                } else if (object->instanim->playing || object->instanim->ltime < object->end_frame) {
                    return 0;
                }
            } else if (NuSpecialGetVisibilityFn(&object->special) != 0) {
                if (all != 0) {
                    return 0;
                }
                visible_count++;
            }
        }
        if (animated_count > 0) {
            if (all != 0) {
                if (repeating_count != animated_count) {
                    return 1;
                }
            } else if (repeating_count != animated_count) {
                return 1;
            } else {
                return 0;
            }
        }
        if (visible_count > 0) {
            return 0;
        }
    }
    return 1;
}

int GameAnimSet_IsAnimationReset(GAMEANIMSET *set) {
    int i;
    int num_objects;
    GAMEANIMOBJ *object;
    int animated_count;
    int repeating_count;

    if (set != NULL) {
        object = set->objects;
        num_objects = set->num_objects;
        animated_count = 0;
        repeating_count = 0;
        for (i = 0; i < num_objects; i++, object++) {
            if (object->instanim != NULL) {
                animated_count++;
                if (object->instanim->repeating) {
                    repeating_count++;
                } else if (object->instanim->playing || object->instanim->ltime > 1.0f) {
                    return 0;
                }
            }
        }
        if (animated_count > 0 && repeating_count == animated_count) {
            return 0;
        }
    }
    return 1;
}

int GameAnimSet_Reset(GAMEANIMSET *set) {
    int i;
    GAMEANIMOBJ *object;

    if (set != NULL) {
        object = set->objects;
        for (i = 0; i < set->num_objects; i++, object++) {
            if (object->instanim != NULL) {
                object->instanim->playing = 0;
                object->instanim->waiting = 0;
                object->instanim->ltime = 1.0f;
                object->instanim->tfactor = 1.0f;
            }
        }
    }
    return 1;
}

int GameAnimSet_Play(GAMEANIMSET *set) {
    int i;
    GAMEANIMOBJ *object;

    if (set != NULL) {
        object = set->objects;
        for (i = 0; i < set->num_objects; i++, object++) {
            if (object->instanim != NULL) {
                object->instanim->playing = 1;
                object->instanim->waiting = 0;
            }
        }
    }
    return 1;
}

int GameAnimSet_Stop(GAMEANIMSET *set) {
    int i;
    GAMEANIMOBJ *object;

    if (set != NULL) {
        object = set->objects;
        for (i = 0; i < set->num_objects; i++, object++) {
            if (object->instanim != NULL) {
                object->instanim->playing = 0;
            }
        }
    }
    return 1;
}

int GameAnimSet_SetRepeating(GAMEANIMSET *set, int repeating) {
    int i;
    GAMEANIMOBJ *object;

    if (set != NULL) {
        object = set->objects;
        for (i = 0; i < set->num_objects; i++, object++) {
            if (object->instanim != NULL) {
                object->instanim->repeating = repeating;
            }
        }
    }
    return 1;
}

int GameAnimSet_JumpToEnd(GAMEANIMSET *set) {
    int i;
    GAMEANIMOBJ *object;

    if (set != NULL) {
        object = set->objects;
        for (i = 0; i < set->num_objects; i++, object++) {
            if (object->instanim != NULL) {
                object->instanim->playing = 1;
                object->instanim->ltime = 1e9f;
            }
        }
    }
    return 1;
}

int GameAnimSet_JumpToStart(GAMEANIMSET *set) {
    int i;
    GAMEANIMOBJ *object;

    if (set != NULL) {
        object = set->objects;
        for (i = 0; i < set->num_objects; i++, object++) {
            if (object->instanim != NULL) {
                object->instanim->playing = 0;
                object->instanim->ltime = 1.0f;
            }
        }
    }
    return 1;
}

void GameAnimSet_JumpToAnimPos(GAMEANIMSET *set, float pos) {
    int i;
    GAMEANIMOBJ *object;

    if (set != NULL) {
        object = set->objects;
        for (i = 0; i < set->num_objects; i++, object++) {
            if (object->instanim != NULL && object->anim != NULL) {
                object->instanim->playing = 0;
                object->instanim->ltime = (object->end_frame - 1.0f) * pos + 1.0f;
            }
        }
    }
}

int GameAnimSet_Playing(GAMEANIMSET *set) {
    int i;
    int num_objects;
    GAMEANIMOBJ *object;

    if (set != NULL) {
        object = set->objects;
        num_objects = set->num_objects;
        for (i = 0; i < num_objects; i++, object++) {
            if (object->instanim != NULL && !object->instanim->playing) {
                return 0;
            }
        }
    }
    return 1;
}

int GameAnimSet_GetState(GAMEANIMSET *set) {
    int i;
    int num_objects;
    GAMEANIMOBJ *object;
    int playing = 0;
    int state = 0;
    int forwards = 1;
    int reset = 1;

    if (set != NULL) {
        object = set->objects;
        num_objects = set->num_objects;
        for (i = 0; i < num_objects; i++, object++) {
            if (object->instanim != NULL && !object->instanim->repeating && !object->instanim->oscillate) {
                if (object->instanim->playing) {
                    playing = 1;
                    if (object->instanim->tfactor < 0.0f) {
                        forwards = 0;
                    }
                }
                if (object->instanim->ltime > 1.0f) {
                    reset = 0;
                }
            }
        }
        if (playing != 0) {
            state = forwards != 0 ? 1 : 3;
        } else if (reset == 0) {
            state = 2;
        }
    }
    return state;
}

float GameAnimSet_GetCurrentFrame(GAMEANIMSET *set, int index) {
    if (set != NULL && index < set->num_objects && set->objects[index].instanim != NULL) {
        return set->objects[index].instanim->ltime;
    }
    return 0.0f;
}

float GameAnimSet_GetAnimPos(GAMEANIMSET *set, int index) {
    if (set != NULL && index < set->num_objects && set->objects[index].instanim != NULL && set->objects[index].anim != NULL) {
        return (set->objects[index].instanim->ltime - 1.0f) / (set->objects[index].end_frame - 1.0f);
    }
    return 0.0f;
}

void GameAnimSet_SetAnimPos(GAMEANIMSET *set, int index, float pos) {
    if (set != NULL && index < set->num_objects && set->objects[index].instanim != NULL && set->objects[index].anim != NULL) {
        set->objects[index].instanim->ltime = (set->objects[index].end_frame - 1.0f - 1.0f) * pos + 1.0f;
    }
}

int GameAnimSet_GetVisibility(GAMEANIMSET *set) {
    int i;
    int visible_count;
    GAMEANIMOBJ *object;

    if (set != NULL) {
        object = set->objects;
        visible_count = 0;
        for (i = 0; i < set->num_objects; i++, object++) {
            if (NuSpecialGetVisibilityFn(&object->special) != 0) {
                visible_count++;
            }
        }
        if (visible_count == set->num_objects) {
            return 2;
        }
        if (visible_count > 0) {
            return 1;
        }
    }
    return 0;
}

void GameAnimSys_Update(GAMEANIMSYS *sys) {
    int i;
    int was_playing;
    int no_visitest;
    GAMEANIMSET *set;

    if (sys != NULL) {
        for (set = (GAMEANIMSET *)NuListGetHead(&sys->sets); set != NULL; set = (GAMEANIMSET *)NuListGetNext(&sys->sets, &set->link)) {
            was_playing = set->playing;
            no_visitest = 0;
            set->playing = 0;
            for (i = 0; i < set->num_objects; i++) {
                if (NuSpecialGetNoVisiTestFn(&set->objects[i].special) != 0) {
                    no_visitest = 1;
                }
                if (set->objects[i].instanim != NULL && set->objects[i].instanim->playing) {
                    set->playing = 1;
                }
            }
            if (set->playing != no_visitest) {
                for (i = 0; i < set->num_objects; i++) {
                    NuSpecialSetNoVisiTest(&set->objects[i].special, set->playing);
                }
            }
            if (was_playing && !set->playing) {
                set->finished = 1;
            } else {
                set->finished = 0;
            }
        }
    }
}

void GameAnimSet_EvalAnim(GAMEANIMSET *set) {
    int i;
    GAMEANIMOBJ *object;

    if (set != NULL) {
        object = set->objects;
        for (i = 0; i < set->num_objects; i++, object++) {
            if (object->instanim != NULL && object->anim != NULL) {
                EvalAnim2(&object->special, object->instanim->ltime);
            }
        }
    }
}
