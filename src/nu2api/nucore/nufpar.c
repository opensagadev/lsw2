// from matohero src/nu2api/nucore/nufpar.c
#include "nu2api/nucore/nufpar.h"

#include <string.h>

static int old_line_pos;

nufpcomfn *fnInterpreterError;

static char g_unk033b3cb8[4 * 0x1000];

static NUFPAR g_unk033b7cc0[4];

static NUFPAR *fpars;

static char *fparbuffers;

char NuGetChar(NUFPAR *fp) {
    int bytesread;
    int be;
    char c;

    be = fp->buffend >= 0 ? fp->buffend : 0;
    if (fp->cpos > fp->buffend) {
        if (fp->buffend + 1 > fp->size) {
            return 0;
        }
        bytesread = NuFileRead(fp->fh, fp->fbuff, fp->size - be <= 0x1000 ? fp->size - be : 0x1000);
        fp->buffstart = fp->buffend + 1;
        fp->buffend += bytesread;
        if (bytesread == 0) {
            return 0;
        }
    }
    c = fp->fbuff[fp->cpos - fp->buffstart];
    fp->cpos++;
    return c;
}

__inline NUWCHAR NuGetWChar(NUFPAR *fp) {
    unsigned char a;
    NUWCHAR c;

    a = NuGetChar(fp);
    c = (unsigned char)NuGetChar(fp);
    c <<= 8;
    c += a;
    return c;
}

int NuFParGetLineW(NUFPAR *fp) {
    NUWCHAR chr;
    int len;
    int quit;
    int nws;
    int inquotes;
    NUWCHAR *wline;

    inquotes = 0;
    wline = (NUWCHAR *)fp->lbuff;
    len = 0;
    fp->line_pos = 0;
    fp->line_num++;
    nws = 0;
    for (;;) {
        chr = NuGetWChar(fp);
        switch (chr) {
            case '\r':
                NuGetWChar(fp);
            case '\n':
                if (len == 0 || !nws) {
                    fp->line_num++;
                    nws = 0;
                    break;
                }
            case '\0':
                wline[len] = 0;
                return len;
            case '"':
                inquotes = 1 - inquotes;
                nws = 1;
                wline[len & 0xff] = chr;
                len++;
                break;
            case ';':
                if (!inquotes) {
                    if (len == 0 || !nws) {
                        quit = 0;
                        do {
                            chr = NuGetWChar(fp);
                            switch (chr) {
                                case '\r':
                                    NuGetWChar(fp);
                                case '\n':
                                case '\0':
                                    quit = 1;
                                    break;
                            }
                        } while (!quit);
                        len = 0;
                        fp->line_pos = 0;
                        fp->line_num++;
                        nws = 0;
                    } else {
                        for (;;) {
                            chr = NuGetWChar(fp);
                            switch (chr) {
                                case '\r':
                                    NuGetWChar(fp);
                                case '\n':
                                case '\0':
                                    wline[len] = 0;
                                    return len;
                            }
                        }
                    }
                    break;
                }
            default:
                nws = 1;
            case '\t':
            case ' ':
                wline[len & 0xff] = chr;
                len++;
                break;
        }
    }
}

