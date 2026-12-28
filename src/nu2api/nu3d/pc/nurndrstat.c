// from matohero src/nu2api/nu3d/pc/nurndrstat.c
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nudlist.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/numtl.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/numath/numtx.h"

#include <string.h>

extern int render_buffer_current;
extern unsigned int render_buffer_a;
extern unsigned int render_buffer_size;
extern unsigned int render_buffer_b;

void RenderBufferSelect(void) {
    switch (render_buffer_current) {
        case 0:
            render_buffer.intaddr = render_buffer_a;
            render_buffer_end.intaddr = render_buffer_a + render_buffer_size;
            break;
        case 1:
            render_buffer.intaddr = render_buffer_b;
            render_buffer_end.intaddr = render_buffer_b + render_buffer_size;
            break;
    }
    if ((render_buffer.intaddr & 0xf) != 0) {
        render_buffer.intaddr = (render_buffer.intaddr + 0xf) & 0xfffffff0;
    }
}

extern unsigned int render_buffer_used;
extern unsigned int render_buffer_peak;

void RenderBufferSwap(void) {
    switch (render_buffer_current) {
        case 0:
            render_buffer_used = (unsigned int)(render_buffer.intaddr - render_buffer_a);
            break;
        case 1:
            render_buffer_used = (unsigned int)(render_buffer.intaddr - render_buffer_b);
            break;
    }
    if (render_buffer_used > render_buffer_peak) {
        render_buffer_peak = render_buffer_used;
    }
    if (render_buffer_used > render_buffer_size) {
        for (;;) {
        }
    }
    render_buffer_current = (render_buffer_current + 1) % 2;
    RenderBufferSelect();
}

/* Makes the two halves of the item buffer (from buff when it is given, 32-byte aligned, else
 * from the heap), clears them and selects the first. */
void NuRndrStreamInit(int streambuffersize, VARIPTR *buff) {
    unsigned int b;

    if (buff == NULL) {
        render_buffer_a = (unsigned int)NuMemAllocFn(streambuffersize, ".\\pc\\nustream.c", 0x6a);
        b = (unsigned int)NuMemAllocFn(streambuffersize, ".\\pc\\nustream.c", 0x6b);
    } else {
        render_buffer_a = (buff->intaddr + 0x1f) & ~0x1f;
        b = (render_buffer_a + streambuffersize + 0x1f) & ~0x1f;
        buff->intaddr = ((render_buffer_a + streambuffersize + 0x1f) & ~0x1f) + streambuffersize;
    }
    memset((void *)render_buffer_a, 0, streambuffersize);
    render_buffer_b = b;
    memset((void *)b, 0, streambuffersize);
    render_buffer_size = streambuffersize;
    render_buffer_current = 0;
    RenderBufferSelect();
}

/* The display list buffer, aligned to 16 bytes. */
VARIPTR *FUN_00573a40(void) {
    display_list_buffer->intaddr = (display_list_buffer->intaddr + 15) & ~15;
    return display_list_buffer;
}

typedef struct rndrlightstate_s {
    NUCOLOUR3 ambient;
    NUCOLOUR3 colour[3];
    NUVEC4 direction[3];
    NUVEC specular;
    NUMTX specular_mtx;
} RNDRLIGHTSTATE;

static NUMTX specular_mtx_scaled;

NUGLOBALRNDRSTATE render_state;

static NUMTX specular_mtx;

/* The specular power specular_mtx_scaled was made for. Not static: as a static, MSVC
 * knows NuRndrSetSpecularMtx's copy from *m can't read it and moves the store later. */
float specular_power = 1.0f;

__inline void RndrStateClear(NURNDRSTATE *state) {
    state->mtl = NULL;
    state->tid = -1;
    state->global_id = -1;
    state->lights_id = -1;
    state->camera_id = -1;
    state->fog_id = -1;
    state->konst_id = -1;
}

/* Copies the camera's view matrix and the projection terms the renderer uses. */

void Unk_00573a90(void) {
}

void Unk_00573aa0(void) {
}

int NuRndrSetAmbientLight(NUVEC *intensity) {
    render_state.ambient_intensity = *(NUCOLOUR3 *)intensity;
    render_state.light_state = NULL;
    render_state.state.global_id++;
    render_state.state.lights_id++;
    return 1;
}

int NuRndrSetAmbientLightSpecular(NUVEC4 *intensity) {
    render_state.global_specular = intensity->w;
    render_state.ambient_intensity.r = intensity->x;
    render_state.ambient_intensity.g = intensity->y;
    render_state.ambient_intensity.b = intensity->z;
    render_state.light_state = NULL;
    render_state.state.global_id++;
    render_state.state.lights_id++;
    return 0;
}

