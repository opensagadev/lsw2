// from bonkle src/nu2api.bionicleps2/nu3d/nuvisi.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nuinsttree.h"
#include "nu2api/nu3d/nuportal.h"

int do_visibility = 1;

int do_occlusion = 1;

int LoadedOcclusionData;

int VisiSysCameraLock;

/* Works out what the camera sees of a scene; visibuff takes two bits for each instance. */
NUVISIBILITY *NuVisiEvaluate(NUGSCN *gsc, void *visibuff) {
    NUVISIBILITY *visi;

    if (visibuff == NULL || do_visibility == 0) {
        return NULL;
    }
    NuCameraLock(VisiSysCameraLock);
    visi = &gsc->visibility;
    visi->visibuff = NULL;
    visi->visiflags = NULL;
    if (visi->boxtree != NULL) {
        visi->nobjects = ((int *)visi->boxtree)[7];
    } else {
        visi->nobjects = gsc->numinstance;
    }
    visi->clipping_done = 0;
    visi->octree_done = 0;
    visi->InstTree_done = 0;
    LoadedOcclusionData = visi != NULL;
    if (do_occlusion != 0 && visi->occlusion != NULL) {
        NuVisiOcclusion(visi);
    }
    if (visi->portalsys != NULL && portals_enabled != 0) {
        NuPortalVisibility(gsc);
    } else if (visi->InstTree != NULL && do_InstTree != 0) {
        visi->visibuff = visibuff;
        NuVisiInstTree(visi, gsc);
        visi->clipping_done = 1;
    }
    NuCameraUnlock();
    return visi;
}
