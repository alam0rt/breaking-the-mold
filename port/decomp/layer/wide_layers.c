/* =============================================================================
 * wide_layers.c  --  tile layers in a picture wider than 320 pixels
 * =============================================================================
 * - Layers that repeat (SmallGrid, MidGrid) hold every tile once. The renderer
 *   is told how far apart the copies are (SetRepeat).
 * - Large layers (BigGrid) hold 21 columns of packets. With a margin their
 *   packets are made anew each frame instead, for all the columns shown. So
 *   they are with g_viewAround.
 * - Fixed backdrops are 320 pixels wide in 53 stages. They are continued to
 *   both sides as mirror images, so that no edge shows.
 * - Zoomed out, all that lies behind the level (it moves slower than the camera) is
 *   made bigger instead, see fit_layer.
 *
 * - A level of one screen's width (three of the bosses) has nothing beside it, so
 *   all its layers are continued like that.
 *
 * The packets come from host memory: the game's heap keeps its layout.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "view.h"
#include "port_hooks.h"
#include "port_runtime.h"
#include <stdlib.h>

int g_viewMargin, g_viewMarginY, g_viewEdge, g_viewAround, g_viewFree;
int g_playMargin, g_playMarginY, g_playEdge, g_viewKept;
int (*g_viewFar)(void);

extern void AddPrim(void *ot, void *prim);
extern void AddPrims(void *ot, void *head, void *tail);
extern void CatPrim(void *p0, void *p1);
extern void SetSprt16(void *p);
extern void SetShadeTex(void *p, int tge);
extern void SetSemiTrans(void *p, int abe);
extern void SetDrawTPage(DR_TPAGE *p, int dfe, int dtd, int tpage);
extern void SetDrawOffset(void *p, u16 *ofs);

typedef struct {
    void *grid;
    s32   stepX, stepY;     /* in pixels; 0 = does not repeat */
    u8    mirror;
    u8    room;             /* of a level of one screen's width */
    u8    wrapX, wrapY;     /* it does repeat, and that was to be seen */
    s32   scrollX, scrollY, speedX, speedY, levelW, levelH;
    s32   firstX, columns, repeatX;             /* for the log */
} LayerNote;

static LayerNote *find_note(void *grid);
static LayerNote s_notes[64];
static u32       s_next;

void port_view_note_layer(void *grid, int firstColumn, int columns, int w, int h,
                          int wrapX, int wrapY, int scrollX, int speedX, int levelWidth) {
    LayerNote *n = NULL;
    u32 i;
    if (g_portHooks.layer_made) g_portHooks.layer_made(grid);
    /* A new layer can get the memory of one from an earlier level. */
    for (i = 0; i < 64 && !n; i++) {
        if (s_notes[i].grid == grid) n = &s_notes[i];
    }
    if (!n) n = &s_notes[s_next++ % 64];
    n->grid = grid;
    n->firstX = firstColumn;
    n->columns = columns;
    n->repeatX = wrapX;
    n->stepX = wrapX ? w * 16 : 0;
    n->stepY = wrapY ? h * 16 : 0;
    n->mirror = n->room = 0;
    n->wrapX = wrapX && (scrollX || speedX);
    n->scrollX = scrollX;
    n->speedX = wrapX ? speedX : 0;
    n->levelW = levelWidth;
    n->levelH = 0;
    /* A backdrop: slower than the level, and in the original its picture always
     * reaches from one side of the screen to the other. One that is said to
     * repeat but never moves was never seen to, and does not fit itself. */
    if ((!wrapX || (scrollX == 0 && speedX == 0)) && scrollX >= 0 && scrollX < 0x10000 && firstColumn == 0) {
        s32 needed = 320 + (s32)(((s64)(levelWidth - 320) * scrollX) >> 16);
        if (levelWidth >= 320 && columns * 16 + 15 >= needed) {
            n->stepX = columns * 16;
            n->mirror = REPEAT_MIRROR_X;
        }
    }
    /* A boss in a room of one screen: all of it is mirrored at the sides of the room. */
    if (levelWidth == 320 && !(wrapX && (scrollX || speedX))) {
        n->stepX = 320;
        n->mirror = REPEAT_MIRROR_X;
        n->room = 1;
    }
}

