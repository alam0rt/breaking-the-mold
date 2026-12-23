/*
 * The screen, and what is shared out from the main block: the two buffers drawn
 * to in turn, this frame's drawing packets, texture memory, palettes and the
 * game's own heap. There is one Screen, and g_pBlbHeapBase points to it.
 *
 * Texture memory is cut into columns; each column is a chain of slots, and a slot
 * marks which of its sixteen rows are taken. A palette block holds sixteen
 * palettes, one bit each. The heap is a list of free runs of 16-byte units, kept
 * in address order; the first word of what is handed out holds its size.
 */
#include "screen.hh"

Screen theScreen asm("D_800907EC");
extern "C" Screen *g_pBlbHeapBase = &theScreen;
extern "C" u16 g_GameFlags = 0;
extern "C" u8 g_FrameReady = 0;
extern "C" u8 g_SwapInFlight = 0;
extern "C" s32 GetFrameReadyFlag();
extern "C" s32 VSyncCallback(void (*f)());
extern "C" {
 void ResetGraph(s32 mode); 
void SetGraphDebug(s32 level); 
}
extern "C" void SetDefDrawEnv(DrawEnv *e, s32 x, s32 y, s32 w, s32 h);
extern "C" void SetDefDispEnv(DispEnv *e, s32 x, s32 y, s32 w, s32 h);
extern "C" u32 *FntFlush(s32 id);
extern "C" s32 VSync(s32 mode);
extern "C" void SetVideoMode(s32 mode);
extern "C" void builtin_delete(void *p);
extern "C" {
 s32 VSync(s32 mode); 
void PutDispEnv(DispEnv *e); 
void PutDrawEnv(DrawEnv *e); 
void DrawOTag(u32 *ot); 
}
#define TAKE(T, pool, size) \
    FrameBuffer *f = frame; \
    s16 n = f->pool.used; \
    if (n == size) return 0; \
    f->pool.used = n + 1; \
    u8 *items = (u8 *)f->pool.items; \
    return (T *)(items + n * sizeof(T));
/* Where the palettes go: two blocks for pictures of 256 colours, which are kept
   for good, and the first for those of 16. */
PaletteBlock paletteBlocks[3] asm("D_8009AE40") = {
    { 7, 0, 0, { 0x300, 0 } }, { 7, 0, 0, { 0x200, 0 } }, { 6, 0, 0, { 0x1F0, 0 } }
};

/* Runs at every screen refresh. */
extern "C" void TriggerBufferSwapIfReady() {
    if (g_FrameReady && !g_SwapInFlight) {
        g_SwapInFlight = 1;
        g_FrameReady = 0;
        g_pBlbHeapBase->Swap();
    }
}
/* Returns its argument. Nothing calls it. */
extern "C" void *Screen_Init(void *p) { return p; }

