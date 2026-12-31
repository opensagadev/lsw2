// from matohero src/gameapi/gamelib/edptl.c
#include "gameapi/edtools/edcam.h"
#include "gameapi/edtools/edfile.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gamelib/edptl.h"
#include "nu2api/nu3d/nuqfnt.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nuvec.h"
#include <stdio.h>
#include <string.h>

/* The particle-effect editor: places effect instances in the level, edits the
 * effect types (gameapi/gamelib/edptl.c on the PS2). */

/* .data */

int edpp_create_type = -1;

float edpp_copy_size = 0.2f;

float edpp_scale_factor = 1.0f;

int edptl_repeatboxxzlock = 1;

static int superscale = 1;

int edptl_clipboard_entry = -1;

/* Zero-initialised globals (commons). */

int edpp_types_used;

int edpp_usememcard;

int edpp_instances_used;

int edpp_copy_mode;

int edpp_copy_enclosed;

int edpp_copy_source_count;

int edpp_num_orphans;

int edpp_dpad_mode;

int edpp_readout;

static NUVEC entry_position;

EDUIMENU *edptl_switch_menu;

EDUIMENU *edptl_switchtype_menu;

EDUIMENU *edptl_sounds_menu;

EDUIMENU *edptl_soundx_menu;

EDUIMENU *edptl_soundid_menu;

EDUIMENU *edptl_soundcontrol_menu;

EDUIMENU *edptl_group_menu;

EDUIMENU *edptl_bounce_menu;

EDUIMENU *edptl_ghost_menu;

EDUIMENU *edptl_star_menu;

EDUIMENU *edptl_page_menu;

EDUIMENU *edptl_drawflag_menu;

EDUIMENU *edptl_orphanlist_menu;

EDUIMENU *edptl_detail_menu;

EDUIMENU *edptl_testdetail_menu;

int edpp_emitrotz;

int edpp_emitroty;

int edpp_emitrotx;

int edpp_rotz;

int edpp_roty;

float edpp_offset;

int edpp_refrotz;

int edpp_refroty;

int edpp_copyrotz;

int edpp_copyroty;

static int edptl_count;

static EDUIITEM *grad_item;

static EDUIITEM *grad_alpha_item;

static EDUIITEM *grad_size_w_item;

static EDUIITEM *grad_size_h_item;

static EDUIITEM *grad_size_min_item;

static EDUIITEM *grad_size_max_item;

static EDUIITEM *grad_rot_item;

static EDUIITEM *grad_rot_min_item;

static EDUIITEM *grad_rot_max_item;

static EDUIITEM *grad_jib_x_freq_item;

static EDUIITEM *grad_jib_x_amp_item;

static EDUIITEM *grad_jib_y_freq_item;

static EDUIITEM *grad_jib_y_amp_item;

static EDUIITEM *coll_env_item;

static EDUIITEM *torus_env1_item;

static EDUIITEM *torus_env2_item;

static EDUIITEM *torus_env3_item;

static EDUIITEM *repeatbox_x_item;

static EDUIITEM *repeatbox_z_item;

EDUIMENU *etimemenu;

EDUIMENU *ptlcolmenu;

NUVEC edpp_cam_pos;

int edpp_curr;

int edpp_copy_source[8];

EDUIMENU *effectlistmenu;

int edpp_page_used[8];

EDUIMENU *ptlvaremitmenu;

EDUIMENU *ptlstartvelmenu;

EDUIMENU *collmenu;

EDUIMENU *edptl_torus_menu;

EDUIMENU *edptl_damageflag_menu;

EDUIMENU *edptl_damage_menu;

EDUIMENU *ptlsizemenu;

EDUIMENU *ptlrotmenu;

EDUIMENU *edptl_scaleeffect_menu;

EDUIMENU *edptl_instancesettings_menu;

EDUIMENU *sscalemenu;

EDUIMENU *textureselectmenu;

EDUIMENU *ptlclipmenu;

EDUIMENU *ptldatamenu;

EDUIMENU *ptlemitmenu;

EDUIMENU *ptlgsortmenu;

EDUIMENU *ptloptmenu;

EDUIMENU *ptlgcodemenu;

int edpp_snap_enabled;

int edpp_first_time_this_level;

EDUIMENU *namemenu;

int edpp_nearest;

NUMTL *edpp_boxmtl;

int edpp_cam_ax;

int edpp_cam_ay;

EDUIMENU *ptlreadoutmenu;

EDUIMENU *ptlemitvelmenu;

EDUIMENU *ptlgravmenu;

EDUIMENU *texturemenu;

EDUIMENU *emittimemenu;

EDUIMENU *edptl_repeatbox_menu;

EDUIMENU *ptlcutoffmenu;

EDUIMENU *ptlvarstartmenu;

EDPP_PTLDESC edpp_ptls[512];

NUVEC edpp_copy_source_vec;

EDUIMENU *messagemenu;

char edpp_effect_list;

EDUIMENU *edptl_quickdel_menu;

EDUIMENU *ptltypemenu;

EDUIMENU *dpadmodemenu;

NUGSCN *edpp_page_scene[8];

EDUIMENU *edpp_active_menu;

EDUIMENU *changegenratemenu;

EDUIMENU *ptljibmenu;

NUMTL *edpp_mtl;

int edpp_page_on[8];

void edptlcbCancelGroupMenu(EDUIMENU *menu, EDUIMENU *parent);
void edptlcbCancelPageMenu(EDUIMENU *menu, EDUIMENU *parent);
void cbPtlCancelTypeMenu(EDUIMENU *menu, EDUIMENU *parent);
void cbPtlCancelQuickDeleteMenu(EDUIMENU *menu, EDUIMENU *parent);
void edptlcbCancelGhostMenu(EDUIMENU *menu, EDUIMENU *parent);
void edptlcbCancelStarMenu(EDUIMENU *menu, EDUIMENU *parent);
void FileLoadSingleEffectType(debinftype *effect, int version, char list);
void cbPtlCancelDataMenu(EDUIMENU *menu, EDUIMENU *parent);
void cbPtlCancelEmitMenu(EDUIMENU *menu, EDUIMENU *parent);
void cbPtlCancelGSortMenu(EDUIMENU *menu, EDUIMENU *parent);
void edptlcbStartPage(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons);
void edptlcbStopPage(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons);
void edptlcbClearPage(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons);

/* Frees an instance's effect and its slot. */
__inline void edppPtlDestroy(int ix) {
    if (edpp_ptls[ix].handle != -1) {
        if (edpp_ptls[ix].handle != 99999) {
            DebFreeInstantly(&edpp_ptls[ix].handle);
        }
        edpp_ptls[ix].handle = -1;
        edpp_instances_used--;
    }
}

/* Starts a new instance of an effect type at pos; the index, or -1 when none is free. */
int edppPtlCreate(NUVEC *pos, int type) {
    int ix;

    ix = 0;
    if (edpp_instances_used == 512) {
        return -1;
    }
    while (edpp_ptls[ix].handle != -1) {
        ix++;
    }
    AddDebrisEffect(&edpp_ptls[ix].handle, type, pos->x, pos->y, pos->z);
    if (edpp_ptls[ix].handle != -1) {
        debkeydata[edpp_ptls[ix].handle].created = 0;
        edpp_ptls[ix].group_id = 0;
        edpp_ptls[ix].refoff = 0.0f;
        edpp_ptls[ix].refbounce = 0.9f;
        edpp_ptls[ix].pos = *pos;
        edpp_ptls[ix].rotz = edpp_rotz;
        edpp_ptls[ix].roty = edpp_roty;
        edpp_ptls[ix].emitrotz = edpp_emitrotz;
        edpp_ptls[ix].emitroty = edpp_emitroty;
        edpp_ptls[ix].emitrotx = edpp_emitrotx;
        edpp_ptls[ix].offset = edpp_offset;
        edpp_ptls[ix].type = type;
        edpp_ptls[ix].trigger_type = 0;
        edpp_ptls[ix].trigger_id = -1;
        edpp_ptls[ix].trigger_var = 0.0f;
        edpp_ptls[ix].pageid = edbits_particle_level_page;
        edpp_ptls[ix].detail_levels = 7;
        if (debtab[type]->mat == 2) {
            edpp_ptls[ix].priority = 50000;
        } else if (debtab[type]->mat == 3) {
            edpp_ptls[ix].priority = 40000;
        } else if (debtab[type]->mat == 0) {
            edpp_ptls[ix].priority = 30000;
        } else if (debtab[type]->mat == 7) {
            edpp_ptls[ix].priority = 20000;
        }
        edpp_ptls[ix].dynamic_priority = 0;
        strcpy(edpp_ptls[ix].name, debtab[type]->id);
        DebrisOrientation(edpp_ptls[ix].handle, edpp_ptls[ix].rotz, edpp_ptls[ix].roty);
        DebrisEmitterOrientation(edpp_ptls[ix].handle, edpp_ptls[ix].emitrotz, edpp_ptls[ix].emitroty, edpp_ptls[ix].emitrotx);
        DebrisStartOffset(edpp_ptls[ix].handle, edpp_ptls[ix].offset);
        DebrisReflectionOrientation(edpp_ptls[ix].handle, edpp_ptls[ix].refrotz, edpp_ptls[ix].refroty, edpp_ptls[ix].refoff,
                                    edpp_ptls[ix].refbounce);
        DebrisSetGroupID(edpp_ptls[ix].handle, edpp_ptls[ix].group_id);
        DebrisSetPriority(edpp_ptls[ix].handle, edpp_ptls[ix].priority, edpp_ptls[ix].dynamic_priority);
        DebrisSetRoomID(edpp_ptls[ix].handle, NULL);
        DebrisSetDetailLevels(edpp_ptls[ix].handle, edpp_ptls[ix].detail_levels);
        edpp_page_used[edbits_particle_level_page] = 1;
        edpp_page_on[edbits_particle_level_page] = 1;
        edpp_instances_used++;
        if (edpp_page_scene[edbits_particle_level_page] == NULL) {
            edpp_page_scene[edbits_particle_level_page] = edbits_base_scene;
        }
        return ix;
    }
    return -1;
}

/* Starts a copy of instance source at pos; the index, or -1. */
int edppPtlCreateCopy(NUVEC *pos, int source) {
    int ix;

    ix = 0;
    if (edpp_instances_used == 512) {
        return -1;
    }
    while (edpp_ptls[ix].handle != -1) {
        ix++;
    }
    AddDebrisEffect(&edpp_ptls[ix].handle, edpp_ptls[source].type, pos->x, pos->y, pos->z);
    if (edpp_ptls[ix].handle != -1) {
        debkeydata[edpp_ptls[ix].handle].created = 0;
        edpp_ptls[ix].group_id = edpp_ptls[source].group_id;
        edpp_ptls[ix].pageid = edpp_ptls[source].pageid;
        edpp_ptls[ix].refoff = edpp_ptls[source].refoff;
        edpp_ptls[ix].refbounce = edpp_ptls[source].refbounce;
        edpp_ptls[ix].pos = *pos;
        edpp_ptls[ix].type = edpp_ptls[source].type;
        edpp_ptls[ix].rotz = edpp_ptls[source].rotz;
        edpp_ptls[ix].roty = edpp_ptls[source].roty;
        edpp_ptls[ix].emitrotz = edpp_ptls[source].emitrotz;
        edpp_ptls[ix].emitroty = edpp_ptls[source].emitroty;
        edpp_ptls[ix].offset = edpp_ptls[source].offset;
        edpp_ptls[ix].trigger_type = edpp_ptls[source].trigger_type;
        edpp_ptls[ix].trigger_id = edpp_ptls[source].trigger_id;
        edpp_ptls[ix].trigger_var = edpp_ptls[source].trigger_var;
        edpp_ptls[ix].detail_levels = edpp_ptls[source].detail_levels;
        strcpy(edpp_ptls[ix].name, debtab[edpp_ptls[ix].type]->id);
        DebrisOrientation(edpp_ptls[ix].handle, edpp_ptls[ix].rotz, edpp_ptls[ix].roty);
        DebrisEmitterOrientation(edpp_ptls[ix].handle, edpp_ptls[ix].emitrotz, edpp_ptls[ix].emitroty, edpp_ptls[ix].emitrotx);
        DebrisStartOffset(edpp_ptls[ix].handle, edpp_ptls[ix].offset);
        DebrisReflectionOrientation(edpp_ptls[ix].handle, edpp_ptls[ix].refrotz, edpp_ptls[ix].refroty, edpp_ptls[ix].refoff,
                                    edpp_ptls[ix].refbounce);
        DebrisSetGroupID(edpp_ptls[ix].handle, edpp_ptls[ix].group_id);
        DebrisSetRoomID(edpp_ptls[ix].handle, edpp_page_scene[edpp_ptls[ix].pageid]);
        DebrisSetDetailLevels(edpp_ptls[ix].handle, edpp_ptls[ix].detail_levels);
        edpp_instances_used++;
        return ix;
    }
    return -1;
}

/* Moves an instance to pos and gives it the editor's current orientation. */
int edppPtlPlace(int sel, NUVEC *pos) {
    DebrisEmitterPos(edpp_ptls[sel].handle, pos->x, pos->y, pos->z);
    DebrisOrientation(edpp_ptls[sel].handle, edpp_rotz, edpp_roty);
    DebrisEmitterOrientation(edpp_ptls[sel].handle, edpp_emitrotz, edpp_emitroty, edpp_emitrotx);
    DebrisReflectionOrientation(edpp_ptls[sel].handle, edpp_refrotz, edpp_refroty, edpp_ptls[sel].refoff, edpp_ptls[sel].refbounce);
    edpp_ptls[sel].pos = *pos;
    edpp_ptls[sel].emitrotz = edpp_emitrotz;
    edpp_ptls[sel].emitroty = edpp_emitroty;
    edpp_ptls[sel].emitrotx = edpp_emitrotx;
    edpp_ptls[sel].rotz = edpp_rotz;
    edpp_ptls[sel].roty = edpp_roty;
    edpp_ptls[sel].refroty = edpp_refroty;
    edpp_ptls[sel].refroty = edpp_refroty;
    edpp_ptls[sel].roty = edpp_roty;
    edpp_ptls[sel].refrotz = edpp_refrotz;
    edpp_ptls[sel].refroty = edpp_refroty;
    return sel;
}

/* Picks the instances within the copy cube around the cursor as copy sources. */
void edppMultipleCopyCopy(void) {
    int i;
    NUVEC distv;

    edpp_copy_source_count = 0;
    for (i = 0; i < 512; i++) {
        if (edpp_ptls[i].handle != -1 && edpp_ptls[i].handle != 99999) {
            NuVecSub(&distv, &edpp_cam_pos, &edpp_ptls[i].pos);
            if (NuFabs(distv.x) <= edpp_copy_size && NuFabs(distv.y) <= edpp_copy_size && NuFabs(distv.z) <= edpp_copy_size) {
                edpp_copy_source[edpp_copy_source_count++] = i;
                if (edpp_copy_source_count == 8) {
                    break;
                }
            }
        }
    }
    edpp_copy_source_vec = edpp_cam_pos;
    edpp_copyroty = 0;
}

/* Pastes the copy sources around the cursor, turned by the copy angle. */
void edppMultipleCopyPaste(void) {
    int i;
    NUVEC offset_vec;
    NUVEC new_pos;
    int newid;

    if (edpp_copy_source_count != 0) {
        for (i = 0; i < edpp_copy_source_count; i++) {
            NuVecSub(&offset_vec, &edpp_ptls[edpp_copy_source[i]].pos, &edpp_copy_source_vec);
            NuVecRotateY(&offset_vec, &offset_vec, edpp_copyroty);
            NuVecAdd(&new_pos, &edpp_cam_pos, &offset_vec);
            newid = edppPtlCreateCopy(&new_pos, edpp_copy_source[i]);
            if (newid != -1) {
                edpp_ptls[newid].emitroty += edpp_copyroty;
                DebrisEmitterOrientation(edpp_ptls[newid].handle, edpp_ptls[newid].emitrotz, edpp_ptls[newid].emitroty,
                                         edpp_ptls[newid].emitrotx);
            }
        }
    }
}

/* Marks the spheres of an effect's collision envelope that are alive now. */
void edppDrawSpheres(debinftype *dt, int handle) {
    int i;
    int j;
    float ttime;
    float dtime;
    NUVEC tvec;

    if (dt->numspheres != 0) {
        for (i = 0; i < dt->numspheres; i++) {
            ttime = globaltime - debkeydata[handle].spheres[i].t;
            if (ttime >= 0.0f && ttime <= dt->etime) {
                tvec.x = ttime * debkeydata[handle].spheres[i].mom.x;
                tvec.y = ttime * debkeydata[handle].spheres[i].mom.y;
                tvec.z = ttime * debkeydata[handle].spheres[i].mom.z;
                tvec.y += (ttime * ttime) * dt->grav;
                tvec.x += debkeydata[handle].spheres[i].pos.x;
                tvec.y += debkeydata[handle].spheres[i].pos.y;
                tvec.z += debkeydata[handle].spheres[i].pos.z;
                ttime = ttime / dt->etime;
                for (j = 0; j < 7; j++) {
                    if (dt->sphereslot[j].t <= ttime && dt->sphereslot[j + 1].t >= ttime) {
                        break;
                    }
                }
                dtime = dt->sphereslot[j + 1].t - dt->sphereslot[j].t;
                ttime = ttime - dt->sphereslot[j].t;
                ttime = (dt->sphereslot[j + 1].r - dt->sphereslot[j].r) * (ttime / dtime) + dt->sphereslot[j].r;
                edbitsDrawSphere(&tvec, ttime, 0xffff0000, edpp_mtl);
            }
        }
    }
}

/* Draws the torus of an effect's collision envelope at its current size. */
void edppDrawTorus(debinftype *dt, int handle) {
    int k;
    float ttime;
    float dtime;
    float tt;
    float tr1;
    float tr2;
    float tr3;
    NUVEC tvec;

    if (dt->toruslife != 0.0f) {
        tr1 = 0.0f;
        tr2 = 0.0f;
        tr3 = 0.0f;
        if (globaltime > debkeydata[handle].ontime) {
            ttime = globaltime - debkeydata[handle].ontime;
        } else {
            ttime = globaltime - debkeydata[handle].prev_ontime;
        }
        if (ttime > 0.0f && ttime < dt->toruslife) {
            ttime = ttime / dt->toruslife;
            for (k = 0; k < 7; k++) {
                if (dt->torusradius1slot[k].t <= ttime && dt->torusradius1slot[k + 1].t >= ttime) {
                    dtime = dt->torusradius1slot[k + 1].t - dt->torusradius1slot[k].t;
                    tt = ttime - dt->torusradius1slot[k].t;
                    tr1 = (dt->torusradius1slot[k + 1].r - dt->torusradius1slot[k].r) * (tt / dtime) + dt->torusradius1slot[k].r;
                    break;
                }
            }
            for (k = 0; k < 7; k++) {
                if (dt->torusradius2slot[k].t <= ttime && dt->torusradius2slot[k + 1].t >= ttime) {
                    dtime = dt->torusradius2slot[k + 1].t - dt->torusradius2slot[k].t;
                    tt = ttime - dt->torusradius2slot[k].t;
                    tr2 = (dt->torusradius2slot[k + 1].r - dt->torusradius2slot[k].r) * (tt / dtime) + dt->torusradius2slot[k].r;
                    break;
                }
            }
            for (k = 0; k < 7; k++) {
                if (dt->torusradius3slot[k].t <= ttime && dt->torusradius3slot[k + 1].t >= ttime) {
                    dtime = dt->torusradius3slot[k + 1].t - dt->torusradius3slot[k].t;
                    tt = ttime - dt->torusradius3slot[k].t;
                    tr3 = (dt->torusradius3slot[k + 1].r - dt->torusradius3slot[k].r) * (tt / dtime) + dt->torusradius3slot[k].r;
                    break;
                }
            }
            tr1 *= dt->torusbaseradius1;
            tr2 *= dt->torusbaseradius2;
            tr3 *= dt->torusbaseradius2;
            tvec.x = debkeydata[handle].x;
            tvec.y = debkeydata[handle].y;
            tvec.z = debkeydata[handle].z;
            edbitsDrawTorus(&tvec, tr1, tr2, tr3, 0xffff0000, edpp_mtl);
        }
    }
}

/* Draws the cursor: axes with their letters, the emitter and reflection directions, the
 * copy cube and the info box. */
