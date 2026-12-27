// from matohero src/nu2api/nufmv/pc/Bink/dsplay_bink.cpp
#include <windows.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "nu2api/nu3d/d3d9_api.h"
#include "nu2api/nu3d/d3dx9_api.h"

extern "C" {
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nu3d/nutex.h"
#include "nu2api/nucore/folded.h"
}

#include "nu2api/nufmv/nufmv.h"
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nufmv/pc/Bink/bink.h"

extern "C" void FUN_00571ab0(int unused);
void NuFmvMtlLostDevice(void);
void NuFmvMtlResetDevice(void);
void NuFmvLostDevice(void);
void NuFmvResetDevice(void);

struct binktextures_s;

typedef struct binkplayer_s {
    HBINK bink;
    int unknown_04;
    struct binktextures_s *textures;
    int unknown_0c;
    int playing;
    NUTEX tex; /* a material's render target */
    int unknown_30;
    int unknown_34;
    int tid;
    IDirect3DSurface9 *surface; /* tex's, drawn into instead of the screen */
    int width;
    int height;
    int lost; /* 1: the textures, 2: the surface were released for a lost device */
    int aspect;
} BINKPLAYER;

typedef struct binktextures_s {
    IDirect3DDevice9 *device;
    D3DFORMAT format;
    int surfacetype;
    int alpha;
    int bpp;
    unsigned int width;
    unsigned int height;
    unsigned int next; /* the tile to lock next, or the single texture's locked flag */
    int single;
    int pitch; /* tiles: a row of the whole movie, 16-byte aligned (unused) */
    unsigned int ntiles;
    unsigned int tilesx; /* whole tiles across and down */
    unsigned int tilesy;
    unsigned int edgew; /* the right and bottom edge tiles' texture sizes, or 0 */
    unsigned int edgeh;
    unsigned int remx; /* the pixels left over at the right and bottom */
    unsigned int remy;
    unsigned int tilesize;
    IDirect3DTexture9 **tiles;  /* ntiles of them, after this struct */
    IDirect3DTexture9 *texture; /* single */
} BINKTEXTURES;

/* A pre-transformed, textured vertex (D3DFVF_XYZRHW | DIFFUSE | SPECULAR | TEX1). */
typedef struct binkvertex_s {
    float x;
    float y;
    float z;
    float rhw;
    D3DCOLOR diffuse;
    D3DCOLOR specular;
    float u;
    float v;
} BINKVERTEX;

typedef struct binkd3d_s {
    IDirect3D9 *d3d;
    IDirect3DDevice9 *device;
    HWND hwnd;
    int format_alpha;
    int format;
    int bpp_alpha;
    int bpp;
    int surfacetype_alpha;
    int surfacetype;
    int nonpow2; /* the device takes textures of any size */
} BINKD3D;

void BinkPlayerUpdate(BINKPLAYER *player);
BINKTEXTURES *BinkTexturesCreateTiled(BINKD3D *d3d, unsigned int width, unsigned int height, int alpha, unsigned int tilesize);
void BinkTexturesDrawTiled(BINKTEXTURES *tex, float x, float y, float xscale, float yscale, float alpha);

extern "C" {

    extern int pc_app_active;
    int PCProcessMessages(void);
    void PCCheckDevice(void);
    void NuFmvStopSound(int stopstreams);
    void PcInput_ClearPolledFlags(void);
    int NuRndrBeginScene(int hRT);
    void NuRndrEndScene(void);

    void *NuFmvGetSoundFactory(void);
    IDirect3DDevice9 *d3dGetDevice(void);
    void d3dSetRenderTarget(int index, IDirect3DSurface9 *surface);
    void d3dRelease(void **obj);
}