void port_view_note_rows(void *grid, int firstRow, int rows, int wrapY, int scrollY, int speedY, int levelHeight) {
    LayerNote *n = find_note(grid);
    if (n) {
        n->wrapY = wrapY && (scrollY || speedY);
        n->scrollY = scrollY;
        n->speedY = wrapY ? speedY : 0;
        n->levelH = levelHeight;
        if (getenv("PORT_LOG_LAYERS"))
            port_log("layer: x %d+%d repeats %d scroll %.3f speed %d of %d | y %d+%d repeats %d scroll %.3f speed %d of %d",
                     n->firstX, n->columns, n->repeatX, n->scrollX / 65536.0, n->speedX, n->levelW,
                     firstRow, rows, wrapY, scrollY / 65536.0, speedY, levelHeight);
    }
    /* The Shriney Guard's slime: a strip that runs down behind the curtain, from where
     * it is copied to the falls. It is not to be seen itself. */
    if (n && n->room && wrapY && speedY) n->stepX = n->mirror = 0;
    if (!n || scrollY < 0 || scrollY >= 0x10000 || firstRow != 0) return;
    if (!wrapY || (scrollY == 0 && speedY == 0)) {
        s32 needed = 240 + (s32)(((s64)(levelHeight - 240) * scrollY) >> 16);
        if (levelHeight >= 240 && rows * 16 + 15 >= needed) {
            n->stepY = rows * 16;
            n->mirror |= REPEAT_MIRROR_Y;
        }
    }
}

static LayerNote *find_note(void *grid) {
    u32 i;
    for (i = 0; i < 64; i++) {
        if (s_notes[i].grid == grid) return &s_notes[i];
    }
    return NULL;
}

void port_view_layer_size(void *grid, int *stepX, int *stepY) {
    LayerNote *n = find_note(grid);
    *stepX = n && !(n->mirror & REPEAT_MIRROR_X) ? n->stepX : 0;
    *stepY = n && !(n->mirror & REPEAT_MIRROR_Y) ? n->stepY : 0;
}

/* ---- packets for one frame, one set for each screen buffer --------------- */
#define POOL_BYTES 0x800000    /* zoomed out: 8000 tiles in each of a dozen layers */
static u8  s_pool[2][POOL_BYTES] __attribute__((aligned(8)));
static u32 s_used[2];
static s32 s_poolBuffer = -1;

static u8 *take(u32 bytes) {
    s32 buf = *(u8 *)((u8 *)g_pScreen + 0xA088);
    u8 *p;
    if (buf != s_poolBuffer) {
        s_poolBuffer = buf;
        s_used[buf] = 0;
    }
    if (s_used[buf] + bytes > POOL_BYTES) return NULL;
    p = s_pool[buf] + s_used[buf];
    s_used[buf] += bytes;
    return p;
}

void *port_view_packet(unsigned bytes) {
    static u8 spare[256];       /* written to, but never seen */
    u8 *p = take((bytes + 7) & ~7u);
    return p ? p : spare;
}

static u32 *current_ot(void) {
    return *(u32 **)(*(u8 **)((u8 *)g_pScreen + 0xA084) + 0x70);
}

/* Zoomed out, W pixels are shown where the original showed 320. What is behind the level was made
 * for those 320, and for as far as it moves while the camera crosses the level. It is made so much
 * bigger that this covers the W pixels just as well, at the same speed; and as much in the
 * other direction, so that it keeps its shape. The faster it moves, the less it grows,
 * so that near and far still fit each other. What repeats in both directions fills the picture by itself. */
#define NEAR 0xE000         /* 7/8 of the camera's speed: a wall just behind the level, which has to stay with it */
typedef struct { float size, moveX, moveY; } Fit;

static float share(s32 scroll) { return scroll / 65536.0f; }

/* How far that goes in one direction, in the original and now. */
static float made_for(s32 shown, s32 level, s32 scroll) {
    return shown + (level > shown ? level - shown : 0) * share(scroll);
}

