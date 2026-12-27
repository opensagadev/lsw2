// from saga-pc src/legogame/collection.h
#ifndef COLLECTION_H
#define COLLECTION_H

#include "common.h"

/* What makes a character of the collection available. */
#define COLLECT_ALWAYS 0
#define COLLECT_AREA 2     /* once an area is complete */
#define COLLECT_EPISODES 3 /* once all episodes are complete */
#define COLLECT_MINIKITS 5 /* once all mini kits are built */

typedef struct COLLECT_ITEM {
    i16 id;             /* 0x0 */
    unsigned char kind; /* 0x2, COLLECT_ */
    signed char area;   /* 0x3 */
    unsigned int price; /* 0x4, in the shop */
    unsigned int code;  /* 0x8, the CRC of the code that gives it */
    char *hint;         /* 0xc */
} COLLECT_ITEM;

/* A list of characters and the grid to show it in. */
typedef struct COLLECT {
    COLLECT_ITEM *items;         /* 0x0 */
    unsigned char extra_columns; /* 0x4, with the extra characters */
    unsigned char columns;       /* 0x5 */
    u16 extra_count;             /* 0x6, with the extra characters */
    u16 grid_count;              /* 0x8 */
    u16 count;                   /* 0xa */
} COLLECT;

#ifdef __cplusplus
extern "C" {
#endif
    extern COLLECT MasterCollection;
    extern COLLECT g_unk00641bb0; /* the one that the free play menus show */

    int Collected(int id);
    int CollectIndex(COLLECT *collect, int id);
    COLLECT_ITEM *CollectIDUnlocked(int id);
    int AddToCollection(int id);
    void SetCollectionGrid(COLLECT *collect);
    void RememberPlayerIDs(int force, int id1, int id2);
    void SetCollectionFromGameState(void);
    void CollectAllCharacters(int first, int count);
#ifdef __cplusplus
}
#endif

#endif
