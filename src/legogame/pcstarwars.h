// from saga-pc src/legogame/pcbatman.cpp
#ifndef PCSTARWARS_H
#define PCSTARWARS_H

#include "nu2api/nucore/bgproc.h"

#ifdef __cplusplus
extern "C" {
#endif
    void WorldInfo_StreamLevel(BGPROCINFO *info);
    int ExpandButtonString(char *name, char *output);
    void process_shadowmap_casting(void);
    void NudxTx_CopyBackBuffer0(int texture);
    void SetMasterConfigData(void);
    void GetMasterConfigData(void);
    void InitAPISTrings(void);
#ifdef __cplusplus
}
#endif

#endif
