// from saga-pc src/legogame/gizmopickup.cpp
extern "C" {
#include <string.h>
#include "gameapi/gamelib/NewTerrain.h"
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/gizmo.h"
#include "legoapi/world.h"
#include "legogame/game_obj.h"
#include "legoapi/gameobject.h"
#include "legoapi/gamepads.h"
#include "legoapi/surfaces.h"
#include "legoapi/utilities.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nuportal.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numath.h"
#include "nu2api/numath/nutrig.h"
}
#include "legoapi/areas.h"
#include "legoapi/cheats.h"
#include "legoapi/fx.h"
#include "legoapi/gamemessages.h"
#include "legoapi/gizforce.h"
#include "legoapi/gizmoblowups.h"
#include "legoapi/minikits.h"
#include "legoapi/parts.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legogame/game.h"
#include "legogame/gamecam.h"
#include "legogame/gizmopickup.h"
#include "legogame/hint.h"
#include "legogame/hub.h"
#include "legogame/players.h"
#include "legogame/torpedo.h"

extern "C" {
    extern int MissionMode;
    extern float Fade;
    extern unsigned char LevPickup[128];
    extern int BlowUpMiniKitArea;
    extern unsigned char *RoomVisible;
    extern NUGSCN *vehicle_scene;
    extern int AreaRedBrick;
    extern int EpRedBrickCount;
    extern int AreaHackIndex;
    extern unsigned char AreaHack[2];
    extern int DoubleScore;
    extern float DoubleScoreTime;
    extern float DrawBuildUpTime;
    extern float DrawRedBrickTime;
    extern float PANEL_COINX;
    extern float PANEL_COINY;
    extern float PANEL_COINSCALE;
    extern float COINTOTAL_COINSIZE;
    extern float REDBRICKPOSX;
    extern float REDBRICKPOSY;
    extern float PANEL_REDBRICKSCALE;
    extern float MINIKITMSGTIME;
    extern float cointotal_x[2];
    extern signed char (*adtab)[4];

    int CountOpenEpisodeAreas(int episode, int area);
    void MakePartVector(NUVEC *result, NUVEC *momentum, float scale);
    void PartCollide_3D(PART *part);
    void CheckOverflow(WORLDINFO *world);
    void PlaySfxAndSetVolume(char *name, NUVEC *position, float volume);
    void NuRndrAddShadow(NUVEC *position, float radius, int alpha, int x_rotation, int y_rotation, int z_rotation);
}

extern void GameMsgUpdate_MiniKit(GAMEMESSAGE *message);
extern void PartUpdate_Torp(PART *part);

float TorpedoGrabRange2 = 36.0f;
float AREATORPEDOSCALE = 1.0f;
int print_types = 0;
float coinimpactwait = 0.0f;
float brickimpactwait = 0.0f;

static __inline float PickupFabs(float value) {
    float result;
    *(int *)&result = *(int *)&value & 0x7fffffff;
    return result;
}

static __inline float NuFsqr(float value) {
    return value * value;
}

PICKUPTYPE pickuptable[PICKUP_TYPES] = {
    {"Coin (Silver)", 0.09f, 0.045f, 5.0f, 10, 0x1d9, 1},
    {"Coin (Gold)", 0.09f, 0.045f, 5.0f, 100, 0x1e1, 1},
    {"Coin (Blue)", 0.09f, 0.045f, 3.0f, 1000, 0x1e9, 1},
    {"Health", 0.0f, 0.0f, 2.0f, 0, 0x1ed, 0},
    {"Minikit", 0.0f, 0.0f, 1.0f, 0, 0x1f0, 0x21},
    {"Red Brick", 0.0f, 0.0f, 1.0f, 0, 0x1f2, 0x21},
    {"Coin (Purple)", 0.09f, 0.045f, 3.0f, 10000, 0x1f5, 0x21},
    {"Photon Torpedo", 0.1f, 0.1f, 10.0f, 0, 0x35, 0},
    {"Evil Torpedo", 0.1f, 0.1f, 2.5f, 0, 0x35, 0},
    {"Char Pickup", 0.0f, 0.0f, 1.0f, 0, 0x1f1, 0x20},
};

unsigned char CoinTab[4] = {0, 1, 2, 6};
float COINMSGTIME = 1.0f;
float PICKUPCLIPDIST = 16.0f;
float BLUECOINPPS = 30.0f;

static void VuMtxRotateX(NUMTX *matrix, int angle) {
    float cosine = NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff];
    float sine = NuTrigTable[(angle >> 1) & 0x7fff];
    float m01 = matrix->_01;
    float m11 = matrix->_11;
    float m21 = matrix->_21;
    float m31 = matrix->_31;
    matrix->_01 = (cosine * m01) - (sine * matrix->_02);
    matrix->_02 = (cosine * matrix->_02) + (sine * m01);
    matrix->_11 = (cosine * m11) - (sine * matrix->_12);
    matrix->_12 = (cosine * matrix->_12) + (sine * m11);
    matrix->_21 = (cosine * m21) - (sine * matrix->_22);
    matrix->_22 = (cosine * matrix->_22) + (sine * m21);
    matrix->_31 = (cosine * m31) - (sine * matrix->_32);
    matrix->_32 = (cosine * matrix->_32) + (sine * m31);
}

static void VuMtxRotateY(NUMTX *matrix, int angle) {
    float cosine = NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff];
    float sine = NuTrigTable[(angle >> 1) & 0x7fff];
    float m00 = matrix->_00;
    float m10 = matrix->_10;
    float m20 = matrix->_20;
    float m30 = matrix->_30;
    matrix->_00 = cosine * m00 + sine * matrix->_02;
    matrix->_02 = cosine * matrix->_02 - sine * m00;
    matrix->_10 = cosine * m10 + sine * matrix->_12;
    matrix->_12 = cosine * matrix->_12 - sine * m10;
    matrix->_20 = cosine * m20 + sine * matrix->_22;
    matrix->_22 = cosine * matrix->_22 - sine * m20;
    matrix->_30 = cosine * m30 + sine * matrix->_32;
    matrix->_32 = cosine * matrix->_32 - sine * m30;
}

extern "C" void FUN_004b88a0(WORLDINFO *world) {
    int i;
    int j;
    if (world->unknown_10cc == 0) {
        for (i = 0; i < 10; ++i) {
            for (j = 0; j < world->pickup_type_count[i]; ++j) {
                world->pickups_of_type[i][j].active = 1;
                world->pickups_of_type[i][j].flags |= 0x1c;
                world->pickups_of_type[i][j].wait = 0.0f;
            }
        }
    }
}

void PartUpdate_Heart(PART *part) {
    NUVEC position = *(NUVEC *)&part->mtx._30;
    part->yrot = (int)(FRAMETIME * 16384.0f + part->yrot);
    NuMtxSetRotationY(&part->mtx, part->yrot);
    NuMtxTranslate(&part->mtx, &position);
}

extern "C" void PartStop_Flickerer(PART *part) {
    part->lifeleft = 5.0f;
    if (part->i_obj != 0x1ed && part->id != 3 && part->id != 4) {
        part->lifeleft = 2.5f;
    }
    if (part->i_obj == 0x11) {
        PlaySfx("Lego_PLOP", (NUVEC *)&part->mtx._30);
    }
}

extern "C" int PartDraw_Flickerer(PART *part) {
    int draw = 1;
    if (part->lifeleft > 0.0f && GameTimer.update_count % 6 >= 3) {
        float limit = 2.0f;
        if (part->i_obj != 0x1ed && part->id != 3 && part->id != 4) {
            limit = 1.0f;
        }
        if (limit > part->lifeleft) {
            draw = 0;
        }
    }
    if (part->id == 0 && WORLD->level_objects[0x20c].active && WORLD->level_objects[0x20d].active) {
        NUMTX matrix = part->mtx;
        if (draw) {
            NuSpecialDrawAt(&WORLD->level_objects[0x20c].special, &matrix);
        } else {
            NuSpecialDrawAt(&WORLD->level_objects[0x20d].special, &matrix);
        }
        return 1;
    }
    return draw;
}

