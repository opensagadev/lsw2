// from matohero src/gameapi/edtools/edui.c
#include "gameapi/edtools/edui.h"

#include <stdio.h>
#include <string.h>

#include "nu2api/nucore/numem.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/nucore/nustring.h"

/* The editor's UI: menus and their items. This part: colour conversion, the menu and item
 * list handling, and the first item renderers. */

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

static int item_width;

int ui_bgmtl;

static EDUIMENU *active_menu;

static float up_rept;

static float down_rept;

EDUIMENU *edui_messagemenu;

NUMTL *uimtls[UIMTL_CNT];

EDUIITEM *edui_last_item;

static void RGBtoHSV(float r, float g, float b, float *h, float *s, float *v) {
    float delta;
    float minv;
    float maxv;

    maxv = MAX(r, MAX(g, b));
    minv = MIN(r, MIN(g, b));
    *v = maxv;
    if (maxv != 0.0f) {
        *s = (maxv - minv) / maxv;
    } else {
        *s = 0.0f;
    }
    if (*s == 0.0f) {
        *h = 0.0f;
        return;
    }
    delta = maxv - minv;
    if (r == maxv) {
        *h = (g - b) / delta;
    } else if (g == maxv) {
        *h = (b - r) / delta + 2.0f;
    } else if (b == maxv) {
        *h = (r - g) / delta + 4.0f;
    }
    *h *= 60.0f;
    if (*h < 0.0f) {
        *h += 360.0f;
    }
}

static void HSVtoRGB(float h, float s, float v, float *r, float *g, float *b) {
    int i;
    float f;
    float p;
    float q;
    float t;

    if (s == 0.0f) {
        *r = v;
        *g = v;
        *b = v;
        return;
    }
    if (h == 360.0f) {
        h = 0.0f;
    }
    h /= 60.0f;
    i = (int)NuFloor(h);
    f = h - i;
    p = (1.0f - s) * v;
    q = (1.0f - f * s) * v;
    t = (1.0f - (1.0f - f) * s) * v;
    switch (i) {
        case 0:
            *r = v;
            *g = t;
            *b = p;
            return;
        case 1:
            *r = q;
            *g = v;
            *b = p;
            return;
        case 2:
            *r = p;
            *g = v;
            *b = t;
            return;
        case 3:
            *r = p;
            *g = q;
            *b = v;
            return;
        case 4:
            *r = t;
            *g = p;
            *b = v;
            return;
        case 5:
            *r = v;
            *g = p;
            *b = q;
            return;
    }
}

__inline EDUIITEM *eduiMenuAddItem(EDUIMENU *m, EDUIITEM *i) {
    if (m->tail) {
        m->tail->succ = i;
    } else {
        m->items = i;
    }
    i->prev = m->tail;
    i->succ = NULL;
    m->tail = i;
    m->top = m->items;
    edui_last_item = i;
    m->bot = NULL;
    return i;
}

EDUIITEM *eduiMenuAddItemLast(EDUIMENU *m, EDUIITEM *i) {
    if (m->tail) {
        m->tail->succ = i;
    } else {
        m->items = i;
    }
    i->prev = m->tail;
    i->succ = NULL;
    m->tail = i;
    m->top = m->items;
    edui_last_item = i;
    m->bot = NULL;
    return i;
}

/* Inserts an item at the head. */
EDUIITEM *eduiMenuAddItemFirst(EDUIMENU *m, EDUIITEM *i) {
    if (m->items) {
        m->items->prev = i;
    } else {
        m->tail = i;
    }
    i->prev = NULL;
    i->succ = m->items;
    m->items = i;
    m->top = i;
    edui_last_item = i;
    m->bot = NULL;
    return i;
}

