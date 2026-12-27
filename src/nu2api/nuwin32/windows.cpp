// from matohero src/nu2api/nuwin32/pcapi.cpp
// NOLINTNEXTLINE(readability-identifier-naming): the name that windows.h asks for
#define _WIN32_WINNT 0x0501
#include "nu2api/nuwin32/pcapi.h"
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nuwin32/d3dCalls.h"
#include <shlobj.h>
#include <wbemidl.h>
#include <stdio.h>
extern "C" {
#include "nu2api/nucore/nulang.h"
    char *PcGetUserFolder(void);

    FILE *PCBuildUserFilePath(const char *path, const char *directory, int flags, const char *mode);

#include "nu2api/nuwin32/nvcpl.h"
    extern int g_unk0369d550;

    extern int pc_render_inactive;

    extern int pc_config_table[24];

    bool PcCheckGamePermissions(bool report);

    /* Later in this file. */
    void PcShutdown(void);

    void PcRelaunchMediaCenter(void);

    extern int pc_app_active;
}

/* Printed a message in a debug build. */
static void FUN_0059c2f0(const char *format, ...) {
}

extern void (*PcInputStateInitializedCallback)(PC_INPUT_RUNTIME *);

extern const char *PcCompanyName;

extern const char *PcGameTitle;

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

/* Called once the input runtime exists. */
extern "C" void PcInput_SetCreateCallback(void (*callback)(PC_INPUT_RUNTIME *)) {
    PcInputStateInitializedCallback = callback;
}

WNDCLASSEXA PcWindowClass;

MSG win_message;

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
                    break;
                case 7: /* DBT_DEVNODES_CHANGED */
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

char *PcWindowTitle = "TitleNotSet";

int PcWindowWidth = 800;

int PcWindowHeight = 600;

HWND PcInstanceWindow = NULL;

/* Registers the window class and opens the game window, unless the game is already
 * running: then brings that one forward and fails. */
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

static char pc_user_folder[MAX_PATH];

extern "C" char *PcGetUserFolder(void) {
    if (SHGetFolderPathA(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, pc_user_folder) >= 0) {
        return pc_user_folder;
    }
    return NULL;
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

const GUID CLSID_GameExplorer = {0x9a5ea990, 0x3034, 0x4d6f, {0x91, 0x28, 0x01, 0xf3, 0xc6, 0x10, 0x22, 0xbc}};

const GUID IID_IGameExplorer = {0xe7b2fb72, 0xd728, 0x49b3, {0xa5, 0xf2, 0x18, 0xeb, 0xf5, 0xf1, 0x34, 0x9e}};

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

int pc_unknown_618af4 = -1;

extern int pc_feature_3513e1c;

extern int pc_feature_3513dd0;

extern int pc_feature_3513e3c;

extern int pc_hw_feature_1;

extern int pc_hw_feature_1_supported;

extern "C" int PCGetHwFeature(int feature);

extern "C" void PCSetHwFeature(int feature, int value);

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
