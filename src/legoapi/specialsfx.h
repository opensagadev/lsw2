// from saga-pc src/legoapi/render/core/gameliball.h
#ifndef SPECIALSFX_H
#define SPECIALSFX_H

#include "legoapi/world.h"
#include "nu2api/nu3d/nugscn.h"

#define MAX_SPECIAL_SFX 192

/* SPECIAL_RESOURCE_EVENT.flags: when UpdateSpecialSfx plays the event's sound. */
#define SPECIALSFX_EVENT_LOOPING 0x2  /* the sound loops (IsSfxLooping, set at load) */
#define SPECIALSFX_EVENT_FORWARD 0x4  /* played when the animation passes the frame forwards */
#define SPECIALSFX_EVENT_BACKWARD 0x8 /* played when it passes the frame backwards */

/* A special of the level that makes sounds. */
typedef struct SPECIAL_RESOURCE_ENTRY {
    unsigned char type : 4; /* 0x00, 1: an object that can be blown up */
    unsigned char type_pad : 4;
    unsigned char unknown_01;
    signed char event_count;               /* 0x02 */
    signed char animation_playing;         /* 0x03 */
    NUHSPECIAL special;                    /* 0x04 */
    struct SPECIAL_RESOURCE_EVENT *events; /* 0x10 */
} SPECIAL_RESOURCE_ENTRY;

#ifdef __cplusplus
extern "C" {
#endif

    int InitSpecialSfx(WORLDINFO *world);
    void SetupBlowupSfx(WORLDINFO *world, SPECIAL_RESOURCE_ENTRY *entry);
    int SpecialSfxLoad(char *path, WORLDINFO *world);
    void UpdateSpecialSfx(WORLDINFO *world);
    void LoadSpecialSfxFile(WORLDINFO *world);

#ifdef __cplusplus
}
#endif

#endif