/* Bubble sorts the items by text (stops at an item without one). */
void eduiMenuSortItemsByTxt(EDUIMENU *m) {
    EDUIITEM *i;
    EDUIITEM *it;
    EDUIITEM *succ;
    EDUIITEM *prev;
    int sorted;

    it = m->items;
    if (it != NULL) {
        do {
            i = it;
            sorted = 1;
            while (i->succ != NULL) {
                if (i->txt == NULL || i->succ->txt == NULL) {
                    break;
                }
                if (NuStrICmp(i->txt, i->succ->txt) > 0) {
                    if (i != m->tail) {
                        succ = i->succ;
                        prev = i->prev;
                        i->prev = succ;
                        i->succ = succ->succ;
                        if (i->succ != NULL) {
                            i->succ->prev = i;
                        } else {
                            m->tail = i;
                        }
                        if (prev != NULL) {
                            prev->succ = succ;
                        } else {
                            m->items = succ;
                        }
                        succ->prev = prev;
                        succ->succ = i;
                        m->top = m->items;
                        m->bot = NULL;
                    }
                    if (i == it) {
                        it = i->prev;
                    }
                    sorted = 0;
                } else {
                    i = i->succ;
                }
            }
        } while (!sorted);
    }
}

/* Destroys all items of a menu. */
void eduiMenuDestroyItems(EDUIMENU *m) {
    EDUIITEM *next;

    if (m != NULL) {
        while (m->items != NULL) {
            next = m->items->succ;
            m->items->Destroy(m, m->items);
            m->items = next;
        }
        m->tail = NULL;
        m->curr = NULL;
        m->top = NULL;
        m->bot = NULL;
    }
}

/* Sets the menu's width to the widest item plus border. */
void eduiMenuFitWidth(EDUIMENU *menu, int border) {
    EDUIITEM *i;
    int widest;
    int w;
    int h;
    char tmp[512];
    char tmp2[512];

    i = menu->items;
    widest = 0;
    w = 0;
    NuQFntPushCoordinateSystem(1);
    NuQFntSet(NULL);
    if (menu->title) {
        w = (int)NuQFntPrintLenU(system_qfont, menu->title) >> 4;
        if (w > widest) {
            widest = w;
        }
    }
    while (i) {
        switch (i->type) {
            case EDUI_TEXTPICK:
                h = (int)(NuQFntHeight(system_qfont) * 1.25f) >> 3;
                w = h * 10;
                break;
            case EDUI_CHECK:
            case EDUI_TOGGLE:
                if (i->txt) {
                    h = (int)(NuQFntHeight(system_qfont) * 1.25f) >> 3;
                    w = (int)NuQFntPrintLenU(system_qfont, i->txt) >> 4;
                    w += h;
                }
                break;
            case EDUI_SLIDER:
                NuStrCpy(tmp, i->txt);
                NuStrCat(tmp, ((EDUIITEM_SLIDER *)i)->fmt);
                sprintf(tmp2, tmp, 0.0);
                w = (int)NuQFntPrintLenU(system_qfont, tmp2) >> 4;
                break;
            default:
                if (i->txt) {
                    w = (int)NuQFntPrintLenU(system_qfont, i->txt) >> 4;
                }
                break;
        }
        if (w > widest) {
            widest = w;
        }
        i = i->succ;
    }
    menu->w = widest + border;
    NuQFntPopCoordinateSystem();
}

/* Chains a child menu after the last of parent's children. */
__inline int eduiMenuAttach(EDUIMENU *parent, EDUIMENU *child) {
    EDUIMENU *actual_parent;

    if (child->parent == NULL) {
        actual_parent = parent;
        while (actual_parent->child) {
            actual_parent = actual_parent->child;
        }
        child->parent = actual_parent;
        actual_parent->child = child;
        return 1;
    }
    return 0;
}

/* Unchains a menu and everything after it. */
int eduiMenuDetach(EDUIMENU *child) {
    if (child->parent) {
        if (child->child) {
            eduiMenuDetach(child->child);
        }
        child->parent->child = NULL;
        child->parent = NULL;
        return 1;
    }
    return 0;
}

/* Highlights an item: a toggle flips, otherwise it becomes the only one lit in its
 * mutual-exclusion group (when it has one). */
