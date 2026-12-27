// from saga-pc src/legoapi/characters/motion/action_info.h
#ifndef MOVE_H
#define MOVE_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#ifdef __cplusplus
extern "C" {
#endif
    void MovePlayer_VEHICLEDIRECTIONAL(GAMEOBJECT *object);
    void MovePlayer_ROLLING(GAMEOBJECT *object);
    void MovePlayer_DIRECTIONAL(GAMEOBJECT *object);
    int ZapTarget(GAMEOBJECT *object);
    void EatVictim(GAMEOBJECT *object);
    void ReleaseEat(GAMEOBJECT *);
    int ReleaseSpecialAttack(GAMEOBJECT *object);
    void FindSlamOrigin(GAMEOBJECT *object, NUVEC *origin, NUVEC *end);
    void ReleasePush(GAMEOBJECT *object);
    void ReleaseBuildIt(GAMEOBJECT *object, int finished);
    void ReleaseForce(GAMEOBJECT *object, int unknown);
    void GetTakeOverPos(GAMEOBJECT *object, NUVEC *position);
    void TakeOverGameObject(GAMEOBJECT *rider, GAMEOBJECT *vehicle, int blend_camera, int immediate);
    void Move_CANNON(GAMEOBJECT *object);
    int NewBlockAction(GAMEOBJECT *object);
    void ReleaseTakeOver(GAMEOBJECT *object);
    void StartDropOut(GAMEOBJECT *object);
    void StartFlatten(GAMEOBJECT *object, GAMEOBJECT *victim);
    float GetVehicleHoverHeight(GAMEOBJECT *object, float *offset);
    void SetProtocolDroidDeactivatedAction(GAMEOBJECT *object);
    void SetHeadTarget(GAMEOBJECT *object, NUVEC *target, int priority, float time, float minimum_delay, float maximum_delay);
    void SetObjAsHeadTarget(GAMEOBJECT *object, GAMEOBJECT *target, int priority, float time, float minimum_delay, float maximum_delay);
    int UnderWater(GAMEOBJECT *object);
    int IntersectWater(GAMEOBJECT *object);
    void BigJumpCode(GAMEOBJECT *object);
    void FUN_0049c400(GAMEOBJECT *object);
    void TagCheck(GAMEOBJECT *object);
    void ApplyGravity(GAMEOBJECT *object, float *gravity, float hover_height, float seek_rate, float *ground_height);
    void TakeOverCode(GAMEOBJECT *object, int pressed);
#ifdef __cplusplus
}
void Move_SPEEDERBIKE(GAMEOBJECT *object);
void Move_FIGHTER(GAMEOBJECT *object);
void BobaRocket_Deflect(struct PART_s *part);
#endif

#endif
