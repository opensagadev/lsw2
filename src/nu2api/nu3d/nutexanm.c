// from matohero src/nu2api/nu3d/nutexanm.c
#include "nu2api/nu3d/nulightparam.h"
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

static int labtabcnt;

static char labtab[64][21];

static char xdeflabtab[256][21];

void pftaScriptMask(NUFPAR *fp);
void pftaTex(NUFPAR *fp);
void pftaTexR(NUFPAR *fp);
void pftaTexAdj(NUFPAR *fp);
void pftaTexAdjR(NUFPAR *fp);
void pftaWait(NUFPAR *fp);
void pftaRate(NUFPAR *fp);
void pftaOn(NUFPAR *fp);
void pftaOff(NUFPAR *fp);
static void pftaLabel(NUFPAR *fp);
static void pftaXDef(NUFPAR *fp);
static void pftaGoto(NUFPAR *fp);
static void pftaXRef(NUFPAR *fp);
static void pftaBtex(NUFPAR *fp);
static void pftaGosub(NUFPAR *fp);
void pftaRet(NUFPAR *fp);
void pftaRepeat(NUFPAR *fp);
void pftaRepend(NUFPAR *fp);
static void pftaUntiltex(NUFPAR *fp);
void pftaEnd(NUFPAR *fp);
void pftaScriptname(NUFPAR *fp);

static NUFPCOMJMP nutexanimcomtab[] = {

    {"scriptmask", pftaScriptMask},

    {"tex", pftaTex},

    {"texr", pftaTexR},

    {"texadj", pftaTexAdj},

    {"texadjr", pftaTexAdjR},

    {"wait", pftaWait},

    {"rate", pftaRate},

    {"on", pftaOn},

    {"off", pftaOff},

    {"label", pftaLabel},

    {"goto", pftaGoto},

    {"btex", pftaBtex},

    {"gosub", pftaGosub},

    {"ret", pftaRet},

    {"repeat", pftaRepeat},

    {"repend", pftaRepend},

    {"untiltex", pftaUntiltex},

    {"end", pftaEnd},

    {"scriptname", pftaScriptname},

    {"xdef", pftaXDef},

    {"xref", pftaXRef},
    {NULL, NULL},
};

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

