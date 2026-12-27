#ifndef PCAPI_H
#define PCAPI_H

#include <windows.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <xinput.h>

/* The keyboard, the mouse and up to two pads, read with DirectInput or, for a pad that supports it, with XInput. */
class CD3DInput {
  public:
    enum INPUTDEVICE {
        INPUTDEVICE_0,
        INPUTDEVICE_1,
        INPUTDEVICE_2,
    };

    void nullify();
    void Release();
    void Initialize(HWND hwnd, HINSTANCE instance);
    void ReInitialize();
    int PadStatus(int pad);
    char *ReadKey();
    DIJOYSTATE2 *ReadPad(int pad);
    DIDEVCAPS *ReadPadCaps(int pad);
    DIMOUSESTATE *ReadMouse();
    DIDEVCAPS *MouseCaps();
    void SetPlayerInput(INPUTDEVICE player1, INPUTDEVICE player2);
    void MapDefaultKeys();
    void ResetDetectionTimer(float interval, int count);

    LPDIRECTINPUTDEVICE8 pad_device[2];   /* 0x000 */
    DIDEVICEINSTANCE pad_instance[2];     /* 0x008 */
    GUID pad_guid[2];                     /* 0x490 */
    XINPUT_STATE xinput_state[4];         /* 0x4b0 */
    int pad_is_xinput[4];                 /* 0x4f0 */
    DIJOYSTATE2 pad_state[2];             /* 0x500 */
    int pad_status[5];                    /* 0x720: 0 when the pad answers */
    LPDIRECTINPUTDEVICE8 mouse_device;    /* 0x734 */
    LPDIRECTINPUTDEVICE8 keyboard;        /* 0x738 */
    char keys[0x100];                     /* 0x73c */
    char keys_db[0x100];                  /* 0x83c: the keys that went down since the last look */
    char key_last;                        /* 0x93c */
    char key_current;                     /* 0x93d */
    char pad_93e[0x202];                  /* 0x93e */
    DIMOUSESTATE mouse_state;             /* 0xb40 */
    char pad_b50[0x70];                   /* 0xb50 */
    char keys_previous[0x100];            /* 0xbc0 */
    char pad_cc0[0x100];                  /* 0xcc0 */
    unsigned char default_keys1[14];      /* 0xdc0 */
    unsigned char default_keys2[15];      /* 0xdce */
    unsigned char default_keys1_extra[2]; /* 0xddd */
    unsigned char default_keys2_extra[2]; /* 0xddf */
    LPDIRECTINPUT8 dinput;                /* 0xde4 */
    INPUTDEVICE player_input[2];          /* 0xde8 */
    int pad_count;                        /* 0xdf0 */
    int pad_found;                        /* 0xdf4 */
    float detection_interval;             /* 0xdf8 */
    int detection_count;                  /* 0xdfc */
    float detection_timer;                /* 0xe00 */
};

#endif
