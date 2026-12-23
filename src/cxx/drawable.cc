/*
 * Things on the drawing list: sprites, the three kinds of tile grid, and lists
 * of plain shapes. A grid builds its packets once, in two copies (one for each
 * screen buffer), and moves as a whole.
 */
#include "layers.hh"
#include "screen.hh"
#include "shapes.hh"

extern "C" void LoadImage(VramRect *r, void *pixels);
extern "C" void LoadClut(void *colours, s32 x, s32 y);
#define NEW_ARRAY(T, n) ((T *)AllocateFromHeap(g_pBlbHeapBase, sizeof(T), n, 0))
#define FREE_ARRAY(p) FreeFromHeap(g_pBlbHeapBase, p, 0, 0)

extern "C" {
void *memcpy(void *to, const void *from, u32 n);
}
#define AT(a, i) ((DrOffset *)((i) * 12 + (u32)this + a))

Drawable::Drawable(s16 depthKey) {
    z = depthKey;
    drawX = 0;
    drawY = 0;
    width = 0;
    height = 0;
    visible = 1;
}

/* A sprite with its own piece of video memory. */
SpriteContext::SpriteContext(s16 depthKey, s16 w, s16 h, u8 bits) : Drawable(depthKey) {
    SetColour(0x40, 0x40, 0x40);
    seeThrough = 0;
    ghost = 0;
    ownsAny = 1;
    width = w;
    height = h;
    shaded = 1;
    depth = bits;
    sx = 0x10000;
    sy = 0x10000;
    angle = 0;
    pivotX = 0;
    pivotY = 0;
    ownsVram = g_pBlbHeapBase->TakeTexture(&vram, depth, w, h);
    if (ownsVram) {
        SetBlend(0);
        if (depth == 0) texU = (vram.x & 0x3F) << 2;
        else if (depth == 1) texU = (vram.x & 0x3F) << 1;
        else texU = vram.x & 0x3F;
        texV = vram.y;
    }
    if (depth != 2 && g_pBlbHeapBase->TakePalette(&clut, depth)) clutUsed = GetClut(clut.x, clut.y);
    else clutUsed = 0;
}

SpriteContext::SpriteContext(s16 depthKey) : Drawable(depthKey) {
    SetColour(0x40, 0x40, 0x40);
    seeThrough = 0;
    ghost = 0;
    ownsAny = 0;
    width = 0;
    height = 0;
    depth = 0;
    shaded = 1;
    sx = 0x10000;
    sy = 0x10000;
    angle = 0;
    pivotX = 0;
    pivotY = 0;
    ownsVram = 0;
    tpage = 0;
    texU = 0;
    texV = 0;
}

SpriteContext::~SpriteContext() {
    if (ownsAny) {
        if (ownsVram) g_pBlbHeapBase->FreeTexture(vram);
        if (clutUsed) g_pBlbHeapBase->FreePalette(&clut);
    }
}

/* An unscaled, unturned sprite is one plain packet; anything else is a quad. */
void SpriteContext::Draw() {
    if (!ownsVram) return;
    if (!visible) return;
    if (!width) return;
    if (!height) return;
    if (sx == 0x10000 && sy == 0x10000 && !angle) {
        if (drawX > SCREEN->w) return;
        if (drawY > SCREEN->h) return;
        if (drawX + width < 0) return;
        if (drawY + height < 0) return;
        Sprt *s = g_pBlbHeapBase->NewSprite();
        SetSprt(s);
        s->r0 = r;
        s->g0 = g;
        s->b0 = b;
        SetShadeTex(s, !shaded);
        SetSemiTrans(s, seeThrough || ghost);
        s->w = width;
        s->h = height;
        s->x0 = drawX;
        s->y0 = drawY;
        s->u0 = texU;
        s->v0 = texV;
        s->clut = clutUsed;
        ADD(s);
        DrMode *m = g_pBlbHeapBase->NewMode();
        SetDrawTPage(m, 0, 0, tpage);
        ADD(m);
    } else {
        s16 w = width * sx >> 16;
        s16 h = height * sy >> 16;
        s16 du = 0;
        s16 dv = 0;
        if (drawX - 0x200 > SCREEN->w) return;
        if (drawY - 0x200 > SCREEN->h) return;
        if (drawX + w + 0x200 < 0) return;
        if (drawY + h + 0x200 < 0) return;
        PolyFT4 *p = g_pBlbHeapBase->NewTexturedQuad();
        SetPolyFT4(p);
        p->r0 = r;
        p->g0 = g;
        p->b0 = b;
        SetShadeTex(p, !shaded);
        SetSemiTrans(p, seeThrough || ghost);
        if (!angle) {
            s16 right = w + 1;
            s16 bottom = h + 1;
            p->x0 = drawX + 1;
            p->y0 = drawY + 1;
            p->x1 = drawX + right;
            p->y1 = drawY + 1;
            p->x2 = drawX + 1;
            p->y2 = drawY + bottom;
            p->x3 = drawX + right;
            p->y3 = drawY + bottom;
            if (sx > 0x1FFFF) du = -1;
            if (sy > 0x1FFFF) dv = -1;
        } else {
            Matrix m = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, { 0, 0, 0 } };
            SetTransMatrix(&m);
            RotMatrixZ(angle, &m);
            SetRotMatrix(&m);
            ShortVector v[4];
            v[0].x = drawX - pivotX;
            v[0].y = drawY - pivotY;
            v[0].z = 0;
            v[1].x = drawX + w - pivotX;
            v[1].y = drawY - pivotY;
            v[1].z = 0;
            v[2].x = drawX - pivotX;
            v[2].y = drawY + h - pivotY;
            v[2].z = 0;
            v[3].x = drawX + w - pivotX;
            v[3].y = drawY + h - pivotY;
            v[3].z = 0;
            Vector o0;
            s32 flag;
            RotTrans(&v[0], &o0, &flag);
            Vector o1;
            RotTrans(&v[1], &o1, &flag);
            Vector o2;
            RotTrans(&v[2], &o2, &flag);
            Vector o3;
            RotTrans(&v[3], &o3, &flag);
            p->x0 = pivotX + o0.x;
            p->y0 = pivotY + o0.y;
            p->x1 = pivotX + o1.x;
            p->y1 = pivotY + o1.y;
            p->x2 = pivotX + o2.x;
            p->y2 = pivotY + o2.y;
            p->x3 = pivotX + o3.x;
            p->y3 = pivotY + o3.y;
            du = -1;
            dv = -1;
        }
        p->u0 = texU;
        p->v0 = texV;
        p->u1 = texU + (width + du);
        p->v1 = texV;
        p->u2 = texU;
        p->v2 = texV + (height + dv);
        p->u3 = texU + (width + du);
        p->v3 = texV + (height + dv);
        p->clut = clutUsed;
        p->tpage = tpage;
        ADD(p);
    }
}

