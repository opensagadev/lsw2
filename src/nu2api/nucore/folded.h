#ifndef FOLDED_H
#define FOLDED_H

/* Functions with nothing to do on the PC. The linker kept one copy of equal bodies, so several of these share an address.
 * Most have no prototype: their callers pass arguments that no code here reads. */

#ifdef __cplusplus
extern "C" void NuPCEmptyFolded(...);
extern "C" void NuEmptyFolded(...);
#else
int NuMcWrite();
int NuMcRead();
int NuMcSeek();
int NuMcClose();
int NuMcOpen();
int NuMcOpenSize();
int NuPadGetDeadzoneByPortPS();
void NuPSFileInitDevices();
void NuEmptyFolded();
void NuHazeRender();
void FUN_00581240();
void FUN_00596f10();
void FUN_0058a480();
void NuPCEmptyFolded();
void NuVideoSetSwapModePS();
void FaceYDirStream();
void NuDisplayListDebugToFile();
void DisplayListSwapBuffersPS();
void DisplayListCreatePS();
void Unk_0056d8a0();
void RndrStateUpdate();
void RndrStateUpdateFx();
void DisplayListUpdateSpecialTransformPS();
void PlatInstRotate();
int DeletePlatinst();
int NewPlatInst();
int NuRndrSetViewMtx();
int DisplayListPrintItemPS();
void NuRndrLine3dDbg(float x0, float y0, float z0, float x1, float y1, float z1, unsigned int colour);
void *DisplayListCreateFaceonTransformPS(union variptr_u *buff, struct numtx_s *mtx, struct numtl_s *mtl);
void *NuDisplayListPrepareFaceonPS(union variptr_u *buff, void *item, struct numtx_s *mtx);
void NuPadOpenPS();
void NuPadGetDeadzonePS();
#endif

#endif
