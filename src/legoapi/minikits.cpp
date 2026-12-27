// from saga-pc src/legoapi/minikits.cpp
extern "C" {
#include "gameapi/gamelib/audio.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
}

#include "legoapi/areas.h"
#include "legoapi/characters.h"
#include "legoapi/gamemessages.h"
#include "legoapi/minikits.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/world.h"
#include "legogame/game.h"

#include <stdio.h>
#include <string.h>

extern "C" {
    extern CHARACTERDATA CDataList[];
    extern MINIKIT *Bonus_MiniKit[240];
    extern void *bonus_savecharacterbufferptr;
    extern void *characterbuffer_ptr;
    extern float HintAlpha;
    extern char MiniKitDirectionNames[6][5];
    extern float PANEL_MINIKITY;
    extern float PANEL_MINIKITSCALE;
    extern float PANEL_MINIKITCOUNTSCALE;
    extern float PANEL_MINIKITCOUNTY;
    extern float KITPOSY;
    extern float KITPOS2Y;
    extern float MINIKITMSGTIME;
    extern int pickup_hint;
    extern float pickup_hint_wait;

    int CurrentHintId(void);
    void SetHint(int hint, int a);
    int Collected(int character);
    int AddGameDebris(struct APIDEBRISSYS *system, int type, NUVEC *position);
    void DrawPanel3DObjectNoAlpha(float x, float y, float z, float x_scale, float y_scale, float z_scale, int x_rotation, int y_rotation,
                                  int z_rotation, NUHSPECIAL *special, int layer);
}

extern "C" int AllMiniKitsDone(void) {
    int i;
    for (i = 0; i < AREA_COUNT; i++) {
        if ((AData[i].flags & 0x10) && !Game.area_save[i].minikit_complete) {
            return 0;
        }
    }
    return 1;
}

extern "C" void LoadMiniKit(MINIKIT *minikit, int area_index, VARIPTR *buffer, VARIPTR *buffer_end) {
    char path[256];
    int id;
    minikit->scene = NULL;
    minikit->pieces = NULL;
    minikit->piece_count = 0;
    minikit->area_index = -1;
    if (area_index != -1) {
        id = AData[area_index].minikit_id;
        if (id != -1) {
            NuStrCpy(path, "chars\\minikits\\");
            NuStrCat(path, CDataList[id].name);
            NuStrCat(path, "\\");
            NuStrCat(path, CDataList[id].name);
            NuStrCat(path, ".gsc");
            buffer->intaddr = (buffer->intaddr + 3) & ~3;
            minikit->scene = NuGScnRead(buffer, *buffer_end, path);
            if (minikit->scene != NULL) {
                minikit->area_index = area_index;
            }
        }
    }
}

extern "C" void InitMiniKit(MINIKIT *minikit, VARIPTR *buffer) {
    int direction_counts[6];
    char name[64];
    int index;
    int direction;
    int id = AData[minikit->area_index].minikit_id;
    if (minikit->scene) {
        memset(direction_counts, 0, sizeof(direction_counts));
        buffer->intaddr = (buffer->intaddr + 3) & ~3;
        minikit->pieces = (MINIKIT_PIECE *)buffer->intaddr;
        for (index = 0; index < 10; index++) {
            for (direction = 0; direction <= 5; direction++) {
                sprintf(name, "%s_%s_%i", CDataList[id].name, MiniKitDirectionNames[direction], index);
                if (NuSpecialFind(minikit->scene, &minikit->pieces[minikit->piece_count].special, name, 1)) {
                    minikit->pieces[minikit->piece_count].matrix = *NuSpecialGetInstanceMtx(&minikit->pieces[minikit->piece_count].special);
                    minikit->pieces[minikit->piece_count].direction = direction;
                    minikit->pieces[minikit->piece_count].direction_index = direction_counts[direction]++;
                    minikit->piece_count++;
                }
            }
        }
        sprintf(name, "%s_shadow", CDataList[id].name);
        NuSpecialFind(minikit->scene, &minikit->shadow, name, 1);
        if (minikit->piece_count > 0) {
            buffer->intaddr += minikit->piece_count * sizeof(MINIKIT_PIECE);
        } else {
            minikit->pieces = NULL;
        }
    } else {
        minikit->area_index = -1;
    }
}

