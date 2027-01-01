// from matohero src/nu2api/nuwin32/pcapi.cpp
// NOLINTNEXTLINE(readability-identifier-naming): the name that windows.h asks for
#define _WIN32_WINNT 0x0501
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/pcapi.h"
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nuwin32/d3dCalls.h"
#include <shlobj.h>
#include <wbemidl.h>
#include <float.h>
#include <stdio.h>
extern "C" {
#include "nu2api/nucore/nulang.h"
#include "nu2api/nucore/nupad.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nutime.h"
#include "gameapi/gui/gamemenu/nuconfig.h"
    extern float FRAMETIME;
    extern int PcMousePlayer;
    NUCONFIGSETTINGS *PcCtlPickTable(int player, int flag0, int flag1);
    int NuKeyboard(int key);
    int NuKeyboard_db(int key);
    char *PcGetUserFolder(void);

    FILE *PCBuildUserFilePath(const char *path, const char *directory, int flags, const char *mode);

#include "nu2api/nuwin32/nvcpl.h"
    extern int g_unk0369d550;

    extern int pc_render_inactive;

    extern int pc_config_table[19];
    extern int shader_model;
    int NuAToI(char *string);
    void NuFileGetCurrentDirectory(char *path);
    void NuFileGetCurrentPath(char *path);
    void NuFileSetCurrentDirectory(char *path);
    int ConfigReadUserSettings(char *file);
    int ConfigReadUserTable(char *file, int *table);
    int ConfigReadGameSettings(void);
    int ConfigReadGameTable(int *table);
    void ConfigRestoreDefaults(void);
    void api_pc_initialise(char **names1, char **names2, char **padnames);
    int PCCreateVertexDeclarations(void);
    void PCInitPlatform(HWND hwnd, HINSTANCE instance);
    extern int g_unk0065d164;

    bool PcCheckGamePermissions(bool report);

    /* Later in this file. */
    void PcShutdown(void);
    void PCShutdownRender(void);
    void CpuDetectFeatures(void);
    int NuStrICmp(char *a, char *b);
    extern HINSTANCE pc_hinstance;
    extern int pc_show_command;

    void PcRelaunchMediaCenter(void);
}

/* Printed a message in a debug build. */
static void FUN_0059c2f0(const char *format, ...) {
}

int FUN_005aa0b0(void);
void FUN_005aa6c0(float *x, float *y);

void FUN_005a7070(void);
extern "C" int NuMain(int argc, char **argv);

/* The game window (dsplay_bink.cpp). */
struct HWND__;

extern HWND__ *pc_hwnd;

extern "C" const CLSID CLSID_WbemLocator = {0x4590f811, 0x1d3a, 0x11d0, {0x89, 0x1f, 0x00, 0xaa, 0x00, 0x4b, 0x2e, 0x24}};

extern "C" const IID IID_IWbemLocator = {0xdc12a687, 0x737f, 0x11cf, {0x88, 0x4d, 0x00, 0xaa, 0x00, 0x4b, 0x2e, 0x24}};

#define SAFE_RELEASE(p)                                                                                                                    \
    {                                                                                                                                      \
        if (p) {                                                                                                                           \
            (p)->Release();                                                                                                                \
            (p) = NULL;                                                                                                                    \
        }                                                                                                                                  \
    }

unsigned char g_unk0369cc70;

extern "C" void FUN_005974e0(unsigned char on) {
    g_unk0369cc70 = on;
}

/* Whether a DirectInput product is an XInput device: Microsoft's IsXInputDevice (DirectX
 * SDK sample), word for word. Asks WMI for every Win32_PNPEntity and looks for "IG_" in
 * its device ID, then compares the VID and PID with the product GUID's first dword. */
extern "C" BOOL IsXInputDevice(const GUID *pGuidProductFromDirectInput) {
    IWbemLocator *pIWbemLocator = NULL;
    IEnumWbemClassObject *pEnumDevices = NULL;
    IWbemClassObject *pDevices[20] = {0};
    IWbemServices *pIWbemServices = NULL;
    BSTR bstrNamespace = NULL;
    BSTR bstrDeviceID = NULL;
    BSTR bstrClassName = NULL;
    DWORD uReturned = 0;
    bool bIsXinputDevice = false;
    UINT iDevice = 0;
    VARIANT var;
    HRESULT hr;

    // CoInit if needed
    hr = CoInitialize(NULL);
    bool bCleanupCOM = SUCCEEDED(hr);

    // Create WMI
    hr = CoCreateInstance(CLSID_WbemLocator, NULL, CLSCTX_INPROC_SERVER, IID_IWbemLocator, (LPVOID *)&pIWbemLocator);
    if (FAILED(hr) || pIWbemLocator == NULL) {
        goto LCleanup;
    }

    bstrNamespace = SysAllocString(L"\\\\.\\root\\cimv2");
    if (bstrNamespace == NULL) {
        goto LCleanup;
    }

    bstrClassName = SysAllocString(L"Win32_PNPEntity");
    if (bstrClassName == NULL) {
        goto LCleanup;
    }

    bstrDeviceID = SysAllocString(L"DeviceID");
    if (bstrDeviceID == NULL) {
        goto LCleanup;
    }

    // Connect to WMI
    hr = pIWbemLocator->ConnectServer(bstrNamespace, NULL, NULL, 0L, 0L, NULL, NULL, &pIWbemServices);
    if (FAILED(hr) || pIWbemServices == NULL) {
        goto LCleanup;
    }

    // Switch security level to IMPERSONATE.
    CoSetProxyBlanket(pIWbemServices, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, NULL, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, NULL,
                      EOAC_NONE);

    hr = pIWbemServices->CreateInstanceEnum(bstrClassName, 0, NULL, &pEnumDevices);
    if (FAILED(hr) || pEnumDevices == NULL) {
        goto LCleanup;
    }

    // Loop over all devices
    for (;;) {
        // Get 20 at a time
        hr = pEnumDevices->Next(10000, 20, pDevices, &uReturned);
        if (FAILED(hr)) {
            goto LCleanup;
        }
        if (uReturned == 0) {
            break;
        }

        for (iDevice = 0; iDevice < uReturned; iDevice++) {
            // For each device, get its device ID
            hr = pDevices[iDevice]->Get(bstrDeviceID, 0L, &var, NULL, NULL);
            if (SUCCEEDED(hr) && var.vt == VT_BSTR && var.bstrVal != NULL) {
                // Check if the device ID contains "IG_".  If it does, then it's an XInput device
                // This information can not be found from DirectInput

                if (wcsstr(var.bstrVal, L"IG_")) {
                    // If it does, then get the VID/PID from var.bstrVal
                    DWORD dwPid = 0;
                    DWORD dwVid = 0;

                    WCHAR *strVid = wcsstr(var.bstrVal, L"VID_");

                    if (strVid && swscanf(strVid, L"VID_%4X", &dwVid) != 1) {
                        dwVid = 0;
                    }

                    WCHAR *strPid = wcsstr(var.bstrVal, L"PID_");

                    if (strPid && swscanf(strPid, L"PID_%4X", &dwPid) != 1) {
                        dwPid = 0;
                    }

                    // Compare the VID/PID to the DInput device
                    DWORD dwVidPid = MAKELONG(dwVid, dwPid);
                    if (dwVidPid == pGuidProductFromDirectInput->Data1) {
                        bIsXinputDevice = true;
                        goto LCleanup;
                    }
                }
            }
            SAFE_RELEASE(pDevices[iDevice]);
        }
    }

LCleanup:
    if (bstrNamespace) {
        SysFreeString(bstrNamespace);
    }
    if (bstrDeviceID) {
        SysFreeString(bstrDeviceID);
    }
    if (bstrClassName) {
        SysFreeString(bstrClassName);
    }
    for (iDevice = 0; iDevice < 20; iDevice++) {
        SAFE_RELEASE(pDevices[iDevice]);
    }
    SAFE_RELEASE(pEnumDevices);
    SAFE_RELEASE(pIWbemLocator);
    SAFE_RELEASE(pIWbemServices);

    if (bCleanupCOM) {
        CoUninitialize();
    }

    return bIsXinputDevice;
}

CD3DInput nu_keyboard_owner;

void PcTranslatePs2Pad(NUPAD *pad, int player);
extern "C" float analogueinput(int key, int player, int less, int more, float speed, int sign);
extern "C" DIJOYSTATE2 *NuPCReadPadValues(int pad);
extern "C" DIMOUSESTATE *NuPCReadMouse(void);
static void FUN_00598560(const char *format, ...);
static int FUN_0059a450(unsigned char input, unsigned char test);
static int FUN_0059a530(unsigned char input, unsigned char test);
static int FUN_0059a5c0(unsigned char pad, unsigned char input, unsigned char test);

/* The size and place of these are the original's; what they are for shows in the code below. */
int g_unk0369c9dc;
float g_unk0369c9e0;
char *g_unk0369cae8;
DIMOUSESTATE g_unk0369caec;
NUPAD g_unk0369cb00[2];
float g_unk0369cc58;
HWND g_unk0369cc5c;
int g_unk0369cc64;
HINSTANCE g_unk0369cc68;
int g_unk0369cc74;
int g_unk0369cc78;
int g_unk0369cc7c;
int g_unk0369cc80;
int g_unk0369cc84;
int g_unk0369cc88;
char *g_unk0369cc8c;
DIMOUSESTATE *g_unk0369cc90;
int g_unk0369cc94[2];
DIDEVCAPS g_unk0369cca0[2];
DIDEVCAPS g_unk0369ccf8;
DIJOYSTATE2 *g_unk0369cd24[2];
int g_unk0065db88 = -1;
int g_unk0065db90[64] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                         1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
int g_unk0065dc90 = 24;
int g_unk0065dc98[48] = {30,  32,  17,  31,  57, 6,  15, 20, 34, 22, 36, 37, 38, 49,  50, 24, 2, 3, 4,  5,  5, 5, 5, 5,
                         203, 205, 200, 208, 75, 76, 77, 72, 73, 71, 79, 80, 81, 156, 82, 55, 8, 9, 10, 11, 5, 5, 5, 5};

/* A data format of four axes and twelve buttons, not used. */
static DIOBJECTDATAFORMAT g_unk0065dd58[16] = {
    {&GUID_XAxis, 0, DIDFT_AXIS | DIDFT_ANYINSTANCE, 0},     {&GUID_YAxis, 4, DIDFT_AXIS | DIDFT_ANYINSTANCE, 0},
    {&GUID_ZAxis, 8, DIDFT_AXIS | DIDFT_ANYINSTANCE, 0},     {&GUID_Slider, 12, DIDFT_AXIS | DIDFT_ANYINSTANCE, 0},
    {&GUID_Button, 16, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0}, {&GUID_Button, 17, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0},
    {&GUID_Button, 18, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0}, {&GUID_Button, 19, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0},
    {&GUID_Button, 20, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0}, {&GUID_Button, 21, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0},
    {&GUID_Button, 22, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0}, {&GUID_Button, 23, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0},
    {&GUID_Button, 24, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0}, {&GUID_Button, 25, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0},
    {&GUID_Button, 26, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0}, {&GUID_Button, 27, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0},
};
static DIDATAFORMAT g_unk0065de58 = {sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), DIDF_ABSAXIS, 28, 16, g_unk0065dd58};
int g_unk0065de70 = -1;
int g_unk0065de74 = -1;
float g_unk0065de78 = 45.0f;
extern "C" {
    int pc_app_active = 1;
}

