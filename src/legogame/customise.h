// from saga-pc src/legoapi/characters/core/customiser.h
#ifndef CUSTOMISE_H
#define CUSTOMISE_H

#include "legoapi/gameobject.h"

/* CUSTOMISEPIECE.flags */
#define CUSTOM_PIECE_NO_HAT 0x1
#define CUSTOM_PIECE_NOT_DEMO 0x2
#define CUSTOM_PIECE_HELMET 0x4
#define CUSTOM_PIECE_BIG_HEAD 0x8
#define CUSTOM_PIECE_BIG_HAT 0x10
#define CUSTOM_PIECE_100_PERCENT 0x20

#define CUSTOM_CATEGORIES 9
#define CUSTOM_CATEGORY_HAT 0
#define CUSTOM_CATEGORY_HEAD 1
#define CUSTOM_CATEGORY_CAPE 2
#define CUSTOM_CATEGORY_WEAPON 6

/* A piece that a customised character can wear. */
typedef struct CUSTOMISEPIECE {
    char *name;              /* 0x00 */
    i16 character_id;        /* 0x04 */
    i16 part_slots[3];       /* 0x06, its texts in the character's name */
    signed char bonus_group; /* 0x0c, the set four pieces of which make a name */
    signed char blade_colour;
    i16 icon_character_id; /* 0x0e */
    i16 weapon_model;      /* 0x10 */
    unsigned char unknown_12;
    unsigned char flags;         /* 0x13, CUSTOM_PIECE_ */
    unsigned int model_flags;    /* 0x14 */
    unsigned int gameplay_flags; /* 0x18 */
    NUHSPECIAL special;          /* 0x1c */
} CUSTOMISEPIECE;

typedef struct CUSTOMISECATEGORY {
    CUSTOMISEPIECE *pieces;     /* 0x0, ended by a piece without a name */
    char *name;                 /* 0x4, the folder of the files */
    unsigned char uses_special; /* 0x8 */
    signed char material_tag;   /* 0x9 */
    signed char name_points;    /* 0xa */
    unsigned char count;        /* 0xb */
} CUSTOMISECATEGORY;

/* The swing of a part of a character between two angles. */
typedef struct CUSTOMPIECEANIM {
    float duration;    /* 0x00 */
    float elapsed;     /* 0x04 */
    float hold_time;   /* 0x08 */
    u16 start_angle;   /* 0x0c */
    u16 target_angle;  /* 0x0e */
    u16 current_angle; /* 0x10 */
} CUSTOMPIECEANIM;

/* What a customised character has loaded for one category. */
typedef struct CUSTOMACCESSORY {
    NUGSCN *scene;                           /* 0x00 */
    NUHSPECIAL special;                      /* 0x04 */
    int original_texture_id;                 /* 0x10 */
    int texture_id;                          /* 0x14 */
    int material_index;                      /* 0x18 */
    CHARACTER_MODEL_LAYERS *character_model; /* 0x1c */
} CUSTOMACCESSORY;

#ifdef __cplusplus
extern "C" {
#endif
    void FinishWeirdoNames(int which);
    void Customise_InitNames(void);
    void Customise_Init(void);
    void Customise_Reset(void);
    void Customise_Update(void);
    void Customise_SetUpCharacterData(void);
    void Customise_LoadAccessories(APICHARACTERMODELLIST *models);
    void Customise_DrawAccessories(GAMEOBJECT *obj, NUMTX *matrices);
    void Customise_AddPartAccessories(GAMEOBJECT *obj, int animation, int mode, float scale);
    void Customise_DumpAccessories(void);
    void Customiser_GetActiveWeirdoIndex(int *index, int *count);
    void Customise_DrawNames(void);
    void Customise_Draw3D(void);
#ifdef __cplusplus
}
#endif
void Customise_SetNameAndIcon(int index);

#endif