extern "C" void DumpMiniKits(WORLDINFO *world) {
    int i;
    if (world->minikit.scene != NULL) {
        NuGScnRemove(world->minikit.scene);
        world->minikit.scene = NULL;
        world->minikit.pieces = NULL;
        world->minikit.piece_count = 0;
    }
    if (world->minikits != NULL) {
        if (world->area_index != 0x1b && world->area != NULL && (world->area->flags & 5) == 5) {
            for (i = 0; i < 240; i++) {
                if (world->minikits[i] != NULL && world->minikits[i]->scene != NULL) {
                    NuGScnRemove(world->minikits[i]->scene);
                    world->minikits[i]->scene = NULL;
                }
                Bonus_MiniKit[i] = NULL;
            }
            characterbuffer_ptr = bonus_savecharacterbufferptr;
        } else {
            for (i = 0; i < AREA_COUNT; i++) {
                if (world->minikits[i] != NULL && world->minikits[i]->scene != NULL) {
                    NuGScnRemove(world->minikits[i]->scene);
                    world->minikits[i]->scene = NULL;
                }
            }
        }
    }
}

static void GameMsgUpdate_MiniKit(GAMEMESSAGE *message) {
    float turn = NuFmod(GlobalTimer.time_elapsed, 4.0f) * 0.25f;
    message->y_rotation = (int)(turn * 65536.0f);
    message->x_rotation = (int)(NU_SIN_LUT(message->y_rotation * 2) * 1820.0f);
}

extern "C" void UpdateMiniHint(void) {
    if (pickup_hint != -1) {
        if (pickup_hint_wait > 0.0f) {
            pickup_hint_wait -= FRAMETIME;
        } else if (HintAlpha == 1.0f && CurrentHintId() == -1) {
            SetHint(pickup_hint, 0);
        }
    }
}

extern "C" void PickupMiniPiece(NUVEC *position) {
    if (WORLD->level_objects[0x1f0].active) {
        NUVEC to;
        to.x = 0.0f;
        to.y = KITPOSY + PANEL_MINIKITY;
        to.z = 1.0f;
        gamemsg_i_obj = 0x1f0;
        gamemsg_Update = GameMsgUpdate_MiniKit;
        AddGameMessage(0, position, AreaMinikitScale, &to, PANEL_MINIKITSCALE, 0, 0, 0, 0x12d, MINIKITMSGTIME);
        DrawMiniKitTime = MINIKITMSGTIME + 1.0f;
        if (Game.area_save[Area].minikit_count < 10) {
            Game.area_save[Area].minikit_count++;
            new_minipieces++;
            if (GAMEDEMO) {
                if (Game.area_save[Area].minikit_count == 1) {
                    pickup_hint = 0x26d;
                    pickup_hint_wait = 1.0f;
                } else if (Game.area_save[Area].minikit_count == 10) {
                    pickup_hint = 0x26e;
                    pickup_hint_wait = 1.0f;
                }
            }
        }
        AddGameDebris(WORLD->game_debris_sys, 0x11, position);
        PlaySfx("MK-Pickup", position);
    }
}

extern "C" void DrawMiniKitCount(float time, float scale, int count, int total) {
    char text[32];
    float y;
    if (!(time <= 0.0f)) {
        y = KITPOS2Y + (KITPOSY - KITPOS2Y) * NU_SIN_LUT((int)(time * 16384.0f));
        if (WORLD->level_objects[0x1f0].active) {
            int y_rotation = (int)(NuFmod(GlobalTimer.time_elapsed, 4.0f) * 0.25f * 65536.0);
            int x_rotation = (int)(NU_SIN_LUT(y_rotation * 2) * 1820.0f);
            scale = PANEL_MINIKITSCALE * scale;
            DrawPanel3DObjectNoAlpha(0.0f, PANEL_MINIKITY + y, 1.0f, scale, scale, scale, x_rotation, y_rotation, 0,
                                     &WORLD->level_objects[0x1f0].special, 2);
        }
        sprintf(text, "%i/%i", count, total);
        scale = PANEL_MINIKITCOUNTSCALE * scale;
        Text3D(text, 0.0f, PANEL_MINIKITCOUNTY + y, 1.0f, scale, scale, scale, 0, 255, 0, 127);
    }
}

extern "C" int GotAllBountyHunters(void) {
    int i;
    for (i = 0; i < BOUNTYHUNTERIDCOUNT; i++) {
        if (!Collected(BountyHunterIDList[i])) {
            return 0;
        }
    }
    return 1;
}
