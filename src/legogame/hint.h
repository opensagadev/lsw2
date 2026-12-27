// from saga-pc src/legoapi/menus/core/hint.h
#ifndef HINT_H
#define HINT_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

/* A hint that the game shows: its text is TTab[id]. */
typedef struct HINT {
    i16 id;              /* 0x0 */
    unsigned char flags; /* 0x2, 1: the hint is shown one time only */
    char unknown_3;
    int price;          /* 0x4, the coins that the hint asks for */
    float duration;     /* 0x8 */
    float repeat_delay; /* 0xc */
    float wait;         /* 0x10 */
} HINT;

extern HINT HintData[64];

#ifdef __cplusplus
extern "C" {
#endif
    extern HINT *Hint;
    extern float HintTime;
    extern float HintAlpha;
    extern HINT *NewGoldBrickHint[3];
    extern float STATUSHINTY;
    HINT *FindHint(int id);
    void ClearHintsAndDoneFlags(void);
    int CurrentHintId(void);
    float CurrentHintAlpha(void);
    void ResetHints(void);
    int HintAvailable(int id);
    int HintComplete(int id);
    void SetHintComplete(int id);
    void SetHint(int id, int force);
    void CancelHint(void);
    void ExpandHintMessage(char *input, char *output);
    void SpeederChase_DrawMeleeTargets(i16 *targets, unsigned char *defeated, int count);
    void DrawHint(int max_lines);
    int ExpandButtonString(char *name, char *output);
#ifdef __cplusplus
}
#endif

#endif