/* Takes a pad into the list: an XInput pad, or a joystick or game pad. */
BOOL CALLBACK DIEnumDevicesCallback(const DIDEVICEINSTANCEA *instance, void *ref) {
    if (nu_keyboard_owner.pad_count == 2) {
        return DIENUM_CONTINUE;
    }
    if (IsXInputDevice(&instance->guidProduct)) {
        memcpy(&nu_keyboard_owner.pad_instance[nu_keyboard_owner.pad_count], instance, sizeof(DIDEVICEINSTANCEA));
        nu_keyboard_owner.pad_guid[nu_keyboard_owner.pad_count] = nu_keyboard_owner.pad_instance[nu_keyboard_owner.pad_count].guidInstance;
        nu_keyboard_owner.pad_status[nu_keyboard_owner.pad_count] = 0;
        nu_keyboard_owner.pad_is_xinput[nu_keyboard_owner.pad_count] = 1;
        nu_keyboard_owner.pad_count++;
        return DIENUM_CONTINUE;
    }
    switch (instance->dwDevType & 0xff) {
        case DI8DEVTYPE_JOYSTICK:
        case DI8DEVTYPE_GAMEPAD:
            memcpy(&nu_keyboard_owner.pad_instance[nu_keyboard_owner.pad_count], instance, sizeof(DIDEVICEINSTANCEA));
            nu_keyboard_owner.pad_guid[nu_keyboard_owner.pad_count] =
                nu_keyboard_owner.pad_instance[nu_keyboard_owner.pad_count].guidInstance;
            nu_keyboard_owner.pad_status[nu_keyboard_owner.pad_count] = 0;
            nu_keyboard_owner.pad_is_xinput[nu_keyboard_owner.pad_count] = 0;
            nu_keyboard_owner.pad_count++;
            break;
    }
    return DIENUM_CONTINUE;
}

/* Counts the joysticks and game pads. */
BOOL CALLBACK DICountDevicesCallback(const DIDEVICEINSTANCEA *instance, void *ref) {
    if (nu_keyboard_owner.pad_found == 2) {
        return DIENUM_STOP;
    }
    switch (instance->dwDevType & 0xff) {
        case DI8DEVTYPE_JOYSTICK:
        case DI8DEVTYPE_GAMEPAD:
            nu_keyboard_owner.pad_found++;
            break;
    }
    return DIENUM_CONTINUE;
}

/* Forgets the devices. */
void CD3DInput::nullify() {
    int i;

    dinput = NULL;
    keyboard = NULL;
    pad_device[0] = NULL;
    pad_device[1] = NULL;
    mouse_device = NULL;
    pad_count = 0;
    for (i = 0; i < 2; i++) {
        memset(&pad_state[i], 0, sizeof(DIJOYSTATE2));
    }
    for (i = 0; i < 4; i++) {
        memset(&xinput_state[i], 0, sizeof(XINPUT_STATE));
    }
    detection_interval = -1.0f;
    detection_count = -1;
    detection_timer = -1.0f;
}

/* Gives the devices back. */
void CD3DInput::Release() {
    if (pad_device[0] != NULL) {
        pad_device[0]->Unacquire();
        pad_device[0]->Release();
        pad_device[0] = NULL;
    }
    if (pad_device[1] != NULL) {
        pad_device[1]->Unacquire();
        pad_device[1]->Release();
        pad_device[1] = NULL;
    }
    if (keyboard != NULL) {
        keyboard->Unacquire();
        keyboard->Release();
        keyboard = NULL;
    }
    if (mouse_device != NULL) {
        mouse_device->Unacquire();
        mouse_device->Release();
        mouse_device = NULL;
    }
    if (dinput != NULL) {
        dinput->Release();
        dinput = NULL;
    }
}

/* Opens the pads, the keyboard and the mouse. */
void CD3DInput::Initialize(HWND hwnd, HINSTANCE instance) {
    HRESULT hr;
    DIPROPDWORD mode;

    g_unk0369cc5c = hwnd;
    g_unk0369cc68 = instance;
    DirectInput8Create(instance, DIRECTINPUT_VERSION, IID_IDirectInput8A, (void **)&dinput, NULL);
    nu_keyboard_owner.pad_status[0] = 1;
    nu_keyboard_owner.pad_status[1] = 1;
    dinput->EnumDevices(DI8DEVCLASS_GAMECTRL, DIEnumDevicesCallback, NULL, DIEDFL_ATTACHEDONLY);
    if (pad_count > 0) {
        hr = dinput->CreateDevice(pad_guid[0], &pad_device[0], NULL);
        hr = pad_device[0]->SetDataFormat(&c_dfDIJoystick2);
        hr = pad_device[0]->SetCooperativeLevel(hwnd, DISCL_EXCLUSIVE | DISCL_BACKGROUND);
        hr = pad_device[0]->Acquire();
    }
    if (pad_count > 1) {
        hr = dinput->CreateDevice(pad_guid[1], &pad_device[1], NULL);
        hr = pad_device[1]->SetDataFormat(&c_dfDIJoystick2);
        hr = pad_device[1]->SetCooperativeLevel(hwnd, DISCL_EXCLUSIVE | DISCL_BACKGROUND);
        hr = pad_device[1]->Acquire();
    }
    hr = dinput->CreateDevice(GUID_SysKeyboard, &keyboard, NULL);
    hr = keyboard->SetCooperativeLevel(hwnd, DISCL_NONEXCLUSIVE | DISCL_NOWINKEY);
    hr = keyboard->SetDataFormat(&c_dfDIKeyboard);
    hr = keyboard->Acquire();
    hr = dinput->CreateDevice(GUID_SysMouse, &mouse_device, NULL);
    hr = mouse_device->SetCooperativeLevel(hwnd, DISCL_NONEXCLUSIVE);
    hr = mouse_device->SetDataFormat(&c_dfDIMouse);
    mode.diph.dwHeaderSize = sizeof(DIPROPHEADER);
    mode.diph.dwSize = sizeof(DIPROPDWORD);
    mode.diph.dwHow = DIPH_DEVICE;
    mode.diph.dwObj = 0;
    mode.dwData = DIPROPAXISMODE_ABS;
    hr = mouse_device->SetProperty(DIPROP_AXISMODE, &mode.diph);
    hr = mouse_device->Acquire();
    MapDefaultKeys();
    SetPlayerInput(INPUTDEVICE_2, INPUTDEVICE_0);
    nu_keyboard_owner.PadStatus(0);
    nu_keyboard_owner.PadStatus(1);
    detection_interval = -1.0f;
    detection_count = -1;
    detection_timer = -1.0f;
}

/* Looks for a pad that was plugged in since. */
void CD3DInput::ReInitialize() {
    int count = pad_count;

    if (pad_count == 2) {
        return;
    }
    pad_found = 0;
    dinput->EnumDevices(DI8DEVCLASS_GAMECTRL, DICountDevicesCallback, NULL, DIEDFL_ATTACHEDONLY);
    if (pad_found == count) {
        return;
    }
    pad_count = 0;
    dinput->EnumDevices(DI8DEVCLASS_GAMECTRL, DIEnumDevicesCallback, NULL, DIEDFL_ATTACHEDONLY);
    if (pad_count > 0) {
        dinput->CreateDevice(pad_guid[0], &pad_device[0], NULL);
        pad_device[0]->SetDataFormat(&c_dfDIJoystick2);
        pad_device[0]->SetCooperativeLevel(g_unk0369cc5c, DISCL_EXCLUSIVE | DISCL_BACKGROUND);
        pad_device[0]->Acquire();
    }
    if (pad_count > 1) {
        dinput->CreateDevice(pad_guid[1], &pad_device[1], NULL);
        pad_device[1]->SetDataFormat(&c_dfDIJoystick2);
        pad_device[1]->SetCooperativeLevel(g_unk0369cc5c, DISCL_EXCLUSIVE | DISCL_BACKGROUND);
        pad_device[1]->Acquire();
    }
}

/* Asks a pad whether it is there: 1 when that has changed since the last time. */
int CD3DInput::PadStatus(int pad) {
    DWORD result;
    int change;
    int dev_status;
    XINPUT_STATE state;

    change = 0;
    dev_status = 1;
    if (pad < pad_count) {
        if (nu_keyboard_owner.pad_is_xinput[pad]) {
            result = XInputGetState(pad, &state);
            if (result == ERROR_DEVICE_NOT_CONNECTED) {
                dev_status = 1;
            } else if (result == ERROR_SUCCESS) {
                dev_status = 0;
            }
        } else {
            dev_status = dinput->GetDeviceStatus(nu_keyboard_owner.pad_guid[pad]);
        }
    }
    nu_keyboard_owner.pad_status[pad] = dev_status;
    if (g_unk0369cc94[pad] != dev_status) {
        g_unk0369cc94[pad] = dev_status;
        change = 1;
    }
    return change;
}

/* Reads the keyboard: the keys, those that went down, and the last of them. */
char *CD3DInput::ReadKey() {
    HRESULT hr;
    char *old_key;
    char *key;
    int i;

    hr = keyboard->Poll();
    if (FAILED(hr)) {
        hr = keyboard->Acquire();
        if (FAILED(hr)) {
            return NULL;
        }
        hr = keyboard->Poll();
    }
    keyboard->GetDeviceState(sizeof(keys), keys);
    key_current = 0;
    key = keys;
    old_key = keys_previous;
    for (i = 0; i < 256; i++) {
        key[256] = *key & (*key ^ *old_key);
        *old_key = *key;
        if (*key) {
            key_last = i;
            key_current = i;
        }
        key++;
        old_key++;
    }
    return keys;
}

/* Reads a pad. An XInput pad's state stays in xinput_state. Nothing uses `spare`, whose size the
 * original's frame shows. */
DIJOYSTATE2 *CD3DInput::ReadPad(int pad) {
    int spare[9];
    DWORD result;
    DIDEVCAPS caps;
    HRESULT hr;

    if (pad >= pad_count) {
        FUN_00598560("no pad to poll");
    }
    nu_keyboard_owner.pad_status[pad] = 1;
    if (nu_keyboard_owner.pad_is_xinput[pad]) {
        result = XInputGetState(pad, &xinput_state[pad]);
        if (result == ERROR_SUCCESS) {
            nu_keyboard_owner.pad_status[pad] = 0;
        } else {
            nu_keyboard_owner.pad_status[pad] = 1;
        }
        return NULL;
    }
    hr = pad_device[pad]->Poll();
    if (FAILED(hr)) {
        nu_keyboard_owner.PadStatus(pad);
        caps.dwSize = sizeof(DIDEVCAPS);
        hr = pad_device[pad]->GetCapabilities(&caps);
        if (!(caps.dwFlags & DIDC_ATTACHED)) {
            return NULL;
        }
        hr = pad_device[pad]->Acquire();
        if (hr != S_FALSE) {
            pad_device[pad]->Acquire();
            return NULL;
        }
    }
    hr = pad_device[pad]->GetDeviceState(sizeof(DIJOYSTATE2), &pad_state[pad]);
    if (hr == DI_OK) {
        nu_keyboard_owner.pad_status[pad] = 0;
    }
    return &pad_state[pad];
}

/* Printed a message in a debug build. */
static void FUN_00598560(const char *format, ...) {
}

/* What a pad can do, or NULL when it is not there. */
DIDEVCAPS *CD3DInput::ReadPadCaps(int pad) {
    HRESULT hr;

    if (pad >= pad_count) {
        FUN_00598560("no pad to poll");
    }
    g_unk0369cca0[pad].dwSize = sizeof(DIDEVCAPS);
    hr = pad_device[pad]->GetCapabilities(&g_unk0369cca0[pad]);
    if (!(g_unk0369cca0[pad].dwFlags & DIDC_ATTACHED)) {
        return NULL;
    }
    return &g_unk0369cca0[pad];
}

