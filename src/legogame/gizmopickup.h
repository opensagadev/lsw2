// from saga-pc src/legoapi/gizmos/fx/gizmopickups.h
#ifndef GIZMOPICKUP_H
#define GIZMOPICKUP_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#define MAX_PICKUPS 0x100
#define MAX_TEMP_PICKUPS 0x40
#define PICKUP_TYPES 10

#define PICKUP_TYPE_COIN_BLUE 2
#define PICKUP_TYPE_HEALTH 3
#define PICKUP_TYPE_MINIKIT 4
#define PICKUP_TYPE_RED_BRICK 5
#define PICKUP_TYPE_COIN_PURPLE 6
#define PICKUP_TYPE_TORPEDO 7
#define PICKUP_TYPE_CHARACTER 9

#define PICKUP_FLOAT 0x1 /* it hangs in the air */
#define PICKUP_TIMED 0x2 /* it vanishes when life is over */
#define PICKUP_SHOWN 0x4 /* cleared while it blinks */
#define PICKUP_SPIN 0x8  /* it turns */
#define PICKUP_BOB 0x10  /* it goes up and down when it also hangs in the air */

/* What a kind of pickup looks like and is worth. */
typedef struct pickuptype_s {
    char name[0x10];      /* 0x00 */
    float height;         /* 0x10 */
    float radius;         /* 0x14 */
    float collide_scale;  /* 0x18 */
    int score;            /* 0x1c */
    i16 i_obj;            /* 0x20, the first of its objects, -1 for none */
    unsigned char flags;  /* 0x22: 1 needs LevPickup, 0x20 with debris */
    NUHSPECIAL *special;  /* 0x24 */
    float diameter;       /* 0x28 */
    float half_height;    /* 0x2c */
    float collide_radius; /* 0x30 */
} PICKUPTYPE;

/* A coin, heart, minikit piece... that lies in the level. */
typedef struct pickup_s {
    NUVEC position;           /* 0x00 */
    struct pickup_s *below;   /* 0x0c, the next one of a stack */
    struct pickup_s *above;   /* 0x10 */
    float floor;              /* 0x14 */
    float start_y;            /* 0x18 */
    float life;               /* 0x1c */
    float wait;               /* 0x20, till it appears */
    u16 y_rotation;           /* 0x24 */
    u16 shadow_x;             /* 0x26 */
    u16 shadow_z;             /* 0x28 */
    i16 id;                   /* 0x2a, -1 for none */
    unsigned char variation;  /* 0x2c */
    unsigned char flags;      /* 0x2d */
    unsigned char active;     /* 0x2e */
    unsigned char unknown_2f; /* 0x2f */
    unsigned char on_screen;  /* 0x30 */
    unsigned char unknown_31; /* 0x31 */
    signed char type;         /* 0x32, in pickuptable */
    signed char room;         /* 0x33 */
} PICKUP;

/* The coins of a player. */
typedef struct player_coin_packet_s {
    unsigned int coins; /* 0x00 */
    float scale;        /* 0x04 */
    i16 i_obj;          /* 0x08, the coin that is drawn at the counter */
} PLAYER_COIN_PACKET;

#ifdef __cplusplus
void PartUpdate_Heart(struct PART_s *part);

extern "C" {
#endif
    extern float TorpedoGrabRange2;
    extern float AREATORPEDOSCALE;
    extern PICKUPTYPE pickuptable[PICKUP_TYPES];
    extern unsigned char CoinTab[4];
    extern float COINMSGTIME;
    extern float AreaPickupGravity;
    extern float AreaPickupScale;
    extern float AddCoinDelay[2];

    void PartStop_Flickerer(struct PART_s *part);
    int PartDraw_Flickerer(struct PART_s *part);
    void PartImpact_Brick(struct PART_s *part);
    void SetupTypePointers(WORLDINFO *world);
    void ResetAllPickupShadows(WORLDINFO *world, int stacks);
    void SetPickupInfo(WORLDINFO *world, int type);
    void ResetMinikitPickupIDs(WORLDINFO *world);
    void ResetPickups(WORLDINFO *world);
    int TotalLevelCoinTally(WORLDINFO *world, int *pickups, int *forces, int *blowups);
    void StoreProgressPickups(WORLDINFO *world);
    void LoadPickupFile(WORLDINFO *world);
    void AddPickupEffects(PICKUP *pickup, GAMEOBJECT *object, int score);
    PICKUP *PickupCollision(GAMEOBJECT *object, PICKUP *pickups, float radius, int count, int check_id);
    void PickupRedBrick(NUVEC *position);
    PICKUP *PickupInBox(int type, NUVEC *minimum, NUVEC *maximum);
    void ResetCoinPacket(PLAYER_COIN_PACKET *packet);
    void UpdateCoinPacket(PLAYER_COIN_PACKET *packet, int active);
    void PickupHitPoint(GAMEOBJECT *object, NUVEC *position);
    void MiniKitDetector(NUVEC *position);
    void SetCoinVariations(PICKUP *pickups, int count);
    void NewPickupDebris(int id);
    int ReleaseHearts(void);
    void SetAreaPickupInfo(int area);
    void SetCoinType(int i_obj, PICKUP *pickup);
    int GetRandomCoinType(void);
    int IsACoinType(int type);
    int LoseCoins(GAMEOBJECT *object, int cause);
    void AddPickups(int coins, int hearts, int torpedoes, NUVEC *position, NUVEC *momentum, float speed, int player, float scale,
                    float height, GAMEOBJECT *owner, int random, int direct);
    int PickupCollide(GAMEOBJECT *object);
    void UpdatePickups(WORLDINFO *world, PICKUP *pickups, int count);
    void DrawPickups(WORLDINFO *world, PICKUP *pickups, int count);
    void AddMiscPickups(NUVEC *position, int player, int coins, int torpedoes);
#ifdef __cplusplus
}
#endif

#endif
