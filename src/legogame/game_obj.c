// from saga-pc src/legogame/game_obj.cpp
#include "gameapi/gamelib/audio.h"

int qrand(void);

void SetKillPartMom(NUVEC *momentum) {
    momentum->x = 0.0f;
    momentum->y = 1.0f;
    momentum->z = 0.0f;
    NuVecRotateZ(momentum, momentum, qrand());
    NuVecRotateX(momentum, momentum, qrand());
}
