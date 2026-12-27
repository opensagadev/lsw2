// from saga-pc src/legogame/shop.cpp
extern "C" {
#include <stdio.h>
#include <string.h>
#include "legoapi/world.h"
#include "legogame/game.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"

    extern void (*ShopDrawPanelFn)(void);
}
#include "legogame/shop.h"
#include "nu2api/numath/vumtx.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static float scale2;
static char ShopMoveItems;
static nugspline_s *splshelf;
static float SubBigCharPush;
static float ShopScaleOverride[7];
static float scale4;
static float scalenorm;
static int (*menuptr)(void *menu);
static float SubNormCharPush;
static float ShopSlideTimer;
static float scalepicked;
static float scale3;
static float subpush[3];
NUHSPECIAL atoz0to9icon[36];
NUVEC *shopcamlookat;
int picked;
NUVEC SubShelfPos[7];

void InitAlphaList(void) {
    char name[16];
    NUHSPECIAL *icon;
    int letter;
    int i;

    letter = 'a';
    icon = atoz0to9icon;
    for (i = 0; i < 26; ++i) {
        memset(name, 0, sizeof(name));
        sprintf(name, "shop_%c", letter);
        NuSpecialFind(WORLD->current_gscn, icon, name, 1);
        ++letter;
        ++icon;
    }
    letter = '0';
    icon = &atoz0to9icon[26];
    for (i = 0; i < 10; ++i) {
        memset(name, 0, sizeof(name));
        sprintf(name, "shop_%c", letter);
        NuSpecialFind(WORLD->current_gscn, icon, name, 1);
        ++letter;
        ++icon;
    }
}

int MoveSubItemsRight(int *ids, NUVEC *positions, int count) {
    int angle;
    int i;
    float phase;
    float reverse_phase;
    float t;
    if (ShopSlideTimer <= 0.0f) {
        for (i = 0; i < 6; ++i) {
            ids[i] = ids[i + 1];
        }
        ++ids[6];
        if (ids[6] >= count) {
            ids[6] = 0;
        }
        positions[0] = SubShelfPos[0];
        positions[1] = SubShelfPos[1];
        positions[2] = SubShelfPos[2];
        positions[3] = SubShelfPos[3];
        positions[4] = SubShelfPos[4];
        positions[5] = SubShelfPos[5];
        positions[6] = SubShelfPos[6];
        ShopSlideTimer = 0.0f;
        scale4 = scalenorm;
        scale3 = scalepicked;
        scale2 = scalenorm;
        subpush[0] = SubNormCharPush;
        subpush[1] = SubBigCharPush;
        subpush[2] = SubNormCharPush;
        ShopMoveItems = 0;
        ShopScaleOverride[0] = 0.0f;
        ShopScaleOverride[1] = 0.4f;
        ShopScaleOverride[2] = 0.8f;
        ShopScaleOverride[4] = 0.8f;
        ShopScaleOverride[5] = 0.4f;
        ShopScaleOverride[6] = 0.0f;
        return 1;
    }
    t = 1.0f - ShopSlideTimer * 8.0f;
    phase = t;
    reverse_phase = 1.0f - t;
    angle = (int)(t * 32768.0f + 16384.0f);
    t = 1.0f - (NuTrigTable[(angle >> 1) & 0x7fff] + 1.0f) * 0.5f;
    t = MAX(0.0f, MIN(t, 1.0f));
    positions[1].x = SubShelfPos[1].x + (SubShelfPos[0].x - SubShelfPos[1].x) * t;
    positions[1].y = SubShelfPos[1].y + (SubShelfPos[0].y - SubShelfPos[1].y) * t;
    positions[1].z = SubShelfPos[1].z + (SubShelfPos[0].z - SubShelfPos[1].z) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    positions[2].x = SubShelfPos[2].x + (SubShelfPos[1].x - SubShelfPos[2].x) * t;
    positions[2].y = SubShelfPos[2].y + (SubShelfPos[1].y - SubShelfPos[2].y) * t;
    positions[2].z = SubShelfPos[2].z + (SubShelfPos[1].z - SubShelfPos[2].z) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    positions[3].x = SubShelfPos[3].x + (SubShelfPos[2].x - SubShelfPos[3].x) * t;
    positions[3].y = SubShelfPos[3].y + (SubShelfPos[2].y - SubShelfPos[3].y) * t;
    positions[3].z = SubShelfPos[3].z + (SubShelfPos[2].z - SubShelfPos[3].z) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    positions[4].x = SubShelfPos[4].x + (SubShelfPos[3].x - SubShelfPos[4].x) * t;
    positions[4].y = SubShelfPos[4].y + (SubShelfPos[3].y - SubShelfPos[4].y) * t;
    positions[4].z = SubShelfPos[4].z + (SubShelfPos[3].z - SubShelfPos[4].z) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    positions[5].x = SubShelfPos[5].x + (SubShelfPos[4].x - SubShelfPos[5].x) * t;
    positions[5].y = SubShelfPos[5].y + (SubShelfPos[4].y - SubShelfPos[5].y) * t;
    positions[5].z = SubShelfPos[5].z + (SubShelfPos[4].z - SubShelfPos[5].z) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    positions[6].x = SubShelfPos[6].x + (SubShelfPos[5].x - SubShelfPos[6].x) * t;
    positions[6].y = SubShelfPos[6].y + (SubShelfPos[5].y - SubShelfPos[6].y) * t;
    positions[6].z = SubShelfPos[6].z + (SubShelfPos[5].z - SubShelfPos[6].z) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    scale3 = scalepicked + (scalenorm - scalepicked) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    scale2 = scalenorm + (scalepicked - scalenorm) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    subpush[1] = SubBigCharPush + (SubNormCharPush - SubBigCharPush) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    subpush[2] = SubNormCharPush + (SubBigCharPush - SubNormCharPush) * t;
    ShopScaleOverride[0] = reverse_phase;
    ShopScaleOverride[6] = phase;
    return 0;
}

