// from matohero src/nu2api/nuwin32/pcapi.cpp
// NOLINTNEXTLINE(readability-identifier-naming): the name that windows.h asks for
#define _WIN32_WINNT 0x0501
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/pcapi.h"
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nuwin32/numouse.h"
#include <shlobj.h>
#include <float.h>
#include <stdio.h>
extern "C" {
#include "nu2api/nucore/nulang.h"
#include "nu2api/nucore/nupad.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nutime.h"
#include "gameapi/gui/gamemenu/nuconfig.h"
    extern int PcMousePlayer;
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

void FUN_005a7070(void);
extern "C" int NuMain(int argc, char **argv);

/* The game window (dsplay_bink.cpp). */
struct HWND__;

extern HWND__ *pc_hwnd;

extern "C" {
    int pc_app_active = 1;
}

extern CD3DInput nu_keyboard_owner; /* nudxinput.cpp */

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
        NuMouseSetSense(20);
    } else {
        NuMouseSetSense(pc_config_table[8]);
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
