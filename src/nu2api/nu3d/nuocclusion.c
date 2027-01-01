// from bonkle src/nu2api.bionicleps2/nu3d/nuocclusion.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nuinsttree.h"
#include "nu2api/nucore/numem.h"

#include <string.h>

unsigned char OcclusionBitArray[0x2000];

int UsingOcclusionData;

int CurrentViewBox = -1;

/* Nothing in the game reads these two. */
float g_unk0065d124 = 1.0f;
int g_unk0065d128 = -1;

static int NuFloorInt(float f) {
    int i = (int)f;
    return (float)i > f ? i - 1 : i;
}

/* Finds the flags of the instances that can be seen from the camera's cell, and unpacks them. */
void NuVisiOcclusion(NUVISIBILITY *visi) {
    NUVISIOCCLUSION *Occ;
    NUVEC *Pos;
    unsigned char *PackedData;
    unsigned char *UnpackedData;
    unsigned char *BufferEnd;
    int i;
    int x;

    Pos = (NUVEC *)&NuCameraGetMtx()->_30;
    Occ = visi->occlusion;
    if (Pos->x < Occ->WorldMinX || Pos->x > Occ->WorldMaxX || Pos->z < Occ->WorldMinZ || Pos->z > Occ->WorldMaxZ) {
        return;
    }
    i = NuFloorInt((Pos->z - Occ->WorldMinZ) * Occ->WorldZ_To_GridZ);
    x = NuFloorInt((Pos->x - Occ->WorldMinX) * Occ->WorldX_To_GridX);
    i = i * Occ->NumColumns + x;
    visi->visiflags = Occ->CellHash[i];
    UsingOcclusionData = visi->visiflags != NULL;
    if (Occ->Compressed != 1 || visi->visiflags == NULL) {
        return;
    }
    visi->visiflags = OcclusionBitArray;
    if (i == CurrentViewBox) {
        return;
    }
    CurrentViewBox = i;
    PackedData = Occ->CellHash[i];
    UnpackedData = OcclusionBitArray;
    BufferEnd = UnpackedData + Occ->BitArraySize;
    while (UnpackedData < BufferEnd) {
        unsigned char Block = *PackedData++;
        unsigned char Length = Block >> 2;
        unsigned char Type = Block & 3;

        if (Type <= 1) {
            memset(UnpackedData, (unsigned char)(Type - (Type << 1)), Length);
        } else {
            NuMemMove(UnpackedData, PackedData, Length);
            PackedData += Length;
        }
        UnpackedData += Length;
    }
}
