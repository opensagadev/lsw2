// from matohero src/nu2api/nuwin32/pcapi.cpp
#include "nu2api/nuwin32/pcapi.h"
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nuwin32/d3dCalls.h"
extern "C" {
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nuapi.h"
#include "nu2api/nucore/nupad.h"
    void NuGScnSetPCParams(float a, float b, int c);
    void NuFileInitLock(void);
    void NuTimeInitPS(void);
    void NuTimeBarInit(void);
    void NuRndrInitDefaults(void);
    void NuRndrInitBuffers(void);
    void NuLightInit(void);
    void NuTrigInit(void);
    void NuVpInit(void);
    void NuDisplayListInit(VARIPTR *buff, VARIPTR buffend);
    void NuMtlInit(void);
    void NuTexInit(void);
    void NuRndrInitEx(int streambuffersize, VARIPTR *buff, VARIPTR buffend);
    void NuLightMatInit(void);
    void FUN_0057b7a0(void);
    void Unk_00571a10(VARIPTR *buff, VARIPTR buffend);
    void NuSoundSetRequestTable(i16 *tab, int shortcount);
    void NuSoundUpdate(void);
    void NuRndrSetCoordMode(int mode);
    int NuQFntSetCoordinateSystem(int mode);
    void NuRndrQueueInit(VARIPTR *buff, VARIPTR buffend);
    void Set_global_RenderSetting(int feature, int on);
    NUPAD *PCGetController(int port, int slot);
    int CreateGameWindow(HINSTANCE instance, int show);
    int PcReadRegistryLanguage(const char *subkey);
    int PCGetConfigValue(int index);
    void PCSetConfigValue(int index, int value);
    int PCGetHwFeature(int feature);
    int PCDeviceIsAbsent(void);
    void exit(int code);
    extern int nurndrq_max_vtx2d;
    extern int nurndrq_max_vtx3d;
    extern int nurndrq_cmd_size;
    extern HINSTANCE pc_hinstance;
    extern int pc_show_command;
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nuthread.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/numath/numath.h"
    void NuVpSetSize(float w, float h);
    void NuVpUpdate(void);
    extern int nurndr_pixel_width;
    extern int nurndr_pixel_height;
    extern int PS2_VCNTR_X;
    extern int PS2_VCNTR_Y;

    extern "C" void PCFrameLock(void);
    extern "C" void PCFrameUnlock(void);

    /* Later in this file. */
    int PCSetRenderTarget(int target);
    extern "C" void FUN_005dc2c0(void);
    extern "C" void NuRndrQueueCreateBuffers(void);
    void FUN_0055f1f0(void *matrix);
    void PCShutdownRender(void);
}

void FUN_00563f60(int count, VARIPTR *buff, VARIPTR buffend);
void FUN_00571bf0(VARIPTR *buff, VARIPTR buffend);
void FUN_005808f0(VARIPTR *buff, VARIPTR buffend);
void FUN_00596490(void *sfxfileinfo, int sfxfilemax);
extern "C" void PCLoadNuConfig(void);
int FUN_0059bce0(const char *caption, const char *message);
void FUN_0059bcf0(char *title);
void FUN_0059bd00(const char *company, const char *title);
void FUN_0059bd20(int value);
extern "C" int PCInitGraphicsCaps(void);
static void FUN_005a59a0(const char *format, ...);

extern CD3DInput nu_keyboard_owner;
extern int pc_hw_feature_allowed[11];

/* The hardware features to drop when the card lacks them: the flag that says it has the feature, the feature, and the
 * config value that asks for it. */
int g_unk0065df50[5] = {51, 50, 58, 60, 59};
int g_unk0065df68[5] = {1, 0, 8, 10, 9};
int g_unk0065df80[5] = {10, 11, 12, 13, 14};

/* Starts the engine: reads the token list (a token, then its values; 0 ends it), sets up the file system, the window and
 * the display, the hardware features from the config, then each subsystem in turn, allocating from *ptr up to *end (a
 * 64 MB heap first if heap_size is set). */