void eduiMenuHighlight(EDUIMENU *menu, EDUIITEM *item) {
    EDUIITEM *i;

    if (item->mxgroup) {
        for (i = menu->items; i; i = i->succ) {
            if (i == item) {
                if (i->type != EDUI_TOGGLE) {
                    i->highlight = 1;
                } else {
                    i->highlight = 1 - i->highlight;
                }
            } else if (i->mxgroup == item->mxgroup) {
                i->highlight = 0;
            }
        }
    }
}

/* A plain item: the cross button highlights it and calls its callback. */
static unsigned int eduicbProcessSel(EDUIMENU *m, EDUIITEM *item, float frametime, NUPAD *pad) {
    if (!(pad->paddata_db & 0x40)) {
        return 0;
    }
    eduiMenuHighlight(m, item);
    if (((EDUIITEM_SEL *)item)->cbOnPress) {
        ((EDUIITEM_SEL *)item)->cbOnPress(m, item, pad->paddata);
    }
    return 0;
}

/* Hatches a disabled item with four diagonal lines (x in 1/16 pixels, y in 1/8). */
static void eduiDrawDisabled(EDUIITEM *item, int x, int y, int w, int h) {
    if (item->disabled) {
        x <<= 4;
        y <<= 3;
        w <<= 4;
        h <<= 3;
        NuRndrLine2di(x, y, x + w / 4, y + h, item->attr.acol[0], uimtls[ui_bgmtl]);
        NuRndrLine2di(x + w / 4, y, x + w / 2, y + h, item->attr.acol[0], uimtls[ui_bgmtl]);
        NuRndrLine2di(x + w / 2, y, x + w * 3 / 4, y + h, item->attr.acol[0], uimtls[ui_bgmtl]);
        NuRndrLine2di(x + w * 3 / 4, y, x + w, y + h, item->attr.acol[0], uimtls[ui_bgmtl]);
    }
}

/* A check box: the text, then a diamond on the right (outlined, or a tick when lit). */
static int eduicbRenderCheck(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel) {
    int t;
    int r;
    int b;
    int h;
    int yoff;
    int l;
    int pts[12];

    item->xp = x;
    item->yp = y;
    h = (int)(NuQFntHeight(system_qfont) * 1.25f) >> 3;
    yoff = (int)(NuQFntHeight(system_qfont) * 0.125f + NuQFntBaseline(system_qfont));
    NuRndrRect2di(x << 4, y << 3, w << 4, h << 3, item->attr.bcol[0], uimtls[ui_bgmtl]);
    NuQFntSet(system_qfont);
    NuQFntSetColour(system_qfont, item->attr.acol[item->highlight]);
    NuQFntPrintEx(system_qfont, x << 4, yoff + (y << 3), 0, item->txt);
    l = ((x - h + w) << 4) - 16;
    t = (y << 3) + 16;
    r = l + ((h - 3) << 4);
    b = t + ((h - 3) << 3);
    if (item->highlight) {
        pts[0] = l;
        pts[1] = (b + t) >> 1;
        pts[2] = (((r + l) >> 1) + l) >> 1;
        pts[3] = (pts[1] + b) >> 1;
        pts[4] = pts[2];
        pts[5] = b;
        pts[6] = r;
        pts[7] = t;
        NuRndrTriStrip2di(pts, 0, 4, item->attr.acol[0], uimtls[0]);
    } else {
        pts[0] = l;
        pts[2] = (((r + l) >> 1) + l) >> 1;
        pts[1] = (b + t) >> 1;
        pts[3] = (pts[1] + b) >> 1;
        pts[5] = t;
        pts[4] = r;
        pts[6] = pts[2];
        pts[7] = b;
        pts[8] = l;
        pts[9] = pts[1];
        NuRndrLineStrip2di(pts, 0, 5, item->attr.acol[0], uimtls[0]);
    }
    return h;
}

/* Destroys a menu and its items. */
__inline void eduiMenuDestroy(EDUIMENU *m) {
    if (m != NULL) {
        eduiMenuDestroyItems(m);
        NuMemFreeFn(m, ".\\edtools\\edui.c", 961);
    }
}