extern "C" void PartImpact_Brick(PART *part) {
    if (brickimpactwait <= 0.0f) {
        float speed = NuVecMag(&part->mom);
        if (speed > 0.0f) {
            float volume;
            float angle;
            int sfx;
            if (speed > 1.0f) {
                speed = 1.0f;
            }
            angle = (1.0f - speed) * 16384.0f;
            volume = NuTrigTable[((int)(angle + 16384.0f) >> 1) & 0x7fff];
            if (part->id == 0) {
                sfx = GetSfxId("ThermalDet_Bnce");
            } else {
                sfx = GetSfxId("LegoSingle");
            }
            PlaySfxByIdAndSetVolume(sfx, (NUVEC *)&part->mtx._30, volume);
            brickimpactwait = 0.1f;
        }
    }
}

void PartImpact_Coin(PART *part) {
    if (coinimpactwait <= 0.0f) {
        float speed = NuVecMag(&part->mom);
        if (speed > 0.0f) {
            float volume;
            float angle;
            if (speed > 1.5f) {
                speed = 1.5f;
            }
            angle = 16384.0f * ((1.5f - speed) / 1.5f);
            volume = NuTrigTable[((int)(angle + 16384.0f) >> 1) & 0x7fff];
            if (GAMEDEMO) {
                PlaySfxAndSetVolume("PickupCoin", (NUVEC *)&part->mtx._30, volume);
                coinimpactwait = 0.1f;
            } else if (part->i_obj >= 0x1d9 && part->i_obj <= 0x1dc) {
                PlaySfxAndSetVolume("CoinDropS", (NUVEC *)&part->mtx._30, volume);
            } else {
                PlaySfxAndSetVolume("CoinDropG", (NUVEC *)&part->mtx._30, volume);
            }
        }
    }
}

void PartExtra_BlueCoin(PART *part) {
    if (part->on_screen) {
        int type = WORLD->game_debris_sys->entries[0x36].effect;
        if (type != -1) {
            int count = ParticlesPerSecond(BLUECOINPPS, FRAMETIME);
            if (count > 0) {
                AddVariableShotDebrisEffect(type, (NUVEC *)&part->mtx._30, count, 0, 0);
            }
        }
    }
}

void PartMove_VehiclePickup(PART *part, float dt) {
    float gain = 1.0f - NuFdiv(part->life, part->maxlifeleft);
    if (gain <= 0.0f) {
        part->stopped = 1;
        if (part->StopFn) {
            part->StopFn(part);
        }
    } else {
        NUVEC *position = (NUVEC *)&part->mtx._30;
        GAMEOBJECT *object = FindNearestGameObject(position, NULL, 0, 0.0f, 0.0f, -1, -1, 99, NULL, 0, NULL);
        if (object) {
            float speed = (object->collision_position.y - part->mtx._31) * 3.0f;
            part->mom.y = SeekValF(part->mom.y, speed, 3.0f);
        }
        position->x += part->mom.x * FRAMETIME * gain;
        part->mtx._31 += part->mom.y * FRAMETIME * gain;
        part->mtx._32 += part->mom.z * FRAMETIME * gain;
    }
}

static void FUN_004b8e00(PICKUP *pickups, int count) {
    int i;
    for (i = 0; i < count; i++) {
        if ((int)pickups[i].below < 0) {
            pickups[i].below = NULL;
        } else {
            pickups[i].below = &pickups[(int)pickups[i].below];
        }
        if ((int)pickups[i].above < 0) {
            pickups[i].above = NULL;
        } else {
            pickups[i].above = &pickups[(int)pickups[i].above];
        }
        pickups[i].start_y = pickups[i].position.y;
    }
}

extern "C" void SetupTypePointers(WORLDINFO *world) {
    PICKUP *pickup;
    int i;
    int j;
    memset(world->pickup_type_count, 0, sizeof(world->pickup_type_count));
    world->pickup_count = 0;
    for (i = 0; i < MAX_PICKUPS; i++) {
        if (world->pickups[i].type != -1) {
            world->pickup_type_count[world->pickups[i].type]++;
            world->pickup_count++;
        }
    }
    world->pickups_of_type[0] = world->pickups;
    for (i = 0; i < PICKUP_TYPES; i++) {
        pickup = world->pickups;
        for (j = 0; pickup->type != i && j < MAX_PICKUPS; j++) {
            pickup++;
        }
        if (j != MAX_PICKUPS && pickup) {
            world->pickups_of_type[i] = pickup;
        } else {
            world->pickups_of_type[i] = NULL;
        }
    }
}

static void FUN_004b8fc0(WORLDINFO *world) {
    char path[256];
    char data[0x8000];
    NUFILE file;
    int size;
    int version;
    int i;
    memset(world->pickups, -1, sizeof(PICKUP) * MAX_PICKUPS);
    world->pickup_count = 0;
    for (i = 0; i < MAX_PICKUPS; i++) {
        world->pickups_of_type[0][i].type = -1;
    }
    path[0] = 0;
    NuStrCat(path, world->config_file);
    NuStrCat(path, ".cns");
    size = NuFileLoadBuffer(path, data, sizeof(data));
    file = NuMemFileOpen(data, size, NUFILE_READ);
    if (file) {
        version = NuFileReadInt(file);
        if (version >= 1 && version <= 1) {
            world->pickup_count = NuFileReadInt(file);
            if (world->pickup_count > MAX_PICKUPS) {
                world->pickup_count = MAX_PICKUPS;
            }
            for (i = 0; i < world->pickup_count; i++) {
                world->pickups[i].type = NuFileReadChar(file);
                world->pickups[i].position.x = NuFileReadFloat(file);
                world->pickups[i].position.y = NuFileReadFloat(file);
                world->pickups[i].position.z = NuFileReadFloat(file);
                world->pickups[i].id = NuFileReadShort(file);
                world->pickups[i].flags = NuFileReadChar(file);
                world->pickups[i].active = 1;
            }
            SetupTypePointers(world);
        }
        NuFileClose(file);
    }
    for (i = 0; i < PICKUP_TYPES; i++) {
        FUN_004b8e00(world->pickups_of_type[i], world->pickup_type_count[i]);
    }
}

static void FUN_004b9180(int skip, NUVEC *position, int *above, int *below, float radius, PICKUP *pickups, int count) {
    int above_index = -1;
    int below_index = -1;
    float above_distance = 9999.9f;
    float below_distance = 9999.9f;
    float radius_squared = radius * radius;
    float distance_below;
    float distance_above;
    NUVEC delta;
    int i;
    for (i = 0; i < count; i++) {
        if (skip != i) {
            delta.x = pickups[i].position.x - position->x;
            delta.y = pickups[i].position.y - position->y;
            delta.z = pickups[i].position.z - position->z;
            if (delta.x * delta.x + delta.z * delta.z < radius_squared) {
                if (pickups[i].position.y < position->y && (distance_below = NuFabs(delta.y)) < below_distance) {
                    below_distance = distance_below;
                    below_index = i;
                } else if (pickups[i].position.y > position->y && (distance_above = NuFabs(delta.y)) < above_distance) {
                    above_distance = distance_above;
                    above_index = i;
                }
            }
        }
    }
    *above = above_index;
    *below = below_index;
}

