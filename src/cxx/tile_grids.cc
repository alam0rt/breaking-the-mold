/*
 * The three kinds of tile grid. Each builds its drawing packets once, in two
 * copies (one per screen buffer), and moves the whole grid with drawX and drawY.
 *
 * @symbol _vt.8Drawable         D_8001039C
 * @symbol _vt.7BigGrid          D_80010374
 * @symbol _vt.7MidGrid          D_80010364
 * @symbol _vt.9SmallGrid        D_80010354
 * @symbol _._7BigGrid           FreeMultiAllocResource
 * @symbol _._7MidGrid           FreeResourceType2
 * @symbol _._9SmallGrid         FreeResourceType3
 * @symbol __7BigGridP5ColorsP4TilePUsG4RectssUc InitTilemapLayerRendering
 * @symbol __7MidGridP5ColorsP4TilePUsG4RectsUcUcUc InitTilemapLayer16x16
 * @symbol __9SmallGridP5ColorsP4TilePUsG4RectsssUc InitTileLayerPrimitives
 */
#include "game.hh"

struct Color { u8 r, g, b; };
struct Tile { u16 tpage, clut; u8 u, v, semi, p7; };
struct DrMode { u32 p[2]; };
struct Sprt16 { u32 tag; u8 r, g, b, code; s16 x, y; u8 u, v; u16 clut; };
extern "C" {
void CatPrim(void *a, void *b);
void SetDrawTPage(void *p, s32 dfe, s32 dtd, s32 tpage);
void SetSprt16(void *p);
void SetSemiTrans(void *p, s32 on);
void SetShadeTex(void *p, s32 off);
void SetDrawOffset(void *p, u16 *xy);
void AddPrim(void *list, void *p);
void AddPrims(void *list, void *p0, void *p1);
}
/* The start of the main block: screen size, and the packet lists of the frame. */
struct DrawLists { u8 p00[0x70]; u32 *layers; };
struct Screen { s16 w, h; u8 p04[0xA080]; DrawLists *lists; u8 buffer; };
#define SCREEN ((Screen *)g_pBlbHeapBase)
struct DrOffset { u32 p[3]; };
static inline u8 Buffer() { return SCREEN->buffer; }
#define NEW_ARRAY(T, n) ((T *)AllocateFromHeap(g_pBlbHeapBase, sizeof(T), n, 0))
#define FREE_ARRAY(p) FreeFromHeap(g_pBlbHeapBase, p, 0, 0)

static inline void Queue(DrOffset &o) { AddPrim(SCREEN->lists->layers, &o); }