extern "C" void SsUtReverbOn(void) { SetVideoMode(1); }
void Screen::Init() {
    work = (u8 *)((GetFrameReadyFlag() + 15) & ~15);
    ResetGraph(0);
    SetGraphDebug(0);
    VSyncCallback(TriggerBufferSwapIfReady);
    w = 320;
    h = 256;
    SetDefDrawEnv(&frames[0].draw, 0, 0, w, 256);
    SetDefDrawEnv(&frames[1].draw, 0, 256, w, h);
    SetDefDispEnv(&frames[0].disp, 0, 256, w, h);
    SetDefDispEnv(&frames[1].disp, 0, 0, w, h);
    frames[0].disp.screen.y = 24;
    frames[1].disp.screen.y = 24;
    frames[0].disp.screen.x = 0;
    frames[1].disp.screen.x = 0;
    frames[0].disp.screen.w = 0;
    frames[1].disp.screen.w = 0;
    frames[0].disp.screen.h = h;
    frames[1].disp.screen.h = h;
    frames[0].draw.isbg = 1;
    frames[0].draw.r0 = 0;
    frames[0].draw.g0 = 0;
    frames[0].draw.b0 = 0;
    frames[1].draw.isbg = 1;
    frames[1].draw.r0 = 0;
    frames[1].draw.g0 = 0;
    frames[1].draw.b0 = 0;
    buffer = 0;
    frame = &frames[0];
    ClearOTag(frames[0].ot, 1);
    frame->sprites.used = 0;
    frame->modes.used = 0;
    frame->quadsTextured.used = 0;
    frame->triangles.used = 0;
    frame->quads.used = 0;
    frame->trianglesShaded.used = 0;
    frame->quadsShaded.used = 0;
    nextCell = 0;
    rows = 16;
    SetTexturePages(0, 1);
    swapped = 0;
    Swap();
    Swap();
}
extern "C" void ConditionalFreeMemory(void *p, s32 flags) { if (flags & 1) builtin_delete(p); }
void Screen::ClearLists() {
    g_FrameReady = 0;
    g_SwapInFlight = 1;
    ClearOTag(frames[0].ot, 1);
    ClearOTag(frames[1].ot, 1);
}
extern "C" void FlushDebugFontAndEndFrame(Screen *) {
    FntFlush(-1);
    g_FrameReady = 1;
    g_SwapInFlight = 0;
}
extern "C" void WaitForVBlankIfNeeded(Screen *) { if (!g_SwapInFlight) VSync(0); }
void Screen::Swap() {
    g_SwapInFlight = 1;
    s32 now = VSync(-1);
    PutDispEnv(&frame->disp);
    PutDrawEnv(&frame->draw);
    DrawOTag(frame->ot);
    buffer = (buffer + 1) & 1;
    frame = &frames[buffer];
    ClearOTag(frame->ot, 1);
    frame->sprites.used = 0;
    frame->modes.used = 0;
    frame->quadsTextured.used = 0;
    frame->triangles.used = 0;
    frame->quads.used = 0;
    frame->trianglesShaded.used = 0;
    frame->quadsShaded.used = 0;
    swapped = now;
}
Sprt *Screen::NewSprite() { TAKE(Sprt, sprites, 200) }
DrMode *Screen::NewMode() { TAKE(DrMode, modes, 200) }
PolyFT4 *Screen::NewTexturedQuad() { TAKE(PolyFT4, quadsTextured, 100) }
PolyF3 *Screen::NewTriangle() { TAKE(PolyF3, triangles, 100) }
PolyF4 *Screen::NewQuad() { TAKE(PolyF4, quads, 100) }
PolyG3 *Screen::NewShadedTriangle() { TAKE(PolyG3, trianglesShaded, 100) }
PolyG4 *Screen::NewShadedQuad() { TAKE(PolyG4, quadsShaded, 100) }
static inline s32 Cells(s32 v) { return (v + 15) / 16; }
u8 Screen::TakeTexture(VramRect *r, u8 depth, s16 w, s16 h) {
    Point at;
    if (depth == 0) r->w = (((w + 1) >> 2) + 1) & ~1;
    else if (depth == 1) r->w = (((w + 1) >> 1) + 1) & ~1;
    else r->w = (w + 1) & ~1;
    r->h = h;
    u8 across = Cells(r->w * 2);
    u8 down = Cells(h);
    u8 found = TakeColumns(&at, across, down);
    if (!found) {
        found = TakeAligned(&at, across, down, depth);
        if (!found) {
            u8 most = WidestSlot();
            for (u8 n = across + 1; n <= most && !found; n++) found = TakeColumns(&at, n, down);
        }
    }
    if (found) {
        r->x = (u16)this->w + (u16)at.x * 8;
        r->y = (u16)at.y * 16 + 256;
        return 1;
    }
    return 0;
}

