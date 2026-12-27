// from saga-pc src/legogame/speederchase.h
#ifndef SPEEDERCHASE_H
#define SPEEDERCHASE_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#define LEVEL_SPEEDERCHASEA 0x8c

struct AISYS_s;
struct AISCRIPTPROCESS_s;
struct AIPACKET_s;

/* How a speeder that is chased keeps its distance. */
typedef struct SPEEDERCHASEVALUES_s {
    float distance;     /* 0x00, how far in front of the player it wants to be */
    float ahead_range;  /* 0x04 */
    float ahead_speed;  /* 0x08 */
    float ahead_seek;   /* 0x0c */
    float behind_range; /* 0x10 */
    float behind_speed; /* 0x14 */
    float behind_seek;  /* 0x18 */
} SPEEDERCHASEVALUES;

#ifdef __cplusplus
void SpeederChaseA_Init(WORLDINFO *world);
int Action_SpeederBeingChased2(AISYS_s *system, AISCRIPTPROCESS_s *processor, AIPACKET_s *packet, char **params, int param_count,
                               int first_time, float elapsed);
int Action_SpeederBeingChased(AISYS_s *system, AISCRIPTPROCESS_s *processor, AIPACKET_s *packet, char **params, int param_count,
                              int first_time, float elapsed);
void SpeederChaseA_Reset(WORLDINFO *world);
void SpeederChaseA_Update(WORLDINFO *world);
void SpeederChaseA_Panel(WORLDINFO *world);
extern "C" {
#endif
    /* The players all drive forward along the narrow sock. */
    extern int players_going_forward;
    extern int set_speedermode;
    extern int speeder_hitpoints_lost;

    void InitBikeParts(void);
    int ObjIsTargetSpeeder(GAMEOBJECT *object);
    int SpeedersDroppedBack(void);
    float SpeederChaseATATInOutMul(NUVEC *start, NUVEC *end);
#ifdef __cplusplus
}
#endif

#endif