/* Large layers: only the tiles on screen exist, and are refilled on scrolling. */
struct BigGrid : Drawable {
    Sprt16 *sprites[2]; DrMode *modes[2];   /* 10, 18 */
    DrOffset reset[2], move[2]; Point seen[2];
    DrMode *first[2]; Sprt16 *last[2];      /* 58, 60 */
    Tile *tiles; u16 *map; Color *colors; Rect area; s16 wrapW, wrapH; u8 blend; /* 68 .. 80 */
    HEAP_DELETE
    BigGrid(Color *c, s16 z, Tile *t, u16 *m, Rect r, s16 w, s16 h, u8 f);
    virtual ~BigGrid();
    void ScrollX() asm("RenderTilemapHorizontalScroll");
    void ScrollY() asm("RenderTilemapVerticalScroll");
    void Queue() asm("SetupTilemapPrimitives");
    void Fill(u8 buffer, s16 px, s16 py, s16 col, s16 row, s16 mapX, s16 mapY, s16 cols, s16 rows) asm("RenderTilemapSprites16x16");
};
/* Middling layers: every tile exists, sorted by texture page. */
struct MidGrid : Drawable {
    DrMode *modes[2]; Sprt16 *sprites[2];   /* 10, 18 */
    DrOffset reset[2], move[2]; DrMode *first[2]; Sprt16 *last[2]; /* 50, 58 */
    Rect area; Color *colors; u8 wrapX, wrapY; /* 60 .. 6C */
    HEAP_DELETE
    MidGrid(Color *c, s16 z, Tile *t, u16 *m, Rect r, s16 count, u8 wx, u8 wy, u8 f);
    void Queue();
    void Draw() asm("RenderTilemapPrimitivesWithBounds");
    virtual ~MidGrid();
};
/* Small layers: every tile exists, chained by column or row. */
struct Chain { DrMode *head; void *tail; };
struct SmallGrid : Drawable {
    Sprt16 *sprites[2]; DrMode *modes[2];   /* 10, 18 */
    DrOffset reset[2], move[2], wrapped[2]; Chain *chains[2]; Rect area; Color *colors; s16 wrapW, wrapH; /* 68 .. 7E */
    HEAP_DELETE
    SmallGrid(Color *c, s16 z, Tile *t, u16 *m, Rect r, s16 count, s16 w, s16 h, u8 f);
    void Draw() asm("RenderTilemapWithWrapAround");
    /* Queues chains start .. start + n - 1, as far as the layer has them. */
    void Add(u8 b, s16 start, s16 n, s16 first, s16 count) {
        s16 i = start - first;
        s16 len = n;
        if (i < 0) {
            len = n + i;
            i = 0;
        }
        if (i + len > count) len = count - i;
        for (s16 k = i; k < i + len; k++) {
            Chain *c = &chains[b][k];
            if (c->head) AddPrims(SCREEN->lists->layers, c->head, c->tail);
        }
    }
    virtual ~SmallGrid();
};

BigGrid::BigGrid(Color *c, s16 depthKey, Tile *t, u16 *m, Rect r, s16 w, s16 h, u8 f) : Drawable(depthKey) {
    u8 rows = (SCREEN->h >> 4) + 1;
    blend = f;
    colors = c;
    tiles = t;
    map = m;
    area = r;
    wrapW = w;
    wrapH = h;
    s32 n = rows * 21;
    sprites[0] = NEW_ARRAY(Sprt16, n);
    sprites[1] = NEW_ARRAY(Sprt16, n);
    modes[0] = NEW_ARRAY(DrMode, n);
    modes[1] = NEW_ARRAY(DrMode, n);
    CatPrim(modes[0], sprites[0]);
    first[0] = modes[0];
    last[0] = sprites[0];
    s16 i;
    for (i = 1; i < rows * 21; i++) {
        CatPrim(last[0], &modes[0][i]);
        CatPrim(&modes[0][i], &sprites[0][i]);
        last[0] = &sprites[0][i];
    }
    CatPrim(modes[1], sprites[1]);
    first[1] = modes[1];
    last[1] = sprites[1];
    for (i = 1; i < rows * 21; i++) {
        CatPrim(last[1], &modes[1][i]);
        CatPrim(&modes[1][i], &sprites[1][i]);
        last[1] = &sprites[1][i];
    }
    Fill(0, 0, 0, 0, 0, 0, 0, 21, rows);
    Fill(1, 0, 0, 0, 0, 0, 0, 21, rows);
    if (wrapW && wrapW < 21) {
        Fill(0, wrapW << 4, 0, wrapW, 0, 0, 0, 21 - wrapW, rows);
        Fill(1, wrapW << 4, 0, wrapW, 0, 0, 0, 21 - wrapW, rows);
    }
    if (wrapH && wrapH < rows) {
        Fill(0, 0, wrapH << 4, 0, wrapH, 0, 0, 21, rows - wrapH);
        Fill(1, 0, wrapH << 4, 0, wrapH, 0, 0, 21, rows - wrapH);
    }
    seen[0].x = 0;
    seen[0].y = 0;
    seen[1].x = 0;
    seen[1].y = 0;
}

BigGrid::~BigGrid() {
    FREE_ARRAY(sprites[0]);
    FREE_ARRAY(sprites[1]);
    FREE_ARRAY(modes[0]);
    FREE_ARRAY(modes[1]);
}