void NuFmvClose(void);
int NuFmvUpdate(void);
void BinkSleep(int us);
void BinkPlayerRender(BINKPLAYER *player);
void BinkPlayerClose(BINKPLAYER *player);
void BinkPlayerLostDevice(BINKPLAYER *player);
void BinkPlayerResetDevice(BINKPLAYER *player);
int BinkFindFormats(IDirect3D9 *d3d, D3DFORMAT adapterformat, BINKD3D *bink);
BINKTEXTURES *BinkTexturesCreate(BINKD3D *d3d, unsigned int width, unsigned int height, int alpha, unsigned int tilesize);
void BinkTexturesFree(BINKTEXTURES *tex);
int BinkTexturesLock(BINKTEXTURES *tex, void **dest, int *pitch, int *type, int *x, int *y, int *w, int *h);
void BinkTexturesUnlock(BINKTEXTURES *tex);
void BinkTexturesDraw(BINKTEXTURES *tex, float x, float y, float xscale, float yscale, float alpha);
void BinkD3DBeginFrame(BINKD3D *d3d);
void BinkD3DEndFrame(BINKD3D *d3d);

typedef struct nufmvmtl_pc_s {
    NUFMVMTL fmv;
    BINKPLAYER player;
} NUFMVMTL_PC;

typedef void nufmvrenderfn(void);

/* Called to draw over the movie each frame (NUFMV_PLAYTOK_RENDER_CALLBACK). */
static nufmvrenderfn *nufmv_renderfn;

static BINKPLAYER nufmv_player;

static IDirect3DSurface9 *nufmv_depth;

static IDirect3DSurface9 *nufmv_rt;

/* Not static: the original reloads it after every store through it. */
BINKD3D *bink_d3d;

/* BinkCopyToBufferRect's surface type for each of our surface types. */
static unsigned int bink_surface_type[10];

static int bink_sleep_over;

static int bink_sleep_owed;

static int bink_timer_ready;

HWND pc_hwnd;

static int bink_copyall = 1;

static LARGE_INTEGER bink_timer_freq = {1000};

/* Draws the render callback's frame over the movie, if there is one. */
void NuFmvRenderCallback(void) {
    if (nufmv_renderfn != NULL && NuRndrBeginScene(1)) {
        FUN_00571ab0(0);
        nufmv_renderfn();
        NuRndrEndScene();
    }
}

/* Closes NuFmvPlayV's movie, putting back the render target and depth buffer it drew
 * without and clearing the screen. */
