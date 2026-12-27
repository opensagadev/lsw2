#ifndef NUDEBUG_PC_H
#define NUDEBUG_PC_H

#include "nu2api/nu3d/d3dx9_api.h"

typedef struct PC_NATIVE_DEBUG_HEADER {
    int first;                   /* +0x00 */
    int second;                  /* +0x04 */
    int third;                   /* +0x08 */
    int font_size;               /* +0x0c */
    char label[128];             /* +0x10 */
    unsigned int unknown_colour; /* +0x90 */
    unsigned int face_colour;    /* +0x94 */
    unsigned int high_colour;    /* +0x98 */
    unsigned int low_colour;     /* +0x9c */
    unsigned int inner_colour;   /* +0xa0 */
} PC_NATIVE_DEBUG_HEADER;

/* A pretransformed vertex (position with rhw, then the colour). */
typedef struct PC_NATIVE_DEBUG_VERTEX {
    D3DXVECTOR4 position;
    unsigned int colour;
} PC_NATIVE_DEBUG_VERTEX;

typedef struct PC_NATIVE_DEBUG_STATE {
    unsigned char initialised; /* +0x000 */
    unsigned char enabled;     /* +0x001 */
    unsigned char unknown_002[2];
    int unknown_004;                        /* +0x004 */
    int unknown_008;                        /* +0x008 */
    int unknown_00c;                        /* +0x00c */
    PC_NATIVE_DEBUG_HEADER header;          /* +0x010 */
    PC_NATIVE_DEBUG_HEADER *current_header; /* +0x0b4 */
    float top;                              /* +0x0b8 */
    float left;                             /* +0x0bc */
    float right;                            /* +0x0c0 */
    float bottom;                           /* +0x0c4 */
    PC_NATIVE_DEBUG_VERTEX vertices[54];    /* +0x0c8 */
    int log_file;                           /* +0x500 */
    unsigned char write_log;                /* +0x504 */
    unsigned char unknown_505[3];

    PC_NATIVE_DEBUG_STATE(void);
    ~PC_NATIVE_DEBUG_STATE(void);
    void Shutdown(void);
    void SetDebugEnabled(unsigned char value);
    void FUN_005b0c30(void);
    void Initialize(void);
    void InitializeHeader(void);
    void UpdateGeometry(void);
} PC_NATIVE_DEBUG_STATE;

extern "C" {
    extern PC_NATIVE_DEBUG_STATE PCNativeWarningDebugState;
    void PCNativeErrorPrint(PC_NATIVE_DEBUG_STATE *state, const char *format, ...);
    void PCNativeDebugPrint(PC_NATIVE_DEBUG_STATE *state, const char *format, ...);
    void PCNativeMessagePrint(PC_NATIVE_DEBUG_STATE *state, const char *format, ...);
    void PCNativeDebugPrintAt(PC_NATIVE_DEBUG_STATE *state, int x, int y, unsigned int colour, const char *format, ...);
    void PCNativeDebugFormat(PC_NATIVE_DEBUG_STATE *state, const char *format, ...);
    void PCNativeD3DWarningPrint(PC_NATIVE_DEBUG_STATE *state, HRESULT result, const char *format, ...);
    void PCNativeWarningPrint(PC_NATIVE_DEBUG_STATE *state, const char *format, ...);
}

#endif
