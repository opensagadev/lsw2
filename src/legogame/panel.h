// from saga-pc src/legogame/panel.cpp
#ifndef PANEL_H
#define PANEL_H

#include "legoapi/gameobject.h"

#ifdef __cplusplus
extern "C" {
#endif
    extern float ICONX;
    extern float BOSSICONSIZE;
    extern float MELEEICONDX;
    extern float PANEL3DMULX;
    extern float PANEL3DMULY;
    extern float STATSPOSY;
    extern float PANEL_COINX;
    extern float PANEL_COINY;
    extern float PANEL_COINSCALE;
    extern float REDBRICKPOSX;
    extern float REDBRICKPOSY;
    extern float COINTOTAL_COINSIZE;
    extern float cointotal_x[2];
    extern int cointotal_i_obj[2];
    extern float CoinTotalScale;
    extern float cointotaltime;
    extern float BuildUpScale;
    extern int BuildUpDone;
    extern int BuildUpTotal;
    extern float builduptime;
    extern float DrawBuildUpTime;
    extern float MiniKitScale;
    extern float DrawMiniKitTime;
    extern float minikittime;
    extern float miniscaletime;
    extern float RedBrickScale;
    extern float DrawRedBrickTime;
    extern float redbrickslidetime;
    extern float goldbricktime;
    extern float statstime;
    extern int drawn_minipieces;
    extern int drawplayericon_find;
    extern int drawplayericon_i_panel;
    extern int drawhitpoints_2rows;

    void UpdateStats(void);
    void CoinTotal_Draw(unsigned int total, float y, float scale, int remember_x, float phase, int r, int g, int b);
    void DrawSuperStoryTime(float y, float time, float target, int target_above, int hours);
    void DrawBuildUpBar(float x, float y, int count, int total, float scale, float scale2);
    void DrawBonusScore(float y, int active0, int active1, float alpha);
    void DrawPlayerHud(int paused);
    void ResetPanelPositions(void);
    void DrawPlayerIcon(int model, float x, float y, float z, float scale, int frame, float alpha, float frame_alpha, int draw_model);
    void DrawPlayerIconPrompts(int active0, int select0, float alpha0, int other0, int back0, int alternate0, int active1, int select1,
                               float alpha1, int other1, int back1, int alternate1);
    void DrawBossHitPoints(GAMEOBJECT *object);
    void DrawMeleeTargetsRows(i16 *models, int unused, float *alphas, int count);
    void DrawMeleeTargetsNumber(i16 *models, char *counts, int number, char reset);
    void InitPanel(int mode);
    void DrawPanel(void);
#ifdef __cplusplus
}
#endif

#endif
