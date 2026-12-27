// from saga-pc src/legoapi/items/objects/game_obj.h
#ifndef GAME_OBJ_H
#define GAME_OBJ_H

#include "legoapi/gameobject.h"
#include "legoapi/parts.h"

#ifdef __cplusplus
extern "C" {
#endif
    void ClearGameObjects(void);
    void UpdateGameObjects(void);
    void CountGameObjects(void);
    GAMEOBJECT *AddGameObject(void);
    void RemoveGameObject(GAMEOBJECT *object);
    void ScaleGameObject(GAMEOBJECT *object);
    void SetToLastSafePos(GAMEOBJECT *object);
    int NoLayerKill(GAMEOBJECT *object);
    void UpdateLastSafePosition(GAMEOBJECT *object);
    void LightGameObject(GAMEOBJECT *object);
    void CollideGameObjects(void);
    void GameObjectRotation(GAMEOBJECT *object, int mode);
    void GameObjectOrigin(GAMEOBJECT *object);
    void KillRumble(GAMEOBJECT *object);
    void TakeHitRumble(GAMEOBJECT *object, float strength);
    void PlayerTakeHit(GAMEOBJECT *object);
    int DeactivatePlayer(GAMEOBJECT *object, float duration, GAMEOBJECT *source);
    void ActivatePlayer(GAMEOBJECT *object);
    GAMEOBJECT *FindGameObject(int id, unsigned int flags, int alive, int character, int no_platform);
    GAMEOBJECT *FindNearestGameObject(NUVEC *position, GAMEOBJECT *exclude, unsigned int required_flags, float radius, float extra_radius,
                                      int animation, int character_id, int player_index, float *distance_squared, int horizontal_only,
                                      int (*filter)(GAMEOBJECT *));
    int GameObjectNearFloor(GAMEOBJECT *object, float *distance);
    void GameObjectToCameraDistances(void);
    unsigned int AdjustLayerBits(unsigned int mask, GAMEOBJECT *object);
    void GameObjectToCameraCode(GAMEOBJECT *object);
    void KillParts_TIEFIGHTER(ADDPART *params, int index, int variant, GAMEOBJECT *object, int mode, u16 y_rotation, u16 x_rotation,
                              NUVEC *velocity);
    void InitBikeParts(void);
    void KillParts_ATAT(ADDPART *params, int unused, int variant, GAMEOBJECT *object);
    void LoseHelmet(GAMEOBJECT *object, int swapping, int silent);
    void ObjHitShield(GAMEOBJECT *attacker, GAMEOBJECT *target, int damage);
    GAMEOBJECT *TargetGameObject(GAMEOBJECT *object, NUVEC *position, NUVEC *direction, float radius, float range_squared,
                                 unsigned int model_mask, int directional, int require_drawn, int bolt_id);
    void ClearLastSafeTakeOver(GAMEOBJECT *object);
    int KillPlayer(GAMEOBJECT *object, int reason, int ignore_protection, int unused);
    void KillParts_SpeederBike(ADDPART *params, int unused1, int unused2, GAMEOBJECT *object);
    void InstantKillParts(GAMEOBJECT *object, int mode, float vertical_scale);
    /* The sort of attacker: 2 a computer player, 4 a player, 8 a baddie, 0x10 a goodie, 0x20 neither. */
    unsigned char ObjHitObj_Flags(GAMEOBJECT *object);
    /* damage -1 kills. Gives 1 for a hit, 2 when the target died. */
    int ObjHitObj(GAMEOBJECT *attacker, GAMEOBJECT *target, int damage, unsigned char flags);
    void DamageGameObject(GAMEOBJECT *attacker, GAMEOBJECT *target, int kind);
    void SpawnCreatureFromCrate(GAMEOBJECT *object, float height, float delay);
    int CannotKill(GAMEOBJECT *object);
    GAMEOBJECT *GetRealObj(GAMEOBJECT *object);
    int UnderPlayerControl(GAMEOBJECT *object);
#ifdef __cplusplus
}
#endif

#endif