void edppDrawCursor(void) {
    NUVTX_TC1 p[2];
    NUVEC orient;
    int rz;
    int ry;
    debinftype *dt;
    int ptlsperchunk;
    debkeydatatype *dkey;

    if (edpp_copy_mode != 0) {
        rz = edpp_copyrotz;
        ry = edpp_copyroty;
    } else {
        rz = edpp_rotz;
        ry = edpp_roty;
    }
    orient.x = 0.5f;
    orient.y = 0.0f;
    orient.z = 0.0f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[0].pnt.x = edpp_cam_pos.x - orient.x;
    p[0].pnt.y = edpp_cam_pos.y - orient.y;
    p[0].pnt.z = edpp_cam_pos.z - orient.z;
    p[0].diffuse = -1;
    p[1].pnt.x = edpp_cam_pos.x;
    p[1].pnt.y = edpp_cam_pos.y;
    p[1].pnt.z = edpp_cam_pos.z;
    p[1].diffuse = -1;
    NuRndrLine3d(p, edpp_mtl, NULL);
    p[0].pnt.x = edpp_cam_pos.x;
    p[0].pnt.y = edpp_cam_pos.y;
    p[0].pnt.z = edpp_cam_pos.z;
    p[0].diffuse = 0xff00ff00;
    p[1].pnt.x = edpp_cam_pos.x + orient.x;
    p[1].pnt.y = edpp_cam_pos.y + orient.y;
    p[1].pnt.z = edpp_cam_pos.z + orient.z;
    p[1].diffuse = 0xff00ff00;
    NuRndrLine3d(p, edpp_mtl, NULL);
    orient.x = 0.0f;
    orient.y = 0.5f;
    orient.z = 0.0f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[0].pnt.x = edpp_cam_pos.x - orient.x;
    p[0].pnt.y = edpp_cam_pos.y - orient.y;
    p[0].pnt.z = edpp_cam_pos.z - orient.z;
    p[0].diffuse = -1;
    p[1].pnt.x = edpp_cam_pos.x;
    p[1].pnt.y = edpp_cam_pos.y;
    p[1].pnt.z = edpp_cam_pos.z;
    p[1].diffuse = -1;
    NuRndrLine3d(p, edpp_mtl, NULL);
    p[0].pnt.x = edpp_cam_pos.x;
    p[0].pnt.y = edpp_cam_pos.y;
    p[0].pnt.z = edpp_cam_pos.z;
    p[0].diffuse = 0xff00ff00;
    p[1].pnt.x = edpp_cam_pos.x + orient.x;
    p[1].pnt.y = edpp_cam_pos.y + orient.y;
    p[1].pnt.z = edpp_cam_pos.z + orient.z;
    p[1].diffuse = 0xff00ff00;
    NuRndrLine3d(p, edpp_mtl, NULL);
    orient.x = 0.0f;
    orient.y = 0.0f;
    orient.z = 0.5f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[0].pnt.x = edpp_cam_pos.x - orient.x;
    p[0].pnt.y = edpp_cam_pos.y - orient.y;
    p[0].pnt.z = edpp_cam_pos.z - orient.z;
    p[0].diffuse = -1;
    p[1].pnt.x = edpp_cam_pos.x;
    p[1].pnt.y = edpp_cam_pos.y;
    p[1].pnt.z = edpp_cam_pos.z;
    p[1].diffuse = -1;
    NuRndrLine3d(p, edpp_mtl, NULL);
    p[0].pnt.x = edpp_cam_pos.x;
    p[0].pnt.y = edpp_cam_pos.y;
    p[0].pnt.z = edpp_cam_pos.z;
    p[0].diffuse = 0xff00ff00;
    p[1].pnt.x = edpp_cam_pos.x + orient.x;
    p[1].pnt.y = edpp_cam_pos.y + orient.y;
    p[1].pnt.z = edpp_cam_pos.z + orient.z;
    p[1].diffuse = 0xff00ff00;
    NuRndrLine3d(p, edpp_mtl, NULL);
    orient.x = 0.55f;
    orient.y = 0.05f;
    orient.z = 0.0f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[0].pnt.x = edpp_cam_pos.x + orient.x;
    p[0].pnt.y = edpp_cam_pos.y + orient.y;
    p[0].pnt.z = edpp_cam_pos.z + orient.z;
    p[0].diffuse = 0xff00ff00;
    orient.x = 0.6f;
    orient.y = -0.05f;
    orient.z = 0.0f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[1].pnt.x = edpp_cam_pos.x + orient.x;
    p[1].pnt.y = edpp_cam_pos.y + orient.y;
    p[1].pnt.z = edpp_cam_pos.z + orient.z;
    p[1].diffuse = 0xff00ff00;
    NuRndrLine3d(p, edpp_mtl, NULL);
    orient.x = 0.6f;
    orient.y = 0.05f;
    orient.z = 0.0f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[0].pnt.x = edpp_cam_pos.x + orient.x;
    p[0].pnt.y = edpp_cam_pos.y + orient.y;
    p[0].pnt.z = edpp_cam_pos.z + orient.z;
    p[0].diffuse = 0xff00ff00;
    orient.x = 0.55f;
    orient.y = -0.05f;
    orient.z = 0.0f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[1].pnt.x = edpp_cam_pos.x + orient.x;
    p[1].pnt.y = edpp_cam_pos.y + orient.y;
    p[1].pnt.z = edpp_cam_pos.z + orient.z;
    p[1].diffuse = 0xff00ff00;
    NuRndrLine3d(p, edpp_mtl, NULL);
    orient.x = 0.0f;
    orient.y = 0.65f;
    orient.z = -0.025f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[0].pnt.x = edpp_cam_pos.x + orient.x;
    p[0].pnt.y = edpp_cam_pos.y + orient.y;
    p[0].pnt.z = edpp_cam_pos.z + orient.z;
    p[0].diffuse = 0xff00ff00;
    orient.x = 0.0f;
    orient.y = 0.6f;
    orient.z = 0.0f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[1].pnt.x = edpp_cam_pos.x + orient.x;
    p[1].pnt.y = edpp_cam_pos.y + orient.y;
    p[1].pnt.z = edpp_cam_pos.z + orient.z;
    p[1].diffuse = 0xff00ff00;
    NuRndrLine3d(p, edpp_mtl, NULL);
    orient.x = 0.0f;
    orient.y = 0.65f;
    orient.z = 0.025f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[0].pnt.x = edpp_cam_pos.x + orient.x;
    p[0].pnt.y = edpp_cam_pos.y + orient.y;
    p[0].pnt.z = edpp_cam_pos.z + orient.z;
    p[0].diffuse = 0xff00ff00;
    orient.x = 0.0f;
    orient.y = 0.6f;
    orient.z = 0.0f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[1].pnt.x = edpp_cam_pos.x + orient.x;
    p[1].pnt.y = edpp_cam_pos.y + orient.y;
    p[1].pnt.z = edpp_cam_pos.z + orient.z;
    p[1].diffuse = 0xff00ff00;
    NuRndrLine3d(p, edpp_mtl, NULL);
    orient.x = 0.0f;
    orient.y = 0.6f;
    orient.z = 0.0f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[0].pnt.x = edpp_cam_pos.x + orient.x;
    p[0].pnt.y = edpp_cam_pos.y + orient.y;
    p[0].pnt.z = edpp_cam_pos.z + orient.z;
    p[0].diffuse = 0xff00ff00;
    orient.x = 0.0f;
    orient.y = 0.55f;
    orient.z = 0.0f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[1].pnt.x = edpp_cam_pos.x + orient.x;
    p[1].pnt.y = edpp_cam_pos.y + orient.y;
    p[1].pnt.z = edpp_cam_pos.z + orient.z;
    p[1].diffuse = 0xff00ff00;
    NuRndrLine3d(p, edpp_mtl, NULL);
    orient.x = 0.0f;
    orient.y = 0.05f;
    orient.z = 0.55f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[0].pnt.x = edpp_cam_pos.x + orient.x;
    p[0].pnt.y = edpp_cam_pos.y + orient.y;
    p[0].pnt.z = edpp_cam_pos.z + orient.z;
    p[0].diffuse = 0xff00ff00;
    orient.x = 0.0f;
    orient.y = 0.05f;
    orient.z = 0.6f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[1].pnt.x = edpp_cam_pos.x + orient.x;
    p[1].pnt.y = edpp_cam_pos.y + orient.y;
    p[1].pnt.z = edpp_cam_pos.z + orient.z;
    p[1].diffuse = 0xff00ff00;
    NuRndrLine3d(p, edpp_mtl, NULL);
    orient.x = 0.0f;
    orient.y = 0.05f;
    orient.z = 0.6f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[0].pnt.x = edpp_cam_pos.x + orient.x;
    p[0].pnt.y = edpp_cam_pos.y + orient.y;
    p[0].pnt.z = edpp_cam_pos.z + orient.z;
    p[0].diffuse = 0xff00ff00;
    orient.x = 0.0f;
    orient.y = -0.05f;
    orient.z = 0.55f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[1].pnt.x = edpp_cam_pos.x + orient.x;
    p[1].pnt.y = edpp_cam_pos.y + orient.y;
    p[1].pnt.z = edpp_cam_pos.z + orient.z;
    p[1].diffuse = 0xff00ff00;
    NuRndrLine3d(p, edpp_mtl, NULL);
    orient.x = 0.0f;
    orient.y = -0.05f;
    orient.z = 0.55f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[0].pnt.x = edpp_cam_pos.x + orient.x;
    p[0].pnt.y = edpp_cam_pos.y + orient.y;
    p[0].pnt.z = edpp_cam_pos.z + orient.z;
    p[0].diffuse = 0xff00ff00;
    orient.x = 0.0f;
    orient.y = -0.05f;
    orient.z = 0.6f;
    NuVecRotateZ(&orient, &orient, rz);
    NuVecRotateY(&orient, &orient, ry);
    p[1].pnt.x = edpp_cam_pos.x + orient.x;
    p[1].pnt.y = edpp_cam_pos.y + orient.y;
    p[1].pnt.z = edpp_cam_pos.z + orient.z;
    p[1].diffuse = 0xff00ff00;
    NuRndrLine3d(p, edpp_mtl, NULL);
    if (edpp_copy_mode != 0) {
        edbitsDrawCube(edpp_cam_pos.x, edpp_cam_pos.y, edpp_cam_pos.z, edpp_copy_size, edpp_copy_size, edpp_copy_size, 0, 0, 0, 0, 0, -1,
                       edpp_mtl);
    } else {
        orient.x = 0.0f;
        orient.y = 0.375f;
        orient.z = 0.0f;
        NuVecRotateZ(&orient, &orient, edpp_emitrotz);
        NuVecRotateY(&orient, &orient, edpp_emitroty);
        NuVecRotateX(&orient, &orient, edpp_emitrotx);
        NuVecRotateZ(&orient, &orient, rz);
        NuVecRotateY(&orient, &orient, ry);
        p[0].pnt.x = edpp_cam_pos.x;
        p[0].pnt.y = edpp_cam_pos.y;
        p[0].pnt.z = edpp_cam_pos.z;
        p[1].pnt.x = edpp_cam_pos.x + orient.x;
        p[1].pnt.y = edpp_cam_pos.y + orient.y;
        p[1].pnt.z = edpp_cam_pos.z + orient.z;
        p[0].diffuse = 0xff0000ff;
        p[1].diffuse = 0xff0000ff;
        NuRndrLine3d(p, edpp_mtl, NULL);
        orient.x = 0.0f;
        orient.y = 0.375f;
        orient.z = 0.125f;
        NuVecRotateZ(&orient, &orient, edpp_emitrotz);
        NuVecRotateY(&orient, &orient, edpp_emitroty);
        NuVecRotateX(&orient, &orient, edpp_emitrotx);
        NuVecRotateZ(&orient, &orient, rz);
        NuVecRotateY(&orient, &orient, ry);
        p[0].pnt.x = edpp_cam_pos.x + orient.x;
        p[0].pnt.y = edpp_cam_pos.y + orient.y;
        p[0].pnt.z = edpp_cam_pos.z + orient.z;
        p[0].diffuse = 0xff0000ff;
        NuRndrLine3d(p, edpp_mtl, NULL);
        if (edpp_dpad_mode == 3) {
            orient.x = 0.0f;
            orient.y = 0.25f;
            orient.z = 0.0f;
            NuVecRotateZ(&orient, &orient, edpp_refrotz);
            NuVecRotateY(&orient, &orient, edpp_refroty);
            NuVecRotateZ(&orient, &orient, rz);
            NuVecRotateY(&orient, &orient, ry);
            p[0].pnt.x = edpp_cam_pos.x;
            p[0].pnt.y = edpp_cam_pos.y;
            p[0].pnt.z = edpp_cam_pos.z;
            p[1].pnt.x = edpp_cam_pos.x + orient.x;
            p[1].pnt.y = edpp_cam_pos.y + orient.y;
            p[1].pnt.z = edpp_cam_pos.z + orient.z;
            p[0].diffuse = 0xffff0000;
            p[1].diffuse = 0xffff0000;
            NuRndrLine3d(p, edpp_mtl, NULL);
            if (edpp_curr != -1) {
                orient.x = 0.0f;
                orient.y = edpp_ptls[edpp_curr].refoff;
                orient.z = 0.0f;
                NuVecRotateZ(&orient, &orient, edpp_refrotz);
                NuVecRotateY(&orient, &orient, edpp_refroty);
                NuVecRotateZ(&orient, &orient, rz);
                NuVecRotateY(&orient, &orient, ry);
                edbitsDrawCube(edpp_cam_pos.x + orient.x, edpp_cam_pos.y + orient.y, edpp_cam_pos.z + orient.z, 0.25f, 0.0f, 0.25f,
                               edpp_refrotz, edpp_refroty, 0, rz, ry, 0xffff0000, edpp_mtl);
            }
        }
    }
    NuRndrRect2di(0x1680, 0x9b0, 0xfa0, 0x410, 0x80808080, edpp_boxmtl);
    NuRndrRect2di(0x1670, 0x8f0, 0xfc0, 0xc0, 0x80000000, edpp_boxmtl);
    NuRndrLine2di(0x1670, 0x9b0, 0x1670, 0xdc8, 0x80000000, edpp_boxmtl);
    NuRndrLine2di(0x2630, 0x9b0, 0x2630, 0xdc8, 0x80000000, edpp_boxmtl);
    NuRndrLine2di(0x1670, 0xdc8, 0x2630, 0xdc8, 0x80000000, edpp_boxmtl);
    NuQFntPushPrintMode(2);
    NuQFntPushCoordinateSystem(1);
    NuQFntSet(system_qfont);
    if (edpp_readout == 0) {
        if (globalframes % 200 > 100) {
            if (edpp_num_orphans > 0) {
                NuQFntSetColour(system_qfont, 0x80202080);

                NuQFntPrintEx(system_qfont, 0x1720, 0x988, 0, "WARNING: %d Orphan(s)", edpp_num_orphans);
            } else {
                NuQFntSetColour(system_qfont, 0xe0e0e0e0);
                NuQFntPrintEx(system_qfont, 0x1720, 0x988, 0, "Info Box");
            }
        } else {
            NuQFntSetColour(system_qfont, 0xe0e0e0e0);
            NuQFntPrintEx(system_qfont, 0x1720, 0x988, 0, "Info Box");
        }
    } else if (edpp_readout == 1) {
        NuQFntSetColour(system_qfont, 0x80808080);
        NuQFntPrintEx(system_qfont, 0x1720, 0x988, 0, "Co-ordinates");
    }
    NuQFntSetColour(system_qfont, 0x80000000);
    if (edpp_readout == 0) {
        if (edpp_copy_mode == 0) {
            if (edpp_effect_list == 1) {
                NuQFntPrintEx(system_qfont, 0x1720, 0xa50, 0, "Current List: Level");
            } else if (edpp_effect_list == 0) {
                NuQFntPrintEx(system_qfont, 0x1720, 0xa50, 0, "Current List: General");
            } else if (edpp_effect_list == 5) {
                NuQFntPrintEx(system_qfont, 0x1720, 0xa50, 0, "Current List: Character");
            }
            if (edpp_create_type == -1) {
                NuQFntPrintEx(system_qfont, 0x1720, 0xaf0, 0, "Current Type: <none>");
            } else {
                NuQFntPrintEx(system_qfont, 0x1720, 0xaf0, 0, "Current Type: %s", debtab[edpp_create_type]);
            }
        }
        if (edpp_copy_mode != 0) {
            if (edpp_copy_source_count == 0) {
                NuQFntPrintEx(system_qfont, 0x1720, 0xb90, 0, "Clipboard: <none>");
            } else {
                NuQFntPrintEx(system_qfont, 0x1720, 0xb90, 0, "Clipboard: %d items", edpp_copy_source_count);
            }
        } else if (edptl_clipboard_entry == -1) {
            NuQFntPrintEx(system_qfont, 0x1720, 0xb90, 0, "Clipboard: <none>");
        } else {
            NuQFntPrintEx(system_qfont, 0x1720, 0xb90, 0, "Clipboard: %s", debtab[edptl_clipboard_entry]);
        }
        if (edpp_copy_mode != 0) {
            if (edpp_copy_enclosed > 8) {
                NuQFntSetColour(system_qfont, 0x80000080);
            }

            NuQFntPrintEx(system_qfont, 0x1720, 0xc30, 0, "Enclosed: %d", edpp_copy_enclosed);
            NuQFntSetColour(system_qfont, 0x80000000);
        } else if (edpp_curr == -1) {
            NuQFntPrintEx(system_qfont, 0x1720, 0xc30, 0, "Highlight: <none>");
        } else {
            dt = debtab[debkeydata[edpp_ptls[edpp_curr].handle].type];
            if (dt->gensort == 0) {
                edbitsDrawCube(edpp_cam_pos.x, edpp_cam_pos.y, edpp_cam_pos.z, dt->variable_start.x, dt->variable_start.y,
                               dt->variable_start.z, edpp_emitrotz, edpp_emitroty, edpp_emitrotx, rz, ry, 0xff0000ff, edpp_mtl);
                edppDrawSpheres(dt, edpp_ptls[edpp_curr].handle);
            }
            edppDrawTorus(dt, edpp_ptls[edpp_curr].handle);
            NuQFntSet(system_qfont);

            NuQFntPrintEx(system_qfont, 0x1720, 0xc30, 0, "Highlight: %s", dt);

            NuQFntPrintEx(system_qfont, 0x1720, 0xcd0, 0, "Particles:");
            ptlsperchunk = dt->mat == 7 ? 12 : 32;
            if (dt->debnum > ptlsperchunk << 5) {
                NuQFntSetColour(system_qfont, 0x80000080);
            }

            NuQFntPrintEx(system_qfont, 0x1cc0, 0xcd0, 0, "%d (%d)", dt->debnum, ((dt->debnum - 1) / ptlsperchunk + 1) * ptlsperchunk);
            NuQFntSetColour(system_qfont, 0x80000000);
        }
        if (edpp_copy_mode != 0) {
            NuQFntPrintEx(system_qfont, 0x1720, 0xd70, 0, "Multiple Copy Mode");
        } else if (edpp_dpad_mode == 0) {
            NuQFntPrintEx(system_qfont, 0x1720, 0xd70, 0, "Dpad Mode: Emit Rotate");
        } else if (edpp_dpad_mode == 1) {
            NuQFntPrintEx(system_qfont, 0x1720, 0xd70, 0, "Dpad Mode: Grav Rotate");
        } else if (edpp_dpad_mode == 2) {
            NuQFntPrintEx(system_qfont, 0x1720, 0xd70, 0, "Dpad Mode: Offset (%0.2f)", edpp_offset);
        } else if (edpp_dpad_mode == 3) {
            NuQFntPrintEx(system_qfont, 0x1720, 0xd70, 0, "Dpad Mode: Reflections");
        }
    } else if (edpp_readout == 1) {
        if (edpp_curr == -1) {
            NuQFntPrintEx(system_qfont, 0x1720, 0xa50, 0, "Highlight: <none>");
        } else {
            dkey = &debkeydata[edpp_ptls[edpp_curr].handle];
            NuQFntPrintEx(system_qfont, 0x1720, 0xa50, 0, "Highlight: %s", debtab[dkey->type]);

            NuQFntPrintEx(system_qfont, 0x1720, 0xaf0, 0, "XYZ: %0.2f %0.2f %0.2f", dkey->x, dkey->y, dkey->z);

            NuQFntPrintEx(system_qfont, 0x1720, 0xb90, 0, "RotZ: %d", edpp_ptls[edpp_curr].rotz);

            NuQFntPrintEx(system_qfont, 0x1720, 0xc30, 0, "RotY: %d", edpp_ptls[edpp_curr].roty);

            NuQFntPrintEx(system_qfont, 0x1720, 0xcd0, 0, "EmitRotZ: %d", edpp_ptls[edpp_curr].emitrotz);

            NuQFntPrintEx(system_qfont, 0x1720, 0xd70, 0, "EmitRotY: %d", edpp_ptls[edpp_curr].emitroty);
        }
    }
    NuQFntPopPrintMode();
    NuQFntPopCoordinateSystem();
}

/* Makes the instance nearest the cursor the current one. */
void edppDetermineNearest(float ndist) {
    float dist;
    int n;
    NUVEC distv;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1 && edpp_ptls[edpp_curr].handle != 99999) {
        NuVecSub(&distv, &edpp_cam_pos, &edpp_ptls[edpp_curr].pos);
        dist = distv.x * distv.x + distv.y * distv.y + distv.z * distv.z;
        if (dist == 0.0f) {
            return;
        }
    }
    edpp_curr = -1;
    for (n = 0; n < 512; n++) {
        if (edpp_ptls[n].handle != -1 && edpp_ptls[n].handle != 99999) {
            NuVecSub(&distv, &edpp_cam_pos, &edpp_ptls[n].pos);
            dist = distv.x * distv.x + distv.y * distv.y + distv.z * distv.z;
            if (ndist < 0.0f || dist < ndist) {
                edpp_curr = n;
                ndist = dist;
            }
        }
    }
}

/* Outlines the copy cube's contents, or the current instance. */
void edppHighlightNearest(void) {
    int i;
    NUVEC distv;
    NUVEC offset_vec;
    NUVEC new_pos;

    if (edpp_copy_mode != 0) {
        edpp_copy_enclosed = 0;
        for (i = 0; i < 512; i++) {
            if (edpp_ptls[i].handle != -1 && edpp_ptls[i].handle != 99999) {
                NuVecSub(&distv, &edpp_cam_pos, &edpp_ptls[i].pos);
                if (NuFabs(distv.x) <= edpp_copy_size && NuFabs(distv.y) <= edpp_copy_size && NuFabs(distv.z) <= edpp_copy_size) {
                    edpp_copy_enclosed++;
                    edbitsDrawDiagonalCross(edpp_ptls[i].pos.x, edpp_ptls[i].pos.y, edpp_ptls[i].pos.z, 0.05f, -1, edpp_mtl);
                }
            }
        }
        if (edpp_copy_source_count > 0) {
            for (i = 0; i < edpp_copy_source_count; i++) {
                NuVecSub(&offset_vec, &edpp_ptls[edpp_copy_source[i]].pos, &edpp_copy_source_vec);
                NuVecRotateY(&offset_vec, &offset_vec, edpp_copyroty);
                NuVecAdd(&new_pos, &edpp_cam_pos, &offset_vec);
                edbitsDrawDiagonalCross(new_pos.x, new_pos.y, new_pos.z, 0.05f, 0xff808080, edpp_mtl);
            }
        }
    } else if (edpp_curr != -1) {
        edbitsDrawCube(edpp_ptls[edpp_curr].pos.x, edpp_ptls[edpp_curr].pos.y, edpp_ptls[edpp_curr].pos.z, 0.5f, 0.5f, 0.5f, 0, 0, 0, 0, 0,
                       -1, edpp_mtl);
    }
}

/* Draws the editor: camera, cursor, highlights, then the active menu. */
void edppRender(void) {
    edcamSet();
    edppDrawCursor();
    edppHighlightNearest();
    if (edpp_active_menu != NULL) {
        eduiMenuRender(edpp_active_menu);
    }
}

/* The effect type of the current instance. */
#define CURR_DEBINFO debtab[debkeydata[edpp_ptls[edpp_curr].handle].type]

/* The editor's callbacks below are static on the PS2; they are not referenced
 * from this part of the file, so they stay external until the menus that use
 * them are in. */

/* Writes the colour and alpha gradients into the current effect type. */
void cbPtlApplyGrad(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIGPDATA graddata[8];
    int output;
    debinftype *di;
    int i;

    if (grad_item != NULL) {
        output = eduiGradPickRead(grad_item, graddata, 8);
        if (output >= 2 && output <= 8 && edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
            di = CURR_DEBINFO;
            for (i = 0; i < output; i++) {
                di->colslot[i].t = graddata[i].pos;
                di->colslot[i].r = (unsigned char)(graddata[i].r * 255.0f);
                di->colslot[i].g = (unsigned char)(graddata[i].g * 255.0f);
                di->colslot[i].b = (unsigned char)(graddata[i].b * 255.0f);
            }
            GenericDebinfoDmaTypeUpdate(di);
        }
    }
    if (grad_alpha_item != NULL) {
        output = eduiGradPickRead(grad_alpha_item, graddata, 8);
        if (output >= 2 && output <= 8 && edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
            di = CURR_DEBINFO;
            for (i = 0; i < output; i++) {
                di->alpslot[i].t = graddata[i].pos;
                di->alpslot[i].a = graddata[i].r * 255.0f;
            }
            GenericDebinfoDmaTypeUpdate(di);
        }
    }
}

void edptlcbChangeDistortX(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->distortx = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void edptlcbChangeDistortY(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->distorty = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbPtlChangeGrav(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->grav = ((EDUIITEM_SLIDER *)item)->actval;
        GenericDebinfoDmaTypeUpdate(CURR_DEBINFO);
    }
}

/* Renames the effect type being created. */
void cbChangeName(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_create_type != -1 && debtab[edpp_create_type] != NULL) {
        strcpy(debtab[edpp_create_type]->id, ((EDUIITEM_TEXTPICK *)item)->buff);
    }
}

/* Destroys every instance whose effect type is gone. */
void edptlcbDeleteOrphans(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    int i;
    EDUIMENU *parent;

    parent = NULL;
    for (i = 0; i < 512; i++) {
        if (edpp_ptls[i].type == -1) {
            edppPtlDestroy(i);
        }
    }
    edpp_num_orphans = 0;
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
}

/* Deletes an effect type: its instances go too, or move to the next type of that name. */
void edppDeleteEffect(int effectid) {
    int i;
    int newtype;
    int key;

    if (edpp_ptls[edpp_curr].type == effectid) {
        edpp_curr = -1;
    }
    DebFreeOrphansInstantly(debtab[effectid]);
    newtype = LookupDebrisEffectPageIgnore(debtab[effectid]->id, 1, effectid);
    for (i = 0; i < 512; i++) {
        if (edpp_ptls[i].type == effectid) {
            if (newtype == -1) {
                edppPtlDestroy(i);
            } else {
                if (edpp_ptls[i].handle != -1 && edpp_ptls[i].handle != 99999) {
                    debkeydata[edpp_ptls[i].handle].type = newtype;
                }
                edpp_ptls[i].type = newtype;
            }
        }
    }
    for (i = 0; i < maxdebkeys; i++) {
        if (debkeydata[i].type == effectid) {
            if (newtype == -1) {
                key = i;
                DebFreeInstantly(&key);
            } else {
                debkeydata[i].type = newtype;
            }
        }
    }
    debtab[effectid] = NULL;
    edpp_types_used--;
    edppDetermineNearest(1.0f);
}

void cbPtlDeleteEffect(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *parent;

    parent = NULL;
    edppDeleteEffect(edpp_create_type);
    edpp_create_type = -1;
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
}

void cbPtlQuickDeleteType(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *parent;

    parent = NULL;
    edppDeleteEffect((int)item->uval);
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
}

/* Makes a copy of the effect type being created, named after it plus its slot number. */
void cbPtlCopyEffect(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *parent;
    int i;
    char tname[16];

    parent = NULL;
    if (edpp_types_used < EDPP_MAX_TYPES && edpp_create_type != -1) {
        for (i = 1; i < EDPP_MAX_TYPES; i++) {
            if (debtab[i] == NULL) {
                debtab[i] = &effecttypes[i];
                *debtab[i] = *debtab[edpp_create_type];
                debtab[i]->DmaDebTypePointer = NULL;
                debtab[i]->timeused = 0.0f;
                if (strlen(debtab[edpp_create_type]->id) <= 12) {
                    sprintf(debtab[i]->id, "%s%03d", debtab[edpp_create_type]->id, i);
                } else {
                    sprintf(tname, "%s", debtab[edpp_create_type]->id);
                    tname[12] = '\0';
                    sprintf(debtab[i]->id, "%s%03d", tname, i);
                }
                edpp_types_used++;
                edpp_create_type = i;
                break;
            }
        }
    }
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
}

/* Deletes the effect type in the clipboard. */
void edptlcbEmptyClipboard(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *parent;
    int old;

    old = edpp_create_type;
    edpp_create_type = edptl_clipboard_entry;
    parent = NULL;
    edppDeleteEffect(edptl_clipboard_entry);
    edpp_create_type = -1;
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
    edpp_create_type = old;
    edptl_clipboard_entry = -1;
}

/* Moves the clipboard's effect type into the current list. */
void edptlcbPasteClipboard(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *parent;

    debtab[edptl_clipboard_entry]->listid = edpp_effect_list;
    edptl_clipboard_entry = -1;
    parent = NULL;
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
}

/* Moves the effect type being created into the clipboard (list 4). */
void edptlcbCutClipboard(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *parent;

    debtab[edpp_create_type]->listid = 4;
    edptl_clipboard_entry = edpp_create_type;
    parent = NULL;
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
}