void ResetPickupShadows(PICKUP *pickups, int count) {
    int above = -1;
    int below = -1;
    int i;
    if (pickups) {
        for (i = 0; i < count; i++) {
            FUN_004b9180(i, &pickups[i].position, &above, &below, pickuptable[pickups[i].type].radius, pickups, count);
            if (below != -1) {
                pickups[i].below = &pickups[below];
            } else {
                pickups[i].below = NULL;
            }
            if (above != -1) {
                pickups[i].above = &pickups[above];
            } else {
                pickups[i].above = NULL;
            }
            NewTerrPlatformsOff();
            pickups[i].floor = GameShadow(NULL, &pickups[i].position, 5.0f, -1);
            if (pickups[i].floor == 2000000.0f) {
                pickups[i].floor = 0.0f;
            }
            FindAnglesZX(&ShadNorm, NULL, NULL);
            pickups[i].shadow_x = temp_zrot;
            pickups[i].shadow_z = temp_xrot;
        }
    }
}

extern "C" void ResetAllPickupShadows(WORLDINFO *world, int stacks) {
    int i;
    int j;
    if (!world->unknown_10cc) {
        for (i = 0; i < PICKUP_TYPES; i++) {
            if (stacks) {
                ResetPickupShadows(world->pickups_of_type[i], world->pickup_type_count[i]);
            }
            for (j = 0; j < world->pickup_type_count[i]; j++) {
                if (!(world->pickups_of_type[i][j].flags & PICKUP_FLOAT)) {
                    if (pickuptable[world->pickups_of_type[i][j].type].half_height + world->pickups_of_type[i][j].floor >=
                            world->pickups_of_type[i][j].position.y ||
                        pickuptable[world->pickups_of_type[i][j].type].half_height + world->pickups_of_type[i][j].floor <
                            world->pickups_of_type[i][j].position.y) {
                        world->pickups_of_type[i][j].position.y =
                            pickuptable[world->pickups_of_type[i][j].type].half_height + world->pickups_of_type[i][j].floor;
                    }
                }
                world->pickups_of_type[i][j].start_y = world->pickups_of_type[i][j].position.y;
            }
        }
    }
}

extern "C" void SetPickupInfo(WORLDINFO *world, int type) {
    PICKUPTYPE *info;
    NUVEC minimum;
    NUVEC maximum;
    if (type == 6 && !vehicle_scene) {
        return;
    }
    if (!world->unknown_10cc) {
        info = &pickuptable[type];
        if (info && info->height == 0.0f && info->i_obj != -1 && NuSpecialExistsFn(&world->level_objects[info->i_obj].special)) {
            NuSpecialGetBounds(&world->level_objects[info->i_obj].special, &minimum, &maximum);
            info->height = maximum.y - minimum.y;
            info->radius = maximum.x;
        }
        info->diameter = info->height + info->height;
        info->half_height = info->height * 0.5f;
        info->collide_radius = info->height * info->collide_scale;
        info->special = &world->level_objects[info->i_obj].special;
    }
}

void InitPickupDefaults(void *world_ptr, PICKUP *pickups, int count) {
    WORLDINFO *world = (WORLDINFO *)world_ptr;
    int i;
    if (!world->unknown_10cc) {
        for (i = 0; i < count; i++) {
            pickups[i].active = 1;
            pickups[i].y_rotation = qrand();
            pickups[i].on_screen = 0;
            pickups[i].room = world->current_gscn ? NuPortalWhichRoom(world->current_gscn, &pickups[i].position) : -1;
        }
    }
}

static void FUN_004b9880(PICKUP *pickups, u64 *taken, int count) {
    int i;
    if (pickups) {
        for (i = 0; i < count; i++) {
            if (taken[(unsigned int)i >> 6] & ((u64)1 << (i & 0x3f))) {
                pickups[i].active = 0;
            } else {
                pickups[i].active = 1;
            }
        }
    }
}

extern "C" void ResetMinikitPickupIDs(WORLDINFO *world) {
    int i;
    int id;
    if (world->level_progress) {
        for (i = 0; i < world->pickup_type_count[PICKUP_TYPE_MINIKIT]; i++) {
            if ((1 << i) & world->level_progress->minikits_taken) {
                id = world->pickups_of_type[PICKUP_TYPE_MINIKIT][i].id;
                if (id != -1) {
                    LevPickup[id] = 1;
                }
            }
        }
    }
}

extern "C" void ResetPickups(WORLDINFO *world) {
    int i;
    int j;
    int first;
    int active;
    if (!world->unknown_10cc) {
        for (i = 0; i < PICKUP_TYPES; i++) {
            SetPickupInfo(world, i);
        }
        for (i = 0; i < PICKUP_TYPES; i++) {
            InitPickupDefaults(world, world->pickups_of_type[i], world->pickup_type_count[i]);
        }
        memset(world->temp_pickups, 0, sizeof(PICKUP) * MAX_TEMP_PICKUPS);
        for (i = 0; i < 2; i++) {
            if (Player[i]) {
                ResetCoinPacket(Player[i]->player.coin_packet);
            }
        }
        if (world->level_progress) {
            first = 0;
            for (i = 0; i != PICKUP_TYPE_MINIKIT; i++) {
                first += world->pickup_type_count[i];
            }
            for (j = 0; j < world->pickup_type_count[PICKUP_TYPE_MINIKIT]; j++) {
                if ((1 << j) & world->level_progress->minikits_taken) {
                    world->level_progress->pickups_taken[(first + j) / 64] |= (u64)1 << ((first + j) % 64);
                }
            }
            FUN_004b9880(world->pickups, world->level_progress->pickups_taken, WORLD->pickup_count);
        }
        if (world->area && world->area->cheat_index != -1) {
            active = !Game.area_save[world->area_index].red_brick_collected && !AreaRedBrick ? 1 : 0;
            for (i = 0; i < world->pickup_type_count[PICKUP_TYPE_RED_BRICK]; i++) {
                world->pickups_of_type[PICKUP_TYPE_RED_BRICK][i].active = active;
            }
        }
        ResetAllPickupShadows(world, 0);
    }
}

extern "C" int TotalLevelCoinTally(WORLDINFO *world, int *pickups, int *forces, int *blowups) {
    int total = 0;
    int count;
    int score;
    int i;
    int j;
    count = 0;
    if (!world->unknown_10cc) {
        for (i = 0; i < 4; i++) {
            int type = CoinTab[i];
            int number = world->pickup_type_count[type];
            for (j = 0; j < number; j++) {
                score = pickuptable[world->pickups_of_type[type][j].type].score;
                total += score;
                count += score;
            }
        }
    }
    if (pickups) {
        *pickups = count;
    }
    count = 0;
    if (!world->unknown_7e8) {
        int number = world->force_count;
        for (i = 0; i < number; i++) {
            score = world->forces[i].config->coin_count * world->forces[i].config->coin_score;
            total += score;
            count += score;
        }
    }
    if (forces) {
        *forces = count;
    }
    count = 0;
    if (world->buildit_buffer) {
        int number = world->buildit_count;
        for (i = 0; i < number; i++) {
            score = world->buildits[i]->coin_value;
            total += score;
            count += score;
        }
    }
    if (blowups) {
        *blowups = count;
    }
    return total;
}

extern "C" void StoreProgressPickups(WORLDINFO *world) {
    int i;
    if (!world->unknown_10cc && world->level_progress) {
        memset(world->level_progress->pickups_taken, 0, sizeof(world->level_progress->pickups_taken));
        if (!BlowUpMiniKitArea) {
            world->level_progress->minikits_taken = 0;
        }
        for (i = 0; i < world->pickup_count; i++) {
            if (!world->pickups[i].active && world->pickups[i].wait <= 0.0f) {
                world->level_progress->pickups_taken[i / 64] |= (u64)1 << (i % 64);
            }
        }
        if (!BlowUpMiniKitArea) {
            for (i = 0; i < world->pickup_type_count[PICKUP_TYPE_MINIKIT]; i++) {
                if (!world->pickups_of_type[PICKUP_TYPE_MINIKIT][i].active) {
                    world->level_progress->minikits_taken |= 1 << i;
                }
            }
        }
        for (i = 0; i < world->pickup_type_count[PICKUP_TYPE_CHARACTER]; i++) {
            if (!world->pickups_of_type[PICKUP_TYPE_CHARACTER][i].active) {
                world->level_progress->characters_taken |= 1 << i;
            }
        }
    }
}

