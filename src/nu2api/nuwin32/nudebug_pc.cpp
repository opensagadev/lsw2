// from matohero src/nu2api/nuwin32/nudebug_pc.cpp
#include <windows.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/nudebug_pc.h"

extern "C" {
#include "nu2api/nucore/nufile.h"
}

extern HWND pc_hwnd;

/* What the warnings go through. */
extern "C" {
    PC_NATIVE_DEBUG_STATE PCNativeWarningDebugState;
}

static const char log_name[12] = "Log.txt";

/* The line the printers write out, and the formatted message. */
char PCNativeDebugOutputBuffer[2048];

char PCNativeDebugFormatBuffer[2048];

PC_NATIVE_DEBUG_STATE::PC_NATIVE_DEBUG_STATE(void) {
    enabled = 1;
    write_log = 0;
    unknown_004 = 0;
    unknown_008 = 0;
    unknown_00c = 0;
    log_file = 0;
}

PC_NATIVE_DEBUG_STATE::~PC_NATIVE_DEBUG_STATE(void) {
    Shutdown();
}

void PC_NATIVE_DEBUG_STATE::Shutdown(void) {
    if (!initialised) {
        return;
    }
    initialised = 0;
    if (write_log) {
        NuFileClose(log_file);
    }
}

/* Printed messages in a debug build. */
static void FUN_005b0c00(const char *format, ...) {
}

static void FUN_005b0ef0(const char *format, ...) {
}

/* Places the box, builds its geometry and opens Log.txt if logging. */
void PC_NATIVE_DEBUG_STATE::Initialize(void) {
    char path[1024];

    initialised = 1;
    left = top = 100.0f;
    right = 600.0f;
    bottom = 500.0f;
    InitializeHeader();
    current_header = &header;
    UpdateGeometry();
    if (write_log) {
        sprintf(path, log_name);
        log_file = NuFileOpen(path, NUFILE_WRITE);
        if (log_file == 0) {
            FUN_005b0c00("failed to create log file!!");
        }
        if (log_file != 0) {
            NuFileWriteString(log_file, "-- Log Started --\n\n");
        }
    }
}

void PC_NATIVE_DEBUG_STATE::SetDebugEnabled(unsigned char value) {
    enabled = value;
}

void PC_NATIVE_DEBUG_STATE::FUN_005b0c30(void) {
}

void PC_NATIVE_DEBUG_STATE::InitializeHeader(void) {
    header.third = header.first = header.second = -1;
    header.font_size = 12;
    strcat(header.label, "Arial");
    header.unknown_colour = 0xff;
    header.face_colour = 0xff4c5844;
    header.high_colour = 0xff889180;
    header.low_colour = 0xff2d3128;
    header.inner_colour = 0xff3e4637;
}

/* Sends the message to the debugger. */
extern "C" void PCNativeDebugPrint(PC_NATIVE_DEBUG_STATE *state, const char *format, ...) {
    va_list args;

    if (format != NULL) {
        va_start(args, format);
        vsprintf(PCNativeDebugFormatBuffer, format, args);
        va_end(args);
    }
    sprintf(PCNativeDebugOutputBuffer, "NUDEBUG: %s", PCNativeDebugFormatBuffer);
    if (state->enabled) {
        OutputDebugStringA(PCNativeDebugOutputBuffer);
    }
}

/* Shows the message in a box and quits. */
extern "C" void PCGraphicsFatalDiagnostic(PC_NATIVE_DEBUG_STATE *state, const char *format, ...) {
    va_list args;

    if (format != NULL) {
        va_start(args, format);
        vsprintf(PCNativeDebugFormatBuffer, format, args);
        va_end(args);
    }

    sprintf(PCNativeDebugOutputBuffer, "\n%s\n", PCNativeDebugFormatBuffer);

    MessageBoxA(pc_hwnd, PCNativeDebugOutputBuffer, "Fatal Error!", MB_ICONERROR);
    raise(SIGABRT);
    _exit(3);
}

/* Shows the message in a box. */
extern "C" void PCNativeMessagePrint(PC_NATIVE_DEBUG_STATE *state, const char *format, ...) {
    va_list args;

    if (format != NULL) {
        va_start(args, format);
        vsprintf(PCNativeDebugFormatBuffer, format, args);
        va_end(args);
    }
    sprintf(PCNativeDebugOutputBuffer, "\n%s\n", PCNativeDebugFormatBuffer);
    MessageBoxA(pc_hwnd, PCNativeDebugOutputBuffer, "", MB_ICONWARNING);
}

/* Shows the message with Abort (quit), Retry (break into the debugger) and Ignore, then
 * sends it to the debugger and the log. */
extern "C" void PCNativeErrorPrint(PC_NATIVE_DEBUG_STATE *state, const char *format, ...) {
    va_list args;

    if (format != NULL) {
        va_start(args, format);
        vsprintf(PCNativeDebugFormatBuffer, format, args);
        va_end(args);
    }
    sprintf(PCNativeDebugOutputBuffer,

            "Important. Do not ignore!\n\n%s\n\n(Your application has generated an error message)\n\n", PCNativeDebugFormatBuffer);
    FUN_005b0ef0("%s", PCNativeDebugOutputBuffer);

    switch (MessageBoxA(pc_hwnd, PCNativeDebugOutputBuffer, "Nu2Api Runtime Error!", MB_ABORTRETRYIGNORE | MB_ICONERROR)) {
        case IDABORT:
            raise(SIGABRT);
            _exit(3);
        case IDRETRY:
            DebugBreak();
            break;
    }

    sprintf(PCNativeDebugOutputBuffer, "NUERROR: %s\r\n", PCNativeDebugFormatBuffer);
    OutputDebugStringA(PCNativeDebugOutputBuffer);
    if (state->write_log && state->log_file != 0) {
        NuFileWriteString(state->log_file, PCNativeDebugOutputBuffer);
    }
}

