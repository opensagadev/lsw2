// from saga-pc src/legoapi/menus/screens/gamestructure.h
#ifndef GAMESTRUCTURE_H
#define GAMESTRUCTURE_H

#include "common.h"

struct WORLDINFO_s;

#ifdef __cplusplus
extern "C" {
#endif
    void ResetCharacterBuffer(int reset);
    void PauseGame(int index);
    void ResumeGame(int resume_sfx);
    int IsSRHacked1(void);
    void ProcessGameIfPaused(void);
    void NoRender(void);
    void UpdateStarField(float elapsed);
    int InitLevVehicle(int character, char *name);
    int FUN_004c2730(void);
    void CompleteLevel(struct WORLDINFO_s *world);
    int IsSRHacked3(void);
    void KillBossCompleteLevel(int character, int lock, float time);
    void KillBossNewLevel(int character, int lock, float time, int level);
    int KillBossPlayCutScene(int character, int lock, float time, char *cutscene);
    int IsSRHacked4(void);
#ifdef __cplusplus
}
#endif

#endif
