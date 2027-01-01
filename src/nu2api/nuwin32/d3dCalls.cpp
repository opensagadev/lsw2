// from matohero src/nu2api/nuwin32/d3dCalls.cpp
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nu3d/d3dx9_api.h"
#include <stdio.h>
extern "C" {
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/nutex.h"
}

void FUN_005a4c40(...);

int d3d_result;
IDirect3DDevice9 *d3d_device;
char *g_unk0065ded8 = "";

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

extern "C" void d3dBeginStateBlock(void) {
    FUN_005a4c40("d3dBeginStateBlock not supported yet!");
}

/* Wraps Clear. */
void d3dClear(DWORD count, const void *rects, DWORD flags, DWORD colour, float z, DWORD stencil) {
    d3d_result = d3d_device->Clear(count, rects, flags, colour, z, stencil);

    FUN_005a4c40(d3d_result, "d3dClear");
}

/* Wraps ColorFill. */
void d3dColorFill(IDirect3DSurface9 *surface, const RECT *rect, D3DCOLOR color) {
    d3d_result = d3d_device->ColorFill(surface, rect, color);

    FUN_005a4c40(d3d_result, "d3dColorFill");
}

/* Wraps CreateAdditionalSwapChain. */
void d3dCreateAdditionalSwapChain(void *presentation_parameters, void **swap_chain) {
    d3d_result = d3d_device->CreateAdditionalSwapChain(presentation_parameters, swap_chain);

    FUN_005a4c40(d3d_result, "d3dCreateAdditionalSwapChain");
}

/* Wraps CreateCubeTexture. */
void d3dCreateCubeTexture(UINT edge_length, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, void **cube_texture,
                          HANDLE *shared_handle) {
    d3d_result = d3d_device->CreateCubeTexture(edge_length, levels, usage, format, pool, cube_texture, shared_handle);

    FUN_005a4c40(d3d_result, "d3dCreateCubeTexture");
}

/* Wraps CreateDepthStencilSurface. */
void d3dCreateDepthStencilSurface(UINT width, UINT height, D3DFORMAT format, DWORD multi_sample, DWORD multisample_quality, BOOL discard,
                                  IDirect3DSurface9 **surface, HANDLE *shared_handle) {
    d3d_result =
        d3d_device->CreateDepthStencilSurface(width, height, format, multi_sample, multisample_quality, discard, surface, shared_handle);

    FUN_005a4c40(d3d_result, "d3dCreateDepthStencilSurface");
}

/* Buffers are created for software vertex processing when there are no shaders. */
void d3dCreateIndexBuffer(UINT length, DWORD usage, DWORD format, DWORD pool, void **ib, HANDLE *shared) {
    if (shader_model == 0) {
        usage |= D3DUSAGE_SOFTWAREPROCESSING;
    }
    d3d_result = d3d_device->CreateIndexBuffer(length, usage, format, pool, ib, shared);

    FUN_005a4c40(d3d_result, "d3dCreateIndexBuffer");
}

/* Wraps CreateOffscreenPlainSurface. */
void d3dCreateOffscreenPlainSurface(UINT width, UINT height, D3DFORMAT format, D3DPOOL pool, IDirect3DSurface9 **surface,
                                    HANDLE *shared_handle) {
    d3d_result = d3d_device->CreateOffscreenPlainSurface(width, height, format, pool, surface, shared_handle);

    FUN_005a4c40(d3d_result, "d3dCreateOffscreenPlainSurface");
}

/* Wraps CreatePixelShader. */
void d3dCreatePixelShader(const DWORD *function, void **shader) {
    d3d_result = d3d_device->CreatePixelShader(function, shader);

    FUN_005a4c40(d3d_result, "d3dCreatePixelShader");
}

/* Wraps CreateQuery. */
void d3dCreateQuery(DWORD type, void **query) {
    d3d_result = d3d_device->CreateQuery(type, query);

    FUN_005a4c40(d3d_result, "d3dCreateQuery3");
}

/* Wraps CreateRenderTarget. */
void d3dCreateRenderTarget(UINT width, UINT height, D3DFORMAT format, DWORD multi_sample, DWORD multisample_quality, BOOL lockable,
                           IDirect3DSurface9 **surface, HANDLE *shared_handle) {
    d3d_result = d3d_device->CreateRenderTarget(width, height, format, multi_sample, multisample_quality, lockable, surface, shared_handle);

    FUN_005a4c40(d3d_result, "d3dCreateRenderTarget");
}

