// from saga-pc src/legoapi/ripples.cpp
extern "C" {
#include "legoapi/ripples.h"
#include "legoapi/utilities.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nu3d/nurndr.h"
}

extern "C" {
    extern float FRAMETIME;
}

static char RippleEffectNames[2][16] = {"WATEREFFECT", "FORCEFIELD"};
float g_unk0064e584 = -0.5f;
float g_unk0064e588 = -0.5f;
float g_unk0064e58c = 0.5f;

extern "C" int LookupRippleEffectIndex(char *name) {
    int i;
    for (i = 0; i < 2; ++i) {
        if (NuStrCmp(RippleEffectNames[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

RIPPLE_NODE **eraselist = 0;
int RippleEraseCount = 0;

static void SetupMainPoolPtrs(RIPPLE_NODE *nodes, int count) {
    int i;
    if (nodes != NULL) {
        for (i = 1; i < count - 1; ++i) {
            nodes[i].next = &nodes[i + 1];
            nodes[i].previous = &nodes[i - 1];
        }
        nodes[0].next = &nodes[1];
        nodes[0].previous = &nodes[count - 1];
        nodes[count - 1].next = &nodes[0];
        nodes[count - 1].previous = &nodes[count - 2];
    }
}

static RIPPLE_NODE *RippleAllocNodes(VARIPTR *buffer, int count) {
    RIPPLE_NODE *nodes = (RIPPLE_NODE *)((buffer->intaddr + 127) & ~127u);
    buffer->intaddr = (unsigned int)nodes + count * sizeof(*nodes);
    return nodes;
}

static RIPPLE_NODE **RippleAllocEraseList(VARIPTR *buffer, int count) {
    RIPPLE_NODE **erase_list = (RIPPLE_NODE **)((buffer->intaddr + 3) & ~3u);
    buffer->intaddr = (unsigned int)(erase_list + count);
    return erase_list;
}

static RIPPLE_NODE *RippleAllocPool(VARIPTR *buffer, int count) {
    RIPPLE_NODE *nodes = RippleAllocNodes(buffer, count);
    SetupMainPoolPtrs(nodes, count);
    eraselist = RippleAllocEraseList(buffer, count);
    return nodes;
}

/* Carving the set, its node pool and the erase list out of the level buffer. */
static RIPPLE_SET *RippleAllocSet(VARIPTR *buffer) {
    RIPPLE_SET *set = (RIPPLE_SET *)((buffer->intaddr + 3) & ~3u);
    buffer->intaddr = (unsigned int)(set + 1);
    return set;
}

extern "C" void InitRipples(RIPPLE_SET **result, VARIPTR *buffer, VARIPTR *unused_end, int count) {
    RIPPLE_NODE *nodes;
    int node_count;
    *result = RippleAllocSet(buffer);
    node_count = count <= 0 ? 0 : count;
    if (node_count >= 64) {
        node_count = 64;
    }
    (*result)->capacity = (u16)node_count;
    (*result)->active_count = 0;
    nodes = RippleAllocPool(buffer, (*result)->capacity);
    (*result)->nodes = nodes;
    (*result)->free_head = (*result)->nodes;
    (*result)->newest = NULL;
    (*result)->oldest = NULL;
}

static RIPPLE_NODE *RippleAlloc(RIPPLE_SET *set) {
    RIPPLE_NODE *next_free = set->free_head;
    RIPPLE_NODE *newest = set->newest;
    RIPPLE_NODE *node;
    if (set->active_count < set->capacity) {
        node = next_free;
        if (next_free->next == next_free) {
            next_free = NULL;
        } else {
            next_free->next->previous = next_free->previous;
            next_free->previous->next = next_free->next;
            next_free = next_free->next;
        }
        if (newest != NULL) {
            node->next = newest->next;
            node->next->previous = node;
            node->previous = newest;
            newest->next = node;
        } else {
            node->next = node;
            node->previous = node;
        }
        ++set->active_count;
        set->free_head = next_free;
        set->newest = node;
        if (set->active_count == set->capacity) {
            set->free_head = NULL;
        }
        return node;
    }
    return NULL;
}

static void RippleFreeNode(RIPPLE_SET *set, RIPPLE_NODE *node) {
    RIPPLE_NODE *free_head = set->free_head;
    RIPPLE_NODE *newest = set->newest;
    if (set->active_count > 0) {
        if (node->previous != NULL) {
            node->previous->next = node->next;
        } else {
            newest = node->next;
        }
        if (node->next != NULL) {
            node->next->previous = node->previous;
        }
        if (free_head == NULL) {
            node->previous = node;
            node->next = node;
        } else {
            node->next = free_head->next;
            free_head->next = node;
            node->previous = free_head;
            node->next->previous = node;
        }
        --set->active_count;
        set->free_head = node;
        set->newest = newest;
        if (set->active_count == 0) {
            set->newest = NULL;
            set->oldest = NULL;
        }
    }
}

extern "C" void AddRipple(RIPPLE_SET *set, NUMTX *matrix, float size, float growth, float lifetime, float delay, RIPPLE_COLOUR start_color,
                          RIPPLE_COLOUR end_color, int flags, NUMTL *material, NUVEC *velocity) {
    RIPPLE_NODE *node;
    if (material == NULL || set == NULL) {
        return;
    }
    node = RippleAlloc(set);
    if (node == NULL) {
        node = set->oldest;
        set->newest = set->oldest;
        set->oldest = set->oldest->next;
    } else if (set->oldest == NULL) {
        set->oldest = node;
    }
    if (node != NULL) {
        node->matrix = *matrix;
        node->material = material;
        node->size = size;
        node->growth = growth;
        node->initial_size = size;
        node->flags = (u16)flags;
        node->color = start_color.value;
        node->end_color = end_color.value;
        node->start_color = start_color.value;
        node->age = 0;
        node->lifetime = lifetime;
        node->delay = delay;
        if (velocity != NULL) {
            node->velocity = *velocity;
        } else {
            node->velocity = v000;
        }
    }
}

/* Frees an expired node, moving the oldest mark past it first. */
static void RippleErase(RIPPLE_SET *set, RIPPLE_NODE *node) {
    if (set != NULL && node != NULL) {
        if (node == set->oldest) {
            set->oldest = set->oldest->next;
        }
        RippleFreeNode(set, node);
    }
}

extern "C" void UpdateRippleSet(RIPPLE_SET *set) {
    RIPPLE_NODE *node;
    RIPPLE_NODE *next;
    int i;
    if (set == NULL) {
        return;
    }
    node = set->newest;
    for (i = 0; i < set->active_count; ++i) {
        if (node == NULL) {
            continue;
        }
        next = node->next;
        if (node->age <= node->lifetime) {
            if (node->delay > 0.0f) {
                node->delay -= FRAMETIME;
            } else {
                float ratio = node->age / node->lifetime;
                u16 flags = node->flags;
                if ((flags & 1) != 0) {
                    node->initial_size = node->size + (node->growth - node->size) * ratio;
                }
                if ((flags & 2) != 0) {
                    node->start_rgba[3] = (unsigned char)(int)(node->rgba[3] + (node->end_rgba[3] - node->rgba[3]) * ratio);
                }
                if ((flags & 4) != 0) {
                    node->start_rgba[0] = (unsigned char)(int)(node->rgba[0] + (node->end_rgba[0] - node->rgba[0]) * ratio);
                    node->start_rgba[1] = (unsigned char)(int)(node->rgba[1] + (node->end_rgba[1] - node->rgba[1]) * ratio);
                    node->start_rgba[2] = (unsigned char)(int)(node->rgba[2] + (node->end_rgba[2] - node->rgba[2]) * ratio);
                }
                if ((flags & 8) != 0) {
                    node->matrix._30 += node->velocity.x;
                    node->matrix._31 += node->velocity.y;
                    node->matrix._32 += node->velocity.z;
                }
            }
            node->age += FRAMETIME;
        } else {
            eraselist[RippleEraseCount++] = node;
        }
        node = next;
    }
    for (i = 0; i < RippleEraseCount; ++i) {
        node = eraselist[i];
        RippleErase(set, node);
        eraselist[i] = NULL;
    }
    RippleEraseCount = 0;
}

void DrawRipple(RIPPLE_NODE *node) {
    NUVTX_TC1 vertices[4];
    NUMTX matrix;
    NUVEC extent;
    NUVEC corners[4];
    extent.y = node->initial_size;
    corners[0].x = 0;
    corners[0].y = extent.y;
    corners[0].z = 0;
    extent.x = -extent.y;
    corners[1].x = extent.x;
    corners[1].y = 0;
    corners[1].z = 0;
    corners[2].x = -corners[0].x;
    corners[2].y = extent.x;
    corners[2].z = 0;
    corners[3].x = -extent.x;
    corners[3].y = -corners[1].y;
    corners[3].z = 0;
    vertices[0].pnt = corners[0];
    vertices[1].pnt = corners[1];
    vertices[2].pnt = corners[3];
    vertices[3].pnt = corners[2];
    vertices[0].tc[0] = 1;
    vertices[0].tc[1] = 0;
    vertices[1].tc[0] = 0;
    vertices[1].tc[1] = 0;
    vertices[2].tc[0] = 1;
    vertices[2].tc[1] = 1;
    vertices[3].tc[0] = 1;
    vertices[3].tc[1] = 0;
    vertices[0].diffuse = node->start_color;
    vertices[1].diffuse = node->start_color;
    vertices[2].diffuse = node->start_color;
    vertices[3].diffuse = node->start_color;
    matrix = node->matrix;
    NuRndrTriStrip3dClip(vertices, 4, &matrix, node->material);
}

extern "C" void DrawRippleSet(RIPPLE_SET *set) {
    RIPPLE_NODE *node;
    int i;
    if (set == NULL) {
        return;
    }
    node = set->newest;
    for (i = 0; i < set->active_count; ++i) {
        if (node != NULL) {
            DrawRipple(node);
            node = node->next;
        }
    }
}