/* Reads the mouse. */
DIMOUSESTATE *CD3DInput::ReadMouse() {
    HRESULT hr;

    if (mouse_device == NULL) {
        return NULL;
    }
    hr = mouse_device->Poll();
    if (FAILED(hr)) {
        mouse_device->Acquire();
        return NULL;
    }
    hr = mouse_device->GetDeviceState(sizeof(DIMOUSESTATE), &mouse_state);
    return &mouse_state;
}

/* What the mouse can do. */
DIDEVCAPS *CD3DInput::MouseCaps() {
    HRESULT hr;
    bool wheel;

    g_unk0369ccf8.dwSize = sizeof(DIDEVCAPS);
    hr = mouse_device->GetCapabilities(&g_unk0369ccf8);
    wheel = (g_unk0369ccf8.dwFlags & DIDC_ATTACHED) && g_unk0369ccf8.dwAxes > 2 ? true : false;
    return &g_unk0369ccf8;
}

/* Chooses the devices of the two players. */
void CD3DInput::SetPlayerInput(INPUTDEVICE player1, INPUTDEVICE player2) {
    player_input[0] = player1;
    player_input[1] = player2;
}

/* The keys a game starts with. */
void CD3DInput::MapDefaultKeys() {
    default_keys1[0] = 0x17;
    default_keys1[1] = 0x24;
    default_keys1[2] = 0x25;
    default_keys1[3] = 0x26;
    default_keys1[4] = 0x39;
    default_keys1[5] = 0x1c;
    default_keys1[6] = 0x2f;
    default_keys1[7] = 0x30;
    default_keys1[8] = 0x31;
    default_keys1[9] = 0x32;
    default_keys1[10] = 0x11;
    default_keys1[11] = 0x1f;
    default_keys1[12] = 0x1e;
    default_keys1[13] = 0x20;
    default_keys1_extra[0] = 0x2f;
    default_keys1_extra[1] = 0x31;
    default_keys2[0] = 0x17;
    default_keys2[1] = 0x24;
    default_keys2[2] = 0x25;
    default_keys2[3] = 0x26;
    default_keys2[4] = 0x39;
    default_keys2[5] = 0x1c;
    default_keys2[6] = 0x10;
    default_keys2[7] = 0x10;
    default_keys2[8] = 0x10;
    default_keys2[9] = 0x10;
    default_keys2[10] = 0x11;
    default_keys2[11] = 0x1f;
    default_keys2[12] = 0x1e;
    default_keys2[13] = 0x20;
    default_keys2_extra[0] = 0x2f;
    default_keys2_extra[1] = 0x31;
    default_keys2[14] = 1;
}

/* Looks for new pads count times, interval apart. */
void CD3DInput::ResetDetectionTimer(float interval, int count) {
    detection_interval = interval;
    detection_count = count;
    detection_timer = detection_interval;
}

/* Lets go of everything on a pad. */
extern "C" void ResetPad(NUPAD *pad) {
    pad->stage = 0;
    pad->analogue_sticks = 0;
    pad->analogue_buttons = 0;
    pad->valid = 0;
    pad->id = 0;
    pad->old_read_id = 0;
    pad->oldpaddata = 0;
    pad->paddata_dbr = 0;
    pad->paddata_db = 0;
    pad->paddata = 0;
    pad->rdy = 0;
    pad->rdx = 0;
    pad->ldy = 0;
    pad->ldx = 0;
    pad->l_ny = 0.0f;
    pad->l_nx = 0.0f;
    pad->r_ny = 0.0f;
    pad->r_nx = 0.0f;
    pad->l_alg_y = 0x80;
    pad->l_alg_x = 0x80;
    pad->r_alg_y = 0x80;
    pad->r_alg_x = 0x80;
    pad->l_algpad_d = 0;
    pad->l_algpad_u = 0;
    pad->l_algpad_l = 0;
    pad->l_algpad_r = 0;
    pad->r_algpad_l = 0;
    pad->r_algpad_d = 0;
    pad->r_algpad_r = 0;
    pad->r_algpad_u = 0;
    pad->r2_alg = 0;
    pad->l2_alg = 0;
    pad->r1_alg = 0;
    pad->l1_alg = 0;
}

/* Says which of the two players has a pad. */
extern "C" void NuPCActivePads(int pad1, int pad2, int keyboard) {
    g_unk0369cc84 = pad1;
    g_unk0369cc88 = pad2;
    g_unk0065de70 = keyboard;
    if (g_unk0369cc84 != 0 && g_unk0369cc88 == 0) {
        g_unk0065de74 = 0;
    } else if (g_unk0369cc84 == 0 && g_unk0369cc88 != 0) {
        g_unk0065de74 = 1;
    } else if (g_unk0369cc84 != 0 && g_unk0369cc88 != 0) {
        g_unk0065de74 = 0;
    }
}

/* Reads a player's pad, looking for new ones now and then. */
extern "C" int NuPCReadPad(NUPAD *pad, int unused) {
    int a = 0;
    int db = 0;

    if (pad->slot == 0 && nu_keyboard_owner.detection_count > 0 && nu_keyboard_owner.detection_timer > 0.0f) {
        if (nu_keyboard_owner.detection_timer < FRAMETIME) {
            nu_keyboard_owner.ReInitialize();
            nu_keyboard_owner.detection_count--;
            nu_keyboard_owner.detection_timer = nu_keyboard_owner.detection_interval;
        }
        nu_keyboard_owner.detection_timer -= FRAMETIME;
    }
    pad->pad[10] = 0;
    if (pad->slot == 0) {
        PcTranslatePs2Pad(pad, 0);
    } else if (pad->slot == 1) {
        PcTranslatePs2Pad(pad, 1);
    }
    return 1;
}

/* Reads a player's pad, in a menu or not: 1 when the pad was plugged in or pulled out. */
extern "C" int NuPCReadPad_Ex(NUPAD *pad, int menu) {
    int a = 0;
    int db = 0;

    db = nu_keyboard_owner.PadStatus(pad->slot);
    g_unk0065db88 = menu;
    pad->pad[10] = 0;
    if (pad->slot == 0) {
        PcTranslatePs2Pad(pad, 0);
    } else if (pad->slot == 1) {
        PcTranslatePs2Pad(pad, 1);
    }
    return db;
}

/* The directions of a hat, given in hundredths of a degree. */
int dopov(int pov) {
    int bits;

    if (pov < 0) {
        return 0;
    }
    bits = 0;
    if (pov < 4600) {
        bits = 1;
    }
    if (pov > 31000) {
        bits = 1;
    }
    if (pov >= 4400 && pov < 13510) {
        bits += 8;
    }
    if (pov >= 13500 && pov <= 23000) {
        bits += 2;
    }
    if (pov > 22000 && pov <= 31500) {
        bits += 4;
    }
    return bits;
}

/* A stick axis without its dead zone. */
int deadzone(int v) {
    if ((v -= 0x80) >= 0) {
        if (v > 22) {
            return ((v - 22) << 7) / 106 + 0x80;
        }
    } else {
        if (v < -22) {
            return ((v + 22) << 7) / 106 + 0x80;
        }
    }
    return 0x80;
}

/* An input of a pad as an axis from 0 to 255. */
int getanalogue(DIJOYSTATE2 *state, int input, int sign) {
    int value;
    int pov;

    if (state == NULL) {
        return 0;
    }
    value = 0;
    if (input < 4) {
        if (input < 2) {
            value = state->lX >> 8;
        } else {
            value = state->lY >> 8;
        }
    } else if (input < 8) {
        if (input < 6) {
            value = state->lRz >> 8;
        } else {
            value = state->rglSlider[0] >> 8;
        }
    } else if (input < 12) {
        value = 0x80;
        pov = dopov(state->rgdwPOV[0]);
        switch (input) {
            case 8:
                if (pov & 4) {
                    value = 0;
                }
                break;
            case 9:
                if (pov & 8) {
                    value = 255;
                }
                break;
            case 10:
                if (pov & 1) {
                    value = 0;
                }
                break;
            case 11:
                if (pov & 2) {
                    value = 255;
                }
                break;
            default:
                value = 0x80;
                break;
        }
    } else if (input < 16) {
        if (input < 14) {
            value = state->rglSlider[0] >> 8;
        } else {
            value = state->rglSlider[1] >> 8;
        }
    } else if (sign >= 0) {
        value = state->rgbButtons[input - 16] + 0x7f;
    } else {
        value = state->rgbButtons[input - 16] * -1 + 0x80;
    }
    if (value < 0) {
        return 0;
    }
    return value;
}

/* Whether an input of a pad is pushed. */
int getdigital(DIJOYSTATE2 *state, int input) {
    int slider;
    int hat;
    int value;

    if (state == NULL) {
        return 0;
    }
    value = 0;
    if (input < 8) {
        switch (input) {
            case 0:
                if (state->lY < 12000) {
                    value = 1;
                }
                break;
            case 1:
                if (state->lY > 52000) {
                    value = 1;
                }
                break;
            case 2:
                if (state->lX < 12000) {
                    value = 1;
                }
                break;
            case 3:
                if (state->lX > 52000) {
                    value = 1;
                }
                break;
            case 4:
                if (state->lRz < 12000) {
                    value = 1;
                }
                break;
            case 5:
                if (state->lRz > 52000) {
                    value = 1;
                }
                break;
            case 6:
                if (state->lZ < 12000) {
                    value = 1;
                }
                break;
            case 7:
                if (state->lZ > 52000) {
                    value = 1;
                }
                break;
        }
    } else if (input < 12) {
        hat = dopov(state->rgdwPOV[0]);
        switch (input) {
            case 8:
                if (hat & 4) {
                    value = 1;
                }
                break;
            case 9:
                if (hat & 8) {
                    value = 1;
                }
                break;
            case 10:
                if (hat & 1) {
                    value = 1;
                }
                break;
            case 11:
                if (hat & 2) {
                    value = 1;
                }
                break;
        }
    } else if (input < 16) {
        slider = input - 12;
        if ((input & 2) == 0) {
            if (state->rglSlider[slider & 1] < 12000) {
                value = 1;
            }
        } else {
            if (state->rglSlider[slider & 1] > 52000) {
                value = 1;
            }
        }
    } else {
        value = state->rgbButtons[input - 16];
    }
    return value > 0;
}

/* Whether one of the 24 keys of a table is an input of a pad. */
int checkpad(int pad, int *table) {
    int end;
    int i;

    pad = (pad << 8) + 256;
    end = pad + 256;
    for (i = 0; i < 24; i++) {
        if (*table >= pad && *table < end) {
            return 1;
        }
    }
    return 0;
}

/* The state of the keys. */
extern "C" char *GetKeyBoardBuffer(void) {
    return g_unk0369cae8;
}

/* Whether a key is down; in a menu the keys that move the cursor do not count. */
int menukeys(int key) {
    if (g_unk0065db88 == -1) {
        return NuKeyboard(key);
    }
    if (key == DIK_RETURN) {
        return 0;
    }
    if (key == DIK_UP) {
        return 0;
    }
    if (key == DIK_DOWN) {
        return 0;
    }
    if (key == DIK_LEFT) {
        return 0;
    }
    if (key == DIK_RIGHT) {
        return 0;
    }
    return NuKeyboard(key);
}

