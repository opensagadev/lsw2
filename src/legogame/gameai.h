#ifndef GAMEAI_H
#define GAMEAI_H

#ifdef __cplusplus
extern "C" {
#endif
#include "gameapi/ai/aisys/aisys.h"
#ifdef __cplusplus
}
#endif

/* Locators that characters share out: each is used by one character at a time. */
typedef struct AILOCATORGROUP_s {
    char name[16];            /* 0x00 */
    AILOCATOR *locators[32];  /* 0x10 */
    unsigned char owners[32]; /* 0x90, GAMEOBJECT.object_id, 0xff for a free one */
    int count;                /* 0xb0 */
} AILOCATORGROUP;

#ifdef __cplusplus
extern "C" {
#endif
    AILOCATORGROUP *AILocatorGroupCreate(struct AILOCATORGROUPSYS *system);
    void AILocatorGroupAddLocator(AILOCATORGROUP *group, AILOCATOR *locator);
    AILOCATORGROUP *AILocatorGroupSysFindGroup(struct AILOCATORGROUPSYS *system, char *name);
    extern int nbaddies_can_see_players;
    extern int party_under_cover;
#ifdef __cplusplus
}
#endif

#endif
