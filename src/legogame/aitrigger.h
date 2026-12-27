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

/* An obstacle that opens when the characters of the party use all of its triggers. */
typedef struct AITRIGGERSET_s {
    OBSTACLE *obstacle;    /* 0x000 */
    OBSTACLE *triggers[8]; /* 0x004 */
    AILOCATOR targets[8];  /* 0x024, where to stand for each trigger */
    unsigned char unknown_204[0x210 - 0x204];
    unsigned int active : 1; /* 0x210 */
} AITRIGGERSET;

/* The sets of the level and which of them each player helps with. */
typedef struct AITRIGGERSETSYS_s {
    AITRIGGERSET sets[32];
    signed char assigned_set[8];     /* 0x4280 */
    signed char assigned_trigger[8]; /* 0x4288, -1 for none */
} AITRIGGERSETSYS;

#ifdef __cplusplus
extern "C" {
#endif
    AITRIGGERSET *AITriggerSetCreate(AITRIGGERSETSYS *system, OBSTACLE *obstacle, int check_phase);
    int AITriggerSetSysAddPair(AISYS *system, AITRIGGERSET *set, OBSTACLE *trigger);
#ifdef __cplusplus
}
#endif

#endif