extern "C" void PCNativeWarningPrint(PC_NATIVE_DEBUG_STATE *state, const char *format, ...) {
    va_list args;

    if (format != NULL) {
        va_start(args, format);
        vsprintf(PCNativeDebugFormatBuffer, format, args);
        va_end(args);
    }

    sprintf(PCNativeDebugOutputBuffer, "NUWARNING: %s\r\n", PCNativeDebugFormatBuffer);
    OutputDebugStringA(PCNativeDebugOutputBuffer);
    if (state->write_log && state->log_file != 0) {
        NuFileWriteString(state->log_file, PCNativeDebugOutputBuffer);
    }
}

/* These two only format the message: the drawing is missing. */
extern "C" void PCNativeDebugPrintAt(PC_NATIVE_DEBUG_STATE *state, int x, int y, unsigned int colour, const char *format, ...) {
    va_list args;

    if (format != NULL) {
        va_start(args, format);
        vsprintf(PCNativeDebugFormatBuffer, format, args);
        va_end(args);
    }
}

extern "C" void PCNativeDebugFormat(PC_NATIVE_DEBUG_STATE *state, const char *format, ...) {
    va_list args;

    if (format != NULL) {
        va_start(args, format);
        vsprintf(PCNativeDebugFormatBuffer, format, args);
        va_end(args);
    }
}

extern "C" const char *WINAPI DXGetErrorString9A(HRESULT result);
extern "C" const char *WINAPI DXGetErrorDescription9A(HRESULT result);

/* Sends the message with what the Direct3D result means to the debugger and the log. */
extern "C" void PCNativeD3DWarningPrint(PC_NATIVE_DEBUG_STATE *state, HRESULT result, const char *format, ...) {
    va_list args;

    if (format != NULL) {
        va_start(args, format);
        vsprintf(PCNativeDebugFormatBuffer, format, args);
        va_end(args);
    }
    sprintf(PCNativeDebugOutputBuffer, "NUD3DWARNING: %s, DirectDescription: %s, %s\r\n", PCNativeDebugFormatBuffer,
            DXGetErrorString9A(result), DXGetErrorDescription9A(result));
    OutputDebugStringA(PCNativeDebugOutputBuffer);
    if (state->write_log && state->log_file != 0) {
        NuFileWriteString(state->log_file, PCNativeDebugOutputBuffer);
    }
}

/* One corner (z 0.5, rhw 1), built in a D3DXVECTOR4 temporary; then the next vertex. */
#define PC_DEBUG_POINT(px, py)                                                                                                             \
    vertices[v].position = D3DXVECTOR4(px, py, 0.5f, 1.0f);                                                                                \
    v++

/* A rectangle as two triangles. */
#define PC_DEBUG_RECT(l, t, r, b)                                                                                                          \
    PC_DEBUG_POINT(l, t);                                                                                                                  \
    PC_DEBUG_POINT(r, t);                                                                                                                  \
    PC_DEBUG_POINT(r, b);                                                                                                                  \
    PC_DEBUG_POINT(l, t);                                                                                                                  \
    PC_DEBUG_POINT(r, b);                                                                                                                  \
    PC_DEBUG_POINT(l, b)

/* The box: a bevelled frame (shadow, highlight, face), then the bevelled text area and the
 * bevelled button bar inside it. */
void PC_NATIVE_DEBUG_STATE::UpdateGeometry(void) {
    int v;
    int i;

    v = 0;
    PC_DEBUG_RECT(left + 1, top + 1, right, bottom);
    PC_DEBUG_RECT(left, top, right - 1, bottom - 1);
    PC_DEBUG_RECT(left + 1, top + 1, right - 1, bottom - 1);
    for (i = 0; i < 6; i++) {
        vertices[i].colour = current_header->low_colour;
    }
    for (i = 6; i < 12; i++) {
        vertices[i].colour = current_header->high_colour;
    }
    for (i = 12; i < 18; i++) {
        vertices[i].colour = current_header->face_colour;
    }
    PC_DEBUG_RECT(left + 5, top + 15, (right - 5) - 1, (bottom - 40) - 1);
    PC_DEBUG_RECT((left + 5) + 1, (top + 15) + 1, right - 5, bottom - 40);
    PC_DEBUG_RECT((left + 5) + 1, (top + 15) + 1, (right - 5) - 1, (bottom - 40) - 1);
    for (i = 18; i < 24; i++) {
        vertices[i].colour = current_header->low_colour;
    }
    for (i = 24; i < 30; i++) {
        vertices[i].colour = current_header->high_colour;
    }
    for (i = 30; i < 36; i++) {
        vertices[i].colour = current_header->inner_colour;
    }
    PC_DEBUG_RECT((left + 5) + 1, (bottom - 35) + 1, right - 5, bottom - 5);
    PC_DEBUG_RECT(left + 5, bottom - 35, (right - 5) - 1, (bottom - 5) - 1);
    PC_DEBUG_RECT((left + 5) + 1, (bottom - 35) + 1, (right - 5) - 1, (bottom - 5) - 1);
    for (i = 36; i < 42; i++) {
        vertices[i].colour = current_header->high_colour;
    }
    for (i = 42; i < 48; i++) {
        vertices[i].colour = current_header->low_colour;
    }
    for (i = 48; i < 54; i++) {
        vertices[i].colour = current_header->inner_colour;
    }
}
