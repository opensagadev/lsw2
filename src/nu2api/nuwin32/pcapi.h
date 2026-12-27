#ifndef PCAPI_H
#define PCAPI_H

#include "nu2api/nucore/nutypes.h" /* long, unsigned long: the COM methods' 32-bit results */

struct HWND__;
struct HINSTANCE__;

/* A DirectInput device: dinput.h's IDirectInputDevice8 COM interface, through Poll (the
 * methods this file calls are typed). */
struct NuKeyboardDevice {
    virtual i32 __stdcall QueryInterface(const void *iid, void **out) = 0; /* +0x00 */
    virtual u32 __stdcall AddRef() = 0;
    virtual u32 __stdcall Release() = 0;
    virtual i32 __stdcall GetCapabilities(void *caps) = 0;
    virtual i32 __stdcall EnumObjects(void *callback, void *ref, u32 flags) = 0;
    virtual i32 __stdcall GetProperty(const void *prop, void *header) = 0;
    virtual i32 __stdcall SetProperty(const void *prop, const void *header) = 0;
    virtual i32 __stdcall Acquire() = 0; /* +0x1c */
    virtual i32 __stdcall Unacquire() = 0;
    virtual i32 __stdcall GetDeviceState(u32 size, void *data) = 0; /* +0x24 */
    virtual i32 __stdcall GetDeviceData(u32 size, void *data, u32 *count, u32 flags) = 0;
    virtual i32 __stdcall SetDataFormat(const void *format) = 0;
    virtual i32 __stdcall SetEventNotification(void *event) = 0;
    virtual i32 __stdcall SetCooperativeLevel(void *hwnd, u32 flags) = 0;
    virtual i32 __stdcall GetObjectInfo(void *info, u32 obj, u32 how) = 0;
    virtual i32 __stdcall GetDeviceInfo(void *info) = 0;
    virtual i32 __stdcall RunControlPanel(void *hwnd, u32 flags) = 0;
    virtual i32 __stdcall Initialize(void *instance, u32 version, const void *guid) = 0;
    virtual i32 __stdcall CreateEffect(const void *guid, const void *effect, void **out, void *outer) = 0;
    virtual i32 __stdcall EnumEffects(void *callback, void *ref, u32 type) = 0;
    virtual i32 __stdcall GetEffectInfo(void *info, const void *guid) = 0;
    virtual i32 __stdcall GetForceFeedbackState(u32 *state) = 0;
    virtual i32 __stdcall SendForceFeedbackCommand(u32 flags) = 0;
    virtual i32 __stdcall EnumCreatedEffectObjects(void *callback, void *ref, u32 flags) = 0;
    virtual i32 __stdcall Escape(void *escape) = 0;
    virtual i32 __stdcall Poll() = 0; /* +0x64 */
};

/* DIMOUSESTATE as NuKeyboardOwner::PollMouse returns it (axes widened to ints). */
struct PC_DI_MOUSE_STATE {    /* size 0x14 */
    int axes[3];              /* 0x00 */
    unsigned char buttons[8]; /* 0x0c */
};

/* DIJOYSTATE2 (0x110 bytes) as the DirectInput joystick format delivers it. */
struct PC_DI_JOYSTICK_STATE {
    int axes[8];                /* 0x000 */
    int pov[4];                 /* 0x020 */
    unsigned char buttons[128]; /* 0x030 */
    int extended_axes[24];      /* 0x0b0 */
};

/* DIPROPRANGE: a DIPROPHEADER, then the range (DIPROP_RANGE). */
struct PC_DI_PROPRANGE { /* size 0x18 */
    u32 size;            /* 0x00 */
    u32 header_size;     /* 0x04 */
    u32 object;          /* 0x08: the axis' offset in the data format (DIPH_BYOFFSET) */
    u32 how;             /* 0x0c */
    i32 min;             /* 0x10 */
    i32 max;             /* 0x14 */
};

/* DIPROPDWORD: a DIPROPHEADER, then the value. */
struct PC_DI_PROPDWORD { /* size 0x14 */
    u32 size;            /* 0x00 */
    u32 header_size;     /* 0x04 */
    u32 object;          /* 0x08 */
    u32 how;             /* 0x0c */
    u32 data;            /* 0x10 */
};

