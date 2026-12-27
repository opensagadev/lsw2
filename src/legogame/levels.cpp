// from saga-pc src/legogame/levels.cpp
#include "legogame/levels.h"

#include "legoapi/cutscenes.h"
#include "legoapi/gameanim.h"
#include "legoapi/gizmo.h"
#include "legoapi/gizmoblowups.h"
#include "legoapi/timing.h"
#include "legoapi/tubes.h"
#include "legogame/collection.h"
#include "legogame/game.h"

#include <stdio.h>
#include <string.h>

extern "C" {
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/effects/objects/part.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/utilities.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/numath/nutrig.h"

    void NuSpecialUpdate(NUHSPECIAL *special);

    extern float FRAMETIME;
    extern int HIGHGAMEOBJECT;
    extern int NewLData;
    extern int g_unk0066b3d8;
    extern int g_unk0370798c;
    extern int waiting_for_new_level;
    extern LEVELDATA LDataList[];
    extern PLAYERCHARACTERCONFIG g_unk037135c0[];
    extern CHARACTERDATA CDataList[];
    extern CHARCATEGORY g_unk006463c8[8];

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

/* What is kept of a bonus character with a minikit. */
typedef struct BONUS_MINIKIT_SAVE {
    unsigned char unknown_00[3];
    unsigned char complete;
    unsigned char unknown_04[4];
} BONUS_MINIKIT_SAVE;

extern "C" {
    extern int FreePlayCharacterCount;
    extern APICHARACTERMODELLIST FreePlayCharacters[0x31];
    extern int g_unk03707524;
    extern int g_unk03707760;
    extern i16 FreePlayPlayers[];
    extern int g_unk0066a258;
    extern int g_unk03707840;
    extern unsigned char g_unk006439d2;
    extern i16 g_unk00641c78[];
    extern i16 g_unk0064c830[22];
    extern BONUS_MINIKIT_SAVE g_unk03711030[22];
    extern GAMESAVE Old_Game;

    int qrand(void);
    int Collected(int character);
    void CollectDemoCharacters(void);
    void FUN_004a8680(GAMEOBJECT *object);
    extern GAMEOBJECT *player;
    extern GAMEOBJECT *player2;
    int GetMenuID(void);
    int InsideLineXZ(float x, float z, float x0, float z0, float x1, float z1);
    int AveragePlayerPos(NUVEC *position, int unknown);
    void TurnCheatsOff(int unknown);
    int IsSRHacked1(void);
    void InitLevVehicle(int character, char *name);
    void KillGameObject(GAMEOBJECT *object, int how);
    GAMEOBJECT *AddDynamicCreature(int model, NUVEC *position, int unknown_1, char *script, void *unknown_2, void *unknown_3, int unknown_4,
                                   void *unknown_5, void *unknown_6, int unknown_7, int unknown_8);
    void PartCollide_3D(PART *part);

    void FUN_004b49a0(GAMEOBJECT *object);
    void BuildIt_SetToEnd(GIZBUILDIT *buildit);
    void Spinners_Reset(WORLDINFO *world);
    void LevChatterSfx(char *name, NUVEC *position);
    extern int g_unk0064bb64;
    extern AIMESSAGESYS *gizaimessagesys;
    extern unsigned int texanimbits;
    extern NUVEC v000;
    extern TUBE *g_unk03706590[3];
    extern float g_unk0066a25c;
    extern float g_unk00669c78;
    extern int g_unk00669da4[2];
    extern unsigned char g_unk037072e0[4];
    extern NUGSPLINE *g_unk03707ac0;
    extern float LevAlpha;
    extern float TitlesAlpha;
    extern float g_unk037063c4;
    extern NUMTX LevMtx;
    extern NUVEC TitlesStartPosition;
    extern int PlayerID[2];
    extern int g_unk03707768;
    extern NUVEC g_unk00646424[2];
    extern NUVEC g_unk0064643c;
    extern float g_unk00646448;
    extern ADDPART Default_ADDPART;
    extern GIZBUILDIT *LevBuildIt[2];
    extern AILOCATOR *g_unk0370e06c;
    extern NUINSTANIM *g_unk00669d84;
    extern PLAYERCHARACTERCONFIG g_unk0063c9d0;
}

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
    unsigned char done = 0;
    int index;
    LevChainCounterDone = done;
    for (index = 0; index < LevChainCounterCount; index++) {
        if (WORLD->chain_phase[LevChainCounter[index].chain] >= LevChainCounter[index].phase) {
            LevChainCounter[index].done = 1;
            done++;
        } else {
            LevChainCounter[index].done = 0;
        }
    }
    LevChainCounterDone = done;
}