int NuFParGetLine(NUFPAR *fp) {
    char chr;
    int len;
    int quit;
    int nws;
    int inquotes;

    inquotes = 0;
    if (fp->unicode) {
        return NuFParGetLineW(fp);
    }
    len = 0;
    fp->line_pos = 0;
    fp->line_num++;
    nws = 0;
    for (;;) {
        chr = NuGetChar(fp);
        switch (chr) {
            case '\r':
                NuGetChar(fp);
            case '\n':
                if (len == 0 || !nws) {
                    fp->line_num++;
                    nws = 0;
                    break;
                }
            case '\0':
                fp->lbuff[len] = '\0';
                return len;
            case '"':
                inquotes = 1 - inquotes;
                nws = 1;
                fp->lbuff[len & 0x1ff] = chr;
                len++;
                break;
            case ';':
                if (!inquotes) {
                    if (len == 0 || !nws) {
                        quit = 0;
                        do {
                            chr = NuGetChar(fp);
                            switch (chr) {
                                case '\r':
                                    NuGetChar(fp);
                                case '\n':
                                case '\0':
                                    quit = 1;
                                    break;
                            }
                        } while (!quit);
                        len = 0;
                        fp->line_pos = 0;
                        fp->line_num++;
                        nws = 0;
                    } else {
                        for (;;) {
                            chr = NuGetChar(fp);
                            switch (chr) {
                                case '\r':
                                    NuGetChar(fp);
                                case '\n':
                                case '\0':
                                    fp->lbuff[len] = '\0';
                                    return len;
                            }
                        }
                    }
                    break;
                }
            default:
                nws = 1;
            case '\t':
            case ' ':
                fp->lbuff[len & 0x1ff] = chr;
                len++;
                break;
        }
    }
}

int NuFParGetWordW(NUFPAR *fp) {
    NUWCHAR *lbuff;
    NUWCHAR *wbuff;
    int len;
    int inquotes;
    NUWCHAR chr;

    lbuff = (NUWCHAR *)fp->lbuff;
    wbuff = (NUWCHAR *)fp->wbuff;
    len = 0;
    inquotes = 0;
    old_line_pos = fp->line_pos;
    while (lbuff[fp->line_pos & 0xff] != 0) {
        chr = lbuff[fp->line_pos];
        if (fp->seperator_tokens != NULL && !inquotes && NuStrChr(fp->seperator_tokens, chr) != NULL) {
            if (len == 0) {
                wbuff[len] = chr;
                len++;
                fp->line_pos++;
            }
            wbuff[len & 0xff] = 0;
            return len;
        }
        if (fp->SeperatorList != NULL && !inquotes && NuStrChr(fp->SeperatorList, chr) != NULL) {
            chr = ' ';
        }
        switch (chr & 0xff) {
            case ' ':
            case ',':
            case '\t':
                if (!inquotes) {
                    if (len != 0) {
                        wbuff[len & 0xff] = 0;
                        return len;
                    }
                    break;
                }
            default:
                if (chr == '"') {
                    if (inquotes && lbuff[fp->line_pos + 1] == '"') {
                        wbuff[len & 0xff] = chr;
                        len++;
                        fp->line_pos++;
                    } else {
                        inquotes = 1 - inquotes;
                    }
                } else {
                    wbuff[len & 0xff] = chr;
                    len++;
                }
                break;
        }
        fp->line_pos++;
    }
    wbuff[len & 0xff] = 0;
    return len;
}

int NuFParGetWord(NUFPAR *fp) {
    int len;
    int inquotes;
    int foundquotes;
    char chr;

    foundquotes = 0;
    if (fp->unicode) {
        return NuFParGetWordW(fp);
    }
    len = 0;
    inquotes = 0;
    old_line_pos = fp->line_pos;
    while (fp->lbuff[fp->line_pos & 0x1ff] != '\0') {
        chr = fp->lbuff[fp->line_pos];
        if (fp->seperator_tokens != NULL && !inquotes && NuStrChr(fp->seperator_tokens, chr) != NULL) {
            if (len == 0) {
                fp->wbuff[len] = chr;
                len++;
                fp->line_pos++;
            }
            fp->wbuff[len & 0x1ff] = '\0';
            return len;
        }
        if (fp->SeperatorList != NULL && !inquotes && NuStrChr(fp->SeperatorList, chr) != NULL) {
            chr = ' ';
        }
        switch (chr) {
            case ' ':
            case ',':
            case '\t':
                if (!inquotes) {
                    if (len != 0) {
                        fp->wbuff[len & 0x1ff] = '\0';
                        return len;
                    }
                    break;
                }
            default:
                if (chr == '"') {
                    inquotes = 1 - inquotes;
                    foundquotes = 1;
                } else {
                    fp->wbuff[len & 0x1ff] = chr;
                    len++;
                }
                break;
        }
        fp->line_pos++;
        if (foundquotes && !inquotes && len == 0) {
            break;
        }
    }
    fp->wbuff[len & 0x1ff] = '\0';
    return len;
}