int MoveSubItemsLeft(int *ids, NUVEC *positions, int count) {
    int angle;
    int i;
    float phase;
    float reverse_phase;
    float t;
    if (ShopSlideTimer <= 0.0f) {
        for (i = 6; i > 0; --i) {
            ids[i] = ids[i - 1];
        }
        --ids[0];
        if (ids[0] < 0) {
            ids[0] = count - 1;
        }
        positions[0] = SubShelfPos[0];
        positions[1] = SubShelfPos[1];
        positions[2] = SubShelfPos[2];
        positions[3] = SubShelfPos[3];
        positions[4] = SubShelfPos[4];
        positions[5] = SubShelfPos[5];
        positions[6] = SubShelfPos[6];
        ShopSlideTimer = 0.0f;
        scale4 = scalenorm;
        scale3 = scalepicked;
        scale2 = scalenorm;
        subpush[0] = SubNormCharPush;
        subpush[1] = SubBigCharPush;
        subpush[2] = SubNormCharPush;
        ShopMoveItems = 0;
        ShopScaleOverride[0] = 0.0f;
        ShopScaleOverride[1] = 0.4f;
        ShopScaleOverride[2] = 0.8f;
        ShopScaleOverride[4] = 0.8f;
        ShopScaleOverride[5] = 0.4f;
        ShopScaleOverride[6] = 0.0f;
        return 1;
    }
    t = 1.0f - ShopSlideTimer * 8.0f;
    phase = t;
    reverse_phase = 1.0f - t;
    angle = (int)(t * 32768.0f + 16384.0f);
    t = 1.0f - (NuTrigTable[(angle >> 1) & 0x7fff] + 1.0f) * 0.5f;
    t = MAX(0.0f, MIN(t, 1.0f));
    positions[5].x = SubShelfPos[5].x + (SubShelfPos[6].x - SubShelfPos[5].x) * t;
    positions[5].y = SubShelfPos[5].y + (SubShelfPos[6].y - SubShelfPos[5].y) * t;
    positions[5].z = SubShelfPos[5].z + (SubShelfPos[6].z - SubShelfPos[5].z) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    positions[4].x = SubShelfPos[4].x + (SubShelfPos[5].x - SubShelfPos[4].x) * t;
    positions[4].y = SubShelfPos[4].y + (SubShelfPos[5].y - SubShelfPos[4].y) * t;
    positions[4].z = SubShelfPos[4].z + (SubShelfPos[5].z - SubShelfPos[4].z) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    positions[3].x = SubShelfPos[3].x + (SubShelfPos[4].x - SubShelfPos[3].x) * t;
    positions[3].y = SubShelfPos[3].y + (SubShelfPos[4].y - SubShelfPos[3].y) * t;
    positions[3].z = SubShelfPos[3].z + (SubShelfPos[4].z - SubShelfPos[3].z) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    positions[2].x = SubShelfPos[2].x + (SubShelfPos[3].x - SubShelfPos[2].x) * t;
    positions[2].y = SubShelfPos[2].y + (SubShelfPos[3].y - SubShelfPos[2].y) * t;
    positions[2].z = SubShelfPos[2].z + (SubShelfPos[3].z - SubShelfPos[2].z) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    positions[1].x = SubShelfPos[1].x + (SubShelfPos[2].x - SubShelfPos[1].x) * t;
    positions[1].y = SubShelfPos[1].y + (SubShelfPos[2].y - SubShelfPos[1].y) * t;
    positions[1].z = SubShelfPos[1].z + (SubShelfPos[2].z - SubShelfPos[1].z) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    positions[0].x = SubShelfPos[0].x + (SubShelfPos[1].x - SubShelfPos[0].x) * t;
    positions[0].y = SubShelfPos[0].y + (SubShelfPos[1].y - SubShelfPos[0].y) * t;
    positions[0].z = SubShelfPos[0].z + (SubShelfPos[1].z - SubShelfPos[0].z) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    scale4 = scalenorm + (scalepicked - scalenorm) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    scale3 = scalepicked + (scalenorm - scalepicked) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    subpush[0] = SubNormCharPush + (SubBigCharPush - SubNormCharPush) * t;
    t = MAX(0.0f, MIN(t, 1.0f));
    subpush[1] = SubBigCharPush + (SubNormCharPush - SubBigCharPush) * t;
    ShopScaleOverride[0] = phase;
    ShopScaleOverride[6] = reverse_phase;
    return 0;
}