void edptlcbApplyBounceOffset(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        edpp_ptls[edpp_curr].refoff = ((EDUIITEM_SLIDER *)item)->actval;
        debkeydata[edpp_ptls[edpp_curr].handle].refoff = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void edptlcbApplyBounceFactor(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        edpp_ptls[edpp_curr].refbounce = ((EDUIITEM_SLIDER *)item)->actval;
        debkeydata[edpp_ptls[edpp_curr].handle].refbounce = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void edptlcbApplyGhostTime(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->ghosttime = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void edptlcbApplyStarPoints(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->starpoints = (short)((EDUIITEM_SLIDER *)item)->actval;
    }
}

void edptlcbApplyStarRatio(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->starratio = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void edptlcbChangeRampTime(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->ramptime = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbPtlChangeEmitVel(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->emitmag = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* One slider of the variable-emit, variable-start and start-velocity menus: x. */
void cbPtlChangeX(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIITEM_SLIDER *sl;
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        sl = (EDUIITEM_SLIDER *)item;
        if (menu != NULL) {
            if (menu == ptlvaremitmenu) {
                dt->variable_emit.x = sl->actval;
            } else if (menu == ptlvarstartmenu) {
                dt->variable_start.x = sl->actval;
            } else if (menu == ptlstartvelmenu) {
                dt->start_velocity.x = sl->actval;
            }
        }
    }
}

/* y: a length, or an angle (in 65536ths of a turn) for the rotating generators. */
void cbPtlChangeY(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;
    EDUIITEM_SLIDER *sl = (EDUIITEM_SLIDER *)item;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        if (menu != NULL) {
            if (menu == ptlvaremitmenu) {
                if (dt->gensort == 0 || dt->gensort == 8 || dt->gensort == 9 || dt->gensort == 10) {
                    dt->variable_emit.y = sl->actval;
                } else if (dt->gensort == 6 || dt->gensort == 7 || dt->gensort == 11 || dt->gensort == 12) {
                    dt->variable_emit.y = (float)(int)(sl->actval * 182.04445f);
                }
            } else if (menu == ptlvarstartmenu) {
                if (dt->gensort == 0 || dt->gensort == 8 || dt->gensort == 9 || dt->gensort == 10) {
                    dt->variable_start.y = sl->actval;
                } else if (dt->gensort == 6 || dt->gensort == 7 || dt->gensort == 11 || dt->gensort == 12) {
                    dt->variable_start.y = (float)(int)(sl->actval * 182.04445f);
                }
            } else if (menu == ptlstartvelmenu) {
                if (dt->gensort == 0 || dt->gensort == 8 || dt->gensort == 9 || dt->gensort == 10) {
                    dt->start_velocity.y = sl->actval;
                } else if (dt->gensort == 6 || dt->gensort == 7 || dt->gensort == 11 || dt->gensort == 12) {
                    dt->start_velocity.y = (float)(int)(sl->actval * 182.04445f);
                }
            }
        }
    }
}

/* z: as y, and for the cone generator (11) the start angle is kept within the half
 * turn's room left by the emit angle. */
void cbPtlChangeZ(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;
    EDUIITEM_SLIDER *sl = (EDUIITEM_SLIDER *)item;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        if (menu != NULL) {
            if (menu == ptlvaremitmenu) {
                if (dt->gensort == 0 || dt->gensort == 8 || dt->gensort == 9 || dt->gensort == 10) {
                    dt->variable_emit.z = sl->actval;
                } else if (dt->gensort == 6 || dt->gensort == 7 || dt->gensort == 12) {
                    dt->variable_emit.z = (float)(int)(sl->actval * 182.04445f);
                } else if (dt->gensort == 11) {
                    dt->variable_emit.z = (float)(int)(sl->actval * 182.04445f);
                    dt->variable_start.z = MIN(dt->variable_start.z, 16384.0f - dt->variable_emit.z);
                    dt->variable_start.z = MAX(dt->variable_start.z, -(16384.0f - dt->variable_emit.z));
                }
            } else if (menu == ptlvarstartmenu) {
                if (dt->gensort == 0 || dt->gensort == 8 || dt->gensort == 9 || dt->gensort == 10) {
                    dt->variable_start.z = sl->actval;
                } else if (dt->gensort == 6 || dt->gensort == 7 || dt->gensort == 12) {
                    dt->variable_start.z = (float)(int)(sl->actval * 182.04445f);
                } else if (dt->gensort == 11) {
                    dt->variable_start.z = (float)(int)(sl->actval * 182.04445f);
                    dt->variable_emit.z = MIN(dt->variable_emit.z, 16384.0f - dt->variable_start.z);
                    dt->variable_emit.z = MAX(dt->variable_emit.z, -(16384.0f - dt->variable_start.z));
                }
            } else if (menu == ptlstartvelmenu) {
                if (dt->gensort == 0 || dt->gensort == 8 || dt->gensort == 9 || dt->gensort == 10) {
                    dt->start_velocity.z = sl->actval;
                } else if (dt->gensort == 6 || dt->gensort == 7 || dt->gensort == 11 || dt->gensort == 12) {
                    dt->start_velocity.z = (float)(int)(sl->actval * 182.04445f);
                }
            }
        }
    }
}

/* The cut-off sliders keep cuton <= cutoff. */
void cbPtlChangeCutOff(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;
    float *val = (float *)&item;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        *val = ((EDUIITEM_SLIDER *)item)->actval;
        dt->cutoff = *val;
        if (*val < dt->cuton) {
            dt->cuton = *val;
        }
    }
}

void cbPtlChangeCutOn(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;
    float *val = (float *)&item;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        *val = ((EDUIITEM_SLIDER *)item)->actval;
        dt->cuton = *val;
        if (*val > dt->cutoff) {
            dt->cutoff = *val;
        }
    }
}

void cbPtlChangeDrawCutOff(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->drawcutoff = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbPtlChangeSoundCutOff(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->soundcutoff = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbPtlChangeCameraCutOff(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->camcutoff = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

/* Works out how many particles a type holds in all, from its rate and its on/off cycle,
 * and resizes the running effects of that type. */
static void UpdateTotalPtls(debinftype *dt) {
    float ratio;
    float elapsed_time;
    float remaining_time;
    float on_time;
    float total;
    int i;

    ratio = 0.0f;
    elapsed_time = 0.0f;
    while (elapsed_time < dt->etime) {
        on_time = dt->ival_on_ran + dt->ival_on;
        remaining_time = dt->etime - elapsed_time;
        if (remaining_time < on_time) {
            ratio += remaining_time;
            elapsed_time += remaining_time;
        } else {
            ratio += on_time;
            elapsed_time += on_time;
        }
        remaining_time = dt->etime - elapsed_time;
        if (remaining_time < dt->ival_off) {
            elapsed_time += remaining_time;
        } else {
            elapsed_time += dt->ival_off;
        }
    }
    total = ratio / elapsed_time;
    dt->debnum = (short)((float)dt->partspersec * total * dt->etime);
    if (dt->debnum < 1) {
        dt->debnum = 1;
    }
    dt->debnum = (dt->numghosts + 1) * dt->debnum;
    for (i = 0; i < 512; i++) {
        if (edpp_ptls[i].handle != -1 && edpp_ptls[i].handle != 99999 && debtab[debkeydata[edpp_ptls[i].handle].type] == dt) {
            DebReAlloc(&debkeydata[edpp_ptls[i].handle], dt->debnum);
        }
    }
}

void cbPtlChangeGenRate(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        dt->partspersec = (short)((EDUIITEM_SLIDER *)item)->actval;
        UpdateTotalPtls(dt);
    }
}

void cbCancelChangeGenRateMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(changegenratemenu);
    changegenratemenu = NULL;
}

/* A menu with one slider: the type's particles per second. */
void cbChangeGenRateMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        changegenratemenu = eduiMenuCreate(70, 70, 250, 250, ed_fnt, cbCancelChangeGenRateMenu, "Particles per Second");
        if (changegenratemenu != NULL) {
            eduiMenuAddItem(changegenratemenu, eduiItemSliderCreateInt(0, &attr, 0, cbPtlChangeGenRate, 0, (int)(superscale * 1200.0f),
                                                                       dt->partspersec, "Particles per Second"));
            eduiMenuAttach(menu, changegenratemenu);
            changegenratemenu->x = menu->x + 10;
            changegenratemenu->y = menu->y + 40;
        }
    }
}

void cbPtlChangeETime(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        dt->etime = ((EDUIITEM_SLIDER *)item)->actval;
        UpdateTotalPtls(dt);
    }
}

void cbCancelChangeETimeMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(etimemenu);
    etimemenu = NULL;
}

/* A menu with one slider: the particles' life. */
void cbChangeETimeMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        etimemenu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, cbCancelChangeETimeMenu, "Particle Life");
        if (etimemenu != NULL) {
            eduiMenuAddItem(etimemenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeETime, 0.0f, 10.0f, dt->etime, "Particle Life"));
            eduiMenuAttach(menu, etimemenu);
            etimemenu->x = menu->x + 10;
            etimemenu->y = menu->y + 40;
        }
    }
}

/* Applies the jibber sliders to the current type. */
void cbPtlApplyJib(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        if (grad_jib_x_freq_item != NULL) {
            dt->jibxfreq = ((EDUIITEM_SLIDER *)grad_jib_x_freq_item)->actval;
        }
        if (grad_jib_x_amp_item != NULL) {
            dt->jibxamp = ((EDUIITEM_SLIDER *)grad_jib_x_amp_item)->actval;
        }
        if (grad_jib_y_freq_item != NULL) {
            dt->jibyfreq = ((EDUIITEM_SLIDER *)grad_jib_y_freq_item)->actval;
        }
        if (grad_jib_y_amp_item != NULL) {
            dt->jibyamp = ((EDUIITEM_SLIDER *)grad_jib_y_amp_item)->actval;
        }
        GenericDebinfoDmaTypeUpdate(dt);
    }
}

/* Copies the width gradient to the height one (item 1) or back. */
void cbPtlCopySize(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;
    EDUIITEM *gi;
    float tval;
    int i;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        for (i = 0; i < 8; i++) {
            if (item->uval == 1) {
                dt->hslot[i].t = dt->wslot[i].t;
                dt->hslot[i].h = dt->wslot[i].w;
            } else {
                dt->wslot[i].t = dt->hslot[i].t;
                dt->wslot[i].w = dt->hslot[i].h;
            }
        }
        if (item->uval == 1) {
            gi = grad_size_h_item;
        } else {
            gi = grad_size_w_item;
        }
        while (((EDUIITEM_GRADPICK *)gi)->stages != NULL) {
            eduiGradStageDelete(gi, ((EDUIITEM_GRADPICK *)gi)->stages);
        }
        for (i = 0; i < 8; i++) {
            if (item->uval == 1) {
                tval = (dt->hslot[i].h - dt->minsize) / (dt->maxsize - dt->minsize);
                eduiGradStageAddRGB(grad_size_h_item, dt->hslot[i].t, tval, tval, tval);
                if (dt->hslot[i].t == 1.0f) {
                    break;
                }
            } else {
                tval = (dt->wslot[i].w - dt->minsize) / (dt->maxsize - dt->minsize);
                eduiGradStageAddRGB(grad_size_w_item, dt->wslot[i].t, tval, tval, tval);
                if (dt->wslot[i].t == 1.0f) {
                    break;
                }
            }
        }
        GenericDebinfoDmaTypeUpdate(dt);
    }
}

/* Writes the width and height gradients and their range into the current type. */
void cbPtlApplySize(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIGPDATA graddata[8];
    int output;
    float minval;
    float maxval;
    debinftype *di;
    int i;

    if (grad_size_min_item != NULL && grad_size_max_item != NULL && grad_size_h_item != NULL && grad_size_w_item != NULL) {
        output = eduiGradPickRead(grad_size_w_item, graddata, 8);
        minval = ((EDUIITEM_SLIDER *)grad_size_min_item)->actval;
        maxval = ((EDUIITEM_SLIDER *)grad_size_max_item)->actval;
        if (output >= 2 && output <= 8 && edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
            di = CURR_DEBINFO;
            for (i = 0; i < output; i++) {
                di->wslot[i].t = graddata[i].pos;
                di->wslot[i].w = (maxval - minval) * graddata[i].r + minval;
            }
            di->minsize = minval;
            di->maxsize = maxval;
            GenericDebinfoDmaTypeUpdate(di);
        }
        output = eduiGradPickRead(grad_size_h_item, graddata, 8);
        if (output >= 2 && output <= 8 && edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
            di = CURR_DEBINFO;
            for (i = 0; i < output; i++) {
                di->hslot[i].t = graddata[i].pos;
                di->hslot[i].h = (maxval - minval) * graddata[i].r + minval;
            }
            di->minsize = minval;
            di->maxsize = maxval;
            GenericDebinfoDmaTypeUpdate(di);
        }
    }
}

/* Writes the rotation gradient and its range (angles in 65536ths of a turn). */
void cbPtlApplyRot(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIGPDATA graddata[8];
    int output;
    float minval;
    float maxval;
    debinftype *di;
    int i;

    if (grad_rot_min_item != NULL && grad_rot_max_item != NULL && grad_rot_item != NULL) {
        output = eduiGradPickRead(grad_rot_item, graddata, 8);
        minval = ((EDUIITEM_SLIDER *)grad_rot_min_item)->actval;
        maxval = ((EDUIITEM_SLIDER *)grad_rot_max_item)->actval;
        if (minval == maxval) {
            maxval += 0.1f;
        }
        if (output >= 2 && output <= 8 && edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
            di = CURR_DEBINFO;
            for (i = 0; i < output; i++) {
                di->rotslot[i].t = graddata[i].pos;
                di->rotslot[i].r = (float)(int)(((maxval - minval) * graddata[i].r + minval) * 182.04445f);
            }
            di->minrot = minval;
            di->maxrot = maxval;
            GenericDebinfoDmaTypeUpdate(di);
        }
    }
}

void cbPtlSelType(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    ptltypemenu = NULL;
    edpp_active_menu = NULL;
    edpp_create_type = (int)item->uval;
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

/* Changes the type's generator sort; the angles of the cone generators are rescaled. */
void cbPtlSelGSort(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    eduiMenuDetach(menu);
    edpp_active_menu = NULL;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        if (dt->gensort != item->uval) {
            if (dt->gensort == 6 && item->uval == 11) {
                dt->variable_emit.z /= 2.0f;
                dt->variable_start.z /= 2.0f;
                dt->start_velocity.z /= 2.0f;
            } else if (dt->gensort == 11 && item->uval == 6) {
                dt->variable_emit.z *= 2.0f;
                dt->variable_start.z *= 2.0f;
                dt->start_velocity.z *= 2.0f;
            } else if (dt->gensort == 6 && item->uval == 12) {
            } else if (dt->gensort == 12 && item->uval == 6) {
            } else {
                memset(&dt->variable_emit, 0, sizeof(dt->variable_emit));
                memset(&dt->variable_start, 0, sizeof(dt->variable_start));
                memset(&dt->start_velocity, 0, sizeof(dt->start_velocity));
                dt->numghosts = 0;
                dt->ramptime = 0.0f;
            }
            dt->gensort = item->uval;
            debkeydata[edpp_ptls[edpp_curr].handle].genptr = gensorttab[item->uval];
        }
    }
}

/* Changes the type's generator code. */
void cbPtlSelGCode(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    eduiMenuDetach(menu);
    edpp_active_menu = NULL;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->gencode = item->uval - 1;
        debkeydata[edpp_ptls[edpp_curr].handle].gencode = ((DEBGENCODEFN *)&gensorttab[12])[item->uval];
    }
}

void cbCancelMessageMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(messagemenu);
    messagemenu = NULL;
}

static void edppMessageMenu(int flag, EDUIMENU *parent, char *message) {
    EDUIATTR attr;

    attr.acol[0] = 0x800000c0;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (flag == 1) {
        attr.acol[0] = 0x8000c000;
    }
    messagemenu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, cbCancelMessageMenu, "Message");
    if (messagemenu != NULL) {
        eduiMenuAddItem(messagemenu, eduiItemSelCreate(1, &attr, 0, 0, NULL, message));
        eduiMenuAttach(parent, messagemenu);
        messagemenu->x = parent->x + 10;
        messagemenu->y = parent->y + 40;
    }
}

/* Chooses which effect list is shown and its first type. */
void cbSelEffectList(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *parent;
    int i;

    parent = NULL;
    if (item->uval != edpp_effect_list) {
        edpp_effect_list = item->uval;
        edpp_create_type = -1;
        for (i = 1; i < EDPP_MAX_TYPES; i++) {
            if (debtab[i] != NULL && debtab[i]->listid == edpp_effect_list) {
                edpp_create_type = i;
                break;
            }
        }
    }
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
}

void cbCancelEffectListMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(effectlistmenu);
    effectlistmenu = NULL;
}

/* The effect list menu: general, level and character lists. */
void cbEffectListMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;

    effectlistmenu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, cbCancelEffectListMenu, "Effect List");
    if (effectlistmenu != NULL) {
        eduiMenuAddItem(effectlistmenu, eduiItemCheckCreate(0, &attr, edpp_effect_list == 0, 1, cbSelEffectList, "General"));

        eduiMenuAddItem(effectlistmenu, eduiItemCheckCreate(1, &attr, edpp_effect_list == 1, 1, cbSelEffectList, "Level"));

        eduiMenuAddItem(effectlistmenu, eduiItemCheckCreate(5, &attr, edpp_effect_list == 5, 1, cbSelEffectList, "Char"));
        eduiMenuAttach(menu, effectlistmenu);
        effectlistmenu->x = menu->x + 10;
        effectlistmenu->y = menu->y + 40;
    }
}

void edptlcbSetSwitchType(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        edpp_ptls[edpp_curr].trigger_type = (int)item->uval;
        debkeydata[edpp_ptls[edpp_curr].handle].trigger_type = (int)item->uval;
    }
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
    edptl_switchtype_menu = NULL;
}

void edptlcbSetSwitchId(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        edpp_ptls[edpp_curr].trigger_id = (int)((EDUIITEM_SLIDER *)item)->actval;
        debkeydata[edpp_ptls[edpp_curr].handle].trigger_id = (int)((EDUIITEM_SLIDER *)item)->actval;
    }
}

void edptlcbSetSwitchVar(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        edpp_ptls[edpp_curr].trigger_var = ((EDUIITEM_SLIDER *)item)->actval;
        debkeydata[edpp_ptls[edpp_curr].handle].trigger_var = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void edptlcbCancelSwitchTypeMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_switchtype_menu);
    edptl_switchtype_menu = NULL;
}

/* Picks what kind of switch triggers the current instance. */
void edptlcbSwitchTypeMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;

    edptl_switchtype_menu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, edptlcbCancelSwitchTypeMenu, "Switch Type");
    if (edptl_switchtype_menu != NULL) {
        eduiMenuAddItem(edptl_switchtype_menu,
                        eduiItemCheckCreate(0, &attr, edpp_ptls[edpp_curr].trigger_type == 0, 1, edptlcbSetSwitchType,

                                            "None"));
        eduiMenuAddItem(edptl_switchtype_menu,
                        eduiItemCheckCreate(1, &attr, edpp_ptls[edpp_curr].trigger_type == 1, 1, edptlcbSetSwitchType,

                                            "Global Switch"));
        eduiMenuAttach(menu, edptl_switchtype_menu);
        edptl_switchtype_menu->x = menu->x + 10;
        edptl_switchtype_menu->y = menu->y + 40;
    }
}

void edptlcbCancelSwitchMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_switch_menu);
    edptl_switch_menu = NULL;
}

/* The instance's switch: type, id and variable. */
void edptlcbSwitchMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        edptl_switch_menu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, edptlcbCancelSwitchMenu, "Switch Menu");
        if (edptl_switch_menu != NULL) {
            eduiMenuAddItem(edptl_switch_menu, eduiItemSelCreate(1, &attr, 0, 0, edptlcbSwitchTypeMenu, "Switch Type..."));
            eduiMenuAddItem(edptl_switch_menu, eduiItemSliderCreateInt(0, &attr, 0, edptlcbSetSwitchId, -1, 129,

                                                                       edpp_ptls[edpp_curr].trigger_id, "Switch ID"));
            eduiMenuAddItem(edptl_switch_menu, eduiItemSliderCreate(0, &attr, 0, edptlcbSetSwitchVar, 0.0f, 20.0f,

                                                                    edpp_ptls[edpp_curr].trigger_var, "Switch Var"));
            eduiMenuAttach(menu, edptl_switch_menu);
            edptl_switch_menu->x = menu->x + 10;
            edptl_switch_menu->y = menu->y + 40;
        }
    }
}

void edptlcbSetDebrisRenderGroup(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debris_render_group = (int)((EDUIITEM_SLIDER *)item)->actval;
}

void edptlcbSetGroup(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        edpp_ptls[edpp_curr].group_id = (short)((EDUIITEM_SLIDER *)item)->actval;
        debkeydata[edpp_ptls[edpp_curr].handle].group_id = (short)((EDUIITEM_SLIDER *)item)->actval;
    }
}

void edptlcbCancelDrawflagMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_drawflag_menu);
    edptl_drawflag_menu = NULL;
}

void edptlcbChangeCSDisable(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->csdisable = item->highlight & 1;
    }
}

void edptlcbCancelGroupMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_group_menu);
    edptl_group_menu = NULL;
}

void edptlcbSetDebrisThinning(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debris_thinning_level = ((EDUIITEM_SLIDER *)item)->actval;
}

void edptlcbSetDebrisDetail(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debris_detail_level = (int)item->uval;
}

void edptlcbCancelTestDetailMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_testdetail_menu);
    edptl_testdetail_menu = NULL;
}

/* Tries the debris detail and thinning levels. */
void edptlcbTestDetailMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    edptl_testdetail_menu = eduiMenuCreate(70, 70, 250, 250, ed_fnt, edptlcbCancelTestDetailMenu, "Detail Level Test");
    if (edptl_testdetail_menu != NULL) {
        eduiMenuAddItem(edptl_testdetail_menu, eduiItemSliderCreate(0, &edblack, 0, edptlcbSetDebrisThinning, 1.0f, 9.0f,

                                                                    debris_thinning_level, "Thinning Level"));
        eduiMenuAddItem(edptl_testdetail_menu, eduiItemCheckCreate(4, &edblack, debris_detail_level == 4, 1, edptlcbSetDebrisDetail,

                                                                   "High Detail"));
        eduiMenuAddItem(edptl_testdetail_menu, eduiItemCheckCreate(2, &edblack, debris_detail_level == 2, 1, edptlcbSetDebrisDetail,

                                                                   "Medium Detail"));
        eduiMenuAddItem(edptl_testdetail_menu, eduiItemCheckCreate(1, &edblack, debris_detail_level == 1, 1, edptlcbSetDebrisDetail,

                                                                   "Low Detail"));
        eduiMenuAttach(menu, edptl_testdetail_menu);
        edptl_testdetail_menu->x = menu->x + 10;
        edptl_testdetail_menu->y = menu->y + 40;
    }
}

void edptlcbSetMaxThin(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->maxthin = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

/* Sets or clears one detail level bit of the current instance. */
void edptlcbSetDetail(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != 0) {
        if (item->highlight) {
            edpp_ptls[edpp_curr].detail_levels |= item->uval;
        } else {
            edpp_ptls[edpp_curr].detail_levels &= ~item->uval;
        }
        if (edpp_ptls[edpp_curr].handle != -1 && edpp_ptls[edpp_curr].handle != 99999) {
            DebrisSetDetailLevels(edpp_ptls[edpp_curr].handle, edpp_ptls[edpp_curr].detail_levels);
        }
    }
}

void edptlcbCancelDetailMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_detail_menu);
    edptl_detail_menu = NULL;
}

/* Sets the maximum thinning and which detail levels the current instance is drawn at. */
void edptlcbDetailMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    edptl_detail_menu = eduiMenuCreate(70, 70, 250, 250, ed_fnt, edptlcbCancelDetailMenu, "Detail Level Settings");
    if (NULL != edptl_detail_menu) {
        if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
            dt = CURR_DEBINFO;
            eduiMenuAddItem(edptl_detail_menu, eduiItemSliderCreate(0, &edblack, 0, edptlcbSetMaxThin, 1.0f, 9.0f,

                                                                    dt->maxthin, "Maximum Thinning"));
            eduiMenuAddItem(edptl_detail_menu, eduiItemToggleCreate(4, &edblack, (edpp_ptls[edpp_curr].detail_levels & 4) != 0, 1,
                                                                    edptlcbSetDetail, "High Detail"));
            eduiMenuAddItem(edptl_detail_menu, eduiItemToggleCreate(2, &edblack, (edpp_ptls[edpp_curr].detail_levels & 2) != 0, 2,
                                                                    edptlcbSetDetail, "Medium Detail"));
            eduiMenuAddItem(edptl_detail_menu, eduiItemToggleCreate(1, &edblack, (edpp_ptls[edpp_curr].detail_levels & 1) != 0, 3,
                                                                    edptlcbSetDetail, "Low Detail"));
            eduiMenuAddItem(edptl_detail_menu,

                            eduiItemSelCreate(1, &edblack, 0, 0, edptlcbTestDetailMenu, "Detail Level Test..."));
        }
        eduiMenuAttach(menu, edptl_detail_menu);
        edptl_detail_menu->x = menu->x + 10;
        edptl_detail_menu->y = menu->y + 40;
    }
}

void edptlcbCancelPageMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_page_menu);
    edptl_page_menu = NULL;
}

void edptlcbSetDpadMode(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    edpp_dpad_mode = (int)item->uval;
}

void edptlcbCancelDpadModeMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(dpadmodemenu);
    dpadmodemenu = NULL;
}

/* What the pad's d-pad adjusts. */
void edptlcbDpadModeMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;

    dpadmodemenu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, edptlcbCancelDpadModeMenu, "Dpad Mode");
    if (dpadmodemenu != NULL) {
        eduiMenuAddItem(dpadmodemenu,

                        eduiItemCheckCreate(0, &attr, edpp_dpad_mode == 0, 1, edptlcbSetDpadMode, "Emitter Rotate"));
        eduiMenuAddItem(dpadmodemenu,

                        eduiItemCheckCreate(1, &attr, edpp_dpad_mode == 1, 1, edptlcbSetDpadMode, "Gravity Rotate"));
        eduiMenuAddItem(dpadmodemenu,

                        eduiItemCheckCreate(2, &attr, edpp_dpad_mode == 2, 1, edptlcbSetDpadMode, "Offset"));
        eduiMenuAddItem(dpadmodemenu,

                        eduiItemCheckCreate(3, &attr, edpp_dpad_mode == 3, 1, edptlcbSetDpadMode, "Reflections"));
        eduiMenuAttach(menu, dpadmodemenu);
        dpadmodemenu->x = menu->x + 10;
        dpadmodemenu->y = menu->y + 40;
    }
}

/* Moves the editor camera to where the game character was. */
void edptlcbJumpToGameLocation(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    item->highlight = 0;
    edcamSetPosAng(&entry_position, 0, 0);
}

void edptlcbCancelOrphanListMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_orphanlist_menu);
    edptl_orphanlist_menu = NULL;
}

/* Lists the instances whose effect type is gone. */
void edptlcbOrphanListMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    int i;

    edptl_orphanlist_menu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, edptlcbCancelOrphanListMenu, "Orphan List");
    if (edptl_orphanlist_menu != NULL) {
        for (i = 0; i < 512; i++) {
            if (edpp_ptls[i].type == -1) {
                eduiMenuAddItem(edptl_orphanlist_menu, eduiItemSelCreate(0, &edblack, 0, 0, NULL, edpp_ptls[i].name));
                edui_last_item->text_alignment = 0;
            }
        }
        eduiMenuAttach(menu, edptl_orphanlist_menu);
        edptl_orphanlist_menu->x = menu->x + 10;
        edptl_orphanlist_menu->y = menu->y + 40;
    }
}

void cbPtlCancelTypeMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptltypemenu);
    ptltypemenu = NULL;
}

void cbPtlCancelQuickDeleteMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_quickdel_menu);
    edptl_quickdel_menu = NULL;
}

/* Lists the effect types of the current list, to delete one. */
void cbPtlQuickDeleteMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    int i;
    int j;

    edptl_quickdel_menu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, cbPtlCancelQuickDeleteMenu, "Quick Delete");
    if (edptl_quickdel_menu != NULL) {
        for (i = 1; i < EDPP_MAX_TYPES; i++) {
            if (debtab[i] != NULL && debtab[i]->listid == edpp_effect_list) {
                for (j = 0; j < 512; j++) {
                    if (edpp_ptls[j].handle != -1 && edpp_ptls[j].handle != 99999 && edpp_ptls[j].type == i) {
                        eduiMenuAddItem(edptl_quickdel_menu, eduiItemSelCreate(i, &edblack, 0, 1, cbPtlQuickDeleteType, (char *)debtab[i]));
                        goto next;
                    }
                }
                eduiMenuAddItem(edptl_quickdel_menu, eduiItemSelCreate(i, &eddarkred, 0, 1, cbPtlQuickDeleteType, (char *)debtab[i]));
            }
        next:;
        }
        eduiMenuAttach(menu, edptl_quickdel_menu);
        edptl_quickdel_menu->x = menu->x + 10;
        edptl_quickdel_menu->y = menu->y + 40;
    }
}

void cbPtlCancelColMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlcolmenu);
    ptlcolmenu = NULL;
    grad_item = NULL;
    grad_alpha_item = NULL;
}

/* The colour and alpha (or distortion) gradients of the current type. */
void cbPtlColMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;
    int i;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        ptlcolmenu = eduiMenuCreate(70, 70, 250, 250, ed_fnt, cbPtlCancelColMenu, "Particle Colour");
        if (ptlcolmenu != NULL) {
            eduiMenuAddItem(ptlcolmenu, eduiItemGradPickCreate(0, &attr, cbPtlApplyGrad, "Colour Grad"));
            grad_item = edui_last_item;
            for (i = 0; i < 8; i++) {
                eduiGradStageAddRGB(grad_item, dt->colslot[i].t, dt->colslot[i].r / 255.0f, dt->colslot[i].g / 255.0f,
                                    dt->colslot[i].b / 255.0f);
                if (dt->colslot[i].t == 1.0f) {
                    break;
                }
            }
            if (dt->mat == 7) {
                eduiMenuAddItem(ptlcolmenu, eduiItemGreyGradPickCreate(0, &attr, cbPtlApplyGrad, "Distortion Grad"));
            } else {
                eduiMenuAddItem(ptlcolmenu, eduiItemGreyGradPickCreate(0, &attr, cbPtlApplyGrad, "Alpha Grad"));
            }
            grad_alpha_item = edui_last_item;
            for (i = 0; i < 8; i++) {
                eduiGradStageAddRGB(grad_alpha_item, dt->alpslot[i].t, dt->alpslot[i].a / 255.0f, dt->alpslot[i].a / 255.0f,
                                    dt->alpslot[i].a / 255.0f);
                if (dt->alpslot[i].t == 1.0f) {
                    break;
                }
            }
            if (dt->mat == 7) {
                eduiMenuAddItem(ptlcolmenu, eduiItemSliderCreate(0, &attr, 0, edptlcbChangeDistortX, 0.0f, 1.0f,

                                                                 dt->distortx, "X-axis Distortion"));
                eduiMenuAddItem(ptlcolmenu, eduiItemSliderCreate(0, &attr, 0, edptlcbChangeDistortY, 0.0f, 1.0f,

                                                                 dt->distorty, "Y-axis Distortion"));
            }
            eduiMenuAttach(menu, ptlcolmenu);
            ptlcolmenu->x = menu->x + 10;
            ptlcolmenu->y = menu->y + 40;
        }
    }
}

void cbPtlCancelJibMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptljibmenu);
    ptljibmenu = NULL;
    grad_jib_x_freq_item = NULL;
    grad_jib_x_amp_item = NULL;
    grad_jib_y_freq_item = NULL;
    grad_jib_y_amp_item = NULL;
}

/* The four jibber sliders of the current type. */
void cbPtlJibMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        ptljibmenu = eduiMenuCreate(70, 70, 180, 300, ed_fnt, cbPtlCancelJibMenu, "Particle Jibber");
        if (ptljibmenu != NULL) {
            eduiMenuAddItem(ptljibmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlApplyJib, 0.0f, 32.0f, dt->jibxfreq,

                                                             "Jibber X Freq"));
            grad_jib_x_freq_item = edui_last_item;
            eduiMenuAddItem(ptljibmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlApplyJib, 0.0f, 1000.0f, dt->jibxamp,

                                                             "Jibber X Amp"));
            grad_jib_x_amp_item = edui_last_item;
            eduiMenuAddItem(ptljibmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlApplyJib, 0.0f, 32.0f, dt->jibyfreq,

                                                             "Jibber Y Freq"));
            grad_jib_y_freq_item = edui_last_item;
            eduiMenuAddItem(ptljibmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlApplyJib, 0.0f, 1000.0f, dt->jibyamp,

                                                             "Jibber Y Amp"));
            grad_jib_y_amp_item = edui_last_item;
            eduiMenuAttach(menu, ptljibmenu);
            ptljibmenu->x = menu->x + 10;
            ptljibmenu->y = menu->y + 40;
        }
    }
}

void edptlcbCancelBounceMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_bounce_menu);
    edptl_bounce_menu = NULL;
}

/* The bounce plane's offset and factor of the current instance. */
void edptlcbBounceMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debkeydatatype *dk;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dk = &debkeydata[edpp_ptls[edpp_curr].handle];

        edptl_bounce_menu = eduiMenuCreate(70, 70, 200, 300, ed_fnt, edptlcbCancelBounceMenu, "Particle Bounce");
        if (edptl_bounce_menu != NULL) {
            eduiMenuAddItem(edptl_bounce_menu, eduiItemSliderCreate(0, &attr, 0, edptlcbApplyBounceOffset, (float)superscale * -2.0f,

                                                                    (float)superscale * 4.0f, dk->refoff, "Plane Offset"));
            eduiMenuAddItem(edptl_bounce_menu, eduiItemSliderCreate(0, &attr, 0, edptlcbApplyBounceFactor, 0.0f, 2.0f,

                                                                    dk->refbounce, "Bounce Factor"));
            eduiMenuAttach(menu, edptl_bounce_menu);
            edptl_bounce_menu->x = menu->x + 10;
            edptl_bounce_menu->y = menu->y + 40;
        }
    }
}

void edptlcbCancelGhostMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_ghost_menu);
    edptl_ghost_menu = NULL;
}

void edptlcbCancelStarMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_star_menu);
    edptl_star_menu = NULL;
}

/* The star effect's number of points and radius ratio. */
void edptlcbStarMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        edptl_star_menu = eduiMenuCreate(70, 70, 200, 300, ed_fnt, edptlcbCancelStarMenu, "Star Settings");
        if (edptl_star_menu != NULL) {
            eduiMenuAddItem(edptl_star_menu, eduiItemSliderCreateInt(0, &attr, 0, edptlcbApplyStarPoints, 3, 17,

                                                                     dt->starpoints, "Number of Points"));
            eduiMenuAddItem(edptl_star_menu, eduiItemSliderCreate(0, &attr, 0, edptlcbApplyStarRatio, 0.1f, 0.8f,

                                                                  dt->starratio, "Radius Ratio"));
            eduiMenuAttach(menu, edptl_star_menu);
            edptl_star_menu->x = menu->x + 10;
            edptl_star_menu->y = menu->y + 40;
        }
    }
}

void cbChangeNumCollSpheres(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->numspheres = (char)((EDUIITEM_SLIDER *)item)->actval;
    }
}

/* Gives the collision envelope the shape of the width gradient. */
void cbPtlDefaultCollEnv(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;
    int i;
    EDUIMENU *parent;

    parent = NULL;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        for (i = 0; i < 8; i++) {
            dt->sphereslot[i].t = dt->wslot[i].t;
            dt->sphereslot[i].r = dt->wslot[i].w / 10000.0f;
        }
    }
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
}

/* Writes the collision envelope gradient into the current type. */
void cbPtlApplyCollEnv(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIGPDATA graddata[8];
    int output;
    float minval;
    float maxval;
    debinftype *di;
    int i;

    if (coll_env_item != NULL) {
        output = eduiGradPickRead(coll_env_item, graddata, 8);
        if (output >= 2 && output <= 8 && edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
            di = CURR_DEBINFO;
            minval = di->minsize / 10000.0f;
            maxval = di->maxsize / 10000.0f;
            for (i = 0; i < output; i++) {
                di->sphereslot[i].t = graddata[i].pos;
                di->sphereslot[i].r = (maxval - minval) * graddata[i].r + minval;
            }
        }
    }
}

/* Picks the sound for one of the current type's four sound slots, then refreshes which
 * slots every placed instance has a sound on. */
void edptlcbSetSoundID(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    unsigned int slot;
    int id;
    int i;
    int j;

    edptl_soundid_menu = NULL;
    slot = (unsigned int)(item->uval >> 16);
    id = (int)(item->uval - (slot << 16));
    if (id == 9999) {
        id = -1;
    }
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->sounds[slot].id = id;
    }
    for (i = 0; i < 512; i++) {
        if (edpp_ptls[i].handle != -1 && edpp_ptls[i].handle != 99999) {
            debkeydata[edpp_ptls[i].handle].sounds = 0;
            for (j = 0; j < 4; j++) {
                if (debtab[debkeydata[edpp_ptls[i].handle].type]->sounds[j].id != -1) {
                    debkeydata[edpp_ptls[i].handle].sounds = 1;
                }
            }
        }
    }
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

/* Sets how one sound slot is triggered, then recomputes each instance's pending sounds. */
void edptlcbSetSoundControl(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    unsigned int slot;
    int i;

    edptl_soundcontrol_menu = NULL;
    slot = (unsigned int)(item->uval >> 16);
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->sounds[slot].type = (int)(item->uval - (slot << 16));
    }
    for (i = 0; i < 512; i++) {
        if (edpp_ptls[i].handle != -1 && edpp_ptls[i].handle != 99999) {
            debkeydata[edpp_ptls[i].handle].sound_next[0] = 9999;
            if (debtab[debkeydata[edpp_ptls[i].handle].type]->sounds[0].type == 4 ||
                debtab[debkeydata[edpp_ptls[i].handle].type]->sounds[0].type == 3) {
                debkeydata[edpp_ptls[i].handle].sound_next[0] = 1;
            }
            debkeydata[edpp_ptls[i].handle].sound_next[1] = 9999;
            if (debtab[debkeydata[edpp_ptls[i].handle].type]->sounds[1].type == 4 ||
                debtab[debkeydata[edpp_ptls[i].handle].type]->sounds[1].type == 3) {
                debkeydata[edpp_ptls[i].handle].sound_next[1] = 1;
            }
            debkeydata[edpp_ptls[i].handle].sound_next[2] = 9999;
            if (debtab[debkeydata[edpp_ptls[i].handle].type]->sounds[2].type == 4 ||
                debtab[debkeydata[edpp_ptls[i].handle].type]->sounds[2].type == 3) {
                debkeydata[edpp_ptls[i].handle].sound_next[2] = 1;
            }
            debkeydata[edpp_ptls[i].handle].sound_next[3] = 9999;
            if (debtab[debkeydata[edpp_ptls[i].handle].type]->sounds[3].type == 4 ||
                debtab[debkeydata[edpp_ptls[i].handle].type]->sounds[3].type == 3) {
                debkeydata[edpp_ptls[i].handle].sound_next[3] = 1;
            }
        }
    }
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

void edptlcbCancelSoundIDMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_soundid_menu);
    edptl_soundid_menu = NULL;
}

/* Lists the sounds a sound slot can play. */
void edptlcbSoundIDMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;
    int i;
    int sel;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    dt = CURR_DEBINFO;

    edptl_soundid_menu = eduiMenuCreate(70, 70, 180, 200, ed_fnt, edptlcbCancelSoundIDMenu, "Sound ID");
    if (edptl_soundid_menu != NULL) {
        eduiMenuAddItem(edptl_soundid_menu,
                        eduiItemCheckCreate((item->uval << 16) + 9999, &attr, dt->sounds[item->uval].id == -1, 0, edptlcbSetSoundID,

                                            "NONE"));
        for (i = 0; i < 930; i++) {
            if (g_soundInfo[i].name != NULL) {
                sel = dt->sounds[item->uval].id == i;
                eduiMenuAddItem(edptl_soundid_menu,
                                eduiItemCheckCreate((item->uval << 16) + i, &attr, sel, 1, edptlcbSetSoundID, g_soundInfo[i].name));
                if (sel == 1) {
                    edptl_soundid_menu->curr = edui_last_item;
                }
            }
        }
        eduiMenuAttach(menu, edptl_soundid_menu);
        edptl_soundid_menu->x = menu->x + 10;
        edptl_soundid_menu->y = menu->y + 40;
    }
}

void edptlcbCancelSoundControlMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_soundcontrol_menu);
    edptl_soundcontrol_menu = NULL;
}

/* How the sound slot is triggered. */
void edptlcbSoundControlMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    dt = CURR_DEBINFO;

    edptl_soundcontrol_menu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, edptlcbCancelSoundControlMenu, "Sound Control");
    if (edptl_soundcontrol_menu != NULL) {
        eduiMenuAddItem(edptl_soundcontrol_menu,
                        eduiItemCheckCreate(item->uval << 16, &attr, dt->sounds[item->uval].type == 0, 1, edptlcbSetSoundControl,

                                            "Off"));
        if (edui_last_item->highlight) {
            edptl_soundcontrol_menu->curr = edui_last_item;
        }
        eduiMenuAddItem(edptl_soundcontrol_menu,
                        eduiItemCheckCreate((item->uval << 16) + 1, &attr, dt->sounds[item->uval].type == 1, 1, edptlcbSetSoundControl,

                                            "On Edge"));
        if (edui_last_item->highlight) {
            edptl_soundcontrol_menu->curr = edui_last_item;
        }
        eduiMenuAddItem(edptl_soundcontrol_menu,
                        eduiItemCheckCreate((item->uval << 16) + 2, &attr, dt->sounds[item->uval].type == 2, 1, edptlcbSetSoundControl,

                                            "Off Edge"));
        if (edui_last_item->highlight) {
            edptl_soundcontrol_menu->curr = edui_last_item;
        }
        eduiMenuAddItem(edptl_soundcontrol_menu,
                        eduiItemCheckCreate((item->uval << 16) + 3, &attr, dt->sounds[item->uval].type == 3, 1, edptlcbSetSoundControl,

                                            "Per Particle"));
        if (edui_last_item->highlight) {
            edptl_soundcontrol_menu->curr = edui_last_item;
        }
        eduiMenuAddItem(edptl_soundcontrol_menu,
                        eduiItemCheckCreate((item->uval << 16) + 4, &attr, dt->sounds[item->uval].type == 4, 1, edptlcbSetSoundControl,

                                            "Continuous"));
        if (edui_last_item->highlight) {
            edptl_soundcontrol_menu->curr = edui_last_item;
        }
        eduiMenuAttach(menu, edptl_soundcontrol_menu);
        edptl_soundcontrol_menu->x = menu->x + 10;
        edptl_soundcontrol_menu->y = menu->y + 40;
    }
}

void edptlcbCancelSoundXMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_soundx_menu);
    edptl_soundx_menu = NULL;
}

/* One sound slot's sound and control. */
void edptlcbSoundXMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    char title[16];

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        sprintf(title, "Sound %d Menu", (int)(item->uval + 1));
        edptl_soundx_menu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, edptlcbCancelSoundXMenu, title);
        if (edptl_soundx_menu != NULL) {
            eduiMenuAddItem(edptl_soundx_menu,

                            eduiItemSelCreate(item->uval, &attr, 0, 0, edptlcbSoundIDMenu, "Sound ID..."));
            eduiMenuAddItem(edptl_soundx_menu,

                            eduiItemSelCreate(item->uval, &attr, 0, 0, edptlcbSoundControlMenu, "Sound Control..."));
            eduiMenuAttach(menu, edptl_soundx_menu);
            edptl_soundx_menu->x = menu->x + 10;
            edptl_soundx_menu->y = menu->y + 40;
        }
    }
}

void edptlcbCancelSoundsMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_sounds_menu);
    edptl_sounds_menu = NULL;
}

/* The four sound slots of the current type. */
void edptlcbSoundsMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    char title[16];
    int i;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        edptl_sounds_menu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, edptlcbCancelSoundsMenu, "Attached Sounds");
        if (edptl_sounds_menu != NULL) {
            for (i = 0; i < 4; i++) {
                sprintf(title, "Sound %d...", i + 1);
                eduiMenuAddItem(edptl_sounds_menu, eduiItemSelCreate(i, &attr, 0, 0, edptlcbSoundXMenu, title));
            }
            eduiMenuAttach(menu, edptl_sounds_menu);
            edptl_sounds_menu->x = menu->x + 10;
            edptl_sounds_menu->y = menu->y + 40;
        }
    }
}

void cbPtlCancelCollMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(collmenu);
    collmenu = NULL;
    coll_env_item = NULL;
}

/* Edits the collision envelope: its gradient and number of spheres. */
void cbPtlCollMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;
    float tval;
    int i;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        collmenu = eduiMenuCreate(70, 70, 180, 300, ed_fnt, cbPtlCancelCollMenu, "Collision Spheres");
        if (collmenu != NULL) {
            eduiMenuAddItem(collmenu,

                            eduiItemGreyGradPickCreate(0, &attr, cbPtlApplyCollEnv, "Collision Envelope"));
            coll_env_item = edui_last_item;
            for (i = 0; i < 8; i++) {
                if (dt->minsize == dt->maxsize) {
                    tval = 1.0f;
                } else {
                    tval = (dt->sphereslot[i].r - dt->minsize / 10000.0f) / ((dt->maxsize - dt->minsize) / 10000.0f);
                }
                eduiGradStageAddRGB(coll_env_item, dt->sphereslot[i].t, tval, tval, tval);
                if (dt->sphereslot[i].t == 1.0f) {
                    break;
                }
            }
            eduiMenuAddItem(collmenu, eduiItemSliderCreateInt(0, &attr, 0, cbChangeNumCollSpheres, 0, 8, dt->numspheres,

                                                              "Num Spheres"));
            eduiMenuAddItem(collmenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbPtlDefaultCollEnv, "Default Envelope"));
            eduiMenuAttach(menu, collmenu);
            collmenu->x = menu->x + 10;
            collmenu->y = menu->y + 40;
        }
    }
}

void cbChangeTorusLife(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->toruslife = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbChangeTorusRad1(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->torusbaseradius1 = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

void cbChangeTorusRad2(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        CURR_DEBINFO->torusbaseradius2 = ((EDUIITEM_SLIDER *)item)->actval;
    }
}

/* Writes the major radius envelope gradient into the current type. */
void cbPtlApplyTorusEnv1(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIGPDATA graddata[8];
    int output;
    debinftype *di;
    int i;

    if (torus_env1_item != NULL) {
        output = eduiGradPickRead(torus_env1_item, graddata, 8);
        if (output >= 2 && output <= 8 && edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
            di = CURR_DEBINFO;
            for (i = 0; i < output; i++) {
                di->torusradius1slot[i].t = graddata[i].pos;
                di->torusradius1slot[i].r = graddata[i].r;
            }
        }
    }
}

/* Writes the first minor radius envelope gradient into the current type. */
void cbPtlApplyTorusEnv2(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIGPDATA graddata[8];
    int output;
    debinftype *di;
    int i;

    if (torus_env2_item != NULL) {
        output = eduiGradPickRead(torus_env2_item, graddata, 8);
        if (output >= 2 && output <= 8 && edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
            di = CURR_DEBINFO;
            for (i = 0; i < output; i++) {
                di->torusradius2slot[i].t = graddata[i].pos;
                di->torusradius2slot[i].r = graddata[i].r;
            }
        }
    }
}

/* Writes the second minor radius envelope gradient into the current type. */
void cbPtlApplyTorusEnv3(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIGPDATA graddata[8];
    int output;
    debinftype *di;
    int i;

    if (torus_env3_item != NULL) {
        output = eduiGradPickRead(torus_env3_item, graddata, 8);
        if (output >= 2 && output <= 8 && edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
            di = CURR_DEBINFO;
            for (i = 0; i < output; i++) {
                di->torusradius3slot[i].t = graddata[i].pos;
                di->torusradius3slot[i].r = graddata[i].r;
            }
        }
    }
}

void cbPtlCancelTorusMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_torus_menu);
    edptl_torus_menu = NULL;
    torus_env1_item = NULL;
    torus_env2_item = NULL;
    torus_env3_item = NULL;
}

/* The collision torus: its base radii, life and three radius envelopes. */
void cbPtlTorusMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;
    float tval;
    int i;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        edptl_torus_menu = eduiMenuCreate(70, 70, 250, 250, ed_fnt, cbPtlCancelTorusMenu, "Collision Torus");
        if (edptl_torus_menu != NULL) {
            eduiMenuAddItem(edptl_torus_menu,
                            eduiItemSliderCreate(0, &attr, 0, cbChangeTorusLife, 0.0f, (float)superscale * 5.0f, dt->toruslife,

                                                 "Torus Life"));
            eduiMenuAddItem(edptl_torus_menu,
                            eduiItemSliderCreate(0, &attr, 0, cbChangeTorusRad1, 0.01f, (float)superscale * 5.0f, dt->torusbaseradius1,

                                                 "Base Major Radius"));
            eduiMenuAddItem(edptl_torus_menu,
                            eduiItemSliderCreate(0, &attr, 0, cbChangeTorusRad2, 0.01f, (float)superscale * 5.0f, dt->torusbaseradius2,

                                                 "Base Minor Radius"));
            eduiMenuAddItem(edptl_torus_menu,

                            eduiItemGreyGradPickCreate(0, &attr, cbPtlApplyTorusEnv1, "Major Radius Envelope"));
            torus_env1_item = edui_last_item;
            for (i = 0; i < 8; i++) {
                tval = dt->torusradius1slot[i].r;
                eduiGradStageAddRGB(torus_env1_item, dt->torusradius1slot[i].t, tval, tval, tval);
                if (dt->torusradius1slot[i].t == 1.0f) {
                    break;
                }
            }
            eduiMenuAddItem(edptl_torus_menu,

                            eduiItemGreyGradPickCreate(0, &attr, cbPtlApplyTorusEnv2, "Minor Radius Envelope 1"));
            torus_env2_item = edui_last_item;
            for (i = 0; i < 8; i++) {
                tval = dt->torusradius2slot[i].r;
                eduiGradStageAddRGB(torus_env2_item, dt->torusradius2slot[i].t, tval, tval, tval);
                if (dt->torusradius2slot[i].t == 1.0f) {
                    break;
                }
            }
            eduiMenuAddItem(edptl_torus_menu,

                            eduiItemGreyGradPickCreate(0, &attr, cbPtlApplyTorusEnv3, "Minor Radius Envelope 2"));
            torus_env3_item = edui_last_item;
            for (i = 0; i < 8; i++) {
                tval = dt->torusradius3slot[i].r;
                eduiGradStageAddRGB(torus_env3_item, dt->torusradius3slot[i].t, tval, tval, tval);
                if (dt->torusradius3slot[i].t == 1.0f) {
                    break;
                }
            }
            eduiMenuAttach(menu, edptl_torus_menu);
            edptl_torus_menu->x = menu->x + 10;
            edptl_torus_menu->y = menu->y + 40;
        }
    }
}

/* Sets or clears one damage flag of the current type. */
void cbPtlChangeDamageFlags(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        if (item->highlight) {
            dt->damageflags |= item->uval;
        } else {
            dt->damageflags &= ~item->uval;
        }
    }
}

void cbPtlCancelDamageFlagMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_damageflag_menu);
    edptl_damageflag_menu = NULL;
}

/* Whether the current type hurts the good guys, the evil ones, or both. */
void cbPtlDamageFlagMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        edptl_damageflag_menu = eduiMenuCreate(70, 70, 200, 250, ed_fnt, cbPtlCancelDamageFlagMenu, "Damage Flags");
        if (edptl_damageflag_menu != NULL) {
            eduiMenuAddItem(edptl_damageflag_menu, eduiItemToggleCreate(1, &edblack, dt->damageflags & 1, 1, cbPtlChangeDamageFlags,

                                                                        "Good"));
            eduiMenuAddItem(edptl_damageflag_menu, eduiItemToggleCreate(2, &edblack, (dt->damageflags >> 1) & 1, 2, cbPtlChangeDamageFlags,

                                                                        "Evil"));
        }
        eduiMenuAttach(menu, edptl_damageflag_menu);
        edptl_damageflag_menu->x = menu->x + 10;
        edptl_damageflag_menu->y = menu->y + 40;
    }
}

void cbPtlCancelDamageMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_damage_menu);
    edptl_damage_menu = NULL;
}

/* The damage settings: flags and collision shapes. */
void cbPtlDamageMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        edptl_damage_menu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, cbPtlCancelDamageMenu, "Particle Damage");
        if (edptl_damage_menu != NULL) {
            eduiMenuAddItem(edptl_damage_menu,

                            eduiItemSelCreate(1, &edblack, 0, 0, cbPtlDamageFlagMenu, "Damage Flags..."));
            eduiMenuAddItem(edptl_damage_menu,

                            eduiItemSelCreate(1, &edblack, 0, 0, cbPtlCollMenu, "Collision Spheres..."));
            eduiMenuAddItem(edptl_damage_menu,

                            eduiItemSelCreate(1, &edblack, 0, 0, cbPtlTorusMenu, "Collision Torus..."));
        }
        eduiMenuAttach(menu, edptl_damage_menu);
        edptl_damage_menu->x = menu->x + 10;
        edptl_damage_menu->y = menu->y + 40;
    }
}

void cbPtlCancelSizeMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlsizemenu);
    ptlsizemenu = NULL;
    grad_size_w_item = NULL;
    grad_size_h_item = NULL;
    grad_size_min_item = NULL;
    grad_size_max_item = NULL;
}