static void LevUpdateChainCounter(int red, int green, int blue, int pickup) {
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
                        bounce = GameTimer.time_elapsed * 2.0f;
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

extern "C" int IsCategory(GAMEOBJECT *object, int category) {
    if ((object->character_data->model_flags & g_unk006463c8[category].model_flags) == g_unk006463c8[category].model_flags &&
        object->id != 0xa2 && object->id != 0xa3 &&
        ((g_unk006463c8[category].model_flags & CHARACTER_MODEL_JEDI) == 0 ||
         (object->id != 0x37 && object->id != 0x3b && object->id != 0xbd))) {
        return 1;
    }
    return 0;
}

static int FUN_00468b30(int character) {
    if (character == 0x7c) {
        return 0;
    }
    if ((g_unk037135c0[character].flags & CHARACTER_GAME_ALREADY_GOT_HAT) != 0) {
        return 0;
    }
    if (CanPullLevers(character) != 0) {
        return 1;
    }
    return 0;
}

/* Whether a character of the list is of the kind (and can pull levers). */
static int InModelListFlags(APICHARACTERMODELLIST *list, unsigned int flags, int levers) {
    int id;
    int collection;
    if (list != NULL) {
        for (; list->model_id != -1; list++) {
            if (Collected(list->model_id) != 0) {
                id = list->model_id;
                if ((CDataList[id].model_flags & flags) == flags && id != 0xa2 && id != 0xa3) {
                    collection = g_unk037135c0[id].collect_index;
                    if ((collection == -1 || MasterCollection.items[collection].kind != 4) &&
                        ((flags & CHARACTER_MODEL_JEDI) == 0 || (id != 0x37 && id != 0x3b && id != 0xbd)) &&
                        (levers == 0 || FUN_00468b30(id) != 0)) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/* A character of the kind that the player has, at random; -1 without one. */
static int RandomIDFromFlags(unsigned int flags, int levers, APICHARACTERMODELLIST *list) {
    int ids[CHARCOUNT];
    int count = 0;
    int id;
    int collected;
    int collection;
    for (id = 0; id < CHARCOUNT; id++) {
        if (list != NULL && InModelList(list, id, NULL) != 0) {
            continue;
        }
        if (CDataList[id].game_character == &g_unk0063c9d0 || CDataList[id].move_fn == FUN_004a8680) {
            continue;
        }
        if ((CDataList[id].model_flags & flags) != flags && ((flags & CHARACTER_MODEL_BOUNTY_HUNTER) == 0 || id != 0x7c)) {
            continue;
        }
        collected = Collected(id);
        if (collected == 0) {
            continue;
        }
        if (collected == 4 && (Old_Game.header_00 != 0 || g_unk006439d2 == 0)) {
            continue;
        }
        if (id == 0xa2 || id == 0xa3) {
            continue;
        }
        collection = g_unk037135c0[id].collect_index;
        if (collection != -1 && MasterCollection.items[collection].kind == 4) {
            continue;
        }
        if ((flags & CHARACTER_MODEL_JEDI) != 0 && (id == 0x37 || id == 0x3b || id == 0xbd)) {
            continue;
        }
        if (levers != 0 && FUN_00468b30(id) == 0) {
            continue;
        }
        ids[count++] = id;
    }
    if (count > 0) {
        if (count > 1) {
            return ids[qrand() / (0xffff / count + 1)];
        }
        return ids[0];
    }
    return -1;
}

/* The vehicles that the player has; the first two of them also on their own. */
extern "C" int GetVehicleIDs(i16 *ids, int *first, int *second) {
    int count = 0;
    int index;
    int id;
    if (first != NULL) {
        *first = -1;
    }
    if (second != NULL) {
        *second = -1;
    }
    for (index = 0; index < MasterCollection.grid_count; index++) {
        id = MasterCollection.items[index].id;
        if ((CDataList[id].model_flags & (CHARACTER_MODEL_MINIKIT | CHARACTER_MODEL_VEHICLE)) == CHARACTER_MODEL_VEHICLE &&
            Collected(id) != 0) {
            ids[count] = id;
            count++;
            if (first != NULL) {
                if (*first == -1) {
                    *first = id;
                } else if (second != NULL && *second == -1) {
                    *second = id;
                }
            }
        }
    }
    return count;
}

/* The minikits of the areas that the player has (or all of them), then those of the bonus characters. */
extern "C" int GetMiniKitIDs(int all, i16 *ids, int *area, int *first, int *second) {
    int count = 0;
    int areas = 0;
    int index;
    int id;
    if (area != NULL) {
        *area = -1;
    }
    if (first != NULL) {
        *first = -1;
    }
    if (second != NULL) {
        *second = -1;
    }
    for (index = 0; index < 29; index++) {
        id = AData[index].minikit_id;
        if (id != -1 && (all != 0 || Game.area_save[index].minikit_complete != 0)) {
            areas++;
            if (ids != NULL) {
                ids[count++] = id;
            }
            if (area != NULL && *area == -1) {
                *area = index;
            }
            if (first != NULL) {
                if (*first == -1) {
                    *first = id;
                } else if (second != NULL && *second == -1) {
                    *second = id;
                }
            }
        }
    }
    if (ids != NULL) {
        for (index = 0; index < 22; index++) {
            id = g_unk0064c830[index];
            if (id != -1 && (all != 0 || g_unk03711030[index].complete != 0)) {
                ids[count++] = id;
            }
        }
        ids[count] = -1;
    }
    return areas;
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
        FreePlayCharacters[FreePlayCharacterCount].count = 1;
        FreePlayCharacterCount++;
        FreePlayCharacters[FreePlayCharacterCount].model_id = -1;
        return 1;
    }
    return 0;
}

/* The characters that the players can change to in free play: the two chosen ones, what the area adds, and one of each
 * category that is still missing. */
extern "C" void MakeFreePlayModelList(int character_1, int character_2, int area) {
    int characters[2];
    i16 minikits[0xe8];
    unsigned int flags;
    i16 *extra;
    int index;
    int id;
    int found;
    FreePlayCharacterCount = 0;
    g_unk03707524 = 0;
    g_unk03707760 = 0;
    if (character_1 == -1) {
        character_1 = -1;
        character_2 = -1;
    }
    characters[0] = character_1;
    characters[1] = character_2;
    if (GAMEDEMO != 0) {
        CollectDemoCharacters();
    }
    flags = AData[area].flags;
    if ((flags & 5) == 5) {
        for (index = 0; index < 2; index++) {
            if (characters[index] != -1) {
                FUN_00468f90(characters[index]);
            }
        }
        GetMiniKitIDs(g_unk03707840, minikits, NULL, NULL, NULL);
        for (index = 0; minikits[index] != -1; index++) {
            FUN_00468f90(minikits[index]);
        }
        if (g_unk0066a258 != 0 || FreePlayCharacterCount == 1) {
            FreePlayPlayers[1] = FreePlayPlayers[0];
        }
        FreePlayPlayers[2] = -1;
    } else if (GAMEDEMO != 0) {
        FUN_00468f90(0xa2);
        FUN_00468f90(0xa3);
        FreePlayPlayers[0] = 0xa2;
        FreePlayCharacterCount = 2;
        FreePlayPlayers[1] = FreePlayPlayers[0];
        FreePlayPlayers[2] = -1;
    } else {
        for (index = 0; index < 2; index++) {
            id = characters[index];
            if (id == -1 && Player[index] != NULL) {
                id = Player[index]->id;
            }
            FUN_00468f90(id);
        }
        if (g_unk0066a258 != 0 || FreePlayCharacterCount == 1) {
            FreePlayPlayers[1] = FreePlayPlayers[0];
            FreePlayPlayers[2] = -1;
        } else {
            FreePlayPlayers[FreePlayCharacterCount] = -1;
        }
    }
    if (area != -1 && AData[area].free_play_characters != NULL) {
        for (extra = AData[area].free_play_characters; *extra != -1; extra++) {
            FUN_00468f90(*extra);
            g_unk03707524++;
        }
    }
    if ((flags & 1) != 0) {
        if ((flags & 4) != 0) {
            if (FreePlayPlayers[1] == -1 || (CDataList[FreePlayPlayers[1]].model_flags & CHARACTER_MODEL_MINIKIT) == 0) {
                FreePlayPlayers[1] = FreePlayPlayers[0];
            }
        } else {
            int vehicles[32] = {0x1f, 0x22, 0x1b, 0x21, 0x20, 0x7b, 0xb1, 0xcc, 0xc1, 6, -1};
            for (index = 0; vehicles[index] != -1; index++) {
                if (Collected(vehicles[index]) != 0 && FUN_00468f90(vehicles[index]) != 0) {
                    g_unk03707760++;
                }
            }
            if (g_unk0066a258 != 0) {
                FreePlayPlayers[1] = FreePlayPlayers[0];
            }
        }
        g_unk0066a258 = 0;
    } else {
        g_unk0066a258 = 0;
        if (GAMEDEMO != 0) {
            for (extra = g_unk00641c78; *extra != -1; extra++) {
                FUN_00468f90(*extra);
                g_unk03707760++;
            }
        } else {
            found = 0;
            for (index = 0; index < 8; index++) {
                if (InModelListFlags(FreePlayCharacters, g_unk006463c8[index].model_flags, 0) == 0) {
                    id = -1;
                    if (found == 0) {
                        id = RandomIDFromFlags(g_unk006463c8[index].model_flags, 1, NULL);
                        if (id != -1) {
                            found = 1;
                        }
                    }
                    if (id == -1) {
                        id = RandomIDFromFlags(g_unk006463c8[index].model_flags, 0, NULL);
                    }
                    if (id != -1) {
                        FUN_00468f90(id);
                        g_unk03707760++;
                    }
                }
            }
            if (InModelListFlags(FreePlayCharacters, CHARACTER_MODEL_BLASTER | CHARACTER_MODEL_ZIPUP, 1) == 0) {
                id = RandomIDFromFlags(CHARACTER_MODEL_BLASTER | CHARACTER_MODEL_ZIPUP, 1, FreePlayCharacters);
                if (id != -1) {
                    FUN_00468f90(id);
                    g_unk03707760++;
                }
            }
        }
    }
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
    switch (LevFlag[lock]) {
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
            LevFlag[lock] = 1;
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
    LevFlag[lock] = 2;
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
    switch (LevFlag[lock]) {
        case 0:
            if (LevObstFinished(first, count, 0) == 0) {
                return 0;
            }
            if (time <= 0.0f) {
                break;
            }
            LevFlag[lock] = 1;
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
    LevFlag[lock] = 2;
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

static void FinishObstNewLevel(int lock, int first, int count, float time, int level) {
    if (FinishObst(lock, first, count, time) != 0) {
        GoToNewLevel(level);
    }
}

extern "C" int KillBoss(int character, int lock, float time) {
    GAMEOBJECT *object;
    switch (LevFlag[lock]) {
        case 0:
            object = FindGameObject(character, 1, 1, 1, 0);
            if (object == NULL || !object->unknown_dcc_24 || (object->dead == 0 && object->current_hp != 0)) {
                return 0;
            }
            if (time <= 0.0f) {
                break;
            }
            LevFlag[lock] = 1;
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
    LevFlag[lock] = 2;
    return 1;
}

/* Chooses which level is behind the door line of the level: the side of it that the position (or the players) is on. */
static int FindDoorTo(NUVEC *position, int level_1, int level_2) {
    NUGSPLINE *line;
    NUVEC *points;
    NUVEC pos;
    line = WORLD->door_line;
    if (line != NULL) {
        if (position != NULL) {
            pos = *position;
        } else if (AveragePlayerPos(&pos, 0) == 0) {
            return 0;
        }
        points = (NUVEC *)line->pts;
        if (InsideLineXZ(pos.x, pos.z, points[0].x, points[0].z, points[1].x, points[1].z) != 0) {
            g_unk0064bb64 = level_1;
            return 1;
        }
        g_unk0064bb64 = level_2;
        return 1;
    }
    return 0;
}

void Titles_Init(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "title", 1);
    LevAlpha = 1.0f;
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0) {
        LevMtx = *NuSpecialGetDrawMtx(&LevHSpecial[0]);
        NuSpecialSetVisibility(&LevHSpecial[0], 0);
        TitlesStartPosition.x = LevMtx._30;
        TitlesStartPosition.y = 0.0f;
        TitlesStartPosition.z = LevMtx._32 - 0.5f;
    }
    TitlesAlpha = 1.0f;
    if (GAMEDEMO != 0) {
        GAMEDEMO = 1;
    }
    TurnCheatsOff(0);
    if (GAMEDEMO == 0) {
        PlayerID[0] = 0x12;
        PlayerID[1] = 0xca;
    }
}

void Titles_Update(WORLDINFO *world) {
    float target;
    int menu;
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0) {
        menu = GetMenuID();
        if (menu == -1 || menu == 0 || menu == 2 || menu == 5) {
            target = 1.0f;
        } else {
            target = 0.0f;
        }
        LevAlpha = SeekLinearF(LevAlpha, target, FRAMETIME + FRAMETIME);
    }
    TitlesAlpha = SeekLinearF(TitlesAlpha, 1.0f, FRAMETIME + FRAMETIME);
}

void Titles_Draw(WORLDINFO *world) {
    NUMTX matrix;
    float scale;
    float angle;
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0 && LevAlpha > 0.0f) {
        matrix = LevMtx;
        if (GameTimer.time_elapsed < 4.0f) {
            scale = GameTimer.time_elapsed * 0.25f;
            scale = NU_SIN_LUT((int)(scale * 16384.0f));
            matrix._30 = (LevMtx._30 - TitlesStartPosition.x) * scale + TitlesStartPosition.x;
            matrix._31 = (LevMtx._31 - TitlesStartPosition.y) * scale + TitlesStartPosition.y;
            matrix._32 = (LevMtx._32 - TitlesStartPosition.z) * scale + TitlesStartPosition.z;
        }
        angle = LevAlpha * 16384.0f;
        NuSpecialDrawAtAlpha(&LevHSpecial[0], &matrix, (1.0f - NU_SIN_LUT((int)(angle + 16384.0f))) * g_unk037063c4 * TitlesAlpha);
    }
}

void BlockadeRunnerA_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "main_door");
}

static void AddLevChainCounter(int chain, int phase, int obstacle) {
    if (LevChainCounterCount < 4) {
        LevChainCounter[LevChainCounterCount].chain = chain;
        LevChainCounter[LevChainCounterCount].phase = phase;
        LevChainCounter[LevChainCounterCount].obstacle = obstacle;
        LevChainCounterCount++;
    }
}

void BlockadeRunnerB_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "berry");
    LevGizObst[1] = Obstacle_Find(world, "berry_01");
    LevGizObst[2] = Obstacle_Find(world, "berry_02");
    LevGizObst[3] = Obstacle_Find(world, "berry_03");
    AddLevChainCounter(6, 1, 1);
    AddLevChainCounter(7, 1, 2);
    AddLevChainCounter(8, 1, 3);
    InitLevChainChar(0x1c, "towncar_1");
    LevForceObj[0] = FindForceObject(world, "t_small_01_pop", 0);
    LevForceObj[10] = FindForceObject(world, "arm_pop_1_h1", 0);
    LevForceObj[11] = FindForceObject(world, "arm_pop_1_h2", 0);
    LevForceObj[12] = FindForceObject(world, "arm_pop_1_h3", 0);
    LevForceObj[13] = FindForceObject(world, "arm_pop_1_h4", 0);
    LevForceObj[14] = FindForceObject(world, "arm_pop_1_h5", 0);
    LevForceObj[15] = FindForceObject(world, "arm_pop_2_h1", 0);
    LevForceObj[16] = FindForceObject(world, "arm_pop_2_h2", 0);
    LevForceObj[17] = FindForceObject(world, "arm_pop_2_h3", 0);
    LevForceObj[18] = FindForceObject(world, "arm_pop_2_h4", 0);
    LevForceObj[19] = FindForceObject(world, "arm_pop_2_h5", 0);
}

void BlockadeRunnerB_Reset(WORLDINFO *world) {
    GIZFORCEBLOWUP *blowup;
    int arm;
    int first = 10;
    int index;
    int part;
    FUN_00468420();
    for (arm = 0; arm < 2; arm++, first += 5) {
        if (FUN_00469520(first, 5) != 0) {
            for (index = 0; index < 5; index++) {
                if (LevForceObj[first + index] != NULL && FindForceBlowUp(world, LevForceObj[first + index], NULL, NULL) != NULL) {
                    LevForceObj[first + index]->flags |= 0x101;
                    BlowUpForceObject(LevForceObj[first + index], 0, -1);
                    NuSpecialSetVisibility(&LevForceObj[first + index]->special, 0);
                }
            }
        } else if (world->chain_phase[4 + arm] == 1) {
            for (index = 0; index < 5; index++) {
                if (LevForceObj[first + index] != NULL) {
                    blowup = FindForceBlowUp(world, LevForceObj[first + index], NULL, NULL);
                    if (blowup != NULL) {
                        ResetForceObjectSingle(LevForceObj[first + index], 1);
                        for (part = 0; part < blowup->part_count; part++) {
                            if ((blowup->parts[part].flags & 2) != 0) {
                                NuSpecialSetVisibility(&blowup->parts[part].special, 0);
                            }
                        }
                        NuSpecialSetVisibility(&LevForceObj[first + index]->special, index == 0);
                    }
                }
            }
        }
    }
}

void BlockadeRunnerB_Update(WORLDINFO *world) {
    LevUpdateChainCounter(0x7f, 0, 0xff, 1);
    if (LevPickup[1] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(1);
    }
    if (LevPickup[2] == 0 && FUN_00469520(0, 1) != 0) {
        SetLevPickupFlag(2);
    }
}

void BlockadeRunnerC_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "car_ramp");
    LevGizObst[1] = Obstacle_Find(world, "C3PO_door1");
}

