#ifndef AITRIGGER_H
#define AITRIGGER_H

#ifdef __cplusplus
extern "C" {
#endif
#include "gameapi/ai/aisys/aisys.h"
#ifdef __cplusplus
}
#endif
#include "legoapi/obstacles.h"

#define MAX_AITRIGGERS 8
#define MAX_AITRIGGERSETS 32

/* An obstacle that opens when the characters of the party use all of its triggers. */
typedef struct AITRIGGERSET_s {
    OBSTACLE *obstacle;                          /* 0x000 */
    OBSTACLE *triggers[MAX_AITRIGGERS];          /* 0x004 */
    AILOCATOR targets[MAX_AITRIGGERS];           /* 0x024, where to stand for each trigger */
    signed char trigger_indices[MAX_AITRIGGERS]; /* 0x204, the player who helps with it, -1 for none */
    unsigned int occupied;                       /* 0x20c, a bit for each trigger that a player uses */
    unsigned int active : 1;                     /* 0x210 */
    unsigned int check_phase : 1;
} AITRIGGERSET;

/* The sets of the level and which of them each player helps with. */
typedef struct AITRIGGERSETSYS_s {
    AITRIGGERSET sets[MAX_AITRIGGERSETS];
    signed char assigned_set[8];     /* 0x4280 */
    signed char assigned_trigger[8]; /* 0x4288, -1 for none */
    int unknown_4290;
} AITRIGGERSETSYS;

#ifdef __cplusplus
extern "C" {
#endif
    void AITriggerSetSysReset(AITRIGGERSETSYS *system);
    AITRIGGERSET *AITriggerSetCreate(AITRIGGERSETSYS *system, OBSTACLE *obstacle, int check_phase);
    void AITriggerSetSysProcess(AITRIGGERSETSYS *system);
    void AISysGetPathPos2(AISYS *system, NUVEC *position, AIPATHINFO *pathinfo, NUVEC *path_position, void *unknown, int flags);
    AITRIGGERSETSYS *AITriggerSetSysCreate(VARIPTR *buffer, VARIPTR *end);
    int AITriggerSetSysAddPair(AISYS *system, AITRIGGERSET *set, OBSTACLE *trigger);
    void AITriggerSysAutoSetUp(WORLDINFO *world, AITRIGGERSETSYS *system);
#ifdef __cplusplus
}
#endif

#endif