void NuFmvClose(void) {
    BinkPlayerClose(&nufmv_player);
    if (nufmv_depth != NULL) {
        nufmv_depth->Release();
        d3dGetDevice()->SetDepthStencilSurface(nufmv_depth);
        nufmv_depth = NULL;
    }
    if (nufmv_rt != NULL) {
        nufmv_rt->Release();
        d3dGetDevice()->SetRenderTarget(0, nufmv_rt);
        d3dGetDevice()->Clear(0, NULL, D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
        d3dGetDevice()->Present(NULL, NULL, NULL, NULL);
        nufmv_rt = NULL;
    }
}

/* Plays one frame when it's due. Returns whether the movie is still playing. */
int NuFmvUpdate(void) {
    Sleep(1);
    BinkPlayerUpdate(&nufmv_player);
    return nufmv_player.playing;
}

/* Fills bink_surface_type (Bink's BINKSURFACE* numbers). */
void BinkSetupSurfaceTypes(void) {
    bink_surface_type[8] = 1;
    bink_surface_type[9] = 2;
    bink_surface_type[0] = 3;
    bink_surface_type[6] = 4;
    bink_surface_type[1] = 5;
    bink_surface_type[7] = 6;
    bink_surface_type[2] = 9;
    bink_surface_type[3] = 10;
    bink_surface_type[4] = 8;
    bink_surface_type[5] = 7;
}

/* Sleeps us microseconds, in whole milliseconds once over 1000 are owed, carrying what
 * Sleep overshoots into the next call. */
void BinkSleep(int us) {
    LARGE_INTEGER start;
    LARGE_INTEGER end;

    if (!bink_timer_ready) {
        bink_timer_ready = 1;
        QueryPerformanceFrequency(&bink_timer_freq);
    }
    bink_sleep_owed += us;
    if (bink_sleep_owed - bink_sleep_over > 1000) {
        bink_sleep_owed -= bink_sleep_over;
        QueryPerformanceCounter(&start);
        Sleep(bink_sleep_owed / 1000);
        QueryPerformanceCounter(&end);
        end.QuadPart = (ULONGLONG)((end.QuadPart - start.QuadPart) * 1000000) / (ULONGLONG)bink_timer_freq.QuadPart;
        bink_sleep_over = end.LowPart - bink_sleep_owed;
        bink_sleep_owed %= 1000;
    }
}

/* Draws the movie's frame scaled to fill its target: the screen (shown at the end) or
 * the material's texture. Widescreen movies (aspect) are stretched 1.25 times taller and
 * moved up an eighth. */
void BinkPlayerRender(BINKPLAYER *player) {
    IDirect3DDevice9 *device;
    D3DXMATRIX world;
    D3DXMATRIX proj;
    D3DXMATRIX view;
    float xscale;
    float y;
    float yscale;

    if (pc_app_active) {
        device = bink_d3d->device;
        if (player->surface != NULL) {
            device->SetRenderTarget(0, player->surface);
        } else {
            device->SetRenderTarget(0, pc_display.back_buffer);
        }
        BinkD3DBeginFrame(bink_d3d);
        device->SetVertexShader(NULL);
        device->SetPixelShader(NULL);
        device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        device->SetRenderState(D3DRS_ZENABLE, FALSE);
        device->SetRenderState(D3DRS_LIGHTING, FALSE);
        device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        device->SetRenderState(D3DRS_ALPHAREF, 0x10);
        device->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
        device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
        device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        device->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
        device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
        device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        device->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        device->SetTransform(D3DTS_WORLD, D3DXMatrixIdentity(&world));
        D3DXMatrixOrthoLH(&proj, 2.0f, 2.0f, 1.0f, 10.0f);
        device->SetTransform(D3DTS_PROJECTION, &proj);
        device->SetTransform(D3DTS_VIEW, D3DXMatrixIdentity(&view));
        y = 0.5f;
        xscale = (float)player->width / (float)player->bink->Width;
        yscale = (float)player->height / (float)player->bink->Height;
        if (player->aspect) {
            y = -player->height * 0.125f;
            yscale *= 1.25f;
        }
        BinkTexturesDraw(player->textures, 0.5f, y, xscale, yscale, 1.0f);
        if (player->surface == NULL) {
            BinkD3DEndFrame(bink_d3d);
        } else {
            device->EndScene();
        }
    }
}

/* Decodes the current frame and copies it into the movie's textures. */
int BinkPlayerBlit(BINKPLAYER *player, BINKTEXTURES *tex, int unknown) {
    void *dest;
    int pitch;
    int type;
    int x;
    int y;
    int w;
    int h;

    BinkDoFrame(player->bink);
    while (BinkTexturesLock(tex, &dest, &pitch, &type, &x, &y, &w, &h)) {
        BinkCopyToBufferRect(player->bink, dest, pitch, player->bink->Height, 0, 0, x, y, w, h,
                             bink_surface_type[type] | (bink_copyall ? BINKCOPYALL : 0));
        BinkTexturesUnlock(tex);
    }
    return 0;
}

void BinkPlayerClose(BINKPLAYER *player) {
    IDirect3DDevice9 *device;

    if (bink_d3d != NULL) {
        device = bink_d3d->device;
        if (device != NULL) {
            device->SetTexture(0, NULL);
        }
        d3dSetRenderTarget(0, pc_display.GetBackBuffer());
    }
    if (player->textures != NULL) {
        BinkTexturesFree(player->textures);
        player->textures = NULL;
    }
    if (player->bink != NULL) {
        BinkClose(player->bink);
        player->bink = NULL;
    }
    if (player->surface != NULL) {
        d3dRelease((void **)&player->surface);
    }
}

/* Lets the textures and surface go before the Direct3D device is reset, noting which
 * to remake. */
void BinkPlayerLostDevice(BINKPLAYER *player) {
    IDirect3DDevice9 *device;

    player->lost = 0;
    if (player->bink != NULL) {
        if (player->textures != NULL) {
            if (bink_d3d != NULL) {
                device = bink_d3d->device;
                if (device != NULL) {
                    device->SetTexture(0, NULL);
                }
            }
            BinkTexturesFree(player->textures);
            player->textures = NULL;
            player->lost = 1;
        }
        if (player->surface != NULL) {
            d3dRelease((void **)&player->surface);
            player->lost |= 2;
        }
    }
}

/* Remakes them after the reset. */
void BinkPlayerResetDevice(BINKPLAYER *player) {
    IDirect3DTexture9 *texture;

    if (player->bink != NULL && bink_d3d != NULL && player->lost) {
        if (player->lost & 1) {
            player->textures = BinkTexturesCreate(bink_d3d, player->bink->Width, player->bink->Height, 0, 0x100);
        }
        if (player->lost & 2) {
            texture = (IDirect3DTexture9 *)NuTexGetD3DTexture(player->tid);
            if (texture != NULL) {
                texture->GetSurfaceLevel(0, &player->surface);
            }
        }
        player->lost = 0;
    }
}

typedef struct binkformat_s {
    D3DFORMAT format;
    int surfacetype;
    int bpp;
    int alpha;
} BINKFORMAT;

/* Picks the first texture format the device takes, best first, and the first with
 * alpha. Returns whether both were found. */
int BinkFindFormats(IDirect3D9 *d3d, D3DFORMAT adapterformat, BINKD3D *bink) {
    BINKFORMAT formats[7] = {
        {D3DFMT_X8R8G8B8, 0, 4, 0}, {D3DFMT_R8G8B8, 8, 3, 0},   {D3DFMT_R5G6B5, 3, 2, 0},   {D3DFMT_X1R5G5B5, 2, 2, 0},
        {D3DFMT_A8R8G8B8, 1, 4, 1}, {D3DFMT_A4R4G4B4, 5, 2, 1}, {D3DFMT_A1R5G5B5, 4, 2, 1},
    };
    unsigned int i;

    for (i = 0; i < 7; i++) {
        if (d3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, adapterformat, 0, D3DRTYPE_TEXTURE, formats[i].format) >= 0) {
            bink->format = formats[i].format;
            bink->surfacetype = formats[i].surfacetype;
            bink->bpp = formats[i].bpp;
            break;
        }
    }
    if (i == 7) {
        return 0;
    }
    for (i = 0; i < 7; i++) {
        if (formats[i].alpha &&
            d3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, adapterformat, 0, D3DRTYPE_TEXTURE, formats[i].format) >= 0) {
            bink->format_alpha = formats[i].format;
            bink->surfacetype_alpha = formats[i].surfacetype;
            bink->bpp_alpha = formats[i].bpp;
            break;
        }
    }
    return i != 7;
}

