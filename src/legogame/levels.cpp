// from saga-pc src/legogame/levels.cpp
#include "legogame/levels.h"

#include "legoapi/cutscenes.h"
#include "legoapi/gameanim.h"

extern "C" {
#include "gameapi/gamelib/audio.h"
#include "nu2api/nu3d/nuspecial.h"

    void NuSpecialUpdate(NUHSPECIAL *special);

    extern float FRAMETIME;
    extern float g_unk036f60e0;
    extern int HIGHGAMEOBJECT;
    extern int NewLData;
    extern int g_unk0066b3d8;
    extern int g_unk0370798c;
    extern int waiting_for_new_level;
    extern LEVELDATA LDataList[];
    extern PLAYERCHARACTERCONFIG g_unk037135c0[];

    void AddGameMsgCount(NUVEC *position, int count, int total, unsigned char red, unsigned char green, unsigned char blue);
    GAMEOBJECT *FindGameObject(int character, int unknown_1, int unknown_2, int unknown_3, int unknown_4);
    GAMEOBJECT *GetNamedGameObject(AISYS *system, char *name);
    GAMEOBJECT *ActivateCharacter(char *name, int unknown_1, int unknown_2);
    void DeactivateCharacter(char *name);
    int CanPullLevers(int character);
    void FUN_00430680(GIZFORCE *force);
    void NewPickupDebris(int pickup);
    void CompleteLevel(WORLDINFO *world);
}

/* The characters of the area: those of the story, then the ones that free play adds. */
typedef struct FREEPLAYCHARACTER {
    i16 model_id;
    i16 flags;
} FREEPLAYCHARACTER;

extern "C" int FreePlayCharacterCount;
extern "C" FREEPLAYCHARACTER FreePlayCharacters[0x31];
extern "C" i16 FreePlayPlayers[];

void GenericForceFieldSfxUpdate(NUHSPECIAL *special, unsigned char *off) {
    NUVEC *position;
    if (*off == 0 && NuSpecialExistsFn(special) != 0) {
        position = NuSpecialGetDrawPos(special);
        if (NuSpecialGetVisibilityFn(special) != 0) {
            PlaySfx("ffield", position);
        } else {
            PlaySfx("ffieldoff", position);
            *off = 1;
        }
    }
}

/* Marks the chains that are done already when the room is entered. */
static void FUN_00468420(void) {
    int index;
    LevChainCounterDone = 0;
    for (index = 0; index < LevChainCounterCount; index++) {
        if (WORLD->chain_phase[LevChainCounter[index].chain] >= LevChainCounter[index].phase) {
            LevChainCounter[index].done = 1;
            LevChainCounterDone++;
        } else {
            LevChainCounter[index].done = 0;
        }
    }
}

static void LevUpdateChainCounter(int pickup, int red, int green, int blue) {
    int index;
    OBSTACLE *obstacle;
    if ((pickup == -1 || LevPickup[pickup] == 0) && LevChainCounterDone < LevChainCounterCount) {
        for (index = 0; index < LevChainCounterCount; index++) {
            if (LevChainCounter[index].done == 0 && WORLD->chain_phase[LevChainCounter[index].chain] >= LevChainCounter[index].phase) {
                LevChainCounterDone++;
                obstacle = LevGizObst[LevChainCounter[index].obstacle];
                LevChainCounter[index].done = 1;
                if (obstacle != NULL) {
                    AddGameMsgCount(&obstacle->position, LevChainCounterDone, LevChainCounterCount, red, green, blue);
                }
            }
        }
    }
}

extern "C" GAMEOBJECT *PlatIDBelongsToLevVehicle(int platform) {
    int index;
    for (index = 0; index < LevVehicleCount; index++) {
        if (LevVehicle[index].object != NULL && LevVehicle[index].platform == platform) {
            return LevVehicle[index].object;
        }
    }
    return NULL;
}

extern "C" void ResetLevVehicleHSpecials(void) {
    GAMEOBJECT *object = Obj;
    int index;
    for (index = 0; index < HIGHGAMEOBJECT; index++, object++) {
        if (object->flags_1fc_bit_0) {
            object->level_object_index = -1;
        }
    }
    for (index = 0; index < LevVehicleCount; index++) {
        LevVehicle[index].object = NULL;
        if (LevVehicle[index].character != -1 && LevVehicle[index].platform != -1) {
            object = FindGameObject(LevVehicle[index].character, 0, 1, 0, 1);
            if (object != NULL) {
                object->level_object_index = LevVehicle[index].platform;
                LevVehicle[index].object = object;
            }
        }
    }
}

