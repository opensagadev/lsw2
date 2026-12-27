#ifndef GAMEAI_H
#define GAMEAI_H

/* AIPACKET.capabilities, AIPATHCNX flags: who may use a connection */
#define LEGO_AIPATHCNX_FORGOODIES 0x80
#define LEGO_AIPATHCNX_FORBADDIES 0x100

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
    extern unsigned char aicreature_sets_alive[16];
    int CanFightLikeAJedi(struct GameObject_s *object);
    AIPATHCNXCONTROLLER *AIPathCnxControllerCreate(AIPATHCNXCONTROLSYS *sys, AISYS *aisys, AIPATH *path, char *from, char *to, char *object,
                                                   char *cutscene, char *buildit, int fakeanimid);
    void AIPathCnxControllerSetOnRange(AIPATHCNXCONTROLLER *controller, int start, int end);
#ifdef __cplusplus
}
#endif

#endif
