#include "nu2api/nucore/nulang.h"

static int nuapi_language = 1;

int NuLanguageGet(void) {
    return nuapi_language;
}

void NuLanguageSet(int language) {
    nuapi_language = language;
}