extern "C" int NuInitHardware(VARIPTR *ptr, VARIPTR *end, int heap_size, ...) {
    VARIPTR block;
    void *sfxfileinfo;
    VARIPTR *mpb_free;
    int ignored;
    int screen_y;
    int video_res_w;
    int soundstream_ptrs[8];
    int *tbhandle;
    NUPAD **pad1;
    int feature_arg;
    int reboot_iop;
    int reverbvol;
    int token29_value_idx;
    int unused2;
    int flickerfix;
    int unknown_34d7618;
    int created_set;
    NUDATHDR *dfs;
    i16 *soundtable;
    VARIPTR *mpb_base;
    int maxtexid;
    int filtermode;
    int video_res_h;
    int token28_num;
    int host;
    char *window_title;
    int screen_width;
    int glassrenderplane;
    int soundstreams_cnt;
    int maxmtl;
    int zmode;
    int cur_fs;
    int sfxfilemax;
    int *cddvdmode;
    int streamchannels;
    int tokid;
    int rndrstreamsize;
    int unused_1_name;
    int soundstreams[8];
    int windowed_val;
    int disabled_feature_arg;
    int soundtablesize;
    int swapmode;
    char *game_name_opt;
    int multithreaded;
    int i;
    unsigned int *tbcols;
    int eject_disc;
    int screen_x;
    char *regkey;
    int sound_enabled;
    int reverbtype;
    NUPAD **pad0;
    va_list args;
    int mpb_size;
    char *company_set;
    int videomode;
    int arg_token28_size;
    int data_streams_set;
    int screen_height;
    static char *dfs_name = "";
    static char *sfxdfs_name;

    cur_fs = 0;
    reboot_iop = 1;
    rndrstreamsize = 0x200000;
    tbcols = NULL;
    tbhandle = NULL;
    sfxfileinfo = NULL;
    sfxfilemax = 0;
    soundtable = NULL;
    soundtablesize = 0;
    sound_enabled = 0;
    reverbtype = 0;
    reverbvol = 0;
    pad0 = NULL;
    pad1 = NULL;
    videomode = 0;
    mpb_base = NULL;
    mpb_size = 0;
    mpb_free = NULL;
    glassrenderplane = 1;
    maxtexid = 0x400;
    filtermode = -1;
    token28_num = 4;
    arg_token28_size = 0x1000;
    token29_value_idx = 0;
    eject_disc = 0;
    unused_1_name = 0;
    unused2 = 0;
    cddvdmode = NULL;
    flickerfix = 0;
    screen_x = 0;
    screen_y = 0;
    video_res_w = 640;
    video_res_h = 224;
    soundstreams_cnt = 0;
    maxmtl = 0x200;
    zmode = 0x18;
    streamchannels = 3;
    data_streams_set = 0;
    swapmode = 2;
    regkey = "TTalesKey";
    window_title = NULL;
    company_set = NULL;
    game_name_opt = NULL;
    unknown_34d7618 = 0;
    windowed_val = 1;
    screen_width = 0;
    screen_height = 0;
    disabled_feature_arg = 0;
    created_set = 0;
    multithreaded = 0;
    NuAPIInit();
    if (heap_size != 0) {
        block.voidptr = NuMemAllocFn(0x4000000, ".\\pcapi.cpp", 136);
        *ptr = block;
        end->intaddr = block.intaddr + 0x4000000;
    }
    for (i = 0; i < 11; i++) {
        pc_hw_feature_allowed[i] = 1;
    }
    NuFileInitLock();
    NuGScnSetPCParams(1.0f, 0.5f, 0);
    va_start(args, heap_size);
    do {
        tokid = va_arg(args, int);
        switch (tokid) {
            case 0:
                break;
            case 6:
                reboot_iop = va_arg(args, int);
                break;
            case 7:
                eject_disc = va_arg(args, int);
                break;
            case 4:
                cur_fs = va_arg(args, int);
                break;
            case 5:
                cddvdmode = va_arg(args, int *);
                break;
            case 0x16:
                dfs_name = va_arg(args, char *);
                break;
            case 0x17:
                sfxdfs_name = va_arg(args, char *);
                break;
            case 8:
                rndrstreamsize = va_arg(args, int);
                break;
            case 9:
                tbhandle = va_arg(args, int *);
                tbcols = va_arg(args, unsigned int *);
                break;
            case 0xa:
                sound_enabled = 1;
                sfxfileinfo = va_arg(args, void *);
                sfxfilemax = va_arg(args, int);
                soundtable = va_arg(args, i16 *);
                soundtablesize = va_arg(args, int);
                break;
            case 0x1a:
                sound_enabled = 0;
                ignored = va_arg(args, int);
                ignored = va_arg(args, int);
                ignored = va_arg(args, int);
                ignored = va_arg(args, int);
                break;
            case 0x21:
                if (soundstreams_cnt == 8) {
                    FUN_005a59a0("Too many soundstreams reserved maximum = %d", 8);
                }
                soundstreams[soundstreams_cnt] = va_arg(args, int);
                soundstream_ptrs[soundstreams_cnt] = va_arg(args, int);
                soundstreams_cnt++;
                break;
            case 0x22:
                streamchannels = va_arg(args, int);
                break;
            case 0xb:
                reverbtype = va_arg(args, int);
                reverbvol = va_arg(args, int);
                break;
            case 0xe:
                pad0 = va_arg(args, NUPAD **);
                break;
            case 0xf:
                pad1 = va_arg(args, NUPAD **);
                break;
            case 0x12:
                videomode = va_arg(args, int);
                if (video_res_h == 224) {
                    switch (videomode) {
                        case 2:
                        case 8:
                            video_res_h = 256;
                    }
                }
                break;
            case 0x1f:
                video_res_w = va_arg(args, int);
                video_res_h = va_arg(args, int);
                break;
            case 0x20:
                swapmode = va_arg(args, int);
                break;
            case 0x24:
                zmode = va_arg(args, int);
                break;
            case 0x13:
                mpb_base = va_arg(args, VARIPTR *);
                mpb_size = va_arg(args, int);
                mpb_free = va_arg(args, VARIPTR *);
                break;
            case 0x14:
                screen_x = va_arg(args, int);
                screen_y = va_arg(args, int);
                break;
            case 0x15:
                glassrenderplane = va_arg(args, int);
                break;
            case 0x18:
                maxtexid = va_arg(args, int);
                break;
            case 0x19:
                filtermode = va_arg(args, int);
                break;
            case 0x1c:
                token28_num = va_arg(args, int);
                arg_token28_size = va_arg(args, int);
                break;
            case 0x1d:
                token29_value_idx = va_arg(args, int);
                break;
            case 0x1e:
                flickerfix = va_arg(args, int);
                break;
            case 0x23:
                maxmtl = va_arg(args, int);
                break;
            case 0x28:
                data_streams_set = va_arg(args, int);
                break;
            case 0x25:
                data_streams_set = va_arg(args, int);
                break;
            case 0x26:
                data_streams_set = va_arg(args, int);
                break;
            case 0x27:
                data_streams_set = va_arg(args, int);
                break;
            case 0x2b:
                regkey = va_arg(args, char *);
                break;
            case 0x2a:
                window_title = va_arg(args, char *);
                break;
            case 0x2c:
                company_set = va_arg(args, char *);
                break;
            case 0x2d:
                game_name_opt = va_arg(args, char *);
                break;
            case 0x2e:
                unknown_34d7618 = va_arg(args, int);
                break;
            case 0x2f:
                windowed_val = va_arg(args, int);
                break;
            case 0x30:
                screen_width = va_arg(args, int);
                screen_height = va_arg(args, int);
                break;
            case 0x31:
                disabled_feature_arg = va_arg(args, int);
                if (disabled_feature_arg < 11) {
                    pc_hw_feature_allowed[disabled_feature_arg] = 0;
                }
                break;
            case 0x32:
                created_set = va_arg(args, int);
                pc_display.SetCreated(created_set);
                break;
            case 0x33:
                nurndrq_max_vtx2d = va_arg(args, int);
                break;
            case 0x34:
                nurndrq_max_vtx3d = va_arg(args, int);
                break;
            case 0x35:
                nurndrq_cmd_size = va_arg(args, int);
                break;
            case 0x36:
                multithreaded = va_arg(args, int);
                break;
            default:
                FUN_005a59a0("Unknown token %d in NuInitHardware", tokid);
                break;
        }
    } while (tokid != 0);
    va_end(args);
    host = NuFileInitEx(cur_fs, reboot_iop, eject_disc);
    if (dfs_name != NULL && *dfs_name != '\0') {
        dfs = NuDatOpen(dfs_name, NULL, NULL);
        NuDatSet(dfs);
    }
    PcReadRegistryLanguage(regkey);
    if (window_title != NULL) {
        FUN_0059bcf0(window_title);
    }
    if (company_set != NULL && game_name_opt != NULL) {
        FUN_0059bd00(company_set, game_name_opt);
    }
    if (unknown_34d7618 != 0) {
        FUN_0059bd20(unknown_34d7618);
    }
    if (!FUN_0059bce0("DirectX 9.0c not installed", "This application requires DirectX 9.0c to run.")) {
        exit(1);
    }
    if (screen_width != 0 && screen_height != 0) {
        pc_display.SetRequestedMode(screen_width, screen_height, 0);
    }
    pc_display.SetRequestedWindowed(windowed_val);
    pc_display.multithreaded = multithreaded;
    PCLoadNuConfig();
    if (!CreateGameWindow(pc_hinstance, pc_show_command)) {
        exit(1);
    }
    NuRndrQueueInit(ptr, *end);
    PCInitGraphicsCaps();
    Set_global_RenderSetting(1, PCGetConfigValue(0xa));
    Set_global_RenderSetting(0, PCGetConfigValue(0xb));
    Set_global_RenderSetting(8, PCGetConfigValue(0xc));
    Set_global_RenderSetting(10, PCGetConfigValue(0xd));
    Set_global_RenderSetting(9, PCGetConfigValue(0xe));
    Set_global_RenderSetting(4, PCGetConfigValue(0xf));
    for (feature_arg = 0; feature_arg < 5; feature_arg++) {
        if (!PCGetHwFeature(g_unk0065df50[feature_arg])) {
            PCSetConfigValue(g_unk0065df80[feature_arg], 0);
            Set_global_RenderSetting(g_unk0065df68[feature_arg], 0);
        }
    }
    SetCursor(NULL);
    if (!PCDeviceIsAbsent()) {
        d3dShowCursor(FALSE);
    }
    NuTimeInitPS();
    NuTimeBarInit();
    NuRndrInitDefaults();
    NuRndrInitBuffers();
    NuLightInit();
    NuTrigInit();
    NuVpInit();
    NuDisplayListInit(ptr, *end);
    NuMtlInit();
    NuTexInit();
    NuRndrInitEx(0x200000, ptr, *end);
    NuLightMatInit();
    FUN_0057b7a0();
    Unk_00571a10(ptr, *end);
    FUN_005808f0(ptr, *end);
    FUN_00571bf0(ptr, *end);
    FUN_00563f60(0x80, ptr, *end);
    if (sound_enabled) {
        FUN_00596490(sfxfileinfo, sfxfilemax);
    }
    if (sfxfileinfo != NULL && soundtable != NULL && soundtablesize != 0) {
        NuSoundSetRequestTable(soundtable, soundtablesize);
    }
    NuSoundUpdate();
    NuRndrSetCoordMode(0);
    NuQFntSetCoordinateSystem(1); /* NUQFNT_CSMODE_PS2 */
    if (pad0 != NULL) {
        *pad0 = PCGetController(0, 0);
    }
    if (pad1 != NULL) {
        *pad1 = PCGetController(1, 0);
    }
    return 1;
}

