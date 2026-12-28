#ifndef OLDGAME_H
#define OLDGAME_H

/* What the first game saved of an area. */
typedef struct {
    unsigned char unknown_0;
    unsigned char unknown_1;
    unsigned char unknown_2;
    unsigned char unknown_3;
    unsigned char unknown_4;
    unsigned char unknown_5;
    unsigned char unknown_6;
    unsigned char unknown_7;
} OLDAREASAVE;

/* One byte of it. Not a plain array of char: StartUpSequence keeps its six of them where the compiler puts variables that hold no
   text buffer. */
typedef struct {
    unsigned char value;
} OLDSAVEBYTE;

/* What the first game saved. */
typedef struct OLDGAMESAVE {
    unsigned char missing; /* 0x000 */
    OLDSAVEBYTE unknown_001[0x113 - 0x1];
    OLDAREASAVE characters[22]; /* 0x113 */
    OLDSAVEBYTE unknown_1c3[0x1d8 - 0x1c3];
    unsigned int purchased[5]; /* 0x1d8 */
    OLDSAVEBYTE unknown_1ec[0x210 - 0x1ec];
} OLDGAMESAVE;

#endif