/* Sets a gradient stage's colour from HSV. */
void eduiGradStageSetHSV(EDUIGRADSTAGE *gs, float h, float s, float v) {
    float r;
    float g;
    float b;

    HSVtoRGB(h, s, v, &r, &g, &b);
    r *= 255.0f;
    g *= 255.0f;
    b *= 255.0f;
    gs->col = (((((char)0x80 << 8) | (int)b) << 8 | (int)g) << 8) | (int)r;
    gs->v = v;
    gs->h = h;
    gs->s = s;
}

/* Adds a stage from an RGB colour. */
EDUIGRADSTAGE *eduiGradStageAddRGB(EDUIITEM *i, float pos, float r, float g, float b) {
    float h;
    float s;
    float v;

    RGBtoHSV(r, g, b, &h, &s, &v);
    return eduiGradStageAdd(i, pos, h, s, v);
}

/* Removes a gradient stage from the list (the picked one moves to a neighbour) and frees
 * it. */
__inline void eduiGradStageDelete(EDUIITEM *i, EDUIGRADSTAGE *gs) {
    EDUIITEM_GRADPICK *gp;

    gp = (EDUIITEM_GRADPICK *)i;
    if (gs->prev) {
        gs->prev->succ = gs->succ;
    } else {
        gp->stages = gs->succ;
    }
    if (gs->succ) {
        gs->succ->prev = gs->prev;
    }
    gp->pick = gs->succ ? gs->succ : gs->prev;
    NuMemFreeFn(gs, ".\\edtools\\edui.c", 2560);
}

/* Reads the stages of a gradient picker into data (up to dcnt of them); returns how many
 * there are. */
int eduiGradPickRead(EDUIITEM *i, EDUIGPDATA *data, int dcnt) {
    int scnt;
    float r;
    float g;
    float b;
    EDUIGRADSTAGE *gs;

    scnt = 0;
    for (gs = ((EDUIITEM_GRADPICK *)i)->stages; gs; gs = gs->succ) {
        if (scnt < dcnt) {
            data[scnt].pos = gs->pos;
            data[scnt].h = gs->h;
            data[scnt].s = gs->s;
            data[scnt].v = gs->v;
            HSVtoRGB(gs->h, gs->s, gs->v, &r, &g, &b);
            data[scnt].r = r;
            data[scnt].g = g;
            data[scnt].b = b;
            data[scnt].col = (((((0x80 << 8) + (int)(b * 255.0f)) << 8) + (int)(g * 255.0f)) << 8) + (int)(r * 255.0f);
            data[scnt].data = gs->data;
        }
        scnt++;
    }
    return scnt;
}

/* Sets a colour picker's colour from RGB. */
void eduiItemColourPickSetRGB(EDUIITEM *i, float r, float g, float b) {
    EDUIITEM_COLOURPICK *cp;

    cp = (EDUIITEM_COLOURPICK *)i;
    RGBtoHSV(r, g, b, &cp->h, &cp->s, &cp->v);
    cp->x = cp->h / 360.0f;
    cp->y = cp->v;
}