/* Whether an input is pushed on one of the pads. */
int getdpad(int input) {
    DIJOYSTATE2 *pad1;
    DIMOUSESTATE *mouse;
    int val;
    DIJOYSTATE2 *pad0;

    val = 0;
    val = 0;
    if (nu_keyboard_owner.pad_status[0] == 0) {
        pad0 = NuPCReadPadValues(0);
        val = getdigital(pad0, input);
    }
    if (nu_keyboard_owner.pad_status[1] != 0) {
        pad1 = NuPCReadPadValues(1);
        val |= getdigital(pad1, input);
    }
    return val;
}

/* Whether a key, a mouse button or an input of a pad is pushed. */
extern "C" int digitalinput(int key) {
    DIJOYSTATE2 *pad1;
    DIMOUSESTATE *mouse;
    int val;
    DIJOYSTATE2 *pad0;

    val = 0;
    if (key < 238) {
        if (menukeys(key)) {
            val = 1;
        }
    } else if (key < 246) {
        mouse = NuPCReadMouse();
        val = 0;
        if (mouse != NULL) {
            switch (key) {
                case 243:
                    val = mouse->rgbButtons[0];
                    break;
                case 244:
                    val = mouse->rgbButtons[1];
                    break;
                case 245:
                    val = mouse->rgbButtons[2];
                    break;
            }
            if (val != 0) {
                val = 1;
            }
        }
    } else if (key < 279) {
        if (nu_keyboard_owner.pad_status[0] != 0) {
            val = 0;
        } else {
            pad0 = NuPCReadPadValues(0);
            val = getdigital(pad0, key - 247);
        }
    } else {
        if (nu_keyboard_owner.pad_status[1] != 0) {
            val = 0;
        } else {
            pad1 = NuPCReadPadValues(1);
            val = getdigital(pad1, key - 280);
        }
    }
    return val;
}

/* Nothing on the PC. */
void UniversalControllerToNuPad(int pad) {
}

/* A stick axis of XInput as one from 0 to 255. */
int ScaleAndClamp(int v) {
    v = (v << 7) * 33 / 0x100000;
    if (v < -128) {
        v = -128;
    }
    if (v > 127) {
        v = 127;
    }
    return v + 0x80;
}

/* Fills a pad in as if it were a PS2 one, from the controls of the player. */
void PcTranslatePs2Pad(NUPAD *pad, int player) {
    float x;
    float y;
    DIJOYSTATE2 *p0;
    int loop;
    int index;
    int use_xinput;
    int *table;
    int val;
    DIJOYSTATE2 *state1;
    int normal;
    unsigned int data;
    WORD wButtons;
    int ch;

    data = 0;
    normal = 1;
    use_xinput = 0;
    index = pad->slot;
    if (nu_keyboard_owner.pad_status[index] == 0) {
        use_xinput = nu_keyboard_owner.pad_is_xinput[index];
    }
    table = (int *)PcCtlPickTable(player, nu_keyboard_owner.pad_status[0], nu_keyboard_owner.pad_status[1]);
    pad->valid = 1;
    pad->l_rx = 1.0f;
    pad->l_dx = 0.1f;
    pad->l_ry = 1.0f;
    pad->l_dy = 0.1f;
    pad->r_rx = 1.0f;
    pad->r_dx = 0.1f;
    pad->r_ry = 1.0f;
    pad->r_dy = 0.1f;
    p0 = NuPCReadPadValues(0);
    state1 = NuPCReadPadValues(1);
    FUN_005aa6c0(&x, &y);
    g_unk0369c9e0 = x;
    g_unk0369cc58 = y;
    pad->l_alg_x = 0x80;
    pad->l_alg_y = 0x80;
    pad->r_alg_x = 0x80;
    pad->r_alg_y = 0x80;
    if (g_unk0369cc70) {
        for (loop = 0; loop < g_unk0065dc90; loop++) {
            if (g_unk0065db90[loop] == 0) {
                table[loop] = -1;
            }
        }
    }
    if (normal == 1) {
        if (use_xinput) {
            pad->l_alg_x = ScaleAndClamp(nu_keyboard_owner.xinput_state[index].Gamepad.sThumbLX);
            pad->l_alg_y = 255 - ScaleAndClamp(nu_keyboard_owner.xinput_state[index].Gamepad.sThumbLY);
        } else {
            if (table[0] >= 0) {
                pad->l_alg_x = (unsigned char)analogueinput(table[0], player, table[0], table[1], x, -1);
            }
            if (table[1] >= 0 && pad->l_alg_x == 0x80) {
                pad->l_alg_x = (unsigned char)analogueinput(table[1], player, table[0], table[1], x, 1);
            }
            if (table[2] >= 0) {
                pad->l_alg_y = (unsigned char)analogueinput(table[2], player, table[0], table[1], y, -1);
            }
            if (table[3] >= 0 && pad->l_alg_y == 0x80) {
                pad->l_alg_y = (unsigned char)analogueinput(table[3], player, table[0], table[1], y, 1);
            }
        }
        pad->ldx = pad->l_alg_x - 0x80;
        pad->ldy = pad->l_alg_y - 0x80;
        pad->l_nx = ((float)pad->l_alg_x - 128.0f) * 1.0f / 128.0f;
        pad->l_ny = -((float)pad->l_alg_y - 128.0f) * 1.0f / 128.0f;
        pad->rdx = pad->r_alg_x - 0x80;
        pad->rdy = pad->r_alg_y - 0x80;
        pad->r_nx = ((float)pad->r_alg_x - 128.0f) * 1.0f / 128.0f;
        pad->r_ny = -((float)pad->r_alg_y - 128.0f) * 1.0f / 128.0f;
        data = 0;
        pad->r_algpad_u = 0;
        pad->r_algpad_d = 0;
        pad->r_algpad_l = 0;
        pad->r_algpad_r = 0;
        pad->l_algpad_u = 0;
        pad->l_algpad_d = 0;
        pad->l_algpad_l = 0;
        pad->l_algpad_r = 0;
        if (use_xinput) {
            wButtons = nu_keyboard_owner.xinput_state[index].Gamepad.wButtons;
            if (wButtons & XINPUT_GAMEPAD_START) {
                data |= 0x800;
            }
            if (wButtons & XINPUT_GAMEPAD_BACK) {
                data |= 0x100;
            }
            if (wButtons & XINPUT_GAMEPAD_DPAD_UP) {
                data |= 0x1000;
            }
            if (wButtons & XINPUT_GAMEPAD_DPAD_DOWN) {
                data |= 0x4000;
            }
            if (wButtons & XINPUT_GAMEPAD_DPAD_LEFT) {
                data |= 0x8000;
            }
            if (wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) {
                data |= 0x2000;
            }
            if (wButtons & XINPUT_GAMEPAD_Y) {
                data |= 0x10;
            }
            if (wButtons & XINPUT_GAMEPAD_A) {
                data |= 0x40;
            }
            if (wButtons & XINPUT_GAMEPAD_X) {
                data |= 0x80;
            }
            if (wButtons & XINPUT_GAMEPAD_B) {
                data |= 0x20;
            }
            if (wButtons & XINPUT_GAMEPAD_LEFT_THUMB) {
                data |= 0x200;
            }
            if (wButtons & XINPUT_GAMEPAD_RIGHT_THUMB) {
                data |= 0x400;
            }
            if (wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) {
                data |= 0x4;
            }
            if (wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) {
                data |= 0x8;
            }
            if (nu_keyboard_owner.xinput_state[index].Gamepad.bLeftTrigger > 32) {
                data |= 1;
            }
            if (nu_keyboard_owner.xinput_state[index].Gamepad.bRightTrigger > 32) {
                data |= 2;
            }
        } else {
            if (table[8] >= 0) {
                data |= digitalinput(table[8]) << 4;
            }
            if (table[9] >= 0) {
                data |= digitalinput(table[9]) << 5;
            }
            if (table[10] >= 0) {
                data |= digitalinput(table[10]) << 6;
            }
            if (table[11] >= 0) {
                data |= digitalinput(table[11]) << 7;
            }
            if (data & 0x80) {
                pad->r_algpad_l = 0xff;
            }
            if (data & 0x10) {
                pad->r_algpad_u = 0xff;
            }
            if (data & 0x20) {
                pad->r_algpad_r = 0xff;
            }
            if (data & 0x40) {
                pad->r_algpad_d = 0xff;
            }
            if (table[12] >= 0) {
                data |= digitalinput(table[12]) << 15;
            }
            if (table[13] >= 0) {
                data |= digitalinput(table[13]) << 13;
            }
            if (table[14] >= 0) {
                data |= digitalinput(table[14]) << 12;
            }
            if (table[15] >= 0) {
                data |= digitalinput(table[15]) << 14;
            }
            if (data & 0x8000) {
                pad->l_algpad_l = 0xff;
            }
            if (data & 0x2000) {
                pad->l_algpad_r = 0xff;
            }
            if (data & 0x1000) {
                pad->l_algpad_u = 0xff;
            }
            if (data & 0x4000) {
                pad->l_algpad_d = 0xff;
            }
            pad->l1_alg = 0;
            if (table[16] >= 0) {
                val = digitalinput(table[16]);
                data |= val << 2;
                pad->l1_alg = val * 255;
            }
            pad->l2_alg = 0;
            if (table[17] >= 0) {
                val = 0;
                val = digitalinput(table[17]);
                data |= val;
                if (data) {
                    data |= 0; // Exact, but this spelling is a guess: the original tests the value and stores it again
                }
                pad->l2_alg = val * 255;
            }
            pad->r1_alg = 0;
            if (table[18] >= 0) {
                val = digitalinput(table[18]);
                data |= val << 3;
                pad->r1_alg = val * 255;
            }
            pad->r2_alg = 0;
            if (table[19] >= 0) {
                val = 0;
                val = digitalinput(table[19]);
                data |= val << 1;
                pad->r2_alg = val * 255;
            }
            if (table[20] >= 0) {
                val = digitalinput(table[20]);
                ch = table[20];
                if (g_unk0369c9dc) {
                    /* the return ch has just been used in a menu */
                } else {
                    data |= val << 11;
                }
            }
            if (table[21] >= 0) {
                val = digitalinput(table[21]);
                data |= val << 8;
            }
            if (table[22] >= 0) {
                val = digitalinput(table[22]);
                data |= val << 9;
            }
            if (table[23] >= 0) {
                val = digitalinput(table[23]);
                data |= val << 10;
            }
        }
    }
    if (g_unk0065db88 == -1) {
        if (player == 0 && g_unk0369cc84 != 0) {
            if (NuKeyboard(DIK_ESCAPE)) {
                data |= 0x800;
            }
        } else if (player == 1 && g_unk0369cc88 != 0) {
            if (NuKeyboard(DIK_ESCAPE) && g_unk0369cc84 == 0) {
                data |= 0x800;
            }
        } else if (g_unk0369cc84 == 0 && g_unk0369cc88 == 0) {
            if (NuKeyboard(DIK_ESCAPE)) {
                data |= 0x800;
            }
        }
    }
    if (player == 0 && NuKeyboard(DIK_F1)) {
        data |= 0x800;
    }
    if (player == 1 && NuKeyboard(DIK_F2)) {
        data |= 0x800;
    }
    if (!NuKeyboard(DIK_RETURN)) {
        g_unk0369c9dc = 0;
    }
    if (g_unk0065db88 != -1 &&
        ((g_unk0369cc84 != 0 && g_unk0369cc88 == 0 && player == 0) || (g_unk0369cc84 == 0 && g_unk0369cc88 != 0 && player == 1) ||
         (g_unk0369cc84 != 0 && g_unk0369cc88 != 0 && player == g_unk0065de70) ||
         (g_unk0369cc84 == 0 && g_unk0369cc88 == 0 && g_unk0065de74 == player) ||
         (g_unk0369cc84 == 0 && g_unk0369cc88 == 0 && g_unk0065de74 == -1 && player == 0))) {
        pad->l_algpad_u = 0;
        pad->l_algpad_d = 0;
        if (NuKeyboard_db(DIK_RETURN)) {
            data |= 0x40;
            pad->r_algpad_d = 0xff;
            g_unk0369c9dc = 1;
        }
        if (NuKeyboard(DIK_BACK) || NuKeyboard(DIK_ESCAPE)) {
            data |= 0x20;
            pad->r_algpad_r = 0xff;
        }
        if (NuKeyboard(DIK_UP)) {
            data |= 0x1000;
            pad->l_algpad_u = 0xff;
        }
        if (NuKeyboard(DIK_DOWN)) {
            data |= 0x4000;
            pad->l_algpad_d = 0xff;
        }
        if (NuKeyboard(DIK_LEFT)) {
            data |= 0x8000;
            pad->l_algpad_l = 0xff;
        }
        if (NuKeyboard(DIK_RIGHT)) {
            data |= 0x2000;
            pad->l_algpad_r = 0xff;
        }
        if (getdpad(10)) {
            data |= 0x1000;
            pad->l_algpad_u = 0xff;
        }
        if (getdpad(11)) {
            data |= 0x4000;
            pad->l_algpad_d = 0xff;
        }
    }
    pad->paddata = data;
    pad->paddata_db = (pad->paddata ^ pad->oldpaddata) & pad->paddata;
    pad->oldpaddata = pad->paddata;
    g_unk0369cc64 = g_unk0065db88;
}