/* Clears the screen to black and starts a frame. */
void BinkD3DBeginFrame(BINKD3D *d3d) {
    if (d3d != NULL) {
        d3d->device->Clear(0, NULL, D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
        d3d->device->BeginScene();
    }
}

/* Ends the frame, draws the render callback over it and shows it. */
void BinkD3DEndFrame(BINKD3D *d3d) {
    if (d3d != NULL) {
        d3d->device->EndScene();
        NuFmvRenderCallback();
        d3d->device->Present(NULL, NULL, NULL, NULL);
    }
}

/* The texture size for size texels: the next power of two up to 1024. */
static unsigned int BinkRoundSize(unsigned int size) {
    if (size > 16) {
        if (size > 64) {
            if (size > 128) {
                if (size > 256) {
                    return size > 512 ? 1024 : 512;
                }
                return 256;
            }
            return 128;
        }
        return size > 32 ? 64 : 32;
    }
    if (size > 4) {
        return size > 8 ? 16 : 8;
    }
    if (size > 2) {
        return 4;
    }
    return size;
}

/* A width x height texture, dynamic if the device allows (else managed), cleared to
 * zero. pitch is unused. */
IDirect3DTexture9 *BinkCreateTexture(IDirect3DDevice9 *device, D3DFORMAT format, int pitch, int bpp, unsigned int width,
                                     unsigned int height) {
    IDirect3DTexture9 *texture;
    D3DLOCKED_RECT lr;
    unsigned char *bits;
    unsigned int y;
    unsigned int rowbytes;

    texture = NULL;
    if (device->CreateTexture(width, height, 1, D3DUSAGE_DYNAMIC, format, D3DPOOL_DEFAULT, &texture, NULL) >= 0 ||
        device->CreateTexture(width, height, 1, 0, format, D3DPOOL_MANAGED, &texture, NULL) >= 0) {
        if (texture->LockRect(0, &lr, NULL, 0) >= 0) {
            rowbytes = bpp * width;
            bits = (unsigned char *)lr.pBits;
            for (y = 0; y < height; y++) {
                memset(bits, 0, rowbytes);
                bits += lr.Pitch;
            }
            texture->UnlockRect(0);
        }
    }
    return texture;
}

/* Draws the current texture as a w x h quad at (x, y), scaled, with alpha in the
 * vertex colours. */
static void BinkDrawQuad(IDirect3DDevice9 *device, float x, float y, float xscale, float yscale, int w, int h, float alpha) {
    BINKVERTEX v[4];

    v[0].x = x;
    v[0].y = y;
    v[0].z = 0.0f;
    v[0].rhw = 1.0f;
    v[0].diffuse = ((int)(alpha * 255.0f) << 24) | 0xffffff;
    v[0].specular = v[0].diffuse;
    v[0].u = 0.0f;
    v[0].v = 0.0f;
    v[1] = v[0];
    v[1].x = w * xscale + x;
    v[1].u = 1.0f;
    v[2] = v[0];
    v[2].y = h * yscale + y;
    v[2].v = 1.0f;
    v[3] = v[1];
    v[3].y = v[2].y;
    v[3].v = 1.0f;
    device->SetVertexShader(NULL);
    device->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1);
    device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(BINKVERTEX));
}