unsigned int eduicbProcessColourPick(EDUIMENU *m, EDUIITEM *item, float frametime, NUPAD *pad) {
    int dx;
    int dy;
    float v;

    dx = pad->l_alg_x - 128;
    if (dx > 0) {
        if (dx < 32) {
            dx = 0;
        } else {
            dx = (dx - 32) * 255 / 223;
        }
    } else if (dx > -32) {
        dx = 0;
    } else {
        dx = (dx + 32) * 255 / 223;
    }
    dy = pad->l_alg_y - 128;
    if (dy > 0) {
        if (dy < 32) {
            dy = 0;
        } else {
            dy = (dy - 32) * 255 / 223;
        }
    } else if (dy > -32) {
        dy = 0;
    } else {
        dy = (dy + 32) * 255 / 223;
    }
    ((EDUIITEM_COLOURPICK *)item)->x = (float)dx * frametime * 0.01f + ((EDUIITEM_COLOURPICK *)item)->x;
    ((EDUIITEM_COLOURPICK *)item)->y = (float)dy * frametime * 0.01f + ((EDUIITEM_COLOURPICK *)item)->y;
    ((EDUIITEM_COLOURPICK *)item)->x = MIN(1.0f, MAX(0.0f, ((EDUIITEM_COLOURPICK *)item)->x));
    ((EDUIITEM_COLOURPICK *)item)->y = MIN(1.0f, MAX(0.0f, ((EDUIITEM_COLOURPICK *)item)->y));
    if (pad->l2_alg) {
        v = ((EDUIITEM_COLOURPICK *)item)->s - (float)pad->l2_alg * frametime * 0.005f;
        ((EDUIITEM_COLOURPICK *)item)->s = MAX(0.0f, v);
        return 1;
    }
    if (pad->r2_alg) {
        ((EDUIITEM_COLOURPICK *)item)->s = MIN(1.0f, (float)pad->r2_alg * frametime * 0.005f + ((EDUIITEM_COLOURPICK *)item)->s);
        return 1;
    }
    ((EDUIITEM_COLOURPICK *)item)->h = ((EDUIITEM_COLOURPICK *)item)->x * 360.0f;
    ((EDUIITEM_COLOURPICK *)item)->v = ((EDUIITEM_COLOURPICK *)item)->y;
    HSVtoRGB(((EDUIITEM_COLOURPICK *)item)->h, ((EDUIITEM_COLOURPICK *)item)->s, ((EDUIITEM_COLOURPICK *)item)->v,
             &((EDUIITEM_COLOURPICK *)item)->r, &((EDUIITEM_COLOURPICK *)item)->g, &((EDUIITEM_COLOURPICK *)item)->b);
    if ((pad->paddata_db & 0x40) && ((EDUIITEM_COLOURPICK *)item)->cbOnPress) {
        ((EDUIITEM_COLOURPICK *)item)->cbOnPress(m, item, pad->paddata);
    }
    return 0;
}

unsigned int eduicbProcessGreyPick(EDUIMENU *m, EDUIITEM *item, float frametime, NUPAD *pad) {
    EDUIITEM_COLOURPICK *cp;
    int ladj;
    int radj;

    cp = (EDUIITEM_COLOURPICK *)item;
    ladj = pad->l2_alg;
    radj = pad->r2_alg;
    if (pad->l1_alg) {
        ladj = pad->l1_alg;
    }
    if (pad->r1_alg) {
        radj = pad->r1_alg;
    }
    if (ladj) {
        cp->v = MAX(0.0f, cp->v - (float)ladj / 4192.0f);
        return 1;
    }
    if (radj) {
        cp->v = MIN(1.0f, (float)radj / 4192.0f + cp->v);
        return 1;
    }
    cp->s = 0.0f;
    cp->h = 0.0f;
    if ((pad->paddata_db & 0x40) && cp->cbOnPress) {
        cp->cbOnPress(m, item, pad->paddata);
    }
    return 0;
}

/* Sets a slider's value, (optionally) showing it for a while and calling its callback. */
void eduiItemSliderSetValEx(EDUIITEM *i, float val, int show, int cb) {
    EDUIITEM_SLIDER *s;

    s = (EDUIITEM_SLIDER *)i;
    s->actval = val;
    s->val = (val - s->start) / s->rng;
    if (show) {
        s->timer = 60;
    }
    if (cb && s->OnChange) {
        s->OnChange(NULL, i, 0);
    }
}

/* Sets how much a slider moves per step. */
void eduiItemSliderSetGranularity(EDUIITEM *i, float granularity) {
    ((EDUIITEM_SLIDER *)i)->granularity = granularity;
}

