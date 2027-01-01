// from bonkle src/nu2api.bionicleps2/nu3d/nuInstTree_gen.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nudlist.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/vuvec.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nuinsttree.h"
#include "nu2api/nu3d/nurndr.h"

int do_InstTree = 1;

_VUMTX CamSpaceFrustrumPlanes;

_VUMTX ScissorPlanes;

_VUMTX CamSpaceScissorPlanes;

_VUMTX FrustrumPlanes;

_VUVEC AbsNearPlane;

_VUMTX AbsScissorPlanes;

_VUVEC NearPlane;

_VUMTX AbsFrustrumPlanes;

int TreeInitialised;

NUVISIBILITY *myvisi;

void NuMtxSetZero(NUMTX *matrix);

void DrawAABox(NUVEC *Centre, NUVEC *Extents, int Col) {
    _VUVEC Max;
    _VUVEC Min;

    VuVecAdd(&Max.v, Centre, Extents);
    VuVecSub(&Min.v, Centre, Extents);
    NuCameraUnlock();
    NuRndrBoundingBox(&Min.v, &Max.v, &numtx_identity, Col);
    NuCameraRelock();
}

void BuildCamSpaceClipPlanes(void) {
    float near_distance = global_camera.nearclip;
    float near_squared;
    TreeInitialised = 1;
    near_squared = near_distance * near_distance;
    {
        float horizontal;
        float vertical;
        float squared;
        float inverse_horizontal;
        float inverse_vertical;
        horizontal = zx * near_distance;
        vertical = near_distance * zy;
        squared = horizontal * horizontal + near_squared;
        inverse_horizontal = 1.0f / NuFsqrt(squared);
        squared = vertical * vertical + near_squared;
        inverse_vertical = 1.0f / NuFsqrt(squared);
        NuMtxSetZero(&CamSpaceFrustrumPlanes.m);
        CamSpaceFrustrumPlanes.m._00 = -near_distance * inverse_horizontal;
        CamSpaceFrustrumPlanes.m._20 = -horizontal * inverse_horizontal;
        CamSpaceFrustrumPlanes.m._01 = -CamSpaceFrustrumPlanes.m._00;
        CamSpaceFrustrumPlanes.m._21 = CamSpaceFrustrumPlanes.m._20;
        CamSpaceFrustrumPlanes.m._12 = near_distance * inverse_vertical;
        CamSpaceFrustrumPlanes.m._22 = -vertical * inverse_vertical;
        CamSpaceFrustrumPlanes.m._13 = -CamSpaceFrustrumPlanes.m._12;
        CamSpaceFrustrumPlanes.m._23 = CamSpaceFrustrumPlanes.m._22;
    }
    {
        float horizontal;
        float vertical;
        float squared;
        float inverse_horizontal;
        float inverse_vertical;
        horizontal = zxs * near_distance;
        vertical = near_distance * zys;
        squared = horizontal * horizontal + near_squared;
        inverse_horizontal = 1.0f / NuFsqrt(squared);
        squared = vertical * vertical + near_squared;
        inverse_vertical = 1.0f / NuFsqrt(squared);
        NuMtxSetZero(&CamSpaceScissorPlanes.m);
        CamSpaceScissorPlanes.m._00 = -near_distance * inverse_horizontal;
        CamSpaceScissorPlanes.m._20 = -horizontal * inverse_horizontal;
        CamSpaceScissorPlanes.m._01 = -CamSpaceScissorPlanes.m._00;
        CamSpaceScissorPlanes.m._21 = CamSpaceScissorPlanes.m._20;
        CamSpaceScissorPlanes.m._12 = near_distance * inverse_vertical;
        CamSpaceScissorPlanes.m._22 = -vertical * inverse_vertical;
        CamSpaceScissorPlanes.m._13 = -CamSpaceScissorPlanes.m._12;
        CamSpaceScissorPlanes.m._23 = CamSpaceScissorPlanes.m._22;
    }
}

void ChooseCorrectLOD(int *ClipObjIndex, NUVEC *Centre, float *clip_range) {
    NUVEC Temp;
    float dist;

    if (clip_range[*ClipObjIndex] != 0.0f) {
        NuVecSub(&Temp, Centre, (NUVEC *)&global_camera.mtx._30);
        dist = NuVecMagSqr(&Temp);
        while (dist < clip_range[*ClipObjIndex]) {
            (*ClipObjIndex)++;
        }
    }
}

static void BuildWorldSpaceClipPlanes(void) {
    NuMtxMulH(&FrustrumPlanes.m, &vmtx, &CamSpaceFrustrumPlanes.m);
    NuMtxMulH(&ScissorPlanes.m, &vmtx, &CamSpaceScissorPlanes.m);
    NearPlane.v = *(NUVEC *)&global_camera.mtx._20;
    NearPlane.w = -VuVecDot((NUVEC *)&global_camera.mtx._30, (NUVEC *)&global_camera.mtx._20);
    AbsNearPlane.x = NuFabs(NearPlane.x);
    AbsNearPlane.y = NuFabs(NearPlane.y);
    AbsNearPlane.z = NuFabs(NearPlane.z);
    AbsNearPlane.w = 0.0f;
    VuVecAbs(&AbsFrustrumPlanes.v[0].v4, &FrustrumPlanes.v[0].v4);
    VuVecAbs(&AbsFrustrumPlanes.v[1].v4, &FrustrumPlanes.v[1].v4);
    VuVecAbs(&AbsFrustrumPlanes.v[2].v4, &FrustrumPlanes.v[2].v4);
    VuVecSet(&AbsFrustrumPlanes.v[3].v4, 0.0f, 0.0f, 0.0f, 0.0f);
    VuVecAbs(&AbsScissorPlanes.v[0].v4, &ScissorPlanes.v[0].v4);
    VuVecAbs(&AbsScissorPlanes.v[1].v4, &ScissorPlanes.v[1].v4);
    VuVecAbs(&AbsScissorPlanes.v[2].v4, &ScissorPlanes.v[2].v4);
    VuVecSet(&AbsScissorPlanes.v[3].v4, 0.0f, 0.0f, 0.0f, 0.0f);
}