/* Particle size: width and height envelopes and the size range. */
void cbPtlSizeMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;
    float tval;
    int i;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        ptlsizemenu = eduiMenuCreate(70, 70, 220, 300, ed_fnt, cbPtlCancelSizeMenu, "Particle Size");
        if (ptlsizemenu != NULL) {
            eduiMenuAddItem(ptlsizemenu,

                            eduiItemGreyGradPickCreate(0, &attr, cbPtlApplySize, "Width Envelope"));
            grad_size_w_item = edui_last_item;
            for (i = 0; i < 8; i++) {
                if (dt->minsize == dt->maxsize) {
                    tval = 1.0f;
                } else {
                    tval = (dt->wslot[i].w - dt->minsize) / (dt->maxsize - dt->minsize);
                }
                eduiGradStageAddRGB(grad_size_w_item, dt->wslot[i].t, tval, tval, tval);
                if (dt->wslot[i].t == 1.0f) {
                    break;
                }
            }
            eduiMenuAddItem(ptlsizemenu,

                            eduiItemGreyGradPickCreate(0, &attr, cbPtlApplySize, "Height Envelope"));
            grad_size_h_item = edui_last_item;
            for (i = 0; i < 8; i++) {
                if (dt->minsize == dt->maxsize) {
                    tval = 1.0f;
                } else {
                    tval = (dt->hslot[i].h - dt->minsize) / (dt->maxsize - dt->minsize);
                }
                eduiGradStageAddRGB(grad_size_h_item, dt->hslot[i].t, tval, tval, tval);
                if (dt->hslot[i].t == 1.0f) {
                    break;
                }
            }
            eduiMenuAddItem(ptlsizemenu, eduiItemSliderCreate(0, &attr, 0, cbPtlApplySize, 0.0f, (float)superscale * 5000.0f, dt->minsize,

                                                              "Min Size"));
            grad_size_min_item = edui_last_item;
            eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
            eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            eduiMenuAddItem(ptlsizemenu, eduiItemSliderCreate(0, &attr, 0, cbPtlApplySize, 0.0f, (float)superscale * 5000.0f, dt->maxsize,

                                                              "Max Size"));
            grad_size_max_item = edui_last_item;
            eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
            eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            eduiMenuAddItem(ptlsizemenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbPtlCopySize, "Copy Width to Height"));
            eduiMenuAddItem(ptlsizemenu,

                            eduiItemSelCreate(2, &attr, 0, 0, cbPtlCopySize, "Copy Height to Width"));
            eduiMenuAttach(menu, ptlsizemenu);
            ptlsizemenu->x = menu->x + 10;
            ptlsizemenu->y = menu->y + 40;
        }
    }
}

void cbPtlCancelRotMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlrotmenu);
    ptlrotmenu = NULL;
    grad_rot_item = NULL;
    grad_rot_min_item = NULL;
    grad_rot_max_item = NULL;
}

/* Particle rotation: the rotation envelope and its range, in degrees. */
void cbPtlRotMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;
    float tval;
    int i;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        ptlrotmenu = eduiMenuCreate(70, 70, 180, 300, ed_fnt, cbPtlCancelRotMenu, "Particle Rotation");
        if (ptlrotmenu != NULL) {
            eduiMenuAddItem(ptlrotmenu,

                            eduiItemGreyGradPickCreate(0, &attr, cbPtlApplyRot, "Rotation Envelope"));
            grad_rot_item = edui_last_item;
            for (i = 0; i < 8; i++) {
                if (dt->minrot == dt->maxrot) {
                    tval = 1.0f;
                } else {
                    tval = (dt->rotslot[i].r * 0.005493164f - dt->minrot) / (dt->maxrot - dt->minrot);
                }
                eduiGradStageAddRGB(grad_rot_item, dt->rotslot[i].t, tval, tval, tval);
                if (dt->rotslot[i].t == 1.0f) {
                    break;
                }
            }
            eduiMenuAddItem(ptlrotmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlApplyRot, -720.0f, 1440.0f, dt->minrot,

                                                             "Min Rotation"));
            grad_rot_min_item = edui_last_item;
            eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
            eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            eduiMenuAddItem(ptlrotmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlApplyRot, -720.0f, 1440.0f, dt->maxrot,

                                                             "Max Rotation"));
            grad_rot_max_item = edui_last_item;
            eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
            eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            eduiMenuAttach(menu, ptlrotmenu);
            ptlrotmenu->x = menu->x + 10;
            ptlrotmenu->y = menu->y + 40;
        }
    }
}

void cbPtlChangeRepeatFlag(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        if (item->highlight & 1) {
            CURR_DEBINFO->repeatflag = 1;
        } else {
            CURR_DEBINFO->repeatflag = 0;
        }
    }
}

/* Locks the repeat box's x and z sizes together; turning it on copies x into z. */
void edptlChangeRepeatBoxXZLock(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    int old;
    debinftype *dt;

    old = edptl_repeatboxxzlock;
    edptl_repeatboxxzlock = item->highlight & 1;
    if (old == 0 && edptl_repeatboxxzlock == 1) {
        dt = CURR_DEBINFO;
        dt->repeatbox.z = dt->repeatbox.x;
        eduiItemSliderSetVal(repeatbox_z_item, dt->repeatbox.z);
    }
}

void edptlChangeRepeatBox(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;
    EDUIITEM *it = item;
    float v;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        if (it->uval == 0) {
            v = ((EDUIITEM_SLIDER *)it)->actval;
            dt->repeatbox.x = v;
            if (edptl_repeatboxxzlock != 0 && repeatbox_z_item != NULL) {
                dt->repeatbox.z = v;
                eduiItemSliderSetVal(repeatbox_z_item, v);
            }
        } else if (it->uval == 1) {
            dt->repeatbox.y = ((EDUIITEM_SLIDER *)it)->actval;
        } else if (it->uval == 2) {
            v = ((EDUIITEM_SLIDER *)it)->actval;
            dt->repeatbox.z = v;
            if (edptl_repeatboxxzlock != 0 && repeatbox_x_item != NULL) {
                dt->repeatbox.x = v;
                eduiItemSliderSetVal(repeatbox_x_item, v);
            }
        }
    }
}

void cbPtlCancelRepeatBoxMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_repeatbox_menu);
    edptl_repeatbox_menu = NULL;
    repeatbox_x_item = NULL;
    repeatbox_z_item = NULL;
}

/* The box the effect repeats within. */
void cbPtlRepeatBoxMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        edptl_repeatbox_menu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, cbPtlCancelRepeatBoxMenu, "Repeat Box");
        if (edptl_repeatbox_menu != NULL) {
            eduiMenuAddItem(edptl_repeatbox_menu, eduiItemToggleCreate(0, &edblack, edptl_repeatboxxzlock, 1, edptlChangeRepeatBoxXZLock,

                                                                       "XZ Lock"));
            eduiMenuAddItem(edptl_repeatbox_menu,
                            eduiItemSliderCreate(0, &edblack, 0, edptlChangeRepeatBox, 0.1f, (float)superscale * 5.0f, dt->repeatbox.x,

                                                 "Repeat Box X"));
            repeatbox_x_item = edui_last_item;
            eduiMenuAddItem(edptl_repeatbox_menu,
                            eduiItemSliderCreate(1, &edblack, 0, edptlChangeRepeatBox, 0.1f, (float)superscale * 5.0f, dt->repeatbox.y,

                                                 "Repeat Box Y"));
            eduiMenuAddItem(edptl_repeatbox_menu,
                            eduiItemSliderCreate(2, &edblack, 0, edptlChangeRepeatBox, 0.1f, (float)superscale * 5.0f, dt->repeatbox.z,

                                                 "Repeat Box Z"));
            repeatbox_z_item = edui_last_item;
            eduiMenuAttach(menu, edptl_repeatbox_menu);
            edptl_repeatbox_menu->x = menu->x + 10;
            edptl_repeatbox_menu->y = menu->y + 40;
        }
    }
}

void cbPtlCancelCutOffMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlcutoffmenu);
    ptlcutoffmenu = NULL;
}

/* Repeat and the cut-off radii. */
void cbPtlCutOffMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        ptlcutoffmenu = eduiMenuCreate(70, 70, 250, 200, ed_fnt, cbPtlCancelCutOffMenu, "Repeat / Radii");
        if (ptlcutoffmenu != NULL) {
            eduiMenuAddItem(ptlcutoffmenu, eduiItemToggleCreate(0, &edblack, dt->repeatflag != 0, 1, cbPtlChangeRepeatFlag,

                                                                "Repeat"));
            eduiMenuAddItem(ptlcutoffmenu,

                            eduiItemSelCreate(1, &edblack, 0, 0, cbPtlRepeatBoxMenu, "Repeat Box..."));
            eduiMenuAddItem(ptlcutoffmenu,
                            eduiItemSliderCreate(0, &edblack, 0, cbPtlChangeCutOff, 0.0f, (float)superscale * 25.0f, dt->cutoff,

                                                 "CutOff Rad"));
            eduiMenuAddItem(ptlcutoffmenu,
                            eduiItemSliderCreate(0, &edblack, 0, cbPtlChangeCutOn, 0.0f, (float)superscale * 25.0f, dt->cuton,

                                                 "CutOn Rad"));
            eduiMenuAddItem(ptlcutoffmenu,
                            eduiItemSliderCreate(0, &edblack, 0, cbPtlChangeDrawCutOff, 0.0f, (float)superscale * 25.0f, dt->drawcutoff,

                                                 "DrawCutOff Rad"));
            eduiMenuAddItem(ptlcutoffmenu,
                            eduiItemSliderCreate(0, &edblack, 0, cbPtlChangeSoundCutOff, 0.0f, (float)superscale * 25.0f, dt->soundcutoff,

                                                 "SoundCutOff Rad"));
            eduiMenuAddItem(ptlcutoffmenu,
                            eduiItemSliderCreate(0, &edblack, 0, cbPtlChangeCameraCutOff, 0.0f, (float)superscale * 5.0f, dt->camcutoff,

                                                 "CameraCutOff Rad"));
            eduiMenuAttach(menu, ptlcutoffmenu);
            ptlcutoffmenu->x = menu->x + 10;
            ptlcutoffmenu->y = menu->y + 40;
        }
    }
}

void cbPtlCancelVarEmitMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlvaremitmenu);
    ptlvaremitmenu = NULL;
}

/* Emitter variation: depends on the generator's sort type. */
void cbPtlVarEmitMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        ptlvaremitmenu = eduiMenuCreate(70, 70, 180, 300, ed_fnt, cbPtlCancelVarEmitMenu, "Emitter Variation");
        if (ptlvaremitmenu != NULL) {
            if (dt->gensort == 0 || dt->gensort == 8 || dt->gensort == 9 || dt->gensort == 10) {
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeX, 0.0f, (float)superscale * 5.0f, dt->variable_emit.x,

                                                     "Rand Emit X"));
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeY, 0.0f, (float)superscale * 5.0f, dt->variable_emit.y,

                                                     "Rand Emit Y"));
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeZ, 0.0f, (float)superscale * 5.0f, dt->variable_emit.z,

                                                     "Rand Emit Z"));
            } else if (dt->gensort == 6 || dt->gensort == 12) {
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeX, 0.0f, (float)superscale * 5.0f, dt->variable_emit.x,

                                                     "Rand Mag X"));
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeY, 0.0f, 180.0f, dt->variable_emit.y * 0.005493164f,

                                                     "Rand Rot Y"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeZ, 0.0f, 180.0f, dt->variable_emit.z * 0.005493164f,

                                                     "Rand Rot Z"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            } else if (dt->gensort == 7) {
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeX, 0.0f, (float)superscale * 5.0f, dt->variable_emit.x,

                                                     "Rand Mag"));
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeY, -90.0f, 180.0f, dt->variable_emit.y * 0.005493164f,

                                                     "Step Rot Y"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeZ, -90.0f, 180.0f, dt->variable_emit.z * 0.005493164f,

                                                     "Step Rot Z"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            } else if (dt->gensort == 11) {
                eduiMenuAddItem(ptlvaremitmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeX, 0.0f, (float)superscale * 5.0f,
                                                                     dt->variable_emit.x, "Rand Mag X"));
                eduiMenuAddItem(ptlvaremitmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeY, 0.0f, 180.0f,
                                                                     dt->variable_emit.y * 0.005493164f, "Rand Rot Y"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                eduiMenuAddItem(ptlvaremitmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeZ, 0.0f, 90.0f,
                                                                     dt->variable_emit.z * 0.005493164f, "Rand Rot Z"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            }
            eduiMenuAttach(menu, ptlvaremitmenu);
            ptlvaremitmenu->x = menu->x + 10;
            ptlvaremitmenu->y = menu->y + 40;
        }
    }
}

void cbPtlCancelVarStartMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlvarstartmenu);
    ptlvarstartmenu = NULL;
}

/* Starting position variation: depends on the generator's sort type. */
void cbPtlVarStartMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        if (dt->gensort == 0 || dt->gensort == 8 || dt->gensort == 9 || dt->gensort == 10) {
            ptlvarstartmenu = eduiMenuCreate(70, 70, 180, 300, ed_fnt, cbPtlCancelVarStartMenu, "Random Start");
        } else if (dt->gensort == 6 || dt->gensort == 7 || dt->gensort == 11 || dt->gensort == 12) {
            ptlvarstartmenu = eduiMenuCreate(70, 70, 180, 300, ed_fnt, cbPtlCancelVarStartMenu, "Base Emit Vector");
        }
        if (ptlvarstartmenu != NULL) {
            if (dt->gensort == 0 || dt->gensort == 8 || dt->gensort == 9 || dt->gensort == 10) {
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeX, 0.0f, (float)superscale * 5.0f, dt->variable_start.x,

                                                     "Rand Start X"));
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeY, 0.0f, (float)superscale * 5.0f, dt->variable_start.y,

                                                     "Rand Start Y"));
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeZ, 0.0f, (float)superscale * 5.0f, dt->variable_start.z,

                                                     "Rand Start Z"));
            } else if (dt->gensort == 6 || dt->gensort == 7 || dt->gensort == 12) {
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeX, 0.0f, (float)superscale * 5.0f, dt->variable_start.x,

                                                     "Base Mag"));
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeY, -180.0f, 360.0f, dt->variable_start.y * 0.005493164f,

                                                     "Base Rot Y"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeZ, -180.0f, 180.0f, dt->variable_start.z * 0.005493164f,

                                                     "Base Rot Z"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            } else if (dt->gensort == 11) {
                eduiMenuAddItem(ptlvarstartmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeX, 0.0f, (float)superscale * 5.0f,
                                                                      dt->variable_start.x, "Base Mag"));
                eduiMenuAddItem(ptlvarstartmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeY, -180.0f, 360.0f,
                                                                      dt->variable_start.y * 0.005493164f, "Base Rot Y"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                eduiMenuAddItem(ptlvarstartmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeZ, -90.0f, 180.0f,
                                                                      dt->variable_start.z * 0.005493164f, "Base Rot Z"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            }
            if (dt->gensort == 6 || dt->gensort == 12) {
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &attr, 0, edptlcbChangeRampTime, 0.0f, (float)superscale, dt->ramptime,

                                                     "Ramp Time"));
            }
            eduiMenuAttach(menu, ptlvarstartmenu);
            ptlvarstartmenu->x = menu->x + 10;
            ptlvarstartmenu->y = menu->y + 40;
        }
    }
}

void cbPtlCancelStartVelMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlstartvelmenu);
    ptlstartvelmenu = NULL;
}

/* The start velocity: depends on the generator's sort type. */
void cbPtlStartVelMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        if (dt->gensort == 0 || dt->gensort == 8 || dt->gensort == 9 || dt->gensort == 10) {
            ptlstartvelmenu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, cbPtlCancelStartVelMenu, "Start Velocity");
        } else if (dt->gensort == 6 || dt->gensort == 7 || dt->gensort == 11 || dt->gensort == 12) {
            ptlstartvelmenu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, cbPtlCancelStartVelMenu, "Emit Point Velocity");
        }
        if (ptlstartvelmenu != NULL) {
            if (dt->gensort == 0 || dt->gensort == 8 || dt->gensort == 9 || dt->gensort == 10) {
                eduiMenuAddItem(ptlstartvelmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeX, -5.0f, (float)superscale * 10.0f, dt->start_velocity.x,

                                                     "Start Vel X"));
                eduiMenuAddItem(ptlstartvelmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeY, -5.0f, (float)superscale * 10.0f, dt->start_velocity.y,

                                                     "Start Vel Y"));
                eduiMenuAddItem(ptlstartvelmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeZ, -5.0f, (float)superscale * 10.0f, dt->start_velocity.z,

                                                     "Start Vel Z"));
            } else if (dt->gensort == 6 || dt->gensort == 7 || dt->gensort == 12) {
                eduiMenuAddItem(ptlstartvelmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeX, 0.0f, (float)superscale * 5.0f, dt->start_velocity.x,

                                                     "Mag Velocity"));
                eduiMenuAddItem(ptlstartvelmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeY, -180.0f, 360.0f, dt->start_velocity.y * 0.005493164f,

                                                     "Rot Y Vel"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                eduiMenuAddItem(ptlstartvelmenu,
                                eduiItemSliderCreate(0, &attr, 0, cbPtlChangeZ, -180.0f, 180.0f, dt->start_velocity.z * 0.005493164f,

                                                     "Rot Z Vel"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            } else if (dt->gensort == 11) {
                eduiMenuAddItem(ptlstartvelmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeX, 0.0f, (float)superscale * 5.0f,
                                                                      dt->start_velocity.x, "Mag Velocity"));
                eduiMenuAddItem(ptlstartvelmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeY, -180.0f, 360.0f,
                                                                      dt->start_velocity.y * 0.005493164f, "Rot Y Vel"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                eduiMenuAddItem(ptlstartvelmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeZ, -90.0f, 180.0f,
                                                                      dt->start_velocity.z * 0.005493164f, "Rot Z Vel"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            }
            if (dt->gensort == 6 || dt->gensort == 12) {
                eduiMenuAddItem(ptlstartvelmenu, eduiItemSliderCreate(0, &attr, 0, edptlcbChangeRampTime, 0.0f, (float)superscale,
                                                                      dt->ramptime, "Ramp Time"));
            }
            eduiMenuAttach(menu, ptlstartvelmenu);
            ptlstartvelmenu->x = menu->x + 10;
            ptlstartvelmenu->y = menu->y + 40;
        }
    }
}

void edptlcbSetScaleFactor(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    edpp_scale_factor = ((EDUIITEM_SLIDER *)item)->actval;
}

/* Rescales the current type by the chosen factor and closes the menu. */
void edptlcbApplyScaleFactor(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *parent;

    parent = NULL;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        DebrisReScale(debkeydata[edpp_ptls[edpp_curr].handle].type, edpp_scale_factor);
    }
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
}

void edptlcbCancelScaleEffectMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_scaleeffect_menu);
    edptl_scaleeffect_menu = NULL;
}

/* Scales the whole effect. */
void edptlcbScaleEffectMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        edptl_scaleeffect_menu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, edptlcbCancelScaleEffectMenu, "Scale Effect");
        if (edptl_scaleeffect_menu != NULL) {
            eduiMenuAddItem(edptl_scaleeffect_menu,
                            eduiItemSliderCreate(0, &edblack, 0, edptlcbSetScaleFactor, 0.1f, 9.9f, edpp_scale_factor,

                                                 "Scale Factor"));
            eduiMenuAddItem(edptl_scaleeffect_menu, eduiItemSelCreate(1, &edblack, 0, 0, edptlcbApplyScaleFactor, "Scale Effect"));
            eduiMenuAttach(menu, edptl_scaleeffect_menu);
            edptl_scaleeffect_menu->x = menu->x + 10;
            edptl_scaleeffect_menu->y = menu->y + 40;
        }
    }
}

void cbPtlChangeSScale(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    superscale = (int)((EDUIITEM_SLIDER *)item)->actval;
}

void cbPtlCancelSScaleMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(sscalemenu);
    sscalemenu = NULL;
}

/* The scale of the sliders' ranges in the other menus. */
void cbPtlSScaleMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    sscalemenu = eduiMenuCreate(70, 70, 180, 300, ed_fnt, cbPtlCancelSScaleMenu, "Super Scale");
    if (sscalemenu != NULL) {
        eduiMenuAddItem(sscalemenu, eduiItemSliderCreateInt(0, &attr, 0, cbPtlChangeSScale, 1, 99, superscale, "Super Scale"));
        eduiMenuAttach(menu, sscalemenu);
        sscalemenu->x = menu->x + 10;
        sscalemenu->y = menu->y + 40;
    }
}

void cbPtlChangePriority(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    edpp_ptls[edpp_curr].priority = (unsigned short)((EDUIITEM_SLIDER *)item)->actval;
    debkeydata[edpp_ptls[edpp_curr].handle].priority = (unsigned short)((EDUIITEM_SLIDER *)item)->actval;
}

void cbPtlToggleDynamicPriority(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    edpp_ptls[edpp_curr].dynamic_priority = item->highlight & 1;
    debkeydata[edpp_ptls[edpp_curr].handle].dynamic_priority = item->highlight & 1;
}

void cbPtlCancelInstanceSettingsMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(edptl_instancesettings_menu);
    edptl_instancesettings_menu = NULL;
}

/* The current instance's priority and its scale. */
void cbPtlInstanceSettingsMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        edptl_instancesettings_menu =

            eduiMenuCreate(70, 70, 250, 300, ed_fnt, cbPtlCancelInstanceSettingsMenu, "Instance Settings");
        if (edptl_instancesettings_menu != NULL) {
            eduiMenuAddItem(edptl_instancesettings_menu,
                            eduiItemSliderCreateInt(0, &edblack, 0, cbPtlChangePriority, 0, 0xffff, edpp_ptls[edpp_curr].priority,

                                                    "Base Priority"));
            eduiMenuAddItem(edptl_instancesettings_menu,
                            eduiItemToggleCreate(1, &edblack, edpp_ptls[edpp_curr].dynamic_priority, 1, cbPtlToggleDynamicPriority,

                                                 "Dynamic Priority"));
            eduiMenuAddItem(edptl_instancesettings_menu,

                            eduiItemSelCreate(1, &edblack, 0, 0, edptlcbScaleEffectMenu, "Scale Effect..."));
            eduiMenuAttach(menu, edptl_instancesettings_menu);
            edptl_instancesettings_menu->x = menu->x + 10;
            edptl_instancesettings_menu->y = menu->y + 40;
        }
    }
}

/* Applies the texture picker's rectangle to the current type. */
void cbPtlChangeTextureSelect(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *parent;
    debinftype *dt;

    parent = NULL;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        dt->u1 = ((EDUIITEM_TEXTUREPICK *)item)->x[0] * 256.0f + 524288.0f;
        dt->v1 = ((EDUIITEM_TEXTUREPICK *)item)->y[0] * 256.0f + 524288.0f;
        dt->u2 = ((EDUIITEM_TEXTUREPICK *)item)->x[1] * 256.0f + 524288.0f;
        dt->v2 = ((EDUIITEM_TEXTUREPICK *)item)->y[1] * 256.0f + 524288.0f;
        if (menu->parent != NULL) {
            parent = menu->parent;
            eduiMenuDetach(menu);
        }
        if (menu->OnCancel != NULL) {
            menu->OnCancel(menu, parent);
        }
        GenericDebinfoDmaTypeUpdate(dt);
    }
}

/* The texture picker: the current type's texture rectangle. */
void cbPtlTextureSelectMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;
    EDUIITEM_TEXTUREPICK *tp;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        if (textureselectmenu == NULL) {
            textureselectmenu = eduiMenuCreate(70, 70, 180, 300, ed_fnt, NULL, "Texture Select");
            if (textureselectmenu != NULL) {
                eduiMenuAddItem(textureselectmenu, eduiItemTexturePickCreate(0, &attr, cbPtlChangeTextureSelect, "Texture Select"));
                tp = (EDUIITEM_TEXTUREPICK *)edui_last_item;
                tp->mtl = DebMat[1];
                tp->x[0] = (dt->u1 - 524288.0f) / 256.0f;
                tp->y[0] = (dt->v1 - 524288.0f) / 256.0f;
                tp->x[1] = (dt->u2 - 524288.0f) / 256.0f;
                tp->y[1] = (dt->v2 - 524288.0f) / 256.0f;
            }
        }
        if (textureselectmenu != NULL) {
            eduiMenuAttach(menu, textureselectmenu);
            textureselectmenu->x = menu->x + 10;
            textureselectmenu->y = menu->y + 40;
        }
    }
}

/* Picks the current type's blend mode, which changes how its instances are drawn. */
void cbPtlSelTextureType(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *parent;
    debinftype *dt;
    int type;
    int i;

    parent = NULL;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        type = debkeydata[edpp_ptls[edpp_curr].handle].type;
        dt = debtab[type];
        if (dt->mat != item->uval) {
            if (item->uval == 2) {
                edpp_ptls[edpp_curr].priority = 50000;
            } else if (item->uval == 3) {
                edpp_ptls[edpp_curr].priority = 40000;
            } else if (item->uval == 0) {
                edpp_ptls[edpp_curr].priority = 30000;
            } else if (item->uval == 7) {
                edpp_ptls[edpp_curr].priority = 20000;
            }
        }
        if (item->uval != 7 && dt->mat == 7) {
            dt->drawflag = 0;
        }
        if (item->uval == 7) {
            dt->drawflag = 2;
        }
        if (item->uval != 7 && CURR_DEBINFO->mat != 7) {
            dt->mat = item->uval;
        } else {
            for (i = 0; i < 512; i++) {
                if (edpp_ptls[i].type == type && edpp_ptls[i].handle != -1 && edpp_ptls[i].handle != 99999) {
                    DebFreeInstantly(&edpp_ptls[i].handle);
                    edpp_ptls[i].handle = 99999;
                }
            }
            dt->mat = item->uval;
            GenericDebinfoDmaTypeUpdate(dt);
            for (i = 0; i < 512; i++) {
                if (edpp_ptls[i].type == type && edpp_ptls[i].handle == 99999) {
                    edpp_ptls[i].handle = -1;
                    AddDebrisEffect(&edpp_ptls[i].handle, edpp_ptls[i].type, edpp_ptls[i].pos.x, edpp_ptls[i].pos.y, edpp_ptls[i].pos.z);
                    if (edpp_ptls[i].handle != -1) {
                        debkeydata[edpp_ptls[i].handle].created = 0;
                        DebrisOrientation(edpp_ptls[i].handle, edpp_ptls[i].rotz, edpp_ptls[i].roty);
                        DebrisEmitterOrientation(edpp_ptls[i].handle, edpp_ptls[i].emitrotz, edpp_ptls[i].emitroty, edpp_ptls[i].emitrotx);
                        DebrisStartOffset(edpp_ptls[i].handle, edpp_ptls[i].offset);
                        DebrisSetTrigger(edpp_ptls[i].handle, edpp_ptls[i].trigger_type, edpp_ptls[i].trigger_id, edpp_ptls[i].trigger_var);
                        DebrisReflectionOrientation(edpp_ptls[i].handle, edpp_ptls[i].refrotz, edpp_ptls[i].refroty, edpp_ptls[i].refoff,
                                                    edpp_ptls[i].refbounce);
                        DebrisSetGroupID(edpp_ptls[i].handle, edpp_ptls[i].group_id);
                        DebrisSetRoomID(edpp_ptls[i].handle, edpp_page_scene[edpp_ptls[i].pageid]);
                    } else {
                        edpp_ptls[i].handle = 99999;
                    }
                }
            }
        }
    }
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
}