/* A key, a mouse button or an input of a pad as an axis from 0 to 255; the mouse's own movement for the player who has it. */
extern "C" float analogueinput(int key, int player, int less, int more, float speed, int sign) {
    DIJOYSTATE2 *pad1;
    DIMOUSESTATE *mouse;
    float val;
    DIJOYSTATE2 *pad0;

    val = 128.0f;
    if (player + 1 == PcMousePlayer && less > -1) {
        if (g_unk0065db88 == -1) {
            if (FUN_005aa0b0() == 0) {
                if (digitalinput(less)) {
                    val = (float)((int)(127.0f * speed) - 0x80);
                } else if (digitalinput(more)) {
                    val = (float)((int)(70.0f * speed) - 0x80);
                } else {
                    val = 128.0f;
                }
            }
            if (FUN_005aa0b0() == 1) {
                val = (float)((int)(127.0f * speed) + 0x80);
            }
        } else {
            val = 128.0f;
        }
    } else if (key < 238) {
        if (menukeys(key)) {
            if (sign < 0) {
                val = 0.0f;
            } else {
                val = 255.0f;
            }
        }
    } else if (key < 246) {
        mouse = NuPCReadMouse();
        val = 0.0f;
        if (mouse != NULL) {
            switch (key) {
                case 243:
                    val = mouse->rgbButtons[0];
                    break;
                case 244:
                    val = mouse->rgbButtons[1];
                    break;
                case 245:
                    val = mouse->rgbButtons[2];
                    break;
            }
            if (val != 0.0f) {
                val = (float)(sign * 127 + 0x80);
            } else {
                val = 128.0f;
            }
        }
    } else if (key < 279) {
        if (nu_keyboard_owner.pad_status[0] != 0) {
            val = 128.0f;
        } else {
            pad0 = NuPCReadPadValues(0);
            val = (float)getanalogue(pad0, key - 247, -1);
        }
    } else {
        if (nu_keyboard_owner.pad_status[1] != 0) {
            val = 128.0f;
        } else {
            pad1 = NuPCReadPadValues(1);
            val = (float)getanalogue(pad1, key - 280, -1);
        }
    }
    return val;
}

/* The first pad. */
extern "C" NUPAD *XbGetWorkingController(void) {
    return &g_unk0369cb00[0];
}

/* One of the two pads. */
extern "C" NUPAD *XbOpenPad(int port) {
    return &g_unk0369cb00[port];
}

/* One of the two pads, set to its number. */
extern "C" NUPAD *PCGetController(int port, int slot) {
    g_unk0369cb00[port].slot = port;
    g_unk0369cb00[port].port = port;
    return &g_unk0369cb00[port];
}

/* Reads the keyboard. */
char *NuPCReadKey2(void) {
    return nu_keyboard_owner.ReadKey();
}

/* The state of the keys, read once a frame. */
char *NuPCReadKeys2(void) {
    if (g_unk0369cc80 == 0) {
        g_unk0369cc8c = nu_keyboard_owner.ReadKey();
        g_unk0369cc80 = 1;
    }
    return g_unk0369cc8c;
}

/* The same for C. */
extern "C" char *NuPCReadKeys2_c(void) {
    return NuPCReadKeys2();
}

/* The state of the keys if this frame has not read them yet. */
char *NuReadPCKeys(void) {
    if (g_unk0369cc80 == 0) {
        g_unk0369cc8c = nu_keyboard_owner.ReadKey();
        g_unk0369cc80 = 1;
        return g_unk0369cc8c;
    }
    return NULL;
}

/* Reads a pad: NULL when there is none. */
extern "C" DIJOYSTATE2 *NuPCReadPadValues(int pad) {
    int bit;

    if (pad >= nu_keyboard_owner.pad_count) {
        return NULL;
    }
    bit = 1 << pad;
    if (TRUE) { // Exact, but this spelling is a guess: the original tests a constant
        g_unk0369cc74 |= bit;
        g_unk0369cd24[pad] = nu_keyboard_owner.ReadPad(pad);
    }
    return g_unk0369cd24[pad];
}

/* The same. */
extern "C" DIJOYSTATE2 *NuPCReadPadValue(int pad) {
    return NuPCReadPadValues(pad);
}

/* What a pad can do: NULL when there is none. */
extern "C" DIDEVCAPS *NuPCReadPadCaps(int pad) {
    if (pad < nu_keyboard_owner.pad_count) {
        return nu_keyboard_owner.ReadPadCaps(pad);
    }
    return NULL;
}

/* The mouse, read once a frame. */
extern "C" DIMOUSESTATE *NuPCReadMouse(void) {
    if (g_unk0369cc7c == 0) {
        g_unk0369cc7c = 1;
        if (g_unk0369cc90 != NULL) {
            NuMemMove(&g_unk0369caec, g_unk0369cc90, sizeof(DIMOUSESTATE));
        }
        g_unk0369cc90 = nu_keyboard_owner.ReadMouse();
    }
    return g_unk0369cc90;
}

/* The mouse as it was in the last frame. */
extern "C" DIMOUSESTATE *NuPCLastMouse(void) {
    return &g_unk0369caec;
}

/* Takes the controls of the game: 24 inputs for each player. */
extern "C" void NuSetGameControls(void *controls) {
    memcpy(g_unk0065dc98, controls, sizeof(g_unk0065dc98));
}

/* Whether an input of a device (0 the keyboard, 1 the mouse, then the pads) is down (test 1), up (test 2) or changed. */
extern "C" int NudxInput_DeviceState(int device, unsigned char input, unsigned char test) {
    if (device == 0) {
        return FUN_0059a530(input, test);
    } else if (device == 1) {
        return FUN_0059a450(input, test);
    } else {
        return FUN_0059a5c0(device - 2, input, test);
    }
}

/* The same for the mouse: its buttons, then its axes. */
static int FUN_0059a450(unsigned char input, unsigned char test) {
    DIMOUSESTATE *mouse;
    int result;

    result = 1;
    mouse = NuPCReadMouse();
    if (mouse == NULL) {
        return 0;
    }
    if (input < 8) {
        result = 1;
        if (input == 0xffff) {
            /* any input */
        } else {
            if (test & 1) {
                result &= (mouse->rgbButtons[input] & 0x80) != 0;
            }
            if (test & 2) {
                result &= (mouse->rgbButtons[input] & 0x80) == 0;
            }
            if (test & 4) {
                /* a change, which only the pads report */
            }
        }
        return result;
    }
    if (input == 8) {
        return mouse->lX << 2;
    }
    if (input == 9) {
        return mouse->lY << 2;
    }
    if (input == 10) {
        return mouse->lZ << 2;
    }
    return 0;
}

/* The same for the keyboard. */
static int FUN_0059a530(unsigned char input, unsigned char test) {
    int result;
    char *keys;

    result = 1;
    keys = nu_keyboard_owner.ReadKey();
    if (keys == NULL) {
        return 0;
    }
    if (input == 0xffff) {
        /* any input */
    } else {
        if (test & 1) {
            result &= (NuKeyboard(input) & 0x80) != 0;
        }
        if (test & 2) {
            result &= (NuKeyboard(input) & 0x80) == 0;
        }
    }
    return result;
}

/* The same for a pad: its buttons, then its axes. */
static int FUN_0059a5c0(unsigned char pad, unsigned char input, unsigned char test) {
    int result;
    DIJOYSTATE2 *joy;

    if (pad == 0) {
        joy = NuPCReadPadValues(0);
    } else if (pad == 0) {
        joy = NuPCReadPadValues(1);
    } else {
        return 0;
    }
    if (joy == NULL) {
        return 0;
    }
    if (TRUE) { // Exact, but this spelling is a guess: the original tests a constant
        if (input < 10) {
            result = 1;
            if (input == 0xffff) {
                /* any input */
            } else {
                if (test & 1) {
                    result &= (joy->rgbButtons[input] & 0x80) != 0;
                }
                if (test & 2) {
                    result &= (joy->rgbButtons[input] & 0x80) == 0;
                }
                if (test & 4) {
                    result &= (joy->rgbButtons[input] ^ joy->rgbButtons[input]) != 0;
                }
            }
            return result;
        }
        if (input == 10) {
            return joy->lX;
        }
        if (input == 11) {
            return joy->lY;
        }
        if (input == 12) {
            return joy->lZ;
        }
    }
    return 0;
}

/* A new frame: the devices are to be read again. */
void NudxInput_Clearflags(void) {
    g_unk0369cc7c = 0;
    g_unk0369cc80 = 0;
    g_unk0369cc74 = 0;
    g_unk0369cc78 = 0;
}

/* The same for C. */
extern "C" void NudxInput_Clearflags_cdecl(void) {
    NudxInput_Clearflags();
}

/* Nothing on the PC. */
extern "C" void NudxInput_MenuInput(int on) {
}

/* Whether the menu keys are free (-1). */
extern "C" void NudxInput_SetMenuInput(int menu) {
    g_unk0065db88 = menu;
}

/* Takes the table of the inputs in use. */
extern "C" void NudxInput_SetUsageFlags(int *used, int count) {
    memcpy(g_unk0065db90, used, count * 4);
}

WNDCLASSEXA PcWindowClass;

MSG win_message;

extern "C" int PcWindowQuit;
int PcWindowQuit;

int pc_cursor_mode;

#define PC_SET_CURSOR()                                                                                                                    \
    if (pc_cursor_mode == 1) {                                                                                                             \
        SetCursor(PcWindowClass.hCursor);                                                                                                  \
        d3dShowCursor(TRUE);                                                                                                               \
    } else {                                                                                                                               \
        SetCursor(NULL);                                                                                                                   \
        d3dShowCursor(FALSE);                                                                                                              \
    }

