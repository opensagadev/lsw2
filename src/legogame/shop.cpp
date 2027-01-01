// from saga-pc src/legogame/shop.cpp
extern "C" {
#include <stdio.h>
#include <string.h>
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nu3d/nuspline.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/nutypes.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"
}
#include "legoapi/areas.h"
#include "legoapi/characters.h"
#include "legoapi/cheats.h"
#include "legoapi/cutscenes.h"
#include "legoapi/levels.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legogame/collection.h"
#include "legogame/gamecam.h"
#include "legogame/hint.h"
#include "legogame/hub.h"
#include "legogame/missions.h"
#include "legogame/panel.h"
#include "legogame/shop.h"
#include "nu2api/numath/vumtx.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* The shelves, in the order that they stand in the shop. */
#define SHELF_HINTS 0
#define SHELF_CHARACTERS 1
#define SHELF_EXTRAS 2
#define SHELF_CODES 3
#define SHELF_GOLDBRICKS 4
#define SHELF_CUTSCENES 5

#define SHOPEXTRAS 25
#define SHOPCODES 128

extern "C" {
    extern NUGSCN *g_unk0066a3c4;
    extern unsigned char Old_Game;
    extern GAMESAVE TempGame;
    extern CUTSCENEPLAYERCLIP g_unk00643860[];
    extern int g_unk03713070;
    extern float MAPEPISODETITLEY;
    extern float g_unk0064c9d4;
    extern int g_unk0066a890;
}

static float scale2;
static char ShopMoveItems;
static float ShopSubInitA;
static float ShopSubInitB;
static nugspline_s *splshelf;
static float pickedbing;
static float SubBigCharPush;
static int ShopEaseSubIn;
static float ShopInOutScale;
static float ShopScaleOverride[7];
static float ShopHintDrawWait;
static nugspline_s *splcodes;
static float codemenuscale[6];
static float scale4;
static float toppush[6];
static void (*ShopOldDrawFn)(void);
static void (*drawptr)(void);
static float ShopOldPickedPush;
static float scalenorm;
static void (*ShopDrawParent[3])(void);
static int ShopOldMenuLevel;
static float ShopCodeRepeatTimer;
static float TopBigPush[6];
static float codeshelfscale[6];
static float topscale[6];
static float TopShelfPush[6];
static float ShopOldPickedScale;
static float codebigscale[6];
static float TopBigScale[6];
static char *ShopCheatName;
static float TopShelfScale[6];
static int (*ShopOldMenuFn)(MENU *menu);
static int (*menuptr)(MENU *menu);
static float SubNormCharPush;
static int ShopScrollKeyHit;
static int (*ShopOldMenuParent[3])(MENU *menu);
static nugspline_s *splcharshelf;
static void (*ShopDrawPanelFn)(void);
static int ShopCodeMoveSfxLock;
static float ShopSlideTimer;
static int ShopOldDrawLevel;
static int ShopMenuLevel;
static void (*ShopOldDrawParent[3])(void);
static int ShopDrawLevel;
static float scalepicked;
static int (*ShopMenuParent[3])(MENU *menu);
static float scale3;
static float subpush[3];
static void (*ShopOldDrawPanelFn)(void);
static int g_unk0066b8b8; /* set when the code gave nothing new */
static float ShopPurchasePulse;
static int ShopLastItem;
static int ShopExit;
static float ShopCheatTimer;
static int ShopSubMoveSfxLock;
static int ShopItemChanged;
static int ShopSubMenu;
static int ShopMoveSfxLock;
int ShopCodeValid;
static int ShopCodeItemChanged;
static float g_unk0066b8ec; /* until the text of the code goes on or off */
static char g_unk0066b8f0;  /* whether it is on */
static float ShopCharTopOffset;

i16 ShopHintIds[24] = {-1};
static int SHOPGOLDBRICKS = 8;
static int SHOPCUTCOUNT = 64;
static float ShopPurchasePulseDuration = 0.35f;
static float ShopCodePulseScale = 0.5f;
static float ShopNativeScale[6] = {0.9f, 0.9f, 0.28f, 0.95f, 0.8f, 0.9f};
static float ShopNativeBigFactor[6] = {1.6f, 1.6f, 1.6f, 1.65f, 1.6875f, 1.6f};
static float ShopNativePush[6] = {0.045f, 0.045f, 0.045f, 0.05f, 0.015f, 0.045f};
static float ShopNativeSubInitA = 0.045f;
static float ShopNativeSubInitB = 0.075f;
static float ShopNativeSubNormCharPush = 0.02f;
static float ShopCodeExitPush = 0.05f;
static float g_unk0064f454 = 3.5f; /* how long the name of a code shows */
static char ShopCodeCharacters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
static char ShopUserCode[6] = {'A', 'A', 'A', 'A', 'A', 'A'};
/* Nothing in the game reads it. */
float g_unk0064f488 = 0.25f;
static float ShopCodeRepeatInterval = 0.125f;
static float g_unk0064f490 = 0.175f;
static float ShopTopHintOffset = -0.006f;
static float ShopTopExtraOffset = 0.005f;
static float ShopTopCodeOffset = -0.005f;
static float ShopTopBrickOffset = -0.0325f;
static float ShopCodeArrowBing = 0.5f;
static float ShopCodeArrowAmplitude = 0.5f;
static float ShopCharacterPeriod = 1.75f;
static int ShopBrickRotationDegrees = 315;

int subpicked;
SHOPITEM HintItems[64];
NUHSPECIAL arrow3;
NUHSPECIAL infoblank;
int ShopMenu;
int SHOPEXTRACOUNT;
NUHSPECIAL atoz0to9icon[36];
float ShopNameAlpha;
NUVEC HintCurPos[7];
NUVEC CutCurPos[7];
int CharShelfIds[7];
NUVEC CharCurPos[7];
int CutShelfIds[7];
NUHSPECIAL cutblank;
int ShopCodeCharacter;
int ExtraShelfIds[7];
NUVEC ExtraCurPos[7];
nugspline_s *shopcamspline;
NUVEC *shopcamlookat;
SHOPITEM TopShelf[6];
NUHSPECIAL cutfilm_unlocked;
NUHSPECIAL iconback;
NUHSPECIAL extrasils[SHOPEXTRAS];
NUHSPECIAL arrow2;
NUVEC BrickCurPos[7];
NUHSPECIAL cutfilm_locked;
NUHSPECIAL codeblank;
char ShopColumn;
NUHSPECIAL question;
char charcheatix;
SHOPITEM BrickItems[8];
float ShopLockedScale;
int ShopEntered;
SHOPITEM CutItems[64];
int BrickShelfIds[7];
int oldpicked;
NUVEC *shopcampos;
SHOPITEM ExtraItems[32];
char extracheatix;
int shop_from_cutsceneplayer;
int HintShelfIds[7];
int SHOPCHARCOUNT;
NUHSPECIAL toolblank;
NUVEC CodePos[6];
int SHOPHINTCOUNT;
NUVEC ShelfPos[6];
SHOPITEM CharItems[64];
NUHSPECIAL arrow4;
int picked;
NUHSPECIAL arrow1;
unsigned int codelist[SHOPCODES];
NUVEC SubShelfPos[7];

void LoadShelfSplines(void) {
    int i;
    int shelf_count;
    int character_count;
    int code_count;

    splshelf = NuSplineFind(WORLD->current_gscn, "shelf_top1");
    splcharshelf = NuSplineFind(WORLD->current_gscn, "shelf_bottom");
    splcodes = NuSplineFind(WORLD->current_gscn, "shelf_6");
    if (splshelf == NULL || splcharshelf == NULL || splcodes == NULL) {
        return;
    }
    shelf_count = splshelf->len;
    character_count = splcharshelf->len;
    code_count = splcodes->len;
    memset(SubShelfPos, 0, sizeof(SubShelfPos));
    memset(ShelfPos, 0, sizeof(ShelfPos));
    memset(CodePos, 0, sizeof(CodePos));
    for (i = 0; i < shelf_count; ++i) {
        ShelfPos[i] = ((NUVEC *)splshelf->pts)[i];
    }
    for (i = 0; i < character_count; ++i) {
        SubShelfPos[i] = ((NUVEC *)splcharshelf->pts)[i];
    }
    for (i = 0; i < code_count; ++i) {
        CodePos[i] = ((NUVEC *)splcodes->pts)[i];
    }
}

void InitExtraList(void) {
    char name[32];
    unsigned int bits = 32;
    int i;

    for (i = 0; i < SHOPEXTRAS; ++i) {
        NuStrCpy(ExtraItems[i].name, TTab[ExtrasCheats[i].text_id]);
        NuStrCpy(ExtraItems[i].special_name, ExtrasCheats[i].name);
        NuSpecialFind(WORLD->current_gscn, &ExtraItems[i].special, ExtraItems[i].special_name, 1);
        ExtraItems[i].item_id = i;
        ExtraItems[i].type = SHOPITEM_EXTRA;
        ExtraItems[i].unlocked = 0;
        if (Game.extra_unlocked_bits[i / bits] & ((u64)1 << (i % bits))) {
            ExtraItems[i].unlocked = 1;
            Game.extra_purchased_bits |= 1 << i;
        }
        ExtraItems[i].price = ExtrasCheats[i].price;
    }
    SHOPEXTRACOUNT = SHOPEXTRAS;
    for (i = 0; i < SHOPEXTRACOUNT; ++i) {
        NuStrCpy(name, ExtraItems[i].special_name);
        NuStrCat(name, "b");
        NuSpecialFind(WORLD->current_gscn, &extrasils[i], name, 1);
    }
}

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

