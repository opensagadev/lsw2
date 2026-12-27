// from saga-pc src/legoapi/lib/hub.h
#pragma once

#ifdef __cplusplus
extern "C" {
#endif
    extern float ICONX;
    extern float ICONSIZE;
    extern float DROPINALPHA;
    extern int COMPLETIONPOINTS;
    extern unsigned char LevLock[4];
    extern float LevTime[4];
    extern float DrawCoinTotalTime;
    extern int map_forceshopsave;

    void Map_InitSelectMode(void);
    void Map_UpdateSelectMode(void);
    void Map_DrawSelectMode(void);
    void Map_InitBonusMode(void);
    void Map_InitFreePlaySelect(int area, int first_model, int second_model);
    void Map_DrawAreaStats(float alpha, int area_index, int mode);
    void Map_UpdateBonusMode(void);
    void Map_DrawBonusMode(void);
    void Map_UpdateFreePlaySelect(void);
    void Map_DrawFreePlaySelect(void);
    void Map_UpdateKit(void);
    void Map_ClearStats(void);
    void Map_DrawImportantBrick(int special, float x, float y, float alpha, int a5, int a6);
    int TriggerAutoSave(void);
    void DrawPlayerIcon(int model, float x, float y, float z, float scale, int special, float alpha, float icon_alpha, int draw_model);
    void DrawPlayerIconPrompts(int player1, int text1, float alpha1, int a4, int back1, int a6, int player2, int text2, float alpha2,
                               int a10, int back2, int a12);
#ifdef __cplusplus
}
#endif