void BlockadeRunnerC_Update(WORLDINFO *world) {
    if (LevPickup[4] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(4);
    }
    if (g_unk03707768 == 0) {
        if (FreePlay != 0 || (player != NULL && player->sock_index == 1) || (player2 != NULL && player2->sock_index == 1)) {
            g_unk03707768 = 1;
        }
    }
}

void BlockadeRunnerD_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "C3PO_door1");
    LevGizObst[1] = Obstacle_Find(world, "C3PO_door2");
    LevGizObst[2] = Obstacle_Find(world, "R2_door5");
    LevGizObst[3] = Obstacle_Find(world, "flower_01");
    LevGizObst[4] = Obstacle_Find(world, "flower_02");
    LevGizObst[5] = Obstacle_Find(world, "flower_03");
    AddLevChainCounter(0xb, 1, 3);
    AddLevChainCounter(0xc, 1, 4);
    AddLevChainCounter(0xd, 1, 5);
    LevGizObst[6] = Obstacle_Find(world, "flower");
    LevGizObst[7] = Obstacle_Find(world, "bath");
}

static void PartKill_EjectedCreature(PART *part, int mode) {
    int index;
    for (index = 0; index < 8; index++) {
        if (LevGamePart[index] == part) {
            if (LevGameObject[index] != NULL) {
                KillGameObject(LevGameObject[index], 4);
                LevGameObject[index] = NULL;
            }
            LevGamePart[index] = NULL;
        }
    }
}

