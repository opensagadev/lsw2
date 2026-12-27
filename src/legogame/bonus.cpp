// from matohero src/game/bonus.cpp
#include "legoapi/areas.h"
#include "legoapi/characters.h"
#include "legoapi/minikits.h"
#include "legoapi/surfaces.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/collection.h"
#include "legogame/players.h"

extern "C" {
#include "gameapi/gui/gamemenu/apitext.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
}

#include <stdio.h>
#include <string.h>

extern "C" {
    extern CHARACTERDATA CDataList[];
    extern MINIKIT *Bonus_MiniKit[240];
    extern void *bonus_savecharacterbufferptr;
    extern VARIPTR characterbuffer_ptr;
    extern VARIPTR characterbuffer_end;
    extern char MiniKitDirectionNames[6][5];

    int APICharacterLoaded(int id);
    int MatrixReflection(NUMTX *mtx, int mode, float height, NUMTX *reflection);
    int OutSideSplineArea(NUVEC *position, NUGSPLINE *spline, NUVEC *edge_end, NUVEC *edge_start, int inside);
}

extern "C" void Bonus_LoadMiniKits(WORLDINFO *world, VARIPTR *buffer, VARIPTR *buffer_end) {
    char name[256];
    int id;
    int i;
    int piece;
    int direction;

    bonus_savecharacterbufferptr = characterbuffer_ptr.voidptr;
    memset(Bonus_MiniKit, 0, sizeof(Bonus_MiniKit));
    buffer->intaddr = (buffer->intaddr + 3) & ~3;
    world->minikits = (MINIKIT **)buffer->intaddr;
    memset(world->minikits, 0, sizeof(Bonus_MiniKit));
    buffer->intaddr += sizeof(Bonus_MiniKit);
    for (i = 0; i < g_unk00641bb0.extra_count; i++) {
        id = g_unk00641bb0.items[i].id;
        if (id == 0x70 || !CDataList[id].name || !APICharacterLoaded(id)) {
            continue;
        }
        world->minikits[id] = (MINIKIT *)buffer->intaddr;
        buffer->intaddr += sizeof(MINIKIT);
        NuStrCpy(name, "chars\\minikits\\");
        NuStrCat(name, CDataList[id].name);
        NuStrCat(name, "\\");
        NuStrCat(name, CDataList[id].name);
        NuStrCat(name, ".gsc");
        buffer->intaddr = (buffer->intaddr + 3) & ~3;
        if (i >= 18) {
            world->minikits[id]->scene = NuGScnRead(&characterbuffer_ptr, characterbuffer_end, name);
        } else {
            world->minikits[id]->scene = NuGScnRead(buffer, *buffer_end, name);
        }
        if (!world->minikits[id]->scene) {
            world->minikits[id] = NULL;
            buffer->intaddr -= sizeof(MINIKIT);
            continue;
        }
        world->minikits[id]->pieces = (MINIKIT_PIECE *)buffer->intaddr;
        world->minikits[id]->piece_count = 10;
        world->minikits[id]->area_index = -1;
        memset(world->minikits[id]->pieces, 0, 10 * sizeof(MINIKIT_PIECE));
        buffer->intaddr += 10 * sizeof(MINIKIT_PIECE);
        for (piece = 0; piece < 10; piece++) {
            memset(&world->minikits[id]->pieces[piece].special, 0, sizeof(NUHSPECIAL));
            for (direction = 0; direction <= 5; direction++) {
                sprintf(name, "%s_%s_%i", CDataList[id].name, MiniKitDirectionNames[direction], piece);
                if (NuSpecialFind(world->minikits[id]->scene, &world->minikits[id]->pieces[piece].special, name, 1)) {
                    world->minikits[id]->pieces[piece].matrix = *NuSpecialGetInstanceMtx(&world->minikits[id]->pieces[piece].special);
                    world->minikits[id]->pieces[piece].direction = direction;
                    break;
                }
            }
        }
        memset(&world->minikits[id]->shadow, 0, sizeof(NUHSPECIAL));
        sprintf(name, "%s_shadow", CDataList[id].name);
        NuSpecialFind(world->minikits[id]->scene, &world->minikits[id]->shadow, name, 1);
        Bonus_MiniKit[id] = world->minikits[id];
    }
}

extern "C" void Bonus_DrawMiniKit(GAMEOBJECT *object) {
    MINIKIT *minikit = Bonus_MiniKit[object->id];
    NUMTX mtx;
    NUMTX reflection;
    int i;

    if (!minikit || object->id == 0x8e || object->id == 0x8f || object->id == 0x72) {
        return;
    }
    for (i = 0; i < minikit->piece_count; i++) {
        if (!NuSpecialExistsFn(&minikit->pieces[i].special)) {
            continue;
        }
        mtx = minikit->pieces[i].matrix;
        NuMtxMul(&mtx, &mtx, &object->transform);
        NuSpecialDrawAt(&minikit->pieces[i].special, &mtx);
        if (object->reflection_active && MatrixReflection(&mtx, object->reflection_enabled, object->reflection_height, &reflection)) {
            NuRndrStartReflectionRender(0);
            NuSpecialDrawAt(&minikit->pieces[i].special, &reflection);
            NuRndrEndReflectionRender();
        }
    }
}

extern "C" int InDoubleScoreZone(GAMEOBJECT *object) {
    int i;

    if (WORLD->current_level->flags & LEVEL_DOUBLE_SCORE) {
        return 1;
    }
    for (i = 0; i <= 4; i++) {
        if (WORLD->double_score_splines[i] &&
            !OutSideSplineArea(&object->collision_position, WORLD->double_score_splines[i], NULL, NULL, 0)) {
            return 1;
        }
    }
    return 0;
}

extern "C" float DoubleScoreAlpha(void) {
    float ratio = NuFmod(GameTimer.time_elapsed_mod_seconds, 0.5f) * 2.0f;

    return NU_SIN_LUT((int)(ratio * 65536.0f)) * 0.2f + 0.5f;
}

extern "C" void DrawInDoubleScoreZone(float time) {
    SmartTextEx((unsigned char *)TTab[87], 0.0f, -0.5f, 1.0f, 0.6f, 0.6f, 0.6f, 0, 255, 255, 255, 1.5f, 1, NULL, 0,
                DoubleScoreAlpha() * time * 128.0f);
}
