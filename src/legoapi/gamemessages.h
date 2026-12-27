// from saga-pc src/legoapi/menus/screens/gamemessages.h
#pragma once

#include "common.h"

/* Something that flies over the screen: a score, or an object like a minikit piece on its way to the counter. */
typedef struct GAMEMESSAGE_s {
    unsigned char unknown_00[0x90];
    u16 x_rotation; /* 0x90 */
    u16 y_rotation; /* 0x92 */
    unsigned char unknown_94[0x1c];
} GAMEMESSAGE;

typedef char check_GAMEMESSAGE_size[sizeof(GAMEMESSAGE) == 0xb0 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    struct nuvec_s;
    extern int gamemsg_i_obj;
    extern void (*gamemsg_Update)(GAMEMESSAGE *message);

    void AddGameMessage(int points, struct nuvec_s *from, float from_scale, struct nuvec_s *to, float to_scale, int a6, int a7, int a8,
                        int flags, float duration);
    void ResetGameMessages(void);
#ifdef __cplusplus
}
#endif
