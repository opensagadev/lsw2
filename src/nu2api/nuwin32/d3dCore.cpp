// from matohero src/nu2api/nuwin32/d3dCalls.cpp
#include "nu2api/nuwin32/pcapi.h"
#include "nu2api/nuwin32/d3dCalls.h"
#include <math.h>
#include "nu2api/nucore/pcdisplay.h"

/* The game window (dsplay_bink.cpp). */
extern HWND pc_hwnd;

extern "C" {
    int PcIsVistaOrLater(void);
    void PCReleaseRenderResources(void);
    void PCRecreateRenderResources(void);
    void PCSetVideoMode(int width, int height, int refresh, int windowed);
    extern int pc_app_active;
    extern int nurndr_pixel_width;
    extern int nurndr_pixel_height;
    extern int PS2_VCNTR_X;
    extern int PS2_VCNTR_Y;
    extern int pc_config_table[];
    extern int pc_depth_texture_supported;
}

extern "C" {
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
    DIMOUSESTATE *NuPCReadMouse(void);
    DIMOUSESTATE *NuPCLastMouse(void);
    void PCSetConfigValue(int index, int value);
    float FUN_0057f220(float f);
}

/* Printed a message in a debug build. */
static void FUN_005a91c0(const char *format, ...) {
}

PCDISPLAY pc_display;

D3DDISPLAYMODE *pc_mode_list[256];
int pc_mode_format[256];
extern "C" {
    int pc_mode_count;
}
int pc_depth_texture_supported;

extern "C" {
    int pc_depth_texture_enabled;
}

int pc_extra_targets_supported;
int pc_extra_targets_enabled;

extern "C" {
    extern int pc_shadow_map_supported;
}

extern int pc_shadow_map_enabled;
int pc_feature_3513e3c;
int pc_feature_3513dd0;

/* The multisample types tried, by index. */
int pc_multisample_table[4] = {0, 2, 4, 8};

/* The frame timer's last whole second and the frames counted since. */
float pc_frame_time;
unsigned int pc_frame_counter;

int FUN_005a7e50(D3DDISPLAYMODE *modes, int count, int width, int height);

/* Builds the list of selectable resolutions from the modes: from the smallest at least
 * 800x600 (640x480 before Vista) up, each next size larger in width, then in height. */
void PCBuildResolutionList(D3DDISPLAYMODE *modes, int count, D3DDISPLAYMODE *modes2, int count2) {
    int i;
    int mode[256];
    int n;
    int x;

    if (PcIsVistaOrLater()) {
        mode[0] = PCFindDisplayMode(modes, count, 800, 600, 0, 0);
    } else {
        mode[0] = PCFindDisplayMode(modes, count, 640, 480, 0, 0);
    }
    n = 1;
    while (1) {
        i = PCFindDisplayMode(modes, count, modes[mode[n - 1]].Width, modes[mode[n - 1]].Height + 1, 1, 0);
        if (i < 0) {
            i = PCFindDisplayMode(modes, count, modes[mode[n - 1]].Width + 1, 0, 0, 0);
        }
        if (i == -1) {
            break;
        }
        mode[n] = i;
        n++;
    }
    for (i = 0; i < n; i++) {
        x = mode[i];
        pc_mode_list[i] = &modes[x];
    }
    pc_mode_count = n;
}

/* Finds the mode of a list that matches the width and height (exactly when the flag is set,
 * else at least), preferring a refresh rate of 75, then the lowest rate, then the smallest
 * size. Returns its index or -1. */
int PCFindDisplayMode(D3DDISPLAYMODE *modes, int count, int width, int height, int exact_width, int exact_height) {
    int height_ok;
    int wok;
    int bestHz;
    int modeHeight;
    int best_width;
    int best_height;
    int mode_width;
    int i;
    int bestIs;
    int hz;
    bestHz = 10000;
    best_width = 10000;
    best_height = 10000;
    bestIs = -1;
    for (i = 0; i < count; i++) {
        mode_width = modes[i].Width;
        modeHeight = modes[i].Height;
        hz = modes[i].RefreshRate;
        wok = exact_width ? (mode_width == width) : (mode_width >= width);
        height_ok = exact_height ? (modeHeight == height) : (modeHeight >= height);
        if (wok && height_ok) {
            if (hz == 75 || (hz <= bestHz && bestHz != 75)) {
                if (mode_width < best_width || (mode_width == best_width && modeHeight <= best_height)) {
                    bestHz = hz;
                    best_width = mode_width;
                    best_height = modeHeight;
                    bestIs = i;
                }
            }
        }
    }
    return bestIs;
}

/* Picks five resolutions of the modes: the smallest from 640x480, the largest, the one nearest halfway between, the
 * smallest wider than the first and the largest narrower than the last. */
void FUN_005a7bf0(D3DDISPLAYMODE *modes, int count) {
    unsigned int maxw;
    int index;
    unsigned int w1;
    unsigned int min_height;
    unsigned int h2;

    w1 = 10000;
    min_height = 10000;
    maxw = 0;
    h2 = 0;
    for (index = 0; index < count; index++) {
        if (modes[index].Width >= 640 && modes[index].Height >= 480 && (modes[index].Width < w1 || modes[index].Height < min_height)) {
            pc_mode_list[0] = &modes[index];
            w1 = modes[index].Width;
            min_height = modes[index].Height;
        }
        if (modes[index].Height > h2 || modes[index].Width > maxw) {
            pc_mode_list[4] = &modes[index];
            maxw = modes[index].Width;
            h2 = modes[index].Height;
        }
    }
    pc_mode_list[2] = &modes[FUN_005a7e50(modes, count, (int)(maxw - w1) / 2 + w1, (int)(h2 - min_height) / 2 + min_height)];
    w1 = 10000;
    min_height = 10000;
    maxw = 0;
    h2 = 0;
    for (index = 0; index < count; index++) {
        if (modes[index].Width > pc_mode_list[0]->Width && (modes[index].Width < w1 || modes[index].Height < min_height)) {
            pc_mode_list[1] = &modes[index];
            w1 = modes[index].Width;
            min_height = modes[index].Height;
        }
        if (modes[index].Width < pc_mode_list[4]->Width && (modes[index].Height > h2 || modes[index].Width > maxw)) {
            pc_mode_list[3] = &modes[index];
            maxw = modes[index].Width;
            h2 = modes[index].Height;
        }
    }
}

