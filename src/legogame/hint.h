// from saga-pc src/legoapi/menus/core/hint.h
#ifndef HINT_H
#define HINT_H

#include "legoapi/gameobject.h"
#include "legoapi/world.h"

#ifdef __cplusplus
extern "C" {
#endif
    int Hint_CurrentId(void);
    void SetHintComplete(int);
    void SetHint(int id, int ignore_done);
    int Hint_isAvailable(int hint_id);
    int Hint_isCompleteById(int hint_id);
#ifdef __cplusplus
}
#endif

#endif