int NuRndrSetDirectionalLights(NUVEC *dir0, NUCOLOUR3 *intensity0, NUVEC *dir1, NUCOLOUR3 *intensity1, NUVEC *dir2, NUCOLOUR3 *intensity2) {
    render_state.light_direction[0] = *dir0;
    render_state.light_direction[1] = *dir1;
    render_state.light_direction[2] = *dir2;
    render_state.light_intensity[0] = *intensity0;
    render_state.light_intensity[1] = *intensity1;
    render_state.light_intensity[2] = *intensity2;
    render_state.light_state = NULL;
    render_state.state.global_id++;
    render_state.state.lights_id++;
    return 1;
}

void NuRndrStateSetSpecularLight(NUMTX *mtx, NUVEC *intensity) {
    render_state.specular_mtx = *mtx;
    render_state.specular_intensity = *intensity;
    render_state.light_state = NULL;
    render_state.state.global_id++;
    render_state.state.lights_id++;
}

int NuRndrStateUpdateCameraState(void) {
    NUMTX *proj;

    proj = NuCameraGetProjectionMtx();
    render_state.view = *NuCameraGetViewMtx();
    render_state.proj_00 = proj->_00;
    render_state.proj_11 = proj->_11;
    render_state.proj_22 = proj->_22;
    render_state.proj_23 = proj->_23;
    render_state.proj_32 = proj->_32;
    render_state.camera_state = NULL;
    render_state.state.global_id++;
    render_state.state.camera_id++;
    NuRndrUpdateCameraPlane();
    return 1;
}

void NuRndrFogMode(int enable) {
    render_state.fog_enabled = enable;
    render_state.fog_state = NULL;
    render_state.state.global_id++;
    render_state.state.fog_id++;
}

void NuRndrFogSet(float fognear, float fogfar, unsigned int colour, float density) {
    render_state.fog_near = fognear;
    render_state.fog_far = fogfar;
    render_state.fog_rgba = colour;
    render_state.fog_density = density;
    render_state.fog_state = NULL;
    render_state.state.global_id++;
    render_state.state.fog_id++;
}

/* Writes a state's lights to the display list buffer: per light its colour, the
 * specular terms and its direction. */
void *RndrStateBuildLightState(NUGLOBALRNDRSTATE *local_state) {
    VARIPTR *buff;
    RNDRLIGHTSTATE *ls;
    int i;

    display_list_buffer->intaddr = (display_list_buffer->intaddr + 15) & ~15;
    buff = display_list_buffer;
    ls = buff->voidptr;
    ls->ambient = local_state->ambient_intensity;
    for (i = 0; i < 3; i++) {
        ls->colour[i] = local_state->light_intensity[i];
        ls->specular = local_state->specular_intensity;
        ls->specular_mtx = local_state->specular_mtx;
        ls->direction[i].x = local_state->light_direction[i].x;
        ls->direction[i].y = local_state->light_direction[i].y;
        ls->direction[i].z = local_state->light_direction[i].z;
        ls->direction[i].w = 0.0f;
    }
    buff->intaddr += sizeof(RNDRLIGHTSTATE);
    return ls;
}

/* Writes the constant alpha (1 when disabled) to the display list buffer. */
void *RndrStateBuildKonstState(NUGLOBALRNDRSTATE *local_state) {
    VARIPTR *buff;
    float *konst;

    display_list_buffer->intaddr = (display_list_buffer->intaddr + 15) & ~15;
    buff = display_list_buffer;
    konst = buff->f32;
    if (local_state->const_alpha_enabled) {
        *konst = local_state->const_alpha;
    } else {
        *konst = 1.0f;
    }
    buff->intaddr += sizeof(float);
    return konst;
}

i32 Unk_00573f10(void) {
    return 0;
}

void RndrStateCopyGlobalState(NUGLOBALRNDRSTATE *state) {
    *state = render_state;
    state->fog_state = NULL;
    state->camera_state = NULL;
    state->light_state = NULL;
    state->konst_state = NULL;
}

__inline void RndrStateResetGlobalState(NUGLOBALRNDRSTATE *state) {
    state->const_alpha_enabled = 0;
    state->const_tint_enabled = 0;
    state->fog_state = NULL;
    state->light_state = NULL;
    state->camera_state = NULL;
    state->konst_state = NULL;
    RndrStateClear(&render_state.state);
}

void RndrStateResetSharedGlobalState(void) {
    RndrStateResetGlobalState(&render_state);
}