int NuCameraIntersectsAABB(NUVEC4 *Pos, NUVEC4 *Extents, float FarClip, int ClipScissorRegion) {
    _VUVEC Distances;
    _VUVEC Radii;
    float Radius;
    float Dist;
    float FarDist;
    float NearDist;

    Radius = Extents->y * AbsNearPlane.y + Extents->x * AbsNearPlane.x + Extents->z * AbsNearPlane.z;
    Dist = Pos->y * NearPlane.y + Pos->x * NearPlane.x + Pos->z * NearPlane.z;
    Dist += NearPlane.w;
    FarDist = Dist - FarClip;
    NearDist = Dist - global_camera.nearclip;
    if (!(FarDist > Radius || NearDist < -Radius)) {
        VuVec4MtxTransform(&Distances.v4, (NUVEC *)Pos, &FrustrumPlanes.m);
        VuVecMtxTransform(&Radii.v, (NUVEC *)Extents, &AbsFrustrumPlanes.m);
        if (!(Distances.x > Radii.x) && !(Distances.y > Radii.y) && !(Distances.z > Radii.z) && !(Distances.w > Radii.w)) {
            if (Distances.x > -Radii.x || Distances.y > -Radii.y || Distances.z > -Radii.z || Distances.w > -Radii.w) {
                if (ClipScissorRegion == 0) {
                    return 2;
                }
                VuVec4MtxTransform(&Distances.v4, (NUVEC *)Pos, &ScissorPlanes.m);
                VuVecMtxTransform(&Radii.v, (NUVEC *)Extents, &AbsScissorPlanes.m);
                if (Distances.x > Radii.x || Distances.y > Radii.y || Distances.z > Radii.z || Distances.w > Radii.w) {
                    return 0;
                }
                if (Distances.x > -Radii.x || Distances.y > -Radii.y || Distances.z > -Radii.z || Distances.w > -Radii.w) {
                    return 2;
                }
                return 1;
            }
            if (ClipScissorRegion == 0) {
                if (FarDist > -Radius || NearDist < Radius) {
                    return 2;
                }
            }
            return 1;
        }
    }
    return 0;
}

static void ClipInstTree(NuInstanceTree *Tree, int RootIndex, NUDISPLAYSCENE *ds, unsigned char *occlusionflags) {
    NuInstanceTreeNode *NodeStack[100];
    NuInstanceTreeNode **StackTop;
    float far_clip;

    StackTop = NodeStack + 1;
    NodeStack[0] = &Tree->Nodes[Tree->Roots[RootIndex]];
    far_clip = Tree->FarClipDistances[RootIndex];
    if (far_clip == 0.0f) {
        far_clip = global_camera.farclip;
    }
    do {
        NuInstanceTreeNode *ThisNode = *--StackTop;
        NuInstanceTreeBox *Box = &Tree->NodeBoxes[ThisNode->BoxIndex];
        int outcode = NuCameraIntersectsAABB(&Box->Centre, &Box->Extents, far_clip, 0);

        if (outcode == 0) {
            continue;
        }
        if (outcode == 1) {
            u16 *ThisLeaf = Tree->Leafs + ThisNode->LeafsIndex;
            u16 *LastLeaf = ThisLeaf + ThisNode->NumChildLeafs;

            while (ThisLeaf != LastLeaf) {
                u16 index = *ThisLeaf++;

                myvisi->visibuff[index >> 2] |= (unsigned char)(1 << ((index & 3) * 2));
            }
        } else {
            if (ThisNode->NumChildren > 0) {
                NuInstanceTreeNode *ThisChild = Tree->Nodes + ThisNode->ChildrenIndex;
                NuInstanceTreeNode *LastChild = ThisChild + ThisNode->NumChildren;

                while (ThisChild != LastChild) {
                    *StackTop++ = ThisChild++;
                }
            }
            if (ThisNode->NumLeaves > 0) {
                u16 *ThisLeaf = Tree->Leafs + ThisNode->LeafsIndex;
                u16 *LastLeaf = ThisLeaf + ThisNode->NumLeaves;
                NuInstanceTreeBox *ThisBox = Tree->LeafBoxes + ThisNode->LeafsIndex;

                while (ThisLeaf != LastLeaf) {
                    u16 index = *ThisLeaf++;
                    int leafcode = NuCameraIntersectsAABB(&ThisBox->Centre, &ThisBox->Extents, far_clip, 1);

                    myvisi->visibuff[index >> 2] |= (unsigned char)(leafcode << ((index & 3) * 2));
                    ThisBox++;
                }
            }
        }
    } while (StackTop != NodeStack);
}

void NuVisiInstTree(NUVISIBILITY *visi, NUGSCN *gsc) {
    int i;
    NuInstanceTree *Tree;

    visi->InstTree_done = visi->InstTree != NULL && do_InstTree != 0;
    if (visi->InstTree_done) {
        myvisi = visi;
        if (TreeInitialised == 0) {
            BuildCamSpaceClipPlanes();
        }
        BuildWorldSpaceClipPlanes();
        Tree = visi->InstTree;
        for (i = Tree->NumRoots - 1; i >= 0; i--) {
            ClipInstTree(visi->InstTree, i, gsc->display_list, visi->visiflags);
        }
    }
}