void Screen::FreeTexture(VramRect r) {
    u8 rows = (r.h + 15) / 16;
    Point at;
    at.x = (r.x - w) >> 3;
    at.y = (r.y - 256) >> 4;
    FreeColumns(at, rows);
}
void Screen::SetTexturePages(u8 upper, u8 lower) {
    u8 n = 0;
    s16 y = 0xF0;
    rowsTotal = (upper + lower) * 32;
    rowsTotalBig = (upper + lower) * 16;
    rowsBig = 0;
    rowsSmall = 0;
    for (u8 i = 0; i < upper; i++) {
        for (u8 j = 0; j < 3; j++) {
            palettes[n] = paletteBlocks[j];
            palettes[n].at.y = y;
            n++;
        }
        y -= 16;
    }
    y = 0x1F0;
    for (u8 i = 0; i < lower; i++) {
        for (u8 j = 0; j < 3; j++) {
            palettes[n] = paletteBlocks[j];
            palettes[n].at.y = y;
            n++;
        }
        y -= 16;
    }
    for (s16 k = n; k < 12; k++) {
        palettes[k].flags = 0;
        palettes[k].used = 0;
    }
    rows = 16 - lower;
    InitSlots();
}
u8 Screen::TakePalette(Point *at, u8 depth) {
    PaletteBlock *b = palettes;
    for (s16 i = 0; i < 12; b++, i++) {
        if ((b->flags & 2) && (b->flags & 1) == depth && b->used < 0xFFFF) {
            u16 bit = 1;
            for (s16 row = 0; row < 16; row++) {
                if (!(bit & b->used)) {
                    b->used |= bit;
                    *at = b->at;
                    at->y += row;
                    if (depth == 1) rowsBig++;
                    else rowsSmall++;
                    return 1;
                }
                bit <<= 1;
            }
        }
    }
    b = palettes;
    for (s16 i = 0; i < 12; b++, i++) {
        if (!(b->flags & 2)) {
            VramRect r;
            if (TakeTexture(&r, 2, depth == 1 ? 256 : 16, 16)) {
                b->flags = depth | 2;
                b->used = 1;
                b->at.x = r.x;
                b->at.y = r.y;
                *at = b->at;
                if (depth == 1) rowsBig++;
                else rowsSmall++;
                return 1;
            }
        }
    }
    return 0;
}
static inline void SetRect(VramRect *r, s16 x, s16 y, s16 w, s16 h) { r->x = x; r->y = y; r->w = w; r->h = h; }
/* Give one row back; the block goes with its last row unless it is kept. */
void Screen::FreePalette(Point *at) {
    PaletteBlock *b = palettes;
    for (s16 i = 0; i < 12; b++, i++) {
        if ((b->flags & 2) && b->at.x == at->x && b->at.y == (s16)(at->y & 0xFFF0)) {
            u16 bit = 1 << (at->y - b->at.y);
            if (b->used & bit) {
                if (b->flags & 1) rowsBig--;
                else rowsSmall--;
            }
            b->used &= ~bit;
            if (b->used == 0 && !(b->flags & 4)) {
                VramRect r;
                SetRect(&r, b->at.x, b->at.y, b->flags & 1 ? 256 : 16, 16);
                FreeTexture(r);
                b->flags = 0;
                return;
            }
        }
    }
}
void Screen::RecyclePalettes() {
    rowsBig = 0;
    rowsSmall = 0;
    PaletteBlock *p = palettes;
    for (s16 i = 0; i < 12; p++, i++) {
        if (p->flags & 2) {
            p->used = 0;
            if (!(p->flags & 4)) {
                VramRect r(p->at.x, p->at.y, p->flags & 1 ? 256 : 16, 16);
                FreeTexture(r);
                p->flags = 0;
                break;
            }
        }
    }
}
s16 Screen::TakeTile(Point *at, u8 deep) {
    s16 n = nextCell;
    s32 all = n;
    s32 q = all / 176;
    u8 col = all % 176;
    u8 row = q;
    u8 bits = deep;
    s32 fits;
    if (bits == 1) fits = (u8)col < 0xAF;
    else if (bits == 2) fits = (u8)col < 0xAD;
    else goto out;
    if (!fits) {
        s32 over = (u8)col - 0xB0;
        nextCell = n - over;
        col = 0;
        row = q + 1;
    }
out:
    u16 left = w;
    at->y = (u8)row * 16;
    at->x = left + (u8)col * 4;
    if (deep == 0) nextCell += 1;
    else if (deep == 1) nextCell += 2;
    else nextCell += 4;
    return n;
}
void Screen::SetMemory(u8 *start, u32 size) {
    this->start = start;
    if (size >> 4 <= 0xFFFF) bytes = size;
    else bytes = 0xFFFF0;
}
extern "C" void *AllocateFromHeap(Screen *heap, u32 size, u32 count, u8 keep) {
    size *= count;
    size = (size + 19) >> 4;
    u16 at = heap->firstRun;
    u16 before = 0xFFFF;
    while (at != 0xFFFF) {
        if (heap->runs[at].units >= size) {
            if (!keep) *(u32 *)heap->runs[at].at = size;
            u8 *p = heap->runs[at].at;
            heap->runs[at].at = p + size * 16;
            heap->runs[at].units -= size;
            heap->unitsLeft -= size;
            u8 *out = p + 4;
            if (heap->unitsLeft < heap->lowest) heap->lowest = heap->unitsLeft;
            if (heap->runs[at].units == 0) {
                if (before == 0xFFFF) heap->firstRun = heap->runs[at].next;
                else heap->runs[before].next = heap->runs[at].next;
                heap->runs[at].next = heap->spareRun;
                heap->spareRun = at;
            }
            return out;
        }
        before = at;
        at = heap->runs[at].next;
    }
    return 0;
}
extern "C" void FreeFromHeap(Screen *heap, void *p, u32 size, u8 sized) {
    u8 *at = (u8 *)p - 4;
    u16 blocks;
    s32 got;
    if (sized) blocks = (size + 19) >> 4;
    else blocks = *(u16 *)at;
    u8 *end = at + blocks * 16;
    u16 before = 0xFFFF;
    *(u32 *)at = 0;
    u16 run = heap->firstRun;
    while (run != 0xFFFF && end >= heap->runs[run].at) {
        if (at == heap->runs[run].at + heap->runs[run].units * 16) {
            heap->runs[run].units += blocks;
            heap->unitsLeft += blocks;
            got = heap->runs[run].next;
            u16 next = got;
            if (next != 0xFFFF && end == heap->runs[next].at) {
                heap->runs[run].units += heap->runs[next].units;
                heap->runs[run].next = heap->runs[next].next;
                heap->runs[next].next = heap->spareRun;
                heap->spareRun = next;
            }
            return;
        }
        if (end == heap->runs[run].at) {
            heap->runs[run].at = at;
            heap->runs[run].units += blocks;
            heap->unitsLeft += blocks;
            return;
        }
        before = run;
        run = heap->runs[run].next;
    }
    got = heap->spareRun;
    if ((u16)got == 0xFFFF) return;
    heap->spareRun = heap->runs[(u16)got].next;
    heap->runs[(u16)got].at = at;
    heap->runs[(u16)got].units = blocks;
    heap->unitsLeft += blocks;
    run = got;
    if (before != 0xFFFF) {
        heap->runs[(u16)got].next = heap->runs[before].next;
        heap->runs[before].next = run;
    } else {
        heap->runs[(u16)got].next = heap->firstRun;
        heap->firstRun = run;
    }
}
void Screen::InitRuns() {
    u8 *start = this->start;
    u32 n = bytes >> 4;
    runs[0].next = 0xFFFF;
    unitsLeft = n;
    firstRun = 0;
    spareRun = 1;
    lowest = n;
    runs[0].at = start;
    runs[0].units = unitsLeft;
    for (u16 i = 1; i < 99; i++) runs[i].next = i + 1;
    runs[99].next = 0xFFFF;
}
void Screen::FillMemory(s32 fill) {
    s32 *end = (s32 *)((u8 *)start + bytes);
    for (s32 *p = (s32 *)start; p != end; p++) *p = fill;
}
static inline void Fill(s32 *start, u32 size, s32 fill) {
    s32 *end = (s32 *)((u8 *)start + size);
    for (s32 *p = start; p != end; p++) *p = fill;
}
/* Fills what is free. */
void Screen::FillFree(s32 fill) {
    u16 i = firstRun;
    while (i != 0xFFFF) {
        Fill((s32 *)runs[i].at, runs[i].units * 16, fill);
        i = runs[i].next;
    }
}
void Screen::InitSlots() {
    u8 rows;
    for (u8 i = 0; i < 88; i++) {
        rows = this->rows;
        slots[i].next = 0xFE;
        slots[i].width = 0xFE;
        slots[i].rows = 0;
        slots[i].freeRows = rows;
    }
    slots[0].next = 0xFF;
    slots[0].width = 88;
    slots[0].rows = 0;
    firstSlot = 0;
    columnsLeft = 88;
}