/* Opaque movies draw without blending; translucent ones blend by texture and vertex
 * alpha. */
static void BinkTexturesSetStates(BINKTEXTURES *tex, float alpha) {
    if (alpha >= 0.9999 && !tex->alpha) {
        tex->device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        tex->device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        tex->device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        tex->device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    } else {
        tex->device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        tex->device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        tex->device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        tex->device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        tex->device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        tex->device->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        tex->device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    }

    tex->device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
}

void BinkTexturesFreeTiled(BINKTEXTURES *tex) {
    unsigned int i;

    if (tex->tiles != NULL) {
        for (i = 0; i < tex->ntiles; i++) {
            if (tex->tiles[i] != NULL) {
                tex->tiles[i]->Release();
            }
        }
        tex->tiles = NULL;
        free(tex);
    }
}

/* Locks the next tile and says where it goes in the movie; 0 (and back to the first
 * tile) when all are done. */
int BinkTexturesLockTiled(BINKTEXTURES *tex, void **dest, int *pitch, int *type, int *x, int *y, int *w, int *h) {
    D3DLOCKED_RECT lr;
    unsigned int across;
    unsigned int row;
    unsigned int col;

    if (tex->next < tex->ntiles && tex->tiles[tex->next]->LockRect(0, &lr, NULL, 0) >= 0) {
        if (dest != NULL) {
            *dest = lr.pBits;
        }
        if (pitch != NULL) {
            *pitch = lr.Pitch;
        }
        if (type != NULL) {
            *type = tex->surfacetype;
        }
        across = tex->tilesx + (tex->edgew != 0);
        row = tex->next / across;
        col = tex->next - row * across;
        if (x != NULL) {
            *x = tex->tilesize * col;
        }
        if (y != NULL) {
            *y = tex->tilesize * row;
        }
        if (w != NULL) {
            *w = col >= tex->tilesx ? tex->edgew : tex->tilesize;
        }
        if (h != NULL) {
            *h = row >= tex->tilesy ? tex->edgeh : tex->tilesize;
        }
        tex->next++;
        return 1;
    }
    tex->next = 0;
    return 0;
}

void BinkTexturesDrawSingle(BINKTEXTURES *tex, float x, float y, float xscale, float yscale, float alpha) {
    BinkTexturesSetStates(tex, alpha);
    tex->device->SetTexture(0, (IDirect3DBaseTexture9 *)tex->texture);
    BinkDrawQuad(tex->device, x, y, xscale, yscale, tex->width, tex->height, alpha);
}

/* Locks the texture the first time and returns 0 the second (so the copy loop runs
 * once). */