/* The game window's messages. */
extern "C" LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
        case WM_ACTIVATE:
            if (LOWORD(wparam) == 0) {
                pc_app_active = 0;
            } else {
                pc_app_active = 1;
                if (!PCDeviceIsAbsent()) {
                    PC_SET_CURSOR();
                }
            }
            break;
        case WM_SIZE:
            break;
        case WM_SETCURSOR:
            if (!PCDeviceIsAbsent()) {
                PC_SET_CURSOR();
            }
            break;
        case WM_SYSKEYDOWN:
            return 1;
        case WM_DEVICECHANGE:
            switch (wparam) {
                case 0x8000: /* DBT_DEVICEARRIVAL */
                    nu_keyboard_owner.ResetDetectionTimer(2.0f, 3);
                    break;
                case 7: /* DBT_DEVNODES_CHANGED */
                    nu_keyboard_owner.ResetDetectionTimer(2.0f, 3);
                    break;
            }
            return 1;
        case WM_KEYDOWN:
            break;
        case WM_CLOSE:
            PcWindowQuit = 1;
            DestroyWindow(window);
            PcShutdown();
            exit(0);
        case WM_DESTROY:
            PcWindowQuit = 1;
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProcA(window, message, wparam, lparam);
    }
    return 0;
}

STICKYKEYS PcStickyKeys = {sizeof(STICKYKEYS), 0};

TOGGLEKEYS PcToggleKeys = {sizeof(TOGGLEKEYS), 0};

FILTERKEYS PcFilterKeys = {sizeof(FILTERKEYS), 0};

/* Lets the floating-point errors of the mask raise exceptions. */
extern "C" void PCUnmaskFloatExceptions(unsigned int mask) {
    unsigned int old = _controlfp(0, 0);
    unsigned int value = old & ~mask;

    _controlfp(value, _MCW_EM);
}

/* Restores the sticky, toggle and filter keys settings (restore true), or turns off their
 * hotkeys where the feature itself is off, so they can't interrupt the game: Microsoft's
 * sample from "Disabling Shortcut Keys in Games". */
extern "C" void SetAccessibility(bool restore) {
    if (restore) {
        STICKYKEYS sk = PcStickyKeys;
        TOGGLEKEYS tk = PcToggleKeys;
        FILTERKEYS fk = PcFilterKeys;

        SystemParametersInfoA(SPI_SETSTICKYKEYS, sizeof(STICKYKEYS), &PcStickyKeys, 0);
        SystemParametersInfoA(SPI_SETTOGGLEKEYS, sizeof(TOGGLEKEYS), &PcToggleKeys, 0);
        SystemParametersInfoA(SPI_SETFILTERKEYS, sizeof(FILTERKEYS), &PcFilterKeys, 0);
    } else {
        STICKYKEYS skOff = PcStickyKeys;
        if ((skOff.dwFlags & SKF_STICKYKEYSON) == 0) {
            skOff.dwFlags &= ~SKF_HOTKEYACTIVE;
            skOff.dwFlags &= ~SKF_CONFIRMHOTKEY;
            SystemParametersInfoA(SPI_SETSTICKYKEYS, sizeof(STICKYKEYS), &skOff, 0);
        }

        TOGGLEKEYS tkOff = PcToggleKeys;
        if ((tkOff.dwFlags & TKF_TOGGLEKEYSON) == 0) {
            tkOff.dwFlags &= ~TKF_HOTKEYACTIVE;
            tkOff.dwFlags &= ~TKF_CONFIRMHOTKEY;
            SystemParametersInfoA(SPI_SETTOGGLEKEYS, sizeof(TOGGLEKEYS), &tkOff, 0);
        }

        FILTERKEYS fkOff = PcFilterKeys;
        if ((fkOff.dwFlags & FKF_FILTERKEYSON) == 0) {
            fkOff.dwFlags &= ~FKF_HOTKEYACTIVE;
            fkOff.dwFlags &= ~FKF_CONFIRMHOTKEY;
            SystemParametersInfoA(SPI_SETFILTERKEYS, sizeof(FILTERKEYS), &fkOff, 0);
        }
    }
}

int PcRelaunchMce;

extern "C" void PcRelaunchMediaCenter(void) {
    HINSTANCE result;
    char exe[MAX_PATH];

    if (GetSystemMetrics(SM_MEDIACENTER) == 0) {
        return;
    }
    if (PcRelaunchMce == 0) {
        return;
    }

    if (ExpandEnvironmentStringsA("%SystemRoot%\\ehome\\ehshell.exe", exe, MAX_PATH) == 0) {
        return;
    }
    if (GetFileAttributesA(exe) == INVALID_FILE_ATTRIBUTES) {
        return;
    }

    result = ShellExecuteA(NULL, "open", exe, NULL, NULL, SW_SHOWNORMAL);
}

/* The game's language from the installer's registry key, if it set one (US English
 * otherwise); returns the language in force. */
extern "C" int PcReadRegistryLanguage(const char *subkey) {
    DWORD cb;
    DWORD language;
    HKEY key;
    cb = sizeof(language);
    if (RegOpenKeyExA(HKEY_CLASSES_ROOT, subkey, 0, KEY_QUERY_VALUE, &key) == ERROR_SUCCESS) {
        RegQueryValueExA(key, "LanguageVal", NULL, NULL, (LPBYTE)&language, &cb);
        RegCloseKey(key);
        switch (language) {
            case 0x409: /* English (US) */
                NuLanguageSet(1);
                break;
            case 0x40c: /* French */
                NuLanguageSet(2);
                break;
            case 0x407: /* German */
                NuLanguageSet(4);
                break;
            case 0x410: /* Italian */
                NuLanguageSet(5);
                break;
            case 0x40a: /* Spanish */
                NuLanguageSet(3);
                break;
            case 0x406: /* Danish */
                NuLanguageSet(8);
                break;
            case 0x413: /* Dutch */
                NuLanguageSet(6);
                break;
            case 0x408: /* Greek */
                NuLanguageSet(9);
                break;
            case 0x405: /* Czech */
                NuLanguageSet(10);
                break;
            case 0x415: /* Polish */
                NuLanguageSet(11);
                break;
            case 0x419: /* Russian */
                NuLanguageSet(12);
                break;
            case 0x411: /* Japanese */
                NuLanguageSet(0);
                break;
            case 0x412: /* Korean */
                NuLanguageSet(13);
                break;
            case 0x41d: /* Swedish */
                NuLanguageSet(14);
                break;
            case 0x414: /* Norwegian */
                NuLanguageSet(15);
                break;
            case 0x416: /* Portuguese (Brazil) */
                NuLanguageSet(16);
                break;
            default:
                NuLanguageSet(1);
                break;
        }
    }
    return NuLanguageGet();
}

char PcExecutableFilename[MAX_PATH];

char *SkipArgumentSpaces(char *cursor) {
    while (*cursor == ' ') {
        cursor++;
    }
    return cursor;
}

/* Cuts the next argument out of the command line in place: up to terminator (a space, or
 * the closing quote); an empty one is NULL. */
char *ParseArgumentToken(char *cursor, char terminator, char **argument) {
    int length;
    length = 0;
    if (*cursor == terminator) {
        cursor++;
    }
    *argument = cursor;
    while (*cursor != '\0') {
        if (*cursor == terminator) {
            *cursor = '\0';
            cursor++;
            break;
        }
        length++;
        cursor++;
    }
    if (length == 0) {
        *argument = NULL;
    }
    return cursor;
}

/* The command line's arguments: the path of the program, then the others. */
static char g_unk0369cf70[MAX_PATH];
char *g_unk0369cdc8[100];
int g_unk0065dec0 = 1;

static void FUN_0059ad70(char *command_line) {
    char *cursor;
    g_unk0065dec0 = 1;
    GetModuleFileNameA(GetModuleHandleA(NULL), g_unk0369cf70, MAX_PATH);
    g_unk0369cdc8[0] = g_unk0369cf70;
    strcpy(PcExecutableFilename, g_unk0369cf70);
    cursor = command_line;
    while (*cursor != '\0') {
        cursor = SkipArgumentSpaces(cursor);
        if (*cursor == '"') {
            cursor = ParseArgumentToken(cursor, '"', &g_unk0369cdc8[g_unk0065dec0]);
        } else {
            cursor = ParseArgumentToken(cursor, ' ', &g_unk0369cdc8[g_unk0065dec0]);
        }
        if (g_unk0369cdc8[g_unk0065dec0] != NULL) {
            g_unk0065dec0++;
        }
    }
    PcRelaunchMce = 0;
    for (int i = 0; i != g_unk0065dec0; i++) {
        if (NuStrICmp(g_unk0369cdc8[i], "-RelaunchMCE") == 0) {
            PcRelaunchMce = 1;
        }
    }
}

/* Whether this is Windows Vista (6.0) or later. */
extern "C" BOOL PcIsVistaOrLater(void) {
    OSVERSIONINFOEXA info;
    DWORDLONG condition;

    condition = 0;
    memset(&info, 0, sizeof(info));
    info.dwOSVersionInfoSize = sizeof(info);
    info.dwMajorVersion = 6;
    info.dwMinorVersion = 0;
    condition = VerSetConditionMask(condition, VER_MAJORVERSION, VER_GREATER_EQUAL);
    condition = VerSetConditionMask(condition, VER_MINORVERSION, VER_GREATER_EQUAL);
    return VerifyVersionInfoA(&info, VER_MAJORVERSION | VER_MINORVERSION, condition);
}

char *PcWindowTitle = "TitleNotSet";
const char *PcCompanyName = "TTales";
const char *PcGameTitle = "GameTitle";

int PcWindowWidth = 800;

int PcWindowHeight = 600;
float g_unk0065de94 = 1.0f;

HWND PcInstanceWindow = NULL;

/* Registers the window class and opens the game window, unless the game is already
 * running: then brings that one forward and fails. */
/* Windows Vista's Game Explorer (gameux.h), as the parental controls check uses it. */
struct IGameExplorer {
    virtual HRESULT __stdcall QueryInterface(const IID &iid, void **out) = 0;
    virtual ULONG __stdcall AddRef() = 0;
    virtual ULONG __stdcall Release() = 0;
    virtual HRESULT __stdcall AddGame(BSTR binary_path, BSTR install_dir, int scope, GUID *instance) = 0;
    virtual HRESULT __stdcall RemoveGame(GUID instance) = 0;
    virtual HRESULT __stdcall UpdateGame(GUID instance) = 0;
    virtual HRESULT __stdcall VerifyAccess(BSTR binary_path, BOOL *has_access) = 0; /* +0x18 */
};

extern const GUID CLSID_GameExplorer;
extern const GUID IID_IGameExplorer;

/* Whether parental controls let this user play: Game Explorer's VerifyAccess on the exe
 * (Microsoft's sample); always yes where there's no Game Explorer (before Vista). Shows a
 * message if not and report is set. */
extern "C" bool PcCheckGamePermissions(bool report) {
    IGameExplorer *explorer;
    BOOL has_access;
    bool cleanup_com;
    HRESULT res;
    has_access = TRUE;
    res = E_FAIL;
    cleanup_com = false;
    explorer = NULL;
    res = CoInitialize(NULL);
    cleanup_com = SUCCEEDED(res);
    res = CoCreateInstance(CLSID_GameExplorer, NULL, CLSCTX_INPROC_SERVER, IID_IGameExplorer, (void **)&explorer);
    if (FAILED(res) || explorer == NULL) {
        has_access = TRUE;
    } else {
        WCHAR binary_path[MAX_PATH] = {0};
        BSTR path_bstr = NULL;

        MultiByteToWideChar(CP_ACP, 0, PcExecutableFilename, MAX_PATH, binary_path, MAX_PATH);
        path_bstr = SysAllocString(binary_path);
        res = explorer->VerifyAccess(path_bstr, &has_access);
        if (path_bstr != NULL) {
            SysFreeString(path_bstr);
        }
        if (FAILED(res)) {
            has_access = FALSE;
        }
    }
    if (explorer != NULL) {
        explorer->Release();
    }
    if (cleanup_com) {
        CoUninitialize();
    }
    if (!has_access && report) {
        char *caption;
        char *message;

        switch (NuLanguageGet()) {
            default:

                caption = "Insufficient Permissions";

                message = "You do not have sufficient permissions to play this game.";
                break;
        }
        MessageBoxA(pc_hwnd, message, caption, MB_ICONERROR);
    }
    return has_access == TRUE;
}