/* Fills a block of the packet grid from the map. The packet grid is 21 tiles
 * wide and wraps in both directions. */
void BigGrid::Fill(u8 b, s16 px, s16 py, s16 col, s16 row, s16 mapX, s16 mapY, s16 cols, s16 rows) {
    u8 high = (SCREEN->h >> 4) + 1;
    s16 y = py;
    s16 line = row;
    s16 my = mapY;
    for (s16 j = 0; j < rows; j++) {
        s16 x = px;
        s16 c = col;
        s16 mx = mapX;
        for (s16 i = 0; i < cols; i++) {
            u8 skip = mx < area.l;
            if (mx >= area.l + area.r) skip = 1;
            if (my < area.t) skip = 1;
            if (my >= area.t + area.b) skip = 1;
            u16 *cell = &map[(mx - area.l) + (my - area.t) * area.r];
            if (!*cell) skip = 1;
            if (!skip) {
                s16 n = c + line * 21;
                DrMode *d = &modes[b][n];
                Sprt16 *s = &sprites[b][n];
                CatPrim(d, s);
                if (n == high * 21 - 1) last[b] = s;
                Tile *q = &tiles[*cell & 0xFFF];
                Color *k = &colors[*cell >> 12];
                SetSprt16(s);
                SetSemiTrans(s, q->semi);
                SetShadeTex(s, 0);
                s->r = k->r;
                s->g = k->g;
                s->b = k->b;
                s->x = x;
                s->y = y;
                s->u = q->u;
                s->v = q->v;
                s->clut = q->clut;
                SetDrawTPage(d, 0, 0, q->tpage | (blend << 5));
            } else {
                s16 n = c + line * 21;
                DrMode *d = &modes[b][n];
                if (n == high * 21 - 1) last[b] = (Sprt16 *)d;
                else CatPrim(d, &modes[b][n + 1]);
                ((u8 *)d)[3] = 0;
            }
            c++;
            if (c >= 21) c = 0;
            x += 16;
            mx++;
        }
        line++;
        if (line >= high) line = 0;
        y += 16;
        my++;
    }
}

/* The view moved sideways: refill the columns that came into view. */
void BigGrid::ScrollX() {
    u8 high = (SCREEN->h >> 4) + 1;
    if (!visible) return;
    u8 b = Buffer();
    s16 left = -drawX >> 4;
    s16 moved = left - seen[b].x;
    if (moved == 0) return;
    s16 n, mx;
    if (moved > 0) {
        n = moved;
        if (n > 21) n = 21;
        s16 past = n - 21;
        mx = left - past;
    } else {
        n = -moved;
        mx = left;
        if (n > 21) n = 21;
    }
    s16 my = -drawY >> 4;
    s16 px = mx << 4;
    s16 py = my << 4;
    s16 rows = high;
    s16 col = mx % 21;
    if (col < 0) col += 21;
    s16 row = my % high;
    if (row < 0) row += high;
    u8 splitX = 0;
    u8 splitY = 0;
    s16 w = n;
    s16 h = rows;
    if (wrapW) {
        mx = mx % wrapW;
        if (mx < 0) mx += wrapW;
        if (mx + n > wrapW) {
            w = wrapW - mx;
            splitX = 1;
        }
    }
    if (wrapH) {
        my = my % wrapH;
        if (my < 0) my += wrapH;
        if (my + h > wrapH) {
            h = wrapH - my;
            splitY = 1;
        }
    }
    Fill(b, px, py, col, row, mx, my, w, h);
    if (splitX) Fill(b, px + (w << 4), py, (col + w) % 21, row, 0, my, n - w, h);
    if (splitY) {
        Fill(b, px, py + (h << 4), col, (row + h) % high, mx, 0, w, rows - h);
        if (splitX) Fill(b, px + (w << 4), py + (h << 4), (col + w) % 21, (row + h) % high, 0, 0, n - w, rows - h);
    }
}