void SpriteContext::UploadPixels(void *pixels) {
    if (ownsVram) {
        VramRect r;
        s32 w;
        r.x = vram.x;
        r.y = vram.y;
        if (depth == 0) w = (width + 1) >> 2;
        else if (depth == 1) w = (width + 1) >> 1;
        else w = (u16)width;
        r.w = (w + 1) & 0xFFFE;
        r.h = height;
        LoadImage(&r, pixels);
    }
}
void SpriteContext::UploadPalette(void *palette) {
    if (!clutUsed) return;
    if (depth == 2) return;
    u16 *shown = (u16 *)palette;
    if (ghost) {                           /* every colour but the first see-through */
        u16 n = depth == 0 ? 16 : 256;
        shown = (u16 *)AllocateFromHeap(g_pBlbHeapBase, 2, n, 0);
        shown[0] = ((u16 *)palette)[0];
        for (u16 i = 1; i < n; i++) shown[i] = ((u16 *)palette)[i] | 0x8000;
    }
    if (depth == 0) {
        VramRect r;
        r.x = clut.x;
        r.y = clut.y;
        r.w = 16;
        r.h = 1;
        LoadImage(&r, shown);
    } else {
        LoadClut(shown, clut.x, clut.y);
    }
    if (ghost) {
        DrawSync(0);
        FreeFromHeap(g_pBlbHeapBase, shown, 0, 0);
    }
}

static inline void Queue(DrOffset &o) { ADD(&o); }
static inline void Queue(MidGrid *const g) {
    s32 b = SCREEN->buffer;
    u16 xy[2];
    xy[0] = 0;
    xy[1] = b << 8;
    SetDrawOffset(&g->reset[b], xy);
    Queue(g->reset[b]);
    AddPrims(SCREEN->frame->ot, g->first[b], g->last[b]);
    if (g->drawX < 0) xy[0] = g->drawX - 0x8000;
    else xy[0] = g->drawX;
    if (g->drawY + (b << 8) < 0) xy[1] = g->drawY + ((b << 8) - 0x8000);
    else xy[1] = g->drawY + (b << 8);
    SetDrawOffset(&g->move[b], xy);
    Queue(g->move[b]);
}

/* Queues chains start .. start + n - 1, as far as the layer has them. */
static inline void Add(SmallGrid *const g, u8 b, s16 start, s16 n, s16 first, s16 count) {
    s16 i = start - first;
    s16 len = n;
    if (i < 0) {
        len = n + i;
        i = 0;
    }
    if (i + len > count) len = count - i;
    for (s16 k = i; k < i + len; k++) {
        Chain *c = &g->chains[b][k];
        if (c->head) AddPrims(SCREEN->frame->ot, c->head, c->tail);
    }
}