void DrawItem(NUHSPECIAL *special, NUVEC *position, float scale_value, float unused, float y_push, u16 x_rotation, u16 y_rotation,
              u16 z_rotation) {
    NUANGVEC angles;
    NUVEC scale;
    NUMTX matrix;

    if (position == NULL) {
        return;
    }
    if (NuSpecialExistsFn(special) == 0) {
        return;
    }
    angles.x = x_rotation;
    angles.y = y_rotation;
    angles.z = z_rotation;
    NuMtxSetRotateXYZVU0(&matrix, &angles);
    scale.x = scale.y = scale.z = scale_value;
    NuMtxScaleVU0(&matrix, &scale);
    *(NUVEC *)&matrix._30 = *position;
    matrix._31 += y_push;
    NuSpecialDrawAt(special, &matrix);
}

static void Shop_DrawItem(SHOPITEM *item, NUVEC *position, float scale_value, float alpha, int opaque, float y_push, u16 x_rotation,
                          u16 y_rotation, u16 z_rotation) {
    NUANGVEC angles;
    NUVEC scale;
    NUMTX matrix;

    if (item == NULL || position == NULL) {
        return;
    }
    if (NuSpecialExistsFn(&item->special) == 0) {
        return;
    }
    angles.x = x_rotation;
    angles.y = y_rotation;
    angles.z = z_rotation;
    NuMtxSetRotateXYZVU0(&matrix, &angles);
    scale.x = scale.y = scale.z = scale_value;
    NuMtxScaleVU0(&matrix, &scale);
    *(NUVEC *)&matrix._30 = *position;
    matrix._31 += y_push;
    if (opaque != 0) {
        NuSpecialDrawAt(&item->special, &matrix);
    } else {
        NuSpecialDrawAtAlpha(&item->special, &matrix, alpha);
    }
}

static void Shop_DrawBrick(SHOPITEM *item, NUVEC *position, float scale_value, float y_push, u16 x_rotation, u16 y_rotation,
                           u16 z_rotation) {
    NUVEC scale;
    NUMTX matrix;

    if (NuSpecialExistsFn(&item->special) != 0) {
        scale.x = scale.y = scale.z = scale_value;
        NuMtxSetScale(&matrix, &scale);
        VuMtxRotateX(&matrix, x_rotation);
        VuMtxRotateY(&matrix, y_rotation);
        VuMtxRotateZ(&matrix, z_rotation);
        NuMtxTranslate(&matrix, position);
        matrix._31 += y_push;
        NuSpecialDrawAt(&item->special, &matrix);
    }
}

extern "C" {

    void DrawShopPanel(void) {
        if (SHOPACTIVE != 0 && ShopDrawPanelFn != NULL) {
            ShopDrawPanelFn();
        }
    }

    void GetShopCamLookPos(NUVEC *position) {
        if (menuptr == ItemMenu && splshelf != NULL && picked != -1) {
            *position = ((NUVEC *)splshelf->pts)[picked];
        } else {
            *position = *shopcamlookat;
        }
    }
}