/* The index of the mode nearest a size: the nearest width first, then the nearest height. */
int FUN_005a7e50(D3DDISPLAYMODE *modes, int count, int width, int height) {
    int ydist;
    int bestx;
    int besty;
    int refresh;
    int xdist;
    int i;
    int closest;

    bestx = 10000;
    besty = 10000;
    refresh = 1000;
    closest = 0;
    for (i = 0; i < count; i++) {
        xdist = abs((int)(modes[i].Width - width));
        if (xdist < bestx) {
            bestx = xdist;
            refresh = modes[i].RefreshRate;
            closest = i;
        }
    }
    for (i = 0; i < count; i++) {
        ydist = abs((int)(modes[i].Height - height));
        xdist = abs((int)(modes[i].Width - width));
        if (xdist == bestx && ydist < besty) {
            besty = ydist;
            refresh = modes[i].RefreshRate;
            closest = i;
        }
    }
    return closest;
}

/* Picks them another way: the smallest from 640x480, from 800x600 and from 1024x768, the largest, and the largest narrower
 * than that. */
void FUN_005a7f60(D3DDISPLAYMODE *modes, int count) {
    unsigned int maxw;
    int index;
    unsigned int w1;
    unsigned int min_height;
    unsigned int h2;

    w1 = 10000;
    min_height = 10000;
    maxw = 0;
    h2 = 0;
    for (index = 0; index < count; index++) {
        if (modes[index].Width >= 640 && modes[index].Height >= 480 && (modes[index].Width < w1 || modes[index].Height < min_height)) {
            pc_mode_list[0] = &modes[index];
            w1 = modes[index].Width;
            min_height = modes[index].Height;
        }
        if (modes[index].Height > h2 || modes[index].Width > maxw) {
            pc_mode_list[4] = &modes[index];
            maxw = modes[index].Width;
            h2 = modes[index].Height;
        }
    }
    w1 = 10000;
    min_height = 10000;
    maxw = 10000;
    h2 = 10000;
    for (index = 0; index < count; index++) {
        if (modes[index].Width >= 800 && modes[index].Height >= 600 && (modes[index].Width < w1 || modes[index].Height < min_height)) {
            pc_mode_list[1] = &modes[index];
            w1 = modes[index].Width;
            min_height = modes[index].Height;
        }
        if (modes[index].Width >= 1024 && modes[index].Height >= 768 && (modes[index].Width < maxw || modes[index].Height < h2)) {
            pc_mode_list[2] = &modes[index];
            maxw = modes[index].Width;
            h2 = modes[index].Height;
        }
    }
    maxw = 0;
    h2 = 0;
    for (index = 0; index < count; index++) {
        if (modes[index].Width < pc_mode_list[4]->Width && (modes[index].Height > h2 || modes[index].Width > maxw)) {
            pc_mode_list[3] = &modes[index];
            maxw = modes[index].Width;
            h2 = modes[index].Height;
        }
    }
}

/* Reads the size, refresh rate and format of listed resolution i. */
void PCGetResolution(int i, int *width, int *height, int *mode_format, int *format, int *refresh) {
    *width = pc_mode_list[i]->Width;
    *height = pc_mode_list[i]->Height;
    *refresh = pc_mode_list[i]->RefreshRate;
    *format = pc_mode_list[i]->Format;
    *mode_format = pc_mode_format[i];
}

/* The same, through another function. */
void PCGetResolutionEx(int i, int *width, int *height, int *mode_format, int *format, int *refresh) {
    PCGetResolution(i, width, height, mode_format, format, refresh);
}

/* The index of the listed resolution of that size, or -1. */
int FUN_005a82c0(int width, int height) {
    int i;

    for (i = 0; i != pc_mode_count; i++) {
        if (pc_mode_list[i]->Width == width && pc_mode_list[i]->Height == height) {
            return i;
        }
    }
    return -1;
}

PCDISPLAY::PCDISPLAY(void) {
    int i;

    d3d = NULL;
    memset(&caps, 0, sizeof(caps));
    font = NULL;
    memset(&pp, 0, sizeof(pp));
    memset(&desktop_mode, 0, sizeof(desktop_mode));
    memset(unknown_1a0, 0, sizeof(unknown_1a0));
    back_buffer = NULL;
    depth_surface = NULL;
    unknown_1fc = NULL;
    unknown_200 = NULL;
    render_surface = NULL;
    render_texture = NULL;
    modes16 = NULL;
    modes17 = NULL;
    force_software = 0;
    force_ref = 0;
    requested_windowed = 1;
    pp.Windowed = 1;
    multisample_type = 0;
    multisample_quality = 0;
    requested_multisample = 0;
    fill_mode = 3; /* D3DFILL_SOLID */
    created = 1;
    unknown_004 = 0;
    multisample_index = 0;
    for (i = 0; i < 4; i++) {
        multisample_types[i] = 0;
    }
    multithreaded = 0;
}

PCDISPLAY::~PCDISPLAY(void) {
    Shutdown();
}

