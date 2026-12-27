// from matohero src/nu2api/nuwin32/d3dCalls.cpp
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nucore/pcdisplay.h"

void FUN_005a4c40(int result, const char *call);

int d3d_result;
IDirect3DDevice9 *d3d_device;

/* Creates the Direct3D device into d3d_device. */
void d3dCreateDevice(IDirect3D9 *d3d, UINT adapter, DWORD device_type, HWND window, DWORD flags, void *params) {
    d3d_result = d3d->CreateDevice(adapter, device_type, window, flags, params, &d3d_device);

    FUN_005a4c40(d3d_result, "d3dCreateDevice");
}

/* True when there is no device. */
int PCDeviceIsAbsent(void) {
    if (d3d_device == NULL) {
        return 1;
    }
    return 0;
}

/* Releases the device. */
void d3dReleaseDevice(void) {
    if (d3d_device != NULL) {
        d3d_device->Release();
        d3d_device = NULL;
    }
}

/* The device. */
IDirect3DDevice9 *d3dGetDevice(void) {
    return d3d_device;
}

/* Wraps BeginScene. */
void d3dBeginScene(void) {
    d3d_result = d3d_device->BeginScene();

    FUN_005a4c40(d3d_result, "d3dBeginScene");
}

/* Wraps Clear. */
void d3dClear(DWORD count, const void *rects, DWORD flags, DWORD colour, float z, DWORD stencil) {
    d3d_result = d3d_device->Clear(count, rects, flags, colour, z, stencil);

    FUN_005a4c40(d3d_result, "d3dClear");
}

/* Buffers are created for software vertex processing when there are no shaders. */
void d3dCreateIndexBuffer(UINT length, DWORD usage, DWORD format, DWORD pool, void **ib, HANDLE *shared) {
    if (shader_model == 0) {
        usage |= D3DUSAGE_SOFTWAREPROCESSING;
    }
    d3d_result = d3d_device->CreateIndexBuffer(length, usage, format, pool, ib, shared);

    FUN_005a4c40(d3d_result, "d3dCreateIndexBuffer");
}

/* Wraps CreatePixelShader. */
void d3dCreatePixelShader(const DWORD *function, void **shader) {
    d3d_result = d3d_device->CreatePixelShader(function, shader);

    FUN_005a4c40(d3d_result, "d3dCreatePixelShader");
}

/* Wraps CreateTexture. */
void d3dCreateTexture(UINT width, UINT height, UINT levels, DWORD usage, DWORD format, DWORD pool, void **tex) {
    d3d_result = d3d_device->CreateTexture(width, height, levels, usage, format, pool, (IDirect3DTexture9 **)tex, NULL);

    FUN_005a4c40(d3d_result, "d3dCreateTexture");
}

/* Wraps CreateVertexBuffer. */
void d3dCreateVertexBuffer(UINT length, DWORD usage, DWORD fvf, DWORD pool, void **vb) {
    if (shader_model == 0) {
        usage |= D3DUSAGE_SOFTWAREPROCESSING;
    }
    d3d_result = d3d_device->CreateVertexBuffer(length, usage, fvf, pool, vb, NULL);

    FUN_005a4c40(d3d_result, "d3dCreateVertexBuffer");
}

/* Wraps CreateVertexDeclaration. */
void d3dCreateVertexDeclaration(const void *elements, void **decl) {
    d3d_result = d3d_device->CreateVertexDeclaration(elements, decl);

    FUN_005a4c40(d3d_result, "d3dCreateVertexDeclaration");
}

/* Wraps CreateVertexShader. */
void d3dCreateVertexShader(const DWORD *function, void **shader) {
    d3d_result = d3d_device->CreateVertexShader(function, shader);

    FUN_005a4c40(d3d_result, "d3dCreateVertexShader");
}

/* Counts the draw calls. */
void d3dDrawIndexedPrimitive(DWORD type, int base_vertex, UINT min_vertex, UINT num_vertices, UINT start_index, UINT prim_count) {
    draw_indexed_primitive_count++;
    d3d_result = d3d_device->DrawIndexedPrimitive(type, base_vertex, min_vertex, num_vertices, start_index, prim_count);

    FUN_005a4c40(d3d_result, "d3dDrawIndexedPrimitive");
}

/* Wraps DrawPrimitive. */
void d3dDrawPrimitive(DWORD type, UINT start_vertex, UINT prim_count) {
    draw_primitive_count++;
    d3d_result = d3d_device->DrawPrimitive(type, start_vertex, prim_count);

    FUN_005a4c40(d3d_result, "d3dDrawPrimitive");
}

/* Wraps DrawPrimitiveUP. */
void d3dDrawPrimitiveUP(DWORD type, UINT prim_count, const void *vertices, UINT stride) {
    draw_primitive_up_count++;
    d3d_result = d3d_device->DrawPrimitiveUP(type, prim_count, vertices, stride);

    FUN_005a4c40(d3d_result, "d3dDrawPrimitiveUP");
}