extern "C" void LoadPickupFile(WORLDINFO *world) {
    if (!world->unknown_10cc) {
        world->pickups = (PICKUP *)((world->giz_buffer.intaddr + 3) & ~3);
        world->giz_buffer.voidptr = world->pickups + MAX_PICKUPS + MAX_TEMP_PICKUPS;
        world->pickups_of_type[0] = world->pickups;
        world->pickups_of_type[3] = world->pickups + MAX_PICKUPS;
        world->temp_pickups = world->pickups + MAX_PICKUPS;
        world->temp_pickup_index = 0;
        CheckOverflow(world);
        FUN_004b8fc0(world);
    }
}

extern "C" void AddPickupEffects(PICKUP *pickup, GAMEOBJECT *object, int score) {
    NUVEC position;
    float scale;
    int i_obj;
    GAMEMESSAGE *message;
    if (object->player_index != -1 && !MissionMode) {
        switch (pickup->type) {
            case PICKUP_TYPE_COIN_BLUE:
            case PICKUP_TYPE_COIN_PURPLE:
                NewBuzz(object->player.pad->bound_pad, 0.1f);
                break;
        }
        PlaySfx(DoubleScoreTime > 0.0f || pickup->type == PICKUP_TYPE_COIN_BLUE || pickup->type == PICKUP_TYPE_COIN_PURPLE
                    ? (char *)"PickupCoinB"
                    : (char *)"PickupCoin",
                &pickup->position);
        if (WORLD->area_index != 0x1c && !SuperStory && WORLD->area_index != 0x1b) {
            position.x = object == Player[1] ? PANEL_COINX : -PANEL_COINX;
            position.y = STATSPOSY + PANEL_COINY;
            scale = PANEL_COINSCALE;
            DrawBuildUpTime = COINMSGTIME + 1.0f;
        } else {
            position.x = object->player_index == 0 || object->player_index == 1 ? cointotal_x[object->player_index] : 0.0f;
            position.y = STATSPOSY;
            scale = COINTOTAL_COINSIZE;
            DrawCoinTotalTime = COINMSGTIME + 1.0f;
        }
        position.z = 1.0f;
        i_obj = pickuptable[pickup->type].i_obj + pickup->variation;
        if (i_obj != -1 && WORLD->level_objects[i_obj].active) {
            gamemsg_i_obj = i_obj;
            gamemsg_i_player = object->player_index;
            gamemsg_score = score;
            message = AddGameMessage(NULL, &pickup->position, AreaPickupScale, &position, scale, 0, 0, 0, 0x12d, COINMSGTIME);
            if (message && (WORLD->area_index == 0x1c || WORLD->area_index == 0x1b)) {
                message->id = 5;
            }
        }
    }
}

extern "C" PICKUP *PickupCollision(GAMEOBJECT *object, PICKUP *pickups, float radius, int count, int check_id) {
    NUVEC minimum;
    NUVEC maximum;
    PICKUP *pickup;
    PICKUPLOCK *lock;
    float reach;
    int force_count;
    int locked;
    int i;
    int j;
    int flat = 0;
    int ridden = object && object->player.takeover_source ? 1 : 0;
    if (object && (object->character_data->model_flags & 0x2000) && (VehicleArea || (WORLD->area_index == 0x14 && object->id == 0x19))) {
        flat = 1;
    }
    reach = AreaPickupScale * radius;
    maximum.x = object->collision_max.x + reach;
    maximum.y = object->collision_max.y;
    maximum.z = object->collision_max.z + reach;
    minimum.x = object->collision_min.x - reach;
    minimum.y = object->collision_min.y;
    minimum.z = object->collision_min.z - reach;
    if (object->id == 0xa) {
        minimum.y -= 0.1f;
    }
    pickup = pickups;
    for (i = 0; i < count; i++, pickup++) {
        if (!pickup->active || !pickup->on_screen) {
            continue;
        }
        if (check_id && pickup->id != -1 && pickup->id < 0x80 && !LevPickup[pickup->id]) {
            continue;
        }
        if (pickup->position.x < minimum.x || pickup->position.x > maximum.x || pickup->position.z < minimum.z ||
            pickup->position.z > maximum.z) {
            continue;
        }
        if (!flat && (pickup->position.y < minimum.y || pickup->position.y > maximum.y)) {
            continue;
        }
        if (pickup->id != -1) {
            lock = WORLD->pickup_locks;
            while (lock) {
                if (lock->id == pickup->id) {
                    break;
                }
                lock = lock->next;
            }
            if (lock) {
                locked = 0;
                force_count = lock->force_count;
                for (j = 0; j < force_count; j++) {
                    if (!(lock->forces[j]->flags & 0x101)) {
                        locked = 1;
                        break;
                    }
                }
                if (locked) {
                    continue;
                }
            }
        }
        if (!flat) {
            if (ridden) {
                // Exact, but this spelling is a guess: the position through a pointer in one of the tests.
                NUVEC *position = &object->collision_position;
                float distance = object->collision_radius + radius;
                if (!(NuVecXZDistSqr(&pickup->position, &object->collision_position, NULL) <= distance * distance) ||
                    !(position->y + object->bounds_half_height >= pickup->position.y - radius) ||
                    !(object->collision_position.y - object->bounds_half_height <= radius + pickup->position.y)) {
                    continue;
                }
            } else if (!SphereSphereOverlapScaleY(&pickup->position, radius, radius, &object->collision_position, object->collision_radius,
                                                  object->bounds_half_height)) {
                continue;
            }
        }
        if (pickup->above) {
            pickup->above->below = pickup->below;
        }
        if (pickup->below) {
            pickup->below->above = pickup->above;
        }
        return pickup;
    }
    return NULL;
}

extern "C" void PickupRedBrick(NUVEC *position) {
    NUVEC to;
    int count;
    AddGameDebris(WORLD->game_debris_sys, 0x5f, position);
    PlaySfx("MK-Pickup", position);
    if (WORLD->area && WORLD->area->cheat_index != -1 && !Game.area_save[WORLD->area_index].red_brick_collected) {
        to.x = REDBRICKPOSX;
        to.y = REDBRICKPOSY;
        to.z = 1.0f;
        gamemsg_i_obj = 0x1f2;
        gamemsg_Update = GameMsgUpdate_MiniKit;
        AddGameMessage(NULL, position, AreaMinikitScale, &to, PANEL_REDBRICKSCALE, 0, 0, 0, 0x12d, MINIKITMSGTIME);
        DrawRedBrickTime = MINIKITMSGTIME + 1.0f;
        AreaRedBrick = 1;
        if (GAMEDEMO) {
            Game.extra_purchased_bits |= 1 << WORLD->area->cheat_index;
            ExtrasCheats[WORLD->area->cheat_index].on = 1;
            CancelHint();
            SetHint(0x270, 0);
        } else {
            CountOpenEpisodeAreas(0, -1);
            count = EpRedBrickCount;
            CountOpenEpisodeAreas(1, -1);
            count += EpRedBrickCount;
            CountOpenEpisodeAreas(2, -1);
            if (count + EpRedBrickCount == 0) {
                CancelHint();
                SetHint(0x271, 0);
            }
        }
    }
}

extern "C" PICKUP *PickupInBox(int type, NUVEC *minimum, NUVEC *maximum) {
    PICKUP *pickup = WORLD->pickups_of_type[type];
    int count = WORLD->pickup_type_count[type];
    float radius = pickuptable[type].collide_radius;
    NUVEC low;
    NUVEC high;
    int i;
    low.x = minimum->x - radius;
    high.x = maximum->x + radius;
    low.y = minimum->y - radius;
    high.y = maximum->y + radius;
    low.z = minimum->z - radius;
    high.z = maximum->z + radius;
    for (i = 0; i < count; i++, pickup++) {
        if (pickup->active && (pickup->id == -1 || pickup->id >= 0x80 || LevPickup[pickup->id]) && !(pickup->position.x < low.x) &&
            !(pickup->position.x > high.x) && !(pickup->position.z < low.z) && !(pickup->position.z > high.z) &&
            !(pickup->position.y < low.y) && !(pickup->position.y > high.y)) {
            return pickup;
        }
    }
    return NULL;
}