/* The view moved up or down: refill the rows that came into view. */
void BigGrid::ScrollY() {
    u8 high = (SCREEN->h >> 4) + 1;
    if (!visible) return;
    u8 b = Buffer();
    s16 top = -drawY >> 4;
    s16 moved = top - seen[b].y;
    if (moved == 0) return;
    s16 rows, my;
    if (moved > 0) {
        rows = moved;
        if (rows > high) rows = high;
        my = high + top - rows;
    } else {
        rows = -moved;
        my = top;
        if (rows > high) rows = high;
    }
    s16 mx = -drawX >> 4;
    s16 px = mx << 4;
    s16 py = my << 4;
    s16 n = 21;
    s16 col = mx % 21;
    if (col < 0) col += 21;
    s16 row = my % high;
    if (row < 0) row += high;
    u8 splitX = 0;
    u8 splitY = 0;
    s16 w = n;
    s16 h = rows;
    if (wrapW) {
        mx = mx % wrapW;
        if (mx < 0) mx += wrapW;
        if (mx + n > wrapW) {
            w = wrapW - mx;
            splitX = 1;
        }
    }
    if (wrapH) {
        my = my % wrapH;
        if (my < 0) my += wrapH;
        if (my + h > wrapH) {
            h = wrapH - my;
            splitY = 1;
        }
    }
    Fill(b, px, py, col, row, mx, my, w, h);
    if (splitX) Fill(b, px + (w << 4), py, (col + w) % 21, row, 0, my, n - w, h);
    if (splitY) {
        Fill(b, px, py + (h << 4), col, (row + h) % high, mx, 0, w, rows - h);
        if (splitX) Fill(b, px + (w << 4), py + (h << 4), (col + w) % 21, (row + h) % high, 0, 0, n - w, rows - h);
    }
}

void BigGrid::Queue() {
    s32 b = SCREEN->buffer;
    u16 xy[2];
    xy[0] = 0;
    xy[1] = b << 8;
    SetDrawOffset(&reset[b], xy);
    ::Queue(reset[b]);
    AddPrims(SCREEN->lists->layers, first[b], last[b]);
    if (drawX < 0) xy[0] = drawX - 0x8000;
    else xy[0] = drawX;
    if (drawY + (b << 8) < 0) xy[1] = drawY + ((b << 8) - 0x8000);
    else xy[1] = drawY + (b << 8);
    SetDrawOffset(&move[b], xy);
    ::Queue(move[b]);
}

MidGrid::MidGrid(Color *c, s16 depthKey, Tile *t, u16 *m, Rect r, s16 count, u8 wx, u8 wy, u8 f) : Drawable(depthKey) {
    colors = c;
    wrapX = wx;
    wrapY = wy;
    area = r;
    modes[0] = NEW_ARRAY(DrMode, 44);
    modes[1] = NEW_ARRAY(DrMode, 44);
    s16 i;
    for (i = 0; i < 44; i++) {
        u16 bank = i / 22 << 7;
        u16 m = i % 11;
        u16 page = m + 5;
        if ((s16)(i % 22) >= 11) page = m + 21;
        s32 mode = bank + page + (f << 5);
        SetDrawTPage(&modes[0][i], 0, 0, mode);
        SetDrawTPage(&modes[1][i], 0, 0, mode);
    }
    sprites[0] = NEW_ARRAY(Sprt16, count);
    sprites[1] = NEW_ARRAY(Sprt16, count);
    u16 left = area.l << 4;
    u16 top = area.t << 4;
    for (u8 b = 0; b < 2; b++) {
        DrMode *head[44];
        Sprt16 *tail[44];
        for (s16 j = 0; j < 44; j++) head[j] = 0;
        u16 *cell = m;
        Sprt16 *s = sprites[b];
        u16 y = top;
        for (s16 row = 0; row < area.b; row++, y += 16) {
            u16 x = left;
            for (s16 col = 0; col < area.r; x += 16, col++) {
                u16 n = *cell;
                if (n) {
                    Tile *q = &t[n & 0xFFF];
                    Color *k = &colors[n >> 12];
                    SetSprt16(s);
                    SetSemiTrans(s, q->semi);
                    SetShadeTex(s, 0);
                    s->r = k->r;
                    s->g = k->g;
                    s->b = k->b;
                    s->x = x;
                    s->y = y;
                    s->u = q->u;
                    s->v = q->v;
                    s->clut = q->clut;
                    u32 bank = ((q->tpage & 0x180) >> 7) * 22 + 0xFFFB;
                    u16 at = bank + (q->tpage & 0xF);
                    if ((q->tpage & 0x1F) >= 16) at = at + 11;
                    s16 slot = at;
                    if (!head[(u16)slot]) {
                        CatPrim(&modes[b][(u16)slot], s);
                        head[(u16)slot] = &modes[b][(u16)slot];
                        tail[(u16)slot] = s;
                    } else {
                        CatPrim(tail[(u16)slot], s);
                        tail[(u16)slot] = s;
                    }
                    s++;
                }
                cell++;
            }
        }
        first[b] = 0;
        DrMode **o;
        for (s16 j = 0; j < 44; j++) {
            o = (DrMode **)(j * 4 + (s32)head);
            if (*o) {
                if (!first[b]) first[b] = *o;
                else CatPrim(last[b], *o);
                last[b] = (Sprt16 *)o[44];
            }
        }
    }
}

