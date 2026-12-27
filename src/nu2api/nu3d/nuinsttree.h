#pragma once
#include "nu2api/nu3d/nugscn.h"

typedef struct NuInstanceTreeBox_s {
    NUVEC4 Centre;
    NUVEC4 Extents;
} NuInstanceTreeBox;

typedef struct NuInstanceTreeNode_s {
    u16 BoxIndex;
    u16 NumChildLeafs;
    u16 NumChildren;
    u16 ChildrenIndex;
    u16 NumLeaves;
    u16 LeafsIndex;
} NuInstanceTreeNode;

typedef struct NuInstanceTree_s {
    unsigned int Version;
    u16 NumLeafs;
    u16 *Leafs;
    NuInstanceTreeBox *LeafBoxes;
    u16 NumNodes;
    NuInstanceTreeNode *Nodes;
    NuInstanceTreeBox *NodeBoxes;
    u16 NumRoots;
    u16 *Roots;
    float *FarClipDistances;
    u16 NumInstances;
    u16 *ClipIndexes;
} NuInstanceTree;

typedef struct nuvisiocclusion_s {
    int NumRows;
    int NumColumns;
    float WorldMinX;
    float WorldMaxX;
    float WorldMinZ;
    float WorldMaxZ;
    float WorldX_To_GridX;
    float WorldZ_To_GridZ;
    int Compressed;
    int BitArraySize;
    int NumCells;
    unsigned char **CellHash;
} NUVISIOCCLUSION;

extern int do_InstTree;
NUVISIBILITY *NuVisiEvaluate(NUGSCN *gsc, void *visibuff);
void NuVisiInstTree(NUVISIBILITY *visi, NUGSCN *gsc);
void NuVisiOcclusion(NUVISIBILITY *visi);