int BinkTexturesLockSingle(BINKTEXTURES *tex, void **dest, int *pitch, int *type, int *x, int *y, int *w, int *h) {
    D3DLOCKED_RECT lr;

    if (!tex->next) {
        if (dest != NULL || pitch != NULL) {
            if (tex->texture->LockRect(0, &lr, NULL, 0) < 0) {
                return 0;
            }
            if (dest != NULL) {
                *dest = lr.pBits;
            }
            if (pitch != NULL) {
                *pitch = lr.Pitch;
            }
            if (x != NULL) {
                *x = 0;
            }
            if (y != NULL) {
                *y = 0;
            }
            if (w != NULL) {
                *w = tex->width;
            }
            if (h != NULL) {
                *h = tex->height;
            }
        }
        if (type != NULL) {
            *type = tex->surfacetype;
        }
        tex->next = 1;
        return 1;
    }
    tex->next = 0;
    return 0;
}

/* One texture of the movie's size. If it can't be made, this writes through NULL (as
 * the original does). */
BINKTEXTURES *BinkTexturesCreateSingle(BINKD3D *d3d, unsigned int width, unsigned int height, int alpha, unsigned int tilesize) {
    BINKTEXTURES *tex;
    int bpp;

    tex = (BINKTEXTURES *)malloc(sizeof(BINKTEXTURES));
    if (tex == NULL) {
        return NULL;
    }
    memset(tex, 0, sizeof(BINKTEXTURES));
    if (alpha) {
        bpp = d3d->bpp_alpha;
    } else {
        bpp = d3d->bpp;
    }
    tex->device = d3d->device;
    tex->width = width;
    tex->height = height;
    tex->alpha = alpha;
    tex->bpp = bpp;
    tex->surfacetype = alpha ? d3d->surfacetype_alpha : d3d->surfacetype;
    tex->format = alpha ? d3d->format_alpha : d3d->format;
    tex->next = 0;
    tex->texture = BinkCreateTexture(d3d->device, tex->format, tex->pitch, bpp, width, height);
    if (tex->texture == NULL) {
        free(tex);
        tex = NULL;
    }
    tex->single = 1;
    return tex;
}

void BinkTexturesDraw(BINKTEXTURES *tex, float x, float y, float xscale, float yscale, float alpha) {
    if (tex == NULL) {
        return;
    }
    if (tex->single) {
        BinkTexturesDrawSingle(tex, x, y, xscale, yscale, alpha);
        return;
    }
    BinkTexturesDrawTiled(tex, x, y, xscale, yscale, alpha);
}

/* Locks the next texture to copy into; returns 0 when all are done. */
int BinkTexturesLock(BINKTEXTURES *tex, void **dest, int *pitch, int *type, int *x, int *y, int *w, int *h) {
    if (tex == NULL) {
        return 0;
    }
    if (tex->single) {
        return BinkTexturesLockSingle(tex, dest, pitch, type, x, y, w, h);
    }
    return BinkTexturesLockTiled(tex, dest, pitch, type, x, y, w, h);
}

void BinkTexturesUnlock(BINKTEXTURES *tex) {
    if (tex != NULL) {
        if (tex->single) {
            tex->texture->UnlockRect(0);
            return;
        }
        tex->tiles[tex->next - 1]->UnlockRect(0);
    }
}

/* One texture when the movie's size is a power of two (or the device allows any size),
 * else tiles. */
BINKTEXTURES *BinkTexturesCreate(BINKD3D *d3d, unsigned int width, unsigned int height, int alpha, unsigned int tilesize) {
    if ((BinkRoundSize(width) == width && BinkRoundSize(height) == height) || d3d->nonpow2) {
        return BinkTexturesCreateSingle(d3d, width, height, alpha, tilesize);
    }
    return BinkTexturesCreateTiled(d3d, width, height, alpha, tilesize);
}

void BinkTexturesFree(BINKTEXTURES *tex) {
    if (tex != NULL) {
        if (tex->single) {
            if (tex->texture != NULL) {
                tex->texture->Release();
            }
            free(tex);
            return;
        }
        BinkTexturesFreeTiled(tex);
    }
}