static int fit_layer(const LayerNote *n, s16 drawX, s16 drawY, Fit *f) {
    u8 *world = (u8 *)g_pGameState;
    s32 wide = VIEW_W + 2 * g_viewMargin, high = VIEW_H + 2 * g_viewMarginY;
    float wasX, wasY, isX, isY, x, y;
    if (!g_viewMarginY || !n || n->room || !n->levelH || (n->wrapX && n->wrapY)) return 0;
    if (n->scrollX < 0 || n->scrollX >= NEAR || n->scrollY < 0 || n->scrollY >= NEAR) return 0;
    wasX = made_for(VIEW_W, n->levelW, n->scrollX);
    wasY = made_for(VIEW_H, n->levelH, n->scrollY);
    isX = made_for(wide, n->levelW, n->scrollX);
    isY = made_for(high, n->levelH, n->scrollY);
    x = isX / wasX;
    y = isY / wasY;
    f->size = x > y ? x : y;
    f->moveX = -g_viewMargin * (1.0f - share(n->scrollX)) - (f->size * wasX - isX) / 2;
    f->moveY = -g_viewMarginY * (1.0f - share(n->scrollY)) - (f->size * wasY - isY) / 2;
    /* What it moves by itself grows too, as it starts again after one of its lengths. */
    if (n->speedX) f->moveX += (f->size - 1) * (drawX + (*(s16 *)(world + 0x44) * n->scrollX >> 16));
    if (n->speedY) f->moveY += (f->size - 1) * (drawY + (*(s16 *)(world + 0x46) * n->scrollY >> 16));
    return 1;
}

int port_view_layer_out(void *grid, int firstX, int columns, int firstY, int rows, int wrapX, int wrapY) {
    s16 *draw = (s16 *)grid, *screen = (s16 *)g_pScreen;
    float x = draw[0], y = draw[1], size = 1.0f;
    s32 beyondX = g_viewMargin + g_viewAround, beyondY = g_viewMarginY + g_viewAround;
    Fit f;
    if (fit_layer(find_note(grid), draw[0], draw[1], &f)) {
        x += f.moveX;
        y += f.moveY;
        size = f.size;
    }
    if (!wrapX && (x + size * (firstX + columns) * 16 <= -beyondX || x + size * firstX * 16 >= screen[0] + beyondX)) return 1;
    if (!wrapY && (y + size * (firstY + rows) * 16 <= -beyondY || y + size * firstY * 16 >= screen[1] + beyondY)) return 1;
    return 0;
}

static int add_fit(const LayerNote *n, s16 drawX, s16 drawY, s32 stepX, s32 stepY) {
    Fit f;
    u8 *p;
    if (!fit_layer(n, drawX, drawY, &f)) return 0;
    p = take(REPEAT_PACKET_SIZE);
    if (!p) return 0;
    SetRepeat(p, stepX, stepY, 0);
    SetRepeatSize(p, f.size, f.moveX, f.moveY);
    AddPrim(current_ot(), p);
    return 1;
}

static void add_repeat(LayerNote *n, s32 stepX, s32 stepY) {
    u8 *p;
    if (!stepX && !stepY) return;
    p = take(REPEAT_PACKET_SIZE);
    if (!p) return;
    SetRepeat(p, stepX, stepY, n->mirror);
    AddPrim(current_ot(), p);
}

void port_view_repeat(void *grid) {
    LayerNote *n = find_note(grid);
    if (!n) return;
    if (add_fit(n, *(s16 *)grid, *(s16 *)((u8 *)grid + 2), n->wrapX ? n->stepX : 0, n->wrapY ? n->stepY : 0)) return;
    add_repeat(n, (n->mirror & REPEAT_MIRROR_X) && !g_viewMargin ? 0 : n->stepX,
                  (n->mirror & REPEAT_MIRROR_Y) && !g_viewMarginY ? 0 : n->stepY);
}

static s32 wrapped(s32 v, s32 size) {
    v %= size;
    return v < 0 ? v + size : v;
}

