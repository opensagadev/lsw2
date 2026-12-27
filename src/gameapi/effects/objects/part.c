// from matohero src/gameapi/effects/objects/part.c
#include "gameapi/effects/objects/part.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nutrig.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gamelib/edbits.h"
#include "gameapi/gamelib/NewTerrain.h"
#include <string.h>

int MAXPARTS = 32;

int i_part = -1;

static float PARTTIME = 0.1f;

static float STOPBOUNCEMOMENTUM = 0.1f;

float PARTSCALEUPTIME = 0.5f;

unsigned int partseed = 0x5c0999;

float partglobaltime;

int part_types_used;

int part_emits_used;

int part_page_on[8];

PART_TYPEDESC part_types[MAX_PART_TYPES];

PART *Part;

NUGSCN *part_page_scene[8];

int part_platimpactcnt;

PART_EMITDESC part_emits[MAX_PART_EMITS];

int part_page_used[8];

short part_platimpactlist[4];

/* Clears every part. */
void ResetParts(void) {
    if (Part != NULL) {
        memset(Part, 0, MAXPARTS * sizeof(PART));
    }
    i_part = 0;
}

/* Sets up the part array in the buffer and clears the types and emitters. */
void InitParts(int maxparts, VARIPTR *ptr, VARIPTR *endptr) {
    int i;
    int j;

    MAXPARTS = maxparts;
    ptr->intaddr = (ptr->intaddr + 15) & ~15;
    Part = (PART *)ptr->intaddr;
    ptr->intaddr += MAXPARTS * sizeof(PART);
    if (Part != NULL) {
        memset(Part, 0, MAXPARTS * sizeof(PART));
    }
    i_part = 0;
    memset(part_types, 0, sizeof(part_types));
    for (i = 0; i < MAX_PART_TYPES; i++) {
        for (j = 0; j < 8; j++) {
            part_types[i].object[j] = -1;
            part_types[i].objectscene[j] = -1;
        }
    }
    memset(part_emits, 0, sizeof(part_emits));
    part_types_used = 0;
    for (i = 0; i < MAX_PART_EMITS; i++) {
        part_emits[i].type = -1;
    }
    part_emits_used = 0;
    for (i = 0; i < 8; i++) {
        part_page_used[i] = 0;
        part_page_on[i] = 0;
    }
    part_platimpactcnt = 0;
}

/* Gives a part two random axes to spin about and their speeds. */
void NewPartRotation(PART *part) {
    int i;

    for (i = 0; i < 2; i++) {
        do {
            part->rotate_axis[i] = (NuRandIntSeeded(&partseed) % 0xffff) / 0x5555 + 1;
        } while (i == 1 && part->rotate_axis[1] == part->rotate_axis[0]);
        part->rotate_speed[i] = (int)((NuRandFloatSeeded(&partseed) * 2.0f - 1.0f) * 65536.0f);
    }
}

/* Gives a part random spin speeds about all three axes. */
void NewPartOrderedRotation(PART *part) {
    part->rotate_speed_x = (int)((NuRandFloatSeeded(&partseed) * 2.0f - 1.0f) * (float)part->rotate_variation_x) + part->rotate_x;
    part->rotate_speed_y = (int)((NuRandFloatSeeded(&partseed) * 2.0f - 1.0f) * (float)part->rotate_variation_y) + part->rotate_y;
    part->rotate_speed_z = (int)((NuRandFloatSeeded(&partseed) * 2.0f - 1.0f) * (float)part->rotate_variation_z) + part->rotate_z;
}

/* Winds the emitters' times back so partglobaltime stays small. */
void PartTimeSlip(void) {
    int i;

    for (i = 0; i < MAX_PART_EMITS; i++) {
        if (part_emits[i].type != -1) {
            part_emits[i].lastemit -= 800.0f;
            part_emits[i].ontime -= 800.0f;
            part_emits[i].offtime -= 800.0f;
        }
    }
    partglobaltime -= 800.0f;
}