static int PartKill_DrawCreature(PART *part) {
    return 0;
}

/* Throws a trooper out of one of the two doors, as a part that a creature moves with. */
static void BlockadeRunnerD_EjectCreature(int door) {
    int characters[4] = {0xf, 0x2b, 0xf, 0x30};
    ADDPART ap;
    NUMTX matrix;
    int index;
    for (index = 0; index < 8; index++) {
        if (LevGamePart[index] == NULL) {
            NuMtxSetTranslation(&matrix, &g_unk00646424[door]);
            LevGameObject[index] =
                AddDynamicCreature(characters[qrand() / 0x4000], &g_unk00646424[door], 0, "default", NULL, NULL, 0, NULL, NULL, 0, 0);
            if (LevGameObject[index] != NULL) {
                LevGameObject[index]->bolts_dont_get_deflected_back = 1;
                LevGameObject[index]->ai_packet.anim_override[0] = 0x8e;
                LevGameObject[index]->ai_packet.anim_override[1] = 5;
                LevGameObject[index]->flags_ef0 |= 0x800000;
                ap = Default_ADDPART;
                ap.mtx = &matrix;
                ap.mom = &g_unk0064643c;
                ap.radius = 0.15f;
                ap.collide_radius = 0.15f;
                ap.gravity = 0.0f;
                ap.hspecial = &WORLD->level_objects[537].special;
                ap.flags = 0x8698;
                ap.CollideFn = PartCollide_3D;
                ap.KillFn = PartKill_EjectedCreature;
                ap.DrawFn = PartKill_DrawCreature;
                ap.frametime = FRAMETIME;
                LevGamePart[index] = AddPart(&ap);
                LevGamePart[index]->life = 30.0f;
                if (LevGamePart[index] == NULL) {
                    KillGameObject(LevGameObject[index], 4);
                    LevGameObject[index] = NULL;
                }
                return;
            }
        }
    }
}

void BlockadeRunnerD_Update(WORLDINFO *world) {
    int index;
    for (index = 0; index < 8; index++) {
        if (LevGameObject[index] != NULL && LevGamePart[index] != NULL) {
            if (LevGamePart[index]->active) {
                LevGameObject[index]->movement_mode = 4;
                LevGameObject[index]->transform = LevGamePart[index]->mtx;
                LevGameObject[index]->position = *(NUVEC *)&LevGameObject[index]->transform._30;
            }
            if (!LevGamePart[index]->active || LevGamePart[index]->KillFn != PartKill_EjectedCreature) {
                KillGameObject(LevGameObject[index], 4);
                LevGameObject[index] = NULL;
            }
        }
    }
    for (index = 0; index < 2; index++) {
        if (LevGizObst[index] != NULL && LevGizObst[index]->anim_set != NULL) {
            switch (LevFlag[index]) {
                case 0:
                    if (GameAnimSet_Playing(LevGizObst[index]->anim_set) != 0) {
                        LevFlag[index] = 1;
                    }
                    break;
                case 1:
                    if (GameAnimSet_GetCurrentFrame(LevGizObst[index]->anim_set, 0) > g_unk00646448) {
                        LevFlag[index] = 2;
                        BlockadeRunnerD_EjectCreature(index);
                    }
                    break;
                case 2:
                    if (GameAnimSet_GetState(LevGizObst[index]->anim_set) == 0) {
                        LevFlag[index] = 0;
                    }
                    break;
            }
        }
    }
    LevUpdateChainCounter(0, 0xff, 0, 3);
    if (LevPickup[3] == 0 && LevObstFinished(6, 1, 0) != 0) {
        SetLevPickupFlag(3);
    }
    if (FreePlay != 0) {
        FinishObstCompleteLevel(2, 2, 1, 1.0f);
    } else {
        FinishObstNewLevel(2, 2, 1, 1.0f, 6);
    }
    if (LevPickup[20] == 0 && LevObstFinished(7, 1, 0) != 0) {
        SetLevPickupFlag(20);
    }
}

void Tatooine_BlownUpBlowUp(BLOWNUP *blown_up) {
    if (blown_up != NULL && blown_up->blowup != NULL && NuStrIStr(blown_up->blowup->name, "womp_gen") != NULL) {
        AddDynamicCreature(0xa1, &blown_up->blowup->position, 0, "spawned_womprat", NULL, NULL, 1, NULL, NULL, 0, 0);
    }
}

void TatooineA_Init(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[10], "pipes_blow_01", 1);
    LevFlag[0] = 0;
}

void TatooineA_Update(WORLDINFO *world) {
    if (NuSpecialGetVisibilityFn(&LevHSpecial[10]) != 0) {
        PlaySfx("env_shower_lp", NuSpecialGetDrawPos(&LevHSpecial[10]));
    }
}

void TatooineDInit(WORLDINFO *world) {
    char *names[7] = {"force_stack_01", "force_stack_02", "platform_01", "platform_02", "platform_03", "zipplat01", NULL};
    int direction;
    int index;
    for (index = 0; index < 88 && names[index] != NULL; index++) {
        NuSpecialFind(world->current_gscn, &LevHSpecial[index], names[index], 1);
    }
    LevForceObj[0] = FindForceObject(world, "chute_null", 0);
    LevPathCnx[0] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat1_a", "plat1_b", &direction);
    LevPathCnx[1] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat2_a", "plat2_b", &direction);
    LevPathCnx[2] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat3_a", "plat3_b", &direction);
    LevPathCnx[3] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat4_a", "plat4_b", &direction);
    LevPathCnx[4] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat4_b", "plat4_c", &direction);
    LevPathCnx[5] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat4_a", "plat4_d", &direction);
    LevPathCnx[6] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat5_a", "plat5_b", &direction);
    LevPathCnx[7] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "plat6_a", "plat6_b", &direction);
    LevBuildIt[0] = BuildIt_Find(world, "zip2_build");
    LevGizObst[0] = Obstacle_Find(world, "start_lift");
}