static __inline void *RndrStateBuildCameraState(NUGLOBALRNDRSTATE *local_state) {
    NUMTX proj = {0};
    VARIPTR *buff;

    proj._00 = local_state->proj_00;
    proj._11 = local_state->proj_11;
    proj._22 = local_state->proj_22;
    proj._23 = local_state->proj_23;
    proj._32 = local_state->proj_32;
    display_list_buffer->intaddr = (display_list_buffer->intaddr + 15) & ~15;
    buff = display_list_buffer;
    *buff->mtx44 = local_state->view;
    buff->intaddr += sizeof(NUMTX);
    *buff->mtx44 = proj;
    buff->intaddr += sizeof(NUMTX);
    return (void *)(buff->intaddr - 2 * sizeof(NUMTX));
}

static __inline void *RndrStateBuildFogState(NUGLOBALRNDRSTATE *local_state) {
    return NULL;
}

/* Brings a material list's render state up to date with local_state: each part whose id
 * changed gets an item calling its (cached or newly built) state. */

void *Unk_00574000(void) {
    return (void *)&render_state;
}

void NuRndrStateInit(void) {
    memset(&render_state, 0, sizeof(render_state));
    NuMtxSetIdentity(&specular_mtx);
    NuMtxSetIdentity(&specular_mtx_scaled);
    specular_power = 1.0f;
}

void DisplayListUpdateRenderState(NUDISPLAYLIST *dlist, NUGLOBALRNDRSTATE *local_state) {
    if (local_state == NULL || dlist->state->global_id == local_state->state.global_id) {
        return;
    }
    if (dlist->state->lights_id != local_state->state.lights_id) {
        if (local_state->light_state == NULL) {
            local_state->light_state = RndrStateBuildLightState(local_state);
        }
        NuDisplayListLinkItem(dlist, 0x94, local_state->light_state);
        dlist->state->lights_id = local_state->state.lights_id;
    }
    if (dlist->state->camera_id != local_state->state.camera_id) {
        if (local_state->camera_state == NULL) {
            local_state->camera_state = RndrStateBuildCameraState(local_state);
        }
        NuDisplayListLinkItem(dlist, 0x9a, local_state->camera_state);
        dlist->state->camera_id = local_state->state.camera_id;
    }
    if (dlist->state->fog_id != local_state->state.fog_id) {
        if (local_state->fog_state == NULL) {
            local_state->fog_state = RndrStateBuildFogState(local_state);
        }
        NuDisplayListLinkItem(dlist, 0xa6, local_state->fog_state);
        dlist->state->fog_id = local_state->state.fog_id;
    }
    if (dlist->state->konst_id != local_state->state.konst_id) {
        if (local_state->konst_state == NULL) {
            local_state->konst_state = RndrStateBuildKonstState(local_state);
        }
        NuDisplayListLinkItem(dlist, 0xa5, local_state->konst_state);
        dlist->state->konst_id = local_state->state.konst_id;
    }
    dlist->state->global_id = local_state->state.global_id;
}

void RndrStateSetConstAlphaTint(unsigned int const_alpha_enabled, unsigned int const_tint_enabled, float const_alpha, NUCOLOUR3 *const_tint,
                                NUMTL *mtl) {
    render_state.const_alpha_mtl = mtl;
    render_state.const_alpha_enabled = const_alpha_enabled;
    render_state.const_alpha = const_alpha;
    render_state.konst_state = NULL;
    render_state.state.global_id++;
    render_state.state.konst_id++;
}

void NuRndrGetSpecularMtx(NUMTX *out, NUMTL *mtl) {
    float power;
    NUVEC s;

    if (mtl->next != NULL) {
        mtl = mtl->next;
    }
    if (mtl->fxid == 0x81 || mtl->fxid == 0x85) {
        if (mtl->power != 0.0f) {
            power = mtl->power;
        } else {
            power = 1.0f;
        }
        if (power != specular_power) {
            specular_power = power;
            specular_mtx_scaled = specular_mtx;
            if (power != 1.0f) {
                s.x = s.y = s.z = power;
                NuMtxPreScale(&specular_mtx_scaled, &s);
            }
        }
        *out = specular_mtx_scaled;
    } else {
        *out = specular_mtx;
    }
}

void NuRndrSetSpecularMtx(NUMTX *m) {
    float tmp;

    specular_power = 1.0f;
    specular_mtx = *m;
    tmp = specular_mtx._01;
    specular_mtx._01 = specular_mtx._10;
    specular_mtx._10 = tmp;
    tmp = specular_mtx._02;
    specular_mtx._02 = specular_mtx._20;
    specular_mtx._20 = tmp;
    tmp = specular_mtx._21;
    specular_mtx._21 = specular_mtx._12;
    specular_mtx._12 = tmp;
    specular_mtx_scaled = specular_mtx;
}