/* XInput (xinput.h) structures, as the thunks take them. */
struct PC_XINPUT_GAMEPAD {
    u16 buttons;
    unsigned char left_trigger;
    unsigned char right_trigger;
    i16 thumb_lx;
    i16 thumb_ly;
    i16 thumb_rx;
    i16 thumb_ry;
};

struct PC_XINPUT_STATE { /* size 0x10 */
    unsigned int packet_number;
    PC_XINPUT_GAMEPAD gamepad;
};

struct PC_XINPUT_CAPABILITIES { /* size 0x14 */
    unsigned char type;
    unsigned char subtype;
    u16 flags;
    PC_XINPUT_GAMEPAD gamepad;
    u16 motor_left;
    u16 motor_right;
};

/* The DirectInput object: dinput.h's IDirectInput8 COM interface, through EnumDevices. */
struct NuDirectInput {
    virtual i32 __stdcall QueryInterface(const void *iid, void **out) = 0; /* +0x00 */
    virtual u32 __stdcall AddRef() = 0;
    virtual u32 __stdcall Release() = 0;
    virtual i32 __stdcall CreateDevice(const void *guid, NuKeyboardDevice **device, void *outer) = 0; /* +0x0c */
    virtual i32 __stdcall EnumDevices(u32 type, void *callback, void *ref, u32 flags) = 0;            /* +0x10 */
};

/* DirectInput's device enumeration callback (InputEnumDevices). */
typedef int(__stdcall *PC_DI_ENUM_CALLBACK)(const void *instance, void *ref);

struct NuKeyboardOwner {
    float rescan_interval;         /* +0x00 */
    int rescan_count;              /* +0x04 */
    float rescan_timer;            /* +0x08 */
    int device_count;              /* +0x0c: XInput pads found by the last scan */
    unsigned char key_flags[0x10]; /* +0x10: PCGetKeyFlag */
    NuKeyboardDevice *keyboard;    /* +0x20 */
    NuDirectInput *dinput;         /* +0x24 */
    NuKeyboardDevice *mouse;       /* +0x28 */
    int mouse_axes;                /* +0x2c */
    int mouse_buttons;             /* +0x30 */
    int mouse_exclusive;           /* +0x34 */

    NuKeyboardOwner();
    ~NuKeyboardOwner();
    NuDirectInput *GetDirectInput();
    int GetMouseCaps(int *axes, int *buttons);
    void SetMouseCooperative(int exclusive);
    const PC_DI_MOUSE_STATE *PollMouse();
    void RescanDevices();
    void Shutdown();
    void ScheduleRescan(float interval, int count);
    int HasDevice();
    char *PollKeyboard();
    void Setup(HWND__ *window, HINSTANCE__ *instance); /* HWND, HINSTANCE */
};

/* One joystick/keyboard button configuration, as saved in Mappings.dat and the per-config
 * .dat files (0xdc bytes). */
struct PC_INPUT_CONFIG {
    char name[128];               /* 0x00 */
    unsigned int product_id;      /* 0x80: the DirectInput product GUID's Data1 */
    unsigned int guid_data2;      /* 0x84 */
    unsigned int guid_data3;      /* 0x88 */
    unsigned char guid_data4[8];  /* 0x8c */
    i16 button_count;             /* 0x94 */
    i16 pov_count;                /* 0x96 */
    i16 axis_count;               /* 0x98 */
    i16 unknown_9a[5];            /* 0x9a */
    unsigned char axes[8][3];     /* 0xa4: binding kind, axis, second axis (both directions) */
    unsigned char buttons[16][2]; /* 0xbc: binding kind, index */
};

/* PC_INPUT_BINDING.kind: what the runtime reads for a command (value is the button, axis
 * or key index). The saved configurations also use 10 (key pair) and 11 (button pair on an
 * axis). */
#define PC_BINDING_NONE 0
#define PC_BINDING_JOYSTICK_BUTTON 1
#define PC_BINDING_JOYSTICK_AXIS 2
#define PC_BINDING_JOYSTICK_AXIS_REVERSED 3
#define PC_BINDING_MOUSE_BUTTON 4
#define PC_BINDING_MOUSE_AXIS 5
#define PC_BINDING_MOUSE_AXIS_REVERSED 6
#define PC_BINDING_KEY 7