/* Draws an integer slider: like the slider but with the value as an int. */
static int eduicbRenderSliderInt(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel) {
    EDUIITEM_SLIDER *s;
    int h;
    int yoff;
    char tmp[512];

    s = (EDUIITEM_SLIDER *)item;
    item->xp = x;
    item->yp = y;
    h = (int)(NuQFntHeight(system_qfont) * 1.25f) >> 3;
    yoff = (int)(NuQFntHeight(system_qfont) * 0.125f + NuQFntBaseline(system_qfont));
    NuRndrRect2di(x << 4, y << 3, w << 4, h << 4, item->attr.bcol[item->highlight], uimtls[UIMTL_SOLID]);
    NuQFntSet(system_qfont);
    NuQFntSetColour(system_qfont, item->attr.acol[item->highlight]);
    NuStrCpy(tmp, item->txt);
    NuStrCat(tmp, s->fmt);
    NuQFntPrintEx(system_qfont, (w + x * 2) << 3, yoff + (y << 3), 2, tmp, (int)s->actval);
    y += h;
    NuRndrLine2di((int)((float)w * s->val + (float)(x + 1)) << 4, y << 3, (int)((float)w * s->val + (float)(x + 1)) << 4, (h + y) * 8 - 8,
                  item->attr.acol[item->highlight], uimtls[UIMTL_SOLID]);
    NuRndrLine2di((int)((float)w * s->val + (float)x) << 4, y << 3, (int)((float)w * s->val + (float)x) << 4, (h + y) * 8 - 8,
                  item->attr.acol[item->highlight], uimtls[UIMTL_SOLID]);
    NuRndrLine2di((int)((float)w * s->val + (float)(x - 1)) << 4, y << 3, (int)((float)w * s->val + (float)(x - 1)) << 4, (h + y) * 8 - 8,
                  item->attr.acol[item->highlight], uimtls[UIMTL_SOLID]);
    return h * 2;
}

int eduicbRenderSlider(EDUIMENU *menu, EDUIITEM *item, int x, int y, int w, int sel) {
    EDUIITEM_SLIDER *s;
    int yoff;
    int h;
    char tmp[512];

    s = (EDUIITEM_SLIDER *)item;
    item->xp = x;
    item->yp = y;
    h = (int)(NuQFntHeight(system_qfont) * 1.25f) >> 3;
    yoff = (int)(NuQFntHeight(system_qfont) * 0.125f + NuQFntBaseline(system_qfont));
    NuRndrRect2di(x << 4, y << 3, w << 4, h << 4, item->attr.bcol[item->highlight], uimtls[ui_bgmtl]);
    NuQFntSet(system_qfont);
    NuQFntSetColour(system_qfont, item->attr.acol[item->highlight]);
    NuStrCpy(tmp, item->txt);
    NuStrCat(tmp, s->fmt);
    NuQFntPrintEx(system_qfont, (w + x * 2) << 3, yoff + (y << 3), 2, tmp, s->actval);
    y += h;
    if (s->val >= 0.0 && s->val <= 1.0) {
        NuRndrLine2di((int)((float)(w - 2) * s->val + (float)(x + 1)) << 4, y << 3, (int)((float)(w - 2) * s->val + (float)(x + 1)) << 4,
                      (h + y) * 8 - 8, item->attr.acol[item->highlight], uimtls[UIMTL_SOLID]);
        NuRndrLine2di((int)((float)(w - 2) * s->val + (float)x) << 4, y << 3, (int)((float)(w - 2) * s->val + (float)x) << 4,
                      (h + y) * 8 - 8, item->attr.acol[item->highlight], uimtls[UIMTL_SOLID]);
        NuRndrLine2di((int)((float)(w - 2) * s->val + (float)(x - 1)) << 4, y << 3, (int)((float)(w - 2) * s->val + (float)(x - 1)) << 4,
                      (h + y) * 8 - 8, item->attr.acol[item->highlight], uimtls[UIMTL_SOLID]);
    }
    return h * 2;
}

/* Renders one item (selection box when it is the current one, hatching when disabled).
 * Returns its height. */
int eduiItemRender(EDUIITEM *item, EDUIMENU *menu, int x, int y, int w, int sel) {
    int h;

    item_width = w;
    h = item->Render(menu, item, x, y, w, sel);
    if (sel) {
        NuRndrLineRect2di((x + 1) << 4, y << 3, (item_width << 4) - 16, h * 8 - 8, 0x80ffffff, uimtls[UIMTL_SOLID]);
    }
    eduiDrawDisabled(item, x, y, w, h);
    return h;
}