int NuFParGetInt(NUFPAR *fp) {
    char twbuff[64];

    NuFParGetWord(fp);
    if (fp->unicode) {
        NuUnicodeToAscii(twbuff, (NUWCHAR16 *)fp->wbuff);
    } else {
        NuStrCpy(twbuff, fp->wbuff);
    }
    if (twbuff[0] != '\0') {
        if (twbuff[0] == '$') {
            return NuHexStringToI(twbuff + 1);
        } else if (twbuff[0] == '0' && (twbuff[1] == 'x' || twbuff[1] == 'X')) {
            return NuHexStringToI(twbuff + 2);
        } else {
            return NuAToI(twbuff);
        }
    } else {
        return 0;
    }
}

float NuFParGetFloat(NUFPAR *fp) {
    char twbuff[64];

    NuFParGetWord(fp);
    if (fp->unicode) {
        NuUnicodeToAscii(twbuff, (NUWCHAR16 *)fp->wbuff);
    } else {
        NuStrCpy(twbuff, fp->wbuff);
    }
    if (twbuff[0] != '\0') {
        return NuAToF(twbuff);
    }
    return 0.0f;
}

int NuFParPushCom(NUFPAR *fp, NUFPCOMJMP *jmp) {
    if (fp->compos >= 7) {
        return -1;
    }
    fp->compos++;
    fp->comstack.jmp[fp->compos] = jmp;
    return fp->compos;
}

int NuFParPushComCTX(NUFPAR *fp, NUFPCOMJMPCTX *jmp) {
    if (fp->compos >= 7) {
        return -1;
    }
    fp->compos++;
    fp->comstack.jmp_ctx[fp->compos] = jmp;
    return fp->compos;
}

void NuFParPopCom(NUFPAR *fp) {
    if (fp->compos >= 0) {
        fp->compos--;
    }
}

int NuFParInterpretWord(NUFPAR *fp) {
    int ix;
    char twbuff[64];

    if (fp->unicode) {
        NuUnicodeToAscii(twbuff, (NUWCHAR16 *)fp->wbuff);
    } else {
        NuStrCpy(twbuff, fp->wbuff);
    }
    if (twbuff[0] == '\0') {
        return 0;
    }
    if (twbuff[0] == ';') {
        return 0;
    }
    if (fp->compos >= 0) {
        for (ix = 0; fp->comstack.jmp[fp->compos][ix].fname != NULL; ix++) {
            if (NuStrICmp(fp->comstack.jmp[fp->compos][ix].fname, twbuff) == 0) {
                fp->comstack.jmp[fp->compos][ix].func(fp);
                return 1;
            }
        }
    }
    if (fnInterpreterError != NULL) {
        fnInterpreterError(fp);
    }
    return 0;
}

int NuFParInterpretWordCTX(NUFPAR *fp, void *ctx) {
    int ix;
    char twbuff[64];

    if (fp->unicode) {
        NuUnicodeToAscii(twbuff, (NUWCHAR16 *)fp->wbuff);
    } else {
        NuStrCpy(twbuff, fp->wbuff);
    }
    if (twbuff[0] == '\0') {
        return 0;
    }
    if (twbuff[0] == ';') {
        return 0;
    }
    if (fp->compos >= 0) {
        for (ix = 0; fp->comstack.jmp_ctx[fp->compos][ix].fname != NULL; ix++) {
            if (NuStrICmp(fp->comstack.jmp_ctx[fp->compos][ix].fname, twbuff) == 0) {
                fp->comstack.jmp_ctx[fp->compos][ix].func(fp, ctx);
                return 1;
            }
        }
    }
    if (fnInterpreterError != NULL) {
        fnInterpreterError(fp);
    }
    return 0;
}