void TatooineDUpdate(WORLDINFO *world) {
    int done[88];
    NUINSTANIM *instance;
    NUANIMDATA *anim;
    int index;
    int open;
    if (IsSRHacked1() != 0 && world->chain_phase[6] > 0) {
        ObstacleChain_SetPhase(world, 6, 0, 0);
    }
    for (index = 0; index < 88 && NuSpecialExistsFn(&LevHSpecial[index]) != 0; index++) {
        done[index] = 0;
        instance = NuSpecialGetInstAnim(&LevHSpecial[index]);
        if (instance != NULL) {
            anim = world->current_gscn->instanimdata[instance->anim_ix];
            if (anim != NULL && NuAnimEndFrameOld(anim) <= instance->ltime) {
                done[index] = 1;
            }
        }
    }
    if (LevGizObst[0] != NULL && Obstacle_Finished(LevGizObst[0]) != 0) {
        done[6] = 1;
    }
    if (LevBuildIt[0] != NULL && LevBuildIt[0]->complete != 0) {
        done[7] = 1;
    }
    for (index = 0; index < 16; index++) {
        if (LevPathCnx[index] == NULL) {
            return;
        }
        open = 0;
        switch (index) {
            case 0:
                if (done[0] != 0 && done[1] != 0) {
                    open = 1;
                }
                break;
            case 1:
                if (done[0] != 0 && done[1] != 0 && done[3] != 0) {
                    open = 1;
                }
                break;
            case 2:
                if (done[2] != 0 && done[3] != 0) {
                    open = 1;
                }
                break;
            case 3:
                if (done[2] != 0 && done[5] != 0) {
                    open = 1;
                }
                break;
            case 4:
                if (done[4] != 0 && done[5] != 0) {
                    open = 1;
                }
                break;
            case 5:
                if (done[2] != 0 && done[7] != 0) {
                    open = 1;
                }
                break;
            case 6:
                if (done[4] != 0 && done[6] != 0) {
                    open = 1;
                }
                break;
            case 7:
                if (done[6] != 0) {
                    open = 1;
                }
                break;
        }
        if (open != 0) {
            LevPathCnx[index]->flags[0] &= 0x7fffffff;
            LevPathCnx[index]->flags[1] &= 0x7fffffff;
        } else {
            LevPathCnx[index]->flags[0] |= 0x80000000;
            LevPathCnx[index]->flags[1] |= 0x80000000;
        }
    }
}

void TatooineE_Init(WORLDINFO *world) {
    InitLevVehicle(0xa, "landspeeder_terr");
    InitLevChainChar(0x31, "speeder_1");
    InitLevVehicle(0xa, "landspeeder2_terr");
    InitLevChainChar(0x32, "speeder_2");
    LevForceObj[0] = FindForceObject(WORLD, "mower_final", 0);
    if (LevForceObj[0] != NULL) {
        g_unk00669d84 = NuSpecialGetInstAnim(&LevForceObj[0]->special);
    }
    LevGizObst[0] = Obstacle_Find(world, "end_loader");
    g_unk0370e06c = AIPathFindLocator(world->ai_sys, "SpeederReset");
}

void TatooineE_Reset(WORLDINFO *world) {
    GAMEOBJECT *object = FindGameObject(0xa, 0, 1, 1, 0);
    NUVEC *position;
    if (object != NULL && g_unk0370e06c != NULL) {
        position = &g_unk0370e06c->pos;
        object->position = *position;
        object->ai_update_position = *position;
    }
}

void TatooineBInit(WORLDINFO *world) {
    char name[32];
    int found = 0;
    int index;
    int obstacle;
    int special;
    int force;
    LevSfxId[0] = GetSfxId("conveyorlp");
    for (index = 0; index < world->tube_count; index++) {
        if (NuStrCmp(world->tubes[index].name, "tube1") == 0) {
            g_unk03706590[0] = &world->tubes[index];
            found++;
        } else if (NuStrCmp(world->tubes[index].name, "tube2") == 0) {
            g_unk03706590[1] = &world->tubes[index];
            found++;
        } else if (NuStrCmp(world->tubes[index].name, "tube3") == 0) {
            g_unk03706590[2] = &world->tubes[index];
            found++;
        }
        if (found == 3) {
            break;
        }
    }
    obstacle = 0;
    LevGizObst[obstacle++] = Obstacle_Find(world, "R2_opendoor2");
    for (index = 1; index <= 8; index++) {
        sprintf(name, "gateopen_t%d", index);
        LevGizObst[obstacle++] = Obstacle_Find(world, name);
    }
    memset(name, 0, sizeof(name));
    for (index = 0; index < 5; index++) {
        sprintf(name, "corrlight_0%d", index + 1);
        LevGizObst[obstacle++] = Obstacle_Find(world, name);
    }
    LevGizObst[obstacle++] = Obstacle_Find(world, "r2_cover");
    if (LevGizObst[obstacle - 1] != NULL) {
        Obstacle_SetToStart(LevGizObst[obstacle - 1]);
        Obstacle_Lock(NULL, LevGizObst[obstacle - 1]);
    }
    LevGizObst[obstacle++] = Obstacle_Find(world, "R2_pan2");
    LevGizObst[obstacle++] = Obstacle_Find(world, "main_gate_open");
    LevGizObst[obstacle] = Obstacle_Find(world, "mgate_handle1c");
    LevGizObst[obstacle + 1] = Obstacle_Find(world, "mgate_handle2c");
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "repulsor1", 1);
    g_unk0066a25c = NuSpecialGetDrawMtx(&LevHSpecial[0])->_31;
    for (index = 1; index <= 3; index++) {
        sprintf(name, "cage%d_greenlight", index);
        NuSpecialFind(world->current_gscn, &LevHSpecial[index], name, 1);
    }
    for (index = 1; index <= 3; index++) {
        sprintf(name, "cage%d_redlight", index);
        NuSpecialFind(world->current_gscn, &LevHSpecial[3 + index], name, 1);
    }
    NuSpecialSetVisibility(&LevHSpecial[1], 0);
    NuSpecialSetVisibility(&LevHSpecial[2], 0);
    NuSpecialSetVisibility(&LevHSpecial[3], 0);
    NuSpecialSetVisibility(&LevHSpecial[4], 1);
    NuSpecialSetVisibility(&LevHSpecial[5], 1);
    NuSpecialSetVisibility(&LevHSpecial[6], 1);
    for (index = 1; index <= 8; index++) {
        sprintf(name, "gateopen_so%d", index);
        NuSpecialFind(world->current_gscn, &LevHSpecial[6 + index], name, 1);
    }
    for (index = 1; index <= 8; index++) {
        sprintf(name, "gateopen_sp%d", index);
        NuSpecialFind(world->current_gscn, &LevHSpecial[14 + index], name, 1);
    }
    sprintf(name, "repulsorlights");
    NuSpecialFind(world->current_gscn, &LevHSpecial[23], name, 1);
    sprintf(name, "repulsor_particle");
    NuSpecialFind(world->current_gscn, &LevHSpecial[24], name, 1);
    special = 25;
    for (index = 1; index <= 8; index++) {
        sprintf(name, "gateopen_t%d", index);
        NuSpecialFind(world->current_gscn, &LevHSpecial[special++], name, 1);
    }
    g_unk037072e0[0] = 0;
    g_unk037072e0[1] = 0;
    g_unk037072e0[2] = 0;
    g_unk037072e0[3] = 0;
    force = 0;
    for (index = 1; index < 6; index++) {
        sprintf(name, "wallmachine%d_handle", index);
        LevForceObj[force++] = FindForceObject(world, name, 0);
        g_unk037072e0[0]++;
    }
    for (index = 7; index < 12; index++) {
        sprintf(name, "wallmachine%d_handle", index);
        LevForceObj[force++] = FindForceObject(world, name, 0);
        g_unk037072e0[0]++;
    }
    if (NuSpecialFind(world->current_gscn, &LevHSpecial[special], "df_floorgrate_01", 1) != 0) {
        g_unk00669da4[0] = special++;
    } else {
        g_unk00669da4[0] = -1;
    }
    found = NuSpecialFind(world->current_gscn, &LevHSpecial[special], "df_floorgrate_03", 1);
    g_unk00669da4[1] = special;
    if (found == 0) {
        g_unk00669da4[1] = -1;
    }
    LevFlag[0] = 0;
    LevFlag[1] = 0;
    g_unk03707ac0 = NuSplineFind(world->current_gscn, "r2_switch_lineup2");
    g_unk00669c78 = g_unk0066a25c;
    LevTime[0] = 0.0f;
}