/* Frees the mode lists and releases the surfaces, the font, the device and Direct3D. */
void PCDISPLAY::Shutdown(void) {
    if (modes16 != NULL) {
        delete modes16;
        modes16 = NULL;
    }
    if (modes17 != NULL) {
        delete modes17;
        modes17 = NULL;
    }
    if (unknown_200 != NULL) {
        unknown_200->Release();
        unknown_200 = NULL;
    }
    if (unknown_1fc != NULL) {
        unknown_1fc->Release();
        unknown_1fc = NULL;
    }
    if (back_buffer != NULL) {
        back_buffer->Release();
        back_buffer = NULL;
    }
    if (depth_surface != NULL) {
        depth_surface->Release();
        depth_surface = NULL;
    }
    if (font != NULL) {
        font->Release();
        font = NULL;
    }
    d3dReleaseDevice();
    if (d3d != NULL) {
        d3d->Release();
        d3d = NULL;
    }
}

/* Sets whether the display is requested windowed. */
void PCDISPLAY::SetRequestedWindowed(int windowed) {
    requested_windowed = windowed;
}

/* Sets the requested size and refresh rate. */
void PCDISPLAY::SetRequestedMode(int width, int height, int refresh) {
    requested_width = width;
    requested_height = height;
    requested_refresh = refresh;
}

/* Selects the multisample type by index (an out of range index selects none). */
void PCDISPLAY::SetMultisample(int index) {
    if (index >= 4) {
        index = 0;
    }
    multisample_type = multisample_types[index];
    requested_multisample = index;
}

/* Creates the device, or after it was lost resets it, from the requested mode: sets up the
 * present parameters (window, multisample, refresh rate), recreates the back buffer
 * surfaces and the sampler and render state. */