extern "C" void ResetCoinPacket(PLAYER_COIN_PACKET *packet) {
    if (packet) {
        packet->scale = 1.0f;
    }
}

extern "C" void UpdateCoinPacket(PLAYER_COIN_PACKET *packet, int active) {
    if (packet) {
        if (active) {
            packet->scale = SeekLinearF(packet->scale, 1.0f, FRAMETIME * 3.0f);
        } else {
            packet->scale = 1.0f;
            if (BonusArea) {
                if (packet->coins >= 10) {
                    int step = (int)(FRAMETIME * 20000.0f) / 10 * 10;
                    if (step < 10) {
                        step = 10;
                    }
                    if ((unsigned int)step <= packet->coins) {
                        packet->coins -= step;
                    } else {
                        packet->coins = 0;
                    }
                } else {
                    packet->coins = 0;
                }
            }
        }
    }
}

extern "C" void PickupHitPoint(GAMEOBJECT *object, NUVEC *position) {
    NUVEC momentum;
    if ((object->current_hp > 0 && object->current_hp < object->max_hitpoints) ||
        (object->current_hp > 0 && object->current_hp < object->max_hitpoints)) {
        object->current_hp++;
    }
    if (object->player.saved_hitpoints < 4) {
        object->player.saved_hitpoints++;
    }
    if (object->character_data->model_flags & 0x2000) {
        NuVecScale(&momentum, &object->velocity, 0.5f);
        AddGameDebrisMom(WORLD->game_debris_sys, 0xe, position, 0xf, &momentum);
    } else {
        AddGameDebris(WORLD->game_debris_sys, 0xd, position);
    }
    PlaySfx("PickupHeart", position);
    NewBuzz(object->player.pad->bound_pad, 0.1f);
}

extern "C" void MiniKitDetector(NUVEC *position) {
    GAMEMESSAGE *message;
    gamemsg_align = 4;
    message = AddGameMessage("\xc2\xa4", position, 0.6f, NULL, 0.0f, 0xff, 0xff, 0xff, 0x83, 0.0f);
    if (message) {
        message->id = 7;
    }
}

extern "C" void SetCoinVariations(PICKUP *pickups, int count) {
    int i;
    if (pickups) {
        for (i = 0; i < count; i++) {
            pickups[i].variation = qrand() / 0x4000;
        }
    }
}

extern "C" void NewPickupDebris(int id) {
    PICKUP *pickup;
    int i;
    if (!SuperStory && !MissionMode) {
        pickup = WORLD->pickups_of_type[PICKUP_TYPE_MINIKIT];
        for (i = 0; i < WORLD->pickup_type_count[PICKUP_TYPE_MINIKIT]; i++, pickup++) {
            if (pickup->active && pickup->id == id) {
                AddGameDebris(WORLD->game_debris_sys, 0x12, &pickup->position);
                PlaySfx("MK-Appear", &pickup->position);
            }
        }
        pickup = WORLD->pickups_of_type[PICKUP_TYPE_RED_BRICK];
        for (i = 0; i < WORLD->pickup_type_count[PICKUP_TYPE_RED_BRICK]; i++, pickup++) {
            if (pickup->active && pickup->id == id) {
                AddGameDebris(WORLD->game_debris_sys, 0x60, &pickup->position);
                PlaySfx("MK-Appear", &pickup->position);
            }
        }
        pickup = WORLD->pickups_of_type[PICKUP_TYPE_CHARACTER];
        for (i = 0; i < WORLD->pickup_type_count[PICKUP_TYPE_CHARACTER]; i++, pickup++) {
            if (pickup->active && pickup->id == id) {
                AddGameDebris(WORLD->game_debris_sys, 0x12, &pickup->position);
                PlaySfx("MK-Appear", &pickup->position);
            }
        }
    }
}

extern "C" int ReleaseHearts(void) {
    GAMEOBJECT *object;
    int wanted = 0;
    int total = 0;
    int i;
    int limit;
    int level;
    int chance;
    PART *part;
    for (i = 0; i < 2; i++) {
        object = Player[i];
        if (object && !object->dead) {
            limit = object->max_hitpoints;
            if (limit > 0) {
                wanted += limit - object->current_hp;
                total += limit;
            }
        }
    }
    if (total == 0) {
        return 0;
    }
    if (wanted > 0) {
        for (i = 0; i < MAXPARTS; i++) {
            if (Part[i].active && Part[i].i_obj == 0x1ed) {
                wanted--;
            }
        }
    }
    if (Game.difficulty <= 5) {
        wanted += 8 - Game.difficulty;
    } else {
        wanted += 9 - Game.difficulty;
    }
    if (wanted > total) {
        wanted = total;
    } else if (wanted < 0) {
        wanted = 0;
    }
    chance = (wanted << 16) / total;
    if (ExtrasCheats[25].on) {
        level = adtab[adaptivedifficulty.level][1];
        if (level == 1) {
            chance /= 2;
        } else if (level == -1) {
            chance += chance;
        }
    }
    return qrand() < chance;
}

extern "C" void SetAreaPickupInfo(int area) {
    if (area == 0x14) {
        AreaMinikitScale = 2.0f;
        AreaPickupScale = 1.5f;
        AreaPickupGravity = -10.0f;
    } else if (area == 0x17) {
        AreaMinikitScale = 4.0f;
        AreaPickupScale = 6.0f;
        AreaPickupGravity = 0.0f;
    } else if (area == 0xb) {
        AreaMinikitScale = 6.0f;
        AreaPickupScale = 6.0f;
        AreaPickupGravity = 0.0f;
    } else if (AData[area].flags & 1) {
        AreaPickupGravity = -20.0f;
        if (BonusArea) {
            AreaMinikitScale = 3.0f;
            AreaPickupScale = 3.0f;
        } else {
            AreaMinikitScale = 5.0f;
            AreaPickupScale = 5.0f;
        }
    } else {
        AreaMinikitScale = 1.0f;
        AreaPickupScale = 1.0f;
        AreaPickupGravity = -6.0f;
    }
    AREATORPEDOSCALE = AreaPickupScale / 5.0f;
    TorpedoGrabRange2 = NuFsqr(AREATORPEDOSCALE * 6.0f);
}

extern "C" void SetCoinType(int i_obj, PICKUP *pickup) {
    if (i_obj >= 0x1d9 && i_obj <= 0x1dc) {
        pickup->type = 0;
        pickup->variation = i_obj - 0x1d9;
    } else if (i_obj >= 0x1e1 && i_obj <= 0x1e4) {
        pickup->type = 1;
        pickup->variation = i_obj - 0x1e1;
    } else if (i_obj >= 0x1e9 && i_obj <= 0x1ec) {
        pickup->type = PICKUP_TYPE_COIN_BLUE;
        pickup->variation = i_obj - 0x1e9;
    } else {
        pickup->type = PICKUP_TYPE_COIN_PURPLE;
        pickup->variation = i_obj - 0x1f5;
    }
    pickup->variation &= 3;
}

extern "C" int GetRandomCoinType(void) {
    int count = BonusArea ? 4 : 3;
    return CoinTab[qrand() / (0xffff / count + 1)];
}

extern "C" int IsACoinType(int type) {
    int i;
    for (i = 0; i < 4; ++i) {
        if (CoinTab[i] == type) {
            return 1;
        }
    }
    return 0;
}