extern "C" int CreateGameWindow(HINSTANCE instance, int show) {
    HWND myWindow;
    bool already;
    HANDLE hMutex;
    DWORD flags;
    RECT rect;
    memset(&win_message, 0, sizeof(win_message));
    PcWindowClass.cbSize = sizeof(WNDCLASSEXA);
    PcWindowClass.style = CS_HREDRAW | CS_VREDRAW;
    PcWindowClass.lpfnWndProc = WindowProc;
    PcWindowClass.cbClsExtra = 0;
    PcWindowClass.cbWndExtra = 0;
    PcWindowClass.hInstance = instance;

    PcWindowClass.hIcon = LoadIconA(instance, "gameicon.ico");
    PcWindowClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
    PcWindowClass.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    PcWindowClass.lpszMenuName = NULL;
    PcWindowClass.lpszClassName = PcWindowTitle;
    PcWindowClass.hIconSm = LoadIconA(PcWindowClass.hInstance, "gameicon.ico");
    if (!RegisterClassExA(&PcWindowClass)) {
        MessageBoxA(NULL, "Window Registration Failed!",

                    "Error!", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }
    if (pc_display.requested_windowed) {
        flags = WS_OVERLAPPEDWINDOW;
    } else {
        flags = WS_POPUP | WS_VISIBLE;
    }
    rect.left = 0;
    rect.right = PcWindowWidth;
    rect.bottom = PcWindowHeight;
    rect.top = 0;
    AdjustWindowRect(&rect, flags, FALSE);
    rect.right = rect.right - rect.left;
    rect.left = 0;
    rect.bottom = rect.bottom - rect.top;
    rect.top = 0;
    myWindow =
        CreateWindowExA(0, PcWindowTitle, PcWindowTitle, flags, rect.left, rect.top, rect.right, rect.bottom, NULL, NULL, instance, NULL);
    if (myWindow == NULL) {
        MessageBoxA(NULL, "Window Creation Failed!", "Error!", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }
    already = false;

    hMutex = CreateMutexA(NULL, TRUE, "TTales-{BB049982-BDFA-42a0-8584-3917255CBA0E} ");
    already = GetLastError() == ERROR_ALREADY_EXISTS;
    if (hMutex != NULL) {
        ReleaseMutex(hMutex);
    }
    if (already) {
        HWND other = PcInstanceWindow;

        if (other != NULL) {
            SetForegroundWindow(other);
            if (IsIconic(other)) {
                ShowWindow(other, SW_RESTORE);
            }
        }
        CoUninitialize();
        return 0;
    }
    PcInstanceWindow = myWindow;
    ShowWindow(myWindow, show);
    UpdateWindow(myWindow);
    pc_hwnd = myWindow;
    return 1;
}

/* Whether the screen saver was on when the game started. */
BOOL g_unk0369cf6c;

/* Closes the game down, and puts the settings of Windows back. */
extern "C" void PcShutdown(void) {
    PCShutdownRender();
    FUN_005a7070();
    CoUninitialize();
    SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, g_unk0369cf6c, NULL, SPIF_SENDCHANGE);
    SetAccessibility(true);
    PcRelaunchMediaCenter();
}

/* The program starts here: turns off what of Windows would disturb a full-screen game, then runs the game. */
extern "C" int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show) {
    pc_hinstance = instance;
    pc_show_command = show;
    SystemParametersInfoA(SPI_GETSTICKYKEYS, sizeof(STICKYKEYS), &PcStickyKeys, 0);
    SystemParametersInfoA(SPI_GETTOGGLEKEYS, sizeof(TOGGLEKEYS), &PcToggleKeys, 0);
    SystemParametersInfoA(SPI_GETFILTERKEYS, sizeof(FILTERKEYS), &PcFilterKeys, 0);
    SetAccessibility(false);
    SystemParametersInfoA(SPI_GETSCREENSAVEACTIVE, 0, &g_unk0369cf6c, SPIF_SENDCHANGE);
    SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, 0, NULL, SPIF_SENDCHANGE);
    CpuDetectFeatures();
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    NuLanguageSet(1);
    FUN_0059ad70(command_line);
    if (!PcCheckGamePermissions(true)) {
        PcShutdown();
        return 0;
    }
    NuMain(g_unk0065dec0, g_unk0369cdc8);
    PcShutdown();
    return 0;
}

extern "C" int *PCGetConfigTable(void) {
    return pc_config_table;
}

extern "C" void PCSetConfigValue(int index, int value) {
    pc_config_table[index] = value;
}

extern "C" int PCGetConfigValue(int index) {
    return pc_config_table[index];
}

/* Handles the window messages waiting; 0 once the game is told to quit. */
extern "C" int PCProcessMessages(void) {
    while (PeekMessageA(&win_message, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&win_message);
        DispatchMessageA(&win_message);
        if (win_message.message == WM_QUIT) {
            return 0;
        }
    }
    return 1;
}

/* Loads the configuration: defaults from the window size, then nuconfig.txt from the user folder, else the game folder;
 * then applies the multisample, mode, window and quality settings. */
extern "C" void PCLoadNuConfig(void) {
    char olddir[160];
    int read_settings;
    char curpath[160];
    int values;

    memset(pc_config_table, -1, sizeof(pc_config_table));
    pc_config_table[4] = 10;
    pc_config_table[3] = 32;
    pc_config_table[1] = PcWindowHeight;
    pc_config_table[0] = PcWindowWidth;
    pc_config_table[2] = 60;
    pc_config_table[6] = 7;
    pc_config_table[5] = 7;
    pc_config_table[4] = 7;
    pc_config_table[7] = 0;
    pc_config_table[9] = 0;
    pc_config_table[17] = 0;
    pc_config_table[16] = 1;
    pc_config_table[18] = 0;
    read_settings = ConfigReadUserSettings("nuconfig.txt");
    values = ConfigReadUserTable("nuconfig.txt", pc_config_table);
    NuFileGetCurrentDirectory(olddir);
    NuFileGetCurrentPath(curpath);
    NuFileSetCurrentDirectory("");
    ConfigReadGameSettings();
    if (values == -1) {
        ConfigReadGameTable(pc_config_table);
    }
    if (read_settings == -1) {
        ConfigRestoreDefaults();
    }
    NuFileSetCurrentDirectory(olddir);
    if (pc_config_table[9] == -1) {
        pc_config_table[9] = 0;
    }
    pc_display.SetMultisampleChecked(pc_config_table[9]);
    pc_display.SetRequestedMode(pc_config_table[0], pc_config_table[1], 0);
    pc_display.SetRequestedWindowed(pc_display.requested_windowed);
    PcMousePlayer = pc_config_table[7];
    if (pc_config_table[8] == -1) {
        PCSetQualityLevel(20);
    } else {
        PCSetQualityLevel(pc_config_table[8]);
    }
    api_pc_initialise(NULL, NULL, NULL);
}

static char g_unk0369d078[MAX_PATH];

/* The folder for application data that all users share. */
static char *FUN_0059b730(void) {
    if (SHGetFolderPathA(NULL, CSIDL_COMMON_APPDATA, NULL, 0, g_unk0369d078) >= 0) {
        return g_unk0369d078;
    }
    return NULL;
}

static char pc_user_folder[MAX_PATH];

extern "C" char *PcGetUserFolder(void) {
    if (SHGetFolderPathA(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, pc_user_folder) >= 0) {
        return pc_user_folder;
    }
    return NULL;
}

/* Reads size bytes of the file name in directory: under the user's "<company>\<title>\" folder if flags is 1. */
int FUN_0059b790(const char *name, const char *directory, int flags, void *data, int size) {
    char path[256];
    FILE *fp;

    if (flags == 1) {
        strcpy(path, PcGetUserFolder());
        strcat(path, "\\");
        strcat(path, PcCompanyName);
        strcat(path, "\\");
        strcat(path, PcGameTitle);
        strcat(path, "\\");
        strcat(path, directory);
    } else {
        strcpy(path, directory);
    }
    strcat(path, name);
    fp = fopen(path, "rb");
    if (fp == NULL) {
        return 0;
    }
    fread(data, size, 1, fp);
    fclose(fp);
    return 1;
}

/* Writes size bytes to the file name in directory, as above. */
int FUN_0059b8c0(const char *name, const char *directory, int flags, void *data, int size) {
    char path[256];
    FILE *fp;

    if (flags == 1) {
        strcpy(path, PcGetUserFolder());
        strcat(path, "\\");
        strcat(path, PcCompanyName);
        strcat(path, "\\");
        strcat(path, PcGameTitle);
        strcat(path, "\\");
        strcat(path, directory);
    } else {
        strcpy(path, directory);
    }
    strcat(path, name);
    fp = fopen(path, "wb");
    if (fp == NULL) {
        return 0;
    }
    fwrite(data, size, 1, fp);
    fclose(fp);
    return 1;
}

/* Writes the game's folder under the shared application data to path, and makes it if it is missing. */
void FUN_0059b9f0(char *path) {
    DWORD attributes;

    strcpy(path, FUN_0059b730());
    strcat(path, "\\");
    strcat(path, PcCompanyName);
    strcat(path, "\\");
    strcat(path, PcGameTitle);
    attributes = GetFileAttributesA(path);
    strcat(path, "\\");
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        SHCreateDirectoryExA(NULL, path, NULL);
    }
}

/* The same under the user's application data: where the saves go. */
extern "C" void FUN_0059ba90(char *path) {
    DWORD attributes;

    strcpy(path, PcGetUserFolder());
    strcat(path, "\\");
    strcat(path, PcCompanyName);
    strcat(path, "\\");
    strcat(path, PcGameTitle);
    attributes = GetFileAttributesA(path);
    strcat(path, "\\");
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        SHCreateDirectoryExA(NULL, path, NULL);
    }
}

char pc_user_file_dir[256];

char pc_user_file_path[256];

/* Opens name in directory: under the user's "<company>\<title>\" folder if flags is 1
 * (making the folders if the first try fails), else as given. */
extern "C" FILE *PCBuildUserFilePath(const char *name, const char *directory, int flags, const char *mode) {
    FILE *fp;

    if (flags == 1) {
        strcpy(pc_user_file_dir, PcGetUserFolder());
        strcat(pc_user_file_dir, "\\");
        strcat(pc_user_file_dir, PcCompanyName);
        strcat(pc_user_file_dir, "\\");
        strcat(pc_user_file_dir, PcGameTitle);
        strcat(pc_user_file_dir, "\\");
        strcat(pc_user_file_dir, directory);
    } else {
        strcpy(pc_user_file_dir, directory);
    }
    strcpy(pc_user_file_path, pc_user_file_dir);
    strcat(pc_user_file_path, name);
    fp = fopen(pc_user_file_path, mode);
    if (fp == NULL) {
        strcpy(pc_user_file_dir, PcGetUserFolder());
        strcat(pc_user_file_dir, "\\");
        strcat(pc_user_file_dir, PcCompanyName);
        CreateDirectoryA(pc_user_file_dir, NULL);
        strcat(pc_user_file_dir, "\\");
        strcat(pc_user_file_dir, PcGameTitle);
        CreateDirectoryA(pc_user_file_dir, NULL);
        strcat(pc_user_file_dir, "\\");
        strcat(pc_user_file_dir, directory);
        CreateDirectoryA(pc_user_file_dir, NULL);
        fp = fopen(pc_user_file_path, mode);
    }
    directory = pc_user_file_path; /* a dead store, in the original too */
    return fp;
}

