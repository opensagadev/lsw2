// from saga-pc src/legoapi/render/core/gameliball.h
#ifndef FX_H
#define FX_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#ifdef __cplusplus
extern "C" {
#endif
    extern struct TERRAIN_SET *CurrentTerrain;
    int AddGameDebrisMom(APIDEBRISSYS *, int, NUVEC *, int, NUVEC *);
    extern struct APIDEBRISSYS *perm_debrissys;
    void AddPartDebris(struct partdebrissys_s *system, int type, NUVEC *position);
    int FindGameDebris(APIDEBRISSYS *, char *);
    int ParticlesPerFrame(float, float);
#ifdef __cplusplus
}
#endif

#endif