void cbPtlCancelTextureMenu(EDUIMENU *menu, EDUIMENU *parent) {
    if (textureselectmenu != NULL) {
        eduiMenuDestroy(textureselectmenu);
        textureselectmenu = NULL;
    }
    eduiMenuDestroy(texturemenu);
    texturemenu = NULL;
}

/* Blend mode and texture of the current type. */
void cbPtlTextureMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        texturemenu = eduiMenuCreate(70, 70, 180, 300, ed_fnt, cbPtlCancelTextureMenu, "Texture");
        if (texturemenu != NULL) {
            eduiMenuAddItem(texturemenu, eduiItemCheckCreate(0, &attr, dt->mat == 0, 1, cbPtlSelTextureType,

                                                             "Addative"));
            eduiMenuAddItem(texturemenu, eduiItemCheckCreate(2, &attr, dt->mat == 2, 1, cbPtlSelTextureType,

                                                             "Modulative"));
            eduiMenuAddItem(texturemenu, eduiItemCheckCreate(3, &attr, dt->mat == 3, 1, cbPtlSelTextureType,

                                                             "Subtractive"));
            if (dt->gensort != 0 && dt->gensort != 8) {
                eduiMenuAddItem(texturemenu,

                                eduiItemSelCreate(7, &edgrey, 0, 0, NULL, "Glass"));
            } else {
                eduiMenuAddItem(texturemenu, eduiItemCheckCreate(7, &attr, dt->mat == 7, 1, cbPtlSelTextureType, "Glass"));
            }
            if (dt->mat == 7) {
                eduiMenuAddItem(texturemenu,

                                eduiItemSelCreate(1, &edgrey, 0, 0, NULL, "Texture Selector..."));
            } else {
                eduiMenuAddItem(texturemenu, eduiItemSelCreate(1, &attr, 0, 0, cbPtlTextureSelectMenu, "Texture Selector..."));
            }
            eduiMenuAttach(menu, texturemenu);
            texturemenu->x = menu->x + 10;
            texturemenu->y = menu->y + 40;
        }
    }
}

void cbPtlChangeIvalOn(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        dt->ival_on = ((EDUIITEM_SLIDER *)item)->actval;
        UpdateTotalPtls(dt);
    }
}

void cbPtlChangeIvalOnRan(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        dt->ival_on_ran = ((EDUIITEM_SLIDER *)item)->actval;
        UpdateTotalPtls(dt);
    }
}

void cbPtlChangeIvalOff(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        dt->ival_off = ((EDUIITEM_SLIDER *)item)->actval;
        UpdateTotalPtls(dt);
    }
}

void cbPtlChangeIvalOffRan(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        dt->ival_off_ran = ((EDUIITEM_SLIDER *)item)->actval;
        UpdateTotalPtls(dt);
    }
}

void cbPtlCancelEmitTimeMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(emittimemenu);
    emittimemenu = NULL;
}

/* The emitter's on and off times. */
void cbPtlEmitTimeMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        emittimemenu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, cbPtlCancelEmitTimeMenu, "Emitter Timing");
        if (emittimemenu != NULL) {
            eduiMenuAddItem(emittimemenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeIvalOn, 0.01f, (float)superscale * 5.0f, dt->ival_on,

                                                               "On Time"));
            eduiMenuAddItem(emittimemenu,
                            eduiItemSliderCreate(0, &attr, 0, cbPtlChangeIvalOnRan, 0.0f, (float)superscale * 5.0f, dt->ival_on_ran,

                                                 "Random On Time"));
            eduiMenuAddItem(emittimemenu,
                            eduiItemSliderCreate(0, &attr, 0, cbPtlChangeIvalOff, 0.0f, (float)superscale * 5.0f, dt->ival_off,

                                                 "Off Time"));
            eduiMenuAddItem(emittimemenu,
                            eduiItemSliderCreate(0, &attr, 0, cbPtlChangeIvalOffRan, 0.0f, (float)superscale * 5.0f, dt->ival_off_ran,

                                                 "Random Off Time"));
            eduiMenuAttach(menu, emittimemenu);
            emittimemenu->x = menu->x + 10;
            emittimemenu->y = menu->y + 40;
        }
    }
}

void cbPtlCancelEmitVelMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlemitvelmenu);
    ptlemitvelmenu = NULL;
}

/* The emission velocity. */
void cbPtlEmitVelMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        ptlemitvelmenu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, cbPtlCancelEmitVelMenu, "Emitter Vel");
        if (ptlemitvelmenu != NULL) {
            eduiMenuAddItem(ptlemitvelmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeEmitVel, -((float)superscale * 10.0f),
                                                                 (float)superscale * 20.0f, dt->emitmag, "Emitter Vel"));
            eduiMenuAttach(menu, ptlemitvelmenu);
            ptlemitvelmenu->x = menu->x + 10;
            ptlemitvelmenu->y = menu->y + 40;
        }
    }
}

void cbPtlCancelGravMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlgravmenu);
    ptlgravmenu = NULL;
}

/* Gravity. */
void cbPtlGravMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        ptlgravmenu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, cbPtlCancelGravMenu, "Gravity");
        if (ptlgravmenu != NULL) {
            eduiMenuAddItem(ptlgravmenu, eduiItemSliderCreate(0, &attr, 0, cbPtlChangeGrav, (float)superscale * -10.0f,
                                                              (float)superscale * 20.0f, dt->grav, "Gravity"));
            eduiMenuAttach(menu, ptlgravmenu);
            ptlgravmenu->x = menu->x + 10;
            ptlgravmenu->y = menu->y + 40;
        }
    }
}

/* Writes the effect types of one list (and, for pages, the placed instances) to a file. */
int edppSaveEffects(char *file, char list) {
    int numeffects;
    int numptls;
    int i;
    int j;
    int numsounds;
    char listin;

    numeffects = 0;
    numptls = 0;
    listin = list;
    if (list == 6) {
        list = 1;
    }
    for (i = 1; i < EDPP_MAX_TYPES; i++) {
        if (debtab[i] != NULL && (effecttypes[i].listid == list || list == 2)) {
            numeffects++;
        }
    }
    if (edpp_usememcard != 0) {
        EdFileSetMedia(2);
    } else {
        EdFileSetMedia(1);
    }
    if (EdFileOpen(file, 1)) {
        EdFileSetReadWrongEndianess(1);
        EdFileWriteInt(0x25);
        EdFileWriteInt(numeffects);
        for (i = 1; i < EDPP_MAX_TYPES; i++) {
            if (debtab[i] != NULL && (effecttypes[i].listid == list || list == 2)) {
                EdFileWrite(&effecttypes[i], 16);
                EdFileWriteShort(effecttypes[i].partspersec);
                EdFileWriteShort(effecttypes[i].debnum);
                EdFileWriteFloat(effecttypes[i].ival_offset);
                EdFileWriteFloat(effecttypes[i].ival_on);
                EdFileWriteFloat(effecttypes[i].ival_on_ran);
                EdFileWriteFloat(effecttypes[i].ival_off);
                EdFileWriteFloat(effecttypes[i].ival_off_ran);
                EdFileWriteChar(effecttypes[i].gensort);
                EdFileWriteChar(effecttypes[i].gencode);
                EdFileWriteChar(effecttypes[i].csdisable);
                EdFileWriteChar(effecttypes[i].mat);
                EdFileWriteChar(effecttypes[i].efftab);
                EdFileWriteFloat(effecttypes[i].radius);
                EdFileWriteFloat(effecttypes[i].cuton);
                EdFileWriteFloat(effecttypes[i].cutoff);
                EdFileWriteFloat(effecttypes[i].drawcutoff);
                EdFileWriteFloat(effecttypes[i].soundcutoff);
                EdFileWriteFloat(effecttypes[i].camcutoff);
                EdFileWriteFloat(effecttypes[i].emitmag);
                EdFileWriteNuVec(&effecttypes[i].variable_emit);
                EdFileWriteNuVec(&effecttypes[i].variable_start);
                EdFileWriteNuVec(&effecttypes[i].start_velocity);
                EdFileWriteFloat(effecttypes[i].rsx);
                EdFileWriteFloat(effecttypes[i].rsy);
                EdFileWriteFloat(effecttypes[i].rsz);
                EdFileWriteFloat(effecttypes[i].osx);
                EdFileWriteFloat(effecttypes[i].osy);
                EdFileWriteFloat(effecttypes[i].osz);
                EdFileWriteFloat(effecttypes[i].rvx);
                EdFileWriteFloat(effecttypes[i].rvy);
                EdFileWriteFloat(effecttypes[i].rvz);
                EdFileWriteFloat(effecttypes[i].ovx);
                EdFileWriteFloat(effecttypes[i].ovy);
                EdFileWriteFloat(effecttypes[i].ovz);
                EdFileWriteFloat(effecttypes[i].grav);
                EdFileWriteFloat(effecttypes[i].etime);
                EdFileWriteShort(effecttypes[i].uw);
                EdFileWriteChar(effecttypes[i].frames);
                EdFileWriteChar(effecttypes[i].rate);
                EdFileWriteFloat(effecttypes[i].uvanim);
                EdFileWriteFloat(effecttypes[i].jibxfreq);
                EdFileWriteFloat(effecttypes[i].jibxamp);
                EdFileWriteFloat(effecttypes[i].jibyfreq);
                EdFileWriteFloat(effecttypes[i].jibyamp);
                for (j = 0; j < 8; j++) {
                    EdFileWriteFloat(effecttypes[i].colslot[j].t);
                    EdFileWriteChar(effecttypes[i].colslot[j].r);
                    EdFileWriteChar(effecttypes[i].colslot[j].g);
                    EdFileWriteChar(effecttypes[i].colslot[j].b);
                    EdFileWriteChar(effecttypes[i].colslot[j].pad);
                }
                for (j = 0; j < 8; j++) {
                    EdFileWriteFloat(effecttypes[i].alpslot[j].t);
                    EdFileWriteFloat(effecttypes[i].alpslot[j].a);
                }
                EdFileWriteFloat(effecttypes[i].distortx);
                EdFileWriteFloat(effecttypes[i].distorty);
                EdFileWriteFloat(effecttypes[i].minsize);
                EdFileWriteFloat(effecttypes[i].maxsize);
                for (j = 0; j < 8; j++) {
                    EdFileWriteFloat(effecttypes[i].wslot[j].t);
                    EdFileWriteFloat(effecttypes[i].wslot[j].w);
                }
                for (j = 0; j < 8; j++) {
                    EdFileWriteFloat(effecttypes[i].hslot[j].t);
                    EdFileWriteFloat(effecttypes[i].hslot[j].h);
                }
                EdFileWriteFloat(effecttypes[i].minrot);
                EdFileWriteFloat(effecttypes[i].maxrot);
                for (j = 0; j < 8; j++) {
                    EdFileWriteFloat(effecttypes[i].rotslot[j].t);
                    EdFileWriteFloat(effecttypes[i].rotslot[j].r);
                }
                for (j = 0; j < 8; j++) {
                    EdFileWriteFloat(effecttypes[i].jibxslot[j].t);
                    EdFileWriteFloat(effecttypes[i].jibxslot[j].x);
                }
                for (j = 0; j < 8; j++) {
                    EdFileWriteFloat(effecttypes[i].jibyslot[j].t);
                    EdFileWriteFloat(effecttypes[i].jibyslot[j].y);
                }
                EdFileWriteFloat(effecttypes[i].u1);
                EdFileWriteFloat(effecttypes[i].v1);
                EdFileWriteFloat(effecttypes[i].u2);
                EdFileWriteFloat(effecttypes[i].v2);
                for (j = 0; j < 8; j++) {
                    EdFileWriteFloat(effecttypes[i].sphereslot[j].t);
                    EdFileWriteFloat(effecttypes[i].sphereslot[j].r);
                }
                EdFileWriteChar(effecttypes[i].numspheres);
                EdFileWriteChar(effecttypes[i].drawflag);
                EdFileWriteChar(effecttypes[i].damageflags);
                EdFileWriteChar(effecttypes[i].repeatflag);
                EdFileWriteNuVec(&effecttypes[i].repeatbox);
                EdFileWriteFloat(effecttypes[i].maxthin);
                EdFileWriteFloat(effecttypes[i].torusbaseradius1);
                EdFileWriteFloat(effecttypes[i].torusbaseradius2);
                EdFileWriteFloat(effecttypes[i].toruslife);
                for (j = 0; j < 8; j++) {
                    EdFileWriteFloat(effecttypes[i].torusradius1slot[j].t);
                    EdFileWriteFloat(effecttypes[i].torusradius1slot[j].r);
                }
                for (j = 0; j < 8; j++) {
                    EdFileWriteFloat(effecttypes[i].torusradius2slot[j].t);
                    EdFileWriteFloat(effecttypes[i].torusradius2slot[j].r);
                }
                for (j = 0; j < 8; j++) {
                    EdFileWriteFloat(effecttypes[i].torusradius3slot[j].t);
                    EdFileWriteFloat(effecttypes[i].torusradius3slot[j].r);
                }
                numsounds = 0;
                for (j = 0; j < 4; j++) {
                    if (effecttypes[i].sounds[j].id != -1) {
                        numsounds++;
                    }
                }
                EdFileWriteInt(numsounds);
                for (j = 0; j < 4; j++) {
                    if (effecttypes[i].sounds[j].id != -1) {
                        EdFileWrite(g_soundInfo[effecttypes[i].sounds[j].id].name, 16);
                        EdFileWriteInt(effecttypes[i].sounds[j].type);
                        EdFileWriteInt(effecttypes[i].sounds[j].delay);
                    }
                }
                EdFileWriteInt(effecttypes[i].numghosts);
                EdFileWriteFloat(effecttypes[i].ghosttime);
                EdFileWriteInt(effecttypes[i].starpoints);
                EdFileWriteFloat(effecttypes[i].starratio);
                EdFileWriteFloat(effecttypes[i].ramptime);
            }
        }
        if (listin == 1 || listin == 2) {
            for (i = 0; i < 512; i++) {
                if (edpp_ptls[i].handle != -1) {
                    numptls++;
                }
            }
            EdFileWriteInt(numptls);
            for (i = 0; i < 512; i++) {
                if (edpp_ptls[i].handle != -1) {
                    EdFileWriteNuVec(&edpp_ptls[i].pos);
                    EdFileWriteShort(edpp_ptls[i].rotz);
                    EdFileWriteShort(edpp_ptls[i].roty);
                    EdFileWriteShort(edpp_ptls[i].emitrotz);
                    EdFileWriteShort(edpp_ptls[i].emitroty);
                    EdFileWriteShort(edpp_ptls[i].emitrotx);
                    EdFileWriteFloat(edpp_ptls[i].offset);
                    if (edpp_ptls[i].type != -1) {
                        EdFileWrite(debtab[edpp_ptls[i].type]->id, 16);
                    } else {
                        EdFileWrite(edpp_ptls[i].name, 16);
                    }
                    EdFileWriteInt(edpp_ptls[i].trigger_type);
                    EdFileWriteInt(edpp_ptls[i].trigger_id);
                    EdFileWriteFloat(edpp_ptls[i].trigger_var);
                    EdFileWriteShort(edpp_ptls[i].refrotz);
                    EdFileWriteShort(edpp_ptls[i].refroty);
                    EdFileWriteFloat(edpp_ptls[i].refoff);
                    EdFileWriteFloat(edpp_ptls[i].refbounce);
                    EdFileWriteShort(edpp_ptls[i].group_id);
                    EdFileWriteUnsignedShort(edpp_ptls[i].priority);
                    EdFileWriteChar(edpp_ptls[i].dynamic_priority);
                    EdFileWriteChar(edpp_ptls[i].detail_levels);
                }
            }
        }
        EdFileSetReadWrongEndianess(0);
        EdFileClose();
        return 1;
    }
    return 0;
}

/* Saves the current effect list to its file, backing the old file up first. */
void cbFileSaveEffects(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    char dir_a[256];
    char ext_a[256];
    char fullname[256];
    char name_a[256];
    char name_b[256];
    char dir_b[256];
    char ext_b[256];
    char bakname[256];
    int ok;
    int backup;

    ok = 1;
    backup = 1;
    if (edbits_general_save_directory[0] == '\0') {
        sprintf(dir_a, ".");
    } else {
        strcpy(dir_a, edbits_general_save_directory);
    }
    if (edbits_general_save_name[0] == '\0') {
        sprintf(name_a, "particle");
    } else {
        strcpy(name_a, edbits_general_save_name);
    }
    if (edbits_general_save_extension[0] == '\0') {
        sprintf(ext_a, "ptl");
    } else {
        strcpy(ext_a, edbits_general_save_extension);
    }
    if (edbits_level_save_directory[0] == '\0') {
        sprintf(dir_b, ".");
    } else {
        strcpy(dir_b, edbits_level_save_directory);
    }
    if (edbits_level_save_name[0] == '\0') {
        sprintf(name_b, "particle");
    } else {
        strcpy(name_b, edbits_level_save_name);
    }
    if (edbits_level_save_extension[0] == '\0') {
        sprintf(ext_b, "ptl");
    } else {
        strcpy(ext_b, edbits_level_save_extension);
    }
    if (edpp_effect_list == 0) {
        sprintf(fullname, "%s\\%s.%s", dir_a, name_a, ext_a);

        sprintf(bakname, "%s\\%s.%s.bak", dir_a, name_a, ext_a);
    } else if (edpp_effect_list == 1) {
        sprintf(fullname, "%s\\%s.%s", dir_b, name_b, ext_b);
        sprintf(bakname, "%s\\%s.%s.bak", dir_b, name_b, ext_b);
    } else if (edpp_effect_list == 5) {
        sprintf(fullname, "%s\\char.%s", dir_a, ext_a);

        sprintf(bakname, "%s\\char.%s.bak", dir_a, ext_a);
    } else {
        ok = 0;
    }
    if (edpp_usememcard == 0 && edbits_override_backups == 0) {
        if (ok) {
            backup = EdFileBackup(fullname, bakname);
        }
    }
    if (ok != 0 && edppSaveEffects(fullname, edpp_effect_list)) {
        if (backup != 0) {
            edppMessageMenu(1, menu, "Saved OK");
        } else {
            edppMessageMenu(1, menu, "Saved OK - Backup Failed");
        }
    } else {
        edppMessageMenu(0, menu, "File Save Error");
    }
}

/* Reads one effect type from the file, filling in what older file versions
 * lack. */
void FileLoadSingleEffectType(debinftype *effect, int version, char list) {
    int j;
    char tstr[16];
    int numsounds;
    short temp;
    float t;

    EdFileRead(effect, 16);
    effect->listid = list;
    if (version < 28) {
        temp = EdFileReadShort();
        if (temp > 0) {
            temp = temp * 60;
            effect->partspersec = temp;
        } else if (temp < 0) {
            temp = (short)(-60 / temp);
            effect->partspersec = temp;
        } else {
            effect->partspersec = 0;
        }
    } else {
        effect->partspersec = EdFileReadShort();
    }
    effect->debnum = EdFileReadShort();
    if (version < 28) {
        effect->ival_offset = (float)EdFileReadShort() / 60.0f;
        effect->ival_on = (float)EdFileReadShort() / 60.0f;
        effect->ival_on_ran = (float)EdFileReadShort() / 60.0f;
        effect->ival_off = (float)EdFileReadShort() / 60.0f;
        effect->ival_off_ran = (float)EdFileReadShort() / 60.0f;
    } else {
        effect->ival_offset = EdFileReadFloat();
        effect->ival_on = EdFileReadFloat();
        effect->ival_on_ran = EdFileReadFloat();
        effect->ival_off = EdFileReadFloat();
        effect->ival_off_ran = EdFileReadFloat();
    }
    t = 1.0f / (float)effect->partspersec;
    if (effect->ival_on < t) {
        effect->ival_on = t;
    }
    effect->gensort = EdFileReadChar();
    effect->gencode = EdFileReadChar();
    if (version < 35) {
        effect->csdisable = 0;
    } else {
        effect->csdisable = EdFileReadChar();
    }
    effect->disposallock = 0;
    effect->mat = EdFileReadChar();
    effect->efftab = EdFileReadChar();
    effect->radius = EdFileReadFloat();
    if (version < 6) {
        effect->cuton = 0.0f;
        effect->cutoff = 25.0f;
    } else {
        effect->cuton = EdFileReadFloat();
        effect->cutoff = EdFileReadFloat();
    }
    if (version < 10) {
        effect->drawcutoff = 0.0f;
    } else {
        effect->drawcutoff = EdFileReadFloat();
    }
    if (version < 23) {
        effect->soundcutoff = 0.0f;
    } else {
        effect->soundcutoff = EdFileReadFloat();
    }
    if (version >= 24) {
        effect->camcutoff = EdFileReadFloat();
    } else {
        effect->camcutoff = 0.5f;
    }
    if (version < 7) {
        EdFileReadInt();
        EdFileReadInt();
    }
    effect->emitmag = EdFileReadFloat();
    effect->variable_emit.x = EdFileReadFloat();
    effect->variable_emit.y = EdFileReadFloat();
    effect->variable_emit.z = EdFileReadFloat();
    if (version < 18) {
        EdFileReadFloat();
        EdFileReadFloat();
        EdFileReadFloat();
    }
    effect->variable_start.x = EdFileReadFloat();
    effect->variable_start.y = EdFileReadFloat();
    effect->variable_start.z = EdFileReadFloat();
    if (version < 18) {
        EdFileReadFloat();
        EdFileReadFloat();
        EdFileReadFloat();
    }
    if ((version == 18 || version == 19) && effect->gensort == 6) {
        effect->variable_emit.z += effect->variable_emit.z;
        effect->variable_start.z += effect->variable_start.z;
    }
    if (version >= 29) {
        effect->start_velocity.x = EdFileReadFloat();
        effect->start_velocity.y = EdFileReadFloat();
        effect->start_velocity.z = EdFileReadFloat();
    } else {
        effect->start_velocity.x = effect->start_velocity.y = effect->start_velocity.z = 0.0f;
    }
    effect->rsx = EdFileReadFloat();
    effect->rsy = EdFileReadFloat();
    effect->rsz = EdFileReadFloat();
    effect->osx = EdFileReadFloat();
    effect->osy = EdFileReadFloat();
    effect->osz = EdFileReadFloat();
    effect->rvx = EdFileReadFloat();
    effect->rvy = EdFileReadFloat();
    effect->rvz = EdFileReadFloat();
    effect->ovx = EdFileReadFloat();
    effect->ovy = EdFileReadFloat();
    effect->ovz = EdFileReadFloat();
    effect->grav = EdFileReadFloat();
    effect->etime = EdFileReadFloat();
    effect->uw = EdFileReadShort();
    effect->frames = EdFileReadChar();
    effect->rate = EdFileReadChar();
    effect->uvanim = EdFileReadFloat();
    effect->jibxfreq = EdFileReadFloat();
    effect->jibxamp = EdFileReadFloat();
    effect->jibyfreq = EdFileReadFloat();
    effect->jibyamp = EdFileReadFloat();
    if (version >= 33) {
        for (j = 0; j < 8; j++) {
            effect->colslot[j].t = EdFileReadFloat();
            effect->colslot[j].r = EdFileReadChar();
            effect->colslot[j].g = EdFileReadChar();
            effect->colslot[j].b = EdFileReadChar();
            effect->colslot[j].pad = EdFileReadChar();
        }
    } else {
        for (j = 0; j < 8; j++) {
            effect->colslot[j].t = EdFileReadFloat();
            effect->colslot[j].r = (unsigned char)(int)EdFileReadFloat();
            effect->colslot[j].g = (unsigned char)(int)EdFileReadFloat();
            effect->colslot[j].b = (unsigned char)(int)EdFileReadFloat();
        }
    }
    for (j = 0; j < 8; j++) {
        effect->alpslot[j].t = EdFileReadFloat();
        effect->alpslot[j].a = EdFileReadFloat();
    }
    if (version < 21) {
        effect->distortx = 0.125f;
        effect->distorty = 0.125f;
    } else {
        effect->distortx = EdFileReadFloat();
        effect->distorty = EdFileReadFloat();
    }
    effect->minsize = EdFileReadFloat();
    effect->maxsize = EdFileReadFloat();
    for (j = 0; j < 8; j++) {
        effect->wslot[j].t = EdFileReadFloat();
        effect->wslot[j].w = EdFileReadFloat();
    }
    for (j = 0; j < 8; j++) {
        effect->hslot[j].t = EdFileReadFloat();
        effect->hslot[j].h = EdFileReadFloat();
    }
    effect->minrot = EdFileReadFloat();
    effect->maxrot = EdFileReadFloat();
    for (j = 0; j < 8; j++) {
        effect->rotslot[j].t = EdFileReadFloat();
        effect->rotslot[j].r = EdFileReadFloat();
    }
    for (j = 0; j < 8; j++) {
        effect->jibxslot[j].t = EdFileReadFloat();
        effect->jibxslot[j].x = EdFileReadFloat();
    }
    for (j = 0; j < 8; j++) {
        effect->jibyslot[j].t = EdFileReadFloat();
        effect->jibyslot[j].y = EdFileReadFloat();
    }
    effect->u1 = EdFileReadFloat();
    effect->v1 = EdFileReadFloat();
    effect->u2 = EdFileReadFloat();
    effect->v2 = EdFileReadFloat();
    if (version >= 3) {
        for (j = 0; j < 8; j++) {
            effect->sphereslot[j].t = EdFileReadFloat();
            effect->sphereslot[j].r = EdFileReadFloat();
        }
        effect->numspheres = EdFileReadChar();
    } else {
        effect->numspheres = 0;
    }
    if (version >= 17) {
        effect->drawflag = EdFileReadChar();
    } else {
        effect->drawflag = 0;
    }
    if (effect->mat == 7) {
        effect->drawflag = 2;
    }
    if (version >= 31) {
        effect->damageflags = EdFileReadChar();
    } else {
        effect->damageflags = 3;
    }
    if (version >= 32) {
        effect->repeatflag = EdFileReadChar();
        effect->repeatbox.x = EdFileReadFloat();
        effect->repeatbox.y = EdFileReadFloat();
        effect->repeatbox.z = EdFileReadFloat();
    } else {
        effect->repeatflag = 0;
        effect->repeatbox.x = 1.0f;
        effect->repeatbox.y = 1.0f;
        effect->repeatbox.z = 1.0f;
    }
    if (version >= 36) {
        effect->maxthin = EdFileReadFloat();
        if (version == 36 && effect->maxthin < 4.0f) {
            effect->maxthin = 4.0f;
        }
    } else {
        effect->maxthin = 4.0f;
    }
    if (version >= 30) {
        effect->torusbaseradius1 = EdFileReadFloat();
        effect->torusbaseradius2 = EdFileReadFloat();
        effect->toruslife = EdFileReadFloat();
        for (j = 0; j < 8; j++) {
            effect->torusradius1slot[j].t = EdFileReadFloat();
            effect->torusradius1slot[j].r = EdFileReadFloat();
        }
        for (j = 0; j < 8; j++) {
            effect->torusradius2slot[j].t = EdFileReadFloat();
            effect->torusradius2slot[j].r = EdFileReadFloat();
        }
        for (j = 0; j < 8; j++) {
            effect->torusradius3slot[j].t = EdFileReadFloat();
            effect->torusradius3slot[j].r = EdFileReadFloat();
        }
    } else {
        effect->torusbaseradius1 = 1.0f;
        effect->torusbaseradius2 = 0.1f;
        effect->toruslife = 0.0f;
        effect->torusradius1slot[0].t = 0.0f;
        effect->torusradius1slot[0].r = 0.0f;
        effect->torusradius1slot[1].t = 1.0f;
        effect->torusradius1slot[1].r = 1.0f;
        effect->torusradius2slot[0].t = 0.0f;
        effect->torusradius2slot[0].r = 0.0f;
        effect->torusradius2slot[1].t = 1.0f;
        effect->torusradius2slot[1].r = 1.0f;
        effect->torusradius3slot[0].t = 0.0f;
        effect->torusradius3slot[0].r = 0.0f;
        effect->torusradius3slot[1].t = 1.0f;
        effect->torusradius3slot[1].r = 1.0f;
    }
    for (j = 0; j < 8; j++) {
        effect->variable_key[j] = -1;
    }
    if (version >= 23) {
        numsounds = EdFileReadInt();
        for (j = 0; j < numsounds; j++) {
            EdFileRead(tstr, 16);
            effect->sounds[j].id = GetSfxIdN(tstr, 16);
            effect->sounds[j].type = EdFileReadInt();
            effect->sounds[j].delay = EdFileReadInt();
        }
        for (j = numsounds; j < 4; j++) {
            effect->sounds[j].id = -1;
        }
    } else {
        for (j = 0; j < 4; j++) {
            if (version >= 11) {
                effect->sounds[j].id = EdFileReadInt();
                effect->sounds[j].type = EdFileReadInt();
                effect->sounds[j].delay = EdFileReadInt();
            } else {
                effect->sounds[j].id = -1;
                effect->sounds[j].type = 0;
                effect->sounds[j].delay = 0;
            }
        }
    }
    if (version >= 16) {
        effect->numghosts = EdFileReadInt();
        effect->ghosttime = EdFileReadFloat();
    } else {
        effect->numghosts = 0;
        effect->ghosttime = 0.0f;
    }
    if (version >= 25) {
        effect->starpoints = EdFileReadInt();
        effect->starratio = EdFileReadFloat();
    } else {
        effect->starpoints = 5;
        effect->starratio = 0.5f;
    }
    if (version >= 26) {
        effect->ramptime = EdFileReadFloat();
    } else {
        effect->ramptime = 0.0f;
    }
}