void NuFParSuspend(NUFPAR *fp) {
    if (fp->fh > 0x400 && fp->fh < 0x800) {
        return;
    }
    NuFileClose(fp->fh);
    fp->fh = 0;
}

static __inline void NuFreeFPar(NUFPAR *fp) {
    fp->fbuff = NULL;
}

void NuFParResume(NUFPAR *fp) {
    if (fp->fh > 0x400 && fp->fh < 0x800) {
        return;
    }
    fp->fh = NuFileOpen(fp->fname, NUFILE_READ);
    NuFileSeek(fp->fh, fp->cpos, 0);
    fp->buffend = fp->cpos - 1;
}

static NUFPAR *NuAllocFPar(void) {
    int n;

    if (fpars == NULL) {
        fpars = g_unk033b7cc0;
        memset(fpars, 0, sizeof(g_unk033b7cc0));
        fparbuffers = g_unk033b3cb8;
    }
    for (n = 0; n < 4; n++) {
        if (fpars[n].fbuff == NULL) {
            memset(&fpars[n], 0, sizeof(NUFPAR));
            fpars[n].fbuff = &fparbuffers[n * 0x1000];
            memset(fpars[n].fbuff, 0, 0x1000);
            return &fpars[n];
        }
    }
    return NULL;
}

__inline void NuFParClose(NUFPAR *fp) {
    NuFreeFPar(fp);
}

NUFPAR *NuFParOpen(NUFILE fh) {
    NUWCHAR ch;
    unsigned char cha;
    NUFPAR *fp;

    fp = NuAllocFPar();
    if (fp != NULL) {
        fp->fh = fh;
        fp->buffend = -1;
        fp->line_num = -1;
        fp->compos = -1;
        fp->SeperatorList = NULL;
        fp->seperator_tokens = NULL;
        ch = NuFileReadWChar(fh);
        fp->unicode = 0;
        fp->utf8 = 0;
        if (ch == 0xfffe) {
            fp->unicode = 2;
        } else if (ch == 0xfeff) {
            fp->unicode = 1;
        } else if (ch == 0xbbef) {
            cha = NuFileReadChar(fh);
            if (cha == 0xbf) {
                fp->utf8 = 1;
            }
        } else if (ch == 0xefbb) {
            cha = NuFileReadChar(fh);
            if (cha == 0xbf) {
                fp->utf8 = 2;
            }
        }
        if (!fp->unicode && !fp->utf8) {
            NuFileSeek(fh, 0, 0);
        }
        fp->size = NuFileOpenSize(fh);
    }
    return fp;
}

void NuFParDestroy(NUFPAR *fp) {
    NUFILE fh = fp->fh;

    NuFParClose(fp);
    NuFileClose(fh);
}

NUFPAR *NuFParCreate(char *fname) {
    NUFILE fh;
    NUFPAR *fp;

    if (NuFileExists(fname)) {
        fh = NuFileOpen(fname, NUFILE_READ);
        if (fh != 0) {
            fp = NuFParOpen(fh);
            if (fp != NULL) {
                NuStrCpy(fp->fname, fname);
                return fp;
            }
            NuFileClose(fh);
        }
    }
    return NULL;
}

NUFPAR *NuFParCreateMem(char *name, void *start, int size) {
    NUFILE fh;
    NUFPAR *fp;

    if (size != 0 && start != NULL) {
        fh = NuMemFileOpen(start, size, NUFILE_READ);
        if (fh != 0) {
            fp = NuFParOpen(fh);
            if (fp != NULL) {
                NuStrCpy(fp->fname, name);
                return fp;
            }
            NuFileClose(fh);
        }
    }
    return NULL;
}
