#ifndef EDFILE_H
#define EDFILE_H

#include "nu2api/nucore/nufile.h"
#include "nu2api/numath/numath.h"
#include "nu2api/nucore/folded.h"

extern int edfile_handle;
extern int edfile_write_flag;
extern int edfile_readwrongendianess;

void EdFileSetMedia(int media);
void EdFileSetPakFile(void *pakfile);
void EdFileFillBuffer(void);
int EdFileOpen(char *name, NUFILEMODE mode);
void EdFileFlushBuffer(void);
int EdFileClose(void);
void EdFileWrite(void *data, int size);
void EdFileWriteFloat(float data);
void EdFileWriteInt(int data);
void EdFileWriteShort(short data);
void EdFileWriteChar(char data);
void EdFileWriteNuVec(NUVEC *data);
void EdFileRead(void *data, int size);
float EdFileReadFloat(void);
int EdFileReadInt(void);
short EdFileReadShort(void);
char EdFileReadChar(void);
int EdFileBackup(char *fname, char *bname);

void EdFileWriteUnsignedShort(unsigned short value);
void EdFileWriteUnsignedChar(unsigned char value);
void EdFileWriteUnsignedInt(unsigned int value);
void EdFileSetReadWrongEndianess();

#endif
