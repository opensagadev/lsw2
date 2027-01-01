// from matohero src/nu2api/nuwin32/pcapi.cpp
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/pcapi.h"
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nu3d/d3dx9_api.h"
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
#include "nu2api/nu3d/numtl.h"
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
    void PCShutdownRender(void);
}

extern "C" void NuAnimInit(int max_joints, VARIPTR *buff, VARIPTR buffend);
void FUN_00571bf0(VARIPTR *buff, VARIPTR buffend);
void FUN_005808f0(VARIPTR *buff, VARIPTR buffend);
extern "C" int NuSoundInitEx(void *sfxfileinfo, int sfxfilemax);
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
    NuAnimInit(0x80, ptr, *end);
    if (sound_enabled) {
        NuSoundInitEx(sfxfileinfo, sfxfilemax);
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

extern "C" {
#include "nu2api/nu3d/nuqfnt.h"
    float NuQFntPrintLenV(VUFNT *font, const char *format, va_list arguments);
    void NuQFntPrintV(VUFNT *font, const char *format, va_list arguments);
    void NuQFntSetPointSize(VUFNT *font, float width, float height);
    float NuQFntLenScale(void);
    float NuQFntHeightScale(void);
    extern float g_unk03898ce8;
    extern int g_unk0369d4fc;
    extern int g_unk0369d500;
    extern int g_unk0369d504;
    extern int g_unk0369d508;
    extern int g_unk0369d51c;
    extern int g_unk0369d520;
}

void FUN_0059bd80(void);

/* Prints a debug text in a colour at a place: aligned left (0), right (1) or centred (2). */
extern "C" void FUN_005a5a60(unsigned int colour, float x, float y, int align, const char *format, ...) {
    va_list argptr;
    float len;

    va_start(argptr, format);
    len = NuQFntPrintLenV((VUFNT *)system_qfont, format, argptr);
    x += NuQFntLenScale() * 1.0f;
    y -= NuQFntHeightScale() * 0.5f;
    switch (align) {
        case 0:
            NuQFntMove((VUFNT *)system_qfont, x, y, 0.0f);
            break;
        case 1:
            NuQFntMove((VUFNT *)system_qfont, x - len, y, 0.0f);
            break;
        case 2:
            NuQFntMove((VUFNT *)system_qfont, x - len / 2.0f, y, 0.0f);
            break;
    }
    NuQFntSetColour(system_qfont, colour);
    NuQFntPrintV((VUFNT *)system_qfont, format, argptr);
    va_end(argptr);
}

/* The same with a black shadow behind it. */
extern "C" void FUN_005a5b60(unsigned int colour, float x, float y, int align, const char *format, ...) {
    va_list argptr;
    float len;

    va_start(argptr, format);
    len = NuQFntPrintLenV((VUFNT *)system_qfont, format, argptr);
    switch (align) {
        case 0:
            NuQFntMove((VUFNT *)system_qfont, x, y, 0.0f);
            break;
        case 1:
            NuQFntMove((VUFNT *)system_qfont, x - len, y, 0.0f);
            break;
        case 2:
            NuQFntMove((VUFNT *)system_qfont, x - len / 2.0f, y, 0.0f);
            break;
    }
    NuQFntSetColour(system_qfont, 0x80000000);
    NuQFntPrintV((VUFNT *)system_qfont, format, argptr);
    x += NuQFntLenScale() * 1.0f;
    y -= NuQFntHeightScale() * 0.5f;
    switch (align) {
        case 0:
            NuQFntMove((VUFNT *)system_qfont, x, y, 0.0f);
            break;
        case 1:
            NuQFntMove((VUFNT *)system_qfont, x - len, y, 0.0f);
            break;
        case 2:
            NuQFntMove((VUFNT *)system_qfont, x - len / 2.0f, y, 0.0f);
            break;
    }
    NuQFntSetColour(system_qfont, colour);
    NuQFntPrintV((VUFNT *)system_qfont, format, argptr);
    va_end(argptr);
}

/* Prints the frame rate and what the last frame drew, then clears those counts. */
extern "C" void FUN_005a5d00(float x, float y) {
    float fps;
    float h;

    NuQFntPushPrintMode(2);
    NuQFntPushCoordinateSystem(1);
    NuQFntSet((VUFNT *)system_qfont);
    NuQFntSetPointSize((VUFNT *)system_qfont, 1.0f, 1.0f);
    h = NuQFntHeight(system_qfont) * 0.8f;
    if (g_unk03898ce8 > 0.0f) {
        fps = 1.0f / g_unk03898ce8;
    } else if (pc_display.frame_rate > 0.0f) {
        fps = pc_display.frame_rate;
    } else {
        fps = 9999.0f;
    }
    FUN_005a5a60(0x80008080, x, y, 0, "FPS %3.1f", fps);
    y += h;
    FUN_005a5a60(0x80008080, x, y, 0, "Scene Gobj drawn %d of %d", g_unk0369d500, g_unk0369d4fc);
    y += h;
    FUN_005a5a60(0x80008080, x, y, 0, "Opaque Geoms drawn %d", g_unk0369d51c);
    y += h;
    FUN_005a5a60(0x80008080, x, y, 0, "Trans Geoms drawn %d", g_unk0369d520);
    y += h;
    FUN_005a5a60(0x80008080, x, y, 0, "Total 3d geoms drawn %d", g_unk0369d508);
    y += h;
    FUN_005a5a60(0x80008080, x, y, 0, "Total DIP calls %d", draw_indexed_primitive_count);
    y += h;
    FUN_005a5a60(0x80008080, x, y, 0, "Total DP calls %d", draw_primitive_count);
    y += h;
    FUN_005a5a60(0x80008080, x, y, 0, "Blank 3d Gobjs drawn %d", g_unk0369d504);
    y += h;
    NuQFntPopPrintMode();
    NuQFntPopCoordinateSystem();
    FUN_0059bd80();
}

extern "C" void FUN_005a5f20(void) {
    FUN_005a5d00(0.0f, 160.0f);
}

/* Printed a message in a debug build. */
static void FUN_005a5fd0(const char *format, ...) {
}

/* Printed a message in a debug build. */
static void FUN_005a5fe0(const char *format, ...) {
}

void NudxInput_Clearflags(void);
D3DXMATRIX pc_world_identity;

extern "C" void PCSetWorldIdentity(void) {
    D3DXMatrixIdentity(&pc_world_identity);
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

extern "C" int FUN_005a6060(void) {
    FUN_005a5fe0("NudxFw_GetBackBufferCopyTID function is broken");
    return 0;
}

extern "C" int FUN_005a6080(void) {
    return 1;
}

extern "C" int FUN_005a6090(void) {
    return 1;
}

extern "C" int FUN_005a60a0(void) {
    return 1;
}

extern "C" IDirect3DSurface9 *FUN_005a60b0(void) {
    return pc_display.back_buffer;
}

extern "C" IDirect3DSurface9 *FUN_005a60c0(void) {
    return pc_display.depth_surface;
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

/* Locks a whole vertex buffer; returns its vertices. */
extern "C" void *FUN_005a6390(IDirect3DVertexBuffer9 *buffer) {
    void *data;

    buffer->Lock(0, 0, &data, 0);
    return data;
}

extern "C" int FUN_005a63c0(IDirect3DVertexBuffer9 *buffer) {
    buffer->Unlock();
    return 0;
}

/* Locks a part of a vertex buffer. */
extern "C" void *FUN_005a63e0(IDirect3DVertexBuffer9 *buffer, int offset, int size) {
    void *data;

    buffer->Lock(offset, size, &data, 0);
    return data;
}

/* Direct3D's primitive type for the game's. */
extern "C" int FUN_005a6410(int type) {
    switch (type) {
        case 0:
            return 1;
        case 1:
        case 4:
            return 2;
        case 2:
        case 5:
            return 4;
        case 3:
        case 6:
            return 5;
    }
    FUN_005a5fd0("NudxFw_GetD3DPrimType : Unknown primitive type!");
    return 1;
}

/* Locks a texture's level, or a rectangle of it. */
extern "C" void NudxTx_LockTextureRect(IDirect3DTexture9 *texture, int level, const RECT *rect, int flags, D3DLOCKED_RECT *locked) {
    if (texture == NULL) {
        return;
    }
    if (texture->LockRect(level, locked, rect, flags) < 0) {
        FUN_005a5fd0("Failed to  pTexture->LockRect");
    }
}

extern "C" void NudxTx_UnlockTextureRect(IDirect3DTexture9 *texture, int level) {
    if (texture == NULL) {
        return;
    }
    if (texture->UnlockRect(level) < 0) {
        FUN_005a5fd0("Failed to  pTexture->UnlockRect");
    }
}

extern "C" void PCCopyBackBuffer(IDirect3DSurface9 *surface) {
    d3dStretchRect(pc_display.GetBackBuffer(), NULL, surface, NULL, D3DTEXF_NONE);
}

extern "C" void *FUN_005a6520(IDirect3DVertexBuffer9 *buffer, int offset, int size) {
    return FUN_005a63e0(buffer, offset, size);
}

extern "C" HRESULT FUN_005a6540(int offset, int size, void **data, int flags, IDirect3DVertexBuffer9 *buffer) {
    return buffer->Lock(offset, size, data, flags);
}

extern "C" HRESULT FUN_005a6570(IDirect3DVertexBuffer9 *buffer) {
    return buffer->Unlock();
}

extern "C" ULONG FUN_005a6590(IUnknown *object) {
    return object->Release();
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

extern "C" void NuBuildGammaTable(float gamma, float scale, unsigned char *table);

unsigned char g_unk036e9eb0[256];

/* Gives the screen a gamma. */
extern "C" void FUN_005a6620(float gamma) {
    int j;
    WORD ramp[3][256];
    int value;

    NuBuildGammaTable(gamma, 1.0f, g_unk036e9eb0);
    for (j = 0; j < 256; j++) {
        value = g_unk036e9eb0[j];
        value <<= 8;
        ramp[0][j] = value;
        ramp[1][j] = value;
        ramp[2][j] = value;
    }
    PCDeviceSetGammaRamp(ramp);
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

struct PC_SCREEN_VERTEX {
    NUVEC pos;
    float rhw;
    unsigned int colour;
    float u;
    float v;
};

extern "C" int NuKeyboard(int key);

int g_unk036e9fb4;

/* Nothing in the game reads these. */
int g_unk0065dfa0 = 0xff0000ff;
int g_unk0065dfa4 = 0xf6;
int g_unk0065dfa8 = 2;
float g_unk0065dfac = 235.0f;

/* The texture that FUN_005a7280 shows, and its square. */
int g_unk0065dfb4 = 1;
PC_SCREEN_VERTEX g_unk0065dfb8[4] = {
    {{0.0f, 0.0f, 0.01f}, 0.1f, 0xffffffff, 0.0f, 0.0f},
    {{150.0f, 0.0f, 0.01f}, 0.1f, 0xffffffff, 1.0f, 0.0f},
    {{0.0f, 150.0f, 0.01f}, 0.1f, 0xffffffff, 0.0f, 1.0f},
    {{150.0f, 150.0f, 0.01f}, 0.1f, 0xffffffff, 1.0f, 1.0f},
};

/* Shows a texture in the screen's corner; F8 and F9 pick the next and the one before (held with shift: quickly), F10 goes
 * back to the first. */
extern "C" void FUN_005a7280(void) {
    D3DMATERIAL9 material;

    d3dSetVertexShader(NULL);
    PCSetVertexDeclaration(0x13);
    d3dSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    d3dSetRenderState(28 /* D3DRS_FOGENABLE */, FALSE);
    d3dSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    d3dSetRenderState(140 /* D3DRS_FOGVERTEXMODE */, 0);
    d3dSetRenderState(D3DRS_ZENABLE, FALSE);
    d3dSetRenderState(D3DRS_SRCBLEND, 2 /* D3DBLEND_ONE */);
    d3dSetRenderState(D3DRS_DESTBLEND, 1 /* D3DBLEND_ZERO */);
    material.Diffuse.r = 1.0f;
    material.Diffuse.g = 1.0f;
    material.Diffuse.b = 1.0f;
    material.Diffuse.a = 1.0f;
    material.Ambient.r = 1.0f;
    material.Ambient.g = 1.0f;
    material.Ambient.b = 1.0f;
    material.Ambient.a = 1.0f;
    material.Specular.r = 1.0f;
    material.Specular.g = 1.0f;
    material.Specular.b = 1.0f;
    material.Specular.a = 1.0f;
    material.Emissive.r = 1.0f;
    material.Emissive.g = 1.0f;
    material.Emissive.b = 1.0f;
    material.Emissive.a = 1.0f;
    material.Power = 1.0f;
    d3dSetMaterial(&material);
    d3dSetTextureStageState(0, D3DTSS_COLOROP, 4 /* D3DTOP_MODULATE */);
    d3dSetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    d3dSetTexture(0, (IDirect3DBaseTexture9 *)NuTexGetD3DTexture(g_unk0065dfb4));
    d3dBeginScene();
    d3dDrawPrimitiveUP(5 /* D3DPT_TRIANGLESTRIP */, 2, g_unk0065dfb8, sizeof(PC_SCREEN_VERTEX));
    d3dEndScene();
    if (NuKeyboard(DIK_F8) && !g_unk036e9fb4) {
        g_unk0065dfb4++;
        if (g_unk0065dfb4 > 1023) {
            g_unk0065dfb4 = 1023;
        }
        if (NuKeyboard(DIK_LSHIFT) + NuKeyboard(DIK_RSHIFT) == 0) {
            g_unk036e9fb4 = 1;
        }
    }
    if (NuKeyboard(DIK_F9) && !g_unk036e9fb4) {
        g_unk0065dfb4--;
        if (g_unk0065dfb4 < 0) {
            g_unk0065dfb4 = 0;
        }
        if (NuKeyboard(DIK_LSHIFT) + NuKeyboard(DIK_RSHIFT) == 0) {
            g_unk036e9fb4 = 1;
        }
    }
    if (!NuKeyboard(DIK_F8) && !NuKeyboard(DIK_F9)) {
        g_unk036e9fb4 = 0;
    }
    if (NuKeyboard(DIK_F10)) {
        g_unk0065dfb4 = 0;
    }
}

extern "C" void FUN_005a74c0(void) {
    nu_keyboard_owner.ReInitialize();
}

/* Makes a string of wide characters of one of bytes; size is the room in characters. */
extern "C" HRESULT FUN_005a74d0(WCHAR *dest, const char *src, int size) {
    int res;

    if (dest == NULL || src == NULL || size < 1) {
        return E_INVALIDARG;
    }
    res = MultiByteToWideChar(CP_ACP, 0, src, -1, dest, size);
    dest[size - 1] = 0;
    if (res == 0) {
        return E_FAIL;
    }
    return S_OK;
}

extern "C" HRESULT FUN_005a7530(WCHAR *dest, const char *src, int size) {
    if (dest == NULL || src == NULL || size < 1) {
        return E_INVALIDARG;
    }
    return FUN_005a74d0(dest, src, size);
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

extern "C" void FUN_005a7780(void) {
}

extern "C" HRESULT __stdcall D3DXSaveTextureToFileA(const char *file, int format, void *texture, const void *palette);

/* Saves a material's texture as a bitmap. */
extern "C" void FUN_005a7790(NUMTL *mtl, const char *file) {
    void *texture;

    if (mtl->tid) {
        texture = NuTexGetD3DTexture(mtl->tid);
        D3DXSaveTextureToFileA(file, 0, texture, NULL);
    }
}

extern "C" IDirect3DSurface9 *PCGetBackBuffer(void) {
    return pc_display.GetBackBuffer();
}

extern "C" IDirect3DTexture9 *FUN_005a77e0(void) {
    return pc_display.GetRenderTexture();
}

extern "C" int FUN_005a77f0(void) {
    return pc_display.IsCreated();
}

extern "C" int FUN_005a7800(void) {
    return pc_display.FUN_005a9a70();
}

extern "C" int FUN_005a7810(int index) {
    return pc_display.SetMultisampleChecked(index);
}

extern "C" int FUN_005a7830(int index) {
    return pc_display.SupportsMultisample(index);
}

extern "C" void FUN_005a7850(int width, int height, int refresh) {
    pc_display.SetRequestedMode(width, height, refresh);
}

extern "C" void FUN_005a7870(int windowed) {
    pc_display.SetRequestedWindowed(windowed);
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
extern "C" int pc_copy_back_buffer_pending = 0;
extern "C" int pc_unknown_3518780 = 0;
int pc_feature_3513dec;
int pc_feature_3513e0c;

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

extern "C" int FUN_005a6c60(void) {
    return pc_display.pp.BackBufferWidth;
}

extern "C" int FUN_005a6c70(void) {
    return pc_display.pp.BackBufferHeight;
}

extern "C" int NudxFw_IsFullscreen(void) {
    if (pc_display.pp.Windowed) {
        return 0;
    }
    return 1;
}

IDirect3DVolumeTexture9 *g_unk036e9e68;

/* Makes a cube texture (size texels a side) of how much a point light gives: none at the middle's distance and on the
 * faces, the most in the middle. */
extern "C" void FUN_005a6ca0(int size) {
    unsigned int diff;
    int jj;
    int j;
    float d;
    unsigned char c;
    unsigned int *pixels;
    unsigned char *table;
    D3DLOCKED_BOX lockbox;
    unsigned char ay;
    int i;
    unsigned char a;
    int count;

    d3dCreateVolumeTexture(size, size, size, 0, 0, 32 /* D3DFMT_A8B8G8R8 */, D3DPOOL_MANAGED, (void **)&g_unk036e9e68);
    g_unk036e9e68->LockBox(0, &lockbox, NULL, 0);
    pixels = (unsigned int *)lockbox.pBits;
    table = new unsigned char[size];
    for (i = 0; i < size; i++) {
        d = i;
        d = d - (size / 2.0f - 0.5f);
        d = d / (size / 2.0f - 0.5f);
        d = d * d;
        if (d > 1.0f) {
            d = 1.0f;
        }
        if (d < 0.0f) {
            d = 0.0f;
        }
        table[i] = d * 255.0f;
        table[0] = 255;
        table[size - 1] = 255;
    }
    count = 0;
    for (i = 0; i < size; i++) {
        a = table[i];
        for (j = 0; j < size; j++) {
            ay = table[j];
            for (jj = 0; jj < size; jj++) {
                c = table[jj];
                diff = a + ay + c;
                if (diff > 255) {
                    diff = 255;
                }
                diff = 255 - diff;
                pixels[count] = 0xff000000 | (diff & 0xff) << 16 | (diff & 0xff) << 8 | (diff & 0xff);
                count++;
            }
        }
    }
    delete table;
    g_unk036e9e68->UnlockBox(0);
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

extern "C" void FUN_005a6f30(void) {
    pc_display.UpdateFrameTimer();
}

extern "C" void FUN_005a6f40(float *time) {
    *time = pc_display.frame_time;
}

/* Times the frame: the last one's time, at most the maximum, or the default before there was one. */
extern "C" float NudxFw_ClockTickAndClampedFrameTime(float standard, float maximum) {
    float time;

    pc_display.UpdateFrameTimer();
    time = pc_display.frame_time;
    if (time <= 0.0f) {
        return standard;
    }
    if (time > maximum) {
        return maximum;
    }
    return time;
}

char g_unk036ae500[20000];
int g_unk036e9e58;

extern "C" void FUN_005a6fa0(void) {
    memset(g_unk036ae500, 0, sizeof(g_unk036ae500));
    g_unk036e9e58 = 1;
}

extern "C" void *FUN_005a6fd0(IDirect3DVertexBuffer9 *buffer) {
    void *data;
    void *res;

    buffer->Lock(0, 0, &data, 0);
    res = data;
    return data;
}

extern "C" int FUN_005a7000(IDirect3DVertexBuffer9 *buffer) {
    int res = 0;

    buffer->Unlock();
    return res;
}

extern "C" void *FUN_005a7020(IDirect3DVertexBuffer9 *buffer, int flags) {
    void *data;

    buffer->Lock(0, 0, &data, flags);
    return data;
}

extern "C" DWORD FUN_005a7050(IDirect3DTexture9 *texture) {
    DWORD res;

    res = texture->GetLevelCount();
    return res;
}

void NuSoundExitThreads(void);

/* Closes what PCInitPlatform opened. */
void FUN_005a7070(void) {
    PCNativeWarningDebugState.Shutdown();
    nu_keyboard_owner.Release();
    PCReleaseRenderResources();
    pc_display.Shutdown();
    NuSoundExitThreads();
}

extern "C" float FUN_005a70a0(void) {
    float res;

    res = pc_display.FUN_005a9c30();
    return res;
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

extern "C" void FUN_005a76c0(void *ramp) {
    PCDeviceSetGammaRamp(ramp);
}

WORD g_unk036e9fb8[3][256];

/* The screen's gamma ramp. */
extern "C" void *FUN_005a76e0(void) {
    d3dGetGammaRamp(g_unk036e9fb8);
    return g_unk036e9fb8;
}

extern "C" void FUN_005a7700(void) {
}