MidGrid::~MidGrid() {
    FREE_ARRAY(modes[0]);
    FREE_ARRAY(modes[1]);
    FREE_ARRAY(sprites[0]);
    FREE_ARRAY(sprites[1]);
}

inline void MidGrid::Queue() {
    s32 b = SCREEN->buffer;
    u16 xy[2];
    xy[0] = 0;
    xy[1] = b << 8;
    SetDrawOffset(&reset[b], xy);
    ::Queue(reset[b]);
    AddPrims(SCREEN->lists->layers, first[b], last[b]);
    if (drawX < 0) xy[0] = drawX - 0x8000;
    else xy[0] = drawX;
    if (drawY + (b << 8) < 0) xy[1] = drawY + ((b << 8) - 0x8000);
    else xy[1] = drawY + (b << 8);
    SetDrawOffset(&move[b], xy);
    ::Queue(move[b]);
}

void MidGrid::Draw() {
    if (!wrapX) {
        if (-drawX >> 4 >= area.l + area.r) return;
        if (-drawX + SCREEN->w - 1 >> 4 < area.l) return;
    }
    if (!wrapY) {
        if (-drawY >> 4 >= area.t + area.b) return;
        if (-drawY + SCREEN->h - 1 >> 4 < area.t) return;
    }
    do { Queue(); } while (0);
}

SmallGrid::SmallGrid(Color *c, s16 depthKey, Tile *t, u16 *m, Rect r, s16 count, s16 w, s16 h, u8 f) : Drawable(depthKey) {
    colors = c;
    wrapW = w;
    wrapH = h;
    area = r;
    sprites[0] = NEW_ARRAY(Sprt16, count);
    sprites[1] = NEW_ARRAY(Sprt16, count);
    modes[0] = NEW_ARRAY(DrMode, count);
    modes[1] = NEW_ARRAY(DrMode, count);
    s16 n = wrapW ? area.r : area.b;
    chains[0] = NEW_ARRAY(Chain, n);
    chains[1] = NEW_ARRAY(Chain, n);
    for (s16 i = 0; i < n; i++) {
        chains[0][i].head = 0;
        chains[1][i].head = 0;
    }
    u16 *cell;
    u16 left = area.l << 4;
    u16 top = area.t << 4;
    for (u8 b = 0; b < 2; b++) {
        cell = m;
        Sprt16 *s = sprites[b];
        DrMode *d = modes[b];
        u16 y = top;
        for (s16 row = 0; row < area.b; row++, y += 16) {
            u16 x = left;
            for (s16 col = 0; col < area.r; x += 16, col++) {
                u16 v = *cell;
                if (v) {
                    Tile *q = &t[v & 0xFFF];
                    Color *k = &colors[v >> 12];
                    SetSprt16(s);
                    SetSemiTrans(s, q->semi);
                    SetShadeTex(s, 0);
                    s->r = k->r;
                    s->g = k->g;
                    s->b = k->b;
                    s->x = x;
                    s->y = y;
                    s->u = q->u;
                    s->v = q->v;
                    s->clut = q->clut;
                    SetDrawTPage(d, 0, 0, q->tpage | (f << 5));
                    u16 line = row;
                    if (wrapW) line = col;
                    Chain *h = &chains[b][line];
                    if (!h->head) {
                        h->head = d;
                        h->tail = d;
                    } else {
                        CatPrim(h->tail, d);
                        h->tail = d;
                    }
                    CatPrim(h->tail, s);
                    h->tail = s;
                    s++;
                    d++;
                }
                cell++;
            }
        }
    }
}