/* Wraps EndScene. */
void d3dEndScene(void) {
    d3d_result = d3d_device->EndScene();

    FUN_005a4c40(d3d_result, "d3dEndScene");
}

/* Wraps GetBackBuffer. */
void d3dGetBackBuffer(UINT swap_chain, UINT back_buffer, DWORD type, IDirect3DSurface9 **surface) {
    d3d_result = d3d_device->GetBackBuffer(swap_chain, back_buffer, type, surface);

    FUN_005a4c40(d3d_result, "d3dGetBackBuffer");
}

/* Wraps GetDepthStencilSurface. */
void d3dGetDepthStencilSurface(IDirect3DSurface9 **surface) {
    d3d_result = d3d_device->GetDepthStencilSurface(surface);

    FUN_005a4c40(d3d_result, "d3dGetDepthStencilSurface");
}

/* Wraps GetDeviceCaps. */
void d3dGetDeviceCaps(D3DCAPS9 *caps) {
    d3d_result = d3d_device->GetDeviceCaps(caps);

    FUN_005a4c40(d3d_result, "d3dGetDeviceCaps");
}

int PCDeviceCheckFormat(DWORD format, DWORD resource_type, DWORD usage) {
    int result;
    D3DDISPLAYMODE displayMode;
    D3DCAPS9 caps;
    IDirect3D9 *d3d;
    result = 0;
    d3d = NULL;
    d3d_device->GetDirect3D(&d3d);
    d3d_device->GetDeviceCaps(&caps);
    d3d->GetAdapterDisplayMode(caps.AdapterOrdinal, &displayMode);
    result = d3d->CheckDeviceFormat(caps.AdapterOrdinal, caps.DeviceType, displayMode.Format, usage, resource_type, format);
    d3d->Release();
    d3d = NULL;
    return result;
}

/* Wraps GetRenderState. */
void d3dGetRenderState(DWORD state, DWORD *value) {
    d3d_result = d3d_device->GetRenderState(state, value);

    FUN_005a4c40(d3d_result, "d3dGetRenderState");
}

/* Wraps GetViewport. */
void d3dGetViewport(void *viewport) {
    d3d_result = d3d_device->GetViewport(viewport);

    FUN_005a4c40(d3d_result, "d3dGetViewport");
}

/* Wraps Present. */
void d3dPresent(const RECT *src, const RECT *dest, HWND window, const void *dirty) {
    d3d_result = d3d_device->Present(src, dest, window, dirty);

    FUN_005a4c40(d3d_result, "d3dPresent");
}

/* Wraps Reset. */
int d3dReset(void *params) {
    d3d_result = d3d_device->Reset(params);

    FUN_005a4c40(d3d_result, "d3dReset");
    return d3d_result;
}

/* Wraps SetDepthStencilSurface. */
void d3dSetDepthStencilSurface(IDirect3DSurface9 *surface) {
    d3d_result = d3d_device->SetDepthStencilSurface(surface);

    FUN_005a4c40(d3d_result, "d3dSetDepthStencilSurface");
}

/* Wraps SetIndices. */
void d3dSetIndices(void *ib) {
    d3d_result = d3d_device->SetIndices(ib);

    FUN_005a4c40(d3d_result, "d3dSetIndices");
}

/* Wraps SetPixelShader. */
void d3dSetPixelShader(void *shader) {
    d3d_result = d3d_device->SetPixelShader(shader);

    FUN_005a4c40(d3d_result, "d3dSetPixelShader");
}

/* Wraps SetPixelShaderConstantF. */
void d3dSetPixelShaderConstantF(UINT reg, const float *data, UINT count) {
    d3d_result = d3d_device->SetPixelShaderConstantF(reg, data, count);

    FUN_005a4c40(d3d_result, "d3dSetPixelShaderConstantF");
}

/* Wraps SetRenderState. */
void d3dSetRenderState(DWORD state, DWORD value) {
    d3d_result = d3d_device->SetRenderState(state, value);

    FUN_005a4c40(d3d_result, "d3dSetRenderState");
}

/* Sets a render target; while the extra targets are in use, the back buffer is replaced by their surface. */
void d3dSetRenderTarget(DWORD index, IDirect3DSurface9 *surface) {
    IDirect3DSurface9 *target;

    if (rendertarget_cache_enabled && rendertarget_cache_active) {
        if (surface == pc_display.GetBackBuffer()) {
            target = rendertarget_cache_surface;
        } else {
            target = surface;
        }
    } else {
        target = surface;
    }
    d3d_result = d3d_device->SetRenderTarget(index, target);

    FUN_005a4c40(d3d_result, "d3dSetRenderTarget");
}

/* Wraps SetSamplerState. */
void d3dSetSamplerState(DWORD sampler, DWORD type, DWORD value) {
    d3d_result = d3d_device->SetSamplerState(sampler, type, value);

    FUN_005a4c40(d3d_result, "d3dSetSamplerState");
}

