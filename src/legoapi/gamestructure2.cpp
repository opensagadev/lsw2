// from saga-pc src/legoapi/gamestructure.cpp
// A file of its own: the Mac version has these functions far from those of gamestructure.cpp, and this exe has the data of
// protect_data.h twice here. Its name is not known.

#include "legoapi/gamestructure.h"
#include "legoapi/protect.h"
#include "legoapi/protect_data.h"

#include "legoapi/cutscenes.h"
#include "legoapi/gameobject.h"
#include "legoapi/levels.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/levels.h"

extern "C" {
    extern int grab_screen_image;
    extern volatile int waiting_for_level; // shared with the thread that loads levels; saga-pc declares it so
    extern int waiting_for_new_level;
}

extern "C" void CompleteLevel(WORLDINFO *world) {
    PROTECT_BEGIN(0xe)
    grab_screen_image = 1;
    new_level = 0xb0;
    if (GAMEDEMO != 0) {
        new_level = 0xb3;
    } else {
        new_level = FindStatusLevel(world->area);
    }
    if (waiting_for_level != -1) {
        waiting_for_new_level = 1;
    }
    PROTECT_END(0xe)
}

extern "C" int IsSRHacked3(void) {
    int hacked;
    PROTECT_BEGIN(0x14)
    hacked = !FUN_004c2730();
    PROTECT_END(0x14)
    return hacked;
}

extern "C" void KillBossCompleteLevel(int character, int lock, float time) {
    PROTECT_BEGIN(0xf)
    if (KillBoss(character, lock, time) != 0) {
        CompleteLevel(WORLD);
    }
    PROTECT_END(0xf)
}

extern "C" void KillBossNewLevel(int character, int lock, float time, int level) {
    PROTECT_BEGIN(0x10)
    if (KillBoss(character, lock, time) != 0) {
        GoToNewLevel(level);
    }
    PROTECT_END(0x10)
}

extern "C" int KillBossPlayCutScene(int character, int lock, float time, char *cutscene) {
    int played = 0;
    PROTECT_BEGIN(0x11)
    if (KillBoss(character, lock, time) != 0) {
        NewCutScene(NULL, WORLD, cutscene);
        played = 1;
    }
    PROTECT_END(0x11)
    return played;
}

extern "C" int IsSRHacked4(void) {
    int hacked;
    PROTECT_BEGIN(0x15)
    hacked = !FUN_004c2730();
    PROTECT_END(0x15)
    return hacked;
}
