// from saga-pc src/legoapi/edbobs.cpp
#include "nu2api/nu3d/nuspline.h"

int GetAnimDirection(NUINSTANIM *animation) {
    float tfactor;
    if (animation == NULL) {
        return -1;
    }
    tfactor = animation->tfactor;
    if (tfactor < 0.0f) {
        return 1;
    }
    if (tfactor > 0.0f) {
        return 0;
    }
    return -1;
}
