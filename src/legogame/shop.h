// from saga-pc src/legoapi/menus/screens/shop.h
#ifndef SHOP_H
#define SHOP_H

#include "common.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/nuvec.h"

/* Something that the shop sells. */
typedef struct SHOPITEM {
    unsigned char unknown_00[0x78];
    NUHSPECIAL special; /* 0x78 */
} SHOPITEM;

#ifdef __cplusplus
void InitAlphaList(void);
int MoveSubItemsRight(int *ids, NUVEC *positions, int count);
int MoveSubItemsLeft(int *ids, NUVEC *positions, int count);
void DrawItem(NUHSPECIAL *special, NUVEC *position, float scale_value, float unused, float y_push, u16 x_rotation, u16 y_rotation,
              u16 z_rotation);
extern "C" {
#endif
    int ItemMenu(void *menu);
    void DrawShopPanel(void);
    void GetShopCamLookPos(NUVEC *position);
#ifdef __cplusplus
}
#endif

#endif