int port_view_wide_grid(void *layer) {
    u8  *c = (u8 *)layer;
    LayerNote *n = find_note(layer);
    s16  drawX = *(s16 *)(c + 0x00), drawY = *(s16 *)(c + 0x02);
    s16  left = *(s16 *)(c + 0x74), top = *(s16 *)(c + 0x76);
    s16  cols = *(s16 *)(c + 0x78), rows = *(s16 *)(c + 0x7A);
    s16  wrapX = *(s16 *)(c + 0x7C), wrapY = *(s16 *)(c + 0x7E);
    s32  screenH = *(s16 *)((u8 *)g_pScreen + 2);
    s32  x0 = (-drawX - g_viewMargin) >> 4, x1 = (-drawX + 320 + g_viewMargin - 1) >> 4;
    s32  y0 = (-drawY - g_viewMarginY) >> 4, y1 = (-drawY + screenH + g_viewMarginY - 1) >> 4;
    int  mirror = g_viewMargin && n && (n->mirror & REPEAT_MIRROR_X);
    int  mirrorY = g_viewMarginY && n && (n->mirror & REPEAT_MIRROR_Y);
    u8  *offset, *head = NULL, *tail = NULL;
    u16  ofs[2];
    s32  x, y;
    Fit  f;
    int  fits = fit_layer(n, drawX, drawY, &f);

    if (!g_viewMargin && !g_viewMarginY && !g_viewAround) return 0;
    x0 -= g_viewAround >> 4; x1 += g_viewAround >> 4;
    y0 -= g_viewAround >> 4; y1 += g_viewAround >> 4;
    if (fits) {
        float left0 = drawX + f.moveX, top0 = drawY + f.moveY;
        s32 around = g_viewAround + 16;
        mirror = mirrorY = 0;
        x0 = (s32)((-g_viewMargin - around - left0) / f.size) / 16 - 1;
        x1 = (s32)((VIEW_W + g_viewMargin + around - left0) / f.size) / 16 + 1;
        y0 = (s32)((-g_viewMarginY - around - top0) / f.size) / 16 - 1;
        y1 = (s32)((VIEW_H + g_viewMarginY + around - top0) / f.size) / 16 + 1;
        /* One that is said to repeat, but was never seen to. */
        if (!n->wrapX) wrapX = 0;
        if (!n->wrapY) wrapY = 0;
    }
    if (mirror) {               /* the other copies show columns this one does not */
        x0 = left;
        x1 = left + cols - 1;
    }
    if (mirrorY) {
        y0 = top;
        y1 = top + rows - 1;
    }
    for (y = y0; y <= y1; y++) {
        s32 my = (wrapY && !mirrorY ? wrapped(y, wrapY) : y) - top;
        if (my < 0 || my >= rows) continue;
        for (x = x0; x <= x1; x++) {
            s32 mx = (wrapX && !mirror ? wrapped(x, wrapX) : x) - left;
            u16 cell;
            u16 *tile;
            u8  *tint, *mode;
            SPRT_16 *p;
            if (mx < 0 || mx >= cols) continue;
            cell = (*(u16 **)(c + 0x6C))[mx + my * cols];
            if (!cell) continue;
            mode = take(8 + 16);
            if (!mode) break;
            p = (SPRT_16 *)(mode + 8);
            tile = (u16 *)(*(u8 **)(c + 0x68) + (cell & 0xFFF) * 8);
            tint = *(u8 **)(c + 0x70) + (cell >> 12) * 3;
            SetDrawTPage((DR_TPAGE *)mode, 0, 0, (s32)((u32)tile[0] | ((u32)c[0x80] << 5)));
            SetSprt16(p);
            SetSemiTrans(p, ((u8 *)tile)[6]);
            SetShadeTex(p, 0);
            p->r0 = tint[0];
            p->g0 = tint[1];
            p->b0 = tint[2];
            p->x0 = (s16)(x << 4);
            p->y0 = (s16)(y << 4);
            p->u0 = (u8)tile[2];
            p->v0 = ((u8 *)tile)[5];
            p->clut = tile[1];
            CatPrim(mode, p);
            if (tail) CatPrim(tail, mode);
            else head = mode;
            tail = (u8 *)p;
        }
    }
    if (!head) return 1;

    ofs[0] = ofs[1] = 0;
    offset = take(16);
    if (!offset) return 1;
    SetDrawOffset(offset, ofs);
    AddPrim(current_ot(), offset);
    AddPrims(current_ot(), head, tail);
    ofs[0] = (u16)drawX;
    ofs[1] = (u16)drawY;
    offset = take(16);
    if (!offset) return 1;
    SetDrawOffset(offset, ofs);
    AddPrim(current_ot(), offset);
    /* In the other direction all that is shown is there already. */
    if (fits) add_fit(n, drawX, drawY, 0, 0);
    else if (mirror || mirrorY) add_repeat(n, mirror ? n->stepX : 0, mirrorY ? n->stepY : 0);
    return 1;
}