extern "C" int LoseCoins(GAMEOBJECT *object, int cause) {
    int lost;
    int level;
    if (ExtrasCheats[11].on) {
        return 0;
    }
    if (object->character_data->game_character->flags & 0x8000) {
        return 0;
    }
    if (object->player.coin_packet && WORLD->area_index != 0x1b) {
        switch (cause) {
            case 1:
                lost = BonusArea ? 25000 : 2000;
                break;
            case 2:
                lost = BonusArea ? 12500 : 1000;
                break;
            default:
                lost = 0;
                break;
        }
        if (ExtrasCheats[25].on) {
            level = adtab[adaptivedifficulty.level][0];
            if (level == 1) {
                lost += lost;
            } else if (level == -1) {
                lost /= 2;
            }
        }
        if ((unsigned int)lost > object->player.coin_packet->coins) {
            lost = object->player.coin_packet->coins;
            object->player.coin_packet->coins = 0;
            return lost;
        }
        if (lost > 0) {
            object->player.coin_packet->coins -= lost;
            if (ExtrasCheats[12].on || ExtrasCheats[15].on || ExtrasCheats[18].on || ExtrasCheats[21].on || ExtrasCheats[24].on) {
                return 0;
            }
            if (object->player_controlled && (DoubleScore & (1 << object->player_index))) {
                return lost / 2;
            }
        }
        return lost;
    }
    return 0;
}

int PartDraw_Torp(PART *part) {
    NUMTX matrix;
    NUVEC scale;
    int draw = PartDraw_Flickerer(part);
    if (draw && WORLD->level_objects[0x37].active) {
        matrix = part->mtx;
        scale.x = scale.y = scale.z = 1.0f;
        NuVecScale(&scale, &scale, AREATORPEDOSCALE * 4.0f);
        NuMtxPreScale(&matrix, &scale);
        NuSpecialDrawAt(&WORLD->level_objects[0x37].special, &matrix);
    }
    return draw;
}

void PartStolen_Coin(PART *part) {
    GAMEOBJECT *object;
    PICKUP pickup;
    int first;
    int second;
    if (part->on_screen) {
        object = Player[0];
        first = object && Player[0]->player_controlled ? 1 : 0;
        second = Player[1] && Player[1]->player_controlled ? 1 : 0;
        if (first) {
            if (second) {
                object = Player[qrand() / 0x8000];
            }
        } else if (second) {
            object = Player[1];
        } else {
            return;
        }
        if (object) {
            SetCoinType(part->i_obj, &pickup);
            pickup.position = *(NUVEC *)&part->mtx._30;
            AddPickupEffects(&pickup, object, pickuptable[pickup.type].score);
        }
    }
}

void PartStop_Coin(PART *part) {
    PICKUP *pickup;
    if (!WORLD->unknown_10cc) {
        pickup = &WORLD->temp_pickups[WORLD->temp_pickup_index++];
        if (WORLD->temp_pickup_index >= MAXPARTS) {
            WORLD->temp_pickup_index = 0;
        }
        SetCoinType(part->i_obj, pickup);
        pickup->active = 1;
        pickup->y_rotation = 0;
        pickup->unknown_31 = 0;
        pickup->unknown_2f = 0;
        pickup->position = *(NUVEC *)&part->mtx._30;
        pickup->floor = pickup->position.y - pickuptable[pickup->type].radius;
        pickup->shadow_x = 0;
        pickup->shadow_z = 0;
        pickup->id = -1;
        pickup->on_screen = 1;
        pickup->room = WORLD->current_gscn ? NuPortalWhichRoom(WORLD->current_gscn, &pickup->position) : -1;
        pickup->start_y = pickup->position.y;
        pickup->below = NULL;
        pickup->above = NULL;
        pickup->life = 5.0f;
        pickup->flags = PICKUP_BOB | PICKUP_SPIN | PICKUP_SHOWN | PICKUP_TIMED;
        part->active = 0;
    }
}

extern "C" void AddPickups(int coins, int hearts, int torpedoes, NUVEC *position, NUVEC *momentum, float speed, int player, float scale,
                           float height, GAMEOBJECT *owner, int random, int direct) {
    struct {
        unsigned char count[PICKUP_TYPES];
    } types;

    ADDPART add;
    NUVEC to;
    NUVEC velocity;
    PART *part;
    GAMEMESSAGE *message;
    float area_scale = AreaPickupScale;
    float message_scale;
    int to_panel;
    int left;
    int i;
    int j;
    int type;
    int i_obj;
    int first_obj;
    if (WORLD->level_idx == 0x24 && owner && owner->player_index == -1) {
        return;
    }
    if (WORLD->area_index == 0x1b) {
        player = qrand() / 0x8000;
        to_panel = 1;
    } else {
        to_panel = player != -1 ? direct : 0;
    }
    if (MissionMode) {
        coins = 0;
    }
    if (scale == 1.0f) {
        scale = area_scale * scale;
    }
    memset(&types, 0, sizeof(types));
    if (coins > 512000) {
        coins = 512000;
    }
    if (coins > 0) {
        PlaySfx("CoinsLand", position);
    }
    left = coins;
    if (random) {
        while (left > 0) {
            int score;
            do {
                type = GetRandomCoinType();
                score = pickuptable[type].score;
            } while (left - score < 0);
            left -= score;
            types.count[type]++;
        }
    } else {
        i = BonusArea ? 3 : 2;
        while (left > 0) {
            type = CoinTab[i];
            int score = pickuptable[type].score;
            int rest = left - score;
            while (rest >= 0) {
                left = rest;
                types.count[type]++;
                rest -= score;
            }
            i--;
        }
    }
    if (player != 0 && player != 1) {
        player = -1;
    }
    if (player == 1) {
        to.x = PANEL_COINX;
    } else {
        to.x = -PANEL_COINX;
    }
    if (WORLD->area_index != 0x1c && !SuperStory && WORLD->area_index != 0x1b) {
        to.y = STATSPOSY + PANEL_COINY;
        message_scale = PANEL_COINSCALE;
    } else {
        to.y = STATSPOSY;
        message_scale = COINTOTAL_COINSIZE;
    }
    to.z = 1.0f;
    if (to_panel && coins > 0) {
        DrawBuildUpTime = COINMSGTIME + 1.0f;
    }
    for (i = 0; i < 4; i++) {
        type = CoinTab[i];
        first_obj = pickuptable[type].i_obj;
        if (first_obj != -1) {
            for (j = 0; j < types.count[type]; j++) {
                if (to_panel) {
                    if (player != -1) {
                        i_obj = first_obj + qrand() / 0x4000;
                        if (WORLD->level_objects[i_obj].active) {
                            gamemsg_i_obj = i_obj;
                            gamemsg_i_player = player;
                            gamemsg_score = pickuptable[type].score;
                            gamemsg_delay = AddCoinDelay[player];
                            message = AddGameMessage(NULL, position, 1.0f, &to, message_scale, 0, 0, 0, 0x12d, COINMSGTIME);
                            if (message && WORLD->area_index == 0x1b) {
                                message->id = 5;
                            }
                        }
                    }
                } else {
                    MakePartVector(&velocity, momentum, scale);
                    add = Default_ADDPART;
                    add.i_obj = first_obj + qrand() / 0x4000;
                    if (WORLD->level_objects[add.i_obj].active) {
                        add.pos = position;
                        add.mom = &velocity;
                        add.radius = area_scale * pickuptable[type].radius;
                        add.collide_radius = area_scale * pickuptable[type].collide_radius;
                        add.gravity = AreaPickupGravity;
                        add.hspecial = &WORLD->level_objects[add.i_obj].special;
                        add.flags = 0x56;
                        if (add.i_obj >= 0x1f5 && add.i_obj <= 0x1f8) {
                            add.flags |= 0x200;
                        } else if (add.i_obj >= 0x1e9 && add.i_obj <= 0x1ec) {
                            add.flags |= 0x200;
                            add.ExtraFn = PartExtra_BlueCoin;
                        } else {
                            add.StolenFn = PartStolen_Coin;
                        }
                        add.height = height;
                        add.CollideFn = PartCollide_3D;
                        add.StopFn = PartStop_Coin;
                        add.ImpactFn = PartImpact_Coin;
                        add.frametime = FRAMETIME;
                        add.draw_scale = area_scale;
                        part = AddPart(&add);
                        if (part) {
                            part->lifeleft = 30.0f;
                            if (add.gravity == 0.0f) {
                                part->MoveFn = PartMove_VehiclePickup;
                                part->maxlifeleft = qrand() * (1.0f / 65535.0f) + 4.0f;
                            }
                        }
                    }
                }
                if (player != -1) {
                    AddCoinDelay[player] += 0.1f;
                }
            }
        }
    }
    if (hearts > 0 && VehicleArea && Player[0] && Player[0]->player_controlled && Player[1] && Player[1]->player_controlled) {
        hearts = 2;
    }
    for (i = 0; i < hearts; i++) {
        if (to_panel) {
            velocity = v000;
        } else {
            MakePartVector(&velocity, momentum, scale);
        }
        add = Default_ADDPART;
        add.pos = position;
        add.mom = &velocity;
        add.radius = area_scale * pickuptable[PICKUP_TYPE_HEALTH].radius;
        add.collide_radius = area_scale * pickuptable[PICKUP_TYPE_HEALTH].collide_radius;
        add.gravity = AreaPickupGravity;
        add.i_obj = 0x1ed;
        add.hspecial = &WORLD->level_objects[0x1ed].special;
        add.height = height;
        add.CollideFn = PartCollide_3D;
        add.UpdateFn = PartUpdate_Heart;
        add.flags = 0x256;
        add.StopFn = PartStop_Flickerer;
        add.DrawFn = PartDraw_Flickerer;
        if (add.gravity == 0.0f) {
            add.MoveFn = PartMove_VehiclePickup;
        }
        add.frametime = FRAMETIME;
        add.draw_scale = area_scale;
        part = AddPart(&add);
        if (part) {
            part->yrot = qrand();
        }
    }
    for (i = 0; i < torpedoes; i++) {
        MakePartVector(&velocity, momentum, scale);
        add = Default_ADDPART;
        add.pos = position;
        add.mom = &velocity;
        add.radius = (AREATORPEDOSCALE * 4.0f) * pickuptable[PICKUP_TYPE_TORPEDO].radius;
        add.collide_radius = (AREATORPEDOSCALE * 4.0f) * pickuptable[PICKUP_TYPE_TORPEDO].collide_radius;
        add.i_obj = 0x35;
        add.hspecial = &WORLD->level_objects[0x35].special;
        add.gravity = AreaPickupGravity;
        if (add.gravity == 0.0f) {
            add.lifeleft = 5.0f;
        } else {
            add.StopFn = PartStop_Flickerer;
        }
        add.height = height;
        add.CollideFn = PartCollide_3D;
        add.DrawFn = PartDraw_Torp;
        add.UpdateFn = PartUpdate_Torp;
        add.flags = 0x256;
        if (add.gravity == 0.0f) {
            add.MoveFn = PartMove_VehiclePickup;
        }
        add.frametime = FRAMETIME;
        add.draw_scale = area_scale;
        part = AddPart(&add);
        if (part) {
            part->yrot = qrand();
            part->id = 3;
            part->draw_scale = (AREATORPEDOSCALE * 4.0f) * NuTrigTable[0x2000];
        }
    }
}