extern "C" void UpdateLevVehicleHSpecials(void) {
    LEVVEHICLE *vehicle;
    GAMEOBJECT *object;
    NUMTX *matrix;
    float bounce;
    int visible;
    int index;
    int other;
    for (index = 0; index < LevVehicleCount; index++) {
        vehicle = &LevVehicle[index];
        if (vehicle->character != -1) {
            object = Obj;
            visible = 0;
            for (other = 0; other < HIGHGAMEOBJECT; other++, object++) {
                if (object->flags_1fc_bit_0 && object->character && object->dead == 0 && object->level_object_index == vehicle->platform) {
                    matrix = NuSpecialGetDrawMtx(&vehicle->special);
                    if (matrix != NULL) {
                        *matrix = object->transform;
                        bounce = g_unk036f60e0 * 2.0f;
                        if (bounce < 1.0f) {
                            matrix->_31 -= 1.0f - bounce;
                        }
                        NuSpecialUpdate(&vehicle->special);
                    }
                    visible = 1;
                    break;
                }
            }
            NuSpecialSetVisibility(&vehicle->special, visible);
        }
    }
}

extern "C" void InitLevChainChar(int chain, char *name) {
    if (LevChainCharCount < 3 && NuStrLen(name) < 0x1f) {
        LevChainChar[LevChainCharCount].chain = chain;
        NuStrCpy(LevChainChar[LevChainCharCount].name, name);
        LevChainCharCount++;
    }
}

extern "C" void ResetUpdateLevChainChars(void) {
    GAMEOBJECT *object;
    int index;
    for (index = 0; index < LevChainCharCount; index++) {
        if (ObstacleChain_GetPhase(WORLD, LevChainChar[index].chain) != -1) {
            object = GetNamedGameObject(WORLD->ai_sys, LevChainChar[index].name);
            if (object != NULL && (((u64)1 << object->ai_packet.creatdataix) & WORLD->level_progress->activated_creatures) == 0) {
                DeactivateCharacter(LevChainChar[index].name);
            }
        }
    }
}

extern "C" int UpdateLevChainChar(int chain) {
    GAMEOBJECT *object;
    OBSTACLE *obstacle;
    NUHSPECIAL special;
    NUVEC position;
    int index;
    for (index = 0; index < LevChainCharCount; index++) {
        if (LevChainChar[index].chain == chain) {
            object = GetNamedGameObject(WORLD->ai_sys, LevChainChar[index].name);
            if (object != NULL && (((u64)1 << object->ai_packet.creatdataix) & WORLD->level_progress->activated_creatures) == 0) {
                object = ActivateCharacter(LevChainChar[index].name, 0, 0);
                if (object != NULL) {
                    WORLD->level_progress->activated_creatures |= (u64)1 << object->ai_packet.creatdataix;
                }
            }
            switch (WORLD->level_idx) {
                case 0x60:
                    obstacle = Obstacle_Find(WORLD, "Tractor_done");
                    if (obstacle != NULL) {
                        Obstacle_SetVisibility(obstacle, 0);
                    }
                    obstacle = Obstacle_Find(WORLD, "Trailer_Ramp");
                    if (obstacle != NULL) {
                        Obstacle_SetVisibility(obstacle, 1);
                    }
                    break;
                case 0xf:
                    if (object != NULL) {
                        if (chain != 0x32) {
                            NuSpecialFind(WORLD->current_gscn, &special, "speeder_move01", 1);
                        } else {
                            NuSpecialFind(WORLD->current_gscn, &special, "speeder_move02", 1);
                        }
                        position = *(NUVEC *)&NuSpecialGetDrawMtx(&special)->_30;
                        object->position = position;
                        object->ai_update_position = position;
                        object->velocity.y = 0.0f;
                    }
                    break;
                case 3:
                    obstacle = Obstacle_Find(WORLD, "van_end1");
                    if (obstacle != NULL) {
                        Obstacle_SetVisibility(obstacle, 0);
                    }
                    obstacle = Obstacle_Find(WORLD, "van_end2");
                    if (obstacle != NULL) {
                        Obstacle_SetVisibility(obstacle, 0);
                    }
                    obstacle = Obstacle_Find(WORLD, "van_end3");
                    if (obstacle != NULL) {
                        Obstacle_SetVisibility(obstacle, 0);
                    }
                    obstacle = Obstacle_Find(WORLD, "van_end4");
                    if (obstacle != NULL) {
                        Obstacle_SetVisibility(obstacle, 0);
                    }
                    break;
            }
            return 1;
        }
    }
    return 0;
}

extern "C" int FindLevel(char *name, int area) {
    int index;
    if (NuStrICmp(name, "map") == 0) {
        return area != -1 ? -1 : 0xb0;
    }
    for (index = 0; index < 180; index++) {
        if ((area == -1 || LDataList[index].area_index == area) && NuStrICmp(LDataList[index].name, name) == 0) {
            return index;
        }
    }
    return -1;
}

