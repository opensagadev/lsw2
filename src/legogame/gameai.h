#ifndef GAMEAI_H
#define GAMEAI_H

/* AIPACKET.capabilities, AIPATHCNX flags: who may use a connection */
#define LEGO_AIPATHCNX_FORGOODIES 0x80
#define LEGO_AIPATHCNX_FORBADDIES 0x100

#ifdef __cplusplus
extern "C" {
#endif
    void AICreatureResumeScript(GAMEOBJECT *object);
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

typedef struct AILOCATORGROUPSYS {
    AILOCATORGROUP groups[10]; /* 0x000 */
    int count;                 /* 0x708 */
} AILOCATORGROUPSYS;

#ifdef __cplusplus
void AILocatorGroup_CheckLocatorsStillAssigned(AILOCATORGROUP *group);
AILOCATOR *LocalGetRandomLocator(AILOCATOR **locators, int count, float radius, NUVEC *position, float distance, int unknown);
#endif

#ifdef __cplusplus
extern "C" {
#endif
    AILOCATORGROUP *AILocatorGroupCreate(struct AILOCATORGROUPSYS *system);
    int AILocatorGroupAddLocator(AILOCATORGROUP *group, AILOCATOR *locator);
    AILOCATORGROUP *AILocatorGroupSysFindGroup(struct AILOCATORGROUPSYS *system, char *name);
    extern int nbaddies_can_see_players;
    extern int party_under_cover;
    extern unsigned char aicreature_sets_alive[16];
    AIPATHCNXCONTROLLER *AIPathCnxControllerCreate(AIPATHCNXCONTROLSYS *sys, AISYS *aisys, AIPATH *path, char *from, char *to, char *object,
                                                   char *cutscene, char *buildit, int fakeanimid);
    void AIPathCnxControllerSetOnRange(AIPATHCNXCONTROLLER *controller, int start, int end);
    extern unsigned char *RoomVisible; /* a flag for each room of the level: it is visible */
    extern float g_unk006457b4;        /* the advantage of the present opponent over a nearer one */
    extern struct GameObject_s *alert_obj;
    extern NUVEC alert_pos;
    extern float alert_timer;
    extern float alert_time;
    void AlertSurroundingCreatures(struct GameObject_s *object, NUVEC *position);
    int CanFightLikeAJedi(struct GameObject_s *object);
    void MakeBaddiesForgetAboutParty(int check_hostility);
    void GameCreatureInteraction2D(AISYS *system, int object_count, APIOBJECT **objects, int *immovable, float delta_time);
    unsigned char LevelCharacterTypeID(char *name);
    char *LevelCharacterName(unsigned char index);
    unsigned char LevelCharacterGlobalID(unsigned char index);
    int GlobalCharacterTypeID(char *name);
    char *GlobalCharacterName(int id);
    void GlobalCharacterRender(NUVEC *position, i16 angle, int character, int unused, struct EDCREATURE_s *creature);
    void *GlobalCharacterHGobj(int id);
    int GameAIActionParseSpeed(char *name, unsigned char *speed);
    float GetCharacterGoalSpeed(APIOBJECT *object);
    float GetViewRange(int id);
    float GetHearDistance(int id);
    float GetMaxViewHeight(int id);
    float GetMinViewHeight(int id);
    APIOBJECT *GetNamedAPIObject(AISYS *system, char *name);
    void GameAILoad(AISYS *system, int version, NUGSCN *scene, VARIPTR *buffer, VARIPTR *buffer_end);
    int AIRespawnOnPath(APIOBJECT *apiobject);
    int AIBigJumpToDestination(APIOBJECT *apiobject, NUVEC *destination);
    int GameFindAlternativeSpecialObject(AISYS *system, NUHSPECIAL *special);
    int MidSpecialMove(AISYS *system, AIPACKET *packet, APIOBJECT *object);
    int PreparingForSpecialMove(AIPACKET *packet, APIOBJECT *object, int ground);
    void CheckAIArea(AIAREA *area);
    int CheckPosAIArea(AIAREA *area, NUVEC *position, float tolerance);
    void AIPathCnxControlSysReset(AIPATHCNXCONTROLSYS *system);
    void AIPathCnxControlSysUpdate(AIPATHCNXCONTROLSYS *system);
    AIPATHCNXCONTROLSYS *AIPathCnxControlSysCreate(VARIPTR *buffer, VARIPTR *buffer_end, int count);
    AILOCATORGROUPSYS *AILocatorGroupSysCreate(VARIPTR *buffer, VARIPTR *buffer_end);
    extern int GameAiLosDivisor;           /* how many times a second everyone's lines of sight are checked */
    extern float DEFENDTIME;               /* how long a weapon stays out after an opponent was near */
    extern float jump_stuck_time;          /* stuck for so long: jump */
    extern float draw_attention_distance;  /* how much farther one is seen that draws attention */
    extern float GameAiPartyFollowSpacing; /* how far apart the party follows */
    extern float g_unk006457d4;            /* close enough to where it goes */
    extern float g_unk006457d8;            /* how far from its target a jump starts */
    extern float g_unk006457dc;            /* the same for a double jump */
    extern float g_unk006457e0;            /* the height by which one is above or below a place */
    extern int WALKSTEALTH;                /* walking makes no noise */
    extern float timetogetlos;
    extern int test_new_interaction;
    extern int debug_ignore_players;
    extern float party_follow_offsets[8];
    extern int active_goody_count;
    extern int active_baddy_count;
    extern int active_neutral_count;
    void GameAIProcess(void);
    void GameAISysInit(void);
    void GameAISysReset(AISYS *system);
    void GameAISysStartFrame(AISYS *system);
    extern AIACTIONDEF lego_aiactiondefs[];
    extern AICONDITIONDEF lego_aiconditiondefs[];
    extern float fakeanimframe[1];
    extern float fakeanimendframe[1];
    struct GameObject_s *AddDynamicCreature(int model, NUVEC *position, int angle, char *script_name, AIPATHINFO *path_info, AIGROUP *group,
                                            int set_on_surface, struct nugspline_s *spline, NUVEC *spline_offset, int spline_mode,
                                            int creature_set);
#ifdef __cplusplus
}
#endif

#endif