/* Ends a part: frees its debris and light and calls its kill function. */
void KillPart(PART *part, int mode) {
    int key;

    if (part->active) {
        part->active = 0;
        if ((part->flags & 0x20000) && part->gdeb_emitter != NULL) {
            DebFreeInstantly(part->gdeb_emitter);
        }
        if (part->gdeb_light != NULL) {
            rtlDynamicFree(*part->gdeb_light);
            *part->gdeb_light = -1;
        }
        if (part->gdeb_die != -1) {
            key = -1;
            AddFiniteShotDebrisEffect(&key, part->gdeb_die, (NUVEC *)&part->mtx._30, 1);
        }
        if (part->KillFn != NULL) {
            part->KillFn(part, mode);
        }
    }
}

/* Moves an emitter to a random point in its on/off cycle (plus an offset). */
void PARTStartOffset(int key, float offset) {
    PART_TYPEDESC *pt;
    PART_EMITDESC *pe;
    float looptime;
    float lastloop;
    float emitival;

    if (key == -1) {
        return;
    }
    pe = &part_emits[key];
    if (pe->type == -1) {
        return;
    }
    pt = &part_types[pe->type];
    if (pt->ival_on_ran == 0.0f && pt->ival_off_ran == 0.0f) {
        looptime = pt->ival_on + pt->ival_off;
        looptime = (float)(int)(partglobaltime / looptime) * looptime;
        looptime = looptime + offset;
        pe->ontime = looptime;
        pe->offtime = looptime + pt->ival_on;
        if (partglobaltime > looptime) {
            do {
                if (!(partglobaltime > pe->offtime)) {
                    break;
                }
                if (pe->ontime >= pe->offtime) {
                    pe->offtime = pt->ival_on + pe->ontime;
                } else {
                    pe->ontime = pt->ival_off + pe->offtime;
                }
            } while (partglobaltime > pe->ontime);
        }
    } else {
        pe->ontime = partglobaltime;
        pe->offtime = NuRandFloatSeeded(&partseed) * pt->ival_on_ran + pt->ival_on + pe->ontime;
    }
    emitival = 1.0f / pt->persec;
    if (pe->offtime < partglobaltime) {
        pe->lastemit = pe->ontime - emitival;
    } else {
        pe->lastemit = (float)(int)(partglobaltime / emitival) * emitival;
    }
    pe->birth = partglobaltime;
}

/* The index of the effect type with this name (-1 if none). */
int PARTLookupType(char *name) {
    int i;

    if (name == NULL || name[0] == 0) {
        return -1;
    }
    for (i = 0; i < MAX_PART_TYPES; i++) {
        if (NuStrNICmp(name, part_types[i].id, 16) == 0) {
            return i;
        }
    }
    return -1;
}

/* Like PARTLookupType, but only among the types of one page (or the shared page 0). */
int PARTLookupTypePageOnly(char *name, int page) {
    int i;

    if (name == NULL || name[0] == 0) {
        return -1;
    }
    if (page >= 1 && page < 8) {
        for (i = 0; i < MAX_PART_TYPES; i++) {
            if (part_types[i].pageid == page && NuStrNICmp(name, part_types[i].id, 16) == 0) {
                return i;
            }
        }
    }
    for (i = 0; i < MAX_PART_TYPES; i++) {
        if (part_types[i].pageid == 0 && NuStrNCmp(name, part_types[i].id, 16) == 0) {
            return i;
        }
    }
    return -1;
}

/* Starts an emitter of the type at the position; the emitter's index, or -1. */
int AddPARTEffect(int type, NUVEC *pos) {
    int i;

    if (part_emits_used == MAX_PART_EMITS) {
        return -1;
    }
    if (part_types[type].object[0] == -1) {
        return -1;
    }
    {
        for (i = 0; i < MAX_PART_EMITS; i++) {
            if (part_emits[i].type == -1) {
                part_emits[i].pos = *pos;
                part_emits[i].type = type;
                NuStrNCpy(part_emits[i].type_name, part_types[type].id, 16);
                PARTStartOffset(i, 0.0f);
                part_emits[i].pageid = edbits_anim_page;
                part_page_used[edbits_anim_page] = 1;
                part_page_on[edbits_anim_page] = 1;
                part_emits[i].active = 1;
                part_emits[i].emitrotx = 0;
                part_emits[i].emitroty = 0;
                part_emits[i].emitrotz = 0;
                part_emits[i].repeats = 0;
                part_emits[i].objectcounter = 0;
                part_emits[i].camdist = 9999.9f;
                part_emits[i].trigger_type = 0;
                part_emits[i].trigger_id = 0;
                part_emits_used++;
                if (part_page_scene[edbits_anim_page] == NULL) {
                    part_page_scene[edbits_anim_page] = edbits_base_scene;
                }
                return i;
            }
        }
    }
    return -1;
}