void PCDISPLAY::CreateOrResetDevice(void) {
    int ks;
    int hr;
    int i;
    D3DDISPLAYMODE *mode;
    RECT rect;
    DWORD a;
    DWORD flags;
    int oks;
    D3DCAPS9 hwcaps;
    int devtype;
    oks = 1;
    d3d->GetDeviceCaps(0, D3DDEVTYPE_HAL, &hwcaps);
    pp.hDeviceWindow = pc_hwnd;
    pp.Windowed = requested_windowed;
    pp.EnableAutoDepthStencil = 1;
    pp.Flags = 0;
    pp.SwapEffect = 1;
    pp.BackBufferCount = 1;
    pp.PresentationInterval = 1;
    multisample_index = requested_multisample;
    pp.MultiSampleType = multisample_type;
    pp.MultiSampleQuality = multisample_quality;
    if (pp.Windowed) {
        rect.left = 0;
        rect.right = requested_width;
        rect.bottom = requested_height;
        rect.top = 0;
        AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, 0);
        rect.right -= rect.left;
        rect.left = 0;
        rect.bottom -= rect.top;
        rect.top = 0;
        MoveWindow(pc_hwnd, rect.left, rect.top, rect.right, rect.bottom, 1);
        pp.BackBufferFormat = 0;
        pp.BackBufferWidth = 0;
        pp.BackBufferHeight = 0;
        pp.FullScreen_RefreshRate = 0;
    } else if (PCDeviceIsAbsent()) {
        pp.BackBufferFormat = desktop_mode.Format;
        pp.BackBufferWidth = requested_width;
        pp.BackBufferHeight = requested_height;
        pp.FullScreen_RefreshRate = requested_refresh;
    } else {
        mode = FindRefreshRate(requested_width, requested_height);
        pp.BackBufferFormat = mode->Format;
        pp.BackBufferWidth = mode->Width;
        pp.BackBufferHeight = mode->Height;
        pp.FullScreen_RefreshRate = mode->RefreshRate;
        if (requested_refresh != 0) {
            pp.FullScreen_RefreshRate = requested_refresh;
        }
    }
    pp.AutoDepthStencilFormat = D3DFMT_D24S8;
    flags = 0;
    if (pc_display.multithreaded) {
        flags |= D3DCREATE_MULTITHREADED;
    }
    if (force_software) {
        flags |= D3DCREATE_SOFTWARE_VERTEXPROCESSING;
    } else if (hwcaps.VertexShaderVersion >= 0xfffe0101) {
        flags |= D3DCREATE_HARDWARE_VERTEXPROCESSING;
    } else if (hwcaps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) {
        flags |= D3DCREATE_MIXED_VERTEXPROCESSING;
    } else {
        flags |= D3DCREATE_SOFTWARE_VERTEXPROCESSING;
    }
    devtype = D3DDEVTYPE_HAL;
    if (force_ref) {
        devtype = D3DDEVTYPE_REF;
    }
    a = 0;
    if (unknown_004 == 0) {
        for (i = 0; i < 4; i++) {
            if (pp.Windowed == 0) {
                oks = 1;
                if (d3d->CheckDeviceMultiSampleType(a, devtype, pp.BackBufferFormat, pp.Windowed, pc_multisample_table[i], NULL) < 0) {
                    oks = 0;
                } else if (d3d->CheckDeviceMultiSampleType(a, devtype, pp.AutoDepthStencilFormat, pp.Windowed, pc_multisample_table[i],
                                                           NULL) < 0) {
                    oks = 0;
                }
            } else {
                oks = 0;
            }
            if (oks) {
                multisample_types[i] = pc_multisample_table[i];
            } else {
                multisample_types[i] = 0;
            }
        }
        multisample_type = pc_multisample_table[multisample_index];
        pp.MultiSampleType = pc_multisample_table[multisample_index];
        unknown_004 = 1;
    }
    if (pp.MultiSampleType) {
        if (pp.Windowed == 0 && created) {
            oks = 1;
            if (d3d->CheckDeviceMultiSampleType(a, devtype, pp.BackBufferFormat, pp.Windowed, pp.MultiSampleType, NULL) < 0) {
                oks = 0;
            } else if (d3d->CheckDeviceMultiSampleType(a, devtype, pp.AutoDepthStencilFormat, pp.Windowed, pp.MultiSampleType, NULL) < 0) {
                oks = 0;
            }
        } else {
            oks = 0;
        }
        if (!oks) {
            pp.MultiSampleType = 0;
            multisample_type = 0;
            multisample_index = 0;
            requested_multisample = 0;
        }
    }
    if (PCDeviceIsAbsent()) {
        d3dCreateDevice(d3d, a, devtype, pp.hDeviceWindow, flags, &pp);
        if (PCDeviceIsAbsent()) {
            pp.BackBufferWidth = 640;
            pp.BackBufferHeight = 480;
            pp.FullScreen_RefreshRate = 60;
            d3dCreateDevice(d3d, a, devtype, pp.hDeviceWindow, flags, &pp);
            if (PCDeviceIsAbsent()) {
                switch (d3d_result) {
                    case 0x88760868:

                        PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState, "Lost d3d device. Application will now exit");
                        break;
                    case 0x8876086a:

                        PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState, "d3d device unavailable. Application will now exit");
                        break;
                    case 0x8876017c:

                        PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState, "Out of Video Memory. Application will now exit");
                        break;
                    default:
                        PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState,

                                                  "Failed to create d3d device. Application will now exit.\nError = 0x%x", d3d_result);
                        break;
                }
            }
            pc_display.pp.BackBufferWidth = 640;
            pc_display.pp.BackBufferHeight = 480;
            pc_config_table[0] = 640;
            pc_config_table[1] = 480;
            pc_config_table[2] = 60;
        }
        nurndr_pixel_width = pc_display.pp.BackBufferWidth;
        nurndr_pixel_height = pc_display.pp.BackBufferHeight;
        PS2_VCNTR_X = nurndr_pixel_width / 2;
        PS2_VCNTR_Y = nurndr_pixel_height / 2;
        CreateDefaultTargets();
    } else if (pc_app_active) {
        hr = PCDeviceTestCooperativeLevel();
        if (hr < 0) {
            switch (hr) {
                case 0x88760868:
                    break;
                case 0x88760869:
                    PCReleaseRenderResources();
                    d3dReset(&pp);
                    PCRecreateRenderResources();
                    break;
                case 0x88760827:

                    FUN_005a91c0("Internal driver error. Application will now shut down. Please restart");
                    SendMessageA(pc_hwnd, WM_CLOSE, 0, 0);
                    break;
                default:

                    FUN_005a91c0("Unknown Error. Aplication will now shut down. Please restart");
                    SendMessageA(pc_hwnd, WM_CLOSE, 0, 0);
                    break;
            }
        } else {
            PCReleaseRenderResources();
            d3dReset(&pp);
            nurndr_pixel_width = pc_display.pp.BackBufferWidth;
            nurndr_pixel_height = pc_display.pp.BackBufferHeight;
            PS2_VCNTR_X = nurndr_pixel_width / 2;
            PS2_VCNTR_Y = nurndr_pixel_height / 2;
            PCRecreateRenderResources();
        }
    } else {
        ReleaseDefaultTargets();
        CreateDefaultTargets();
    }
    d3dGetDeviceCaps(&caps);
    ReleaseDefaultPoolResources();
    d3dSetRenderTarget(0, GetBackBuffer());
    d3dClear(0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0);
    d3dPresent(NULL, NULL, NULL, NULL);
    DetectFeatureSupport();
    for (ks = 0; ks < 8; ks++) {
        d3dSetSamplerState(ks, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        d3dSetSamplerState(ks, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        d3dSetSamplerState(ks, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
    }
    d3dSetRenderState(D3DRS_FILLMODE, fill_mode);
    if (shader_model == 0) {
        d3dSetSoftwareVertexProcessing(0);
    }
}

/* Probes which render target and texture formats the device supports and turns off the
 * features (depth textures, the extra float targets) it can't do. */
void PCDISPLAY::DetectFeatureSupport(void) {
    if (PCDeviceCheckFormat(D3DFMT_D24S8, D3DRTYPE_TEXTURE, D3DUSAGE_DEPTHSTENCIL) < 0) {
        pc_depth_texture_supported = 0;
        pc_depth_texture_enabled = 0;
        pc_extra_targets_supported = 0;
        pc_extra_targets_enabled = 0;
        pc_shadow_map_supported = 0;
        pc_shadow_map_enabled = 0;
        pc_feature_3513e3c = 0;
        pc_feature_3513dd0 = 0;
    } else {
        if (PCDeviceCheckFormat(D3DFMT_A16B16G16R16F, D3DRTYPE_TEXTURE, D3DUSAGE_RENDERTARGET) < 0 ||
            PCDeviceCheckFormat(D3DFMT_A16B16G16R16F, D3DRTYPE_TEXTURE, D3DUSAGE_QUERY_FILTER) < 0 ||
            PCDeviceCheckFormat(D3DFMT_A16B16G16R16F, D3DRTYPE_TEXTURE, D3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING) < 0) {
            pc_extra_targets_supported = 0;
            pc_extra_targets_enabled = 0;
        }
        if (PCDeviceCheckFormat(D3DFMT_G16R16F, D3DRTYPE_TEXTURE, D3DUSAGE_RENDERTARGET) < 0) {
            pc_extra_targets_supported = 0;
            pc_extra_targets_enabled = 0;
        }
    }
}

/* Creates Direct3D, then reads the device caps. */
void PCDISPLAY::InitializeFactory(void) {
    d3d = Direct3DCreate9(32);
    if (d3d == NULL) {
        PCGraphicsFatalDiagnostic(&PCNativeWarningDebugState, "Failed to initialize DirectX");
    }
    GetDeviceCaps();
}

/* Lists the display modes (formats 0x16 and 0x17), builds the resolution list, sets the
 * video mode and the base render states, and creates the debug font. */
void PCDISPLAY::InitializeAdapter(void) {
    int i;
    int j;
    d3d->GetAdapterDisplayMode(0, &desktop_mode);
    mode_count16 = pc_display.d3d->GetAdapterModeCount(0, D3DFMT_X8R8G8B8);
    mode_count17 = pc_display.d3d->GetAdapterModeCount(0, 0x17);
    modes16 = new D3DDISPLAYMODE[mode_count16];
    modes17 = new D3DDISPLAYMODE[mode_count17];
    for (i = 0; i < (int)mode_count16; i++) {
        d3d->EnumAdapterModes(0, D3DFMT_X8R8G8B8, i, &modes16[i]);
    }
    for (j = 0; j < (int)mode_count17; j++) {
        d3d->EnumAdapterModes(0, 0x17, j, &modes17[j]);
    }
    PCBuildResolutionList(modes16, mode_count16, modes17, mode_count17);
    PCSetVideoMode(requested_width, requested_height, 0, requested_windowed);
    d3dSetRenderState(D3DRS_ZENABLE, 1);
    d3dSetRenderState(D3DRS_LIGHTING, 0);
    d3dxCreateFont(14, 0, 0, 0, 0, 0, 0, 0, 0, "Arial", (void **)&font);
}

/* Releases the back buffer and depth surfaces and fetches them again from the device. */
void PCDISPLAY::ReleaseDefaultPoolResources(void) {
    if (back_buffer != NULL) {
        back_buffer->Release();
        back_buffer = NULL;
    }
    if (depth_surface != NULL) {
        depth_surface->Release();
        depth_surface = NULL;
    }
    if (unknown_200 != NULL) {
        unknown_200->Release();
        unknown_200 = NULL;
    }
    if (unknown_1fc != NULL) {
        unknown_1fc->Release();
        unknown_1fc = NULL;
    }
    d3dGetBackBuffer(0, 0, 0, &back_buffer);
    d3dGetDepthStencilSurface(&depth_surface);
}

D3DDISPLAYMODE g_unk036ea5b8;

/* The mode of that size with the highest refresh rate below 95 Hz (in one buffer), or NULL. */
D3DDISPLAYMODE *PCDISPLAY::FindRefreshRate(int width, int height) {
    UINT i;
    UINT h;
    UINT w;

    g_unk036ea5b8.Width = width;
    g_unk036ea5b8.Height = height;
    g_unk036ea5b8.Format = D3DFMT_X8R8G8B8;
    g_unk036ea5b8.RefreshRate = 0;
    w = width;
    h = height;
    for (i = 0; i < mode_count16; i++) {
        if (modes16[i].Width == w && modes16[i].Height == h && modes16[i].Format == D3DFMT_X8R8G8B8 &&
            g_unk036ea5b8.RefreshRate < modes16[i].RefreshRate && modes16[i].RefreshRate < 95) {
            g_unk036ea5b8.RefreshRate = modes16[i].RefreshRate;
        }
    }
    if (g_unk036ea5b8.RefreshRate) {
        return &g_unk036ea5b8;
    }
    g_unk036ea5b8.Format = 0x17;
    g_unk036ea5b8.RefreshRate = 0;
    for (i = 0; i < mode_count17; i++) {
        if (modes17[i].Width == w && modes17[i].Height == h && modes17[i].Format == 0x17 &&
            g_unk036ea5b8.RefreshRate < modes17[i].RefreshRate && modes17[i].RefreshRate < 95) {
            g_unk036ea5b8.RefreshRate = modes17[i].RefreshRate;
        }
    }
    if (g_unk036ea5b8.RefreshRate) {
        return &g_unk036ea5b8;
    }
    FUN_005a91c0("failed to find suitable refresh rate for current resolution");
    return NULL;
}

/* Lists the refresh rates (up to 95 Hz) the modes of that size offer; returns how many. */
int PCDISPLAY::GetRefreshRates(int width, int height, int *rates) {
    int n;
    UINT i;
    n = 0;
    for (i = 0; i < mode_count16; i++) {
        if (modes16[i].Width == width && modes16[i].Height == height && modes16[i].Format == D3DFMT_X8R8G8B8 &&
            modes16[i].RefreshRate <= 95) {
            rates[n] = modes16[i].RefreshRate;
            n++;
        }
    }
    return n;
}

/* The present parameters' full screen refresh rate. */
int PCDISPLAY::GetField188(void) {
    return pp.FullScreen_RefreshRate;
}

/* The back buffer, or the render texture's surface when the display isn't created. */
IDirect3DSurface9 *PCDISPLAY::GetBackBuffer(void) {
    if (IsCreated()) {
        return back_buffer;
    }
    return render_surface;
}

/* The back-buffer sized render target, unless the device is being created. */
IDirect3DTexture9 *PCDISPLAY::GetRenderTexture(void) {
    if (IsCreated()) {
        return NULL;
    }
    return render_texture;
}

/* Without a created display, makes the back-buffer sized render texture and its surface. */
void PCDISPLAY::CreateDefaultTargets(void) {
    if (!IsCreated()) {
        d3dCreateTexture(pp.BackBufferWidth, pp.BackBufferHeight, 1, D3DUSAGE_RENDERTARGET, pp.BackBufferFormat, D3DPOOL_DEFAULT,
                         (void **)&render_texture);
        if (render_texture != NULL) {
            render_texture->GetSurfaceLevel(0, &pc_display.render_surface);
        }
    }
}

void PCDISPLAY::ReleaseDefaultTargets(void) {
    if (render_surface != NULL) {
        render_surface->Release();
        render_surface = NULL;
    }
    if (render_texture != NULL) {
        render_texture->Release();
        render_texture = NULL;
    }
}

void PCDISPLAY::SetCreated(int value) {
    created = value;
}

int PCDISPLAY::IsCreated(void) {
    if (created == 0) {
        return 0;
    }
    return 1;
}

int PCDISPLAY::FUN_005a9a70(void) {
    return multisample_index;
}

/* Selects a multisample type by index when the display is created. */
int PCDISPLAY::SetMultisampleChecked(int index) {
    if (index >= 4 || created == 0) {
        return 0;
    }
    SetMultisample(index);
    return 1;
}

/* Whether the multisample type of that index is supported (none always is). */
int PCDISPLAY::SupportsMultisample(int index) {
    if (index >= 4 || created == 0) {
        return 0;
    }
    if (index == 0) {
        return 1;
    }
    return multisample_types[index] != 0;
}

/* Reads the HAL device caps from Direct3D. */
void PCDISPLAY::GetDeviceCaps(void) {
    d3d->GetDeviceCaps(0, D3DDEVTYPE_HAL, &caps);
}

/* Restarts the frame timing. */
void PCDISPLAY::ResetFrameTimer(void) {
    LARGE_INTEGER counter;
    timer_234 = 0.0f;
    timer_23c = 0;
    timer_238 = 0.5f;
    timer_244 = 0.0f;
    frame_time = 0.0f;
    frame_rate = 0.0f;
    QueryPerformanceFrequency(&timer_frequency);
    QueryPerformanceCounter(&counter);
    timer_240 = (double)counter.QuadPart / timer_frequency.QuadPart;
    timer_230 = timer_240;
    timer_now = 1.0f / 60.0f;
    timer_delta = 1.0f / 60.0f;
    timer_fps = 1.0f;
    QueryPerformanceCounter(&timer_last);
    timer_244 = (double)counter.QuadPart / timer_frequency.QuadPart;
    UpdateFrameTimer();
}

/* The seconds since the frame timer was restarted. */
float PCDISPLAY::FUN_005a9c30(void) {
    LARGE_INTEGER counter;
    float time;

    QueryPerformanceCounter(&counter);
    time = (double)counter.QuadPart / timer_frequency.QuadPart;
    return time - timer_244;
}

/* Measures the last frame: its time, and the frame rate over each second. */
void PCDISPLAY::UpdateFrameTimer(void) {
    float spt;
    LARGE_INTEGER delta;
    LARGE_INTEGER now;
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    spt = 1.0f / freq.QuadPart;
    QueryPerformanceCounter(&now);
    delta.QuadPart = now.QuadPart - timer_last.QuadPart;
    timer_last = now;
    timer_now = now.QuadPart * spt;
    timer_delta = delta.QuadPart * spt;
    pc_frame_counter++;
    if (timer_now - pc_frame_time > 1.0f) {
        timer_fps = pc_frame_counter / (timer_now - pc_frame_time);
        pc_frame_time = timer_now;
        pc_frame_counter = 0;
    }
    frame_time = timer_delta;
    frame_rate = timer_fps;
}

/* The mouse as a pad's stick. */
DIMOUSESTATE g_unk036eadd8;
int g_unk036eade8;
DIMOUSESTATE g_unk036eadf0;
float g_unk036eae04;
float g_unk036eae08;
static const float g_unk0060acf4 = -4.0f;

/* The direction that the mouse last gave. */
void FUN_005a9d80(float *x, float *y) {
    *x = g_unk036eae04;
    *y = g_unk036eae08;
}

/* Reads the mouse: its state, its buttons as bits and its state before. */
int FUN_005a9da0(void) {
    DIMOUSESTATE *mouse;
    int i;

    mouse = NULL;
    mouse = NuPCReadMouse();
    if (mouse != NULL) {
        g_unk036eadd8 = *mouse;
        g_unk036eade8 = 0;
        for (i = 0; i < 4; i++) {
            if (g_unk036eadd8.rgbButtons[i] & 0x80) {
                g_unk036eade8 |= 1 << i;
            }
        }
        mouse = NuPCLastMouse();
        g_unk036eadf0 = *mouse;
        return 1;
    }
    return 0;
}

float FUN_005a9e70(void) {
    FUN_005a9da0();
    return g_unk036eadd8.lX;
}

float FUN_005a9e80(void) {
    FUN_005a9da0();
    return g_unk036eadd8.lY;
}

float FUN_005a9e90(void) {
    FUN_005a9da0();
    return g_unk036eadd8.lZ;
}

/* How far the mouse moved, at most 127 either way, times -4. */
float FUN_005a9ea0(void) {
    float delta;

    FUN_005a9da0();
    delta = g_unk036eadf0.lX - g_unk036eadd8.lX;
    if (abs(delta) >= 127.0f) {
        if (delta > 0.0f) {
            delta = 127.0f;
        } else {
            delta = -127.0f;
        }
    }
    return delta * g_unk0060acf4;
}

/* How far the mouse moved, at most 127 either way, times -4. */
float FUN_005a9f10(void) {
    float delta;

    FUN_005a9da0();
    delta = g_unk036eadf0.lY - g_unk036eadd8.lY;
    if (abs(delta) >= 127.0f) {
        if (delta > 0.0f) {
            delta = 127.0f;
        } else {
            delta = -127.0f;
        }
    }
    return delta * g_unk0060acf4;
}

/* How far the mouse moved, at most 127 either way, times -4. */
float FUN_005a9f80(void) {
    float delta;

    FUN_005a9da0();
    delta = g_unk036eadf0.lZ - g_unk036eadd8.lZ;
    if (abs(delta) >= 127.0f) {
        if (delta > 0.0f) {
            delta = 127.0f;
        } else {
            delta = -127.0f;
        }
    }
    return delta * g_unk0060acf4;
}

/* The mouse's buttons as bits. */
int FUN_005a9ff0(void) {
    FUN_005a9da0();
    return g_unk036eade8;
}

/* Whether the button of that bit is down. */
int FUN_005aa000(int button) {
    FUN_005a9da0();
    switch (button) {
        case 1:
            return (g_unk036eadd8.rgbButtons[0] & 0x80) != 0;
        case 2:
            return (g_unk036eadd8.rgbButtons[1] & 0x80) != 0;
        case 4:
            return (g_unk036eadd8.rgbButtons[2] & 0x80) != 0;
        case 8:
            return (g_unk036eadd8.rgbButtons[3] & 0x80) != 0;
    }
    return 0;
}

int g_unk036eae10;

/* Sets how the mouse steers: turning (0) or sideways (1). */
void FUN_005aa0a0(int mode) {
    g_unk036eae10 = mode;
}

int FUN_005aa0b0(void) {
    return g_unk036eae10;
}

float g_unk0065e0b8 = 1.0f;
float g_unk0065e0bc = 20.0f;
float g_unk0065e0c0 = 25.0f;
int g_unk0065e0c4 = 60;
int g_unk0065e0c8 = 20;
int g_unk0065e0cc[12] = {2, 6, 10, 14, 18, 20, 26, 32, 40, 48, 58, 70};
int g_unk0065e0fc[12] = {120, 110, 100, 90, 80, 70, 60, 50, 40, 30, 20, 10};
u16 g_unk0065e12c[12] = {512, 460, 420, 380, 340, 300, 260, 220, 180, 140, 100, 60};
float g_unk0065e144[12] = {1.0f / 16.0f, 1.0f / 15.0f, 1.0f / 14.0f, 1.0f / 13.0f, 1.0f / 12.0f, 1.0f / 10.0f,
                           1.0f / 9.0f,  1.0f / 8.0f,  1.0f / 7.0f,  1.0f / 6.0f,  1.0f / 5.0f,  1.0f / 4.0f};
float g_unk0065e174 = 12.0f;

/* Sets the mouse's sensitivity, 15 to 26, and keeps it in the settings. */
extern "C" void PCSetQualityLevel(int level) {
    int index;

    g_unk0065e0c8 = level;
    PCSetConfigValue(8, level);
    index = 11 - (level - 15);
    g_unk0065e0bc = g_unk0065e0cc[index];
    g_unk0065e0c4 = g_unk0065e0fc[index];
}

int FUN_005aa110(void) {
    return g_unk0065e0c8;
}

void FUN_005aa120(int level) {
    PCSetQualityLevel(level);
}

int FUN_005aa140(void) {
    return FUN_005aa110();
}

int g_unk036eae14;
int g_unk036eae18;
float g_unk036eae20;
float g_unk036eae24;
int g_unk036eae28;
int g_unk036eae2c;

/* A stick's direction from the mouse, turning: the angle that the mouse moved to is followed, faster the farther off it
 * is. */
void FUN_005aa150(float *out_x, float *out_y) {
    float rate;
    NUVEC fwd;
    int deadzone;
    int slot;
    int unused_2; /* never used: the original's frame has room for it */
    NUVEC rot;
    int diff_angle;
    float speed;

    slot = FUN_005aa110();
    slot = slot - 15;
    deadzone = g_unk0065e12c[slot];
    rate = g_unk0065e144[slot];
    if (out_x == NULL) {
        return;
    }
    if (out_y == NULL) {
        return;
    }
    g_unk036eae2c -= FUN_005a9f10();
    g_unk036eae28 -= FUN_005a9ea0();
    if (abs(g_unk036eae2c) > deadzone || abs(g_unk036eae28) > deadzone) {
        g_unk036eae14 = NuAtan2D(-g_unk036eae28, -g_unk036eae2c);
        g_unk036eae14 &= 0xffff;
        g_unk036eae28 = g_unk036eae2c = 0;
    }
    diff_angle = g_unk036eae14 - g_unk036eae18;
    if (diff_angle < -32767) {
        diff_angle += 0x10000;
    }
    if (diff_angle > 0x8000) {
        diff_angle -= 0x10000;
    }
    if (abs(diff_angle) > 20000) {
        speed = abs(diff_angle);
    } else {
        speed = diff_angle;
        speed *= speed;
        speed *= rate;
        speed *= 0.0001f;
    }
    if (diff_angle >= 0) {
        g_unk036eae18 += (int)speed;
    } else {
        g_unk036eae18 -= (int)speed;
    }
    g_unk036eae18 &= 0xffff;
    fwd.x = 0.0f;
    fwd.y = 0.0f;
    fwd.z = 1.0f;
    NuVecRotateY(&rot, &fwd, g_unk036eae18);
    g_unk036eae24 = rot.x;
    g_unk036eae20 = rot.z;
    *out_x = rot.x;
    *out_y = rot.z;
    g_unk036eae04 = -rot.x;
    g_unk036eae08 = -rot.z;
}

/* Turns that direction to an angle. */
void FUN_005aa370(int angle) {
    NUVEC fwd;
    NUVEC rot;

    g_unk036eae14 = (-angle + 0x8000) & 0xffff;
    g_unk036eae18 = g_unk036eae14;
    fwd.x = 0.0f;
    fwd.y = 0.0f;
    fwd.z = 1.0f;
    NuVecRotateY(&rot, &fwd, g_unk036eae18);
    g_unk036eae04 = -rot.x;
    g_unk036eae08 = -rot.z;
}

float g_unk036eae00;
float g_unk036eae30;
float g_unk036eae34;
int g_unk036eae38;

/* A stick's direction from the mouse: the way it last moved, stretched from the circle to the square. */
void FUN_005aa3e0(float *out_x, float *out_y) {
    float r;
    float xabs;
    int unused; /* these three are never used: the original's frame has room for them */
    int unused_2;
    int now;
    float yabs;
    int unused_3;
    float x;
    float y;

    now = GetTickCount();
    if (now - g_unk036eae38 < g_unk0065e0c4) {
        if (out_x != NULL) {
            *out_x = -g_unk036eae34;
        }
        if (out_y != NULL) {
            *out_y = -g_unk036eae30;
        }
        return;
    }
    g_unk036eae38 = now;
    y = -FUN_005a9f10();
    x = -FUN_005a9ea0();
    r = x * x + y * y;
    if (g_unk0065e0bc * g_unk0065e0bc < r) {
        g_unk0065e0b8 = x;
        g_unk036eae00 = y;
    }
    r = FUN_0057f220(g_unk0065e0b8 * g_unk0065e0b8 + g_unk036eae00 * g_unk036eae00);
    g_unk036eae34 = g_unk0065e0b8 / r;
    g_unk036eae30 = g_unk036eae00 / r;
    g_unk036eae04 = g_unk036eae34;
    g_unk036eae08 = g_unk036eae30;
    xabs = abs(g_unk036eae34);
    yabs = abs(g_unk036eae30);
    if (xabs != 1.0f && yabs != 1.0f) {
        if (xabs > yabs) {
            yabs = (1.0f - xabs) * yabs + yabs;
            xabs = 1.0f;
        } else {
            xabs = (1.0f - yabs) * xabs + xabs;
            yabs = 1.0f;
        }
        if (g_unk036eae34 < 0.0f) {
            g_unk036eae34 = -xabs;
        } else {
            g_unk036eae34 = xabs;
        }
        if (g_unk036eae30 < 0.0f) {
            g_unk036eae30 = -yabs;
        } else {
            g_unk036eae30 = yabs;
        }
    }
    if (out_x != NULL) {
        *out_x = -g_unk036eae34;
    }
    if (out_y != NULL) {
        *out_y = -g_unk036eae30;
    }
}

float g_unk036eae3c;
float g_unk036eae40;
int g_unk036eae44;

/* The same sideways only. */
void FUN_005aa5e0(float *out_x, float *out_y) {
    int tick;
    float mx;
    int unused_2; /* never used: the original's frame has room for it */

    tick = GetTickCount();
    if (tick - g_unk036eae44 < 70) {
        if (out_x != NULL) {
            *out_x = -g_unk036eae40;
        }
        if (out_y != NULL) {
            *out_y = -g_unk036eae3c;
        }
        return;
    }
    g_unk036eae44 = tick;
    mx = -FUN_005a9ea0();
    g_unk036eae3c = 0.0f;
    g_unk036eae40 = mx / 32.0f;
    if (g_unk036eae40 < -1.0f) {
        g_unk036eae40 = -1.0f;
    }
    if (g_unk036eae40 > 1.0f) {
        g_unk036eae40 = 1.0f;
    }
    if (out_x != NULL) {
        *out_x = -g_unk036eae40;
    }
    if (out_y != NULL) {
        *out_y = -g_unk036eae3c;
    }
}

/* The direction in the way that is set. */
void FUN_005aa6c0(float *out_x, float *out_y) {
    if (g_unk036eae10 == 0) {
        FUN_005aa150(out_x, out_y);
    } else if (g_unk036eae10 == 1) {
        FUN_005aa5e0(out_x, out_y);
    }
}

float g_unk036eadd4;
float g_unk036eadec;

/* The way that the mouse last moved, followed by at most 6000 (of 65536) a call. */
void FUN_005aa700(float *out_x, float *out_y) {
    float dx;
    float r;
    float xabs;
    int unused_1; /* these three are never used: the original's frame has room for them */
    int target;
    int unused_2;
    NUVEC rot;
    float yabs;
    NUVEC prev;
    int unused_3;
    float x;
    float y;
    float dy;
    int ang;

    y = -FUN_005a9f10();
    x = -FUN_005a9ea0();
    r = x * x + y * y;
    if (g_unk0065e174 * g_unk0065e174 < r) {
        g_unk036eadec = x;
        g_unk036eadd4 = y;
    }
    r = FUN_0057f220(g_unk036eadec * g_unk036eadec + g_unk036eadd4 * g_unk036eadd4);
    dx = g_unk036eadec / r;
    dy = g_unk036eadd4 / r;
    g_unk036eadec = dx;
    g_unk036eadd4 = dy;
    target = NuAtan2D(dx, dy);
    ang = NuAtan2D(g_unk0065e0b8, g_unk036eae00);
    ang = (ang - target + 0x8000) & 0xffff;
    prev.x = g_unk0065e0b8;
    prev.y = g_unk036eae00;
    prev.z = 0.0f;
    if (ang < 0x8000) {
        if (ang > 6000) {
            ang = -6000;
        } else {
            ang = -ang;
        }
        NuVecRotateZ(&rot, &prev, ang);
    } else {
        if (ang > 0xffff - 6000) {
            ang = 0xffff - ang;
        } else {
            ang = 6000;
        }
        NuVecRotateZ(&rot, &prev, ang);
    }
    dx = rot.x;
    dy = rot.y;
    r = FUN_0057f220(dx * dx + dy * dy);
    dx = dx / r;
    dy = dy / r;
    g_unk0065e0b8 = dx;
    g_unk036eae00 = dy;
    xabs = abs(dx);
    yabs = abs(dy);
    if (xabs != 1.0f && yabs != 1.0f) {
        if (xabs > yabs) {
            yabs = (1.0f - xabs) * yabs + yabs;
            xabs = 1.0f;
        } else {
            xabs = (1.0f - yabs) * xabs + xabs;
            yabs = 1.0f;
        }
        if (dx < 0.0f) {
            dx = -xabs;
        } else {
            dx = xabs;
        }
        if (dy < 0.0f) {
            dy = -yabs;
        } else {
            dy = yabs;
        }
    }
    if (out_x != NULL) {
        *out_x = -dx;
    }
    if (out_y != NULL) {
        *out_y = -dy;
    }
}
