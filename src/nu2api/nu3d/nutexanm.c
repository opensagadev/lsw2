// from matohero src/nu2api/nu3d/nutexanm.c
#include "nu2api/nu3d/nutexanim.h"

#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nufilepak.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nufpar.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/nuthread.h"

#include <string.h>

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define MTLDESC(mtl) ((NUSHADERMTLDESC *)(mtl)->desc)

static NUTEXANIMPROG *sys_progs;

NUTEXANIMLIST *ntal_first;

NUTEXANIMLIST *ntal_free;

unsigned short script_mask = 0xffff;

static unsigned int nta_sig_old;

static unsigned int nta_sig_on;

static unsigned int nta_sig_off;

static int nta_iframetime;

static unsigned short nta_script_mask;

int nta_labels[64];

static NUTEXANIMPROG *parprog;

/* Appends a word of code to the program being assembled. */
#define NTA_CODE(x) (parprog->code[parprog->eop++] = (short)(x))

NUTEXANIMPROG *NuTexAnimProgFind(char *name) {
    NUTEXANIMPROG *p;

    for (p = sys_progs; p != NULL; p = p->succ) {
        if (NuStrICmp(name, p->name) == 0) {
            break;
        }
    }
    return p;
}

void NuTexAnimProgInit(NUTEXANIMPROG *p) {
    int n;

    if (p != NULL) {
        for (n = 0; n < 32; n++) {
            p->off_sig[n] = -1;
            p->on_sig[n] = -1;
        }
        p->dynalloc = 0;
        p->eop = 0;
        p->on_mask = 0;
        p->off_mask = 0;
        p->name[0] = '\0';
        p->xdef_cnt = 0;
        p->script_mask = 1;
    }
}

/* Steps over the code once the script is read, turning label numbers into addresses. */
void NuTexAnimProgAssembleEnd(NUTEXANIMPROG *p) {
    short ix;

    for (ix = 0; ix < p->eop;) {
        switch (p->code[ix]) {
            case 0:
                ix += 2;
                break;
            case 1:
                ix += 2;
                break;
            case 2:
                ix += 4;
                break;
            case 3:
                ix += 5;
                break;
            case 0xb:
                p->code[ix + 3] = nta_labels[p->code[ix + 3]];
                ix += 4;
                break;
            case 4:
                ix += 3;
                break;
            case 7:
                ix += 3;
                break;
            case 9:
                p->code[ix + 1] = nta_labels[p->code[ix + 1]];
                ix += 2;
                break;
            case 0xa:
                p->code[ix + 1] = nta_labels[p->code[ix + 1]];
                ix += 2;
                break;
            case 0xc:
                ix++;
                break;
            case 0xd:
                ix += 3;
                break;
            case 0xe:
                ix++;
                break;
            case 0xf:
                ix += 3;
                break;
            case 0x10:
                ix++;
                break;
            case 0x11:
                ix += 2;
                break;
        }
    }
}

void NuTexAnimEnvDestroy(NUTEXANIMENV *e) {
    if (e->dynalloc) {
        NuMemFreeFn(e, ".\\nutexanm.c", 463);
    }
}

/* Times are given in frames at 60 Hz and stored in 1/4096 seconds. The cast keeps MSVC
 * from folding the two constants into one. */
#define NTA_TIME(frames) ((float)((float)(frames) / 60.0f) * 4096.0f)

void NuTexAnimXRef(int lid, NUTEXANIMENV *ignore) {
    NUTEXANIMLIST *rv;
    NUTEXANIM *nta;
    NUTEXANIMENV *e;
    NUTEXANIMPROG *p;
    int n;

    for (rv = ntal_first; rv != NULL; rv = rv->succ) {
        for (nta = rv->nta; nta != NULL; nta = nta->succ) {
            e = nta->env;
            if (e != NULL && e != ignore) {
                p = e->prog;
                if (p != NULL) {
                    for (n = 0; n < p->xdef_cnt; n++) {
                        if (p->xdef_ids[n] == lid) {
                            e->pc = p->xdef_addrs[n];
                            e->pause_cnt = 0;
                            e->ra_ix = 0;
                            e->rep_ix = 0;
                            break;
                        }
                    }
                }
            }
        }
    }
}

/* Sets the material's texture to the script's current one. */
#define NTA_SETTEX(e, mtl)                                                                                                                 \
    {                                                                                                                                      \
        (mtl)->tid = (e)->tids[(e)->tex_ix];                                                                                               \
        if ((mtl)->unknown_b4) {                                                                                                           \
            MTLDESC(mtl)->unknown_004 = ((unsigned short)(e)->tids[(e)->tex_ix] & 0x7fff) + 1;                                             \
        }                                                                                                                                  \
    }

void NuTexAnimSetSignals(unsigned int sig) {
    nta_sig_on = (nta_sig_old ^ sig) & sig;
    nta_sig_off = (nta_sig_old ^ sig) & ~sig;
    nta_sig_old = sig;
}

void NuTexAnimAddList(NUTEXANIM *nta) {
    NUTEXANIMLIST *l;

    NuThreadDisableThreadSwap();
    if (ntal_free != NULL) {
        l = ntal_free;
        ntal_free = ntal_free->succ;
        l->succ = ntal_first;
        l->prev = NULL;
        l->nta = nta;
        if (l->succ != NULL) {
            l->succ->prev = l;
        }
        ntal_first = l;
    }
    NuThreadEnableThreadSwap();
}

void NuTexAnimRemoveList(NUTEXANIM *nta) {
    NUTEXANIMLIST *l;

    NuThreadDisableThreadSwap();
    for (l = ntal_first; l != NULL; l = l->succ) {
        if (l->nta == nta) {
            if (l->succ != NULL) {
                l->succ->prev = l->prev;
            }
            if (l->prev != NULL) {
                l->prev->succ = l->succ;
            } else {
                ntal_first = l->succ;
            }
            l->succ = ntal_free;
            ntal_free = l;
            NuThreadEnableThreadSwap();
            return;
        }
    }
    NuThreadEnableThreadSwap();
}

void NuTexAnimSetMask(unsigned short mask) {
    script_mask = mask;
}

void NuTexAnimProcess(float frametime) {
    NUTEXANIMLIST *l;
    NUTEXANIM *nta;

    nta_iframetime = frametime * 4096.0f;
    nta_script_mask = script_mask;
    for (l = ntal_first; l != NULL; l = l->succ) {
        for (nta = l->nta; nta != NULL; nta = nta->succ) {
            if (nta->env != NULL) {
                NuTexAnimEnvProc(nta->env);
            }
        }
    }
}