/* Printed a message in a debug build. */
static void FUN_005a59a0(const char *format, ...) {
}

/* The time in milliseconds, and the time since a start. */
int getsysticks(void) {
    return GetTickCount();
}

extern "C" int getsysticks_c(void) {
    return GetTickCount();
}

int getelapsedticks(int start) {
    int now;

    now = GetTickCount();
    return now - start;
}

extern "C" int getelapsedticks_c(int start) {
    int now;

    now = GetTickCount();
    return now - start;
}

/* Whether a pad is missing: 0 when it is there. */
extern "C" int PCGetKeyFlag(int index) {
    return nu_keyboard_owner.pad_status[index];
}

/* The critical section that the frame and the loaders share. */
int pc_frame_section;

extern "C" void PCFrameLock(void) {
    NuThreadCriticalSectionBegin(pc_frame_section);
}

extern "C" void PCFrameUnlock(void) {
    NuThreadCriticalSectionEnd(pc_frame_section);
}

/* Printed a message in a debug build. */
static void FUN_005a5fd0(const char *format, ...) {
}

/* Printed a message in a debug build. */
static void FUN_005a5fe0(const char *format, ...) {
}

void NudxInput_Clearflags(void);
D3DMATRIX pc_world_identity;

extern "C" void PCSetWorldIdentity(void) {
    FUN_0055f1f0(&pc_world_identity);
    d3dSetTransform(D3DTS_WORLD, &pc_world_identity);
}