/* Starts an emitter that runs for a number of on-periods. */
int AddFiniteShotPART(int type, NUVEC *pos, int repeats) {
    int ix;

    if (type == -1) {
        return -1;
    }
    if (part_types[type].object[0] == -1) {
        return -1;
    }
    ix = AddPARTEffect(type, pos);
    if (ix != -1) {
        part_emits[ix].repeats = repeats;
        part_emits[ix].ontime = partglobaltime;
        part_emits[ix].offtime = NuRandFloatSeeded(&partseed) * part_types[type].ival_on_ran + part_types[type].ival_on + partglobaltime;
        part_emits[ix].lastemit = partglobaltime - 1.0f / part_types[type].persec;
    }
    return ix;
}

/* An inline matrix copy, member by member (the header's NuMtxCopy stays a call). */
__inline static void PartMtxCopy(NUMTX *dst, NUMTX *src) {
    dst->_00 = src->_00;
    dst->_01 = src->_01;
    dst->_02 = src->_02;
    dst->_03 = src->_03;
    dst->_10 = src->_10;
    dst->_11 = src->_11;
    dst->_12 = src->_12;
    dst->_13 = src->_13;
    dst->_20 = src->_20;
    dst->_21 = src->_21;
    dst->_22 = src->_22;
    dst->_23 = src->_23;
    dst->_30 = src->_30;
    dst->_31 = src->_31;
    dst->_32 = src->_32;
    dst->_33 = src->_33;
}

