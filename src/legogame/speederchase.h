// from saga-pc src/legogame/speederchase.h
#ifndef SPEEDERCHASE_H
#define SPEEDERCHASE_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#define LEVEL_SPEEDERCHASEA 0x8c

#ifdef __cplusplus
void SpeederChaseA_Reset(WORLDINFO *world);
void SpeederChaseA_Update(WORLDINFO *world);
void SpeederChaseA_Panel(WORLDINFO *world);
extern "C" {
#endif
    /* The players all drive forward along the narrow sock. */
    extern int players_going_forward;
    extern int g_unk036f7b04;

    void InitBikeParts(void);
    void DrawMeleeTargets(i16 *targets, unsigned char *defeated, int count);
    int ObjIsTargetSpeeder(GAMEOBJECT *object);
    int SpeedersDroppedBack(void);
    float SpeederChaseATATInOutMul(NUVEC *start, NUVEC *end);
#ifdef __cplusplus
}
#endif

#endif