BigGrid::BigGrid(Color *c, s16 depthKey, TileInfo *t, u16 *m, Rect r, s16 w, s16 h, u8 f) : Drawable(depthKey) {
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

void BigGrid::Draw() {
    ScrollX();
    ScrollY();
    Queue();
    u8 n = SCREEN->buffer;
    seen[n].x = -drawX >> 4;
    seen[n].y = -drawY >> 4;
}

static inline u8 Buffer() { return SCREEN->buffer; }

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
    AddPrims(SCREEN->frame->ot, first[b], last[b]);
    if (drawX < 0) xy[0] = drawX - 0x8000;
    else xy[0] = drawX;
    if (drawY + (b << 8) < 0) xy[1] = drawY + ((b << 8) - 0x8000);
    else xy[1] = drawY + (b << 8);
    SetDrawOffset(&move[b], xy);
    ::Queue(move[b]);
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
                TileInfo *q = &tiles[*cell & 0xFFF];
                Color *k = &colors[*cell >> 12];
                SetSprt16(s);
                SetSemiTrans(s, q->semi);
                SetShadeTex(s, 0);
                s->r0 = k->r;
                s->g0 = k->g;
                s->b0 = k->b;
                s->x0 = x;
                s->y0 = y;
                s->u0 = q->u;
                s->v0 = q->v;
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

MidGrid::MidGrid(Color *c, s16 depthKey, TileInfo *t, u16 *m, Rect r, s16 count, u8 wx, u8 wy, u8 f) : Drawable(depthKey) {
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
                    TileInfo *q = &t[n & 0xFFF];
                    Color *k = &colors[n >> 12];
                    SetSprt16(s);
                    SetSemiTrans(s, q->semi);
                    SetShadeTex(s, 0);
                    s->r0 = k->r;
                    s->g0 = k->g;
                    s->b0 = k->b;
                    s->x0 = x;
                    s->y0 = y;
                    s->u0 = q->u;
                    s->v0 = q->v;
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

void MidGrid::Draw() {
    if (!wrapX) {
        if (-drawX >> 4 >= area.l + area.r) return;
        if (-drawX + SCREEN->w - 1 >> 4 < area.l) return;
    }
    if (!wrapY) {
        if (-drawY >> 4 >= area.t + area.b) return;
        if (-drawY + SCREEN->h - 1 >> 4 < area.t) return;
    }
    do { Queue(this); } while (0);
}

SmallGrid::SmallGrid(Color *c, s16 depthKey, TileInfo *t, u16 *m, Rect r, s16 count, s16 w, s16 h, u8 f) : Drawable(depthKey) {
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
                    TileInfo *q = &t[v & 0xFFF];
                    Color *k = &colors[v >> 12];
                    SetSprt16(s);
                    SetSemiTrans(s, q->semi);
                    SetShadeTex(s, 0);
                    s->r0 = k->r;
                    s->g0 = k->g;
                    s->b0 = k->b;
                    s->x0 = x;
                    s->y0 = y;
                    s->u0 = q->u;
                    s->v0 = q->v;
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

SmallGrid::~SmallGrid() {
    FREE_ARRAY(sprites[0]);
    FREE_ARRAY(sprites[1]);
    FREE_ARRAY(modes[0]);
    FREE_ARRAY(modes[1]);
    FREE_ARRAY(chains[0]);
    FREE_ARRAY(chains[1]);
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
    Add(this, b, start, n, first, count);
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
        Add(this, b, start, n, first, count);
        SetDrawOffset(&wrapped[b], xy);
        ::Queue(wrapped[b]);
    }
}

ShapeList::ShapeList(s16 z) : Drawable(z) {
    shapes = 0;
    blend = 0;
}
static inline u8 Same(s32 v) { return v; }
void ShapeList::Draw() {
    if (visible) {
        Point at;
        s32 page = SCREEN->buffer;
        u8 buffer = Same(page);
        at.x = 0;
        at.y = page << 8;
        SetDrawOffset(&after[page], &at);
        ADD(AT(0x14, page));
        for (u16 i = 0; shapes && shapes[i]; i++) {
            Packet *p;
            switch (((Packet *)shapes[i])->code & 0xFC) {
            case 0x20:
                p = (Packet *)g_pBlbHeapBase->NewTriangle();
                memcpy(p, shapes[i], 20);
                ADD(p);
                break;
            case 0x28:
                p = (Packet *)g_pBlbHeapBase->NewQuad();
                memcpy(p, shapes[i], 24);
                ADD(p);
                break;
            case 0x30:
                p = (Packet *)g_pBlbHeapBase->NewShadedTriangle();
                memcpy(p, shapes[i], 28);
                ADD(p);
                break;
            case 0x38:
                p = (Packet *)g_pBlbHeapBase->NewShadedQuad();
                memcpy(p, shapes[i], 36);
                ADD(p);
                break;
            }
        }
        if (drawX < 0) at.x = drawX - 0x8000;
        else at.x = drawX;
        u32 down = buffer << 8;
        if ((s32)(drawY + down) < 0) { s32 to = down - 0x8000; at.y = drawY + to; }
        else at.y = drawY + down;
        SetDrawOffset(&before[buffer], &at);
        ADD(AT(0x2C, buffer));
        DrMode *m = &mode[buffer];
        SetDrawTPage(m, 0, 0, (u16)GetTPage(0, blend, 0, 0));
        ADD(m);
    }
}
