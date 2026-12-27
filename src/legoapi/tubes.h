// from saga-pc src/legoapi/gizmos/tubes.h
#ifndef TUBES_H
#define TUBES_H

/* A stream of air that lifts characters. */
typedef struct TUBE {
    char name[0x2c];
    unsigned char active; /* 0x2c */
    unsigned char unknown_2d[7];
} TUBE;

#endif