void MosEisleyA_Init(WORLDINFO *world) {
    InitLevVehicle(0xa, "speeder_terrain");
    LevGizObst[0] = Obstacle_Find(world, "carrot");
    LevGizObst[1] = Obstacle_Find(world, "water");
    LevGizObst[2] = Obstacle_Find(world, "carrot1");
    LevGizObst[3] = Obstacle_Find(world, "carrot2");
    LevGizObst[4] = Obstacle_Find(world, "carrot3");
    AddLevChainCounter(8, 2, 3);
    AddLevChainCounter(0xc, 2, 4);
    AddLevChainCounter(0xf, 2, 2);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "water", 1);
    LevFlag[0] = 1;
}

void BlockadeRunnerD_Reset(WORLDINFO *world) {
    FUN_00468420();
}

void MosEisleyA_Update(WORLDINFO *world) {
    LevUpdateChainCounter(0xff, 0x7f, 0, 1);
    if (LevPickup[1] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(1);
    }
    if (LevPickup[3] == 0 && LevObstFinished(1, 1, 0) != 0) {
        SetLevPickupFlag(3);
    }
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0 && NuSpecialGetVisibilityFn(&LevHSpecial[0]) != 0) {
        if (NuSpecialGetInstAnim(&LevHSpecial[0])->playing) {
            LevFlag[0] = 0;
        } else if (LevFlag[0] != 0) {
            PlaySfx("env_jacuzzi_lp", NuSpecialGetPos(&LevHSpecial[0]));
        }
    }
}

void MosEisleyB_Init(WORLDINFO *world) {
    InitLevVehicle(0xa, "speeder_terrain");
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "land_speeder_terrain1", 1);
    LevGizObst[0] = Obstacle_Find(world, "car_wash");
}

void MosEisleyC_Init(WORLDINFO *world) {
    LevForceObj[0] = FindForceObject(world, "spark1", 0);
    LevForceObj[1] = FindForceObject(world, "spark2", 0);
    LevForceObj[2] = FindForceObject(world, "spark3", 0);
    LevForceObj[3] = FindForceObject(world, "spark4", 0);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "force_field", 1);
    LevFlag[0] = 1;
    LevFlag[1] = 0;
}

/* The droid beam hums between the generators that still work. */
void MosEisleyC_Update(WORLDINFO *world) {
    NUVEC position = v000;
    NUVEC size;
    NUINSTANIM *instance;
    NUMTX *matrix;
    int count = 0;
    int found = 0;
    float scale;
    if (LevForceObj[0] != NULL && (LevForceObj[0]->flags & 0x100) == 0) {
        position.x += LevForceObj[0]->position.x;
        position.y += LevForceObj[0]->position.y;
        position.z += LevForceObj[0]->position.z;
        count++;
        found = 1;
    }
    if (LevForceObj[1] != NULL && (LevForceObj[1]->flags & 0x100) == 0) {
        position.x += LevForceObj[1]->position.x;
        position.y += LevForceObj[1]->position.y;
        position.z += LevForceObj[1]->position.z;
        count++;
        found = 1;
    }
    if (LevForceObj[2] != NULL && (LevForceObj[2]->flags & 0x100) == 0) {
        position.x += LevForceObj[2]->position.x;
        position.y += LevForceObj[2]->position.y;
        position.z += LevForceObj[2]->position.z;
        count++;
        found = 1;
    }
    if (LevForceObj[3] != NULL && (LevForceObj[3]->flags & 0x100) == 0) {
        position.x += LevForceObj[3]->position.x;
        position.y += LevForceObj[3]->position.y;
        position.z += LevForceObj[3]->position.z;
        count++;
        found = 1;
    }
    if (found != 0) {
        scale = 1.0f / count;
        position.x *= scale;
        position.y *= scale;
        position.z *= scale;
        PlaySfx("Droid_BeamLp", &position);
    }
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0) {
        instance = NuSpecialGetInstAnim(&LevHSpecial[0]);
        if (instance != NULL) {
            matrix = NuSpecialGetDrawMtx(&LevHSpecial[0]);
            if (instance->playing && LevFlag[1] == 0) {
                PlaySfx("FFieldOff", (NUVEC *)&matrix->_30);
                LevFlag[1] = 1;
            }
            if (LevFlag[0] != 0) {
                size = *(NUVEC *)&matrix->_20;
                if (size.x <= 0.1f && size.y <= 0.1f && size.z <= 0.1f) {
                    LevFlag[0] = 0;
                }
                PlaySfx("FField", (NUVEC *)&matrix->_30);
            }
        }
    }
}

void MosEisleyD_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "turnip");
    LevGizObst[1] = Obstacle_Find(world, "turnip1");
    LevGizObst[2] = Obstacle_Find(world, "turnip2");
    LevGizObst[3] = Obstacle_Find(world, "turnip3");
    AddLevChainCounter(8, 2, 2);
    AddLevChainCounter(0xc, 2, 1);
    AddLevChainCounter(0xf, 2, 3);
    LevArea[0] = AISysFindArea(WORLD->ai_sys, "Hangar");
    LevForceObj[0] = FindForceObject(world, "poo_01", 0);
    LevForceObj[1] = FindForceObject(world, "poo_02", 0);
    LevForceObj[2] = FindForceObject(world, "poo_03", 0);
    LevForceObj[3] = FindForceObject(world, "poo_06", 0);
    LevForceObj[4] = FindForceObject(world, "poo_09", 0);
    LevForceObj[5] = FindForceObject(world, "poo_11", 0);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "poo_01_flower", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "poo_02_flower", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "poo_03_flower", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "poo_06_flower", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[4], "poo_09_flower", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[5], "poo_11_flower", 1);
}

void MosEisleyD_Reset(WORLDINFO *world) {
    FUN_00468420();
    LevGameObject[0] = FindGameObject(0xa6, 0x400, 1, 0, 0);
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "ShowHearts", NULL);
}

void MosEisleyD_Update(WORLDINFO *world) {
    int index;
    LevUpdateChainCounter(0xbf, 0x7f, 0x3f, 1);
    if (LevPickup[1] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(1);
    }
    for (index = 0; index < 6; index++) {
        if (NuSpecialGetVisibilityFn(&LevForceObj[index]->special) == 0) {
            NuSpecialSetVisibility(&LevHSpecial[index], 1);
        }
    }
}

void MosEisleyD_Panel(WORLDINFO *world) {
    if (LevGameObject[0] != NULL && LevGameObject[0]->dead == 0 && LevGameObject[0]->current_hp != 0 && LevAIMessage[0] != NULL &&
        LevAIMessage[0]->val == 1.0f) {
        FUN_004b49a0(LevGameObject[0]);
    }
}

void MosEisleyE_Init(WORLDINFO *world) {
    LevForceObj[0] = FindForceObject(world, "force_1_1", 0);
}

void MosEisleyE_Reset(WORLDINFO *world) {
    texanimbits &= ~2;
}

void MosEisleyE_Update(WORLDINFO *world) {
    if ((texanimbits & 2) == 0 && FUN_00469520(0, 1) != 0) {
        texanimbits |= 2;
    }
}