struct PC_INPUT_BINDING { /* size 0x4 */
    unsigned char kind;   /* 0x0 */
    unsigned char unknown_01;
    i16 value; /* 0x2 */
};

#define PC_INPUT_DEVICE_KEYBOARD_MOUSE 1
#define PC_INPUT_DEVICE_KEYBOARD 2
#define PC_INPUT_DEVICE_XINPUT 4

/* The text the controller screens show (one table per language, 0xd0 bytes). */
struct TEXT_INPUT_LABELS {
    char *hat[4];              /* 0x00: Hat Up, Right, Down, Left */
    char *button;              /* 0x10 */
    char *axis_low;            /* 0x14 */
    char *axis_high;           /* 0x18 */
    char *axis_format;         /* 0x1c: "Analogue %d %s" */
    char *axis[6];             /* 0x20 */
    char *other[23];           /* 0x38: the XInput buttons, Start, Back */
    char *mouse_negative[3];   /* 0x94: Left, Up, Wheel Down */
    char *mouse_positive[3];   /* 0xa0: Right, Down, Wheel Up */
    char *mouse_button[3];     /* 0xac */
    char *mouse_button_format; /* 0xb8 */
    char *no_input;            /* 0xbc */
    char *messages[4];         /* 0xc0 */
};

struct PC_INPUT_SAMPLE {
    unsigned char analog[8];
    unsigned int buttons;
};

struct PC_INPUT_DEVICE {
    int kind;                       /* 0x000 */
    NuKeyboardDevice *device;       /* 0x004 */
    unsigned int product_id;        /* 0x008: the product GUID */
    u16 guid_data2;                 /* 0x00c */
    u16 guid_data3;                 /* 0x00e */
    unsigned char guid_data4[8];    /* 0x010 */
    i16 button_count;               /* 0x018 */
    signed char axis_count;         /* 0x01a */
    signed char pov_count;          /* 0x01b */
    unsigned char config_dirty;     /* 0x01c */
    unsigned char config_installed; /* 0x01d */
    unsigned char config_present;   /* 0x01e */
    char capabilities_valid;        /* 0x01f */
    char name[128];                 /* 0x020 */
    PC_INPUT_BINDING bindings[32];  /* 0x0a0 */

    struct {
        i16 first; /* the held axis value */
        i16 second;
    } axis_values[32]; /* 0x120 */

    PC_INPUT_SAMPLE sample; /* 0x1a0 */
};

struct PC_INPUT_COMMAND { /* size 0x6 */
    signed char active;   /* 0x0: how the axis is driven (1-3), 0 for none */
    signed char axis;
    signed char button;
    unsigned char unknown_03;
    u16 unknown_04;
};

struct PC_INPUT_RAW_SAMPLE {
    i16 axes[32];
    unsigned char buttons[132]; /* 0-127 buttons, 128-131 the hat as four buttons */
};

struct PC_INPUT_MOUSE {           /* size 0x30 */
    i16 current[3];               /* 0x00 */
    i16 previous[3];              /* 0x06 */
    i16 delta[3];                 /* 0x0c */
    unsigned char unknown_12[14]; /* 0x12 */
    unsigned char buttons[8];     /* 0x20 */
    unsigned char buttons_old[8]; /* 0x28 */
};

struct PC_INPUT_UI_KEY {
    u16 key;
    u16 buttons;
};

