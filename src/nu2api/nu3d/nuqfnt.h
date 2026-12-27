#ifndef NUQFNT_H
#define NUQFNT_H

#include "nu2api/nu3d/nugscn.h"
#include "nu2api/nucore/nustring.h"

typedef void NUQFNT;

typedef enum {
    NUQFNT_CSMODE_UNINITIALISED = 0,
    NUQFNT_CSMODE_PS2 = 1,
    NUQFNT_CSMODE_PIXEL = 2,
    NUQFNT_CSMODE_NORMALISED = 3,
    NUQFNT_CSMODE_ABSOLUTE = 4,
    NUQFNT_CSMODE_CNT = 5
} NUQFNT_CSMODE;

typedef int NUQFNT_PRINTMODE;

typedef struct vuchar_s {
    float u;
    float v;
    float w;
} VUCHAR;

typedef struct nufntchar_s {
    float x1;
    float y1;
    float x2;
    float y2;
    unsigned char w;
    unsigned char h;
} NUFNTCHAR;

typedef struct nufnt_s {
    struct nufnt_s *next;
    struct nufnt_s *last;
    float h;
    i16 hi;
    char version;
    char nualloced;
    float b;
    i16 bi;
    i16 icgap;
    NUMTL *mtl;
    int nchars;
    unsigned char chrix[256];
    NUFNTCHAR chars[1];
} NUFNT;

typedef struct vucharidx_s {
    NUWCHAR unicode;
    NUWCHAR index;
} VUCHARIDX;

typedef struct vufnt_s {
    int version;
    i16 type;
    i16 flags;
    int size;
    int numchars;
    int unicodetablesize;
    float height;
    float baseline;
    float spacewidth;
    int sendid;
    float icgap;
    NUFNT *fnt;
    float *scale_x;
    float *scale_y;
    VUCHAR *chars;

    union {
        unsigned char *a;
        VUCHARIDX *w;
    } index_table;

    VARIPTR header;
    NUMTL *mtl;
    unsigned int *abgr;
    struct vufnt_pc_s *psdata;
} VUFNT;

typedef struct vufnt_pc_s {
    unsigned int abgr;
    float x;
    float y;
    float z;
    NUMTX mtx;
    float scale_x;
    float scale_y;
} VUFNT_PC;

/* Print modes. */
#define NUQFNT_MODE_2D 0x2
#define NUQFNT_MODE_3D 0x4

/* Flags of a font that is created. */
#define NUQFNT_OPAQUE 0x2
#define NUQFNT_3D 0x8
#define NUQFNT_Z_READ_ONLY 0x20
#define NUQFNT_Z_BUFFERED 0x40

extern float qfnt_rezscale_w;
extern float qfnt_rezscale_h;
extern float qfnt_offscale_x;
extern float qfnt_offscale_y;
extern float qfnt_len_scale;
extern float qfnt_height_scale;
extern float nuqfnt_space_width;
extern NUQFNT *system_qfont;
extern unsigned char sysfont[18736];
extern NUQFNT_CSMODE NuQFntCSMode;
extern NUQFNT_PRINTMODE NuQFntMode;
extern int NuQFntCSModeStackIndex;
extern int NuQFntModeStackIndex;
extern NUQFNT_CSMODE NuQFntCSModeStack[16];
extern NUQFNT_PRINTMODE NuQFntModeStack[16];

void NuQFntPushPrintMode(NUQFNT_PRINTMODE mode);
void NuQFntPopPrintMode(void);
void NuQFntSetICGap(NUQFNT *font, float ic_gap);
void NuQFntSetSpaceWidth(NUQFNT *fv, float width);
int NuQFntSetCoordinateSystem(int mode);
void NuQFntPushCoordinateSystem(int mode);
void NuQFntPopCoordinateSystem(void);
u16 UnicodeToIndexFast(VUCHARIDX *map, int count, u16 unicode);
NUWCHAR NuQFntEncodeUnicodeChar(NUQFNT *font, NUWCHAR character);
void NuQFntEncodeUnicodeString(VUFNT *font, u16 *text);
void NuQFntUTF8toQCode(NUQFNT *font, char *text, NUWCHAR *encoded);
void NuQFntSetMtx(NUQFNT *fv, NUMTX *mtx);
void NuQFntSetJustifiedTolerances(float squash, float stretch);
float NuQFntPrintJustifiedW(VUFNT *font, u16 *text, float x, float y, float z, float sx, float sy, float width, float spacing,
                            unsigned int colour, NUMTX *mtx);
float NuQFntPrintLenW(NUQFNT *fv, NUWCHAR *txt);
float NuQFntPrintLenU(VUFNT *font, char *text);
float NuQFntHeight(NUQFNT *font);
float NuQFntBaseline(NUQFNT *font);
void NuQFntSet(VUFNT *font);
void NuQFntSetScale(NUQFNT *font, float xs, float ys);
void NuQFntSetColour(NUQFNT *font, unsigned int abgr);
void NuQFntDestroy(VUFNT *font);
VUFNT *NuQFntCreate(NUFNT *font, int flags, int options, VARIPTR *buffer, VARIPTR end);
int NuQFntReadPS(VUFNT *font, int tid, int flags, int renderplane, VARIPTR *buffer, VARIPTR end);
NUQFNT *NuQFntRead(char *path, VARIPTR *buffer, VARIPTR end);
NUQFNT *NuQFntLoadPtr(char *path, char *texture_path, int flags, int plane, VARIPTR *buffer, VARIPTR *end);
void NuQFntInit(VARIPTR *buffer, VARIPTR end);
void NuQFntMove(VUFNT *font, float x, float y, float z);
void NuQFntPrintW(NUQFNT *font, NUWCHAR *text);
void NuQFntPrintU(VUFNT *font, char *text);
void NuQFntPrintEx(VUFNT *font, int x, int y, int alignment, char *format, ...);

void NuQFntPrintCharW(NUQFNT *fv, NUWCHAR *txt, NUQFNT_PRINTMODE mode);

#endif