/* Gives a node of the path its place anew when what it stands on turns, and opens or closes its connections by their length. */
static void Local_AIPathNodeMoved(AIPATH *path, AIPATHNODE *node, int moved) {
    NUVEC delta;
    AIPATHNODE *other;
    AIPATHCNX *cnx;
    int node_index;
    int index;
    if (moved != 0) {
        node_index = node - path->nodes;
        node->miny = node->dminy + node->p.y;
        node->maxy = node->dmaxy + node->p.y;
        for (index = 0; index < node->ncnx; index++) {
            cnx = node->cnxs[index];
            if (cnx->ix[0] == node_index) {
                other = &path->nodes[cnx->ix[1]];
                cnx->xzdist = NuVecXZDist(&other->p, &node->p, &delta);
                cnx->roty = (int)(NuAtan2(delta.x, delta.z) * 10430.378f);
            } else {
                other = &path->nodes[cnx->ix[0]];
                cnx->xzdist = NuVecXZDist(&node->p, &other->p, &delta);
                cnx->roty = (int)(NuAtan2(delta.x, delta.z) * 10430.378f);
            }
            if (cnx->max_xzdist != 0.0f) {
                if (other->r + node->r + cnx->max_xzdist < cnx->xzdist) {
                    cnx->flags[0] |= 0x8000000;
                    cnx->flags[1] |= 0x8000000;
                } else {
                    cnx->flags[0] &= ~0x8000000;
                    cnx->flags[1] &= ~0x8000000;
                }
            }
        }
        node->flags |= 2;
    } else {
        node->flags &= ~2;
    }
}

void DeathStarRescueA_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "minikit_arm");
}

void DeathStarRescueA_Update(WORLDINFO *world) {
    if (LevPickup[0] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(0);
    }
}

void DeathStarRescueB_Init(WORLDINFO *world) {
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "reactor_1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "reactor_2", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "reactor_3", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[3], "reactor_4", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[4], "reactor_5", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[5], "reactor_6", 1);
    LevFlag[0] = LevFlag[1] = LevFlag[2] = LevFlag[3] = LevFlag[4] = LevFlag[5] = 0;
    LevSfxId[0] = GetSfxId("env_tractorbeam_lp");
    LevSfxId[1] = GetSfxId("env_tractorbeam_off");
}

void DeathStarRescueB_Update(WORLDINFO *world) {
    NUINSTANIM *instance;
    NUANIMDATA *anim;
    NUVEC *position;
    int finished;
    int index;
    if (LevPickup[0] == 0 && world->chain_phase[3] == 1) {
        SetLevPickupFlag(0);
    }
    for (index = 0; index < 6; index++) {
        if (LevFlag[index] == 0) {
            position = NuSpecialGetDrawPos(&LevHSpecial[index]);
            instance = NuSpecialGetInstAnim(&LevHSpecial[index]);
            if (instance != NULL) {
                anim = world->current_gscn->instanimdata[instance->anim_ix];
                finished = NuAnimEndFrameOld(anim) <= instance->ltime;
                PlaySfxByIdAndSetVolume(LevSfxId[0], position, 0.25f);
                if (finished != 0) {
                    PlaySfxByIdAndSetVolume(LevSfxId[1], NULL, 0.4f);
                    LevFlag[index] = 1;
                }
            }
        }
    }
}

void DeathStarRescueC_Init(WORLDINFO *world) {
    char name[32];
    int direction;
    int index;
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "FixIt_bridge_spin", 1);
    LevPathNode[0] = AIPathFindNode(world->ai_sys, NULL, "bridge_a");
    LevPathNode[1] = AIPathFindNode(world->ai_sys, NULL, "bridge_b");
    LevPathNode[2] = AIPathFindNode(world->ai_sys, NULL, "plat_a");
    LevPathNode[3] = AIPathFindNode(world->ai_sys, NULL, "plat_b");
    LevPathCnx[0] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "bridge_b", "plat_a", &direction);
    LevPathCnx[1] = AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "bridge_b", "plat_b", &direction);
    LevGizObst[0] = Obstacle_Find(world, "plasma");
    LevGizObst[1] = Obstacle_Find(world, "forcefield");
    for (index = 0; index < 8; index++) {
        sprintf(name, "phone_%i", index + 1);
        NuSpecialFind(world->current_gscn, &LevHSpecial[10 + index], name, 1);
    }
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "force_dummy", 1);
    LevFlag[0] = 0;
    LevBuildIt[0] = BuildIt_Find(world, "leftpanel");
    LevBuildIt[1] = BuildIt_Find(world, "rightpanel");
}

void DeathStarRescueC_Reset(WORLDINFO *world) {
    if (LevBuildIt[0] != NULL && LevBuildIt[0]->complete == 2) {
        BuildIt_SetToEnd(LevBuildIt[0]);
    }
    if (LevBuildIt[1] != NULL && LevBuildIt[1]->complete == 2) {
        BuildIt_SetToEnd(LevBuildIt[1]);
    }
    if (CutScenePlayer != NULL && NuSpecialExistsFn(&LevHSpecial[1]) != 0) {
        NuSpecialSetVisibility(&LevHSpecial[1], 0);
    }
}

void DeathStarRescueC_Update(WORLDINFO *world) {
    NUVEC direction = {0.0f, 0.0f, 1.0f};
    NUVEC old;
    NUVEC offset;
    int angle;
    int moved;
    int state;
    int limited;
    if (NuSpecialExistsFn(&LevHSpecial[0]) != 0 && LevPathNode[0] != NULL && LevPathNode[1] != NULL && LevPathNode[2] != NULL &&
        LevPathNode[3] != NULL && LevPathCnx[0] != NULL && LevPathCnx[1] != NULL) {
        NuVecMtxRotate(&direction, &direction, NuSpecialGetDrawMtx(&LevHSpecial[0]));
        angle = NuAngAdd((int)(NuAtan2(direction.x, direction.z) * 10430.378f), -0x16a8);
        old = LevPathNode[0]->p;
        offset.x = 0.0f;
        offset.y = 0.1f;
        offset.z = 0.8f;
        NuVecRotateY(&offset, &offset, angle);
        NuVecAdd(&LevPathNode[0]->p, NuSpecialGetDrawPos(&LevHSpecial[0]), &offset);
        moved = old.x != LevPathNode[0]->p.x || old.y != LevPathNode[0]->p.y || old.z != LevPathNode[0]->p.z;
        Local_AIPathNodeMoved(world->ai_sys->aipathsys->levelpath, LevPathNode[0], moved);
        offset.x = 0.0f;
        offset.y = 0.1f;
        offset.z = 2.68f;
        NuVecRotateY(&offset, &offset, angle);
        NuVecAdd(&LevPathNode[1]->p, NuSpecialGetDrawPos(&LevHSpecial[0]), &offset);
        Local_AIPathNodeMoved(world->ai_sys->aipathsys->levelpath, LevPathNode[1], moved);
        if (angle > -0x38f) {
            limited = -0x11c7;
            state = 2;
        } else if (angle > -0x11c7) {
            limited = -0x11c7;
            state = 1;
        } else {
            limited = angle;
            state = 0;
        }
        switch (state) {
            case 0:
                LevPathCnx[0]->flags[0] &= 0x7fffffff;
                LevPathCnx[0]->flags[1] &= 0x7fffffff;
                LevPathCnx[0]->flags[0] &= ~1;
                LevPathCnx[0]->flags[1] &= ~1;
                break;
            case 1:
                LevPathCnx[0]->flags[0] &= 0x7fffffff;
                LevPathCnx[0]->flags[1] &= 0x7fffffff;
                LevPathCnx[0]->flags[0] |= 1;
                LevPathCnx[0]->flags[1] |= 1;
                break;
            case 2:
                LevPathCnx[0]->flags[0] |= 0x80000000;
                LevPathCnx[0]->flags[1] |= 0x80000000;
                break;
        }
        offset.x = 0.0f;
        offset.y = 0.1f;
        offset.z = 3.2f;
        NuVecRotateY(&offset, &offset, limited);
        NuVecAdd(&LevPathNode[2]->p, NuSpecialGetDrawPos(&LevHSpecial[0]), &offset);
        Local_AIPathNodeMoved(world->ai_sys->aipathsys->levelpath, LevPathNode[2], moved);
        if (angle < 0x2aab) {
            limited = 0x38e3;
            state = 2;
        } else if (angle < 0x38e3) {
            limited = 0x38e3;
            state = 1;
        } else {
            limited = angle;
            state = 0;
        }
        switch (state) {
            case 0:
                LevPathCnx[1]->flags[0] &= 0x7fffffff;
                LevPathCnx[1]->flags[1] &= 0x7fffffff;
                LevPathCnx[1]->flags[0] &= ~1;
                LevPathCnx[1]->flags[1] &= ~1;
                break;
            case 1:
                LevPathCnx[1]->flags[0] &= 0x7fffffff;
                LevPathCnx[1]->flags[1] &= 0x7fffffff;
                LevPathCnx[1]->flags[0] |= 1;
                LevPathCnx[1]->flags[1] |= 1;
                break;
            case 2:
                LevPathCnx[1]->flags[0] |= 0x80000000;
                LevPathCnx[1]->flags[1] |= 0x80000000;
                break;
        }
        offset.x = 0.0f;
        offset.y = 0.1f;
        offset.z = 3.2f;
        NuVecRotateY(&offset, &offset, limited);
        NuVecAdd(&LevPathNode[3]->p, NuSpecialGetDrawPos(&LevHSpecial[0]), &offset);
        Local_AIPathNodeMoved(world->ai_sys->aipathsys->levelpath, LevPathNode[3], moved);
    }
    if (LevPickup[0] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(0);
    }
    if (FinishObst(0, 1, 1, 1.0f) != 0) {
        if (FreePlay != 0) {
            CompleteLevel(world);
        } else {
            NewCutScene(NULL, world, "deathstarrescue_outro");
        }
    }
    if (LevFlag[0] == 0) {
        if (NuSpecialExistsFn(&LevHSpecial[1]) != 0 && NuSpecialGetVisibilityFn(&LevHSpecial[1]) != 0) {
            PlaySfx("ffield", NuSpecialGetDrawPos(&LevHSpecial[1]));
        } else {
            LevFlag[0] = 1;
        }
    }
}

