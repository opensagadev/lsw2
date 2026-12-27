// from saga-pc src/legoapi/world/levels/levels.h
#ifndef LEGOGAME_LEVELS_H
#define LEGOGAME_LEVELS_H

#include "legoapi/areas.h"
#include "legoapi/gameobject.h"
#include "legoapi/gizforce.h"
#include "legoapi/obstacles.h"
#include "legoapi/world.h"

extern "C" {
#include "nu2api/nu3d/nuspecial.h"
}

/* A chain of obstacles that counts as one goal of a room, with the message count on it. */
typedef struct LEVCHAINCOUNTER {
    unsigned char chain;
    unsigned char phase;    /* it is done from this phase on */
    unsigned char obstacle; /* index in LevGizObst of the one the count appears at */
    unsigned char done;
} LEVCHAINCOUNTER;

/* A character that comes with a chain of obstacles. */
typedef struct LEVCHAINCHAR {
    char name[0x1f];
    signed char chain;
} LEVCHAINCHAR;

/* A vehicle of the level that characters stand on: a special object with the platform of its terrain. */
typedef struct LEVVEHICLE {
    NUHSPECIAL special;
    i16 character;
    i16 platform;
    GAMEOBJECT *object;
} LEVVEHICLE;

/* What the functions of the current level keep: every level uses them for its own things. */
extern "C" {
    extern OBSTACLE *LevGizObst[16];
    extern AIMESSAGE *LevAIMessage[8];
    extern GAMEOBJECT *LevGameObject[8];
    extern GIZFORCE *LevForceObj[32];
    extern NUHSPECIAL LevHSpecial[88];
    extern float LevTime[4];
    extern unsigned char LevLock[8];
    extern unsigned char LevPickup[128];
    extern int LevChainCounterCount;
    extern LEVCHAINCOUNTER LevChainCounter[4];
    extern unsigned char LevChainCounterDone;
    extern int LevChainCharCount;
    extern LEVCHAINCHAR LevChainChar[3];
    extern int LevVehicleCount;
    extern LEVVEHICLE LevVehicle[];

    int FindLevel(char *name, int area);
    int FindStatusLevel(AREA_DATA *area);
    void GoToNewLevel(int level);
    void SetLevPickupFlag(int index);
    void FinishObstCompleteLevel(int first, int count, int lock, float time);
    void FinishObstPlayCutScene(int first, int count, int lock, float time, char *cutscene);
    int KillBoss(int character, int lock, float time);
    void InitLevChainChar(int chain, char *name);
    void ResetUpdateLevChainChars(void);
    int UpdateLevChainChar(int chain);
    GAMEOBJECT *PlatIDBelongsToLevVehicle(int platform);
    void ResetLevVehicleHSpecials(void);
    void UpdateLevVehicleHSpecials(void);
}

void GenericForceFieldSfxUpdate(NUHSPECIAL *special, unsigned char *off);
int LevObstFinished(int first, int count, int unknown);

#endif
