/*
 * Texture memory, the free list of the heap, and swapping the two buffers.
 */
#include "screen.hh"
extern "C" u8 g_SwapInFlight;
extern "C" { s32 VSync(s32 mode); void PutDispEnv(DispEnv *e); void PutDrawEnv(DrawEnv *e); void DrawOTag(u32 *ot); }
extern "C" u8 g_SwapInFlight = 0;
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
struct Area : VramRect { Area(s16 a, s16 b, s16 c, s16 d) { x = a; y = b; w = c; h = d; } };
static inline void FreeSlot(Screen *s, VramRect r) {
    Point at;
    u8 rows = (r.h + 15) / 16;
    at.x = (r.x - s->w) >> 3;
    at.y = (r.y - 256) >> 4;
    s->FreeColumns(at, rows);
}
void Screen::RecyclePalettes() {
    rowsBig = 0;
    rowsSmall = 0;
    PaletteBlock *p = palettes;
    for (s16 i = 0; i < 12; p++, i++) {
        if (p->flags & 2) {
            p->used = 0;
            if (!(p->flags & 4)) {
                Area r(p->at.x, p->at.y, p->flags & 1 ? 256 : 16, 16);
                ::FreeSlot(this, r);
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