/* Looks for a slot of just this width with h rows free, and takes them. */
u8 Screen::TakeColumns(Point *at, u8 w, u8 h) {
    u8 x = 0;
    u8 slot = firstSlot;
    while (slot != 0xFF) {
        if (slots[slot].width == w && slots[slot].freeRows >= h) {
            u16 bit = 1;
            u8 run = 0;
            u8 i;
            u16 rows = slots[slot].rows;
            for (i = 0; i < this->rows; i++) {
                if (bit & rows) run = 0;
                else {
                    run++;
                    if (run == h) break;
                }
                bit <<= 1;
            }
            if (i < this->rows) {
                if (rows == 0) columnsLeft -= slots[slot].width;
                u8 top = i + 1 - h;
                bit = 1 << top;
                for (i = 0; i < h; i++) {
                    rows |= bit;
                    bit <<= 1;
                }
                bit = 1;
                u8 most = 0;
                slots[slot].rows = rows;
                at->x = x;
                at->y = top;
                /* run is not cleared first, so the count can start too high */
                for (i = 0; i < this->rows; i++) {
                    if (bit & rows) run = 0;
                    else {
                        run++;
                        if (run >= most) most = run;
                    }
                    bit <<= 1;
                }
                slots[slot].freeRows = most;
                return 1;
            }
        }
        x += slots[slot].width;
        slot = slots[slot].next;
    }
    return 0;
}