extern "C" int g_unk0369cf5c;

/* Whether DirectX is installed: always. */
int FUN_0059bce0(const char *caption, const char *message) {
    return 1;
}

/* Sets the window's title, and the names of the company and the game that the user's folder is under. */
void FUN_0059bcf0(char *title) {
    PcWindowTitle = title;
}

void FUN_0059bd00(const char *company, const char *title) {
    PcCompanyName = company;
    PcGameTitle = title;
    g_unk0369cf5c = 1;
}

void (*g_unk0369cf64)(void);

void FUN_0059bd20(int function) {
    g_unk0369cf64 = (void (*)(void))function;
}

void FUN_0059bd30(void) {
    if (g_unk0369cf64) {
        g_unk0369cf64();
    }
}

WNDCLASSEXA *FUN_0059bd50(void) {
    return &PcWindowClass;
}

void FUN_0059bd60(int value) {
    pc_cursor_mode = value;
}

void FUN_0059bd70(int inactive) {
    pc_render_inactive = inactive;
}

extern "C" int g_unk0369d4fc[18];

void FUN_0059bd80(void) {
    memset(g_unk0369d4fc, 0, sizeof(g_unk0369d4fc));
}

const GUID CLSID_GameExplorer = {0x9a5ea990, 0x3034, 0x4d6f, {0x91, 0x28, 0x01, 0xf3, 0xc6, 0x10, 0x22, 0xbc}};

const GUID IID_IGameExplorer = {0xe7b2fb72, 0xd728, 0x49b3, {0xa5, 0xf2, 0x18, 0xeb, 0xf5, 0xf1, 0x34, 0x9e}};

int pc_unknown_618af4 = -1;
float g_unk0065dec8 = 0.32f;
float g_unk0065decc = 0.25f;
float g_unk0065ded0 = 1.0f;

extern int pc_hw_feature_5;

extern int pc_feature_3513e1c;

extern int pc_feature_3513dd0;

extern int pc_feature_3513e3c;

extern int pc_hw_feature_1;

extern int pc_hw_feature_1_supported;

extern "C" int PCGetHwFeature(int feature);

extern "C" void PCSetHwFeature(int feature, int value);

int pc_hw_feature_allowed[11];

PCGPURECORD *pc_gpu;

PC_NV_DRIVER_INFO *pc_nv_driver;

int pc_nv_driver_ok;

/* Works out the hardware features from the GPU table and the NVIDIA driver, turns off those
 * the options don't allow, and has the display recreated if the extra targets or shadow
 * maps are supported. */
extern "C" void PCDetectHardwareFeatures(void) {
    int i;
    pc_gpu = PCGetGpuRecord();
    if (pc_gpu == NULL) {
        pc_nv_driver = NULL;
        PCSetHwFeature(3, 0);
        PCSetHwFeature(6, 0);
        PCSetHwFeature(2, 0);
        PCSetHwFeature(9, 0);
    } else {
        pc_nv_driver = PCQueryNvidiaDriver();
        if (pc_nv_driver != NULL) {
            if (pc_nv_driver->sli_gpu_count >= 2 && (pc_nv_driver->sli_flags & 0x10000000) && !(pc_nv_driver->sli_flags & 4)) {
                pc_nv_driver_ok = 1;
            } else {
                pc_nv_driver_ok = 0;
            }
            switch (pc_nv_driver->aa_mode) {
                case 0:
                    pc_unknown_618af4 = -1;
                    break;
                default:
                    pc_unknown_618af4 = 2;
                    break;
            }
        }
        if (pc_hw_feature_1_supported) {
            pc_hw_feature_1 = (pc_gpu->unknown_04 & 1) != 0;
        }
        if (pc_feature_3513e1c) {
            g_unk0369d550 = (pc_gpu->unknown_04 & 2) != 0;
        }
        if (pc_feature_3513e3c) {
            pc_feature_3513dd0 = (pc_gpu->unknown_04 & 0x40) != 0;
        }
    }
    for (i = 0; i < 11; i++) {
        if (pc_hw_feature_allowed[i] == 0) {
            PCSetHwFeature(i, 0);
        }
    }
    if (PCGetHwFeature(53) || PCGetHwFeature(52)) {
        pc_display.SetCreated(0);
    }
}

/* Picks the shader model that the card has. A card without pixel shaders 1.1 gets software vertex processing if it has 1.0
 * or is an Intel chip, else a message in the game's language. Then the hardware features that each model allows, the
 * input, the effects and the vertex declarations. memset clears the block of features from pc_hw_feature_5 on. */
extern "C" int PCInitGraphicsCaps(void) {
    HRESULT hr;
    D3DADAPTER_IDENTIFIER9 adapter;

    // NOLINTNEXTLINE(clang-diagnostic-fortify-source): the game clears the variables after this one with it
    memset(&pc_hw_feature_5, 0, 0x98);
    pc_display.InitializeFactory();
    PCDetectGpuVendor();
    if (pc_display.caps.VertexShaderVersion >= D3DVS_VERSION(1, 1) && pc_display.caps.PixelShaderVersion >= D3DPS_VERSION(1, 1)) {
        shader_model = 1;
    }
    if (pc_display.caps.VertexShaderVersion >= D3DVS_VERSION(2, 0) && pc_display.caps.PixelShaderVersion >= D3DPS_VERSION(2, 0)) {
        shader_model = 2;
    }
    if (pc_display.caps.VertexShaderVersion > D3DVS_VERSION(2, 0) && pc_display.caps.PixelShaderVersion > D3DPS_VERSION(2, 0)) {
        shader_model = 3;
    }
    if (pc_display.caps.VertexShaderVersion >= D3DVS_VERSION(3, 0) && pc_display.caps.PixelShaderVersion >= D3DPS_VERSION(3, 0)) {
        shader_model = 4;
    }
    if (shader_model == 0) {
        if (pc_display.caps.PixelShaderVersion >= D3DPS_VERSION(1, 0)) {
            pc_display.force_software = 1;
            shader_model = 1;
        } else {
            hr = pc_display.d3d->GetAdapterIdentifier(0, 0, &adapter);
            if (hr == 0 && adapter.VendorId == 0x8086) {
                pc_display.force_software = 1;
                shader_model = 1;
            }
        }
    }
    if (shader_model == 0) {
        switch (NuLanguageGet()) {
            case 2: /* French */
                PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState,
                                          "Impossible de lancer ce jeu sur votre ordinateur.\nUne carte graphique compatible avec Pixel "
                                          "Shaders v.1.1 est n\351cessaire.\nLe jeu va maintenant \352tre ferm\351.");
                break;
            case 4: /* German */
                PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState,
                                          "Das Spiel kann auf diesem System leider nicht ausgef\374hrt werden.\nDu brauchst eine Pixel "
                                          "Shader v1.1-kompatible Grafikkarte.\nDas Spiel wird nun beendet.");
                break;
            case 5: /* Italian */
                PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState,
                                          "Purtroppo, il tuo sistema non \350 in grado di eseguire il gioco.\n\310 necessaria una scheda "
                                          "video che supporti Pixel Shaders v1.1.\nIl gioco verr\340 chiuso.");
                break;
            case 3: /* Spanish */
                PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState,
                                          "Lo sentimos, pero tu ordenador no puede ejecutar este juego.\nSe necesita una tarjeta "
                                          "gr\341fica compatible con Pixel Shaders v1.1.\nEl juego finalizar\341 ahora.");
                break;
            case 8: /* Danish */
                PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState,
                                          "Beklager, men din maskine kan ikke k\370re dette spil.\nDen skal have et grafikkort der "
                                          "underst\370tter Pixel Shaders v1.1.\nSpillet vil nu blive lukket.");
                break;
            case 6: /* Dutch */
                PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState,
                                          "Helaas is je pc niet geschikt voor dit spel.\nJe hebt een grafische kaart met Pixel Shaders "
                                          "v1.1-ondersteuning nodig.\nHet spel wordt nu afgesloten.");
                break;
            default:
                PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState,
                                          "Sorry, but your machine is unable to run this game.\nIt requires a graphics card which supports "
                                          "Pixel Shaders v1.1.\nThe game will now exit.");
                break;
        }
    }
    PCSetHwFeature(10, 1);
    PCSetHwFeature(8, 1);
    if (shader_model >= 2) {
        PCSetHwFeature(0, 1);
        PCSetHwFeature(5, 1);
        PCSetHwFeature(1, 1);
        PCSetHwFeature(6, 1);
        PCSetHwFeature(4, 1);
    }
    if (shader_model >= 3) {
        PCSetHwFeature(3, 1);
    }
    if (pc_display.caps.NumSimultaneousRTs > 0 && shader_model >= 3) {
        PCSetHwFeature(2, 1);
    }
    PCDetectHardwareFeatures();
    PCInitPlatform(pc_hwnd, pc_hinstance);
    PCCreateEffects();
    PCCreateVertexDeclarations();
    SetCursor(NULL);
    d3dShowCursor(FALSE);
    d3dSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    return 1;
}

/* Whether two or more NVIDIA cards draw together. */
int FUN_0059c230(void) {
    return pc_nv_driver_ok;
}

/* Checks the device each frame: a device that can be reset is reset; a driver error or
 * anything unexpected closes the game. */
extern "C" void PCCheckDevice(void) {
    HRESULT result;

    if (pc_app_active == 0 && pc_render_inactive == 0) {
        return;
    }
    result = PCDeviceTestCooperativeLevel();
    if (result < 0) {
        switch (result) {
            case D3DERR_DEVICELOST:
                break;
            case D3DERR_DEVICENOTRESET:
                pc_display.CreateOrResetDevice();
                break;
            case D3DERR_DRIVERINTERNALERROR:

                FUN_0059c2f0("Internal driver error. Aplication will now shut down. Please restart");
                SendMessageA(pc_hwnd, WM_CLOSE, 0, 0);
                break;
            default:
                FUN_0059c2f0("Unknown Error. Aplication will now shut down. Please restart");
                SendMessageA(pc_hwnd, WM_CLOSE, 0, 0);
                break;
        }
    }
}

/* Takes one argument of the command line; 0 if it isn't one of the platform's. */
int FUN_0059c300(int argc, char **argv) {
    if (NuStrICmp(*argv, "FULLSCREEN") == 0) {
        pc_display.SetRequestedWindowed(0);
    } else if (NuStrICmp(*argv, "RES") == 0) {
        argv++;
        argc--;
        PcWindowWidth = NuAToI(*argv);
        argv++;
        argc--;
        PcWindowHeight = NuAToI(*argv);
    } else if (NuStrICmp(*argv, "SKIPDEBUGMSG") == 0) {
        PCNativeWarningDebugState.SetDebugEnabled(0);
    } else if (NuStrICmp(*argv, "NONUAUDIO") == 0) {
        g_unk0065d164 = 0;
    } else if (NuStrICmp(*argv, "DEBUGVS") == 0) {
        pc_display.force_software = 1;
    } else if (NuStrICmp(*argv, "DEBUGPS") == 0) {
        pc_display.force_ref = 1;
    } else if (NuStrICmp(*argv, "WIREFRAME") == 0) {
        pc_display.fill_mode = 2;
    } else {
        return 0;
    }
    return 1;
}
