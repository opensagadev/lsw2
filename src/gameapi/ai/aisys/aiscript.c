// from matohero src/gameapi/ai/aisys/aiscript.c
#include "nu2api/nucore/nufpar.h"
#include "gameapi/ai/aisys/aisys.h"

AISTATE *AIStateFind(char *name, AISCRIPT *aiscript) {
    AISTATE *aistate = (AISTATE *)NuListGetHead(&aiscript->states);

    if (name != NULL) {
        for (; aistate != NULL; aistate = (AISTATE *)NuListGetNext(&aiscript->states, &aistate->lnk)) {
            if (NuStrICmp(name, aistate->name) == 0) {
                return aistate;
            }
        }
    }
    return NULL;
}

AISCRIPT *AIScriptFind(AISYS *aisys, char *name, int can_use_default, int look_on_level_list, int look_on_global_list) {
    AISCRIPT *aiscript;

    if (name != NULL) {
        if (look_on_level_list && aisys != NULL) {
            for (aiscript = (AISCRIPT *)NuListGetHead(&aisys->aiscripts); aiscript != NULL;
                 aiscript = (AISCRIPT *)NuListGetNext(&aisys->aiscripts, &aiscript->lnk)) {
                if (NuStrICmp(name, aiscript->name) == 0) {
                    return aiscript;
                }
            }
        }
        if (look_on_global_list) {
            for (aiscript = (AISCRIPT *)NuListGetHead(&global_aiscripts); aiscript != NULL;
                 aiscript = (AISCRIPT *)NuListGetNext(&global_aiscripts, &aiscript->lnk)) {
                if (NuStrICmp(name, aiscript->name) == 0) {
                    return aiscript;
                }
            }
        }
    }
    if (can_use_default) {
        for (aiscript = (AISCRIPT *)NuListGetHead(&global_aiscripts); aiscript != NULL;
             aiscript = (AISCRIPT *)NuListGetNext(&global_aiscripts, &aiscript->lnk)) {
            if (NuStrICmp("default", aiscript->name) == 0) {
                return aiscript;
            }
        }
    }
    return NULL;
}

extern int ExpressionRequiredNameLookup;
extern int ExpressionNameLookupFailed;

int AiParseExpressionNameLoopup(char *varname, float *f, int *i) {
    float param;

    ExpressionRequiredNameLookup = 1;
    ExpressionNameLookupFailed = 1;
    param = 0.0f;
    if (GameParamToFloatFn != NULL) {
        if (GameParamToFloatFn(NULL, NULL, varname, &param)) {
            ExpressionNameLookupFailed = 0;
        }
    }
    if (f != NULL) {
        *f = param;
    }
    if (i != NULL) {
        *i = (int)param;
    }
    return 0;
}

extern int AiParseExpressionFailed;

float AiParseExpression(char *arg) {
    float val;

    ExpressionRequiredNameLookup = 0;
    ExpressionNameLookupFailed = 0;
    AiParseExpressionFailed = 0;
    val = NuRDPFVar(arg, AiParseExpressionNameLoopup);
    if (ExpressionNameLookupFailed) {
        AiParseExpressionFailed = 1;
    }
    return val;
}

int AIScriptSetStateByName(AISCRIPTPROCESS *processor, char *name) {
    AISTATE *aistate;

    if (name != NULL && processor != NULL && processor->aiscript != NULL) {
        aistate = AIStateFind(name, processor->aiscript);
        if (aistate != NULL) {
            AIScriptSetState(processor, aistate);
            return 1;
        }
    }
    return 0;
}

