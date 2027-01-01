// from matohero src/nu2api/nu3d/pc/nuportal_pc.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nuportal.h"

#include <string.h>

unsigned char PortalVisiFlags[625];

void clipRoomAgainstFrustrum_nodisplaylist(NUGSCN *gsc, NUROOM *room, NUFRUSTRUM *frust) {
    unsigned int i;
    i16 inst;
    int pvis;
    NUINSTANCE *instance;
    NUINSTANCE **insts = &gsc->instances;
    int bound;

    for (i = 0; i < room->ninstances; i++) {
        inst = room->instances[i];
        bound = inst;
        instance = &(*insts)[inst];
        if (instance->anim != NULL || (*insts)[inst].flags.isspecial) {
            instance->flags.visitest = 1;
        } else if (!instance->flags.visitest) {
            pvis = clipTestSphere(&gsc->bounds.spheres[bound], frust);
            switch (pvis) {
                case 1:
                    instance->flags.visitest = 1;
                    break;
                case 2:
                    if (clipTestBox(&gsc->bounds.boxes[bound * 2], &gsc->bounds.boxes[bound * 2 + 1], frust->planes, frust->nplanes)) {
                        instance->flags.visitest = 1;
                    }
                    break;
            }
        }
    }
}

void Initialise_PS(NUGSCN *gsc) {
    gsc->visibility.PortalVisiFlags = PortalVisiFlags;
}

/* The camera's own room: all its instances are visible. */
void FlagRoomInstancesAsVisible(NUROOM *room, NUGSCN *gsc) {
    int i;

    if (gsc->display_list != NULL) {
        for (i = 0; i < room->ninstances; i++) {
            PortalVisiFlags[room->instances[i] >> 3] |= 1 << (room->instances[i] & 7);
        }
    } else {
        for (i = 0; i < room->ninstances; i++) {
            gsc->instances[room->instances[i]].flags.visitest = 1;
        }
    }
}

void SetAllInstancesVisible(NUGSCN *gsc) {
    int i;

    if (gsc->display_list != NULL) {
        memset(PortalVisiFlags, 0xff, sizeof(PortalVisiFlags));
    } else {
        for (i = 0; i < gsc->numinstance; i++) {
            gsc->instances[i].flags.visitest = 1;
        }
    }
}

void SetAllInstancesHidden(NUGSCN *gsc) {
    int i;

    if (gsc->display_list != NULL) {
        memset(PortalVisiFlags, 0, sizeof(PortalVisiFlags));
    } else {
        for (i = 0; i < gsc->numinstance; i++) {
            gsc->instances[i].flags.visitest = 0;
        }
    }
}

/* Marks the room's instances inside the frustum (sphere test, then the box when the
 * sphere straddles a plane). Instances flagged special in the display list always count. */
void clipRoomAgainstFrustrum(NUGSCN *gsc, NUROOM *room, NUFRUSTRUM *frust) {
    unsigned int i;
    unsigned int inst;
    int pvis;

    if (gsc->display_list == NULL) {
        clipRoomAgainstFrustrum_nodisplaylist(gsc, room, frust);
        return;
    }
    for (i = 0; i < room->ninstances; i++) {
        inst = room->instances[i];
        if ((gsc->display_list->SpecialFlags[inst >> 3] >> (inst & 7)) & 1) {
            PortalVisiFlags[inst >> 3] |= 1 << (inst & 7);
        } else if (!((PortalVisiFlags[inst >> 3] >> (inst & 7)) & 1)) {
            pvis = clipTestSphere(&gsc->bounds.spheres[inst], frust);
            switch (pvis) {
                case 1:
                    PortalVisiFlags[inst >> 3] |= 1 << (inst & 7);
                    break;
                case 2:
                    if (clipTestBox(&gsc->bounds.boxes[inst * 2], &gsc->bounds.boxes[inst * 2 + 1], frust->planes, frust->nplanes)) {
                        PortalVisiFlags[inst >> 3] |= 1 << (inst & 7);
                    }
                    break;
            }
        }
    }
}

void FUN_00581240(void) {
}

void FUN_00581250(void) {
}

void FUN_00581260(void) {
}