/* Processes a menu's input (only the last child gets any): the current item's button
 * callback and Process, then up/down (with L2 for the first/last item, R2 for a page),
 * and circle to cancel. */
unsigned int eduiMenuProcess(EDUIMENU *m, float frametime, NUPAD *pad) {
    int top_pressed;
    int up_pressed;
    int down_pressed;
    int page_up_pressed;
    int bot_pressed;
    int page_down_pressed;
    int process_rv;
    EDUIITEM *i;
    int icnt;
    EDUIMENU *parent;

    active_menu = NULL;
    if (pad == NULL) {
        return 0;
    }
    if (m->child) {
        eduiMenuProcess(m->child, frametime, pad);
        return 0;
    }
    active_menu = m;
    if (m->curr == NULL) {
        m->curr = m->items;
    }
    if (m->curr == NULL) {
        return 0;
    }

    if (m->curr->OnButton && pad->paddata && !m->curr->disabled) {
        process_rv = m->curr->OnButton(m, m->curr, pad->paddata, pad->paddata_db);
        if (process_rv) {
            return 0;
        }
    }
    process_rv = 0;
    if (!m->curr->disabled) {
        process_rv = m->curr->Process(m, m->curr, frametime, pad);
    }
    if (process_rv) {
        return 0;
    }
    bot_pressed = 0;
    top_pressed = 0;
    down_pressed = 0;
    up_pressed = 0;
    page_down_pressed = 0;
    page_up_pressed = 0;
    if (pad->paddata_db & 0x1000) {
        up_pressed = 1;
        up_rept = 0.33333334f;
    }
    if ((pad->paddata & 0x1000) && up_rept > 0.0f) {
        up_rept = up_rept - frametime;
        if (up_rept <= 0.0f) {
            up_pressed = 1;
            up_rept = 0.16666667f;
        }
    }
    if ((pad->paddata & 0x8000) && !m->locked) {
        m->x = (int)((float)m->x - MAX(1.0f, 1500.0f * frametime));
    }
    if ((pad->paddata & 0x2000) && !m->locked) {
        m->x = (int)((float)m->x + MAX(1.0f, frametime * 1500.0f));
    }
    if (pad->paddata_db & 0x4000) {
        down_pressed = 1;
        down_rept = 0.33333334f;
    }
    if ((pad->paddata & 0x4000) && down_rept > 0.0f) {
        down_rept = down_rept - frametime;
        if (down_rept <= 0.0f) {
            down_pressed = 1;
            down_rept = 0.16666667f;
        }
    }
    if (up_pressed && (pad->paddata & 1)) {
        top_pressed = 1;
    }
    if (down_pressed && (pad->paddata & 1)) {
        bot_pressed = 1;
    }
    if (up_pressed && (pad->paddata & 2)) {
        page_up_pressed = 1;
    }
    if (down_pressed && (pad->paddata & 2) && m->bot != NULL) {
        icnt = 1;
        for (i = m->top; i && i != m->bot; i = i->succ) {
            icnt++;
        }
        if (icnt == 0) {
            return 0;
        }
        while ((i = m->curr->succ) != NULL) {
            icnt--;
            m->curr = i;
            if (icnt != 0) {
                continue;
            }
            return 0;
        }
    } else if (page_up_pressed && m->bot != NULL) {
        icnt = 1;
        i = m->top;
        while (i && i != m->bot) {
            icnt++;
            i = i->succ;
        }
        m->curr = m->top;
        if (icnt != 0) {
            while (m->curr->prev) {
                icnt--;
                m->curr = m->curr->prev;
                m->top = m->curr;
                if (icnt != 0) {
                    continue;
                }
                return 0;
            }
        }
    } else if (up_pressed && m->curr->prev) {
        for (;;) {
            if (m->curr == m->top) {
                m->top = m->curr->prev;
            }
            m->curr = m->curr->prev;
            if (m->curr->prev == NULL) {
                break;
            }
            if (!top_pressed) {
                return 0;
            }
        }
    } else if (down_pressed && m->curr->succ) {
        for (;;) {
            m->curr = m->curr->succ;
            if (m->curr->succ == NULL) {
                break;
            }
            if (bot_pressed) {
                continue;
            }
            return 0;
        }
        if (bot_pressed) {
            icnt = 1;
            for (i = m->top; i && i != m->bot; i = i->succ) {
                icnt++;
            }
            m->top = m->curr;
            if (icnt != 0) {
                while (m->top->prev) {
                    icnt--;
                    m->top = m->top->prev;
                    if (icnt != 0) {
                        continue;
                    }
                    return 0;
                }
            }
        }
    } else if (pad->paddata_db & 0x10) {
        parent = NULL;
        if (m->parent) {
            parent = m->parent;
            eduiMenuDetach(m);
        }
        if (m->OnCancel) {
            m->OnCancel(m, parent);
        }
    }
    return 0;
}

