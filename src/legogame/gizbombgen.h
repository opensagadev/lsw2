#ifndef GIZBOMBGEN_H
#define GIZBOMBGEN_H

#include "legoapi/gameobject.h"
#include "legoapi/obstacles.h"
#include "legoapi/world.h"

#define MAX_BOMB_GENERATORS 4

/* Gives a new bomb to drag along whenever the last one is gone. */
typedef struct BOMBGENERATOR_s {
    NUHSPECIAL special;   /* 0x00, where the bomb starts */
    OBSTACLE *obstacle;   /* 0x0c, the machine that brings it out */
    GAMEOBJECT *bomb;     /* 0x10 */
    unsigned char active; /* 0x14 */
} BOMBGENERATOR;

typedef struct BOMBGENERATORSYS_s {
    BOMBGENERATOR generators[MAX_BOMB_GENERATORS]; /* 0x00 */
    int count;                                     /* 0x60 */
} BOMBGENERATORSYS;

typedef char check_BOMBGENERATORSYS_size[sizeof(BOMBGENERATORSYS) == 0x64 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    BOMBGENERATORSYS *CreateBombGeneratorSys(VARIPTR *buffer, VARIPTR *buffer_end, NUGSCN *scene);
    BOMBGENERATOR *CreateBombGenerator(WORLDINFO *world, char *special_name, char *obstacle_name);
    void ResetBombGenerators(BOMBGENERATORSYS *system);
    void UpdateBombGeneratorSys(BOMBGENERATORSYS *system, float elapsed);
    BOMBGENERATOR *FindBombGenerator(BOMBGENERATORSYS *system, char *name, int chain);
#ifdef __cplusplus
}
#endif

#endif