/* Loads one page of effect types (and, for level lists, its placed instances) from a file.
 * Returns the page, or -1. */
int edppLoadPage(char *file, char list, NUGSCN *base_scene) {
    debinftype tmp;
    char origlist;
    int pageid;
    int version;
    int n;
    int skip;
    int i;
    int j;
    int type;

    skip = 0;
    origlist = list;
    j = 1;
    if (list == 6) {
        list = 1;
    }
    if (list == 0) {
        pageid = 0;
    } else if (list == 5) {
        pageid = 1;
    } else {
        pageid = -1;
        for (i = 2; i < 8; i++) {
            if (edpp_page_used[i] == 0) {
                pageid = i;
                break;
            }
        }
        if (pageid == -1) {
            return -1;
        }
    }
    if (edpp_usememcard != 0) {
        EdFileSetMedia(2);
    } else {
        EdFileSetMedia(1);
    }
    if (EdFileOpen(file, 0)) {
        EdFileSetReadWrongEndianess(1);
        version = EdFileReadInt();
        if (version >= 5 && version <= 37) {
            edpp_page_used[pageid] = 1;
            edpp_page_scene[pageid] = base_scene;
            n = EdFileReadInt();
            if (edpp_types_used + n > EDPP_MAX_TYPES) {
                skip = edpp_types_used + n - EDPP_MAX_TYPES;
                n = EDPP_MAX_TYPES - edpp_types_used;
                edbits_types_error = 300;
            }
            for (i = 0; i < n; i++) {
                while (debtab[j] != NULL) {
                    j++;
                }
                FileLoadSingleEffectType(&effecttypes[j], version, list);
                effecttypes[j].pageid = pageid;
                effecttypes[j].DmaDebTypePointer = NULL;
                effecttypes[j].timeused = 0.0f;
                debtab[j] = &effecttypes[j];
                UpdateTotalPtls(debtab[j]);
                edpp_types_used++;
            }
            for (i = 0; i < skip; i++) {
                FileLoadSingleEffectType(&tmp, version, list);
            }
            if (origlist == 1 || origlist == 2) {
                n = EdFileReadInt();
                if (edpp_instances_used + n > 512) {
                    n = 512 - edpp_instances_used;
                }
                j = 0;
                edpp_num_orphans = 0;
                for (i = 0; i < n; i++) {
                    while (edpp_ptls[j].handle != -1) {
                        j++;
                    }
                    edpp_ptls[j].pageid = pageid;
                    edpp_ptls[j].pos.x = EdFileReadFloat();
                    edpp_ptls[j].pos.y = EdFileReadFloat();
                    edpp_ptls[j].pos.z = EdFileReadFloat();
                    if (version < 7) {
                        edpp_ptls[j].rotz = 0;
                        edpp_ptls[j].roty = 0;
                        edpp_ptls[j].emitrotz = EdFileReadInt();
                        edpp_ptls[j].emitroty = EdFileReadInt();
                    } else {
                        edpp_ptls[j].rotz = EdFileReadShort();
                        edpp_ptls[j].roty = EdFileReadShort();
                        edpp_ptls[j].emitrotz = EdFileReadShort();
                        edpp_ptls[j].emitroty = EdFileReadShort();
                    }
                    if (version >= 22) {
                        edpp_ptls[j].emitrotx = EdFileReadShort();
                    } else {
                        edpp_ptls[j].emitrotx = 0;
                    }
                    if (version >= 34) {
                        edpp_ptls[j].offset = EdFileReadFloat();
                    } else if (version >= 8) {
                        edpp_ptls[j].offset = (float)EdFileReadInt() / 60.0f;
                    } else {
                        edpp_ptls[j].offset = 0.0f;
                    }
                    EdFileRead(edpp_ptls[j].name, 16);
                    edpp_ptls[j].handle = 99999;
                    edpp_ptls[j].type = LookupDebrisEffectPageOnly(edpp_ptls[j].name, pageid);
                    if (edpp_ptls[j].type == -1) {
                        edpp_num_orphans++;
                    }
                    if (version >= 9) {
                        edpp_ptls[j].trigger_type = EdFileReadInt();
                        edpp_ptls[j].trigger_id = EdFileReadInt();
                        edpp_ptls[j].trigger_var = EdFileReadFloat();
                    } else {
                        edpp_ptls[j].trigger_type = 0;
                        edpp_ptls[j].trigger_id = -1;
                        edpp_ptls[j].trigger_var = 0.0f;
                    }
                    if (version >= 12) {
                        edpp_ptls[j].refrotz = EdFileReadShort();
                        edpp_ptls[j].refroty = EdFileReadShort();
                        edpp_ptls[j].refoff = EdFileReadFloat();
                    } else {
                        edpp_ptls[j].refrotz = 0;
                        edpp_ptls[j].refroty = 0;
                        edpp_ptls[j].refoff = 0.0f;
                    }
                    if (version >= 13) {
                        edpp_ptls[j].refbounce = EdFileReadFloat();
                    } else {
                        edpp_ptls[j].refbounce = 0.9f;
                    }
                    if (version >= 15) {
                        edpp_ptls[j].group_id = EdFileReadShort();
                    } else {
                        edpp_ptls[j].group_id = 0;
                    }
                    if (version >= 27) {
                        edpp_ptls[j].priority = EdFileReadShort();
                        edpp_ptls[j].dynamic_priority = EdFileReadChar();
                    } else {
                        type = edpp_ptls[j].type;
                        edpp_ptls[j].priority = 30000;
                        if (type != -1) {
                            if (debtab[type]->mat == 2) {
                                edpp_ptls[j].priority = 50000;
                            } else if (debtab[type]->mat == 3) {
                                edpp_ptls[j].priority = 40000;
                            } else if (debtab[type]->mat == 0) {
                                edpp_ptls[j].priority = 30000;
                            } else if (debtab[type]->mat == 7) {
                                edpp_ptls[j].priority = 20000;
                            }
                        }
                        edpp_ptls[j].dynamic_priority = 0;
                    }
                    if (version >= 36) {
                        edpp_ptls[j].detail_levels = EdFileReadChar();
                    } else {
                        edpp_ptls[j].detail_levels = 7;
                    }
                    edpp_instances_used++;
                }
            }
            EdFileSetReadWrongEndianess(0);
            EdFileClose();
            edppDetermineNearest(1.0f);
            if (origlist == 0) {
                edbits_particle_general_page = pageid;
            } else if (origlist == 5) {
                edbits_particle_char_page = pageid;
            } else if (origlist == 1) {
                edbits_particle_level_page = pageid;
            }
            return pageid;
        }
        EdFileSetReadWrongEndianess(0);
        EdFileClose();
    }
    return -1;
}

/* Recreates every placed instance from its saved effect name. */
void edppRestartAllEffectsInLevel(void) {
    int i;

    for (i = 0; i < 512; i++) {
        if (edpp_ptls[i].handle != -1) {
            edpp_ptls[i].handle = -1;
            edpp_ptls[i].type = LookupDebrisEffect(edpp_ptls[i].name);
            AddDebrisEffect(&edpp_ptls[i].handle, edpp_ptls[i].type, edpp_ptls[i].pos.x, edpp_ptls[i].pos.y, edpp_ptls[i].pos.z);
            if (edpp_ptls[i].handle != -1) {
                debkeydata[edpp_ptls[i].handle].created = 0;
                DebrisOrientation(edpp_ptls[i].handle, edpp_ptls[i].rotz, edpp_ptls[i].roty);
                DebrisEmitterOrientation(edpp_ptls[i].handle, edpp_ptls[i].emitrotz, edpp_ptls[i].emitroty, edpp_ptls[i].emitrotx);
                DebrisStartOffset(edpp_ptls[i].handle, edpp_ptls[i].offset);
                DebrisSetTrigger(edpp_ptls[i].handle, edpp_ptls[i].trigger_type, edpp_ptls[i].trigger_id, edpp_ptls[i].trigger_var);
                DebrisReflectionOrientation(edpp_ptls[i].handle, edpp_ptls[i].refrotz, edpp_ptls[i].refroty, edpp_ptls[i].refoff,
                                            edpp_ptls[i].refbounce);
                DebrisSetGroupID(edpp_ptls[i].handle, edpp_ptls[i].group_id);
                DebrisSetRoomID(edpp_ptls[i].handle, edpp_page_scene[edpp_ptls[i].pageid]);
            } else {
                edpp_ptls[i].handle = 99999;
            }
            edpp_page_on[edpp_ptls[i].pageid] = 1;
        }
    }
    edpp_create_type = -1;
    edppDetermineNearest(1.0f);
}

/* Starts one placed instance's effect if it isn't running. */
void edppStartSingleEffect(int i) {
    if (edpp_ptls[i].handle == -1) {
        AddDebrisEffect(&edpp_ptls[i].handle, edpp_ptls[i].type, edpp_ptls[i].pos.x, edpp_ptls[i].pos.y, edpp_ptls[i].pos.z);
        if (edpp_ptls[i].handle != -1) {
            debkeydata[edpp_ptls[i].handle].created = 0;
            DebrisOrientation(edpp_ptls[i].handle, edpp_ptls[i].rotz, edpp_ptls[i].roty);
            DebrisEmitterOrientation(edpp_ptls[i].handle, edpp_ptls[i].emitrotz, edpp_ptls[i].emitroty, edpp_ptls[i].emitrotx);
            DebrisStartOffset(edpp_ptls[i].handle, edpp_ptls[i].offset);
            DebrisSetTrigger(edpp_ptls[i].handle, edpp_ptls[i].trigger_type, edpp_ptls[i].trigger_id, edpp_ptls[i].trigger_var);
            DebrisReflectionOrientation(edpp_ptls[i].handle, edpp_ptls[i].refrotz, edpp_ptls[i].refroty, edpp_ptls[i].refoff,
                                        edpp_ptls[i].refbounce);
            DebrisSetGroupID(edpp_ptls[i].handle, edpp_ptls[i].group_id);
            DebrisSetRoomID(edpp_ptls[i].handle, edpp_page_scene[edpp_ptls[i].pageid]);
            DebrisSetDetailLevels(edpp_ptls[i].handle, edpp_ptls[i].detail_levels);
        }
    }
}

/* Starts the effects of a page's instances that were stopped. */
void edppStartPage(char pageid) {
    int i;

    for (i = 0; i < 512; i++) {
        if (edpp_ptls[i].pageid == pageid && edpp_ptls[i].handle == 99999) {
            edpp_ptls[i].handle = -1;
            edpp_ptls[i].type = LookupDebrisEffectPage(edpp_ptls[i].name, pageid);
            edppStartSingleEffect(i);
            if (edpp_ptls[i].handle == -1) {
                edpp_ptls[i].handle = 99999;
            }
        }
    }
    edpp_page_on[pageid] = 1;
}

/* Stops a page's effects (the instances keep their place). */
void edppStopPage(char pageid) {
    int i;
    int j;
    int key;

    edpp_page_on[pageid] = 0;
    for (i = 0; i < 512; i++) {
        if (edpp_ptls[i].handle != -1 && edpp_ptls[i].handle != 99999) {
            if (edpp_ptls[i].pageid == pageid) {
                DebFreeInstantly(&edpp_ptls[i].handle);
                edpp_ptls[i].handle = 99999;
            } else if (edpp_ptls[i].type > 0 && debtab[edpp_ptls[i].type] != NULL && debtab[edpp_ptls[i].type]->pageid == pageid) {
                edppPtlDestroy(i);
            }
        }
    }
    for (i = 1; i < EDPP_MAX_TYPES; i++) {
        if (debtab[i] != NULL && debtab[i]->pageid == pageid) {
            for (j = 0; j < maxdebkeys; j++) {
                if (debkeydata[j].type == i) {
                    key = j;
                    DebFreeInstantly(&key);
                }
            }
            DebFreeOrphansInstantly(debtab[i]);
        }
    }
}

/* Removes everything of a page: its instances and effect types. */
void edppClearPage(char pageid) {
    int i;
    int j;
    int key;

    edpp_page_on[pageid] = 0;
    edpp_page_used[pageid] = 0;
    for (i = 0; i < 512; i++) {
        if (edpp_ptls[i].pageid == pageid && edpp_ptls[i].handle != -1) {
            if (edpp_ptls[i].handle != 99999) {
                DebFreeInstantly(&edpp_ptls[i].handle);
            }
            edpp_ptls[i].handle = -1;
            edpp_instances_used--;
        }
    }
    for (i = 1; i < EDPP_MAX_TYPES; i++) {
        if (debtab[i] != NULL && debtab[i]->pageid == pageid) {
            debtab[i]->disposallock = 1;
            for (j = 0; j < maxdebkeys; j++) {
                if (debkeydata[j].type == i) {
                    key = j;
                    DebFreeInstantly(&key);
                }
            }
            DebFreeOrphansInstantly(debtab[i]);
            if (debtab[i]->DmaDebTypePointer != NULL) {
                DmaDebTypes[--freeDmaDebType] = (PartHeader *)debtab[i]->DmaDebTypePointer;
                debtab[i]->DmaDebTypePointer = NULL;
            }
            debtab[i] = NULL;
            edpp_types_used--;
        }
    }
}

void edptlcbCancelClipboardMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlclipmenu);
    ptlclipmenu = NULL;
}

/* Cut an effect type to the clipboard, or paste it back. */
void edptlcbClipboardMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    char listname[32];
    char text[64];
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_create_type != -1) {
        dt = debtab[edpp_create_type];

        ptlclipmenu = eduiMenuCreate(70, 70, 300, 250, ed_fnt, edptlcbCancelClipboardMenu, "Clipboard Menu");
        if (ptlclipmenu != NULL) {
            if (edpp_effect_list == 0) {
                sprintf(listname, "General List");
            } else if (edpp_effect_list == 1) {
                sprintf(listname, "Level List");
            } else if (edpp_effect_list == 5) {
                sprintf(listname, "Char List");
            }
            if (edptl_clipboard_entry != -1) {
                sprintf(text, "Paste %s into %s", debtab[edptl_clipboard_entry]->id, listname);
                eduiMenuAddItem(ptlclipmenu, eduiItemSelCreate(1, &attr, 0, 0, edptlcbPasteClipboard, text));
                eduiMenuAddItem(ptlclipmenu,

                                eduiItemSelCreate(1, &attr, 0, 0, edptlcbEmptyClipboard, "Empty Clipboard"));
            } else {
                sprintf(text, "Cut %s from %s", dt->id, listname);
                eduiMenuAddItem(ptlclipmenu, eduiItemSelCreate(1, &attr, 0, 0, edptlcbCutClipboard, text));
            }
            eduiMenuAttach(menu, ptlclipmenu);
            ptlclipmenu->x = menu->x + 10;
            ptlclipmenu->y = menu->y + 40;
        }
    }
}

void cbPtlSelReadout(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    edpp_readout = (int)item->uval;
}

void cbPtlCancelReadoutMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlreadoutmenu);
    ptlreadoutmenu = NULL;
}

/* How the particle read-out is shown. */
void cbPtlReadoutMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;

    ptlreadoutmenu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, cbPtlCancelReadoutMenu, "Info Box Style");
    if (ptlreadoutmenu != NULL) {
        eduiMenuAddItem(ptlreadoutmenu, eduiItemCheckCreate(0, &attr, edpp_readout == 0, 1, cbPtlSelReadout,

                                                            "Normal"));
        eduiMenuAddItem(ptlreadoutmenu, eduiItemCheckCreate(1, &attr, edpp_readout == 1, 1, cbPtlSelReadout,

                                                            "Co-ordinates"));
    }
    eduiMenuAttach(menu, ptlreadoutmenu);
    ptlreadoutmenu->x = menu->x + 10;
    ptlreadoutmenu->y = menu->y + 40;
}

void cbPtlCancelDataMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptldatamenu);
    ptldatamenu = NULL;
}

void cbPtlCancelEmitMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlemitmenu);
    ptlemitmenu = NULL;
}

void cbPtlCancelGSortMenu(EDUIMENU *menu, EDUIMENU *parent) {
    eduiMenuDestroy(ptlgsortmenu);
    ptlgsortmenu = NULL;
}

/* The generator sort types. */
void cbPtlGSortMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        ptlgsortmenu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, cbPtlCancelGSortMenu, "GenSort Type");
        if (ptlgsortmenu != NULL) {
            eduiMenuAddItem(ptlgsortmenu, eduiItemCheckCreate(0, &attr, dt->gensort == 0, 1, cbPtlSelGSort, "Normal"));
            if (dt->mat == 7) {
                eduiMenuAddItem(ptlgsortmenu,

                                eduiItemSelCreate(6, &edgrey, 0, 0, NULL, "Radial"));
                eduiMenuAddItem(ptlgsortmenu,

                                eduiItemSelCreate(7, &edgrey, 0, 0, NULL, "Radial Rotor"));
            } else {
                eduiMenuAddItem(ptlgsortmenu, eduiItemCheckCreate(6, &attr, dt->gensort == 6, 1, cbPtlSelGSort, "Radial"));
                eduiMenuAddItem(ptlgsortmenu, eduiItemCheckCreate(7, &attr, dt->gensort == 7, 1, cbPtlSelGSort, "Radial Rotor"));
            }
            eduiMenuAddItem(ptlgsortmenu, eduiItemCheckCreate(8, &attr, dt->gensort == 8, 1, cbPtlSelGSort,

                                                              "Spheroid"));
            if (dt->mat == 7) {
                eduiMenuAddItem(ptlgsortmenu,

                                eduiItemSelCreate(9, &edgrey, 0, 0, NULL, "BounceY"));
                eduiMenuAddItem(ptlgsortmenu,

                                eduiItemSelCreate(10, &edgrey, 0, 0, NULL, "BounceXZ"));
                eduiMenuAddItem(ptlgsortmenu,

                                eduiItemSelCreate(11, &edgrey, 0, 0, NULL, "Improved Radial"));
                eduiMenuAddItem(ptlgsortmenu,

                                eduiItemSelCreate(12, &edgrey, 0, 0, NULL, "Star Radial"));
            } else {
                eduiMenuAddItem(ptlgsortmenu, eduiItemCheckCreate(9, &attr, dt->gensort == 9, 1, cbPtlSelGSort, "BounceY"));
                eduiMenuAddItem(ptlgsortmenu, eduiItemCheckCreate(10, &attr, dt->gensort == 10, 1, cbPtlSelGSort, "BounceXZ"));
                eduiMenuAddItem(ptlgsortmenu, eduiItemCheckCreate(11, &attr, dt->gensort == 11, 1, cbPtlSelGSort, "Improved Radial"));
                eduiMenuAddItem(ptlgsortmenu, eduiItemCheckCreate(12, &attr, dt->gensort == 12, 1, cbPtlSelGSort, "Star Radial"));
            }
        }
        eduiMenuAttach(menu, ptlgsortmenu);
        ptlgsortmenu->x = menu->x + 10;
        ptlgsortmenu->y = menu->y + 40;
    }
}

void cbPtlSnapToggle(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    edpp_snap_enabled = item->highlight & 1;
}

/* Frees every instance's effect and starts them all again. */
void edptlcbResetParticles(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    int i;

    for (i = 0; i < 512; i++) {
        if (edpp_ptls[i].handle != -1 && edpp_ptls[i].handle != 99999) {
            DebFreeInstantly(&edpp_ptls[i].handle);
            edpp_ptls[i].handle = 99999;
        }
    }
    edppRestartAllEffectsInLevel();
}

void cbPtlCancel(EDUIMENU *menu, EDUIMENU *parent) {
    edpp_active_menu = NULL;
}

/* Forgets every instance and page. */
void edppDestroyAllPages(void) {
    int i;

    for (i = 0; i < 512; i++) {
        edpp_ptls[i].handle = -1;
    }
    for (i = 0; i < 8; i++) {
        edpp_page_used[i] = 0;
        edpp_page_on[i] = 0;
    }
    edpp_instances_used = 0;
}

void edppClose(void) {
    eduiMenuDestroy(ptloptmenu);
    eduiMenuDestroy(ptlgcodemenu);
}

/* Entering the editor: remembers where the game's character is (else the camera) and points
 * the camera there. */
void edppEnter(void) {
    NUVEC zero;

    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    if (edmainQueryLocVec() != NULL) {
        entry_position = *edmainQueryLocVec();
    } else {
        entry_position = *(NUVEC *)&global_camera.mtx._30;
    }
    if (edpp_first_time_this_level != 0) {
        if (edmainQueryLocVec() != NULL) {
            edcamSetPosAng(edmainQueryLocVec(), 0, 0);
        } else {
            edcamSetPosAng(&zero, 0, 0);
        }
        edpp_first_time_this_level = 0;
    }
    edpp_curr = -1;
    edpp_create_type = -1;
}

/* The cursor's pad input: picks and moves instances, places, creates and destroys them, and
 * adjusts the rotation or offset with the d-pad. */