/* Moves every part a frame: gravity, bouncing, spinning, debris trails, and the emitters. */
void UpdateParts(float frametime) {
    PART *part;
    int i;
    int j;
    int ang;
    float dt;

    partglobaltime += frametime;
    if (partglobaltime > 900.0f) {
        PartTimeSlip();
    }
    part_platimpactcnt = 0;
    UpdatePartEmits(frametime);
    part = Part;
    for (i = 0; i < MAXPARTS; i++, part++) {
        if (!part->active) {
            continue;
        }
        PartMtxCopy(&part->lastmtx, &part->mtx);
        part->life += frametime;
        if (!part->stopped) {
            dt = frametime;
            if (!(part->flags & 0x400)) {
                if (part->time <= frametime) {
                    if (part->radius < part->target_radius) {
                        part->scaledir = 1;
                    } else {
                        part->scaledir = 0;
                    }
                    if (part->impact) {
                        if ((part->flags & 0x80000) && part->impacted_platform && part_platimpactcnt < 4) {
                            part_platimpactlist[part_platimpactcnt] = (short)part->terrainId;
                            part_platimpactcnt++;
                        }
                        if (part->flags & 0x100) {
                            part->stopped = 1;
                            if (part->StopFn != NULL) {
                                part->StopFn(part);
                            }
                            if ((part->flags & 1) || part->impacted_platform) {
                                KillPart(part, 0);
                            }
                        } else {
                            dt = frametime - part->time;
                            part->mtx._30 = part->impact_pos.x;
                            part->mtx._31 = part->impact_pos.y;
                            part->mtx._32 = part->impact_pos.z;
                            FullReflect(&part->impact_norm, &part->mom, &part->mom);
                            if (part->flags & 0x80) {
                                NewPartRotation(part);
                            }
                            if (part->flags & 0x100000) {
                                NewPartOrderedRotation(part);
                            }
                            part->mom.x = part->bounce * part->mom.x;
                            part->mom.z = part->bounce * part->mom.z;
                            if (part->impact_norm.y > 0.5f) {
                                part->mom.y = part->bounce * part->mom.y;
                                if (part->mom.x * part->mom.x + part->mom.z * part->mom.z + part->mom.y * part->mom.y <
                                    STOPBOUNCEMOMENTUM) {
                                    part->stopped = 1;
                                    if (part->StopFn != NULL) {
                                        part->StopFn(part);
                                    }
                                    if ((part->flags & 1) || part->impacted_platform || part->doomed) {
                                        KillPart(part, 0);
                                    }
                                } else if (part->doomed) {
                                    KillPart(part, 0);
                                }
                            }
                        }
                        if (part->gdeb_impact != -1) {
                            NUMTX orient;
                            int key;

                            key = -1;
                            NuMtxCopy(&orient, &numtx_identity);
                            NuMtxAlignY(&orient, &part->impact_norm);
                            AddFiniteShotDebrisEffect(&key, part->gdeb_impact, &part->impact_pos, 1);
                            DebrisOrientationMtx(key, &orient);
                        }
                        if (part->gpart_impact != -1) {
                            AddFiniteShotPART(part->gpart_impact, &part->impact_pos, 1);
                        }
                        if (part->ImpactFn != NULL) {
                            part->ImpactFn(part);
                        }
                    }
                    CastPart(part, PARTTIME);
                    if (part->impact && part->time <= dt) {
                        dt = 0.0f;
                    }
                }
                part->time = part->time - dt;
            }
            if (dt > 0.0f) {
                if (part->MoveFn != NULL) {
                    part->MoveFn(part, dt);
                } else {
                    part->mtx._30 = dt * part->mom.x + part->mtx._30;
                    part->mtx._31 = dt * part->mom.y + part->mtx._31;
                    part->mom.y = dt * part->gravity + part->mom.y;
                    part->mtx._32 = dt * part->mom.z + part->mtx._32;
                }
            }
            if (!part->doomed && part->height != 2000000.0f && part->mtx._31 < part->height) {
                part->doomed = 1;
            }
            part->min.x = part->mtx._30 - part->target_radius;
            part->max.x = part->mtx._30 + part->target_radius;
            part->min.y = part->mtx._31 - part->target_radius;
            part->max.y = part->mtx._31 + part->target_radius;
            part->min.z = part->mtx._32 - part->target_radius;
            part->max.z = part->mtx._32 + part->target_radius;
            if (part->scaledir == 1) {
                part->scaletime = frametime + part->scaletime;
                part->radius = (part->scaletime / PARTSCALEUPTIME) * part->target_radius;
                if (part->radius > part->target_radius) {
                    part->radius = part->target_radius;
                    part->scaledir = 0;
                }
            } else if (part->scaledir == 2) {
                part->scaletime = part->scaletime - frametime;
                if (part->scaletime <= 0.0f) {
                    KillPart(part, 0);
                } else {
                    part->radius = (part->scaletime / PARTSCALEUPTIME) * part->target_radius;
                }
            }
            if (part->flags & 0x80) {
                for (j = 0; j < 2; j++) {
                    ang = (int)((float)part->rotate_speed[j] * frametime);
                    switch (part->rotate_axis[j]) {
                        case PARTAXIS_X:
                            NuMtxPreRotateX(&part->mtx, ang);
                            break;
                        case PARTAXIS_Y:
                            NuMtxPreRotateY(&part->mtx, ang);
                            break;
                        case PARTAXIS_Z:
                            NuMtxPreRotateZ(&part->mtx, ang);
                            break;
                    }
                }
            }
            if (part->flags & 0x100000) {
                if (part->rotate_speed_x != 0) {
                    NuMtxPreRotateX(&part->mtx, (int)((float)part->rotate_speed_x * frametime));
                }
                if (part->rotate_speed_y != 0) {
                    NuMtxPreRotateY(&part->mtx, (int)((float)part->rotate_speed_y * frametime));
                }
                if (part->rotate_speed_z != 0) {
                    NuMtxPreRotateZ(&part->mtx, (int)((float)part->rotate_speed_z * frametime));
                }
            }
            if (part->flags & 0x800) {
                NUMTX m;
                NUVEC v;

                v.x = -part->mom.x;
                v.y = -part->mom.y;
                v.z = -part->mom.z;
                PartMtxCopy(&m, &numtx_identity);
                NuMtxLookAtZ(&m, &v);
                NuMemMove(part, &m, 0x30);
            }
        }
        if (part->active) {
            if ((part->flags & 2) && part->CollideFn != NULL) {
                part->CollideFn(part);
            }
            if (part->active) {
                if (part->UpdateFn != NULL) {
                    part->UpdateFn(part);
                }
                if (part->lifeleft > 0.0f) {
                    part->lifeleft = part->lifeleft - frametime;
                    if (part->lifeleft <= 0.0f) {
                        KillPart(part, 0);
                    }
                }
            }
        }
        if ((part->flags & 0x20000) && part->gdeb_emitter != NULL) {
            NUMTX m;
            NUVEC v;

            PartMtxCopy(&m, &numtx_identity);
            v = part->mom;
            v.x = -v.x;
            v.y = -v.y;
            v.z = -v.z;
            NuMtxLookAtY(&m, &v);
            DebrisOrientationMtx(*part->gdeb_emitter, &m);
            DebrisEmitterPos(*part->gdeb_emitter, part->mtx._30, part->mtx._31, part->mtx._32);
            if (((part->flags & 0x200000) && part->stopped) || (part->flags & 0x1000)) {
                DebrisStatusAlwaysOff(part->gdeb_emitter);
            }
        }
        if ((part->flags & 0x40000) && part->gdeb_trail1 != -1 && (!(part->flags & 0x200000) || !part->stopped) &&
            !(part->flags & 0x1000)) {
            AddVariableShotDebrisEffectTimed1(part->gdeb_trail1, (NUVEC *)&part->mtx._30, (int)part->gdeb_trail1_persec, frametime, 0, 0,
                                              NULL);
        }
        if ((part->flags & 0x40000) && part->gdeb_trail2 != -1 && (!(part->flags & 0x200000) || !part->stopped) &&
            !(part->flags & 0x1000)) {
            AddVariableShotDebrisEffectTimed1(part->gdeb_trail2, (NUVEC *)&part->mtx._30, (int)part->gdeb_trail2_persec, frametime, 0, 0,
                                              NULL);
        }
        if (part->gdeb_light != NULL) {
            if (!(part->flags & 0x1000)) {
                rtlDynamicSetPos(*part->gdeb_light, (NUVEC *)&part->mtx._30);
            } else {
                NUVEC v;

                v.x = 10000.0f;
                v.y = 10000.0f;
                v.z = 10000.0f;
                rtlDynamicSetPos(*part->gdeb_light, &v);
            }
        }
        if (part->ExtraFn != NULL) {
            part->ExtraFn(part);
        }
        part->firstframe = 0;
        if (!part->active) {
            KillPart(part, 0);
            memset(part, 0, sizeof(PART));
        }
    }
}