float AIParamToFloat(AISCRIPTPROCESS *processor, char *param) {
    char *c;
    int ix;

    if (param != NULL) {
        if (processor != NULL) {
            c = NuStrIStr(param, "param");
            if (c != NULL) {
                ix = NuAToI(c);
                if (ix >= 0 && ix < 4) {
                    return processor->scriptparams[ix];
                }
            } else if (processor->aiscript != NULL) {
                for (ix = 0; ix < 4; ix++) {
                    if (processor->aiscript->scriptparams[ix].name != NULL &&
                        NuStrICmp(processor->aiscript->scriptparams[ix].name, param) == 0) {
                        return processor->scriptparams[ix];
                    }
                }
            }
        }
        return NuAToF(param);
    }
    return 0.0f;
}

extern AISCRIPTPROCESS *AiEvalExpressionProcessor;
extern AIPACKET *AiEvalExpressionPacket;
int AiEvalExpressionNameLoopup(char *varname, float *f, int *i);

float AIParamToFloatEx(AIPACKET *ai, AISCRIPTPROCESS *processor, char *param) {
    char *c;
    int isnumber;
    float val;

    isnumber = 1;
    for (c = param; *c != 0; c++) {
        if (*c < -0x2d || *c > '9' || *c == '/') {
            isnumber = 0;
            break;
        }
    }
    if (isnumber) {
        return NuAToF(param);
    }
    AiEvalExpressionProcessor = processor;
    AiEvalExpressionPacket = ai;
    val = NuRDPFVar(param, AiEvalExpressionNameLoopup);
    AiEvalExpressionProcessor = NULL;
    return val;
}

void AIPathBlockConnection(AIPATH *path, char *from, char *to, int block) {
    AIPATHNODE *fromnode;
    AIPATHNODE *tonode;
    AIPATHCNX *cnx;
    unsigned int tix;
    int dir;
    int i;

    if (path != NULL && from != NULL && to != NULL) {
        fromnode = AIPathFindNode(NULL, path, from);
        tonode = AIPathFindNode(NULL, path, to);
        if (fromnode != NULL && tonode != NULL) {
            tix = tonode - path->nodes;
            for (i = 0; i < fromnode->ncnx; i++) {
                if (fromnode->cnxs[i]->ix[0] == tix) {
                    dir = 1;
                    goto found;
                }
                if (fromnode->cnxs[i]->ix[1] == tix) {
                    dir = 0;
                    goto found;
                }
            }
            return;
        found:
            cnx = fromnode->cnxs[i];
            if (cnx != NULL) {
                if (block) {
                    cnx->flags[dir] |= 0x80000000;
                    return;
                }
                cnx->flags[dir] &= 0x7fffffff;
            }
        }
    }
}

#include "nu2api/nucore/nufilepak.h"
int sprintf(char *buffer, const char *format, ...);

void AIScriptLoadAll(char *path, VARIPTR *endbuff, VARIPTR *buff, AISYS *aisys) {
    VARIPTR ptr;
    void *pakfile = NULL;
    char tbuf[128];
    int size;

    ptr = *buff;
    if (ai_usepackfile) {
        sprintf(tbuf, "%s\\ai.pak", path);
        size = NuFileSize(tbuf);
        if (size > 0) {
            ptr.intaddr = buff->intaddr - ((size + 0x10) & ~0xf);
            pakfile = NuFilePakLoad(tbuf, &ptr, *buff, 0x10);
        }
    }
    AIScriptLoadAllPakFile(pakfile, path, endbuff, &ptr, aisys);
}

int AIScriptSetBaseScriptStateByName(AISCRIPTPROCESS *processor, char *name) {
    AISTATE *aistate;

    if (name != NULL && processor != NULL && processor->aiscript != NULL) {
        aistate = AIStateFind(name, processor->base_aiscript);
        if (aistate != NULL) {
            if (processor->aiscript == processor->base_aiscript) {
                AIScriptSetState(processor, aistate);
                return 1;
            }
            AIScriptProcessorInit(NULL, NULL, processor, NULL, NULL, NULL, 0, processor->base_aiscript, aistate);
            processor->nactive_refscripts = 0;
            return 1;
        }
    }
    return 0;
}
