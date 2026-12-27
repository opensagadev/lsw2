#ifndef D3DCALLS_H
#define D3DCALLS_H

#include "nu2api/nu3d/d3d9_api.h"
#include "nu2api/nuwin32/nudebug_pc.h"

extern "C" {

    extern int d3d_result;
    extern IDirect3DDevice9 *d3d_device;
    extern int draw_primitive_count;
    extern int draw_indexed_primitive_count;
    extern int draw_primitive_up_count;
    extern int draw_indexed_primitive_up_count;
    extern int shader_model;

    extern unsigned char rendertarget_cache_enabled;
    extern unsigned char rendertarget_cache_active;
    extern IDirect3DSurface9 *rendertarget_cache_surface;
}

extern "C" {
    void d3dCreateDevice(IDirect3D9 *d3d, UINT adapter, DWORD device_type, HWND window, DWORD flags, void *params);
    int PCDeviceIsAbsent(void);
    void d3dReleaseDevice(void);
    IDirect3DDevice9 *d3dGetDevice(void);
    void d3dBeginScene(void);
    void d3dClear(DWORD count, const void *rects, DWORD flags, DWORD colour, float z, DWORD stencil);
    void d3dCreateIndexBuffer(UINT length, DWORD usage, DWORD format, DWORD pool, void **ib, HANDLE *shared);
    void d3dCreatePixelShader(const DWORD *function, void **shader);
    void d3dCreateTexture(UINT width, UINT height, UINT levels, DWORD usage, DWORD format, DWORD pool, void **tex);
    void d3dCreateVertexBuffer(UINT length, DWORD usage, DWORD fvf, DWORD pool, void **vb);
    void d3dCreateVertexDeclaration(const void *elements, void **decl);
    void d3dCreateVertexShader(const DWORD *function, void **shader);
    void d3dDrawIndexedPrimitive(DWORD type, int base_vertex, UINT min_vertex, UINT num_vertices, UINT start_index, UINT prim_count);
    void d3dDrawPrimitive(DWORD type, UINT start_vertex, UINT prim_count);
    void d3dDrawPrimitiveUP(DWORD type, UINT prim_count, const void *vertices, UINT stride);
    void d3dEndScene(void);
    void d3dGetBackBuffer(UINT swap_chain, UINT back_buffer, DWORD type, IDirect3DSurface9 **surface);
    void d3dGetDepthStencilSurface(IDirect3DSurface9 **surface);
    void d3dGetDeviceCaps(D3DCAPS9 *caps);
    int PCDeviceCheckFormat(DWORD format, DWORD resource_type, DWORD usage);
    void d3dGetRenderState(DWORD state, DWORD *value);
    void d3dGetViewport(void *viewport);
    void d3dPresent(const RECT *src, const RECT *dest, HWND window, const void *dirty);
    int d3dReset(void *params);
    void d3dSetDepthStencilSurface(IDirect3DSurface9 *surface);
    void d3dSetIndices(void *ib);
    void d3dSetPixelShader(void *shader);
    void d3dSetPixelShaderConstantF(UINT reg, const float *data, UINT count);
    void d3dSetRenderState(DWORD state, DWORD value);
    void d3dSetRenderTarget(DWORD index, IDirect3DSurface9 *surface);
    void d3dSetSamplerState(DWORD sampler, DWORD type, DWORD value);
    void d3dSetSoftwareVertexProcessing(BOOL software);
    void d3dSetStreamSource(UINT stream, void *vb, UINT offset, UINT stride);
    void d3dSetTexture(DWORD stage, IDirect3DBaseTexture9 *tex);
    void d3dSetTextureStageState(DWORD stage, DWORD type, DWORD value);
    void d3dSetTransform(DWORD state, const D3DMATRIX *m);
    void d3dSetVertexDeclaration(void *decl);
    void d3dSetVertexShader(void *shader);
    void d3dSetVertexShaderConstantF(UINT reg, const float *data, UINT count);
    void d3dSetViewport(const void *viewport);
    int d3dShowCursor(BOOL show);
    void d3dStretchRect(IDirect3DSurface9 *src, const RECT *src_rect, IDirect3DSurface9 *dest, const RECT *dest_rect, DWORD filter);
    int PCDeviceTestCooperativeLevel(void);
    void d3dCreateTextureFromFile(char *fname, void **tex);
    void d3dxCreateFont(int height, UINT width, UINT weight, UINT mip_levels, BOOL italic, DWORD charset, DWORD precision, DWORD quality,
                        DWORD pitch_and_family, const char *face_name, void **font);
    void d3dCreateTextureFromMemory(const void *data, UINT size, void **tex);
    void d3dCreateCubeTextureFromMemory(const void *data, UINT size, void **tex);
    void d3dCreateCubeTextureFromFile(char *fname, void **tex);
    void d3dxCreateEffect(const void *src_data, UINT src_data_len, const void *defines, void *include, DWORD flags, void *pool,
                          void **effect, void **errors);
    void d3dColorFill(IDirect3DSurface9 *surface, const RECT *rect, D3DCOLOR color);
    void d3dCreateAdditionalSwapChain(void *presentation_parameters, void **swap_chain);
    void d3dCreateCubeTexture(UINT edge_length, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, void **cube_texture,
                              HANDLE *shared_handle);
    void d3dCreateDepthStencilSurface(UINT width, UINT height, D3DFORMAT format, DWORD multi_sample, DWORD multisample_quality,
                                      BOOL discard, IDirect3DSurface9 **surface, HANDLE *shared_handle);
    void d3dCreateOffscreenPlainSurface(UINT width, UINT height, D3DFORMAT format, D3DPOOL pool, IDirect3DSurface9 **surface,
                                        HANDLE *shared_handle);
    void d3dCreateQuery(DWORD type, void **query);
    void d3dCreateRenderTarget(UINT width, UINT height, D3DFORMAT format, DWORD multi_sample, DWORD multisample_quality, BOOL lockable,
                               IDirect3DSurface9 **surface, HANDLE *shared_handle);
    void d3dCreateStateBlock(DWORD type, void **sb);
    void d3dCreateVolumeTexture(UINT width, UINT height, UINT depth, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool,
                                void **volume_texture);
    void d3dDeletePatch(void);
    void d3dDrawIndexedPrimitiveUP(D3DPRIMITIVETYPE primitive_type, UINT min_vertex_index, UINT num_vertices, UINT primitive_count,
                                   const void *index_data, D3DFORMAT index_data_format, const void *vertex_stream_zero_data,
                                   UINT vertex_stream_zero_stride);
    void d3dDrawRectPatch(void);
    void d3dDrawTriPatch(void);
    void d3dEndStateBlock(void **sb);
    void d3dEvictManagedResources(void);
    int d3dGetAvailableTextureMem(void);
    void d3dGetClipPlane(DWORD index, float *plane);
    void d3dGetClipStatus(void *clip_status);
    void d3dGetCreationParameters(void *parameters);
    void d3dGetCurrentTexturePalette(UINT *palette_number);
    void d3dGetDirect3D(IDirect3D9 **d3_d9);
    void d3dGetDisplayMode(UINT swap_chain, D3DDISPLAYMODE *mode);
    void d3dGetFrontBufferData(UINT swap_chain, IDirect3DSurface9 *dest_surface);
    void d3dGetFVF(DWORD *fvf);
    void d3dGetIndices(void **index_data);
    void d3dGetLight(DWORD index, void *light);
    void d3dGetLightEnable(DWORD index, BOOL *enable);
    void d3dGetMaterial(void *material);
    float d3dGetNPatchMode(void);
    int d3dGetNumberOfSwapChains(void);
    void d3dGetPaletteEntries(UINT palette_number, void *entries);
    void d3dGetPixelShader(void **shader);
    void d3dGetPixelShaderConstantB(UINT start_register, BOOL *constant_data, UINT bool_count);
    void d3dGetPixelShaderConstantF(UINT start_register, float *constant_data, UINT vector4f_count);
    void d3dGetPixelShaderConstantI(UINT start_register, int *constant_data, UINT vector4i_count);
    void d3dGetRasterStatus(UINT swap_chain, void *raster_status);
    void d3dGetRenderTarget(DWORD render_target_index, IDirect3DSurface9 **render_target);
    void d3dGetRenderTargetData(IDirect3DSurface9 *render_target, IDirect3DSurface9 *dest_surface);
    void d3dGetSamplerState(DWORD sampler, D3DSAMPLERSTATETYPE type, DWORD *value);
    void d3dGetScissorRect(RECT *rect);
    int d3dGetSoftwareVertexProcessing(void);
    void d3dGetStreamSource(UINT stream_number, void **stream_data, UINT *offset_in_bytes, UINT *stride);
    void d3dGetStreamSourceFreq(UINT stream_number, UINT *setting);
    void d3dGetSwapChain(UINT index, void **swap_chain);
    void d3dGetTexture(DWORD stage, IDirect3DBaseTexture9 **texture);
    void d3dGetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD *value);
    void d3dGetTransform(D3DTRANSFORMSTATETYPE state, D3DMATRIX *matrix);
    void d3dGetVertexDeclaration(void **decl);
    void d3dGetVertexShader(void **shader);
    void d3dGetVertexShaderConstantB(UINT start_register, BOOL *constant_data, UINT bool_count);
    void d3dGetVertexShaderConstantF(UINT start_register, float *constant_data, UINT vector4f_count);
    void d3dGetVertexShaderConstantI(UINT start_register, int *constant_data, UINT vector4i_count);
    void d3dLightEnable(DWORD index, BOOL enable);
    void d3dMultiplyTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX *matrix);
    void d3dProcessVertices(UINT src_start_index, UINT dest_index, UINT vertex_count, void *dest_buffer, void *vertex_decl, DWORD flags);
    void d3dSetClipPlane(DWORD index, const float *plane);
    void d3dSetClipStatus(const void *clip_status);
    void d3dSetCurrentTexturePalette(UINT palette_number);
    void d3dSetCursorPosition(int x, int y, DWORD flags);
    void d3dSetCursorProperties(UINT xhot_spot, UINT yhot_spot, IDirect3DSurface9 *cursor_bitmap);
    void d3dSetDialogBoxMode(BOOL enable_dialogs);
    void d3dSetLight(DWORD index, const void *light);
    void d3dSetMaterial(const void *material);
    void d3dSetNPatchMode(float segments);
    void d3dSetPaletteEntries(UINT palette_number, const void *entries);
    void d3dSetPixelShaderConstantB(UINT start_register, const BOOL *constant_data, UINT bool_count);
    void d3dSetPixelShaderConstantI(UINT start_register, const int *constant_data, UINT vector4i_count);
    void d3dSetScissorRect(const RECT *rect);
    void d3dSetStreamSourceFreq(UINT stream_number, UINT setting);
    void d3dSetVertexShaderConstantB(UINT start_register, const BOOL *constant_data, UINT bool_count);
    void d3dSetVertexShaderConstantI(UINT start_register, const int *constant_data, UINT vector4i_count);
    void d3dUpdateSurface(IDirect3DSurface9 *source_surface, const RECT *source_rect, IDirect3DSurface9 *destination_surface,
                          const POINT *dest_point);
    void d3dUpdateTexture(IDirect3DBaseTexture9 *source_texture, IDirect3DBaseTexture9 *destination_texture);
    void d3dValidateDevice(DWORD *num_passes);
    void PCFrameLock(void);
    void PCFrameUnlock(void);
    void PCSetVertexDeclaration(int type);
    void d3dSetFVF(DWORD fvf);
    void d3dxCreateRenderToSurface(UINT width, UINT height, DWORD format, BOOL depth_stencil, DWORD depth_stencil_format, void **render);
    void d3dxCreateEffectFromFile(const char *src_file, const void *defines, void *include, DWORD flags, void *pool, void **effect,
                                  void **errors);
    void d3dxCreateTextureFromFileInMemory_C(const void *data, UINT size, void **tex);
    void d3dGetGammaRamp(void *ramp);
    void NuPCSaveSurfaceToFile(char *fname, IDirect3DSurface9 *surface);
    void NuPCVideoScreenDump(char *fname, int unused, float x, float y, int number, int *width_out, int *height_out);
    const char *__stdcall DXGetErrorString9A(HRESULT hr);
    void d3dRelease(IUnknown **obj);
    void d3dVBLock(UINT offset, UINT size, void **data, DWORD flags, IDirect3DVertexBuffer9 *vb);
    void d3dVBUnlock(IDirect3DVertexBuffer9 *vb);

    /* Part 2: the display's free functions (the PCDISPLAY and PCEFFECT methods are in pcdisplay.h). */
    struct nurndritem_s;
    void PCDeviceSetGammaRamp(const void *ramp);
    int PCFindDisplayMode(D3DDISPLAYMODE *modes, int count, int width, int height, int exact_width, int exact_height);
    void PCBuildResolutionList(D3DDISPLAYMODE *modes, int count, D3DDISPLAYMODE *modes2, int count2);
    void PCGetResolution(int i, int *width, int *height, int *mode_format, int *format, int *refresh);
    void PCGetResolutionEx(int i, int *width, int *height, int *mode_format, int *format, int *refresh);
    void PCSetQualityLevel(int level);
    int PCGetQualityLevel(void);
    void PCSetQualityLevelWrapper(int level);
    int PCGetQualityLevelWrapper(void);
    void PCCreateShadowMap(void);
    void PCSetShadowTarget(unsigned char shadow, unsigned char force);
    void PCReleaseShadowMap(void);
    int PCCreateOffscreenTargets(void);
    int PCReleaseOffscreenTargets(void);
    int PCReleaseEffectPool(void);
    void PCEffectsOnLostDevice(void);
    void PCEffectsOnResetDevice(void);
    int PCCreateEffects(void);
    /* Their callers (the item draw handlers) pass a third argument, which these ignore. */
    int PCEffectEnd(struct nurndritem_s *item, void *arg, void *unused);
    int PCEffectBegin(struct nurndritem_s *item, void *arg, void *unused);
    int PCSelectEffect(struct nurndritem_s *item);
    int PCDetectGpuVendor(void);
    UINT PCGetAdapterVendorId(void);
    UINT PCGetAdapterDeviceId(void);
    int PCCreateExtraTargets(void);
    int PCCreateExtraTargetChain(void);
    int PCReleaseExtraTargets(void);
    void PCRestoreBackBufferTarget(unsigned char enable);
    void PCGraphicsFatalDiagnostic(PC_NATIVE_DEBUG_STATE *state, const char *format, ...);
}

struct ID3DXEffect;
void d3dxReleaseEffect(ID3DXEffect *effect);
void NudxFw_SetVertexShaderMatrix44(int reg, void *m);
void d3dSetVertexShaderMatrix33(int reg, void *m);
void drawbbtex(int width, int height);

/* A record of the GPU table (16 bytes; the pointers are names). unknown_04 holds feature
 * bits PCDetectHardwareFeatures reads (1, 2, 0x40). */
struct PCGPURECORD {
    UINT device_id;
    int unknown_04;
    const char *name;
    const char *name2;
};

extern "C" PCGPURECORD *PCGetGpuRecord(void);

/* A vertex buffer the renderer fills from the CPU (the morph item's blended positions). */
extern IDirect3DVertexBuffer9 *pc_offscreen_vb;

#endif
