/* The tables that the movement, the camera and the character files share. */
#ifndef MOVETABLES_H
#define MOVETABLES_H

#include "nu2api/nucore/nutypes.h"

/* A sock that is not narrow for a part of its length. */
typedef struct NARROWSOCKEXCEPTION {
    i16 level; /* -1 ends the list */
    i16 sock;
    float start;
    float end;
} NARROWSOCKEXCEPTION;

/* Another name for an action, for the "action=" of an animation. */
typedef struct ACTIONALIAS {
    char *name;
    i16 action_id;
} ACTIONALIAS;

extern "C" NARROWSOCKEXCEPTION g_unk0063c138[4];
extern char *g_unk0064cfd0[142]; /* the names of the actions */
extern ACTIONALIAS g_unk0064d208[19];

#endif