/* Wraps CreateStateBlock. */
void d3dCreateStateBlock(DWORD type, void **sb) {
    d3d_result = d3d_device->CreateStateBlock(type, sb);

    FUN_005a4c40(d3d_result, "d3dCreateStateBlock");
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

/* Wraps CreateVolumeTexture. */
void d3dCreateVolumeTexture(UINT width, UINT height, UINT depth, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool,
                            void **volume_texture) {
    d3d_result = d3d_device->CreateVolumeTexture(width, height, depth, levels, usage, format, pool, volume_texture, NULL);

    FUN_005a4c40(d3d_result, "d3dCreateVolumeTexture");
}

/* Not implemented. */
void d3dDeletePatch(void) {
    FUN_005a4c40("d3dDeletePatch not supported yet!");
}

/* Counts the draw calls. */
void d3dDrawIndexedPrimitive(DWORD type, int base_vertex, UINT min_vertex, UINT num_vertices, UINT start_index, UINT prim_count) {
    draw_indexed_primitive_count++;
    d3d_result = d3d_device->DrawIndexedPrimitive(type, base_vertex, min_vertex, num_vertices, start_index, prim_count);

    FUN_005a4c40(d3d_result, "d3dDrawIndexedPrimitive");
}

/* Wraps DrawIndexedPrimitiveUP. */
void d3dDrawIndexedPrimitiveUP(D3DPRIMITIVETYPE primitive_type, UINT min_vertex_index, UINT num_vertices, UINT primitive_count,
                               const void *index_data, D3DFORMAT index_data_format, const void *vertex_stream_zero_data,
                               UINT vertex_stream_zero_stride) {
    draw_indexed_primitive_up_count++;
    d3d_result = d3d_device->DrawIndexedPrimitiveUP(primitive_type, min_vertex_index, num_vertices, primitive_count, index_data,
                                                    index_data_format, vertex_stream_zero_data, vertex_stream_zero_stride);

    FUN_005a4c40(d3d_result, "d3dDrawIndexedPrimitiveUP");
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

/* Not implemented. */
void d3dDrawRectPatch(void) {
    FUN_005a4c40("d3dDrawRectPatch not supported yet!");
}

/* Not implemented. */
void d3dDrawTriPatch(void) {
    FUN_005a4c40("d3dDrawTriPatch not supported yet!");
}

/* Wraps EndScene. */
void d3dEndScene(void) {
    d3d_result = d3d_device->EndScene();

    FUN_005a4c40(d3d_result, "d3dEndScene");
}

/* Wraps EndStateBlock. */
void d3dEndStateBlock(void **sb) {
    d3d_result = d3d_device->EndStateBlock(sb);

    FUN_005a4c40(d3d_result, "d3dEndStateBlock");
}

/* Wraps EvictManagedResources. */
void d3dEvictManagedResources(void) {
    d3d_result = d3d_device->EvictManagedResources();

    FUN_005a4c40(d3d_result, "d3dEvictManagedResources");
}

/* Wraps GetAvailableTextureMem. */
int d3dGetAvailableTextureMem(void) {
    d3d_result = d3d_device->GetAvailableTextureMem();

    FUN_005a4c40(d3d_result, "d3dGetAvailableTextureMem");
    return 0;
}

/* Wraps GetBackBuffer. */
void d3dGetBackBuffer(UINT swap_chain, UINT back_buffer, DWORD type, IDirect3DSurface9 **surface) {
    d3d_result = d3d_device->GetBackBuffer(swap_chain, back_buffer, type, surface);

    FUN_005a4c40(d3d_result, "d3dGetBackBuffer");
}

/* Wraps GetClipPlane. */
void d3dGetClipPlane(DWORD index, float *plane) {
    d3d_result = d3d_device->GetClipPlane(index, plane);

    FUN_005a4c40(d3d_result, "d3dGetClipPlane");
}

/* Wraps GetClipStatus. */
void d3dGetClipStatus(void *clip_status) {
    d3d_result = d3d_device->GetClipStatus(clip_status);

    FUN_005a4c40(d3d_result, "d3dGetClipStatus");
}

/* Wraps GetCreationParameters. */
void d3dGetCreationParameters(void *parameters) {
    d3d_result = d3d_device->GetCreationParameters(parameters);

    FUN_005a4c40(d3d_result, "d3dGetCreationParameters");
}

/* Wraps GetCurrentTexturePalette. */
void d3dGetCurrentTexturePalette(UINT *palette_number) {
    d3d_result = d3d_device->GetCurrentTexturePalette(palette_number);

    FUN_005a4c40(d3d_result, "d3dGetCurrentTexturePalette");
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

/* Wraps GetDirect3D. */
void d3dGetDirect3D(IDirect3D9 **d3_d9) {
    d3d_result = d3d_device->GetDirect3D(d3_d9);

    FUN_005a4c40(d3d_result, "d3dGetDirect3D");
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

/* Wraps GetDisplayMode. */
void d3dGetDisplayMode(UINT swap_chain, D3DDISPLAYMODE *mode) {
    d3d_result = d3d_device->GetDisplayMode(swap_chain, mode);

    FUN_005a4c40(d3d_result, "d3dGetDisplayMode");
}

/* Wraps GetFrontBufferData. */
void d3dGetFrontBufferData(UINT swap_chain, IDirect3DSurface9 *dest_surface) {
    d3d_result = d3d_device->GetFrontBufferData(swap_chain, dest_surface);

    FUN_005a4c40(d3d_result, "d3dGetFrontBufferData");
}

/* Wraps GetFVF. */
void d3dGetFVF(DWORD *fvf) {
    d3d_result = d3d_device->GetFVF(fvf);

    FUN_005a4c40(d3d_result, "d3dGetFVF");
}

/* Wraps GetIndices. */
void d3dGetIndices(void **index_data) {
    d3d_result = d3d_device->GetIndices(index_data);

    FUN_005a4c40(d3d_result, "d3dGetIndices");
}

/* Wraps GetLight. */
void d3dGetLight(DWORD index, void *light) {
    d3d_result = d3d_device->GetLight(index, light);

    FUN_005a4c40(d3d_result, "d3dGetLight");
}

/* Wraps GetLightEnable. */
void d3dGetLightEnable(DWORD index, BOOL *enable) {
    d3d_result = d3d_device->GetLightEnable(index, enable);

    FUN_005a4c40(d3d_result, "d3dGetLightEnable");
}

/* Wraps GetMaterial. */
void d3dGetMaterial(void *material) {
    d3d_result = d3d_device->GetMaterial(material);

    FUN_005a4c40(d3d_result, "d3dGetMaterial");
}

/* Not implemented. */
float d3dGetNPatchMode(void) {
    FUN_005a4c40("d3dGetNPatchMode not supported yet!");
    return 0.0f;
}

/* Wraps GetNumberOfSwapChains. */
int d3dGetNumberOfSwapChains(void) {
    d3d_result = d3d_device->GetNumberOfSwapChains();

    FUN_005a4c40(d3d_result, "d3dGetNumberOfSwapChains");
    return 0;
}

/* Wraps GetPaletteEntries. */
void d3dGetPaletteEntries(UINT palette_number, void *entries) {
    d3d_result = d3d_device->GetPaletteEntries(palette_number, entries);

    FUN_005a4c40(d3d_result, "d3dGetPaletteEntries");
}

/* Wraps GetPixelShader. */
void d3dGetPixelShader(void **shader) {
    d3d_result = d3d_device->GetPixelShader(shader);

    FUN_005a4c40(d3d_result, "d3dGetPixelShader");
}

/* Wraps GetPixelShaderConstantB. */
void d3dGetPixelShaderConstantB(UINT start_register, BOOL *constant_data, UINT bool_count) {
    d3d_result = d3d_device->GetPixelShaderConstantB(start_register, constant_data, bool_count);

    FUN_005a4c40(d3d_result, "d3dGetPixelShaderConstantB");
}

/* Wraps GetPixelShaderConstantF. */
void d3dGetPixelShaderConstantF(UINT start_register, float *constant_data, UINT vector4f_count) {
    d3d_result = d3d_device->GetPixelShaderConstantF(start_register, constant_data, vector4f_count);

    FUN_005a4c40(d3d_result, "d3dGetPixelShaderConstantF");
}

/* Wraps GetPixelShaderConstantI. */
void d3dGetPixelShaderConstantI(UINT start_register, int *constant_data, UINT vector4i_count) {
    d3d_result = d3d_device->GetPixelShaderConstantI(start_register, constant_data, vector4i_count);

    FUN_005a4c40(d3d_result, "d3dGetPixelShaderConstantI");
}

/* Wraps GetRasterStatus. */
void d3dGetRasterStatus(UINT swap_chain, void *raster_status) {
    d3d_result = d3d_device->GetRasterStatus(swap_chain, raster_status);

    FUN_005a4c40(d3d_result, "d3dGetRasterStatus");
}

/* Wraps GetRenderState. */
void d3dGetRenderState(DWORD state, DWORD *value) {
    d3d_result = d3d_device->GetRenderState(state, value);

    FUN_005a4c40(d3d_result, "d3dGetRenderState");
}

/* Wraps GetRenderTarget. */
void d3dGetRenderTarget(DWORD render_target_index, IDirect3DSurface9 **render_target) {
    d3d_result = d3d_device->GetRenderTarget(render_target_index, render_target);

    FUN_005a4c40(d3d_result, "d3dGetRenderTarget");
}

/* Wraps GetRenderTargetData. */
void d3dGetRenderTargetData(IDirect3DSurface9 *render_target, IDirect3DSurface9 *dest_surface) {
    d3d_result = d3d_device->GetRenderTargetData(render_target, dest_surface);

    FUN_005a4c40(d3d_result, "d3dGetRenderTargetData");
}

/* Wraps GetSamplerState. */
void d3dGetSamplerState(DWORD sampler, D3DSAMPLERSTATETYPE type, DWORD *value) {
    d3d_result = d3d_device->GetSamplerState(sampler, type, value);

    FUN_005a4c40(d3d_result, "d3dGetSamplerState");
}

/* Wraps GetScissorRect. */
void d3dGetScissorRect(RECT *rect) {
    d3d_result = d3d_device->GetScissorRect(rect);

    FUN_005a4c40(d3d_result, "d3dGetScissorRect");
}

/* Wraps GetSoftwareVertexProcessing. */
int d3dGetSoftwareVertexProcessing(void) {
    d3d_result = d3d_device->GetSoftwareVertexProcessing();

    FUN_005a4c40(d3d_result, "d3dGetSoftwareVertexProcessing");
    return 0;
}

/* Wraps GetStreamSource. */
void d3dGetStreamSource(UINT stream_number, void **stream_data, UINT *offset_in_bytes, UINT *stride) {
    d3d_result = d3d_device->GetStreamSource(stream_number, stream_data, offset_in_bytes, stride);

    FUN_005a4c40(d3d_result, "d3dGetStreamSource");
}

/* Wraps GetStreamSourceFreq. */
void d3dGetStreamSourceFreq(UINT stream_number, UINT *setting) {
    d3d_result = d3d_device->GetStreamSourceFreq(stream_number, setting);

    FUN_005a4c40(d3d_result, "d3dGetStreamSourceFreq");
}

/* Wraps GetSwapChain. */
void d3dGetSwapChain(UINT index, void **swap_chain) {
    d3d_result = d3d_device->GetSwapChain(index, swap_chain);

    FUN_005a4c40(d3d_result, "d3dGetSwapChain");
}

/* Wraps GetTexture. */
void d3dGetTexture(DWORD stage, IDirect3DBaseTexture9 **texture) {
    d3d_result = d3d_device->GetTexture(stage, texture);

    FUN_005a4c40(d3d_result, "d3dGetTexture");
}

/* Wraps GetTextureStageState. */
void d3dGetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD *value) {
    d3d_result = d3d_device->GetTextureStageState(stage, type, value);

    FUN_005a4c40(d3d_result, "d3dGetTextureStageState");
}

/* Wraps GetTransform. */
void d3dGetTransform(D3DTRANSFORMSTATETYPE state, D3DMATRIX *matrix) {
    d3d_result = d3d_device->GetTransform(state, matrix);

    FUN_005a4c40(d3d_result, "d3dGetTransform");
}

/* Wraps GetVertexDeclaration. */
void d3dGetVertexDeclaration(void **decl) {
    d3d_result = d3d_device->GetVertexDeclaration(decl);

    FUN_005a4c40(d3d_result, "d3dGetVertexDeclaration");
}

/* Wraps GetVertexShader. */
void d3dGetVertexShader(void **shader) {
    d3d_result = d3d_device->GetVertexShader(shader);

    FUN_005a4c40(d3d_result, "d3dGetVertexShader");
}

/* Wraps GetVertexShaderConstantB. */
void d3dGetVertexShaderConstantB(UINT start_register, BOOL *constant_data, UINT bool_count) {
    d3d_result = d3d_device->GetVertexShaderConstantB(start_register, constant_data, bool_count);

    FUN_005a4c40(d3d_result, "d3dGetVertexShaderConstantB");
}

/* Wraps GetVertexShaderConstantF. */
void d3dGetVertexShaderConstantF(UINT start_register, float *constant_data, UINT vector4f_count) {
    d3d_result = d3d_device->GetVertexShaderConstantF(start_register, constant_data, vector4f_count);

    FUN_005a4c40(d3d_result, "d3dGetVertexShaderConstantF");
}

/* Wraps GetVertexShaderConstantI. */
void d3dGetVertexShaderConstantI(UINT start_register, int *constant_data, UINT vector4i_count) {
    d3d_result = d3d_device->GetVertexShaderConstantI(start_register, constant_data, vector4i_count);

    FUN_005a4c40(d3d_result, "d3dGetVertexShaderConstantI");
}

/* Wraps GetViewport. */
void d3dGetViewport(void *viewport) {
    d3d_result = d3d_device->GetViewport(viewport);

    FUN_005a4c40(d3d_result, "d3dGetViewport");
}

/* Wraps LightEnable. */
void d3dLightEnable(DWORD index, BOOL enable) {
    d3d_result = d3d_device->LightEnable(index, enable);

    FUN_005a4c40(d3d_result, "d3dLightEnable");
}

/* Wraps MultiplyTransform. */
void d3dMultiplyTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX *matrix) {
    d3d_result = d3d_device->MultiplyTransform(state, matrix);

    FUN_005a4c40(d3d_result, "d3dMultiplyTransform");
}

/* Wraps Present. */
void d3dPresent(const RECT *src, const RECT *dest, HWND window, const void *dirty) {
    d3d_result = d3d_device->Present(src, dest, window, dirty);

    FUN_005a4c40(d3d_result, "d3dPresent");
}

/* Wraps ProcessVertices. */
void d3dProcessVertices(UINT src_start_index, UINT dest_index, UINT vertex_count, void *dest_buffer, void *vertex_decl, DWORD flags) {
    d3d_result = d3d_device->ProcessVertices(src_start_index, dest_index, vertex_count, dest_buffer, vertex_decl, flags);

    FUN_005a4c40(d3d_result, "d3dProcessVertices");
}

/* Wraps Reset. */
int d3dReset(void *params) {
    d3d_result = d3d_device->Reset(params);

    FUN_005a4c40(d3d_result, "d3dReset");
    return d3d_result;
}

/* Wraps SetClipPlane. */
void d3dSetClipPlane(DWORD index, const float *plane) {
    d3d_result = d3d_device->SetClipPlane(index, plane);

    FUN_005a4c40(d3d_result, "d3dSetClipPlane");
}

/* Wraps SetClipStatus. */
void d3dSetClipStatus(const void *clip_status) {
    d3d_result = d3d_device->SetClipStatus(clip_status);

    FUN_005a4c40(d3d_result, "d3dSetClipStatus");
}

/* Wraps SetCurrentTexturePalette. */
void d3dSetCurrentTexturePalette(UINT palette_number) {
    d3d_result = d3d_device->SetCurrentTexturePalette(palette_number);

    FUN_005a4c40(d3d_result, "d3dSetCurrentTexturePalette");
}

/* Wraps SetCursorPosition. */
void d3dSetCursorPosition(int x, int y, DWORD flags) {
    d3d_device->SetCursorPosition(x, y, flags);
}

/* Wraps SetCursorProperties. */
void d3dSetCursorProperties(UINT xhot_spot, UINT yhot_spot, IDirect3DSurface9 *cursor_bitmap) {
    d3d_result = d3d_device->SetCursorProperties(xhot_spot, yhot_spot, cursor_bitmap);

    FUN_005a4c40(d3d_result, "d3dSetCursorProperties");
}

/* Wraps SetDepthStencilSurface. */
void d3dSetDepthStencilSurface(IDirect3DSurface9 *surface) {
    d3d_result = d3d_device->SetDepthStencilSurface(surface);

    FUN_005a4c40(d3d_result, "d3dSetDepthStencilSurface");
}

/* Wraps SetDialogBoxMode. */
void d3dSetDialogBoxMode(BOOL enable_dialogs) {
    d3d_result = d3d_device->SetDialogBoxMode(enable_dialogs);

    FUN_005a4c40(d3d_result, "d3dSetDialogBoxMode");
}

static void FUN_005a3720(const char *text);

/* The vertex declarations have replaced the vertex formats. */
void d3dSetFVF(DWORD fvf) {
    FUN_005a3720("u are not allowed to use SetFVF anymore, use NuWin32SetVertexDeclaration instead");
}

/* Nothing on the PC. */
static void FUN_005a3720(const char *text) {
}

/* Wraps SetIndices. */
void d3dSetIndices(void *ib) {
    d3d_result = d3d_device->SetIndices(ib);

    FUN_005a4c40(d3d_result, "d3dSetIndices");
}

/* Wraps SetLight. */
void d3dSetLight(DWORD index, const void *light) {
    d3d_result = d3d_device->SetLight(index, light);

    FUN_005a4c40(d3d_result, "d3dSetLight");
}

/* Wraps SetMaterial. */
void d3dSetMaterial(const void *material) {
    d3d_result = d3d_device->SetMaterial(material);

    FUN_005a4c40(d3d_result, "d3dSetMaterial");
}

/* Wraps SetNPatchMode. */
void d3dSetNPatchMode(float segments) {
    d3d_result = d3d_device->SetNPatchMode(segments);

    FUN_005a4c40(d3d_result, "d3dSetNPatchMode");
}

/* Wraps SetPaletteEntries. */
void d3dSetPaletteEntries(UINT palette_number, const void *entries) {
    d3d_result = d3d_device->SetPaletteEntries(palette_number, entries);

    FUN_005a4c40(d3d_result, "d3dSetPaletteEntries");
}

/* Wraps SetPixelShader. */
void d3dSetPixelShader(void *shader) {
    d3d_result = d3d_device->SetPixelShader(shader);

    FUN_005a4c40(d3d_result, "d3dSetPixelShader");
}

/* Wraps SetPixelShaderConstantB. */
void d3dSetPixelShaderConstantB(UINT start_register, const BOOL *constant_data, UINT bool_count) {
    d3d_result = d3d_device->SetPixelShaderConstantB(start_register, constant_data, bool_count);

    FUN_005a4c40(d3d_result, "d3dSetPixelShaderConstantB");
}

/* Wraps SetPixelShaderConstantF. */
void d3dSetPixelShaderConstantF(UINT reg, const float *data, UINT count) {
    d3d_result = d3d_device->SetPixelShaderConstantF(reg, data, count);

    FUN_005a4c40(d3d_result, "d3dSetPixelShaderConstantF");
}

/* Wraps SetPixelShaderConstantI. */
void d3dSetPixelShaderConstantI(UINT start_register, const int *constant_data, UINT vector4i_count) {
    d3d_result = d3d_device->SetPixelShaderConstantI(start_register, constant_data, vector4i_count);

    FUN_005a4c40(d3d_result, "d3dSetPixelShaderConstantI");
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

/* Wraps SetScissorRect. */
void d3dSetScissorRect(const RECT *rect) {
    d3d_result = d3d_device->SetScissorRect(rect);

    FUN_005a4c40(d3d_result, "d3dSetScissorRect");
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

/* Wraps SetStreamSourceFreq. */
void d3dSetStreamSourceFreq(UINT stream_number, UINT setting) {
    d3d_result = d3d_device->SetStreamSourceFreq(stream_number, setting);

    FUN_005a4c40(d3d_result, "d3dSetStreamSourceFreq");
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

/* Wraps SetVertexShaderConstantB. */
void d3dSetVertexShaderConstantB(UINT start_register, const BOOL *constant_data, UINT bool_count) {
    d3d_result = d3d_device->SetVertexShaderConstantB(start_register, constant_data, bool_count);

    FUN_005a4c40(d3d_result, "d3dSetVertexShaderConstantB");
}

/* Wraps SetVertexShaderConstantF. */
void d3dSetVertexShaderConstantF(UINT reg, const float *data, UINT count) {
    d3d_result = d3d_device->SetVertexShaderConstantF(reg, data, count);

    FUN_005a4c40(d3d_result, "d3dSetVertexShaderConstantF");
}

/* Wraps SetVertexShaderConstantI. */
void d3dSetVertexShaderConstantI(UINT start_register, const int *constant_data, UINT vector4i_count) {
    d3d_result = d3d_device->SetVertexShaderConstantI(start_register, constant_data, vector4i_count);

    FUN_005a4c40(d3d_result, "d3dSetVertexShaderConstantI");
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

/* Wraps UpdateSurface. */
void d3dUpdateSurface(IDirect3DSurface9 *source_surface, const RECT *source_rect, IDirect3DSurface9 *destination_surface,
                      const POINT *dest_point) {
    d3d_result = d3d_device->UpdateSurface(source_surface, source_rect, destination_surface, dest_point);

    FUN_005a4c40(d3d_result, "d3dUpdateSurface");
}

/* Wraps UpdateTexture. */
void d3dUpdateTexture(IDirect3DBaseTexture9 *source_texture, IDirect3DBaseTexture9 *destination_texture) {
    d3d_result = d3d_device->UpdateTexture(source_texture, destination_texture);

    FUN_005a4c40(d3d_result, "d3dUpdateTexture");
}

/* Wraps ValidateDevice. */
void d3dValidateDevice(DWORD *num_passes) {
    d3d_result = d3d_device->ValidateDevice(num_passes);

    FUN_005a4c40(d3d_result, "d3dValidateDevice");
}

/* Loads a texture from a file. */
void d3dCreateTextureFromFile(char *fname, void **tex) {
    int size;
    void *data;

    PCFrameLock();
    size = NuFileSize(fname);
    if (size > 0) {
        data = NuFileLoad(fname);
        if (data != NULL) {
            d3d_result = D3DXCreateTextureFromFileInMemory(d3d_device, data, size, tex);

            FUN_005a4c40(d3d_result, "d3dxCreateTextureFromFile");
            NuMemFreeFn(data, ".\\d3dCalls.cpp", 1025);
        }
    }
    PCFrameUnlock();
}

/* Wraps D3DXCreateRenderToSurface. */
void d3dxCreateRenderToSurface(UINT width, UINT height, DWORD format, BOOL depth_stencil, DWORD depth_stencil_format, void **render) {
    d3d_result = D3DXCreateRenderToSurface(d3d_device, width, height, format, depth_stencil, depth_stencil_format, render);

    FUN_005a4c40(d3d_result, "d3dxCreateRenderToSurface");
}

/* Wraps D3DXCreateFontA. */
void d3dxCreateFont(int height, UINT width, UINT weight, UINT mip_levels, BOOL italic, DWORD charset, DWORD precision, DWORD quality,
                    DWORD pitch_and_family, const char *face_name, void **font) {
    d3d_result = D3DXCreateFontA(d3d_device, height, width, weight, mip_levels, italic, charset, precision, quality, pitch_and_family,
                                 face_name, font);

    FUN_005a4c40(d3d_result, "d3dxCreateFont");
}

/* Wraps D3DXCreateEffectFromFile. */
void d3dxCreateEffectFromFile(const char *src_file, const void *defines, void *include, DWORD flags, void *pool, void **effect,
                              void **errors) {
    d3d_result = D3DXCreateEffectFromFileA(d3d_device, src_file, defines, include, flags, pool, effect, errors);

    FUN_005a4c40(d3d_result, "d3dxCreateEffectFromFile");
}

/* Loads a texture from memory. */
void d3dCreateTextureFromMemory(const void *data, UINT size, void **tex) {
    d3d_result = D3DXCreateTextureFromFileInMemory(d3d_device, data, size, tex);

    FUN_005a4c40(d3d_result, "d3dxCreateTextureFromFileInMemory");
}

/* The same. */
void d3dxCreateTextureFromFileInMemory_C(const void *data, UINT size, void **tex) {
    d3d_result = D3DXCreateTextureFromFileInMemory(d3d_device, data, size, tex);

    FUN_005a4c40(d3d_result, "d3dxCreateTextureFromFileInMemory");
}

/* Loads a cube map from memory. */
void d3dCreateCubeTextureFromMemory(const void *data, UINT size, void **tex) {
    d3d_result = D3DXCreateCubeTextureFromFileInMemory(d3d_device, data, size, tex);

    FUN_005a4c40(d3d_result, "d3dxCreateCubeTextureFromFileInMemory");
}

/* Loads a cube map from a file. */
void d3dCreateCubeTextureFromFile(char *fname, void **tex) {
    int size;
    void *data;

    size = NuFileSize(fname);
    if (size > 0) {
        data = NuFileLoad(fname);
        if (data != NULL) {
            d3d_result = D3DXCreateCubeTextureFromFileInMemory(d3d_device, data, size, tex);

            FUN_005a4c40(d3d_result, "d3dxCreateCubeTextureFromFile");
            NuMemFreeFn(data, ".\\d3dCalls.cpp", 1089);
        }
    }
}

/* Wraps D3DXCreateEffect. */
void d3dxCreateEffect(const void *src_data, UINT src_data_len, const void *defines, void *include, DWORD flags, void *pool, void **effect,
                      void **errors) {
    d3d_result = D3DXCreateEffect(d3d_device, src_data, src_data_len, defines, include, flags, pool, effect, errors);

    FUN_005a4c40(d3d_result, "d3dxCreateEffect");
}

/* Releases an effect. */
void d3dxReleaseEffect(ID3DXEffect *effect) {
    d3d_result = effect->Release();

    FUN_005a4c40(d3d_result, "d3dxReleaseEffect");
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

/* Unlocks a vertex buffer. */
void d3dVBUnlock(IDirect3DVertexBuffer9 *vb) {
    vb->Unlock();
}

/* Nothing on the PC. */
void NuPCEmptyFolded(...) {
}

/* Sets the four vertex shader constants of a matrix. */
void NudxFw_SetVertexShaderMatrix44(int reg, void *m) {
    d3dSetVertexShaderConstantF(reg, (float *)m, 4);
}

/* Sets the three vertex shader constants of a matrix with rows of three. */
void d3dSetVertexShaderMatrix33(int reg, void *m) {
    d3dSetVertexShaderConstantF(reg, (float *)m, 1);
    d3dSetVertexShaderConstantF(reg + 1, (float *)m + 3, 1);
    d3dSetVertexShaderConstantF(reg + 2, (float *)m + 6, 1);
}

/* Sets the gamma ramp of the first swap chain. */
void PCDeviceSetGammaRamp(const void *ramp) {
    d3d_device->SetGammaRamp(0, 0, ramp);
}

/* Its gamma ramp. */
void d3dGetGammaRamp(void *ramp) {
    d3d_device->GetGammaRamp(0, ramp);
}

/* Writes a surface to the next free numbered bitmap. */
void NuPCSaveSurfaceToFile(char *fname, IDirect3DSurface9 *surface) {
    int height;
    int width;
    unsigned char *bits;
    int file;
    BITMAPINFOHEADER ih;
    const char *errmsg;
    D3DLOCKED_RECT lrect;
    int i;
    int n;
    IDirect3DTexture9 *pTexture;
    HRESULT ok;
    BITMAPFILEHEADER file_header;
    D3DSURFACE_DESC desc2;
    int rowsize;
    char savename[256];
    IDirect3DSurface9 *dst;

    width = 800;
    height = 600;
    surface->GetDesc(&desc2);
    width = desc2.Width;
    height = desc2.Height;
    d3dCreateTexture(width, height, 1, 0, desc2.Format, 2, (void **)&pTexture);
    pTexture->GetSurfaceLevel(0, &dst);
    n = 0;
    sprintf(savename, "%s_pc%03d.bmp", fname, n++);
    do {
        if (NuFileSize(savename) <= 0) {
            break;
        }
        sprintf(savename, "%s_pc%03d.bmp", fname, n++);
    } while (1);
    ok = d3d_device->GetRenderTargetData(surface, dst);
    errmsg = DXGetErrorString9A(ok);
    file_header.bfType = 0x4d42;
    file_header.bfSize = width * height * 4 + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    file_header.bfReserved1 = 0;
    file_header.bfReserved2 = 0;
    file_header.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    ih.biSize = sizeof(BITMAPINFOHEADER);
    ih.biWidth = width;
    ih.biHeight = height;
    ih.biPlanes = 1;
    ih.biBitCount = 32;
    ih.biCompression = BI_RGB;
    ih.biSizeImage = width * height * 4;
    ih.biXPelsPerMeter = 1;
    ih.biYPelsPerMeter = 1;
    ih.biClrUsed = 0;
    ih.biClrImportant = 0;
    dst->LockRect(&lrect, NULL, D3DLOCK_READONLY);
    file = NuFileOpen(savename, NUFILE_WRITE);
    NuFileWrite(file, &file_header, sizeof(BITMAPFILEHEADER));
    NuFileWrite(file, &ih, sizeof(BITMAPINFOHEADER));
    rowsize = lrect.Pitch;
    bits = (unsigned char *)lrect.pBits;
    bits += (height - 1) * rowsize;
    for (i = 0; i < height; i++) {
        NuFileWrite(file, bits, width * 4);
        bits -= rowsize;
    }
    NuFileClose(file);
    dst->UnlockRect();
    d3dRelease((IUnknown **)&pTexture);
    d3dRelease((IUnknown **)&dst);
}

/* A corner of the picture that drawbbtex draws. */
struct BBTEXVERTEX {
    float x, y, z, rhw;
    DWORD colour;
    float u, v;
};

static BBTEXVERTEX bbtex_vertices[4] = {
    {0.0f, 0.0f, 0.01f, 0.1f, 0xffffffff, 0.0f, 0.0f},
    {640.0f, 0.0f, 0.01f, 0.1f, 0xffffffff, 1.0f, 0.0f},
    {0.0f, 480.0f, 0.01f, 0.1f, 0xffffffff, 0.0f, 1.0f},
    {640.0f, 480.0f, 0.01f, 0.1f, 0xffffffff, 1.0f, 1.0f},
};

/* Draws the first texture over the whole screen. */
void drawbbtex(int width, int height) {
    D3DMATERIAL9 material;

    bbtex_vertices[1].x = (float)width;
    bbtex_vertices[2].y = (float)height;
    bbtex_vertices[3].x = (float)width;
    bbtex_vertices[3].y = (float)height;
    d3dSetVertexShader(NULL);
    PCSetVertexDeclaration(0x13);
    d3dSetRenderState(D3DRS_ALPHABLENDENABLE, 0);
    d3dSetRenderState(D3DRS_FOGENABLE, 0);
    d3dSetRenderState(D3DRS_ALPHATESTENABLE, 0);
    d3dSetRenderState(D3DRS_FOGVERTEXMODE, 0);
    d3dSetRenderState(D3DRS_ZENABLE, 0);
    d3dSetRenderState(D3DRS_SRCBLEND, 2);
    d3dSetRenderState(D3DRS_DESTBLEND, 1);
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
    d3dSetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    d3dSetTextureStageState(0, D3DTSS_ALPHAOP, 1);
    d3dSetTexture(0, (IDirect3DBaseTexture9 *)NuTexGetD3DTexture(1));
    d3dBeginScene();
    d3dDrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, bbtex_vertices, sizeof(BBTEXVERTEX));
    d3dEndScene();
}

/* Writes the back buffer to a numbered bitmap, or to one without a number when number is -1. */
void NuPCVideoScreenDump(char *fname, int unused, float x, float y, int number, int *width_out, int *height_out) {
    int height;
    int width;
    unsigned char *bits;
    int file;
    BITMAPINFOHEADER ih;
    const char *errmsg;
    D3DLOCKED_RECT lrect;
    int i;
    int n;
    IDirect3DTexture9 *pTexture;
    IDirect3DSurface9 *fb;
    HRESULT ok;
    BITMAPFILEHEADER file_header;
    D3DSURFACE_DESC desc2;
    int rowsize;
    char savename[256];
    IDirect3DSurface9 *dst;

    width = 800;
    height = 600;
    d3d_device->GetRenderTarget(0, &fb);
    fb->GetDesc(&desc2);
    width = desc2.Width;
    height = desc2.Height;
    d3dCreateTexture(width, height, 1, 0, desc2.Format, 2, (void **)&pTexture);
    pTexture->GetSurfaceLevel(0, &dst);
    if (number != -1) {
        n = 0;
        sprintf(savename, "%s_pc%03d.bmp", fname, n++);
        do {
            if (NuFileSize(savename) <= 0) {
                break;
            }
            sprintf(savename, "%s_pc%03d.bmp", fname, n++);
        } while (1);
    } else {
        sprintf(savename, "%s.bmp", fname);
    }
    ok = d3d_device->GetRenderTargetData(fb, dst);
    errmsg = DXGetErrorString9A(ok);
    file_header.bfType = 0x4d42;
    file_header.bfSize = width * height * 4 + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    file_header.bfReserved1 = 0;
    file_header.bfReserved2 = 0;
    file_header.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    ih.biSize = sizeof(BITMAPINFOHEADER);
    ih.biWidth = width;
    ih.biHeight = height;
    ih.biPlanes = 1;
    ih.biBitCount = 32;
    ih.biCompression = BI_RGB;
    ih.biSizeImage = width * height * 4;
    ih.biXPelsPerMeter = 1;
    ih.biYPelsPerMeter = 1;
    ih.biClrUsed = 0;
    ih.biClrImportant = 0;
    dst->LockRect(&lrect, NULL, D3DLOCK_READONLY);
    file = NuFileOpen(savename, NUFILE_WRITE);
    NuFileWrite(file, &file_header, sizeof(BITMAPFILEHEADER));
    NuFileWrite(file, &ih, sizeof(BITMAPINFOHEADER));
    rowsize = lrect.Pitch;
    bits = (unsigned char *)lrect.pBits;
    bits += (height - 1) * rowsize;
    for (i = 0; i < height; i++) {
        NuFileWrite(file, bits, width * 4);
        bits -= rowsize;
    }
    NuFileClose(file);
    dst->UnlockRect();
    d3dRelease((IUnknown **)&pTexture);
    d3dRelease((IUnknown **)&fb);
    d3dRelease((IUnknown **)&dst);
}

/* The effect slots. */
PCEFFECT pc_effects[92];
D3DXMATRIX g_unk036ae478;
float pc_quality_float = 20.0f;

int pc_feature_3513e1c;
IDirect3DSurface9 *rendertarget_cache_surface;
unsigned char rendertarget_cache_enabled;
unsigned char rendertarget_cache_active;

/* Reported a failed call in a debug build. */
void FUN_005a4c40(...) {
}

/* Nothing on the PC. */
int FUN_005a4c50(void) {
    return 0;
}
