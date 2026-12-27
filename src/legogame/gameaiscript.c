// from saga-pc src/legogame/gameaiscript.cpp
#include "gameapi/ai/aisys/aisys.h"

void *Condition_NumForceObjectsInit(struct AISYS *system, char *name, struct AISCRIPT *unused2) {
    int flags = 0;
    if (name != NULL && system != NULL) {
        if (NuStrIStr(name, "throwable") != NULL) {
            flags = 1;
        }
        if (NuStrIStr(name, "inrange") != NULL) {
            flags |= 2;
        }
    }
    return (void *)flags;
}

void *Condition_HintAvailableInit(struct AISYS *system, char *name, struct AISCRIPT *script) {
    if (name != NULL) {
        return (void *)NuAToI(name);
    }
    return NULL;
}

extern int MiniCutCam;
extern struct nugspline_s *ObstacleCamSpl;

float Condition_InMiniCut(struct AISYS *system, struct AISCRIPTPROCESS *process, struct AIPACKET *packet, char *name, void *argument) {
    if (MiniCutCam != 0 || (name != NULL && ObstacleCamSpl != NULL)) {
        return 1.0f;
    }
    return 0.0f;
}

void *Condition_SideInit(struct AISYS *system, char *name, struct AISCRIPT *script) {
    if (name != NULL) {
        if (NuStrICmp(name, "baddy") == 0 || NuStrICmp(name, "baddie") == 0) {
            return (void *)-1;
        }
        if (NuStrICmp(name, "goody") == 0 || NuStrICmp(name, "goodie") == 0) {
            return (void *)1;
        }
        if (NuStrICmp(name, "goodybaddy") == 0 || NuStrICmp(name, "goodiebaddie") == 0) {
            return (void *)2;
        }
    }
    return NULL;
}

extern float DEFAULT_MOVE_RANGE;

int Action_SetDefaultMovementRange(struct AISYS *system, struct AISCRIPTPROCESS *processor, struct AIPACKET *packet, char **params,
                                   int count, int first_time, float elapsed) {
    int index;
    if (first_time != 0) {
        for (index = 0; index < count; index++) {
            DEFAULT_MOVE_RANGE = AIParamToFloat(processor, params[index]);
        }
    }
    return 1;
}

extern int disable_narrow_socks;

int Action_DisableNarrowSocks(struct AISYS *sys, struct AISCRIPTPROCESS *processor, struct AIPACKET *packet, char **params, int param_count,
                              int first_time, float elapsed) {
    if (params != NULL && param_count != 0 && params[0] != NULL && NuStrICmp("FALSE", params[0]) == 0) {
        disable_narrow_socks = 0;
        return 1;
    }
    disable_narrow_socks = 1;
    return 1;
}