extern "C" int PickupCollide(GAMEOBJECT *object) {
    PICKUP *pickup;
    int i;
    if (WORLD->unknown_10cc) {
        return 0;
    }
    if (MissionMode) {
        return 0;
    }
    for (i = 0; i < PICKUP_TYPES; i++) {
        if ((!SuperStory || (i != PICKUP_TYPE_MINIKIT && i != PICKUP_TYPE_RED_BRICK)) && i != PICKUP_TYPE_CHARACTER) {
            pickup = PickupCollision(object, WORLD->pickups_of_type[i], pickuptable[i].collide_radius, WORLD->pickup_type_count[i],
                                     pickuptable[i].flags & 1);
            if (pickup) {
                switch (pickup->type) {
                    case 0:
                    case 1:
                    case PICKUP_TYPE_COIN_BLUE:
                    case PICKUP_TYPE_COIN_PURPLE:
                        AddPickupEffects(pickup, object, pickuptable[pickup->type].score);
                        break;
                    case PICKUP_TYPE_HEALTH:
                        PickupHitPoint(object, &pickup->position);
                        break;
                    case PICKUP_TYPE_MINIKIT:
                        PickupMiniPiece(&pickup->position);
                        NewBuzz(object->player.pad->bound_pad, 0.2f);
                        break;
                    case PICKUP_TYPE_TORPEDO:
                        if ((object->character_data->model_flags & 0x2000) && object->player.torpedo &&
                            object->player.torpedo->count < getMaxTorpedos(object)) {
                            object->player.torpedo->pickup_positions[object->player.torpedo->count] = pickup->position;
                            object->player.torpedo->pickup_yaw[object->player.torpedo->count] = pickup->shadow_z;
                            object->player.torpedo->pickup_pitch[object->player.torpedo->count] = pickup->shadow_x;
                            object->player.torpedo->count++;
                            object->player.torpedo->pickup_timer = 0.0f;
                        }
                        break;
                    case PICKUP_TYPE_RED_BRICK:
                        PickupRedBrick(&pickup->position);
                        NewBuzz(object->player.pad->bound_pad, 0.2f);
                        break;
                }
                pickup->active = 0;
                return 1;
            }
        }
    }
    pickup = PickupCollision(object, WORLD->temp_pickups, pickuptable[0].collide_radius, MAX_TEMP_PICKUPS, 0);
    if (pickup) {
        pickup->active = 0;
        AddPickupEffects(pickup, object, pickuptable[pickup->type].score);
        return 1;
    }
    return 0;
}

