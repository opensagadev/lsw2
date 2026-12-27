// from saga-pc src/legoapi/menus/screens/shop.h
#ifndef SHOP_H
#define SHOP_H

#include "common.h"
#include "legoapi/text.h"
#include "legoapi/world.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/nuvec.h"

/* SHOPITEM.type */
#define SHOPITEM_CHARACTER 0
#define SHOPITEM_HINT 1
#define SHOPITEM_CODE 2
#define SHOPITEM_EXTRA 3
#define SHOPITEM_GOLDBRICK 4
#define SHOPITEM_CUTSCENE 5

/* Something that the shop sells, or a shelf of it. */
typedef struct shopitem_s {
    char name[0x50];         /* 0x00 */
    char special_name[0x20]; /* 0x50 */
    u16 item_id;             /* 0x70 */
    unsigned char type;      /* 0x72, SHOPITEM_ */
    char unlocked;           /* 0x73 */
    int price;               /* 0x74 */
    NUHSPECIAL special;      /* 0x78 */
} SHOPITEM;

#ifdef __cplusplus
extern SHOPITEM CharItems[64];

void LoadShelfSplines(void);
void InitExtraList(void);
void InitAlphaList(void);
void UpdateCharacterIDs(void);
int BuyShopItem(SHOPITEM *items, int index, int charge);
int SelectShopItem(SHOPITEM *items, int index);
int MoveSubItemsRight(int *ids, NUVEC *positions, int count);
int MoveSubItemsLeft(int *ids, NUVEC *positions, int count);
void SelectSubItem(void);
int SubItemMenu(MENU *menu);
int DoShopMenu(MENU *menu);
int CodeMenu(MENU *menu);
void DrawCodeMenu(void);
void DrawItem(NUHSPECIAL *special, NUVEC *position, float scale_value, float unused, float y_push, u16 x_rotation, u16 y_rotation,
              u16 z_rotation);
void DrawTopShelf(int unused);
void DrawCodeMenu3D(void);
void DrawSubItems(void);
void DrawItemMenu2D(void);
void DrawSubItemMenu2D(void);
void DrawSubItemMenu3D(void);
int Shop_CanSelect(void);
int ItemMenu(MENU *menu);
extern "C" {
#endif
    extern float ShopNameAlpha;

    void InitShop(WORLDINFO *world);
    int UpdateShop(MENU *menu);
    void DrawShop3D(void);
    void DrawShopPanel(void);
    void DrawShopPrompts(void);
    void GetShopCamLookPos(NUVEC *position);
#ifdef __cplusplus
}
#endif

#endif
