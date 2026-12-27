// from saga-pc src/legogame/gameai.cpp
extern "C" {
#include "gameapi/gamelib/apiobject.h"

    void *GlobalCharacterHGobj(int id) {
        i16 model;
        if (id == -1) {
            return NULL;
        }
        model = apicharsys->playermodelids[id];
        if (model != -1) {
            return apicharsys->models[model].hierarchy;
        }
        return NULL;
    }
}