struct PC_INPUT_RUNTIME {                 /* size 0x3294 */
    PC_INPUT_CONFIG primary[16];          /* 0x0000 */
    PC_INPUT_CONFIG secondary[16];        /* 0x0dc0 */
    int field_1b80;                       /* 0x1b80 */
    unsigned int read_mask;               /* 0x1b84: the ports sampled this frame */
    char keyboard_polled;                 /* 0x1b88 */
    char mouse_polled;                    /* 0x1b89 */
    PC_INPUT_DEVICE devices[12];          /* 0x1b8c */
    PC_INPUT_MOUSE mouse;                 /* 0x2f9c */
    char field_2fcc;                      /* 0x2fcc: a binding capture was requested */
    char capture_keyboard_only;           /* 0x2fcd */
    unsigned int excluded_mask;           /* 0x2fd0: ports the capture skips */
    int captured_value;                   /* 0x2fd4 */
    int captured_kind;                    /* 0x2fd8 */
    int captured_port;                    /* 0x2fdc */
    PC_INPUT_BINDING shared_bindings[32]; /* 0x2fe0 */
    int axis_threshold;                   /* 0x3060 */
    int motion_threshold;                 /* 0x3064 */
    float ramp_seconds;                   /* 0x3068 */
    unsigned int pending_mask;            /* 0x306c */
    i16 committed_mouse[3];               /* 0x3070 */
    PC_INPUT_UI_KEY ui_keys[32];          /* 0x3076 */
    i16 ui_key_count;                     /* 0x30f6 */
    char first_mouse;                     /* 0x30f8 */
    char field_30f9;                      /* 0x30f9 */
    PC_INPUT_RAW_SAMPLE raw_sample;       /* 0x30fa */
    char keyboard_ui_override;            /* 0x31be */
    char field_31bf;                      /* 0x31bf */
    char capture_requested;               /* 0x31c0 */
    char capture_last;                    /* 0x31c1 */
    unsigned char unknown_31c2[2];        /* 0x31c2 */
    int record_count;                     /* 0x31c4 */
    unsigned char unknown_31c8[8];        /* 0x31c8 */
    PC_INPUT_COMMAND commands[32];        /* 0x31d0 */
    char *keyboard_state;                 /* 0x3290 */

    PC_INPUT_RUNTIME();
    ~PC_INPUT_RUNTIME();
    void SetMouseSmoothing(float threshold, int motion, float ramp);
    void AutoConfigurePads(int count);
    void ClearDeviceBindings();
    void InitializeDefaultRecords();
    void GetDeviceCounts(int port, int *buttons, int *axes, int *povs);
    int HasConfig(int port, int mask);
    void PromoteConfig(PC_INPUT_CONFIG *records, int count, PC_INPUT_CONFIG *config);
    void PromoteConfig(PC_INPUT_CONFIG *config);
    void WriteConfiguration(PC_INPUT_CONFIG *records, int count, const char *directory);
    void ReadConfiguration(PC_INPUT_CONFIG *records, const char *directory);
    void InitConfiguration();
    void SaveConfiguration();
    void SanitizeConfigName(const char *name, char *destination);
    void WriteConfigDat(const char *directory, PC_INPUT_CONFIG *config);
    void WriteConfigText(const char *directory, PC_INPUT_CONFIG *config);
    void FormatConfigText(char *destination, PC_INPUT_CONFIG *config);
    void ExportConfig(int port, PC_INPUT_CONFIG *config);
    PC_INPUT_CONFIG *FindConfig(int mask, int port);
    PC_INPUT_CONFIG *FindConfigByName(int mask, const char *name);
    void BindPreferredConfig(int mask, int port);
    void InitKeyboardProfiles();
    void InitXInputCaps(const PC_XINPUT_CAPABILITIES *caps, PC_INPUT_DEVICE *device);
    int SampleDevice(int port, PC_INPUT_RAW_SAMPLE *sample);
    int PollKeyboardOnce();
    int UpdateMouse();
    int TranslateBindings(int port, PC_INPUT_SAMPLE *out, int valid, PC_INPUT_RAW_SAMPLE *raw, PC_INPUT_MOUSE *motion, char **keys);
    void ResetMouseAccumulation();
    void SetKeyboardUiOverride(int value);
    void InitializeDefaultSettings();
    int FindRecordForButton(int button);
    int FindRecordForAxis(int axis, int active);
    unsigned int CombineUiButtons(int port, unsigned int buttons);
    void CopyBindings(int port, int to_shared);
    int GetSharedBindingKind(int index);
    void CaptureBinding();
    int ReadSample(int port, unsigned char *lx, unsigned char *ly, unsigned char *rx, unsigned char *ry, unsigned char *l1,
                   unsigned char *l2, unsigned char *r1, unsigned char *r2, unsigned int *buttons);
    void CommitMouseRanges();
    void ResetInputRecords();
    void GetCtrlInputString(int port, int index, char *destination, int shared);
    void AddInputRecord(int active, int axis, int button, int unknown);
    void InsertInputRecord(int index, int active, int axis, int button, int unknown);
    int GetInputRecord(int index, int *active, int *axis, int *button, int *unknown);
    void AssignBinding(int index, int port, unsigned int kind, int value, int unknown, int shared);
};

#endif