extern "C" void UpdatePickups(WORLDINFO *world, PICKUP *pickups, int count) {
    static i16 angoffset = 45;
    static float wib = 0.02f;
    float rate = 0.0f;
    PICKUP *nearest;
    float nearest_distance;
    float distance;
    int blue_debris;
    int debris;
    int detect;
    int particles;
    int i;
    if (world->unknown_10cc || MissionMode) {
        return;
    }
    nearest = NULL;
    nearest_distance = 100000.0f;
    if (!pickups) {
        return;
    }
    blue_debris = world->game_debris_sys->entries[0x36].effect;
    if (Fade == -0.1f && pickups->type == PICKUP_TYPE_MINIKIT && ExtrasCheats[17].on &&
        NuFmod(GameTimer.time_elapsed_mod_seconds, 0.2f) < 0.1f) {
        detect = 1;
    } else {
        detect = 0;
    }
    for (i = 0; i < count; i++) {
        if ((SuperStory && (pickups[i].type == PICKUP_TYPE_MINIKIT || pickups[i].type == PICKUP_TYPE_RED_BRICK)) ||
            pickups[i].type == PICKUP_TYPE_CHARACTER) {
            continue;
        }
        if (pickups[i].active) {
            if (detect && (world->area_index != 0xe || pickups[i].id < 0x64 || pickups[i].id >= 0x66 ||
                           (!(Game.level_save[0x69] & 3) && !(Game.level_save[0x6b] & 2) &&
                            ((AreaHackIndex != -1 && pickups[i].id - 0x64 == AreaHackIndex) ||
                             (AreaHackIndex == -1 && !AreaHack[pickups[i].id - 0x64]))))) {
                NUVEC position;
                position.x = pickups[i].position.x;
                position.y = pickups[i].position.y + 0.2f;
                position.z = pickups[i].position.z;
                MiniKitDetector(&position);
            }
            if (pickups[i].id < 0x80 && (pickuptable[pickups[i].type].flags & 1) && pickups[i].id != -1 && !LevPickup[pickups[i].id]) {
                continue;
            }
            if (pickups[i].type == PICKUP_TYPE_COIN_BLUE) {
                rate = BLUECOINPPS * 0.5f;
                debris = blue_debris;
            } else {
                debris = -1;
            }
            if (pickups[i].flags & PICKUP_TIMED) {
                if (pickups[i].life <= 2.0f) {
                    if (pickups[i].life <= 0.0f) {
                        pickups[i].active = 0;
                    } else {
                        if (GameTimer.update_count % 6 < 3) {
                            pickups[i].flags |= PICKUP_SHOWN;
                        } else {
                            pickups[i].flags &= ~PICKUP_SHOWN;
                        }
                        if (debris != -1) {
                            rate *= 0.5f;
                        }
                    }
                }
                pickups[i].life -= FRAMETIME;
            }
            if (pickups[i].on_screen) {
                if ((pickups[i].flags & PICKUP_BOB) && (pickups[i].flags & PICKUP_FLOAT)) {
                    pickups[i].position.y =
                        pickups[i].start_y + NuTrigTable[((((angoffset + i) << 16) / 360 * i + pickups[i].y_rotation) >> 1) & 0x7fff] * wib;
                }
                if (pickups[i].flags & PICKUP_SPIN) {
                    pickups[i].y_rotation = (int)(FRAMETIME * 16384.0f + pickups[i].y_rotation);
                }
                if ((pickuptable[pickups[i].type].flags & 0x20) && (pickups[i].flags & PICKUP_FLOAT)) {
                    if (pickups[i].type == PICKUP_TYPE_RED_BRICK) {
                        AddGameDebrisMom(world->game_debris_sys, 0x5e, &pickups[i].position, ParticlesPerSecond(15.0f, FRAMETIME), NULL);
                    } else {
                        AddGameDebrisMom(world->game_debris_sys, 0x10, &pickups[i].position, ParticlesPerSecond(25.0f, FRAMETIME), NULL);
                    }
                }
                if (debris != -1) {
                    particles = ParticlesPerSecond(rate, FRAMETIME);
                    if (particles > 0) {
                        AddVariableShotDebrisEffect(debris, &pickups[i].position, particles, 0, 0);
                    }
                }
            }
            if (pickups[i].active && (pickups[i].type == PICKUP_TYPE_MINIKIT || pickups[i].type == PICKUP_TYPE_RED_BRICK)) {
                distance = NuVecDistSqr(&pickups[i].position, &GameCam->position, NULL);
                if (distance < nearest_distance) {
                    nearest_distance = distance;
                    nearest = &pickups[i];
                }
            }
        } else if (pickups[i].wait > 0.0f) {
            pickups[i].wait -= FRAMETIME;
            if (pickups[i].wait <= 0.0f) {
                pickups[i].active = 1;
            }
        }
    }
    if (nearest) {
        PlaySfx("MK-Loop", &nearest->position);
    }
}

extern "C" void DrawPickups(WORLDINFO *world, PICKUP *pickups, int count) {
    NUVEC scales[2]; /* of the coins, of the minikits and bricks */
    NUVEC position;
    NUVEC *scale;
    NUMTX matrix;
    float clip;
    float pickup_clip;
    float minikit_clip;
    float limit;
    float distance;
    float dx;
    float dz;
    float fade;
    int i;
    if (world->unknown_10cc || !count || MissionMode) {
        return;
    }
    switch (Level) {
        default:
            clip = PICKUPCLIPDIST;
            break;
        case 0x91:
            clip = 32.0f;
            break;
        case 0xf:
            clip = 50.0f;
            break;
    }
    scales[0].x = scales[0].y = scales[0].z = AreaPickupScale;
    pickup_clip = NuFsqr(scales[0].x * clip);
    scales[1].x = scales[1].y = scales[1].z = AreaMinikitScale;
    minikit_clip = NuFsqr(scales[1].x * clip);
    for (i = 0; i < count; i++) {
        if (!editor_active) {
            if ((SuperStory && (pickups[i].type == PICKUP_TYPE_MINIKIT || pickups[i].type == PICKUP_TYPE_RED_BRICK)) ||
                pickups[i].type == PICKUP_TYPE_CHARACTER || !pickups[i].active || !RoomVisible[pickups[i].room] ||
                !(pickups[i].flags & PICKUP_SHOWN) ||
                (pickups[i].id < 0x80 && (pickuptable[pickups[i].type].flags & 1) && pickups[i].id != -1 && !LevPickup[pickups[i].id])) {
                continue;
            }
            if (!pickuptable[pickups[i].type].special || !NuSpecialExistsFn(pickuptable[pickups[i].type].special)) {
                return;
            }
        }
        if (pickups[i].type == PICKUP_TYPE_MINIKIT || pickups[i].type == PICKUP_TYPE_CHARACTER ||
            pickups[i].type == PICKUP_TYPE_RED_BRICK) {
            limit = minikit_clip;
            scale = &scales[1];
        } else {
            limit = pickup_clip;
            scale = &scales[0];
        }
        dz = GameCam->position.z - pickups[i].position.z;
        dx = GameCam->position.x - pickups[i].position.x;
        distance = dx * dx + dz * dz;
        if (!editor_active && !(distance < limit)) {
            continue;
        }
        NuMtxSetScale(&matrix, scale);
        if (pickups[i].type == PICKUP_TYPE_MINIKIT || pickups[i].type == PICKUP_TYPE_CHARACTER ||
            pickups[i].type == PICKUP_TYPE_RED_BRICK) {
            VuMtxRotateX(&matrix, (int)(NuTrigTable[((pickups[i].y_rotation * 2) >> 1) & 0x7fff] * 1820.0f));
            VuMtxRotateY(&matrix, pickups[i].y_rotation);
        } else if (pickups[i].type == PICKUP_TYPE_HEALTH) {
            VuMtxRotateY(&matrix, pickups[i].y_rotation);
        }
        NuMtxTranslate(&matrix, &pickups[i].position);
        if (IsACoinType(pickups[i].type)) {
            int i_obj = pickuptable[pickups[i].type].i_obj + pickups[i].variation;
            if (world->level_objects[i_obj].active) {
                pickups[i].on_screen = NuSpecialDrawAt(&world->level_objects[i_obj].special, &matrix);
            }
        } else {
            pickups[i].on_screen = NuSpecialDrawAt(pickuptable[pickups[i].type].special, &matrix);
        }
        if (!VehicleArea && !pickups[i].below && distance < 25.0f) {
            position = pickups[i].position;
            position.y = pickups[i].floor + 0.005f;
            fade = 1.0f - distance / 25.0f;
            if (pickups[i].type == PICKUP_TYPE_MINIKIT || pickups[i].type == PICKUP_TYPE_CHARACTER ||
                pickups[i].type == PICKUP_TYPE_RED_BRICK) {
                NuRndrAddShadow(&position, pickuptable[pickups[i].type].radius * AreaMinikitScale,
                                (int)(WORLD->current_level->blob_shadow_alpha * fade), pickups[i].shadow_x, 0, pickups[i].shadow_z);
            } else {
                NuRndrAddShadow(&position, AreaPickupScale * 0.045f, (int)(WORLD->current_level->blob_shadow_alpha * fade),
                                pickups[i].shadow_x, 0, pickups[i].shadow_z);
            }
        }
    }
    print_types = 0;
}

extern "C" void AddMiscPickups(NUVEC *position, int player, int coins, int torpedoes) {
    if (torpedoes) {
        AddPickups(coins, 0, torpedoes, position, &v010, 5.0f, player, 1.0f, 2000000.0f, NULL, 1, 0);
    } else {
        AddPickups(coins, ReleaseHearts(), 0, position, &v010, 5.0f, player, 1.0f, 2000000.0f, NULL, 1, 0);
    }
}