/* Takes w columns and h rows. A picture may not cross the edge of the texture
   page it starts in, so some columns can be skipped first. */
u8 Screen::TakeAligned(Point *at, u8 w, u8 h, u8 depth) {
    u8 slot = firstSlot;
    u8 x = 0;
    while (slot != 0xFF) {
        if (slots[slot].width >= w && slots[slot].rows == 0) {
            u8 width = slots[slot].width;
            u8 skip = 0;
            u8 part = x & 7;
            u8 page;
            if (depth == 1) page = 16;
            else if (depth == 2) page = 32;
            else page = 8;
            if ((u8)(page - w) < part) {
                skip = 8 - part;
                width -= skip;
            }
            if (width >= w) {
                if (skip) {
                    u8 n = FreeSlot();
                    slots[n].freeRows = rows;
                    slots[n].next = slots[slot].next;
                    slots[n].width = slots[slot].width - skip;
                    slots[n].rows = 0;
                    slots[slot].next = n;
                    slots[slot].width = skip;
                    slot = n;
                    x += skip;
                }
                if (slots[slot].width != w) {
                    u8 n = FreeSlot();
                    slots[n].freeRows = rows;
                    slots[n].next = slots[slot].next;
                    slots[n].width = slots[slot].width - w;
                    slots[n].rows = 0;
                    slots[slot].next = n;
                    slots[slot].width = w;
                }
                u16 mask = 0;
                u16 bit = 1;
                for (u8 i = 0; i < h; i++) {
                    mask |= bit;
                    bit <<= 1;
                }
                slots[slot].rows = mask;
                slots[slot].freeRows = rows - h;
                at->x = x;
                at->y = 0;
                columnsLeft -= slots[slot].width + skip;
                return 1;
            }
        }
        x += slots[slot].width;
        slot = slots[slot].next;
    }
    return 0;
}
/* There always is one: 88 slots for 88 columns. The original has no return for
 * the other case. */
u8 Screen::FreeSlot() {
    for (u8 i = 0; i < 88; i++) if (slots[i].next == 0xFE) return i;
#ifdef TARGET_PC
    return 0;
#endif
}
u8 Screen::WidestSlot() {
    u8 widest = 0;
    u8 i = firstSlot;
    while (i != 0xFF) {
        if (slots[i].width > widest) widest = slots[i].width;
        i = slots[i].next;
    }
    return widest;
}

/* Gives rows back, and joins the slot to its neighbours if they are free too. */
void Screen::FreeColumns(Point at, u8 h) {
    u8 before = 0xFF;
    u8 x = 0;
    u8 slot = firstSlot;
    while (slot != 0xFF) {
        if (x == at.x) {
            u16 rows = slots[slot].rows;
            u16 bit = 1 << at.y;
            for (u8 i = 0; i < h; i++) {
                rows ^= bit;
                bit <<= 1;
            }
            bit = 1;
            u8 most = 0;
            u8 run = 0;
            slots[slot].rows = rows;
            for (u8 i = 0; i < this->rows; i++) {
                if (bit & rows) run = 0;
                else {
                    run++;
                    if (run >= most) most = run;
                }
                bit <<= 1;
            }
            slots[slot].freeRows = most;
            if (rows == 0) {
                columnsLeft += slots[slot].width;
                if (before != 0xFF && slots[before].rows == 0) {
                    slots[before].next = slots[slot].next;
                    slots[before].width += slots[slot].width;
                    slots[slot].next = 0xFE;
                    slots[slot].width = 0xFE;
                    slot = before;
                }
                u8 after = slots[slot].next;
                if (after != 0xFF && slots[after].rows == 0) {
                    slots[slot].next = slots[after].next;
                    slots[slot].width += slots[after].width;
                    slots[after].next = 0xFE;
                    slots[after].width = 0xFE;
                }
            }
            return;
        }
        before = slot;
        x += slots[slot].width;
        slot = slots[slot].next;
    }
}