void DeathStarRescueE_Reset(WORLDINFO *world) {
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "NumTiesShot", NULL);
    LevForceObj[0] = FindForceObject(world, "tie_coins", 0);
}

void DeathStarRescueE_Update(WORLDINFO *world) {
    if (LevAIMessage[0] != NULL && LevAIMessage[0]->val >= 10.0f && LevForceObj[0] != NULL && (LevForceObj[0]->flags & 0x101) == 0) {
        BlowUpForceObject(LevForceObj[0], 1, -1);
    }
}

void DeathStarEscapeC_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "berry_trigger");
    LevGizObst[1] = Obstacle_Find(world, "berry_02");
    LevGizObst[2] = Obstacle_Find(world, "berry_03");
    LevGizObst[3] = Obstacle_Find(world, "berry_01");
    AddLevChainCounter(0x12, 1, 1);
    AddLevChainCounter(0x13, 1, 2);
    AddLevChainCounter(0x14, 1, 3);
    NuSpecialFind(world->current_gscn, &LevHSpecial[0], "lift_laser_1", 1);
    NuSpecialFind(world->current_gscn, &LevHSpecial[1], "lift_laser_2", 1);
    LevFlag[0] = 0;
    NuSpecialFind(world->current_gscn, &LevHSpecial[2], "door_push", 1);
    LevPathCnx[0] =
        AIPAthFindPathCnx(world->ai_sys, world->ai_sys->aipathsys->levelpath, "droid_rescue_a", "droid_rescue_b", &LevPathCnxDir);
}

void DeathStarEscapeC_Reset(WORLDINFO *world) {
    FUN_00468420();
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "RescuedDroids", NULL);
}

void DeathStarEscapeC_Update(WORLDINFO *world) {
    NUVEC middle;
    NUVEC other;
    NUVEC *position;
    LevUpdateChainCounter(0x7f, 0, 0xff, 2);
    if (LevPickup[2] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(2);
    }
    if (LevFlag[0] == 0) {
        middle = *NuSpecialGetDrawPos(&LevHSpecial[0]);
        other = *NuSpecialGetDrawPos(&LevHSpecial[1]);
        middle.x += other.x;
        middle.y += other.y;
        middle.z += other.z;
        middle.x *= 0.5f;
        middle.y *= 0.5f;
        middle.z *= 0.5f;
        if (NuSpecialGetVisibilityFn(&LevHSpecial[0]) != 0 && NuSpecialGetVisibilityFn(&LevHSpecial[1]) != 0) {
            PlaySfx("ffield", &middle);
        } else {
            PlaySfx("ffieldoff", &middle);
            LevFlag[0] = 1;
        }
    }
    if (LevPathCnx[0] != NULL) {
        if (NuSpecialGetVisibilityFn(&LevHSpecial[2]) != 0) {
            position = NuSpecialGetDrawPos(&LevHSpecial[2]);
            if (position != NULL && position->x < 77.25f) {
                LevPathCnx[0]->flags[0] &= 0x7fffffff;
                LevPathCnx[0]->flags[1] &= 0x7fffffff;
                if (LevAIMessage[0] != NULL) {
                    LevAIMessage[0]->val = 1.0f;
                }
                return;
            }
        }
        LevPathCnx[0]->flags[0] |= 0x80000000;
        LevPathCnx[0]->flags[1] |= 0x80000000;
    }
}

void DeathStarEscapeD_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "fridge");
    LevPickup[0] = 0;
}

void DeathStarEscapeD_Update(WORLDINFO *world) {
    NUVEC position;
    float random;
    random = qrand() * (1.0f / 65535.0f);
    position.x = random * 4.0f + 32.5f;
    position.y = -5.5f;
    random = qrand() * (1.0f / 65535.0f);
    position.z = random * 4.0f + 12.5f;
    LevChatterSfx("Dianoga_Groan", &position);
    if (LevPickup[1] == 0 && LevObstFinished(0, 1, 0) != 0) {
        SetLevPickupFlag(1);
    }
}

void DeathStarEscapeA_Init(WORLDINFO *world) {
    LevGizObst[0] = Obstacle_Find(world, "hooklever1");
    LevGizObst[1] = Obstacle_Find(world, "hookcrane1");
    LevGizObst[2] = Obstacle_Find(world, "hooklever2");
    LevGizObst[3] = Obstacle_Find(world, "hookcrane2");
    LevGizObst[4] = Obstacle_Find(world, "hooklever3");
    LevGizObst[5] = Obstacle_Find(world, "hookcrane3");
}

void DeathStarEscapeA_Reset(WORLDINFO *world) {
    u64 creatures = 0;
    int index;
    Spinners_Reset(world);
    switch (world->chain_phase[0]) {
        case 0:
            Obstacle_Reset(world, LevGizObst[0], 0, 0);
            Obstacle_Reset(world, LevGizObst[1], 0, 0);
            break;
        case 1:
            Obstacle_Reset(world, LevGizObst[2], 0, 0);
            Obstacle_Reset(world, LevGizObst[3], 0, 0);
            break;
        case 2:
            Obstacle_Reset(world, LevGizObst[4], 0, 0);
            Obstacle_Reset(world, LevGizObst[5], 0, 0);
            break;
    }
    for (index = 0; index < HIGHGAMEOBJECT; index++) {
        if (Obj[index].id == 0x9c) {
            creatures |= 1 << index;
        }
    }
}
