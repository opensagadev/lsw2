// Only the Debug build has this file. The disc protection's loader made an event for the process, and three places of the game
// ask for it (FUN_004c2730 in legoapi/gamestructure.cpp). Without a loader they would break the Hoth battle and two levels.
#include <stdio.h>
#include <windows.h>

static HANDLE MakeLoaderEvent(void) {
    char name[50];
    sprintf(name, "v7_%04d", (int)(GetCurrentProcessId() ^ 0x19ea3fd3));
    return CreateEventA(NULL, FALSE, FALSE, name);
}

static HANDLE loader_event = MakeLoaderEvent();