void UpdateCharacterIDs(void) {
    COLLECT_ITEM *item;
    int count = 0;

    for (item = &MasterCollection.items[MasterCollection.count]; item->id != -1; ++item) {
        if (count >= SHOPCHARCOUNT) {
            break;
        }
        if (item->price > 0 && item->kind != 4 && item->kind != 5) {
            CharItems[count].item_id = item->id;
            ++count;
        }
    }
}

extern "C" void InitShop(WORLDINFO *world) {
    COLLECT_ITEM *item;
    HINT *hint;
    int code_count;
    int price;
    int id;
    int i;

    TopShelf[0].type = SHOPITEM_HINT;
    NuStrCpy(TopShelf[0].name, "Hint");
    NuStrCpy(TopShelf[0].special_name, "info");
    NuSpecialFind(g_unk0066a3c4, &TopShelf[0].special, "info", 1);
    TopShelf[1].type = SHOPITEM_CHARACTER;
    TopShelf[1].name[0] = 0;
    TopShelf[1].special_name[0] = 0;
    memset(&TopShelf[1].special, 0, sizeof(TopShelf[1].special));
    TopShelf[2].type = SHOPITEM_EXTRA;
    NuStrCpy(TopShelf[2].name, "Extra");
    NuStrCpy(TopShelf[2].special_name, "tool_box");
    NuSpecialFind(WORLD->current_gscn, &TopShelf[2].special, "tool_box", 1);
    TopShelf[3].type = SHOPITEM_CODE;
    NuStrCpy(TopShelf[3].name, "Code");
    NuStrCpy(TopShelf[3].special_name, "shop_question");
    NuSpecialFind(WORLD->current_gscn, &TopShelf[3].special, "shop_question", 1);
    TopShelf[4].type = SHOPITEM_GOLDBRICK;
    NuStrCpy(TopShelf[4].name, "Gold Bricks");
    NuStrCpy(TopShelf[4].special_name, "gold_brick");
    NuSpecialFind(g_unk0066a3c4, &TopShelf[4].special, "gold_brick", 1);
    TopShelf[5].type = SHOPITEM_CUTSCENE;
    NuStrCpy(TopShelf[5].name, "Cut Scenes");
    NuStrCpy(TopShelf[5].special_name, "FMV");
    NuSpecialFind(world->current_gscn, &TopShelf[5].special, "fmv", 1);
    charcheatix = 0;
    extracheatix = 0;
    memset(codelist, 0, sizeof(codelist));
    item = &MasterCollection.items[MasterCollection.count];
    SHOPCHARCOUNT = 0;
    code_count = 0;
    for (; item->id != -1 && SHOPCHARCOUNT < 64; ++item) {
        id = item->id;
        if (item->price > 0 && item->kind != 4 && item->kind != 5) {
            CharItems[SHOPCHARCOUNT].type = SHOPITEM_CHARACTER;
            CharItems[SHOPCHARCOUNT].unlocked = 0;
            if (Game.character_shop_bits[SHOPCHARCOUNT / 32] & ((u64)1 << (SHOPCHARCOUNT % 32))) {
                CharItems[SHOPCHARCOUNT].unlocked = 1;
            }
            if (CDataList[id].name_id != -1) {
                NuStrCpy(CharItems[SHOPCHARCOUNT].name, TTab[CDataList[id].name_id]);
            } else {
                NuStrCpy(CharItems[SHOPCHARCOUNT].name, CDataList[id].name);
            }
            memset(&CharItems[SHOPCHARCOUNT].special, 0, sizeof(CharItems[SHOPCHARCOUNT].special));
            CharItems[SHOPCHARCOUNT].price = item->price;
            if (code_count < SHOPCODES) {
                codelist[code_count++] = item->code;
            }
            ++SHOPCHARCOUNT;
        }
    }
    UpdateCharacterIDs();
    charcheatix = code_count;
    for (i = 0; i < SHOPEXTRAS; ++i) {
        if (code_count < SHOPCODES) {
            codelist[code_count++] = ExtrasCheats[i].code;
        }
    }
    extracheatix = code_count;
    NuSpecialFind(g_unk0066a3c4, &iconback, "icon_back_neutral", 1);
    NuSpecialFind(WORLD->current_gscn, &infoblank, "info_blank", 1);
    NuSpecialFind(WORLD->current_gscn, &cutblank, "fmv_blank", 1);
    NuSpecialFind(WORLD->current_gscn, &cutfilm_unlocked, "shop_film1", 1);
    NuSpecialFind(WORLD->current_gscn, &cutfilm_locked, "shop_film1b", 1);
    NuSpecialFind(WORLD->current_gscn, &toolblank, "tool_blank", 1);
    NuSpecialFind(WORLD->current_gscn, &codeblank, "code_blank", 1);
    NuSpecialFind(g_unk0066a3c4, &question, "question_icon", 1);
    NuSpecialFind(WORLD->current_gscn, &arrow1, "shop_arrow1", 1);
    NuSpecialFind(WORLD->current_gscn, &arrow2, "shop_arrow2", 1);
    NuSpecialFind(WORLD->current_gscn, &arrow3, "shop_arrow3", 1);
    NuSpecialFind(WORLD->current_gscn, &arrow4, "shop_arrow4", 1);
    NuSpecialSetVisibility(&arrow1, 0);
    NuSpecialSetVisibility(&arrow2, 0);
    NuSpecialSetVisibility(&arrow3, 0);
    NuSpecialSetVisibility(&arrow4, 0);
    InitExtraList();
    InitAlphaList();
    for (i = 0; i < SHOPHINTCOUNT; ++i) {
        hint = FindHint(ShopHintIds[i]);
        HintItems[i].type = SHOPITEM_HINT;
        HintItems[i].item_id = i;
        price = hint ? hint->price : 0;
        HintItems[i].price = price;
        HintItems[i].unlocked = 0;
        if (Game.hint_purchased_bits[i / 32] & ((u64)1 << (i % 32))) {
            HintItems[i].unlocked = 1;
        }
        if (price == 0) {
            HintItems[i].unlocked = 1;
        }
        HintItems[i].special = atoz0to9icon[i];
    }
    shopcamspline = NuSplineFind(WORLD->current_gscn, "shop_cam");
    if (shopcamspline != NULL) {
        shopcampos = (NUVEC *)shopcamspline->pts;
        shopcamlookat = (NUVEC *)shopcamspline->pts + 1;
    } else {
        shopcampos = NULL;
        shopcamlookat = NULL;
    }
    LoadShelfSplines();
    /* The list of a shelf wraps around, with its first item in the middle. */
    for (i = 0; i < 7; ++i) {
        CharShelfIds[i] = (SHOPCHARCOUNT + i - 3) % SHOPCHARCOUNT;
        CharCurPos[i] = SubShelfPos[i];
    }
    for (i = 0; i < 7; ++i) {
        HintShelfIds[i] = (SHOPHINTCOUNT + i - 3) % SHOPHINTCOUNT;
        HintCurPos[i] = SubShelfPos[i];
    }
    for (i = 0; i < 7; ++i) {
        ExtraShelfIds[i] = (SHOPEXTRACOUNT + i - 3) % SHOPEXTRACOUNT;
        ExtraCurPos[i] = SubShelfPos[i];
    }
    SHOPGOLDBRICKS = 8;
    price = 10000;
    for (i = 0; i < SHOPGOLDBRICKS; ++i, price += 5000) {
        BrickItems[i].type = SHOPITEM_GOLDBRICK;
        BrickItems[i].item_id = i;
        BrickItems[i].price = price;
        BrickItems[i].special = TopShelf[4].special;
        BrickItems[i].unlocked = 0;
        if (Game.gold_brick_purchased_bits[i / 32] & ((u64)1 << (i % 32))) {
            BrickItems[i].unlocked = 1;
        }
    }
    for (i = 0; i < 7; ++i) {
        BrickShelfIds[i] = (SHOPGOLDBRICKS + i - 3) % SHOPGOLDBRICKS;
        BrickCurPos[i] = SubShelfPos[i];
    }
    SHOPCUTCOUNT = g_unk03713070;
    for (i = 0; i < SHOPCUTCOUNT; ++i) {
        CutItems[i].type = SHOPITEM_CUTSCENE;
        CutItems[i].item_id = i;
        CutItems[i].price = 0;
        CutItems[i].special = TopShelf[5].special;
        CutItems[i].unlocked = 0;
    }
    if (shop_from_cutsceneplayer == 0) {
        for (i = 0; i < 7; ++i) {
            CutShelfIds[i] = (SHOPCUTCOUNT + i - 3) % SHOPCUTCOUNT;
            CutCurPos[i] = SubShelfPos[i];
        }
        picked = SHELF_HINTS;
    } else {
        picked = oldpicked;
    }
    subpicked = 0;
    pickedbing = 0.4f;
    scalenorm = 1.0f;
    scalepicked = 1.4f;
    scale4 = scalenorm;
    scale3 = scalepicked;
    scale2 = scalenorm;
    TopShelfScale[0] = ShopNativeScale[0];
    TopShelfScale[1] = ShopNativeScale[2];
    TopShelfScale[2] = ShopNativeScale[1];
    TopShelfScale[3] = ShopNativeScale[3];
    TopShelfScale[4] = ShopNativeScale[4];
    TopShelfScale[5] = ShopNativeScale[5];
    topscale[0] = ShopNativeScale[0];
    topscale[1] = ShopNativeScale[2];
    topscale[2] = ShopNativeScale[1];
    topscale[3] = ShopNativeScale[3];
    topscale[4] = ShopNativeScale[4];
    topscale[5] = ShopNativeScale[5];
    TopBigScale[0] = TopShelfScale[0] * ShopNativeBigFactor[0];
    TopBigScale[1] = TopShelfScale[1] * ShopNativeBigFactor[1];
    TopBigScale[2] = TopShelfScale[2] * ShopNativeBigFactor[2];
    TopBigScale[3] = TopShelfScale[3] * ShopNativeBigFactor[3];
    TopBigScale[4] = TopShelfScale[4] * ShopNativeBigFactor[4];
    TopBigScale[5] = TopShelfScale[5] * ShopNativeBigFactor[5];
    TopShelfPush[0] = ShopNativePush[0];
    TopShelfPush[1] = ShopNativePush[1];
    TopShelfPush[2] = ShopNativePush[2];
    TopShelfPush[3] = ShopNativePush[3];
    TopShelfPush[4] = ShopNativePush[4];
    TopShelfPush[5] = ShopNativePush[5];
    TopBigPush[0] = 0.0f;
    TopBigPush[1] = 0.0f;
    TopBigPush[2] = -0.005f;
    TopBigPush[3] = 0.0f;
    TopBigPush[4] = -0.01f;
    TopBigPush[5] = 0.0f;
    for (i = 0; i < 6; ++i) {
        toppush[i] = TopBigPush[i];
    }
    ShopSubInitA = ShopNativeSubInitA;
    ShopSubInitB = ShopNativeSubInitB;
    SubBigCharPush = 0.05f;
    SubNormCharPush = 0.02f;
    subpush[0] = SubNormCharPush;
    subpush[1] = SubBigCharPush;
    subpush[2] = SubNormCharPush;
    for (i = 0; i < 6; ++i) {
        codebigscale[i] = TopShelfScale[3] * ShopNativeBigFactor[3] * 0.8f;
        codemenuscale[i] = TopShelfScale[3] * 0.8f;
        codeshelfscale[i] = TopShelfScale[3] * 0.8f;
    }
}