/* Draws every part that is on and not hidden; ones that are off screen may be killed. */
void DrawParts(int paused) {
    PART *part;
    int i;
    NUMTX mtx;
    NUMTX *m;
    NUVEC s;
    int drawn;

    part = Part;
    for (i = 0; i < MAXPARTS; i++, part++) {
        if (part->active && !(part->flags & 0x1000) && (part->DrawFn == NULL || part->DrawFn(part) != 0)) {
            if (part->lit) {
                NuRndrSetDirectionalLights(&part->ldir[0], &part->lcol[0], &part->ldir[1], &part->lcol[1], &part->ldir[2], &part->lcol[2]);
                NuRndrSetAmbientLight(&part->lamb);
            } else if (part->tinted) {
                NuRndrSetAmbientLight(&part->lamb);
            }
            part->on_screen = 0;
            m = &part->mtx;
            if (part->draw_scale != 1.0f) {
                NuMtxCopy(&mtx, &part->mtx);
                m = &mtx;
                if (part->draw_scale != 1.0f) {
                    s.x = s.y = s.z = part->draw_scale;
                    NuMtxPreScale(m, &s);
                }
            }
            drawn = 0;
            if (part->ptr_hspecial != NULL) {
                drawn = NuSpecialDrawAt(&part->hspecial, m);
                if (drawn != 0) {
                    part->on_screen = 1;
                    part->been_on_screen = 1;
                    continue;
                }
            } else if (part->gobj != NULL) {
                drawn = FUN_00559110(part->gobj, m);
                if (drawn != 0) {
                    part->on_screen = 1;
                    part->been_on_screen = 1;
                    continue;
                }
            }
            if (paused == 0 && (!(part->flags & 0x10) || part->doomed)) {
                KillPart(part, 0);
            }
        }
    }
}
