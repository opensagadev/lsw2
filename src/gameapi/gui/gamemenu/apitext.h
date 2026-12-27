#ifndef APITEXT_H
#define APITEXT_H

#include "nu2api/numath/nuvec.h"
#include "nu2api/nu3d/nuqfnt.h"

typedef struct MESSAGEBOX_s {
    int id;
    NUVEC pos;
    float width;
    float height;
    int init;
} MESSAGEBOX;

extern NUQFNT *QFont2D;
extern NUQFNT *QFont3DZ;
extern int create_qfont3dz;
extern NUQFNT *QFont2DLower;
extern NUQFNT *SmartTextFont;

int TextStrLen(unsigned char *txtin);
int TextFindStrPos(unsigned char *txtin, int pos);
void Text3DStringEncode(unsigned char *txtin, NUWCHAR *txtout);
void TextDecode(unsigned char *txtin, unsigned char *txtout);
void Text3DEx(unsigned char *txtin, float x, float y, float z, float scalex, float scaley, float scalez, int align, unsigned char r,
              unsigned char g, unsigned char b, unsigned char a);
void Text3DEx2(unsigned char *txtin, float x, float y, float z, float scalex, float scaley, float scalez, int align, unsigned char r,
               unsigned char g, unsigned char b, unsigned char a);
int FindNextBreak(unsigned char *txt, int start);
int FindNearestBreak(unsigned char *txt, int start);
void SmartTextEx(unsigned char *txt, float x, float y, float z, float scalex, float scaley, float scalez, int align, unsigned char r,
                 unsigned char g, unsigned char b, float maxwidth, int maxlines, MESSAGEBOX *messagebox, int dummy, int alpha);
void SmartTextEx2(unsigned char *txt, float x, float y, float z, float scalex, float scaley, float scalez, int align, unsigned char r,
                  unsigned char g, unsigned char b, float maxwidth, int maxlines, MESSAGEBOX *messagebox, int dummy, int alpha);
void Text3D(char *text, float x, float y, float z, float x_scale, float y_scale, float z_scale, unsigned int alignment, unsigned char red,
            unsigned char green, unsigned char blue);
void MessageBoxInitMtl(void);
NUQFNT *LoadGameFont(char *path, char *texture_path, VARIPTR *buff, VARIPTR *buffend, int plane);
void SmartTextSetFont(void *font);
void SetGameFont(void *font);
void SetQFont2D(void);
void SmartTextSetWidescreen(int enabled);
void SmartTextSetFWNMode(int mode);

#endif
