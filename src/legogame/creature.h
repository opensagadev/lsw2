#ifndef CREATURE_H
#define CREATURE_H

#include "legoapi/gameobject.h"
#include "legogame/game_obj.h"
#include "legoapi/world.h"

/* The characters whose icon scenes to load, up to one that is -1. */
typedef struct ICONLIST_s {
    i16 character;
    i16 load;
} ICONLIST;

#ifdef __cplusplus
extern "C" {
#endif
    void LoadIconScenes(ICONLIST *list, int unknown);
    void DeactivateGameObject(GAMEOBJECT *);
    void GrabVictim(GAMEOBJECT *object, GAMEOBJECT *victim);
    void ResetAICreature(GAMEOBJECT *, AISYS *);
    void InitPlayerShadow(GAMEOBJECT *obj);
    int SetPlayerOnSurface(GAMEOBJECT *obj, int mode);
    void ClearAICreatures(void);
    int CompletionCharacter(struct COLLECT_ITEM *item);
    void SnapCreaturePos(GAMEOBJECT *obj, NUVEC *position, int yrot, AIPATHINFO *pathinfo, int on_surface);
    void ResetPlayerMoves(GAMEOBJECT *obj);
    void ResetPlayer(GAMEOBJECT *obj, int move, NUVEC *position, int unknown);
    void ClearPlayerContext(GAMEOBJECT *object, int unknown);
    void ResetPlayerPacket(PLAYERPACKET *packet, CHARACTERDATA *character);
    void ResetPlayerContexts(PLAYERPACKET *player);
    void InitAICreatures(AISYS *aisys);
    void ResetAICreatures(AISYS *aisys);
    GAMEOBJECT *AddCreature(int id, int takeover);
    void InitPlayerAI(GAMEOBJECT *obj);
    void GetTopBot(GAMEOBJECT *obj);
    void GameObjectDimensions(GAMEOBJECT *obj);
    void ResetRumble(RUMBLE_PACKET_RESOURCE *rumble);
    void PortalCreature(GAMEOBJECT *obj, int on, int flag, i16 room);
    void ResetCode(GAMEOBJECT *obj);
    void TerrainPlayer(GAMEOBJECT *obj);
    void KeepOnScreen(GAMEOBJECT *obj);
    void TogglePlayerCharacter(GAMEOBJECT *obj, int direction, int sound);
    extern int g_unk0066a380; /* no creatures are added while it is set */
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
/* The hitpoints a player that left had. */
extern unsigned char g_unk03713108[8];
#endif

#endif
