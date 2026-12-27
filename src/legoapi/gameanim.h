#ifndef GAMEANIM_H
#define GAMEANIM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nucore/nulist.h"

    typedef struct GAMEANIMOBJ_s {
        NUHSPECIAL special;
        NUINSTANIM *instanim;
        struct nuanimdata_s *anim;
        float end_frame;
        void *data;
    } GAMEANIMOBJ;

    typedef struct GAMEANIMSET_s {
        NULISTLNK link;
        float end_frame;
        u16 data_size;
        u8 max_objects;
        u8 num_objects;
        u8 num_animated;
        u16 playing : 1;
        u16 finished : 1;
        GAMEANIMOBJ *objects;
        void *data;
    } GAMEANIMSET;

    typedef struct GAMEANIMSYS_s {
        NULISTHDR sets;
    } GAMEANIMSYS;

    GAMEANIMSET *GameAnimSet_Create(GAMEANIMSYS *sys, VARIPTR *buf, VARIPTR *end, int data_size, int max_objects);
    int GameAnimSet_AddSpecialByName(GAMEANIMSET *set, NUGSCN *scene, char *name);
    int GameAnimSet_AddSpecial(GAMEANIMSET *set, NUHSPECIAL *special);
    void GameAnimSet_SetTFactor(GAMEANIMSET *set, float tfactor);
    void GameAnimSet_ScaleFParam1(GAMEANIMSET *set, float scale);
    int GameAnimSet_IsAnimationFinished(GAMEANIMSET *set, int all);
    int GameAnimSet_IsAnimationReset(GAMEANIMSET *set);
    int GameAnimSet_Reset(GAMEANIMSET *set);
    int GameAnimSet_Play(GAMEANIMSET *set);
    int GameAnimSet_Stop(GAMEANIMSET *set);
    int GameAnimSet_SetRepeating(GAMEANIMSET *set, int repeating);
    int GameAnimSet_JumpToEnd(GAMEANIMSET *set);
    int GameAnimSet_JumpToStart(GAMEANIMSET *set);
    void GameAnimSet_JumpToAnimPos(GAMEANIMSET *set, float pos);
    int GameAnimSet_Playing(GAMEANIMSET *set);
    int GameAnimSet_GetState(GAMEANIMSET *set);
    float GameAnimSet_GetCurrentFrame(GAMEANIMSET *set, int index);
    float GameAnimSet_GetAnimPos(GAMEANIMSET *set, int index);
    void GameAnimSet_SetAnimPos(GAMEANIMSET *set, int index, float pos);
    int GameAnimSet_GetVisibility(GAMEANIMSET *set);
    void GameAnimSys_Update(GAMEANIMSYS *sys);

#ifdef __cplusplus
}

void EvalAnim(NUHSPECIAL *special, NUINSTANIM *anim, float frame, NUMTX *matrix);
void GameAnimSet_EvalAnim(GAMEANIMSET *set);
#endif

#endif