/* Wraps SetSoftwareVertexProcessing. */
void d3dSetSoftwareVertexProcessing(BOOL software) {
    d3d_result = d3d_device->SetSoftwareVertexProcessing(software);

    FUN_005a4c40(d3d_result, "d3dSetSoftwareVertexProcessing");
}

/* Wraps SetStreamSource. */
void d3dSetStreamSource(UINT stream, void *vb, UINT offset, UINT stride) {
    d3d_result = d3d_device->SetStreamSource(stream, vb, offset, stride);

    FUN_005a4c40(d3d_result, "d3dSetStreamSource");
}

/* Wraps SetTexture. */
void d3dSetTexture(DWORD stage, IDirect3DBaseTexture9 *tex) {
    d3d_result = d3d_device->SetTexture(stage, tex);

    FUN_005a4c40(d3d_result, "d3dSetTexture");
}

/* Wraps SetTextureStageState. */
void d3dSetTextureStageState(DWORD stage, DWORD type, DWORD value) {
    d3d_result = d3d_device->SetTextureStageState(stage, type, value);

    FUN_005a4c40(d3d_result, "d3dSetTextureStageState");
}

/* Wraps SetTransform. */
void d3dSetTransform(DWORD state, const D3DMATRIX *m) {
    d3d_result = d3d_device->SetTransform(state, m);

    FUN_005a4c40(d3d_result, "d3dSetTransform");
}

/* Wraps SetVertexDeclaration. */
void d3dSetVertexDeclaration(void *decl) {
    d3d_result = d3d_device->SetVertexDeclaration(decl);

    FUN_005a4c40(d3d_result, "d3dSetVertexDeclaration");
}

/* Wraps SetVertexShader. */
void d3dSetVertexShader(void *shader) {
    d3d_result = d3d_device->SetVertexShader(shader);

    FUN_005a4c40(d3d_result, "d3dSetVertexShader");
}

/* Wraps SetVertexShaderConstantF. */
void d3dSetVertexShaderConstantF(UINT reg, const float *data, UINT count) {
    d3d_result = d3d_device->SetVertexShaderConstantF(reg, data, count);

    FUN_005a4c40(d3d_result, "d3dSetVertexShaderConstantF");
}

/* Wraps SetViewport. */
void d3dSetViewport(const void *viewport) {
    d3d_result = d3d_device->SetViewport(viewport);

    FUN_005a4c40(d3d_result, "d3dSetViewport");
}

/* Wraps ShowCursor. */
int d3dShowCursor(BOOL show) {
    d3d_result = d3d_device->ShowCursor(show);

    FUN_005a4c40(d3d_result, "d3dShowCursor");
    return 0;
}

/* Wraps StretchRect. */
void d3dStretchRect(IDirect3DSurface9 *src, const RECT *src_rect, IDirect3DSurface9 *dest, const RECT *dest_rect, DWORD filter) {
    d3d_result = d3d_device->StretchRect(src, src_rect, dest, dest_rect, filter);

    FUN_005a4c40(d3d_result, "d3dStretchRect");
}

/* Wraps the call. */
int PCDeviceTestCooperativeLevel(void) {
    return d3d_device->TestCooperativeLevel();
}

/* Wraps D3DXCreateFontA. */
void d3dxCreateFont(int height, UINT width, UINT weight, UINT mip_levels, BOOL italic, DWORD charset, DWORD precision, DWORD quality,
                    DWORD pitch_and_family, const char *face_name, void **font) {
    d3d_result = D3DXCreateFontA(d3d_device, height, width, weight, mip_levels, italic, charset, precision, quality, pitch_and_family,
                                 face_name, font);

    FUN_005a4c40(d3d_result, "d3dxCreateFont");
}

/* Wraps D3DXCreateEffect. */
void d3dxCreateEffect(const void *src_data, UINT src_data_len, const void *defines, void *include, DWORD flags, void *pool, void **effect,
                      void **errors) {
    d3d_result = D3DXCreateEffect(d3d_device, src_data, src_data_len, defines, include, flags, pool, effect, errors);

    FUN_005a4c40(d3d_result, "d3dxCreateEffect");
}

/* Releases a COM object through a pointer to it and clears the pointer. */
void d3dRelease(IUnknown **obj) {
    if (*obj != NULL) {
        (*obj)->Release();
        *obj = NULL;
    }
}

/* Wraps Lock. */
void d3dVBLock(UINT offset, UINT size, void **data, DWORD flags, IDirect3DVertexBuffer9 *vb) {
    d3d_result = vb->Lock(offset, size, data, flags);

    FUN_005a4c40(d3d_result, "d3dVBLock");
}

/* The ten effect slots. */
PCEFFECT pc_effects[10];
float pc_quality_float = 20.0f;

int pc_feature_3513e1c;
IDirect3DSurface9 *rendertarget_cache_surface;
unsigned char rendertarget_cache_enabled;
unsigned char rendertarget_cache_active;

/* Reported a failed call in a debug build. */
void FUN_005a4c40(int result, const char *call) {
}