void edppDoInput(NUPAD *pad) {
    int n;

    if ((pad->paddata & 0x100) == 0) {
        edcamMove(pad);
    }
    if (pad->paddata & 0x100) {
        if (pad->paddata_db & 0x20) {
            if (edpp_copy_mode != 0) {
                edpp_copy_mode = 0;
            } else {
                edpp_copy_mode = 1;
                edpp_copy_source_count = 0;
            }
        }
        if (edpp_curr != -1) {
            n = edpp_curr;
            if (pad->paddata_db & 0x8) {
                do {
                    n++;
                    if (n == 512) {
                        n = 0;
                    }
                } while (edpp_ptls[n].handle == -1 || edpp_ptls[n].handle == 99999);
                edpp_curr = n;
            }
            if (pad->paddata_db & 0x2) {
                do {
                    n--;
                    if (n == -1) {
                        n = 511;
                    }
                } while (edpp_ptls[n].handle == -1 || edpp_ptls[n].handle == 99999);
                edpp_curr = n;
            }
        } else {
            edppDetermineNearest(-1.0f);
            n = edpp_curr;
        }
        if (n != -1) {
            edcamSetPos(&edpp_ptls[edpp_curr].pos);
            edpp_rotz = edpp_ptls[edpp_curr].rotz;
            edpp_roty = edpp_ptls[edpp_curr].roty;
            edpp_emitrotz = edpp_ptls[edpp_curr].emitrotz;
            edpp_emitroty = edpp_ptls[edpp_curr].emitroty;
            edpp_emitrotx = edpp_ptls[edpp_curr].emitrotx;
            edpp_offset = edpp_ptls[edpp_curr].offset;
            edpp_create_type = edpp_ptls[edpp_curr].type;
            edpp_effect_list = debtab[edpp_create_type]->listid;
        }
    }
    if (edpp_snap_enabled != 0) {
        edcamGetPosAngSnap(&edpp_cam_pos, &edpp_cam_ax, &edpp_cam_ay);
    } else {
        edcamGetPosAng(&edpp_cam_pos, &edpp_cam_ax, &edpp_cam_ay);
    }
    if ((pad->paddata & 0x100) == 0) {
        if (pad->paddata_db & 0x80) {
            edpp_active_menu = ptloptmenu;
        }
        if (pad->paddata_db & 0x40) {
            if (edpp_copy_mode != 0) {
                edppMultipleCopyPaste();
            } else if (edpp_create_type != -1) {
                edppPtlCreate(&edpp_cam_pos, edpp_create_type);
            }
        }
        if (pad->paddata & 0x20) {
            if (edpp_copy_mode != 0) {
                edppMultipleCopyCopy();
            } else if (edpp_curr != -1) {
                edppPtlPlace(edpp_curr, &edpp_cam_pos);
            }
        }
        if ((pad->paddata & 0x400) && edpp_copy_mode == 0 && edpp_curr != -1) {
            edppPtlPlace(edpp_curr, &edpp_cam_pos);
        }
        if (pad->paddata_db & 0x10) {
            if (edpp_copy_mode != 0) {
                edpp_copy_source_count = 0;
                edpp_copyroty = 0;
            } else {
                if (edpp_curr != -1) {
                    edppPtlDestroy(edpp_curr);
                }
                edpp_curr = -1;
            }
        }
    }
    if (edpp_copy_mode != 0) {
        edpp_copy_size += (float)pad->l_algpad_u / 5000.0f;
        edpp_copy_size -= (float)pad->l_algpad_d / 5000.0f;
        if (edpp_copy_size < 0.05f) {
            edpp_copy_size = 0.05f;
        }
        if (edpp_copy_size > 2.0f) {
            edpp_copy_size = 2.0f;
        }
        edpp_copyroty += pad->l_algpad_r;
        edpp_copyroty -= pad->l_algpad_l;
        return;
    }
    if (edpp_dpad_mode == 1) {
        if (pad->paddata & 0x200) {
            edpp_rotz = 0;
            edpp_roty = 0;
        }
        edpp_roty += pad->l_algpad_r;
        edpp_roty -= pad->l_algpad_l;
        edpp_rotz += pad->l_algpad_u;
        if (edpp_rotz > 0) {
            edpp_rotz = 0;
        }
        edpp_rotz -= pad->l_algpad_d;
        if (edpp_rotz < -32768) {
            edpp_rotz = -32768;
        }
    } else if (edpp_dpad_mode == 0) {
        if (pad->paddata & 0x200) {
            edpp_emitrotz = 0;
            edpp_emitroty = 0;
            edpp_emitrotx = 0;
        }
        if (pad->paddata & 0x400) {
            edpp_emitrotx += pad->l_algpad_r;
            edpp_emitrotx -= pad->l_algpad_l;
        } else {
            edpp_emitroty += pad->l_algpad_r;
            edpp_emitroty -= pad->l_algpad_l;
            edpp_emitrotz += pad->l_algpad_u;
            if (edpp_emitrotz > 32768) {
                edpp_emitrotz = 32768;
            }
            edpp_emitrotz -= pad->l_algpad_d;
            if (edpp_emitrotz < -32768) {
                edpp_emitrotz = -32768;
            }
        }
    } else if (edpp_dpad_mode == 3) {
        edpp_refroty += pad->l_algpad_r;
        edpp_refroty -= pad->l_algpad_l;
        edpp_refrotz += pad->l_algpad_u;
        if (edpp_refrotz > 0) {
            edpp_refrotz = 0;
        }
        edpp_refrotz -= pad->l_algpad_d;
        if (edpp_refrotz < -32768) {
            edpp_refrotz = -32768;
        }
    } else if (edpp_dpad_mode == 2) {
        if (pad->l_algpad_u == 0xff || (pad->paddata_db & 0x1000)) {
            edpp_offset += 0.01f;
        }
        if (pad->l_algpad_d == 0xff || (pad->paddata_db & 0x4000)) {
            edpp_offset -= 0.01f;
        }
        if (edpp_offset < 0.0f) {
            edpp_offset = 0.0f;
        }
    }
}

/* The editor's per-frame process: its menu if one is open, else the cursor. Returns whether to leave. */
int edppProc(float frametime, NUPAD *ctlpad) {
    edptl_count = edptl_count + 5;
    if (edpp_active_menu != NULL) {
        eduiMenuProcess(edpp_active_menu, frametime, ctlpad);
        return 0;
    }
    edppDoInput(ctlpad);
    edppDetermineNearest(1.0f);
    if (edpp_curr != -1) {
        DebrisStatusNormal(&edpp_ptls[edpp_curr].handle);
    }
    return (ctlpad->paddata_db >> 11) & 1;
}

void cbCancelChangeNameMenu(EDUIMENU *menu, EDUIMENU *parent) {
    if (edpp_create_type != -1 && debtab[edpp_create_type] != NULL) {
        if (debtab[edpp_create_type]->id[0] == '\0') {
            edppMessageMenu(0, menu, "Name Duplicate");
            return;
        }
        eduiMenuDestroy(namemenu);
        namemenu = NULL;
    }
}

/* Names the effect type being created. */
void cbChangeNameMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_create_type != -1) {
        dt = debtab[edpp_create_type];

        namemenu = eduiMenuCreate(70, 70, 250, 250, ed_fnt, cbCancelChangeNameMenu, "Type Name");
        if (namemenu != NULL) {
            eduiMenuAddItem(namemenu, eduiItemTextPickCreate(0, &attr, cbChangeName, "Type Name"));
            strcpy(((EDUIITEM_TEXTPICK *)edui_last_item)->buff, dt->id);
            ((EDUIITEM_TEXTPICK *)edui_last_item)->maxlen = 15;
            eduiMenuAttach(menu, namemenu);
            namemenu->x = menu->x + 10;
            namemenu->y = menu->y + 40;
        }
    }
}

/* Adds a new effect type, named New<n>, to the current list and page. */
void cbPtlAddEffect(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIMENU *parent;
    int i;

    parent = NULL;
    if (edpp_types_used < EDPP_MAX_TYPES) {
        for (i = 1; i < EDPP_MAX_TYPES; i++) {
            if (debtab[i] == NULL) {
                debtab[i] = &effecttypes[i];
                *debtab[i] = *debtab[0];

                sprintf(debtab[i]->id, "New%d", i);
                debtab[i]->listid = edpp_effect_list;
                if (edpp_effect_list == 0) {
                    debtab[i]->pageid = edbits_particle_general_page;
                    edpp_page_used[edbits_particle_general_page] = 1;
                } else if (edpp_effect_list == 5) {
                    debtab[i]->pageid = edbits_particle_char_page;
                    edpp_page_used[edbits_particle_char_page] = 1;
                } else if (edpp_effect_list == 1) {
                    debtab[i]->pageid = edbits_particle_level_page;
                    edpp_page_used[edbits_particle_level_page] = 1;
                }
                edpp_types_used++;
                edpp_create_type = i;
                UpdateTotalPtls(debtab[i]);
                break;
            }
        }
    }
    if (menu->parent != NULL) {
        parent = menu->parent;
        eduiMenuDetach(menu);
    }
    if (menu->OnCancel != NULL) {
        menu->OnCancel(menu, parent);
    }
}

void edptlcbApplyNumGhosts(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        dt->numghosts = (short)((EDUIITEM_SLIDER *)item)->actval;
        UpdateTotalPtls(dt);
    }
}

/* Changes when the current type is drawn, restarting its instance. */
void edptlcbSetDrawflag(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;
        if (dt->drawflag != item->uval) {
            DebFreeInstantly(&edpp_ptls[edpp_curr].handle);
            dt->drawflag = item->uval;
            edppStartSingleEffect(edpp_curr);
        }
    }
}

/* When the current type is drawn. */
void edptlcbDrawflagMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        edptl_drawflag_menu = eduiMenuCreate(70, 70, 180, 300, ed_fnt, edptlcbCancelDrawflagMenu, "Draw Flag");
        if (edptl_drawflag_menu != NULL) {
            eduiMenuAddItem(edptl_drawflag_menu, eduiItemCheckCreate(1, &edblack, dt->drawflag == 1, 1, edptlcbSetDrawflag,

                                                                     "Before Fog"));
            eduiMenuAddItem(edptl_drawflag_menu, eduiItemCheckCreate(0, &edblack, dt->drawflag == 0, 1, edptlcbSetDrawflag,

                                                                     "After Fog"));
            eduiMenuAddItem(edptl_drawflag_menu, eduiItemCheckCreate(3, &edblack, dt->drawflag == 3, 1, edptlcbSetDrawflag,

                                                                     "Super Early"));
            eduiMenuAddItem(edptl_drawflag_menu, eduiItemCheckCreate(4, &edblack, dt->drawflag == 4, 1, edptlcbSetDrawflag,

                                                                     "Panel Mode"));
            eduiMenuAttach(menu, edptl_drawflag_menu);
            edptl_drawflag_menu->x = menu->x + 10;
            edptl_drawflag_menu->y = menu->y + 40;
        }
    }
}

/* Render settings: draw flag, cut-scene disable and the group id. */
void edptlcbGroupMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    debinftype *dt;

    edptl_group_menu = eduiMenuCreate(70, 70, 250, 250, ed_fnt, edptlcbCancelGroupMenu, "Render Settings");
    if (edptl_group_menu != NULL) {
        if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
            dt = CURR_DEBINFO;
            if (dt->mat == 7) {
                eduiMenuAddItem(edptl_group_menu,

                                eduiItemSelCreate(1, &edgrey, 0, 0, NULL, "Draw Flag..."));
            } else {
                eduiMenuAddItem(edptl_group_menu, eduiItemSelCreate(1, &edblack, 0, 0, edptlcbDrawflagMenu, "Draw Flag..."));
            }
            eduiMenuAddItem(edptl_group_menu, eduiItemToggleCreate(2, &edblack, dt->csdisable != 0, 1, edptlcbChangeCSDisable,

                                                                   "Disable in Cut-Scenes"));
            eduiMenuAddItem(edptl_group_menu,
                            eduiItemSliderCreateInt(0, &edblack, 0, edptlcbSetGroup, 0, 32, edpp_ptls[edpp_curr].group_id, "Group ID"));
        }
        eduiMenuAddItem(edptl_group_menu, eduiItemSliderCreateInt(0, &edblack, 0, edptlcbSetDebrisRenderGroup, 0, 32, debris_render_group,

                                                                  "Master Test Switch"));
        eduiMenuAttach(menu, edptl_group_menu);
        edptl_group_menu->x = menu->x + 10;
        edptl_group_menu->y = menu->y + 40;
    }
}

void edptlcbStartPage(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    edppStartPage(item->uval);
}

void edptlcbStopPage(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    edppStopPage(item->uval);
}

void edptlcbClearPage(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    edppClearPage(item->uval);
}

/* Starts, stops or clears pages 1 and 2. */
void edptlcbPageMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;

    edptl_page_menu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, edptlcbCancelPageMenu, "Test Page Menu");
    if (edptl_page_menu != NULL) {
        eduiMenuAddItem(edptl_page_menu,

                        eduiItemSelCreate(1, &attr, 0, 0, edptlcbStartPage, "Start Page 1"));
        eduiMenuAddItem(edptl_page_menu,

                        eduiItemSelCreate(2, &attr, 0, 0, edptlcbStartPage, "Start Page 2"));
        eduiMenuAddItem(edptl_page_menu,

                        eduiItemSelCreate(1, &attr, 0, 0, edptlcbStopPage, "Stop Page 1"));
        eduiMenuAddItem(edptl_page_menu,

                        eduiItemSelCreate(2, &attr, 0, 0, edptlcbStopPage, "Stop Page 2"));
        eduiMenuAddItem(edptl_page_menu,

                        eduiItemSelCreate(1, &attr, 0, 0, edptlcbClearPage, "Clear Page 1"));
        eduiMenuAddItem(edptl_page_menu,

                        eduiItemSelCreate(2, &attr, 0, 0, edptlcbClearPage, "Clear Page 2"));
        eduiMenuAttach(menu, edptl_page_menu);
        edptl_page_menu->x = menu->x + 10;
        edptl_page_menu->y = menu->y + 40;
    }
}

/* Lists the current list's effect types, sorted by name, to pick one. */
void cbPtlTypeMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    char title[32];
    int count;
    int i;
    int j;
    int inuse;
    int cur;
    int found;

    count = 0;
    for (i = 1; i < EDPP_MAX_TYPES; i++) {
        if (debtab[i] != NULL && debtab[i]->listid == edpp_effect_list) {
            count++;
        }
    }

    sprintf(title, "Particle Types (%d)", count);
    ptltypemenu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, cbPtlCancelTypeMenu, title);
    if (ptltypemenu != NULL) {
        found = 0;
        for (i = 1; i < EDPP_MAX_TYPES; i++) {
            if (debtab[i] != NULL && debtab[i]->listid == edpp_effect_list) {
                inuse = 0;
                for (j = 0; j < 512; j++) {
                    if (edpp_ptls[j].handle != -1 && edpp_ptls[j].handle != 99999 && edpp_ptls[j].type == i) {
                        inuse = 1;
                        break;
                    }
                }
                cur = edpp_create_type == i;
                if (inuse) {
                    eduiMenuAddItem(ptltypemenu, eduiItemCheckCreate(i, &edblack, cur, 1, cbPtlSelType, debtab[i]->id));
                } else {
                    eduiMenuAddItem(ptltypemenu, eduiItemCheckCreate(i, &eddarkred, cur, 1, cbPtlSelType, debtab[i]->id));
                }
                if (cur == 1) {
                    ptltypemenu->curr = edui_last_item;
                    found = cur;
                }
            }
        }
        eduiMenuSortItemsByTxt(ptltypemenu);
        eduiMenuAddItemFirst(ptltypemenu,

                             eduiItemSelCreate(1, &edblack, 0, 0, cbPtlAddEffect, "Add Effect"));
        eduiMenuAttach(menu, ptltypemenu);
        ptltypemenu->x = menu->x + 10;
        ptltypemenu->y = menu->y + 40;
        if (found) {
            ptltypemenu->top = ptltypemenu->curr;
        }
    }
}

/* The number and spacing of ghost copies of each particle. */
void edptlcbGhostMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        edptl_ghost_menu = eduiMenuCreate(70, 70, 200, 300, ed_fnt, edptlcbCancelGhostMenu, "Particle Ghosts");
        if (edptl_ghost_menu != NULL) {
            eduiMenuAddItem(edptl_ghost_menu, eduiItemSliderCreateInt(0, &attr, 0, edptlcbApplyNumGhosts, 0, 10, dt->numghosts,

                                                                      "Number of Ghosts"));
            eduiMenuAddItem(edptl_ghost_menu, eduiItemSliderCreate(0, &attr, 0, edptlcbApplyGhostTime, 0.0f, 1.0f, dt->ghosttime,

                                                                   "Ghost Separation"));
            eduiMenuAttach(menu, edptl_ghost_menu);
            edptl_ghost_menu->x = menu->x + 10;
            edptl_ghost_menu->y = menu->y + 40;
        }
    }
}

/* Clears the pages and loads the general, character and level lists from their files. */
void cbFileLoadEffects(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    char dir_a[256];
    char ext_a[256];
    char fullname[256];
    char name_a[256];
    char name_b[256];
    char dir_b[256];
    char ext_b[256];
    int i;

    for (i = 0; i < 8; i++) {
        if (edpp_page_used[i] != 0) {
            edppClearPage(i);
        }
    }
    if (edbits_general_save_directory[0] == '\0') {
        sprintf(dir_a, ".");
    } else {
        strcpy(dir_a, edbits_general_save_directory);
    }
    if (edbits_general_save_name[0] == '\0') {
        sprintf(name_a, "particle");
    } else {
        strcpy(name_a, edbits_general_save_name);
    }
    if (edbits_general_save_extension[0] == '\0') {
        sprintf(ext_a, "ptl");
    } else {
        strcpy(ext_a, edbits_general_save_extension);
    }
    if (edbits_level_save_directory[0] == '\0') {
        sprintf(dir_b, ".");
    } else {
        strcpy(dir_b, edbits_level_save_directory);
    }
    if (edbits_level_save_name[0] == '\0') {
        sprintf(name_b, "particle");
    } else {
        strcpy(name_b, edbits_level_save_name);
    }
    if (edbits_level_save_extension[0] == '\0') {
        sprintf(ext_b, "ptl");
    } else {
        strcpy(ext_b, edbits_level_save_extension);
    }
    sprintf(fullname, "%s\\%s.%s", dir_a, name_a, ext_a);
    if (NuFileExists(fullname)) {
        edppLoadPage(fullname, 0, NULL);
    }
    sprintf(fullname, "%s\\char.%s", dir_a, ext_a);
    if (NuFileExists(fullname)) {
        edppLoadPage(fullname, 5, NULL);
    }
    sprintf(fullname, "%s\\%s.%s", dir_b, name_b, ext_b);
    if (NuFileExists(fullname) > 0) {
        edppLoadPage(fullname, 1, edbits_base_scene);
    }
    edppRestartAllEffectsInLevel();
    edppMessageMenu(1, menu, "Loaded OK");
}

/* The data menu: names, copies, saves and loads effect types. */
void cbPtlDataMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;

    ptldatamenu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, cbPtlCancelDataMenu, "Data Menu");
    if (ptldatamenu != NULL) {
        eduiMenuAddItem(ptldatamenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbChangeNameMenu, "Type Name..."));
        if (edpp_create_type != -1) {
            eduiMenuAddItem(ptldatamenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbPtlDeleteEffect, "Delete Effect"));
            eduiMenuAddItem(ptldatamenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbPtlCopyEffect, "Copy Effect"));
        }
        if (edpp_effect_list == 0) {
            eduiMenuAddItem(ptldatamenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbFileSaveEffects, "Save General list"));
        } else if (edpp_effect_list == 1) {
            eduiMenuAddItem(ptldatamenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbFileSaveEffects, "Save Level list"));
        } else if (edpp_effect_list == 5) {
            eduiMenuAddItem(ptldatamenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbFileSaveEffects, "Save Char list"));
        }
        eduiMenuAddItem(ptldatamenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbFileLoadEffects, "Load all from file"));
        if (edpp_create_type != -1) {
            eduiMenuAddItem(ptldatamenu,

                            eduiItemSelCreate(1, &attr, 0, 0, edptlcbClipboardMenu, "Clipboard..."));
        }
        if (edpp_num_orphans != 0) {
            eduiMenuAddItem(ptldatamenu,

                            eduiItemSelCreate(1, &attr, 0, 0, edptlcbOrphanListMenu, "List Orphans..."));
            eduiMenuAddItem(ptldatamenu,

                            eduiItemSelCreate(1, &attr, 0, 0, edptlcbDeleteOrphans, "Delete Orphans"));
        }
        eduiMenuAddItem(ptldatamenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlQuickDeleteMenu, "Quick Delete Types..."));
        eduiMenuAddItem(ptldatamenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlReadoutMenu, "Info Box Style..."));
        eduiMenuAttach(menu, ptldatamenu);
        ptldatamenu->x = menu->x + 10;
        ptldatamenu->y = menu->y + 40;
    }
}

/* The emitter settings: velocity, gravity, start, timing, radii, ghosts and star. */
void cbPtlEmitMenu(EDUIMENU *menu, EDUIITEM *item, unsigned int buttons) {
    EDUIATTR attr;
    EDUIATTR grey;
    debinftype *dt;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    grey.acol[0] = 0x80303030;
    grey.acol[1] = 0x80ff0000;
    grey.bcol[0] = 0x80808080;
    grey.bcol[1] = 0x80404040;
    if (edpp_curr != -1 && edpp_ptls[edpp_curr].handle != -1) {
        dt = CURR_DEBINFO;

        ptlemitmenu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, cbPtlCancelEmitMenu, "Emitter Settings");
        if (ptlemitmenu != NULL) {
            eduiMenuAddItem(ptlemitmenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbPtlEmitVelMenu, "Emitter Vel..."));
            eduiMenuAddItem(ptlemitmenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbPtlGravMenu, "Gravity..."));
            if (dt->gensort == 0 || dt->gensort == 8 || dt->gensort == 9 || dt->gensort == 10) {
                eduiMenuAddItem(ptlemitmenu,

                                eduiItemSelCreate(1, &attr, 0, 0, cbPtlVarStartMenu, "Random Start..."));
            } else if (dt->gensort == 6 || dt->gensort == 7 || dt->gensort == 11 || dt->gensort == 12) {
                eduiMenuAddItem(ptlemitmenu,

                                eduiItemSelCreate(1, &attr, 0, 0, cbPtlVarStartMenu, "Base Emit Vector..."));
            }
            if (dt->gensort == 0) {
                eduiMenuAddItem(ptlemitmenu,

                                eduiItemSelCreate(1, &attr, 0, 0, cbPtlStartVelMenu, "Start Velocity..."));
            } else if (dt->gensort == 7 || dt->gensort == 11) {
                eduiMenuAddItem(ptlemitmenu,

                                eduiItemSelCreate(1, &attr, 0, 0, cbPtlStartVelMenu, "Emit Point Velocity..."));
            }
            eduiMenuAddItem(ptlemitmenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbPtlVarEmitMenu, "Emitter Variation..."));
            eduiMenuAddItem(ptlemitmenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbChangeGenRateMenu, "Particles per Sec..."));
            eduiMenuAddItem(ptlemitmenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbChangeETimeMenu, "Particle Life..."));
            eduiMenuAddItem(ptlemitmenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbPtlEmitTimeMenu, "Emitter Timing..."));
            eduiMenuAddItem(ptlemitmenu,

                            eduiItemSelCreate(1, &attr, 0, 0, cbPtlCutOffMenu, "Repeat / Radii..."));
            if (dt->gensort != 0 && dt->gensort != 6 && dt->gensort != 7 && dt->gensort != 8) {
                eduiMenuAddItem(ptlemitmenu,

                                eduiItemSelCreate(1, &grey, 0, 0, NULL, "Particle Ghosts..."));
            } else {
                eduiMenuAddItem(ptlemitmenu, eduiItemSelCreate(1, &attr, 0, 0, edptlcbGhostMenu, "Particle Ghosts..."));
            }
            if (dt->gensort == 12) {
                eduiMenuAddItem(ptlemitmenu,

                                eduiItemSelCreate(1, &attr, 0, 0, edptlcbStarMenu, "Star Settings..."));
            } else {
                eduiMenuAddItem(ptlemitmenu, eduiItemSelCreate(1, &grey, 0, 0, NULL, "Star Settings..."));
            }
        }
        eduiMenuAttach(menu, ptlemitmenu);
        ptlemitmenu->x = menu->x + 10;
        ptlemitmenu->y = menu->y + 40;
    }
}

/* Sets up the editor: its materials, the generator code menu and the options menu. */
void edppInit(void) {
    EDUIATTR attr;

    attr.acol[0] = 0x80000000;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    edpp_first_time_this_level = 1;
    edpp_mtl = NuMtlCreate(1);
    edpp_mtl->diffuse.r = 0.5f;
    edpp_mtl->diffuse.g = 0.5f;
    edpp_mtl->diffuse.b = 0.5f;
    edpp_mtl->attrib.cull = 2;
    edpp_mtl->attrib.zmode = 0;
    edpp_mtl->alpha = 1.0f;
    edpp_mtl->attrib.alpha = 0;
    NuMtlUpdate(edpp_mtl);
    edpp_boxmtl = NuMtlCreate(1);
    edpp_boxmtl->diffuse.r = 0.5f;
    edpp_boxmtl->diffuse.g = 0.5f;
    edpp_boxmtl->diffuse.b = 0.5f;
    edpp_boxmtl->attrib.cull = 2;
    edpp_boxmtl->attrib.zmode = 3;
    edpp_boxmtl->alpha = 1.0f;
    edpp_boxmtl->attrib.alpha = 0;
    NuMtlUpdate(edpp_boxmtl);
    edpp_curr = -1;
    edpp_nearest = -1;
    edpp_create_type = -1;
    edpp_effect_list = 0;
    edpp_emitrotz = 0;
    edpp_emitroty = 0;
    edpp_emitrotx = 0;

    ptlgcodemenu = eduiMenuCreate(70, 70, 180, 250, ed_fnt, NULL, "GenCode Type");
    if (ptlgcodemenu != NULL) {
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(1, &attr, 0, 1, cbPtlSelGCode, "None"));
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(2, &attr, 0, 1, cbPtlSelGCode,

                                                          "Pos"));
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(3, &attr, 0, 1, cbPtlSelGCode,

                                                          "PosRev"));
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(4, &attr, 0, 1, cbPtlSelGCode,

                                                          "Splash"));
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(5, &attr, 0, 1, cbPtlSelGCode,

                                                          "AshRock"));
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(6, &attr, 0, 1, cbPtlSelGCode,

                                                          "PosRevTree"));
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(7, &attr, 0, 1, cbPtlSelGCode,

                                                          "PosAll"));
    }
    ptloptmenu = eduiMenuCreate(70, 70, 250, 300, ed_fnt, cbPtlCancel, "Options");
    if (ptloptmenu != NULL) {
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbEffectListMenu, "Effect List..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlTypeMenu, "Particle Type..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlDataMenu, "Data Menu..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlGSortMenu, "GenSort Type..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlColMenu, "Particle Colour..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlTextureMenu, "Particle Texture..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlEmitMenu, "Emitter Settings..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlSizeMenu, "Particle Size..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlRotMenu, "Particle Rotation..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlJibMenu, "Particle Jibber..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, edptlcbBounceMenu, "Particle Bounces..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, edptlcbSoundsMenu, "Attached Sounds..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlDamageMenu, "Particle Damage..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, cbPtlInstanceSettingsMenu, "Instance Settings..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &attr, 0, 0, cbPtlSScaleMenu, "Super Scale..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &attr, 0, 0, edptlcbDpadModeMenu, "Dpad Mode..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, edptlcbSwitchMenu, "Switch Menu..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, edptlcbGroupMenu, "Render Settings..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, edptlcbDetailMenu, "Detail Level Settings..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, edptlcbPageMenu, "Test Page Menu..."));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, edptlcbResetParticles, "Reset Particles"));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemToggleCreate(1, &attr, 0, 1, cbPtlSnapToggle, "Snap"));
        eduiMenuAddItem(ptloptmenu,

                        eduiItemSelCreate(1, &attr, 0, 0, edptlcbJumpToGameLocation, "Jump To Game Location"));
    }
}

EDREG edptldesc = {NULL,     NULL,      "Particle Positioner", edppInit, edppClose, edppEnter, NULL, NuEmptyFolded, NULL, NULL, 0x706c7470,
                   edppProc, edppRender};