static int CheckCash(SHOPITEM *items, int index) {
    return Game.coins >= (unsigned int)items[index].price;
}

int BuyShopItem(SHOPITEM *items, int index, int charge) {
    unsigned int *bits = NULL;

    if (items[index].type == SHOPITEM_HINT) {
        bits = Game.hint_purchased_bits;
    } else if (items[index].type == SHOPITEM_CHARACTER) {
        bits = Game.character_shop_bits;
    } else if (items[index].type == SHOPITEM_EXTRA) {
        bits = Game.extra_unlocked_bits;
    } else if (items[index].type == SHOPITEM_GOLDBRICK) {
        bits = Game.gold_brick_purchased_bits;
    } else if (items[index].type == SHOPITEM_CUTSCENE) {
        PlaySfx("MenuSelect", NULL);
        return 1;
    }
    if (bits != NULL) {
        bits[index / 32] |= (u64)1 << (index % 32);
    }
    if (charge) {
        Game.coins -= items[index].price;
    }
    items[index].unlocked = 1;
    ShopPurchasePulse = ShopPurchasePulseDuration;
    if (charge) {
        PlaySfx("Shop_BuyCheat", &SubShelfPos[3]);
    }
    return 1;
}

int SelectShopItem(SHOPITEM *items, int index) {
    HINT *hint;
    int id;
    int i;
    int bought = 0;

    switch (items[index].type) {
        case SHOPITEM_CHARACTER:
            if (items[index].unlocked == 1) {
                return 0;
            }
            id = items[index].item_id;
            if (id < 0 || id >= CHARCOUNT) {
                return 0;
            }
            if (CollectIDUnlocked(id) == NULL) {
                PlaySfx("MenuNoEntry", NULL);
                ShopLockedScale = 1.5f;
                return 0;
            }
            if (!CheckCash(items, index)) {
                CoinTotalScale = 1.5f;
                return -1;
            }
            bought = AddToCollection(id);
            if (bought) {
                ++Game.completion_points;
            }
            break;
        case SHOPITEM_HINT:
            id = items[index].item_id;
            if (items[index].unlocked != 1 && items[index].price != 0) {
                if (!CheckCash(items, index)) {
                    CoinTotalScale = 1.5f;
                    return -1;
                }
                ++Game.completion_points;
                hint = FindHint(ShopHintIds[id]);
                if (hint != NULL) {
                    hint->flags |= 2;
                }
                bought = 1;
            }
            break;
        case SHOPITEM_EXTRA:
            id = items[index].item_id;
            if (items[index].unlocked == 1 || (Game.extra_purchased_bits & (1 << id))) {
                return 0;
            }
            if (ExtrasCheats[id].area_index != -1 && !Game.area_save[ExtrasCheats[id].area_index].red_brick_collected) {
                PlaySfx("MenuNoEntry", NULL);
                ShopLockedScale = 1.5f;
                return 0;
            }
            if (id == 0 && Old_Game) {
                PlaySfx("MenuNoEntry", NULL);
                ShopLockedScale = 1.5f;
                return 0;
            }
            if (!CheckCash(items, index)) {
                CoinTotalScale = 1.5f;
                return -1;
            }
            Game.extra_purchased_bits |= 1 << id;
            if (id != 0) {
                ++Game.completion_points;
            }
            bought = 1;
            break;
        case SHOPITEM_GOLDBRICK:
            if (items[index].unlocked == 1 || items[index].price == 0) {
                return 0;
            }
            if (index * 3600 > Game.game_time) {
                PlaySfx("MenuNoEntry", NULL);
                ShopLockedScale = 1.5f;
                return 0;
            }
            if (!CheckCash(items, index)) {
                CoinTotalScale = 1.5f;
                return -1;
            }
            ++Game.gold_bricks;
            ++Game.completion_points;
            g_unk0066a890 = 1;
            bought = 1;
            break;
        case SHOPITEM_CUTSCENE:
            if (!CanStartCutScenePlayer(&g_unk00643860[index])) {
                PlaySfx("MenuNoEntry", NULL);
                ShopLockedScale = 1.5f;
                return 0;
            }
            ShopOldMenuFn = menuptr;
            for (i = 0; i < 3; ++i) {
                ShopOldDrawParent[i] = ShopDrawParent[i];
                ShopOldMenuParent[i] = ShopMenuParent[i];
            }
            ShopOldDrawPanelFn = ShopDrawPanelFn;
            ShopOldDrawFn = drawptr;
            ShopOldMenuLevel = ShopMenuLevel;
            ShopOldDrawLevel = ShopDrawLevel;
            oldpicked = picked;
            ShopOldPickedScale = topscale[5];
            ShopOldPickedPush = toppush[5];
            menuptr = NULL;
            for (i = 0; i < 3; ++i) {
                ShopDrawParent[i] = NULL;
                ShopMenuParent[i] = NULL;
            }
            ShopMenuLevel = 0;
            ShopDrawLevel = 0;
            SHOPACTIVE = 0;
            BuyShopItem(items, index, 0);
            ShopPurchasePulse = 0.0f;
            TempGame.game_time = Game.game_time;
            if (memcmp(&TempGame, &Game, sizeof(GAMESAVE)) != 0) {
                map_forceshopsave = 1;
            }
            StartCutScenePlayer(&g_unk00643860[index]);
            break;
        default:
            return -1;
    }
    if (bought) {
        BuyShopItem(items, index, 1);
    }
    return 1;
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

void SelectSubItem(void) {
    SHOPITEM *items;
    int index;
    int result;

    switch (picked) {
        case SHELF_HINTS:
            items = HintItems;
            index = HintShelfIds[3];
            break;
        case SHELF_CHARACTERS:
            items = CharItems;
            index = CharShelfIds[3];
            break;
        case SHELF_EXTRAS:
            items = ExtraItems;
            index = ExtraShelfIds[3];
            break;
        case SHELF_GOLDBRICKS:
            items = BrickItems;
            index = BrickShelfIds[3];
            break;
        case SHELF_CUTSCENES:
            items = CutItems;
            index = CutShelfIds[3];
            break;
        default:
            return;
    }
    if (index == -1) {
        return;
    }
    result = SelectShopItem(items, index);
    if (result == -1) {
        PlaySfx("Shop_NotEnufMuny", &SubShelfPos[3]);
    } else if (result == 1) {
        ShopNameAlpha = 0.0f;
    }
}

int SubItemMenu(MENU *menu) {
    SHOPITEM *items;
    int *ids;
    int *count;
    NUVEC *positions;
    NUVEC position;
    int scrolling = 0;
    float ypush = 0.0f;
    float t;

    if (ShopHintDrawWait > 0.0f) {
        ShopHintDrawWait -= FRAMETIME;
        ShopNameAlpha = 0.0f;
    }
    if (ShopExit) {
        ShopNameAlpha = 0.0f;
    }
    if (picked == SHELF_HINTS) {
        ids = HintShelfIds;
        items = HintItems;
        positions = HintCurPos;
        count = &SHOPHINTCOUNT;
        if (ShopHintDrawWait <= 0.0f && (items[ids[3]].unlocked == 1 || items[ids[3]].price == 0)) {
            SetHint(ShopHintIds[items[ids[3]].item_id], 1);
        } else {
            CancelHint();
        }
        ypush = SubNormCharPush;
    } else if (picked == SHELF_CHARACTERS) {
        ids = CharShelfIds;
        positions = CharCurPos;
        items = CharItems;
        count = &SHOPCHARCOUNT;
        ypush = SubNormCharPush;
    } else if (picked == SHELF_EXTRAS) {
        ids = ExtraShelfIds;
        positions = ExtraCurPos;
        items = ExtraItems;
        count = &SHOPEXTRACOUNT;
        ypush = SubNormCharPush;
    } else if (picked == SHELF_GOLDBRICKS) {
        ids = BrickShelfIds;
        positions = BrickCurPos;
        items = BrickItems;
        count = &SHOPGOLDBRICKS;
        ypush = SubNormCharPush;
    } else if (picked == SHELF_CUTSCENES) {
        ids = CutShelfIds;
        positions = CutCurPos;
        items = CutItems;
        count = &SHOPCUTCOUNT;
        ypush = SubNormCharPush;
    } else {
        ids = NULL;
        items = NULL;
        positions = NULL;
        count = NULL;
    }
    if (ShopSlideTimer >= 0.0f) {
        ShopSlideTimer -= FRAMETIME;
        if (ShopSlideTimer < 0.0f) {
            ShopNameAlpha = 0.0f;
        }
    }
    if (ShopEaseSubIn) {
        t = 1.0f - ShopSlideTimer * 8.0f;
        t = 1.0f - (NU_COS_LUT_F(t * 32768.0f) + 1.0f) * 0.5f;
        if (ShopEaseSubIn == 1) {
            t = MAX(0.0f, MIN(t, 1.0f));
            ShopInOutScale = t;
        } else if (ShopEaseSubIn == -1) {
            t = MAX(0.0f, MIN(t, 1.0f));
            t *= -1.0f;
            ShopInOutScale = t + 1.0f;
        }
    }
    if (ShopMoveItems) {
        if (!ShopSubMoveSfxLock) {
            ShopSubMoveSfxLock = 1;
            PlaySfx("MenuMove", positions);
        }
        if (ShopMoveItems == 1) {
            if (MoveSubItemsLeft(ids, positions, *count) && items != NULL) {
                if (items[ids[3]].type == SHOPITEM_HINT && items[ids[3]].unlocked == 1) {
                    SelectSubItem();
                }
            }
        } else if (ShopMoveItems == 2) {
            if (MoveSubItemsRight(ids, positions, *count) && items != NULL) {
                if (items[ids[3]].type == SHOPITEM_HINT && items[ids[3]].unlocked == 1) {
                    SelectSubItem();
                }
            }
        }
    } else {
        ShopSubMoveSfxLock = 0;
    }
    if (ShopSlideTimer < 0.0f) {
        ShopEaseSubIn = 0;
        if (menu->FASTLEFT) {
            ShopScaleOverride[0] = 0.0f;
            ShopScaleOverride[6] = 1.0f;
            ShopScaleOverride[1] = 0.4f;
            ShopScaleOverride[2] = 0.8f;
            ShopScaleOverride[4] = 0.8f;
            ShopScaleOverride[5] = 0.4f;
            position = SubShelfPos[0];
            position.y += ypush;
            AddGameDebris(WORLD->game_debris_sys, qrand() / 10923 + 73, &position);
            position = SubShelfPos[6];
            position.y += ypush;
            AddGameDebris(WORLD->game_debris_sys, qrand() / 10923 + 73, &position);
            ShopMoveItems = 1;
            ShopSlideTimer = 0.125f;
            scrolling = 1;
            ShopHintDrawWait = 0.2f;
        } else if (menu->FASTRIGHT) {
            ShopScaleOverride[0] = 1.0f;
            ShopScaleOverride[6] = 0.0f;
            ShopScaleOverride[1] = 0.4f;
            ShopScaleOverride[2] = 0.8f;
            ShopScaleOverride[4] = 0.8f;
            ShopScaleOverride[5] = 0.4f;
            position = SubShelfPos[6];
            position.y += ypush;
            AddGameDebris(WORLD->game_debris_sys, qrand() / 10923 + 73, &position);
            position = SubShelfPos[0];
            position.y += ypush;
            AddGameDebris(WORLD->game_debris_sys, qrand() / 10923 + 73, &position);
            ShopMoveItems = 2;
            ShopSlideTimer = 0.125f;
            scrolling = 1;
            ShopHintDrawWait = 0.2f;
        } else if (menu->SELECT) {
            SelectSubItem();
        } else if (menu->CANCEL) {
            ShopEaseSubIn = -1;
            ShopSlideTimer = 0.125f;
            ShopExit = 1;
            PlaySfx("MenuBack", NULL);
        }
    }
    if (ShopExit && ShopSlideTimer < 0.0f) {
        ShopExit = 0;
        ShopEaseSubIn = -1;
        ShopLastItem = -1;
        ShopSlideTimer = 0.125f;
        GameCam_Blend(GameCam, 1.0f, 0.0f, 1);
        ShopNameAlpha = 0.0f;
        return 6;
    }
    ShopScrollKeyHit = scrolling;
    return 0;
}

int DoShopMenu(MENU *menu) {
    if (menuptr != NULL) {
        switch (menuptr(menu)) {
            case 5:
                return 1;
            case 6:
                menuptr = ShopMenuParent[ShopMenuLevel];
                ShopMenuParent[ShopMenuLevel] = NULL;
                --ShopMenuLevel;
                if (ShopMenuLevel < 0) {
                    ShopMenuLevel = 0;
                }
                ShopDrawPanelFn = ShopDrawParent[ShopDrawLevel];
                ShopDrawParent[ShopDrawLevel] = NULL;
                drawptr = NULL;
                --ShopDrawLevel;
                if (ShopDrawLevel < 0) {
                    ShopDrawLevel = 0;
                }
                break;
        }
    }
    return 0;
}

int CodeMenu(MENU *menu) {
    char code[7];
    unsigned int crc;
    float t;
    int index;
    int i;

    if (ShopSlideTimer >= 0.0f) {
        ShopSlideTimer -= FRAMETIME;
    }
    if (ShopCodeRepeatTimer >= 0.0f) {
        ShopCodeRepeatTimer -= FRAMETIME;
    }
    ShopCodeItemChanged = 0;
    if (ShopEaseSubIn) {
        t = 1.0f - ShopSlideTimer * 8.0f;
        t = 1.0f - (NU_COS_LUT_F(t * 32768.0f) + 1.0f) * 0.5f;
        if (ShopEaseSubIn == 1) {
            t = MAX(0.0f, MIN(t, 1.0f));
            ShopInOutScale = t;
        } else if (ShopEaseSubIn == -1) {
            t = MAX(0.0f, MIN(t, 1.0f));
            t *= -1.0f;
            ShopInOutScale = t + 1.0f;
        }
    }
    if (ShopSlideTimer <= 0.0f) {
        ShopCodeValid = 0;
        ShopEaseSubIn = 0;
        if (menu->FASTLEFT) {
            ShopLastItem = ShopColumn;
            --ShopColumn;
            if (ShopColumn < 0) {
                ShopColumn = 0;
            }
            ShopCodeValid = 0;
            if (!ShopUserCode[ShopColumn]) {
                ShopCodeCharacter = 0;
            } else {
                for (i = 0; i < 36; ++i) {
                    if (ShopUserCode[ShopColumn] == ShopCodeCharacters[i]) {
                        ShopCodeCharacter = i;
                        break;
                    }
                }
            }
            if (ShopLastItem != ShopColumn) {
                ShopSlideTimer = 0.125f;
                if (!ShopCodeMoveSfxLock) {
                    ShopCodeMoveSfxLock = 1;
                    PlaySfx("MenuMove", &CodePos[2]);
                }
            }
        } else if (menu->FASTRIGHT) {
            ShopLastItem = ShopColumn;
            ++ShopColumn;
            if (ShopColumn >= 6) {
                ShopColumn = 5;
            }
            if (!ShopUserCode[ShopColumn]) {
                ShopCodeCharacter = 0;
            } else {
                for (i = 0; i < 36; ++i) {
                    if (ShopUserCode[ShopColumn] == ShopCodeCharacters[i]) {
                        ShopCodeCharacter = i;
                        break;
                    }
                }
            }
            if (ShopLastItem != ShopColumn) {
                ShopSlideTimer = 0.125f;
                if (!ShopCodeMoveSfxLock) {
                    ShopCodeMoveSfxLock = 1;
                    PlaySfx("MenuMove", &CodePos[2]);
                }
            }
        } else if (menu->FASTDOWN) {
            if (ShopCodeRepeatTimer <= 0.0f || menu->DOWN) {
                ShopCodeRepeatTimer = ShopCodeRepeatInterval;
                --ShopCodeCharacter;
                if (ShopCodeCharacter < 0) {
                    ShopCodeCharacter = 35;
                }
                ShopCodeValid = 0;
                ShopUserCode[ShopColumn] = ShopCodeCharacters[ShopCodeCharacter];
                ShopCodeMoveSfxLock = 0;
            }
            if (!ShopCodeMoveSfxLock) {
                ShopCodeMoveSfxLock = 1;
                PlaySfx("MenuMove", &CodePos[2]);
            }
        } else if (menu->FASTUP) {
            if (ShopCodeRepeatTimer <= 0.0f || menu->UP) {
                ShopCodeRepeatTimer = ShopCodeRepeatInterval;
                ++ShopCodeCharacter;
                if (ShopCodeCharacter >= 36) {
                    ShopCodeCharacter = 0;
                }
                ShopCodeValid = 0;
                ShopUserCode[ShopColumn] = ShopCodeCharacters[ShopCodeCharacter];
                ShopCodeMoveSfxLock = 0;
            }
            if (!ShopCodeMoveSfxLock) {
                ShopCodeMoveSfxLock = 1;
                PlaySfx("MenuMove", &CodePos[2]);
            }
        }
        if (menu->SELECT) {
            ShopUserCode[ShopColumn] = ShopCodeCharacters[ShopCodeCharacter];
            memcpy(code, ShopUserCode, sizeof(ShopUserCode));
            code[6] = 0;
            crc = CRC_ProcessStringIgnoreCase(code);
            if (NuStrCmp(code, "CL4U5H") == 0) {
                Game.unknown_390 = 1;
                PlaySfx("Shop_BuyCheat", &SubShelfPos[3]);
                g_unk0066b8b8 = 0;
            } else if (NuStrCmp(code, "NBP398") == 0) {
                Game.unknown_391 = 1;
                PlaySfx("Shop_BuyCheat", &SubShelfPos[3]);
                g_unk0066b8b8 = 0;
            } else if (NuStrCmp(code, "TYH319") == 0) {
                Game.unknown_392 = 1;
                PlaySfx("Shop_BuyCheat", &SubShelfPos[3]);
                g_unk0066b8b8 = 0;
            } else {
                for (i = 0; i < SHOPCODES; ++i) {
                    if (codelist[i] && crc == codelist[i]) {
                        ShopCodeValid = 1;
                        break;
                    }
                }
                if (i >= SHOPCODES) {
                    PlaySfx("Shop_NotEnufMuny", &SubShelfPos[3]);
                    ShopCheatName = NULL;
                    goto done;
                } else if (i < charcheatix) {
                    if (!(Game.character_unlocked_bits[CharItems[i].item_id / 32] & (1 << (CharItems[i].item_id & 31)))) {
                        Game.character_unlocked_bits[CharItems[i].item_id / 32] |= 1 << (CharItems[i].item_id & 31);
                        PlaySfx("Shop_BuyCheat", &SubShelfPos[3]);
                        g_unk0066b8b8 = 0;
                    } else {
                        PlaySfx("Shop_NotEnufMuny", &SubShelfPos[3]);
                        g_unk0066b8b8 = 1;
                    }
                    ShopCheatName = CharItems[i].name;
                } else if (i < extracheatix) {
                    if (!(Game.extra_purchased_bits & (1 << (i - extracheatix + SHOPEXTRAS)))) {
                        int area;
                        index = i - extracheatix + SHOPEXTRAS;

                        Game.extra_purchased_bits |= 1 << index;
                        ExtraItems[index].unlocked = 1;
                        Game.extra_unlocked_bits[index / 32] |= (u64)1 << (index % 32);
                        for (area = 0; area < AREA_COUNT; ++area) {
                            if (AData[area].cheat_index == index) {
                                Game.area_save[area].red_brick_collected = 1;
                                break;
                            }
                        }
                        PlaySfx("Shop_BuyCheat", &SubShelfPos[3]);
                        g_unk0066b8b8 = 0;
                    } else {
                        PlaySfx("Shop_NotEnufMuny", &SubShelfPos[3]);
                        g_unk0066b8b8 = 1;
                    }
                    ShopCheatName = ExtraItems[i - extracheatix + SHOPEXTRAS].name;
                }
            }
            ShopPurchasePulse = ShopPurchasePulseDuration;
            ShopCheatTimer = g_unk0064f454;
        done:;
        } else if (menu->CANCEL) {
            ShopCodeValid = 0;
            ShopCodeCharacter = 0;
            ShopEaseSubIn = -1;
            ShopSlideTimer = 0.125f;
            ShopExit = 1;
            PlaySfx("MenuBack", NULL);
        }
    } else {
        ShopCodeMoveSfxLock = 0;
    }
    if (ShopSlideTimer >= 0.0f) {
        t = 1.0f - ShopSlideTimer * 8.0f;
        t = 1.0f - (NU_COS_LUT_F(t * 32768.0f) + 1.0f) * 0.5f;
        if (ShopLastItem != -1) {
            if (ShopEaseSubIn == 1) {
                t = MAX(0.0f, MIN(t, 1.0f));
                codeshelfscale[ShopLastItem] = codemenuscale[ShopLastItem] + (codebigscale[ShopLastItem] - codemenuscale[ShopLastItem]) * t;
                t = MAX(0.0f, MIN(t, 1.0f));
                subpush[2] = SubNormCharPush + (SubBigCharPush - SubNormCharPush) * t;
            } else if (ShopEaseSubIn == -1) {
                t = MAX(0.0f, MIN(t, 1.0f));
                codeshelfscale[ShopLastItem] = codebigscale[ShopLastItem] + (codemenuscale[ShopLastItem] - codebigscale[ShopLastItem]) * t;
                t = MAX(0.0f, MIN(t, 1.0f));
                subpush[2] = SubBigCharPush + (SubNormCharPush - SubBigCharPush) * t;
            } else {
                t = MAX(0.0f, MIN(t, 1.0f));
                codeshelfscale[ShopLastItem] = codebigscale[ShopLastItem] + (codemenuscale[ShopLastItem] - codebigscale[ShopLastItem]) * t;
                t = MAX(0.0f, MIN(t, 1.0f));
                subpush[2] = SubBigCharPush + (SubNormCharPush - SubBigCharPush) * t;
            }
        }
        if (ShopColumn != -1) {
            if (ShopEaseSubIn == 1) {
                t = MAX(0.0f, MIN(t, 1.0f));
                codeshelfscale[ShopColumn] = codemenuscale[ShopColumn] + (codebigscale[ShopColumn] - codemenuscale[ShopColumn]) * t;
                t = MAX(0.0f, MIN(t, 1.0f));
                subpush[1] = SubNormCharPush + (SubBigCharPush - SubNormCharPush) * t;
            } else if (ShopEaseSubIn == -1) {
                t = MAX(0.0f, MIN(t, 1.0f));
                codeshelfscale[ShopColumn] = codebigscale[ShopColumn] + (codemenuscale[ShopColumn] - codebigscale[ShopColumn]) * t;
                t = MAX(0.0f, MIN(t, 1.0f));
                subpush[1] = SubBigCharPush + (SubNormCharPush - SubBigCharPush) * t;
            } else {
                t = MAX(0.0f, MIN(t, 1.0f));
                codeshelfscale[ShopColumn] = codemenuscale[ShopColumn] + (codebigscale[ShopColumn] - codemenuscale[ShopColumn]) * t;
                t = MAX(0.0f, MIN(t, 1.0f));
                subpush[1] = SubNormCharPush + (SubBigCharPush - SubNormCharPush) * t;
            }
        }
    } else {
        ShopLastItem = -1;
    }
    if (ShopExit && ShopSlideTimer < 0.0f) {
        ShopExit = 0;
        ShopEaseSubIn = -1;
        ShopLastItem = -1;
        subpush[1] = ShopCodeExitPush;
        ShopSlideTimer = 0.125f;
        ShopNameAlpha = 0.0f;
        GameCam_Blend(GameCam, 1.0f, 0.0f, 1);
        return 6;
    }
    return 7;
}

void DrawCodeMenu(void) {
    char text[256];

    sprintf(text, "%s!", ShopCheatName);
    if (ShopCheatTimer > 0.0f && ShopCheatName != NULL) {
        if (ShopCheatTimer == g_unk0064f454) {
            g_unk0066b8f0 = 0;
            g_unk0066b8ec = g_unk0064f490;
        }
        if (g_unk0066b8ec <= 0.0f) {
            g_unk0066b8f0 = !g_unk0066b8f0;
            g_unk0066b8ec = g_unk0064f490;
        }
        if (g_unk0066b8f0) {
            SmartTextEx((unsigned char *)text, 0.0f, -0.5f, 1.0f, 0.75f, 0.75f, 0.75f, 0, 255, 255, 255, 1.0f, 1, NULL, 0, 128);
            if (g_unk0066b8b8) {
                SmartTextEx((unsigned char *)"Cheat Unlocked!", 0.0f, -0.7f, 1.0f, 0.75f, 0.75f, 0.75f, 0, 0, 255, 0, 1.0f, 1, NULL, 0,
                            128);
            }
        }
        ShopCheatTimer -= FRAMETIME;
        g_unk0066b8ec -= FRAMETIME;
    } else {
        g_unk0066b8b8 = 0;
    }
}

static void Shop_DrawCharacter(SHOPITEM *item, NUVEC *position, float scale_value, float y_push, u16 x_rotation, u16 y_rotation,
                               u16 z_rotation) {
    if (NuSpecialExistsFn(&iconback)) {
        NUVEC scale;
        NUMTX matrix;
        float alpha;
        int unavailable;
        int top_shelf;
        int icon;
        int id;

        if (item == &TopShelf[1]) {
            item = CharItems - (int)(NuFmod(GameTimer.time_elapsed, SHOPCHARCOUNT * 0.2f) * -5.0f);
            top_shelf = 1;
        } else {
            top_shelf = 0;
        }
        id = item->item_id;
        if (item->unlocked != 1) {
            x_rotation = y_rotation = z_rotation = 0;
        }
        unavailable = 1;
        if (CollectIDUnlocked(id) && item->unlocked == 1) {
            unavailable = 0;
        }
        alpha = CollectIDUnlocked(id) ? 1.0f : 0.5f;
        scale.x = scale.y = scale.z = scale_value;
        NuMtxSetScale(&matrix, &scale);
        VuMtxRotateX(&matrix, x_rotation);
        VuMtxRotateY(&matrix, y_rotation);
        VuMtxRotateZ(&matrix, z_rotation);
        NuMtxTranslate(&matrix, position);
        matrix._31 += y_push;
        NuSpecialDrawAtAlpha(&iconback, &matrix, top_shelf ? 1.0f : alpha);
        icon = CDataList[id].icon_model;
        if (unavailable) {
            ++icon;
        }
        if (WORLD->level_objects[icon].active) {
            NuSpecialDrawAtAlpha(&WORLD->level_objects[icon].special, &matrix, alpha);
        }
    }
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

static void DrawShelfItemWithScale(SHOPITEM *item, NUVEC *position, float scale_value, float alpha, int opaque, float y_push,
                                   u16 x_rotation, u16 y_rotation, u16 z_rotation) {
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

static void Shop_DrawGoldBrick(SHOPITEM *item, NUVEC *position, float scale_value, float y_push, u16 x_rotation, u16 y_rotation,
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

void DrawTopShelf(int unused) {
    DrawShelfItemWithScale(&TopShelf[0], &ShelfPos[0], topscale[0], 1.0f, 1, toppush[0] + ShopTopHintOffset, 0, 0, 0);
    Shop_DrawCharacter(&TopShelf[1], &ShelfPos[1], topscale[1], toppush[1] + ShopCharTopOffset, 0, 0, 0);
    DrawShelfItemWithScale(&TopShelf[2], &ShelfPos[2], topscale[2], 1.0f, 1, toppush[2] + ShopTopExtraOffset, 0, 0, 0);
    DrawItem(&codeblank, &ShelfPos[3], topscale[3], 1.0f, toppush[3] + ShopTopCodeOffset, 0, 0, 0);
    DrawShelfItemWithScale(&TopShelf[3], &ShelfPos[3], topscale[3], 1.0f, 0, toppush[3] + ShopTopCodeOffset, 0, 0, 0);
    Shop_DrawGoldBrick(&TopShelf[4], &ShelfPos[4], topscale[4], toppush[4] + ShopTopBrickOffset, 0, 0x2000, 0);
    DrawShelfItemWithScale(&TopShelf[5], &ShelfPos[5], topscale[5], 1.0f, 1, toppush[5], 0, 0, 0);
}

void DrawCodeMenu3D(void) {
    int letters[6];
    float bing = 0.0f;
    float scale;
    float push;
    int i;

    for (i = 0; i < 6; ++i) {
        if (ShopUserCode[i] <= 'Z' && ShopUserCode[i] >= 'A') {
            letters[i] = ShopUserCode[i] - 'A';
        } else if (ShopUserCode[i] <= '9' && ShopUserCode[i] >= '0') {
            letters[i] = ShopUserCode[i] - '0' + 26;
        }
    }
    if (ShopPurchasePulse > 0.0f) {
        bing = (1.0f - ShopPurchasePulse / ShopPurchasePulseDuration) * 0.5f;
        ShopPurchasePulse -= FRAMETIME;
    } else {
        ShopPurchasePulse = 0.0f;
    }
    for (i = 0; i < 6; ++i) {
        if (i == ShopColumn) {
            scale = ShopInOutScale * codeshelfscale[i] * ShopNativeScale[3] + ShopCodePulseScale * bing;
            push = subpush[1];
        } else if (i == ShopLastItem) {
            scale = ShopInOutScale * codeshelfscale[i] * ShopNativeScale[3] + ShopCodePulseScale * bing;
            push = subpush[2];
        } else {
            if (ShopCodeValid) {
                scale = ShopInOutScale * codeshelfscale[i] * ShopNativeScale[3] + ShopCodePulseScale * bing;
            } else {
                scale = ShopInOutScale * codeshelfscale[i] * ShopNativeScale[3];
            }
            push = SubNormCharPush;
        }
        DrawItem(&codeblank, &CodePos[i], scale, 1.0f, push, 0, 0, 0);
        DrawItem(&atoz0to9icon[letters[i]], &CodePos[i], scale, 1.0f, push, 0, 0, 0);
    }
    ShopCodeArrowBing = ShopCodeArrowAmplitude * NU_SIN_LUT_F(ShopInOutScale * 32768.0f);
}

void DrawSubItems(void) {
    float bing = 0.0f;
    float bing_scale;
    SHOPITEM *items = NULL;
    int *ids = NULL;
    float item_scale = 0.0f;
    float normal_push = 0.0f;
    float turn;
    NUVEC *positions = NULL;
    float scale;
    float ypush;
    NUHSPECIAL *blank;
    NUHSPECIAL *film;
    u16 rotation;
    int slot;
    int owned;
    int id;

    if (ShopPurchasePulse > 0.0f) {
        bing = ShopPurchasePulse / ShopPurchasePulseDuration;
        ShopPurchasePulse -= FRAMETIME;
    } else {
        ShopPurchasePulse = 0.0f;
    }
    bing_scale = 1.0f - (NU_COS_LUT_F(ShopPurchasePulse * 32768.0f) + 1.0f) * 0.5f;
    switch (picked) {
        case SHELF_HINTS:
            items = HintItems;
            ids = HintShelfIds;
            positions = HintCurPos;
            item_scale = ShopNativeScale[0];
            normal_push = SubNormCharPush;
            break;
        case SHELF_CHARACTERS:
            items = CharItems;
            ids = CharShelfIds;
            positions = CharCurPos;
            item_scale = ShopNativeScale[2];
            normal_push = SubNormCharPush;
            break;
        case SHELF_EXTRAS:
            items = ExtraItems;
            ids = ExtraShelfIds;
            positions = ExtraCurPos;
            item_scale = ShopNativeScale[1];
            normal_push = SubNormCharPush;
            break;
        case SHELF_GOLDBRICKS:
            items = BrickItems;
            ids = BrickShelfIds;
            positions = BrickCurPos;
            item_scale = ShopNativeScale[4];
            normal_push = SubNormCharPush;
            break;
        case SHELF_CUTSCENES:
            items = CutItems;
            ids = CutShelfIds;
            positions = CutCurPos;
            item_scale = ShopNativeScale[5];
            normal_push = SubNormCharPush;
            break;
    }
    for (slot = 0; slot < 7; ++slot) {
        if ((ShopMoveItems == 1 && slot == 6) || (ShopMoveItems == 2 && slot == 0)) {
            continue;
        }
        rotation = 0;
        if (slot == 0) {
            scale = item_scale * ShopInOutScale;
            scale *= ShopScaleOverride[0];
            ypush = normal_push * ShopScaleOverride[0];
        } else if (slot == 6) {
            scale = item_scale * ShopInOutScale;
            scale *= ShopScaleOverride[6];
            ypush = normal_push * ShopScaleOverride[6];
        } else if (ShopMoveItems == 1 && slot == 5) {
            scale = item_scale * ShopInOutScale;
            scale *= ShopScaleOverride[6];
            ypush = normal_push * ShopScaleOverride[6];
        } else if (ShopMoveItems == 2 && slot == 1) {
            scale = item_scale * ShopInOutScale;
            scale *= ShopScaleOverride[0];
            ypush = normal_push * ShopScaleOverride[0];
        } else if (slot == 2) {
            scale = item_scale * scale4;
            scale *= ShopInOutScale;
            ypush = subpush[0];
        } else if (slot == 3) {
            if (ShopPurchasePulse >= 0.0f) {
                turn = -bing;
                rotation = turn * 65536.0f;
            }
            scale = item_scale * scale3;
            scale = scale * ShopInOutScale + ShopCodePulseScale * bing_scale;
            ypush = subpush[1];
        } else if (slot == 4) {
            scale = item_scale * scale2;
            scale *= ShopInOutScale;
            ypush = subpush[2];
        } else {
            scale = item_scale * ShopInOutScale;
            ypush = normal_push;
        }
        switch (picked) {
            case SHELF_HINTS:
                if (items[ids[slot]].unlocked == 1) {
                    if (ShopPurchasePulse > 0.0f) {
                        if (slot == 3) {
                            turn = NuFmod(GameTimer.time_elapsed, 4.0f) * 0.25f;
                            rotation += turn * 65536.0f;
                        } else {
                            turn = NuFmod(GameTimer.time_elapsed, 4.0f) * 0.25f;
                            rotation = turn * 65536.0f;
                        }
                    } else {
                        turn = NuFmod(GameTimer.time_elapsed, 4.0f) * 0.25f;
                        rotation = turn * 65536.0f;
                    }
                }
                if (items[ids[slot]].unlocked == 1) {
                    DrawItem(&TopShelf[0].special, &positions[slot], scale, 1.0f, ypush, 0, rotation, 0);
                } else {
                    DrawItem(&infoblank, &positions[slot], scale, 1.0f, ypush, 0, rotation, 0);
                    DrawItem(&TopShelf[3].special, &positions[slot], scale, 1.0f, ypush, 0, rotation, 0);
                }
                break;
            case SHELF_CHARACTERS:
                rotation = NU_COS_LUT_F(NuFmod(GameTimer.time_elapsed, ShopCharacterPeriod) / ShopCharacterPeriod * 65536.0f) * 4369.0f;
                Shop_DrawCharacter(&items[ids[slot]], &positions[slot], scale, ypush, 0, rotation, 0);
                break;
            case SHELF_EXTRAS:
                if (items[ids[slot]].unlocked == 1) {
                    if (ShopPurchasePulse > 0.0f) {
                        if (slot == 3) {
                            turn = NuFmod(GameTimer.time_elapsed, 4.0f) * 0.25f;
                            rotation += turn * 65536.0f;
                        } else {
                            turn = NuFmod(GameTimer.time_elapsed, 4.0f) * 0.25f;
                            rotation = turn * 65536.0f;
                        }
                    } else {
                        turn = NuFmod(GameTimer.time_elapsed, 4.0f) * 0.25f;
                        rotation = turn * 65536.0f;
                    }
                    DrawItem(&toolblank, &positions[slot], scale, 1.0f, ypush, 0, rotation, 0);
                    DrawShelfItemWithScale(&items[ids[slot]], &positions[slot], scale, 1.0f, 1, ypush, 0, rotation, 0);
                } else {
                    DrawItem(&toolblank, &positions[slot], scale, 1.0f, ypush, 0, rotation, 0);
                    id = items[ids[slot]].item_id;
                    owned = (Game.extra_purchased_bits & (1 << id)) || id < 7 || ExtrasCheats[id].area_index == -1 ||
                            Game.area_save[ExtrasCheats[id].area_index].red_brick_collected;
                    if (owned) {
                        DrawShelfItemWithScale(&items[ids[slot]], &positions[slot], scale, 1.0f, 1, ypush, 0, rotation, 0);
                    } else if (NuSpecialExistsFn(&extrasils[ids[slot]])) {
                        DrawItem(&extrasils[ids[slot]], &positions[slot], scale, 1.0f, ypush, 0, rotation, 0);
                    }
                }
                break;
            case SHELF_GOLDBRICKS:
                if (items[ids[slot]].unlocked == 1) {
                    if (ShopPurchasePulse > 0.0f) {
                        if (slot == 3) {
                            turn = NuFmod(GameTimer.time_elapsed, 4.0f) * 0.25f;
                            rotation += turn * 65536.0f;
                        } else {
                            turn = NuFmod(GameTimer.time_elapsed, 4.0f) * 0.25f;
                            rotation = turn * 65536.0f;
                        }
                    } else {
                        turn = NuFmod(GameTimer.time_elapsed, 4.0f) * 0.25f;
                        rotation = turn * 65536.0f;
                    }
                    rotation += (u16)(items[ids[slot]].item_id * 0x2000) + (ShopBrickRotationDegrees << 16) / 360;
                }
                Shop_DrawGoldBrick(&items[ids[slot]], &positions[slot], scale, ypush, 0, rotation, 0);
                break;
            case SHELF_CUTSCENES:
                id = items[ids[slot]].item_id;
                if (CanStartCutScenePlayer(&g_unk00643860[id])) {
                    turn = NuFmod(GameTimer.time_elapsed, 4.0f) * 0.25f;
                    rotation = turn * 65536.0f + id * 0x1555;
                    blank = &toolblank;
                    film = &cutfilm_unlocked;
                } else {
                    blank = &cutblank;
                    film = &cutfilm_locked;
                }
                DrawItem(blank, &positions[slot], scale, 1.0f, ypush, 0, rotation, 0);
                DrawItem(film, &positions[slot], scale, 1.0f, ypush, 0, rotation, 0);
                break;
        }
    }
}

void DrawItemMenu2D(void) {
    int text_id;

    if (ShopNameAlpha > 0.0f) {
        if (picked == SHELF_HINTS) {
            text_id = 660;
        } else if (picked == SHELF_CHARACTERS) {
            text_id = 59;
        } else if (picked == SHELF_EXTRAS) {
            text_id = 662;
        } else if (picked == SHELF_GOLDBRICKS) {
            text_id = 332;
        } else if (picked == SHELF_CUTSCENES) {
            text_id = 346;
        } else {
            text_id = 661;
        }
        SmartTextEx((unsigned char *)TTab[text_id], 0.0f, (MAPEPISODETITLEY + g_unk0064c9d4) * 0.5f, 1.0f, 0.8f, 0.8f, 0.8f, 0, 255, 255,
                    255, 1.7f, 1, NULL, 0, ShopNameAlpha * 128.0f);
    }
}

void DrawSubItemMenu2D(void) {
    char text[256];
    SHOPITEM *items;
    int *ids;
    char *name;
    int buyable = 0;
    int show_name = 0;
    int id;
    int available;
    int price;
    float scale;
    float y;

    if (picked == SHELF_HINTS) {
        items = HintItems;
        ids = HintShelfIds;
    } else if (picked == SHELF_CHARACTERS) {
        items = CharItems;
        ids = CharShelfIds;
    } else if (picked == SHELF_EXTRAS) {
        items = ExtraItems;
        ids = ExtraShelfIds;
    } else if (picked == SHELF_GOLDBRICKS) {
        items = BrickItems;
        ids = BrickShelfIds;
    } else if (picked == SHELF_CUTSCENES) {
        items = CutItems;
        ids = CutShelfIds;
    } else {
        return;
    }
    name = items[ids[3]].name;
    if (items[ids[3]].type == SHOPITEM_CHARACTER) {
        if (items[ids[3]].unlocked == 1) {
            show_name = 1;
            buyable = 0;
        } else if (CollectIDUnlocked(items[ids[3]].item_id)) {
            buyable = show_name = 1;
        } else {
            scale = ShopLockedScale * 0.7f;
            SmartTextEx((unsigned char *)TTab[58], 0.0f, (MAPEPISODETITLEY + g_unk0064c9d4) * 0.5f, 1.0f, scale, scale, scale, 0, 255, 0, 0,
                        1.7f, 1, NULL, 0, ShopNameAlpha * 128.0f);
        }
    } else if (items[ids[3]].type == SHOPITEM_HINT) {
        show_name = 0;
        if (items[ids[3]].unlocked == 1) {
            buyable = 0;
        } else {
            buyable = items[ids[3]].price > 0;
        }
    } else if (items[ids[3]].type == SHOPITEM_EXTRA) {
        if (items[ids[3]].unlocked == 1) {
            show_name = 1;
            buyable = 0;
        } else {
            id = items[ids[3]].item_id;
            if (id >= 7 && ExtrasCheats[id].area_index != -1 && !Game.area_save[ExtrasCheats[id].area_index].red_brick_collected) {
                sprintf(text, "%s %i", TTab[80], id - 6);
                scale = ShopLockedScale * 0.6f;
                SmartTextEx((unsigned char *)text, 0.0f, MAPEPISODETITLEY, 1.0f, 0.6f, 0.6f, 0.6f, 0, 255, 255, 255, 1.7f, 1, NULL, 0,
                            ShopNameAlpha * 128.0f);
                SmartTextEx((unsigned char *)TTab[58], 0.0f, g_unk0064c9d4, 1.0f, scale, scale, scale, 0, 255, 0, 0, 1.7f, 1, NULL, 0,
                            ShopNameAlpha * 128.0f);
                buyable = show_name = 0;
            } else if (id == 0 && Old_Game) {
                SmartTextEx((unsigned char *)name, 0.0f, MAPEPISODETITLEY, 1.0f, 0.6f, 0.6f, 0.6f, 0, 255, 255, 255, 1.7f, 1, NULL, 0,
                            ShopNameAlpha * 128.0f);
                scale = ShopLockedScale * 0.6f;
                sprintf(text, "%s: %s", TTab[58], TTab[663]);
                SmartTextEx((unsigned char *)text, 0.0f, g_unk0064c9d4, 1.0f, scale, scale, scale, 0, 255, 0, 0, 1.7f, 1, NULL, 0,
                            ShopNameAlpha * 128.0f);
                buyable = show_name = 0;
            } else {
                buyable = show_name = 1;
            }
        }
    } else if (items[ids[3]].type == SHOPITEM_GOLDBRICK) {
        id = items[ids[3]].item_id;
        sprintf(text, "%s %i", TTab[331], id + 1);
        name = text;
        if (items[ids[3]].unlocked == 1) {
            show_name = 1;
            buyable = 0;
        } else if (id * 3600 > Game.game_time) {
            SmartTextEx((unsigned char *)text, 0.0f, MAPEPISODETITLEY, 1.0f, 0.6f, 0.6f, 0.6f, 0, 255, 255, 255, 1.7f, 1, NULL, 0,
                        ShopNameAlpha * 128.0f);
            scale = ShopLockedScale * 0.6f;
            SmartTextEx((unsigned char *)TTab[58], 0.0f, g_unk0064c9d4, 1.0f, scale, scale, scale, 0, 255, 0, 0, 1.7f, 1, NULL, 0,
                        ShopNameAlpha * 128.0f);
            buyable = show_name = 0;
        } else {
            buyable = show_name = 1;
        }
    } else if (items[ids[3]].type == SHOPITEM_CUTSCENE) {
        id = items[ids[3]].item_id;
        sprintf(text, TTab[347], id + 1);
        SmartTextEx((unsigned char *)text, 0.0f, MAPEPISODETITLEY, 1.0f, 0.6f, 0.6f, 0.6f, 0, 255, 255, 255, 1.7f, 1, NULL, 0,
                    ShopNameAlpha * 128.0f);
        available = CanStartCutScenePlayer(&g_unk00643860[id]);
        if (available) {
            if (available == 1) {
                name = TTab[AData[LDataList[g_unk00643860[id].level].area_index].name_id];
            } else {
                name = TTab[EDataList[available - 2].text_id];
            }
            SmartTextEx((unsigned char *)name, 0.0f, g_unk0064c9d4, 1.0f, 0.6f, 0.6f, 0.6f, 0, 255, 191, 0, 1.7f, 1, NULL, 0,
                        ShopNameAlpha * 128.0f);
        } else {
            scale = ShopLockedScale * 0.6f;
            SmartTextEx((unsigned char *)TTab[58], 0.0f, g_unk0064c9d4, 1.0f, scale, scale, scale, 0, 255, 0, 0, 1.7f, 1, NULL, 0,
                        ShopNameAlpha * 128.0f);
        }
        buyable = show_name = 0;
    }
    if (ShopNameAlpha > 0.0f) {
        if (show_name) {
            if (buyable) {
                y = MAPEPISODETITLEY;
                scale = 0.6f;
            } else {
                y = (MAPEPISODETITLEY + g_unk0064c9d4) * 0.5f;
                scale = 0.8f;
            }
            SmartTextEx((unsigned char *)name, 0.0f, y, 1.0f, scale, scale, scale, 0, 255, 255, 255, 1.7f, 1, NULL, 0,
                        ShopNameAlpha * 128.0f);
        }
        if (buyable) {
            switch (items[ids[3]].type) {
                case SHOPITEM_CHARACTER:
                    price = items[CharShelfIds[3]].price;
                    break;
                case SHOPITEM_HINT:
                    price = items[HintShelfIds[3]].price;
                    break;
                case SHOPITEM_EXTRA:
                    price = items[ExtraShelfIds[3]].price;
                    break;
                case SHOPITEM_GOLDBRICK:
                    price = items[BrickShelfIds[3]].price;
                    break;
                case SHOPITEM_CUTSCENE:
                    return;
                default:
                    price = items[CharShelfIds[3]].price;
                    break;
            }
            CoinTotal_Draw(price, g_unk0064c9d4, 1.2f, 0, ShopNameAlpha, 255, 191, 0);
        }
    }
}

void DrawSubItemMenu3D(void) {
    DrawSubItems();
}

extern "C" void DrawShop3D(void) {
    if (drawptr != NULL) {
        drawptr();
    }
    DrawTopShelf(picked);
}

extern "C" void DrawShopPanel(void) {
    if (SHOPACTIVE != 0 && ShopDrawPanelFn != NULL) {
        ShopDrawPanelFn();
    }
}

int Shop_CanSelect(void) {
    SHOPITEM *item;
    int id;

    /* The numbers of the kinds are not those of the shelves, but the game takes one for the other here. */
    switch (picked) {
        case SHOPITEM_HINT:
            if (HintItems[HintShelfIds[3]].unlocked != 1) {
                return 1;
            }
            break;
        case SHOPITEM_CHARACTER:
            item = &CharItems[CharShelfIds[3]];
            if (CollectIDUnlocked(item->item_id) && item->unlocked != 1) {
                return 1;
            }
            break;
        case SHOPITEM_EXTRA:
            item = &ExtraItems[ExtraShelfIds[3]];
            id = item->item_id;
            if (id < 7 || ExtrasCheats[id].area_index == -1 || Game.area_save[ExtrasCheats[id].area_index].red_brick_collected) {
                if (!(Game.extra_purchased_bits & (1 << id)) && item->unlocked != 1) {
                    return 1;
                }
            }
            break;
        case SHOPITEM_GOLDBRICK:
            if (!(BrickShelfIds[3] * 3600 > Game.game_time)) {
                return 1;
            }
            break;
        case SHOPITEM_CUTSCENE:
            id = CutShelfIds[3];
            if (CanStartCutScenePlayer(&g_unk00643860[id])) {
                return 1;
            }
            break;
    }
    return 0;
}

int ItemMenu(MENU *menu) {
    int entry_picked = picked;
    float t;
    float t2;

    if (ShopSlideTimer >= 0.0f) {
        ShopSlideTimer -= FRAMETIME;
        ShopNameAlpha = 0.0f;
    }
    if (ShopExit) {
        ShopNameAlpha = 0.0f;
    }
    ShopItemChanged = 0;
    CancelHint();
    ShopHintDrawWait = 0.2f;
    if (ShopSlideTimer < 0.0f) {
        ShopMoveSfxLock = 0;
        if (menu->LEFT && picked > 0) {
            ShopSubMenu = 0;
            ShopLastItem = picked;
            --picked;
            if (picked < 0) {
                picked = 0;
            } else {
                ShopItemChanged = 1;
            }
            ShopSlideTimer = 0.125f;
            if (!ShopMoveSfxLock) {
                ShopMoveSfxLock = 1;
                PlaySfx("MenuMove", &SubShelfPos[5]);
            }
        } else if (menu->RIGHT && picked < 5) {
            ShopSubMenu = 0;
            ShopLastItem = picked;
            ++picked;
            if (picked > 5) {
                picked = 5;
            } else {
                ShopItemChanged = 1;
            }
            ShopSlideTimer = 0.125f;
            if (!ShopMoveSfxLock) {
                ShopMoveSfxLock = 1;
                PlaySfx("MenuMove", &SubShelfPos[5]);
            }
        } else if (menu->SELECT) {
            ShopSlideTimer = 0.125f;
            ShopSubMenu = 1;
            ShopLastItem = picked;
            picked = -1;
            PlaySfx("MenuSelect", NULL);
        } else if (menu->CANCEL) {
            ShopSlideTimer = 0.125f;
            ShopExit = 1;
            ShopLastItem = picked;
            picked = -1;
            PlaySfx("MenuBack", NULL);
        }
    }
    if (picked != entry_picked) {
        ShopNameAlpha = 0.0f;
        GameCam_Blend(GameCam, 0.3f, 0.0f, 1);
    }
    if (ShopSlideTimer >= 0.0f) {
        if ((ShopLastItem != picked || ShopEntered) && !ShopSubMenu) {
            t2 = ShopSlideTimer * 8.0f;
            t = 1.0f - t2;
            t = 1.0f - (NU_COS_LUT_F(t * 32768.0f) + 1.0f) * 0.5f;
            t2 = 1.0f - (NU_COS_LUT_F(t2 * 32768.0f) + 1.0f) * 0.5f;
            if (ShopLastItem != -1) {
                t = MAX(0.0f, MIN(t, 1.0f));
                topscale[ShopLastItem] = TopBigScale[ShopLastItem] + (TopShelfScale[ShopLastItem] - TopBigScale[ShopLastItem]) * t;
                t2 = MAX(0.0f, MIN(t2, 1.0f));
                toppush[ShopLastItem] = TopBigPush[ShopLastItem] + (TopShelfPush[ShopLastItem] - TopBigPush[ShopLastItem]) * t2;
            }
            if (picked != -1 && ShopLastItem != -1) {
                t = MAX(0.0f, MIN(t, 1.0f));
                topscale[picked] = TopShelfScale[picked] + (TopBigScale[picked] - TopShelfScale[picked]) * t;
                t2 = MAX(0.0f, MIN(t2, 1.0f));
                toppush[picked] = TopShelfPush[picked] + (TopBigPush[picked] - TopShelfPush[picked]) * t2;
            }
        }
    } else {
        ShopEntered = 0;
    }
    if (ShopSubMenu && ShopSlideTimer <= 0.0f) {
        picked = ShopLastItem;
        ShopSubMenu = 0;
        ShopSlideTimer = 0.125f;
        ShopInOutScale = 0.0f;
        ShopEaseSubIn = 1;
        if (TopShelf[picked].type == SHOPITEM_CODE) {
            ++ShopMenuLevel;
            ShopMenuParent[ShopMenuLevel] = menuptr;
            ShopMenu = 11;
            ShopColumn = 0;
            ShopLastItem = -1;
            menuptr = CodeMenu;
            memset(ShopUserCode, 'A', sizeof(ShopUserCode));
            ShopCheatName = NULL;
            ++ShopDrawLevel;
            ShopDrawParent[ShopDrawLevel] = ShopDrawPanelFn;
            ShopDrawPanelFn = DrawCodeMenu;
            drawptr = DrawCodeMenu3D;
        } else {
            ++ShopMenuLevel;
            ShopMenuParent[ShopMenuLevel] = menuptr;
            menuptr = SubItemMenu;
            ++ShopDrawLevel;
            ShopDrawParent[ShopDrawLevel] = ShopDrawPanelFn;
            ShopDrawPanelFn = DrawSubItemMenu2D;
            drawptr = DrawSubItemMenu3D;
        }
        GameCam_Blend(GameCam, 1.0f, 0.0f, 1);
    }
    if (ShopExit && ShopSlideTimer < 0.0f) {
        menuptr = NULL;
        return 5;
    }
    return 7;
}

extern "C" int UpdateShop(MENU *menu) {
    int i;

    UpdateCharacterIDs();
    ShopScaleOverride[0] = 0.0f;
    ShopScaleOverride[1] = 0.4f;
    ShopScaleOverride[2] = 0.8f;
    ShopScaleOverride[4] = 0.8f;
    ShopScaleOverride[5] = 0.4f;
    ShopScaleOverride[6] = 0.0f;
    if (ShopNameAlpha < 1.0f) {
        ShopNameAlpha += FRAMETIME * 2.0f;
        if (ShopNameAlpha > 1.0f) {
            ShopNameAlpha = 1.0f;
        }
    }
    ShopLockedScale = SeekLinearF(ShopLockedScale, 1.0f, FRAMETIME * 3.0f);
    SubNormCharPush = ShopNativeSubNormCharPush;
    SubBigCharPush = ShopCodeExitPush;
    if (menuptr == NULL) {
        if (shop_from_cutsceneplayer) {
            shop_from_cutsceneplayer = 0;
            menuptr = ShopOldMenuFn;
            for (i = 0; i < 3; ++i) {
                ShopDrawParent[i] = ShopOldDrawParent[i];
                ShopMenuParent[i] = ShopOldMenuParent[i];
            }
            ShopDrawPanelFn = ShopOldDrawPanelFn;
            drawptr = ShopOldDrawFn;
            ShopMenuLevel = ShopOldMenuLevel;
            ShopDrawLevel = ShopOldDrawLevel;
            picked = oldpicked;
            topscale[5] = ShopOldPickedScale;
            toppush[5] = ShopOldPickedPush;
        } else {
            menuptr = ItemMenu;
            ShopExit = 0;
            ShopEntered = 1;
            ShopSlideTimer = 0.125f;
            picked = SHELF_HINTS;
            ShopLastItem = 0;
            ShopDrawPanelFn = DrawItemMenu2D;
            ShopMenuLevel = 0;
            ShopDrawLevel = 0;
            ShopMenuParent[0] = NULL;
            ShopDrawParent[0] = NULL;
        }
    }
    return DoShopMenu(menu) != 0;
}

extern "C" void DrawShopPrompts(void) {
    int select = -1;
    int back = -1;
    float alpha = 1.0f;

    if (menuptr == ItemMenu) {
        back = 709;
        select = 726;
    } else if (menuptr == SubItemMenu) {
        select = picked == SHELF_CUTSCENES ? 833 : 834;
        if (!Shop_CanSelect()) {
            alpha = 0.25f;
        }
        back = 727;
    } else if (menuptr == CodeMenu) {
        back = 727;
        select = 726;
    }
    if (select != -1 || back != -1) {
        DrawPlayerIconPrompts(MapPacket.active_player[0], select, alpha, -1, back, -1, MapPacket.active_player[1], select, alpha, -1, back,
                              -1);
    }
}

extern "C" void GetShopCamLookPos(NUVEC *position) {
    if (menuptr == ItemMenu && splshelf != NULL && picked != -1) {
        *position = ((NUVEC *)splshelf->pts)[picked];
    } else {
        *position = *shopcamlookat;
    }
}
