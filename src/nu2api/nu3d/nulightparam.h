#ifndef NULIGHTPARAM_H
#define NULIGHTPARAM_H

#include "nu2api/nucore/nuerror.h"

/* Nothing calls these four and the game has no code of them: only their message is there, four times in each file that
 * does not pool its string literals. So which parameters there were is unknown, and the numbers are not their names. */
static void UnkLightParameter0(int parameter) {
    switch (parameter) {
        default:
            NuError("unknown/invalid light parameter");
            break;
    }
}

static void UnkLightParameter1(int parameter) {
    switch (parameter) {
        default:
            NuError("unknown/invalid light parameter");
            break;
    }
}

static void UnkLightParameter2(int parameter) {
    switch (parameter) {
        default:
            NuError("unknown/invalid light parameter");
            break;
    }
}

static void UnkLightParameter3(int parameter) {
    switch (parameter) {
        default:
            NuError("unknown/invalid light parameter");
            break;
    }
}

#endif
