#ifndef BGPROC_H
#define BGPROC_H

#include "nu2api/nucore/nutypes.h"

/* Background requests: DoFn runs on the loader thread (or at frame end), AckFn after it
 * or on abort. */
struct bgprocinfo_s;

typedef void bgprocdofn(struct bgprocinfo_s *info);
typedef void bgprocackfn(struct bgprocinfo_s *info);

typedef struct bgvar_s {
    int type;

    union {
        int s32;
        unsigned int u32;
        float f32;
        char *cp;
        void *pvoid;
        VARIPTR *pvariptr;
        VARIPTR variptr;
    } v;
} BGVAR;

typedef struct bgprocinfo_s {
    bgprocdofn *DoFn;
    bgprocackfn *AckFn;
    int posted : 1;
    int abort : 1;
    int pad;
    char wkspace[256];
    BGVAR *vars;
    int var_cnt;
} BGPROCINFO;

#ifdef __cplusplus
extern "C" {
#endif
    BGPROCINFO *bgPostRequest(bgprocdofn *dofn, bgprocackfn *ackfn, void *data, int datasize);
    void bgProcInit(void);
    void bgProcAbortAll(void);
    void NuFrameEndBgLoadPS(int min_delay);
#ifdef __cplusplus
}
#endif

#endif
