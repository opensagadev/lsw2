// from matohero src/gameapi/ai/aisys/aisys.c
#include "gameapi/ai/aisys/aisys.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nu3d/nuspecial.h"
#include "gameapi/edtools/edfile.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvu0.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nuplane.h"
#include "nu2api/nucore/nufilepak.h"
#include "nu2api/numath/nurand.h"
#include <stdlib.h>
#include <float.h>
#include <string.h>
#include <stdio.h>

int ai_usepackfile = 1;

AIANTINODE dynamic_antinodes[16];

FINDALTERNATIVESPECIALOBJECT *FindAlternativeSpecialObjectFn;

int AIScriptSetInterrupt(AISCRIPTPROCESS *pProcessor, unsigned char uPriority, unsigned char uID, char *pcStateName, float fTime) {
    AISTATE *pState;

    if (uPriority >= pProcessor->interrupt_priority) {
        pState = AIStateFind(pcStateName, pProcessor->aiscript);
        if (pState != NULL) {
            pProcessor->interrupt_priority = uPriority;
            pProcessor->interrupt_id = uID;
            pProcessor->interrupt_timer = fTime;
            pProcessor->interrupt_state = pState;
            return 1;
        }
    }
    return 0;
}

/* Cancel the interrupt if it is the one named. */
void AIScriptClearInterrupt(AISCRIPTPROCESS *pProcessor, char *pcStateName) {
    if (pProcessor->interrupt_state != NULL) {
        if (NuStrCmp(pcStateName, pProcessor->interrupt_state->name) == 0) {
            pProcessor->interrupt_priority = 0;
            pProcessor->interrupt_id = 0;
            pProcessor->interrupt_timer = 0.0f;
            pProcessor->interrupt_state = NULL;
        }
    }
}

/* Carve size bytes (16-aligned) off the buffer, or NULL if it doesn't fit. */
__inline void *AISysBufferAlloc(VARIPTR *buff, VARIPTR *endbuff, int size) {
    void *ret = NULL;

    if (buff != NULL && endbuff != NULL) {
        if (buff->intaddr + size < endbuff->intaddr) {
            ret = (void *)((buff->intaddr + 0xf) & ~0xf);
            buff->intaddr = ((buff->intaddr + 0xf) & ~0xf) + size;
        }
    }
    return ret;
}

/* Make the path called pathname (or the first, if NULL) the level path; 1 if it changed. */
int AISysSetLevelPath(AISYS *aisys, char *pathname) {
    AIPATH *newpath;
    int i;

    if (aisys != NULL && aisys->aipathsys != NULL) {
        if (pathname != NULL) {
            for (i = 0; i < aisys->aipathsys->npaths; i++) {
                if (NuStrICmp(aisys->aipathsys->paths[i]->name, pathname) == 0) {
                    newpath = aisys->aipathsys->paths[i];
                    goto found;
                }
            }
            return 0;
        }
        newpath = aisys->aipathsys->paths[0];
    found:
        if (newpath != NULL && newpath != aisys->aipathsys->levelpath) {
            aisys->aipathsys->levelpath = newpath;
            return 1;
        }
    }
    return 0;
}

/* Claim a free formation group. */
AIGROUP *CreateAIGroup(AISYS *aisys, int nacross, float xspacing, float zspacing, float maxspeed) {
    AIGROUP *group;
    int i;

    if (aisys != NULL && nacross != 0) {
        group = aisys->groups;
        for (i = 0; i < 16; i++, group++) {
            if (!group->used) {
                aisys->groups[i].used = 1;
                group->xspacing = xspacing;
                group->zspacing = zspacing;
                group->maxspeed = maxspeed;
                group->nacross = nacross;
                group->in_formation = 0;
                return group;
            }
        }
    }
    return NULL;
}

void DestroyAIGroup(AIGROUP *group) {
    if (group != NULL) {
        memset(group, 0, sizeof(AIGROUP));
    }
}

/* Per-frame update of the AI system: move the antinodes and locators that ride moving
 * platforms, and let finished groups respawn. */