void SmallGrid::Draw() {
    if (!wrapW) {
        if (-drawX >> 4 >= area.l + area.r) return;
        if (-drawX + SCREEN->w - 1 >> 4 < area.l) return;
    }
    if (!wrapH) {
        if (-drawY >> 4 >= area.t + area.b) return;
        if (-drawY + SCREEN->h - 1 >> 4 < area.t) return;
    }
    u8 b = Buffer();
    u16 xy[2];
    xy[0] = 0;
    s32 top = b << 8;
    xy[1] = top;
    SetDrawOffset(&reset[b], xy);
    ::Queue(reset[b]);
    u8 split = 0;
    u8 high = (SCREEN->h >> 4) + 1;
    s16 start, n, first, count;
    if (wrapW) {
        if (drawX < 0) start = (-drawX >> 4) % wrapW;
        else start = wrapW - (drawX + 15 >> 4) % wrapW;
        n = 21;
        if (start + n > wrapW) {
            n = wrapW - start;
            split = 1;
        }
        s16 x = -((-drawX & 0xF) + (start << 4));
        if (x < 0) xy[0] = x - 0x8000;
        else xy[0] = x;
        s32 base = b << 8;
        if (drawY + base < 0) xy[1] = drawY + (base - 0x8000);
        else xy[1] = drawY + base;
        first = area.l;
        count = area.r;
    } else {
        if (drawY < 0) start = (-drawY >> 4) % wrapH;
        else start = wrapH - (drawY + 15 >> 4) % wrapH;
        n = high;
        if (n + start > wrapH) {
            n = wrapH - start;
            split = 1;
        }
        if (drawX < 0) xy[0] = drawX - 0x8000;
        else xy[0] = drawX;
        s16 y = -((-drawY & 0xF) + (start << 4));
        s32 low = y;
        s32 base = b << 8;
        if (low + base < 0) xy[1] = y + (base - 0x8000);
        else xy[1] = y + base;
        first = area.t;
        count = area.b;
    }
    Add(b, start, n, first, count);
    SetDrawOffset(&move[b], xy);
    ::Queue(move[b]);
    if (split) {
        start = 0;
        if (wrapW) {
            s16 x = (n << 4) - (-drawX & 0xF);
            n = 21 - n;
            if (x < 0) xy[0] = x - 0x8000;
            else xy[0] = x;
        } else {
            s16 y = (n << 4) - (-drawY & 0xF);
            n = high - n;
            s32 base = b << 8;
            if (y + base < 0) xy[1] = y + (base - 0x8000);
            else xy[1] = y + base;
        }
        Add(b, start, n, first, count);
        SetDrawOffset(&wrapped[b], xy);
        ::Queue(wrapped[b]);
    }
}

SmallGrid::~SmallGrid() {
    FREE_ARRAY(sprites[0]);
    FREE_ARRAY(sprites[1]);
    FREE_ARRAY(modes[0]);
    FREE_ARRAY(modes[1]);
    FREE_ARRAY(chains[0]);
    FREE_ARRAY(chains[1]);
}