static int FUN_00468b30(int character) {
    if (character == 0x7c || (g_unk037135c0[character].flags & 0x10) != 0) {
        return 0;
    }
    return CanPullLevers(character) != 0;
}

/* Adds a character to the ones of the area. */
static int FUN_00468f90(int character) {
    int index;
    if (character != -1 && FreePlayCharacterCount < 0x30) {
        if (FreePlayCharacterCount < 2) {
            FreePlayPlayers[FreePlayCharacterCount] = character;
        }
        for (index = 0; index < FreePlayCharacterCount; index++) {
            if (FreePlayCharacters[index].model_id == character) {
                return 0;
            }
        }
        FreePlayCharacters[FreePlayCharacterCount].model_id = character;
        FreePlayCharacters[FreePlayCharacterCount].flags = 1;
        FreePlayCharacterCount++;
        FreePlayCharacters[FreePlayCharacterCount].model_id = -1;
        return 1;
    }
    return 0;
}

extern "C" int FindStatusLevel(AREA_DATA *area) {
    int index;
    int level;
    if (area != NULL) {
        level = -1;
        for (index = 0; index < area->level_count; index++) {
            level = area->levels[index];
            if ((LDataList[level].flags & LEVEL_STATUS) != 0) {
                return level;
            }
        }
        if (level != -1) {
            return level;
        }
    }
    return 0xb3;
}

extern "C" void GoToNewLevel(int level) {
    NewLData = level;
    g_unk0066b3d8 = 1;
    if (g_unk0370798c != -1) {
        waiting_for_new_level = 1;
    }
}

static int FUN_00469520(int first, int count) {
    int index;
    for (index = first; count > 0; index++, count--) {
        if (LevForceObj[index] == NULL || (LevForceObj[index]->flags & 0x101) == 0) {
            return 0;
        }
    }
    return 1;
}

static int FinishForce(int lock, int first, int count, float time) {
    int index;
    switch (LevLock[lock]) {
        case 0:
            if (FUN_00469520(first, count) == 0) {
                return 0;
            }
            for (index = 0; index < count; index++) {
                FUN_00430680(LevForceObj[first + index]);
            }
            if (time <= 0.0f) {
                break;
            }
            LevLock[lock] = 1;
            return 0;
        case 1:
            LevTime[0] += FRAMETIME;
            if (LevTime[0] >= time) {
                break;
            }
            return 0;
        default:
            return 0;
    }
    LevLock[lock] = 2;
    return 1;
}

extern "C" void SetLevPickupFlag(int index) {
    if (index >= 0 && index < 128) {
        LevPickup[index] = 1;
        NewPickupDebris(index);
    }
}

int LevObstFinished(int first, int count, int unknown) {
    for (; count > 0; count--, first++) {
        if (LevGizObst[first] == NULL) {
            return 0;
        }
        if (unknown == 0 || !LevGizObst[first]->unknown_8b_4) {
            if (GameAnimSet_IsAnimationFinished(LevGizObst[first]->anim_set, 0) == 0) {
                if (LevGizObst[first]->chain == -1 || WORLD->chain_phase[LevGizObst[first]->chain] <= LevGizObst[first]->chain) {
                    return 0;
                }
                return 1;
            }
        }
    }
    return 1;
}

static int FinishObst(int lock, int first, int count, float time) {
    switch (LevLock[lock]) {
        case 0:
            if (LevObstFinished(first, count, 0) == 0) {
                return 0;
            }
            if (time <= 0.0f) {
                break;
            }
            LevLock[lock] = 1;
            return 0;
        case 1:
            LevTime[0] += FRAMETIME;
            if (LevTime[0] >= time) {
                break;
            }
            return 0;
        default:
            return 0;
    }
    LevLock[lock] = 2;
    return 1;
}

extern "C" void FinishObstCompleteLevel(int lock, int first, int count, float time) {
    if (FinishObst(lock, first, count, time) != 0) {
        CompleteLevel(WORLD);
    }
}

extern "C" void FinishObstPlayCutScene(int lock, int first, int count, float time, char *cutscene) {
    if (FinishObst(lock, first, count, time) != 0) {
        NewCutScene(NULL, WORLD, cutscene);
    }
}

extern "C" int KillBoss(int character, int lock, float time) {
    GAMEOBJECT *object;
    switch (LevLock[lock]) {
        case 0:
            object = FindGameObject(character, 1, 1, 1, 0);
            if (object == NULL || !object->unknown_dcc_24 || (object->dead == 0 && object->current_hp != 0)) {
                return 0;
            }
            if (time <= 0.0f) {
                break;
            }
            LevLock[lock] = 1;
            return 0;
        case 1:
            LevTime[0] += FRAMETIME;
            if (LevTime[0] >= time) {
                break;
            }
            return 0;
        default:
            return 0;
    }
    LevLock[lock] = 2;
    return 1;
}