int pc_rendertarget_dirty;
int pc_rendertarget_current;

extern "C" void PCInvalidateRenderTarget(void) {
    pc_rendertarget_dirty = 1;
    pc_rendertarget_current = -1;
}

/* Steps with nothing to do on the PC. */
extern "C" {
    int NUAPIRestoreDeviceObjects(void);
    int NUAPIReleaseDeviceObjects(void);
    void FUN_00555ed0(void);
    void FUN_005621f0(void);
    void FUN_00562200(void);
    void FUN_00581250(void);
    void FUN_00581260(void);
}

/* A texture's surface for a level. */
extern "C" void NudxTx_GetTextureSurface(void *texture, int level, void **surface) {
    if (texture == NULL) {
        FUN_005a5fe0("NudxTx_GetTextureSurface , pTexture = NULL");
    } else if (((IDirect3DTexture9 *)texture)->GetSurfaceLevel(level, (IDirect3DSurface9 **)surface) < 0) {
        FUN_005a5fd0("Failed to d3dGetSurfaceLevel");
    }
}

/* A texture's surface description for a level (in one buffer). */
static D3DSURFACE_DESC pc_texture_desc;

extern "C" D3DSURFACE_DESC *NudxTx_GetTextureDesc(void *texture, int level) {
    if (texture != NULL) {
        if (((IDirect3DTexture9 *)texture)->GetLevelDesc(level, &pc_texture_desc) < 0) {
            FUN_005a5fd0("Failed to d3dGetLevelDesc");
        }
    } else {
        return NULL;
    }
    return &pc_texture_desc;
}

