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
#ifdef __cplusplus
}
void BobaRocket_Deflect(struct PART_s *part);
#endif

#endif