void AISysProcess(AISYS *aisys, APIOBJECT *player, APIOBJECT *player2) {
    AIGROUP *group;
    AIANTINODE *antinode;
    AILOCATOR *locator;
    AIPATHNODE *node1;
    AIPATHNODE *node2;
    int i;
    NUMTX *mtx;
    NUVEC dir;
    NUVEC dir_001;
    NUVEC v = {0.0f, 0.0f, 1.0f};
    NUVEC nrm;
    NUVEC dp;
    float f;
    float temp;
    int ang;

    if (aisys != NULL) {
        aisys->player = player;
        aisys->player2 = player2;
        for (i = 0; i < aisys->nantinodes + 16; i++) {
            if (i < aisys->nantinodes) {
                antinode = &aisys->antinodes[i];
            } else {
                antinode = &dynamic_antinodes[i - aisys->nantinodes];
            }
            if (antinode->on_platform) {
                if (FindAlternativeSpecialObjectFn != NULL && !NuSpecialGetVisibilityFn(&antinode->platform)) {
                    FindAlternativeSpecialObjectFn(aisys, &antinode->platform);
                }
                if (NuSpecialGetVisibilityFn(&antinode->platform)) {
                    mtx = NuSpecialGetDrawMtx(&antinode->platform);
                    NuVecMtxTransform(&antinode->p, &antinode->spos, mtx);
                    antinode->miny = antinode->dminy + antinode->p.y;
                    antinode->maxy = antinode->dmaxy + antinode->p.y;
                    if (antinode->type != AIANTINODE_CIRCLE) {
                        NuVecMtxRotate(&dir, &v, mtx);
                        antinode->roty = NuAtan2D(dir.x, dir.z);
                        antinode->roty = NuAngAdd(antinode->roty, antinode->sroty);
                    }
                }
            }
        }
        locator = aisys->locators;
        for (i = 0; i < aisys->nlocators; i++, locator++) {
            if ((locator->pathinfo.path->nodes[locator->pathinfo.cnx->ix[0]].flags & 2) ||
                (locator->pathinfo.path->nodes[locator->pathinfo.cnx->ix[1]].flags & 2)) {
                node1 = &locator->pathinfo.path->nodes[locator->pathinfo.cnx->ix[0]];
                node2 = &locator->pathinfo.path->nodes[locator->pathinfo.cnx->ix[1]];
                NuVecSub(&nrm, &node2->p, &node1->p);
                NuVecNorm(&dp, &nrm);
                if (locator->pathinfo.dist > 1.0f) {
                    f = node2->r;
                } else if (locator->pathinfo.dist < 0.0f) {
                    f = node1->r;
                } else {
                    f = (1.0f - locator->pathinfo.dist) * node1->r + node2->r * locator->pathinfo.dist;
                }
                temp = dp.x;
                dp.x = dp.z * f;
                dp.z = -(temp * f);
                locator->pos = node1->p;
                NuVecScale(&dir_001, &nrm, locator->pathinfo.dist);
                NuVecAdd(&locator->pos, &locator->pos, &dir_001);
                NuVecScale(&dir_001, &dp, locator->pathinfo.width);
                NuVecAdd(&locator->pos, &locator->pos, &dir_001);
                ang = (int)(NuAtan2(nrm.x, nrm.z) * 10430.378f);
                locator->roty = NuAngAdd(ang, locator->pathroty);
            }
        }
        group = aisys->groups;
        for (i = 0; i < 16; i++, group++) {
            if (group->used) {
                if (group->alive) {
                    group->can_respawn = 0;
                } else {
                    group->can_respawn = 1;
                }
            }
        }
    }
}

AILOCATOR *AIPathFindLocator(AISYS *aisys, char *name) {
    int i;

    if (aisys != NULL) {
        for (i = 0; i < aisys->nlocators; i++) {
            if (NuStrICmp(aisys->locators[i].name, name) == 0) {
                return &aisys->locators[i];
            }
        }
    }
    return NULL;
}

AIAREA *AISysFindArea(AISYS *aisys, char *name) {
    AIAREA *aiarea;
    int i;

    if (aisys != NULL) {
        for (i = 0; i < aisys->nareas; i++) {
            aiarea = &aisys->areas[i];
            if (NuStrICmp(name, aiarea->name) == 0) {
                return aiarea;
            }
        }
    }
    return NULL;
}

AIPATH *AISysFindPath(AISYS *aisys, char *name) {
    int i;

    if (aisys != NULL && aisys->aipathsys != NULL) {
        for (i = 0; i < aisys->aipathsys->npaths; i++) {
            if (NuStrICmp(aisys->aipathsys->paths[i]->name, name) == 0) {
                return aisys->aipathsys->paths[i];
            }
        }
    }
    return NULL;
}

/* Find a node of a path (the level path by default) by name. */
AIPATHNODE *AIPathFindNode(AISYS *aisys, AIPATH *path, char *name) {
    int i;

    if (path == NULL) {
        if (aisys != NULL && aisys->aipathsys != NULL && aisys->aipathsys->npaths != 0) {
            path = aisys->aipathsys->levelpath;
        }
    }
    if (path != NULL) {
        for (i = 0; i < path->nnodes; i++) {
            if (path->nodes[i].name != NULL && NuStrICmp(path->nodes[i].name, name) == 0) {
                return &path->nodes[i];
            }
        }
    }
    return NULL;
}

/* Find the connection joining two named nodes, and whether it runs from the first to the
 * second (*dir = 1). */
AIPATHCNX *AIPAthFindPathCnx(AISYS *aisys, AIPATH *path, char *from, char *to, int *dir) {
    AIPATHNODE *nodefrom;
    AIPATHNODE *nodeto;
    int i;
    int toix;

    if (path == NULL) {
        if (aisys != NULL && aisys->aipathsys != NULL && aisys->aipathsys->npaths != 0) {
            path = aisys->aipathsys->levelpath;
        }
    }
    if (path != NULL) {
        nodefrom = AIPathFindNode(aisys, path, from);
        nodeto = AIPathFindNode(aisys, path, to);
        if (nodefrom != NULL && nodeto != NULL && nodefrom != nodeto) {
            toix = (int)(nodeto - path->nodes);
            for (i = 0; i < nodefrom->ncnx; i++) {
                if (nodefrom->cnxs[i]->ix[0] == toix) {
                    *dir = 1;
                    return nodefrom->cnxs[i];
                }
                if (nodefrom->cnxs[i]->ix[1] == toix) {
                    *dir = 0;
                    return nodefrom->cnxs[i];
                }
            }
        }
    }
    return NULL;
}