/* A check box: a plain item drawn with a tick. */
EDUIITEM *eduiItemCheckCreate(unsigned int uval, EDUIATTR *attr, int highlight, int mxgroup, eduicb *cbOnPress, char *txt) {
    EDUIITEM *rv;

    rv = eduiItemSelCreate(uval, attr, highlight, mxgroup, cbOnPress, txt);
    if (rv) {
        rv->type = EDUI_CHECK;
        rv->Process = eduicbProcessSel;
        rv->Render = eduicbRenderCheck;
    }
    return rv;
}

/* A toggle: the same, flipping when pressed. */
EDUIITEM *eduiItemToggleCreate(unsigned int uval, EDUIATTR *attr, int highlight, int mxgroup, eduicb *cbOnPress, char *txt) {
    EDUIITEM *rv;

    rv = eduiItemSelCreate(uval, attr, highlight, mxgroup, cbOnPress, txt);
    if (rv) {
        rv->type = EDUI_TOGGLE;
        rv->Process = eduicbProcessSel;
        rv->Render = eduicbRenderCheck;
    }
    return rv;
}

/* A slider of whole numbers. */
EDUIITEM *eduiItemSliderCreateInt(unsigned int uval, EDUIATTR *attr, int mxgroup, eduicb *OnChange, int start, int rng, int val,
                                  char *txt) {
    EDUIITEM *i;

    i = eduiItemSliderCreate(uval, attr, mxgroup, OnChange, (float)start, (float)rng, (float)val, txt);
    if (i) {
        eduiItemSliderSetFmt(i, "(%d)");
        i->Render = eduicbRenderSliderInt;
        ((EDUIITEM_SLIDER *)i)->granularity = 1.0f;
    }
    return i;
}

/* Creates the message menu: one line of text; flag 1 draws it green, otherwise red. */
void eduiCreateMessageMenu(EDUIMENU *menu, char *message, int flag) {
    EDUIATTR attr;

    attr.acol[0] = 0x800000c0;
    attr.acol[1] = 0x80ff0000;
    attr.bcol[0] = 0x80808080;
    attr.bcol[1] = 0x80404040;
    if (flag == 1) {
        attr.acol[0] = 0x8000c000;
    }

    edui_messagemenu = eduiMenuCreate(70, 70, 180, 250, menu->fnt, eduicbCancelMessageMenu, "Message");
    if (edui_messagemenu) {
        eduiMenuAddItem(edui_messagemenu, eduiItemSelCreate(1, &attr, 0, 0, NULL, message));
        eduiMenuAttach(menu, edui_messagemenu);
        edui_messagemenu->x = menu->x + 10;
        edui_messagemenu->y = menu->y + 40;
    }
}

/* A gradient picker for greyscale values. */
EDUIITEM *eduiItemGreyGradPickCreate(unsigned int uval, EDUIATTR *attr, eduicb *cbOnChange, char *txt) {
    EDUIITEM *i;

    i = eduiItemGradPickCreate(uval, attr, cbOnChange, txt);
    if (i) {
        i->type = EDUI_GREYGRADPICK;
    }
    return i;
}
