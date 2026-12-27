// from saga-pc src/legogame/shop.cpp
#include "nu2api/nucore/nutypes.h"

extern int SHOPACTIVE;
extern void (*ShopDrawPanelFn)(void);

void DrawShopPanel(void) {
    if (SHOPACTIVE != 0 && ShopDrawPanelFn != NULL) {
        ShopDrawPanelFn();
    }
}