/* Starts a frame on a render target, setting it first unless it's the current one. */
extern "C" int PCBeginScene(int target) {
    if (target - 1 != pc_rendertarget_current || target != -1) {
        PCSetRenderTarget(target);
    }
    d3dBeginScene();
    return 0;
}

extern "C" {
    void DebrisReleaseD3DBuffers(void);
    void NuRndrQueueReleaseBuffers(void);
    void NuRndrQueueCreateBuffers(void);
    void PCResetDevice(void);
    void NuRndrReleaseVertexBuffer(void);
    void NuRndrCreateVertexBuffer(void);
    void NuDlistReleaseVertexBuffer(void);
    void NuDlistCreateVertexBuffer(void);
    void DebrisCreateD3DBuffers(void);
    void NuWaterReleaseForReset(void);
    void NuTexReleaseForReset(void);
    void NuTexRecreateRenderTargets(void);
}

void NuFmvLostDevice(void);
void NuFmvMtlLostDevice(void);
void NuFmvResetDevice(void);
void NuFmvMtlResetDevice(void);

/* Releases the default-pool resources before a device reset (or at shutdown): unbinds the
 * textures and streams, then the effects, the render queue's buffers, the display's
 * surfaces and targets, every module's vertex buffers, the font and the movie player's. */
extern "C" void PCReleaseRenderResources(void) {
    if (!PCDeviceIsAbsent()) {
        d3dSetTexture(0, NULL);
        d3dSetTexture(1, NULL);
        d3dSetTexture(2, NULL);
        d3dSetTexture(3, NULL);
        d3dSetStreamSource(0, NULL, 0, 0);
        d3dSetStreamSource(1, NULL, 0, 0);
        d3dSetStreamSource(2, NULL, 0, 0);
        d3dSetStreamSource(3, NULL, 0, 0);
    }
    PCEffectsOnLostDevice();
    FUN_00562200();
    NUAPIReleaseDeviceObjects();
    FUN_00581250();
    NuRndrQueueReleaseBuffers();
    if (pc_display.back_buffer != NULL) {
        pc_display.back_buffer->Release();
        pc_display.back_buffer = NULL;
    }
    if (pc_display.depth_surface != NULL) {
        pc_display.depth_surface->Release();
        pc_display.depth_surface = NULL;
    }
    if (pc_display.unknown_200 != NULL) {
        pc_display.unknown_200->Release();
        pc_display.unknown_200 = NULL;
    }
    if (pc_display.unknown_1fc != NULL) {
        pc_display.unknown_1fc->Release();
        pc_display.unknown_1fc = NULL;
    }
    pc_display.ReleaseDefaultTargets();
    PCReleaseOffscreenTargets();
    NuRndrReleaseVertexBuffer();
    NuDlistReleaseVertexBuffer();
    NuEmptyFolded();
    DebrisReleaseD3DBuffers();
    NuWaterReleaseForReset();
    NuTexReleaseForReset();
    if (pc_display.font != NULL) {
        pc_display.font->Release();
        pc_display.font = NULL;
    }
    NuFmvLostDevice();
    NuFmvMtlLostDevice();
}

