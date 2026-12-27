// from saga-pc src/legoapi/menus/screens/gamemessages.h
#pragma once

#include "common.h"

#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/nuvec.h"

#define GAMEMESSAGE_COUNT 128

#define GAMEMSG_WORLD_POSITION 0x1 /* the position is in the world, not on the screen */
#define GAMEMSG_FOLLOW 0x2         /* the position on the screen is found again each frame */
#define GAMEMSG_WORLD_SCALE 0x4    /* the scale is a size in the world */
#define GAMEMSG_DRAW_MOVE 0x8      /* it flies over the screen to its target */
#define GAMEMSG_MOVE 0x10          /* it flies to its target */
#define GAMEMSG_DRAW_SCALE 0x20
#define GAMEMSG_SCALE 0x40
#define GAMEMSG_ONE_FRAME 0x80
#define GAMEMSG_EASE_IN 0x100
#define GAMEMSG_EASE_OUT 0x200
#define GAMEMSG_ARC 0x400
#define GAMEMSG_DIP 0x800
#define GAMEMSG_KEEP 0x1000         /* a new message cannot take its place */
#define GAMEMSG_TEXT_POINTER 0x2000 /* the text is not copied */
#define GAMEMSG_FADE 0x4000
#define GAMEMSG_OBJECT_ALPHA 0x8000

/* Something that flies over the screen: a score, or an object like a minikit piece on its way to the counter. */
typedef struct GAMEMESSAGE_s {
    char *text;            /* 0x00 */
    char text_buffer[48];  /* 0x04 */
    NUVEC from;            /* 0x34 */
    NUVEC to;              /* 0x40 */
    NUVEC position;        /* 0x4c */
    NUVEC screen_position; /* 0x58 */
    float from_scale;      /* 0x64 */
    float to_scale;        /* 0x68 */
    float scale;           /* 0x6c */
    float screen_scale;    /* 0x70 */
    float elapsed;         /* 0x74 */
    float duration;        /* 0x78 */
    float panel_xadjust;   /* 0x7c */
    float panel_zadjust;   /* 0x80 */
    float unknown_84;      /* 0x84 */
    float delay;           /* 0x88 */
    unsigned int flags;    /* 0x8c */
    u16 x_rotation;        /* 0x90 */
    u16 y_rotation;        /* 0x92 */
    u16 z_rotation;        /* 0x94 */
    u16 score;             /* 0x96 */
    i16 i_obj;             /* 0x98, in the level's objects, -1 for a text */
    unsigned char red;     /* 0x9a */
    unsigned char green;   /* 0x9b */
    unsigned char blue;    /* 0x9c */
    char active;           /* 0x9d */
    char on_screen;        /* 0x9e, the position on the screen is known */
    char finished;         /* 0x9f */
    char behind_camera;    /* 0xa0 */
    unsigned char align;   /* 0xa1 */
    unsigned char alpha;   /* 0xa2 */
    signed char i_player;  /* 0xa3 */
    signed char id;        /* 0xa4, how it is drawn */
    unsigned char unknown_a5[3];
    void (*Update)(struct GAMEMESSAGE_s *message); /* 0xa8 */
    void (*End)(struct GAMEMESSAGE_s *message);    /* 0xac */
} GAMEMESSAGE;

typedef char check_GAMEMESSAGE_size[sizeof(GAMEMESSAGE) == 0xb0 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif
    extern GAMEMESSAGE GameMessage[GAMEMESSAGE_COUNT];
    extern int gamemsg_i_obj;
    extern void (*gamemsg_Update)(GAMEMESSAGE *message);
    extern void (*gamemsg_End)(GAMEMESSAGE *message);
    extern int gamemsg_id;
    extern float gamemsg_panel_xadjust;
    extern float gamemsg_panel_zadjust;

    extern int gamemsg_i_player;
    extern int gamemsg_score;
    extern int gamemsg_align;
    extern float gamemsg_delay;

    GAMEMESSAGE *AddGameMessage(char *text, NUVEC *from, float from_scale, NUVEC *to, float to_scale, unsigned char r, unsigned char g,
                                unsigned char b, int flags, float duration);
    void ResetGameMessages(void);
    void UpdateGameMessages(void);
    void TransformGameMessages(void);
    void DrawGameMessages(void);
    int FindGameMsgsWithID(int id, int remove);
    void AddGameMsgCount(NUVEC *position, int count, int total, unsigned char r, unsigned char g, unsigned char b);
    void AddFancyMessage(char *text, float x, float y, float scale, float duration, int fanfare, int white);
    int DrawPanel3DObject(float x, float y, float z, float x_scale, float y_scale, float z_scale, u16 x_rotation, u16 y_rotation,
                          u16 z_rotation, NUHSPECIAL *special, int order, float alpha);
    int DrawPanel3DObjectNoAlpha(float x, float y, float z, float x_scale, float y_scale, float z_scale, u16 x_rotation, u16 y_rotation,
                                 u16 z_rotation, NUHSPECIAL *special, int order);
    int DrawPanel3DObjectMtxNoAlpha(NUHSPECIAL *special, NUMTX *matrix);
    void IncreaseScore(unsigned int *total, i64 amount, int cheats);
#ifdef __cplusplus
}
#endif