void Unk_0056bbd0(void) {
    sys_progs = 0;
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

void NuTexAnimProgDestroy(NUTEXANIMPROG *p) {
    if (p->prev != NULL) {
        p->prev->succ = p->succ;
    } else {
        sys_progs = p->succ;
    }
    if (p->succ != NULL) {
        p->succ->prev = p->prev;
    }
    if (p->dynalloc) {
        NuMemFreeFn(p, ".\\nutexanm.c", 280);
    }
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

NUTEXANIMPROG *NuTexAnimProgCreate(VARIPTR *buff, int extra, char *name) {
    NUTEXANIMPROG *p;
    if (buff != NULL) {
        p = (NUTEXANIMPROG *)buff->intaddr;
        buff->intaddr += sizeof(NUTEXANIMPROG) + extra;
    } else {
        p = NuMemAllocFn(sizeof(NUTEXANIMPROG) + extra, ".\\nutexanm.c", 329);
    }
    if (p != NULL) {
        NuTexAnimProgInit(p);
        if (buff == NULL) {
            p->dynalloc = 1;
        }
        if (name != NULL) {
            NuStrCpy(p->name, name);
        }
    }
    return p;
}

void NuTexAnimProgWrite(char *path, NUTEXANIMPROG *program) {
    NUFILE file = NuFileOpen(path, 1);
    if (file != 0) {
        NuFileWrite(file, program, sizeof(*program) + program->eop * 2);
        NuFileClose(file);
    }
}

NUTEXANIMPROG *NuTexAnimProgRead(VARIPTR *buff, char *fname) {
    NUTEXANIMPROG *p = NULL;
    NUFILE fh = NuFileOpen(fname, 0);
    if (fh != 0) {
        int size = NuFileOpenSize(fh);
        if (buff != NULL) {
            buff->intaddr = (buff->intaddr + 3) & ~3;
            p = (NUTEXANIMPROG *)buff->intaddr;
            buff->intaddr += size;
        } else {
            p = NuMemAllocFn(size, ".\\nutexanm.c", 387);
        }
        NuFileRead(fh, p, size);
        NuFileClose(fh);
        p->succ = sys_progs;
        if (sys_progs != NULL) {
            sys_progs->prev = p;
        }
        p->prev = NULL;
        sys_progs = p;
        if (buff != NULL) {
            p->dynalloc = 0;
        } else {
            p->dynalloc = 1;
        }
    }
    return p;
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

NUTEXANIMENV *NuTexAnimEnvCreate(VARIPTR *buff, NUMTL *mtl, short *tids, NUTEXANIMPROG *p) {
    NUTEXANIMENV *rv;

    if (buff != NULL) {
        buff->intaddr = (buff->intaddr + 3) & ~3;
        rv = (NUTEXANIMENV *)buff->intaddr;
        buff->intaddr += sizeof(NUTEXANIMENV);
    } else {
        rv = NuMemAllocFn(sizeof(NUTEXANIMENV), ".\\nutexanm.c", 491);
    }
    if (rv != NULL) {
        rv->prog = p;
        rv->mtl = mtl;
        rv->pc = 0;
        rv->rep_ix = 0;
        rv->ra_ix = 0;
        rv->pause = 0;
        rv->pause_r = 0;
        rv->pause_cnt = 0;
        rv->tids = tids;
        rv->tex_ix = 0;
        if (buff != NULL) {
            rv->dynalloc = 0;
        } else {
            rv->dynalloc = 1;
        }
    }
    return rv;
}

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

static int CheckCondition(int cc, int a, int b) {
    switch (cc) {
        case 0:
            if (a == b) {
                return 1;
            }
            break;
        case 1:
            if (a < b) {
                return 1;
            }
            break;
        case 2:
            if (a > b) {
                return 1;
            }
            break;
        case 3:
            if (a <= b) {
                return 1;
            }
            break;
        case 4:
            if (a >= b) {
                return 1;
            }
            break;
        case 5:
            if (a != b) {
                return 1;
            }
            break;
        default:
            NuError("unknown condition code %d", cc);
            break;
    }
    return 0;
}

static int GetCondition(NUFPAR *fp) {
    NuFParGetWord(fp);
    switch (fp->wbuff[0]) {
        case '<':
            switch (fp->wbuff[1]) {
                case '=':
                    return 3;
                case '>':
                    return 5;
            }
            return 1;
        case '>':
            return fp->wbuff[1] == '=' ? 4 : 2;
        case '!':
            return 5;
        case '=':
            return 0;
    }
    NuError("unknown condition '%s' at line %d", fp->wbuff, fp->line_num);
    return 0;
}

static int GetLabel(char *txt) {
    int n;

    if (strlen(txt) >= 21) {
        txt[20] = '\0';
    }
    for (n = 0; n < labtabcnt; n++) {
        if (NuStrICmp(labtab[n], txt) == 0) {
            return n;
        }
    }
    if (labtabcnt >= 64) {
        NuError("Tex Anim Assembler Fatal Error: too many labels");
    }
    NuStrCpy(labtab[labtabcnt++], txt);
    return labtabcnt - 1;
}

static int GetXDefLabel(char *txt) {
    int n;

    if (strlen(txt) >= 21) {
        txt[20] = '\0';
    }
    for (n = 0; n < xdeflabtabcnt; n++) {
        if (NuStrICmp(xdeflabtab[n], txt) == 0) {
            return n;
        }
    }
    if (xdeflabtabcnt >= 256) {
        NuError("Tex Anim Assembler Fatal Error: too many global labels");
    }
    NuStrCpy(xdeflabtab[xdeflabtabcnt++], txt);
    return xdeflabtabcnt - 1;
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

static void pftaLabel(NUFPAR *fp) {
    int lab;

    NuFParGetWord(fp);
    lab = GetLabel(fp->wbuff);
    nta_labels[lab] = parprog->eop;
}

static void pftaXDef(NUFPAR *fp) {
    int lab;

    NuFParGetWord(fp);
    lab = GetXDefLabel(fp->wbuff);
    parprog->xdef_ids[parprog->xdef_cnt] = lab;
    parprog->xdef_addrs[parprog->xdef_cnt] = parprog->eop;
    parprog->xdef_cnt++;
}

static void pftaGoto(NUFPAR *fp) {
    int lab;

    NuFParGetWord(fp);
    lab = GetLabel(fp->wbuff);
    NTA_CODE(9);
    NTA_CODE(lab);
}

static void pftaXRef(NUFPAR *fp) {
    int lab;

    NuFParGetWord(fp);
    lab = GetXDefLabel(fp->wbuff);
    NTA_CODE(0x11);
    NTA_CODE(lab);
}

static void pftaBtex(NUFPAR *fp) {
    int cc;
    int tid;
    int lab;

    cc = GetCondition(fp);
    tid = NuFParGetInt(fp);
    NuFParGetWord(fp);
    lab = GetLabel(fp->wbuff);
    NTA_CODE(0xb);
    NTA_CODE(cc);
    NTA_CODE(tid);
    NTA_CODE(lab);
}

static void pftaGosub(NUFPAR *fp) {
    int lab;

    NuFParGetWord(fp);
    lab = GetLabel(fp->wbuff);
    NTA_CODE(0xa);
    NTA_CODE(lab);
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

static void pftaUntiltex(NUFPAR *fp) {
    int cc;
    int tid;

    cc = GetCondition(fp);
    tid = NuFParGetInt(fp);
    NTA_CODE(0xf);
    NTA_CODE(cc);
    NTA_CODE(tid);
}

void pftaEnd(NUFPAR *fp) {
    NTA_CODE(0x10);
}

void pftaScriptname(NUFPAR *fp) {
    NuFParGetWord(fp);
    fp->wbuff[32] = '\0';
    strcpy(parprog->name, fp->wbuff);
}

/* Assembles one script file into a program and adds it to the list. */
NUTEXANIMPROG *NuTexAnimProgParseFile(char *fname, VARIPTR *buff, VARIPTR end, int framerate) {
    NUFPAR *fp;
    NUTEXANIMPROG *p;
    NUTEXANIMPROG *rv;
    int lab;
    int wlen;

    if (buff != NULL) {
        p = (NUTEXANIMPROG *)((buff->intaddr + 3) & ~3);
    } else {
        p = NuMemAllocFn(0x400, ".\\nutexanm.c", 904);
    }
    memset(labtab, 0, sizeof(labtab));
    labtabcnt = 0;
    rv = NULL;
    fp = NuFParCreate(fname);
    if (fp != NULL) {
        NuFParPushCom(fp, nutexanimcomtab);
        NuTexAnimProgInit(p);
        parprog = p;
        while (NuFParGetLine(fp)) {
            wlen = NuFParGetWord(fp);
            if (wlen != 0 && NuFParInterpretWord(fp) == 0 && fp->wbuff[0] != '\0' && fp->wbuff[wlen - 1] == ':') {
                fp->wbuff[wlen - 1] = '\0';
                lab = GetLabel(fp->wbuff);
                nta_labels[lab] = parprog->eop;
            }
            if (buff != NULL && (char *)&p->code[p->eop] > end.s8) {
                NuError("TexAnimBuffer overflow while reading %s - you're gonna need a bigger buffer!", fname);
            }
        }
        if (buff != NULL) {
            buff->voidptr = &p->code[p->eop];
            if (buff->s8 > end.s8) {
                NuError("TexAnimBuffer overflow while reading %s - you're gonna need a bigger buffer!", fname);
            }
        }
        NuFParDestroy(fp);
        NuTexAnimProgAssembleEnd(p);
        p->succ = sys_progs;
        if (sys_progs != NULL) {
            sys_progs->prev = p;
        }
        p->prev = NULL;
        sys_progs = p;
        rv = p;
    }
    return rv;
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

void NuTexAnimEnvProc(NUTEXANIMENV *e) {
    NUTEXANIMPROG *p;
    NUMTL *mtl_layer;
    int done;
    int n;
    int r;
    int newix;

    p = e->prog;
    if (p == NULL || (p->script_mask & nta_script_mask) == 0) {
        return;
    }
    mtl_layer = e->mtl;
    if (nta_sig_off & p->off_mask) {
        for (n = 0; n < 32; n++) {
            if (nta_sig_off & (p->off_mask & (1 << n))) {
                e->pc = p->off_sig[n];
                e->pause_cnt = 0;
                e->ra_ix = 0;
                e->rep_ix = 0;
                break;
            }
        }
    }
    if (nta_sig_on & p->on_mask) {
        for (n = 0; n < 32; n++) {
            if (nta_sig_on & (p->on_mask & (1 << n))) {
                e->pc = p->on_sig[n];
                e->pause_cnt = 0;
                e->ra_ix = 0;
                e->rep_ix = 0;
                break;
            }
        }
    }
    done = 0;
    if (e->pause_cnt != 0) {
        e->pause_cnt -= nta_iframetime;
    }
    if (e->pause_cnt > 0) {
        done = 1;
    }
    if (!done) {
        do {
            newix = e->pc;
            switch (p->code[newix]) {
                case 0:
                    e->tex_ix = p->code[e->pc + 1];
                    mtl_layer->tid = e->tids[e->tex_ix];
                    e->pc = e->pc + 2;
                    e->pause_cnt = e->pause_cnt + e->pause;
                    if (e->pause_r != 0) {
                        e->pause_cnt = e->pause_cnt + NuRand(&texanim_rand) % e->pause_r;
                    }
                    done = 1;
                    break;
                case 1:
                    e->tex_ix = NuRand(&texanim_rand) % p->code[e->pc + 1];
                    mtl_layer->tid = e->tids[e->tex_ix];
                    e->pc = e->pc + 2;
                    e->pause_cnt = e->pause_cnt + e->pause;
                    if (e->pause_r != 0) {
                        e->pause_cnt = e->pause_cnt + NuRand(&texanim_rand) % e->pause_r;
                    }
                    done = 1;
                    break;
                case 2:
                    e->tex_ix = MIN(p->code[e->pc + 3], MAX(p->code[e->pc + 2], p->code[e->pc + 1] + e->tex_ix));
                    mtl_layer->tid = e->tids[e->tex_ix];
                    e->pc = e->pc + 4;
                    e->pause_cnt = e->pause_cnt + e->pause;
                    if (e->pause_r != 0) {
                        e->pause_cnt = e->pause_cnt + NuRand(&texanim_rand) % e->pause_r;
                    }
                    done = 1;
                    break;
                case 3:
                    r = p->code[e->pc + 2] - p->code[e->pc + 1] + 1;
                    r = NuRand(&texanim_rand) % r + p->code[e->pc + 1];
                    e->tex_ix = MIN(p->code[e->pc + 4], MAX(p->code[e->pc + 3], e->tex_ix + r));
                    mtl_layer->tid = e->tids[e->tex_ix];
                    e->pc = e->pc + 5;
                    e->pause_cnt = e->pause_cnt + e->pause;
                    if (e->pause_r != 0) {
                        e->pause_cnt = e->pause_cnt + NuRand(&texanim_rand) % e->pause_r;
                    }
                    done = 1;
                    break;
                case 4:
                    newix = e->pc;
                    e->pause_cnt += p->code[newix + 1];
                    if (p->code[newix + 2] != 0) {
                        e->pause_cnt = e->pause_cnt + NuRand(&texanim_rand) % p->code[newix + 2];
                    }
                    e->pc = newix + 3;
                    done = 1;
                    break;
                case 7:
                    e->pause = p->code[newix + 1];
                    e->pause_r = p->code[newix + 2];
                    e->pc = newix + 3;
                    break;
                case 9:
                    e->pc = p->code[newix + 1];
                    break;
                case 0xb:
                    if (CheckCondition(p->code[newix + 1], e->tex_ix, p->code[newix + 2])) {
                        e->pc = p->code[newix + 3];
                    } else {
                        e->pc = newix + 4;
                    }
                    break;
                case 0xa:
                    if (e->ra_ix >= 16) {
                        NuError("TexAnim Processor Alert: Call Stack Overflow at (%d)", newix);
                    }
                    e->ra[e->ra_ix] = newix + 2;
                    e->ra_ix = e->ra_ix + 1;
                    e->pc = p->code[e->pc + 1];
                    break;
                case 0xc:
                    if (e->ra_ix <= 0) {
                        NuError("TexAnim Processor Alert: Call Stack Underflow at (%d)", newix);
                    }
                    e->ra_ix = e->ra_ix - 1;
                    e->pc = e->ra[e->ra_ix];
                    break;
                case 0xd:
                    if (e->rep_ix >= 16) {
                        NuError("TexAnim Processor Alert: Too Many Nested Repeat Loops at (%d)", newix);
                    }
                    e->rep_count[e->rep_ix] = p->code[newix + 1];
                    if (p->code[e->pc + 2] != 0) {
                        e->rep_count[e->rep_ix] += NuRand(&texanim_rand) % p->code[e->pc + 2];
                    }
                    e->pc = e->pc + 3;
                    e->rep_start[e->rep_ix] = e->pc;
                    e->rep_ix++;
                    break;
                case 0xe:
                    if (e->rep_ix <= 0) {
                        NuError("TexAnim Processor Alert: REPEND without REPEAT at (%d)", newix);
                    }
                    if (e->rep_count[e->rep_ix - 1] == 0) {
                        e->rep_ix = e->rep_ix - 1;
                        e->pc = newix + 1;
                    } else {
                        e->pc = e->rep_start[e->rep_ix - 1];
                        e->rep_count[e->rep_ix - 1]--;
                    }
                    break;
                case 0xf:
                    if (e->rep_ix <= 0) {
                        NuError("TexAnim Processor Alert: UNTILTEX without REPEAT at (%d)", newix);
                    }
                    if (!CheckCondition(p->code[newix + 1], e->tex_ix, p->code[newix + 2]) && e->rep_count[e->rep_ix - 1] != 0) {
                        e->pc = e->rep_start[e->rep_ix - 1];
                        e->rep_count[e->rep_ix - 1]--;
                    } else {
                        e->pc = newix + 3;
                        e->rep_ix = e->rep_ix - 1;
                    }
                    break;
                case 0x10:
                    done = 1;
                    break;
                case 0x11:
                    NuTexAnimXRef(p->code[newix + 1], e);
                    e->pc = e->pc + 2;
                    break;
            }
        } while (!done);
    }
    if (e->pause_cnt < 0) {
        e->pause_cnt = 0;
    }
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

void NuTexAnimDestroy(NUTEXANIM *nta) {
    if (nta->env != NULL) {
        NuTexAnimEnvDestroy(nta->env);
    }
    if (nta->dynalloc) {
        NuMemFreeFn(nta, ".\\nutexanm.c", 1440);
    }
}

NUTEXANIM *NuTexAnimCreate(VARIPTR *buff, NUTEXANIMPROG *p, NUMTL *mtl, i16 *tids, int numtids) {
    NUTEXANIM *nta;
    if (buff != NULL) {
        nta = (NUTEXANIM *)((buff->intaddr + 3) & ~3);
        buff->intaddr = (unsigned int)(nta + 1) + numtids * 2;
    } else {
        nta = NuMemAllocFn(sizeof(NUTEXANIM) + numtids * 2, ".\\nutexanm.c", 1470);
    }
    nta->prev = NULL;
    nta->succ = NULL;
    nta->tids = (i16 *)(nta + 1);
    nta->numtids = (i16)numtids;
    nta->mtl = mtl;
    nta->ntaname = NULL;
    memcpy(nta->tids, tids, numtids * 2);
    nta->env = NuTexAnimEnvCreate(buff, mtl, nta->tids, p);
    return nta;
}

void NuTexAnimProcessEx(float frametime, u16 mask) {
    NUTEXANIMLIST *l;
    NUTEXANIM *nta;

    nta_iframetime = frametime * 4096.0f;
    nta_script_mask = mask;
    for (l = ntal_first; l != NULL; l = l->succ) {
        for (nta = l->nta; nta != NULL; nta = nta->succ) {
            if (nta->env != NULL) {
                NuTexAnimEnvProc(nta->env);
            }
        }
    }
}

void Unk_0056d460(void) {
}