/* Makes everything PCReleaseRenderResources released again, after the reset. */
extern "C" void PCRecreateRenderResources(void) {
    pc_display.DetectFeatureSupport();
    PCInvalidateRenderTarget();
    pc_display.CreateDefaultTargets();
    FUN_00581260();
    NuRndrQueueCreateBuffers();
    PCEffectsOnResetDevice();
    pc_display.ReleaseDefaultPoolResources();
    PCCreateOffscreenTargets();
    NuRndrCreateVertexBuffer();
    NuDlistCreateVertexBuffer();
    DebrisCreateD3DBuffers();
    NuEmptyFolded();
    NUAPIRestoreDeviceObjects();
    FUN_005621f0();
    NuTexRecreateRenderTargets();
    d3dxCreateFont(14, 0, 0, 0, FALSE, 0, 0, 0, 0, "Arial", (void **)&pc_display.font);
    PCResetDevice();
    NuFmvResetDevice();
    NuFmvMtlResetDevice();
}

/* Switches the display to a mode: full screen at the refresh rate, or a window. */
extern "C" void PCSetVideoMode(int width, int height, int refresh, int windowed) {
    if (windowed == 0) {
        pc_display.SetRequestedMode(width, height, refresh);
        pc_display.SetRequestedWindowed(0);
    } else {
        pc_display.SetRequestedWindowed(1);
        pc_display.SetRequestedMode(width, height, 0);
    }
    pc_display.CreateOrResetDevice();
}

extern "C" int PCGetRefreshRates(int width, int height, int *rates) {
    return pc_display.GetRefreshRates(width, height, rates);
}

extern "C" int PCDisplayGetField188(void) {
    return pc_display.GetField188();
}

extern "C" void PCCopyBackBuffer(IDirect3DSurface9 *surface) {
    d3dStretchRect(pc_display.GetBackBuffer(), NULL, surface, NULL, D3DTEXF_NONE);
}

/* Releases a COM object, if there is one. */
extern "C" int PCReleaseComObject(IUnknown *object) {
    if (object != NULL) {
        object->Release();
        object = NULL;
    }
    return 0;
}

/* Creates a texture: a managed one with its mip levels, or a one-level render target. */
extern "C" void NudxTx_CreateTexture(int format, int width, int height, int levels, int rendertarget, void **texture) {
    if (rendertarget == 0) {
        d3dCreateTexture(width, height, levels, 0, format, D3DPOOL_MANAGED, texture);
    } else {
        d3dCreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, format, D3DPOOL_DEFAULT, texture);
    }
}

NUVEC pc_stored_vec;

extern "C" NUVEC PCStoreVec3(float x, float y, float z) {
    pc_stored_vec.x = x;
    pc_stored_vec.y = y;
    pc_stored_vec.z = z;
    return pc_stored_vec;
}

int pc_rendertarget_index;

extern "C" int PCSetRenderTarget(int target) {
    NUSYSTEX *systex;
    IDirect3DSurface9 *surface;
    D3DVIEWPORT9 viewport;
    D3DSURFACE_DESC desc;
    int ind;
    ind = target - 1;
    if (ind == pc_rendertarget_index) {
        /* (already current) */
    } else {
        pc_rendertarget_index = ind;
    }
    if (ind == 0) {
        d3dSetRenderTarget(0, pc_display.GetBackBuffer());
        d3dSetDepthStencilSurface(pc_display.depth_surface);
        pc_display.GetBackBuffer()->GetDesc(&desc);
        nurndr_pixel_width = desc.Width;
        nurndr_pixel_height = desc.Height;
        nurndr_pixel_width = pc_display.pp.BackBufferWidth;
        nurndr_pixel_height = pc_display.pp.BackBufferHeight;
    } else {
        surface = NULL;
        systex = NuTexGetSysTex(ind + 1);
        ((IDirect3DTexture9 *)systex->d3dtexture)->GetSurfaceLevel(0, &surface);
        d3dSetRenderTarget(0, surface);
        d3dSetDepthStencilSurface(NULL);
        desc = *NudxTx_GetTextureDesc(systex->d3dtexture, 0);
        nurndr_pixel_width = desc.Width;
        nurndr_pixel_height = desc.Height;
        if (surface != NULL) {
            surface->Release();
            surface = NULL;
        }
    }
    viewport.Height = nurndr_pixel_height;
    viewport.Width = nurndr_pixel_width;
    viewport.MinZ = 0.0f;
    viewport.MaxZ = 1.0f;
    viewport.X = 0;
    viewport.Y = 0;
    d3dSetViewport(&viewport);
    NuVpSetSize(nurndr_pixel_width * 16.0f, nurndr_pixel_height * 16.0f);
    NuVpUpdate();
    PS2_VCNTR_X = nurndr_pixel_width / 2;
    PS2_VCNTR_Y = nurndr_pixel_height / 2;
    return 0;
}

