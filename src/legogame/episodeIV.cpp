// from saga-pc src/legogame/episodeIV.cpp
extern "C" {
#include "nu2api/nucore/nustring.h"
}

#include "legoapi/gameobject.h"
#include "legoapi/gizmoblowups.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"

extern "C" {
    GAMEOBJECT *AddDynamicCreature(int model, NUVEC *position, int unknown_1, char *script, void *unknown_2, void *unknown_3, int unknown_4,
                                   void *unknown_5, void *unknown_6, int unknown_7, int unknown_8);
}

/* A bin that is blown up may let a womp rat out. */
extern "C" void MosEisley_BlownUpBlowUp(BLOWNUP *blown_up) {
    if (blown_up != NULL && blown_up->blowup != NULL && NuStrIStr(blown_up->blowup->name, "bin_lid") == NULL &&
        NuStrIStr(blown_up->blowup->name, "bin") != NULL && qrand() / 656 < 75) {
        AddDynamicCreature(161, &blown_up->blowup->position, 0, "spawned_womprat", NULL, NULL, 1, NULL, NULL, 0, 0);
    }
}

extern "C" int MosEisleyC_PastBarrier(GAMEOBJECT *object) {
    if (WORLD->level_idx == 22 && object->position.z > 5.85f) {
        return 1;
    }
    return 0;
}
