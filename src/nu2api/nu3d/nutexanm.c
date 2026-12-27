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

extern NUTEXANIMLIST TextureAnimationListBuffer[64];
extern int xdeflabtabcnt;
extern NURAND texanim_rand;

void NuTexAnimProgSysInit(void) {
    int i;
    sys_progs = NULL;
    for (i = 0; i < 63; i++) {
        TextureAnimationListBuffer[i].succ = &TextureAnimationListBuffer[i + 1];
    }
    TextureAnimationListBuffer[63].succ = NULL;
    ntal_free = TextureAnimationListBuffer;
    ntal_first = NULL;
    xdeflabtabcnt = 0;
    nta_sig_old = 0;
    nta_sig_off = 0;
    nta_sig_on = 0;
    texanim_rand.idum = 0;
}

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

void NuTexAnimProgWrite(char *path, NUTEXANIMPROG *program) {
    NUFILE file = NuFileOpen(path, 1);
    if (file != 0) {
        NuFileWrite(file, program, sizeof(*program) + program->eop * 2);
        NuFileClose(file);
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

void NuTexAnimEnvReset(NUTEXANIMENV *environment) {
    if (environment != NULL) {
        environment->pc = 0;
        environment->rep_ix = 0;
        environment->ra_ix = 0;
        environment->pause = 0;
        environment->pause_r = 0;
        environment->pause_cnt = 0;
        environment->tex_ix = 0;
    }
}

void pftaScriptMask(NUFPAR *fp) {
    parprog->script_mask = NuFParGetInt(fp);
}

void pftaTex(NUFPAR *fp) {
    int tid;

    tid = NuFParGetInt(fp);
    NTA_CODE(0);
    NTA_CODE(tid);
}

void pftaTexR(NUFPAR *fp) {
    int tid;

    tid = NuFParGetInt(fp);
    NTA_CODE(1);
    NTA_CODE(tid);
}

void pftaTexAdj(NUFPAR *fp) {
    int tid;
    int mi;
    int ma;

    tid = NuFParGetInt(fp);
    mi = NuFParGetInt(fp);
    ma = NuFParGetInt(fp);
    NTA_CODE(2);
    NTA_CODE(tid);
    NTA_CODE(mi);
    NTA_CODE(ma);
}

void pftaTexAdjR(NUFPAR *fp) {
    int rmi;
    int rma;
    int mi;
    int ma;

    rmi = NuFParGetInt(fp);
    rma = NuFParGetInt(fp);
    mi = NuFParGetInt(fp);
    ma = NuFParGetInt(fp);
    NTA_CODE(3);
    NTA_CODE(rmi);
    NTA_CODE(rma);
    NTA_CODE(mi);
    NTA_CODE(ma);
}

void pftaWait(NUFPAR *fp) {
    int fcnt;
    int fcnt2;

    fcnt = NuFParGetInt(fp);
    fcnt2 = NuFParGetInt(fp);
    NTA_CODE(4);
    NTA_CODE(NTA_TIME(fcnt));
    NTA_CODE(NTA_TIME(fcnt2));
}

void pftaRate(NUFPAR *fp) {
    int fcnt;
    int fcnt2;

    fcnt = NuFParGetInt(fp);
    fcnt2 = NuFParGetInt(fp);
    NTA_CODE(7);
    NTA_CODE(NTA_TIME(fcnt));
    NTA_CODE(NTA_TIME(fcnt2));
}

void pftaOn(NUFPAR *fp) {
    int sig;

    sig = NuFParGetInt(fp);
    parprog->on_sig[sig] = parprog->eop;
    parprog->on_mask |= 1 << sig;
}

void pftaOff(NUFPAR *fp) {
    int sig;

    sig = NuFParGetInt(fp);
    parprog->off_sig[sig] = parprog->eop;
    parprog->off_mask |= 1 << sig;
}

void pftaRet(NUFPAR *fp) {
    NTA_CODE(0xc);
}

void pftaRepeat(NUFPAR *fp) {
    int cnt;
    int lab;

    cnt = NuFParGetInt(fp);
    if (cnt == 0) {
        cnt = 0x7fffffff;
    }
    lab = NuFParGetInt(fp);
    NTA_CODE(0xd);
    NTA_CODE(cnt);
    NTA_CODE(lab);
}

void pftaRepend(NUFPAR *fp) {
    NTA_CODE(0xe);
}

void pftaEnd(NUFPAR *fp) {
    NTA_CODE(0x10);
}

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

void NuTexAnimProcessList(NUTEXANIM *animation) {
    while (animation != NULL) {
        if (animation->env != NULL) {
            NuTexAnimEnvProc(animation->env);
        }
        animation = animation->succ;
    }
}

void NuTexAnimResetList(NUTEXANIM *animation) {
    while (animation != NULL) {
        NUTEXANIMENV *environment = animation->env;
        if (environment != NULL) {
            environment->pc = 0;
            environment->rep_ix = 0;
            environment->ra_ix = 0;
            environment->pause = 0;
            environment->pause_r = 0;
            environment->pause_cnt = 0;
            environment->tex_ix = 0;
        }
        animation = animation->succ;
    }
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

void NuTexAnimRestart(void) {
    NUTEXANIMLIST *list;
    for (list = ntal_first; list != NULL; list = list->succ) {
        NuTexAnimResetList((NUTEXANIM *)list->nta);
    }
}

NUTEXANIM *NuTexAnimFind(NUTEXANIM *animation, const char *name) {
    while (animation != NULL) {
        if (NuStrICmp(animation->ntaname, name) == 0) {
            return animation;
        }
        animation = animation->succ;
    }
    return NULL;
}