/* Puts the device's render, sampler and texture stage states back to the game's defaults. */
extern "C" void PCResetDevice(void) {
    int i;
    PCFrameLock();
    d3dSetRenderState(D3DRS_LIGHTING, FALSE);
    d3dSetRenderState(7 /* D3DRS_ZENABLE */, TRUE);
    d3dSetRenderState(14 /* D3DRS_ZWRITEENABLE */, TRUE);
    d3dSetRenderState(15 /* D3DRS_ALPHATESTENABLE */, FALSE);
    d3dSetRenderState(D3DRS_SRCBLEND, 2 /* D3DBLEND_ONE */);
    d3dSetRenderState(D3DRS_DESTBLEND, 1 /* D3DBLEND_ZERO */);
    d3dSetRenderState(24 /* D3DRS_ALPHAREF */, 0);
    d3dSetRenderState(25 /* D3DRS_ALPHAFUNC */, 8 /* D3DCMP_ALWAYS */);
    d3dSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    d3dSetRenderState(52 /* D3DRS_STENCILENABLE */, FALSE);
    for (i = 0; i < 8; i++) {
        d3dSetSamplerState(i, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        d3dSetSamplerState(i, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        d3dSetSamplerState(i, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
    }
    d3dSetTexture(0, NULL);
    d3dSetTexture(1, NULL);
    d3dSetRenderState(22 /* D3DRS_CULLMODE */, D3DCULL_NONE);
    d3dSetTextureStageState(1, 1 /* D3DTSS_COLOROP */, 1 /* D3DTOP_DISABLE */);
    d3dSetTextureStageState(1, 4 /* D3DTSS_ALPHAOP */, 1 /* D3DTOP_DISABLE */);
    PCFrameUnlock();
}

/* Meant to pick the value nearest a target (75, for refresh rates); as written it keeps
 * any value within 10000 of the one before. */
extern "C" int PCPickClosestValue(int unused, int *values, int count) {
    int target;
    int bestdiff;
    int i;
    int closest;
    target = 75;
    closest = 0;
    bestdiff = 10000;
    for (i = 0; i < count; i++) {
        if (abs(values[i] - closest) < bestdiff) {
            closest = values[i];
        }
    }
    return closest;
}

/* Chains the particle sets' DMA tags: each points at the next, the last ends the chain. */
extern "C" void LinkDmaParticalSets(int **table, int count) {
    int *tag;
    int i;
    tag = table[count - 1];
    *tag = (*tag & 0x8fffffff) + 0x60000000;
    for (i = count - 2; i >= 0; i--) {
        tag = table[i];
        *tag = (*tag & 0x8fffffff) + 0x20000000;
        tag[1] = (int)table[i + 1];
    }
}

extern int pc_extra_targets_enabled;
extern "C" void PCSetVertexDeclaration(int type);
extern "C" void DebrisReleaseD3DBuffers(void);
extern "C" void PCReleaseRenderResources(void);
extern "C" void NuRndrQueueReleaseBuffers(void);
extern "C" int pc_render_flags;
extern IDirect3DSurface9 *pc_target_quarter_surface;
int pc_copy_back_buffer_pending;
int pc_unknown_3518780;
int pc_feature_3513dec;
int pc_feature_3513e0c;

struct PC_SCREEN_VERTEX {
    NUVEC pos;
    float rhw;
    unsigned int colour;
    float u;
    float v;
};

/* Draws the render texture over the screen (half-texel offset, clamped, linear) into the
 * back buffer; while the device is being created, only resets the state. */
extern "C" void PCDrawFullscreenQuad(void) {
    PC_SCREEN_VERTEX quad[4];

    if (pc_display.IsCreated()) {
        d3dSetRenderTarget(0, pc_display.GetBackBuffer());
        d3dSetVertexShader(NULL);
        d3dSetPixelShader(NULL);
        d3dSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        d3dSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        d3dSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    } else {
        d3dSetRenderTarget(0, pc_display.back_buffer);
        d3dSetVertexShader(NULL);
        d3dSetPixelShader(NULL);
        d3dBeginScene();
        quad[0].pos = PCStoreVec3(0.0f, 0.0f, 0.5f);
        quad[0].rhw = 1.0f;
        quad[0].colour = 0xffffffff;
        quad[0].u = 1.0f / pc_display.pp.BackBufferWidth / 2.0f + 0.0f;
        quad[0].v = 1.0f / pc_display.pp.BackBufferHeight / 2.0f + 0.0f;
        quad[1].pos = PCStoreVec3((float)pc_display.pp.BackBufferWidth, 0.0f, 0.5f);
        quad[1].rhw = 1.0f;
        quad[1].colour = 0xffffffff;
        quad[1].u = 1.0f / pc_display.pp.BackBufferWidth / 2.0f + 1.0f;
        quad[1].v = 1.0f / pc_display.pp.BackBufferHeight / 2.0f + 0.0f;
        quad[2].pos = PCStoreVec3((float)pc_display.pp.BackBufferWidth, (float)pc_display.pp.BackBufferHeight, 0.5f);
        quad[2].rhw = 1.0f;
        quad[2].colour = 0xffffffff;
        quad[2].u = 1.0f / pc_display.pp.BackBufferWidth / 2.0f + 1.0f;
        quad[2].v = 1.0f / pc_display.pp.BackBufferHeight / 2.0f + 1.0f;
        quad[3].pos = PCStoreVec3(0.0f, (float)pc_display.pp.BackBufferHeight, 0.5f);
        quad[3].rhw = 1.0f;
        quad[3].colour = 0xffffffff;
        quad[3].u = 1.0f / pc_display.pp.BackBufferWidth / 2.0f + 0.0f;
        quad[3].v = 1.0f / pc_display.pp.BackBufferHeight / 2.0f + 1.0f;
        d3dSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        d3dSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        d3dSetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        d3dSetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        d3dSetSamplerState(1, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        d3dSetSamplerState(1, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        PCSetVertexDeclaration(0x13);
        d3dSetTexture(0, (IDirect3DBaseTexture9 *)pc_display.GetRenderTexture());
        d3dSetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        d3dSetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        d3dSetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        d3dSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        d3dSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        d3dSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        d3dDrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad, sizeof(PC_SCREEN_VERTEX));
        d3dEndScene();
    }
}

/* Ends the frame (NuRndrClear calls it): the back buffer copy if one was asked for, the
 * full-screen pass, Present, back to the back buffer; counts the frame, clears the polled
 * pads and sets up the next frame's target. */
extern "C" int PCPresentFrame(void) {
    if (pc_copy_back_buffer_pending) {
        PCCopyBackBuffer(pc_target_quarter_surface);
    }
    pc_copy_back_buffer_pending = 0;
    PCDrawFullscreenQuad();
    d3dPresent(NULL, NULL, NULL, NULL);
    d3dSetRenderTarget(0, pc_display.GetBackBuffer());
    pc_unknown_3518780 = 0;
    pc_render_flags++;
    NudxInput_Clearflags();
    if (pc_extra_targets_enabled) {
        if (pc_feature_3513dec && pc_feature_3513e0c) {
            PCRestoreBackBufferTarget(1);
        } else {
            PCRestoreBackBufferTarget(0);
        }
    } else {
        PCRestoreBackBufferTarget(0);
    }
    return 0;
}

/* Sets up the display adapter and frame timer, the keyboard and mouse, the render queue
 * buffers and the warning box; the frame critical section unless the device is
 * multithreaded. */
extern "C" void PCInitPlatform(HWND hwnd, HINSTANCE instance) {
    if (!pc_display.multithreaded) {
        pc_frame_section = NuThreadCreateCriticalSection();
    }
    pc_display.InitializeAdapter();
    pc_display.ResetFrameTimer();
    nu_keyboard_owner.Initialize(hwnd, instance);
    PCInvalidateRenderTarget();
    FUN_005dc2c0();
    FUN_00581260();
    NuRndrQueueCreateBuffers();
    PCNativeWarningDebugState.Initialize();
}

/* Releases the effects, the textures, the render queue buffers and the debris buffers. */
extern "C" void PCShutdownRender(void) {
    PCReleaseEffectPool();
    FUN_00555ed0();
    NuTexClose();
    FUN_00581250();
    NuRndrQueueReleaseBuffers();
    DebrisReleaseD3DBuffers();
}