#define WC_FOUND()                                                                                                                         \
    do {                                                                                                                                   \
        if (pathinfo != NULL) {                                                                                                            \
            pathinfo->dir = 0;                                                                                                             \
            pathinfo->cnx = cnx;                                                                                                           \
            pathinfo->onpath = 1;                                                                                                          \
            pathinfo->narrow_path = narrow_path;                                                                                           \
            pathinfo->dist = rotdp.z / cnx->xzdist;                                                                                        \
            pathinfo->width = rotdp.x;                                                                                                     \
        }                                                                                                                                  \
        return 1;                                                                                                                          \
    } while (0)

/* Where the right-hand edges of two connections meeting at node2 cross, rounding the
 * corner for a character of apiobj's size; 1 and *intersection if they do. */

typedef int AIFORMATIONMOVEFN(AIGROUP *group, AIROW *row, AIROW *leadrow, APIOBJECT *leader);

/* Empty the message system's pool and put every message back on the free list. */
void ResetAIMessageSys(AIMESSAGESYS *sys) {
    int i;

    if (sys != NULL) {
        memset(&sys->free_messages, 0, sizeof(NULISTHDR));
        memset(&sys->used_messages, 0, sizeof(NULISTHDR));
        memset(sys->message_array, 0, sys->nmessages * sizeof(AIMESSAGE));
        for (i = 0; i < sys->nmessages; i++) {
            NuListAppend(&sys->free_messages, &sys->message_array[i].lnk);
        }
    }
}

/* Find the message called name (or take message as given); if there is none, claim a
 * free one and name it. NULL if the pool is empty. */
AIMESSAGE *CheckAIMessage(AIMESSAGESYS *sys, char *name, AIMESSAGE *message) {
    AIMESSAGE *lmessage;

    lmessage = NULL;
    if (sys != NULL) {
        if (message != NULL) {
            lmessage = message;
        } else if (name != NULL) {
            for (message = (AIMESSAGE *)NuListGetHead(&sys->used_messages); message != NULL;
                 message = (AIMESSAGE *)NuListGetNext(&sys->used_messages, &message->lnk)) {
                if (NuStrNICmp(name, message->name, 32) == 0) {
                    lmessage = message;
                    break;
                }
            }
        }
        if (lmessage == NULL) {
            lmessage = (AIMESSAGE *)NuListGetHead(&sys->free_messages);
            if (lmessage != NULL) {
                NuListRemove(&sys->free_messages, &lmessage->lnk);
                NuListAppend(&sys->used_messages, &lmessage->lnk);
                NuStrNCpy(lmessage->name, name, 32);
            }
        }
    }
    return lmessage;
}

/* Load a level's AI: its ai.pak into the end of the buffer if there is one, then the AI
 * data from the pak or the loose files. */
AISYS *AISysLoad(VARIPTR *buff, VARIPTR *endbuff, int buffsize, NUGSCN *scene, char *levpath, char *levname, char *foldername) {
    char path[128];
    VARIPTR pakbuff;
    void *pakfile;
    int size;

    pakbuff = *endbuff;
    pakfile = NULL;
    if (ai_usepackfile) {
        sprintf(path, "levels\\%s\\%s\\ai.pak", levpath, foldername);
        size = NuFileSize(path);
        if (size > 0) {
            pakbuff.intaddr = endbuff->intaddr - ((size + 0x10) & ~0xf);
            pakfile = NuFilePakLoad(path, &pakbuff, *endbuff, 0x10);
        }
    }
    return AISysLoadPakFile(pakfile, buff, endbuff, buffsize, scene, levpath, levname, foldername);
}

/* Make a message system with room for nmessages, out of the buffer. */
AIMESSAGESYS *CreateAIMessageSys(VARIPTR *buff, VARIPTR *endbuff, int nmessages) {
    AIMESSAGESYS *sys;

    sys = AISysBufferAlloc(buff, endbuff, sizeof(AIMESSAGESYS));
    if (sys != NULL) {
        memset(sys, 0, sizeof(AIMESSAGESYS));
        sys->message_array = AISysBufferAlloc(buff, endbuff, nmessages * sizeof(AIMESSAGE));
        if (sys->message_array != NULL) {
            sys->nmessages = nmessages;
            ResetAIMessageSys(sys);
        }
    }
    return sys;
}

/* Set the value of the message called name (making it if need be). */
AIMESSAGE *SetAIMessage(AIMESSAGESYS *sys, char *name, float val, AIMESSAGE *message) {
    AIMESSAGE *lmessage;

    lmessage = CheckAIMessage(sys, name, message);
    if (lmessage != NULL) {
        lmessage->val = val;
    }
    return lmessage;
}
