/*
 * Texture memory, the free list of the heap, and swapping the two buffers.
 */
#include "screen.hh"
extern "C" {
extern u8 g_SwapInFlight;
s32 VSync(s32 mode); void PutDispEnv(DispEnv *e); void PutDrawEnv(DrawEnv *e); void DrawOTag(u32 *ot);
u8 g_SwapInFlight = 0;
void SwapBuffersAndClearOT(Screen *s) {
    g_SwapInFlight = 1;
    s32 now = VSync(-1);
    PutDispEnv(&s->frame->disp);
    PutDrawEnv(&s->frame->draw);
    DrawOTag(s->frame->ot);
    s->buffer = (s->buffer + 1) & 1;
    s->frame = &s->frames[s->buffer];
    ClearOTag(s->frame->ot, 1);
    s->frame->sprites.used = 0;
    s->frame->modes.used = 0;
    s->frame->quadsTextured.used = 0;
    s->frame->triangles.used = 0;
    s->frame->quads.used = 0;
    s->frame->trianglesShaded.used = 0;
    s->frame->quadsShaded.used = 0;
    s->swapped = now;
}
struct Area : VramRect { Area(s16 a, s16 b, s16 c, s16 d) { x = a; y = b; w = c; h = d; } };
static inline void FreeSlot(Screen *s, VramRect r) {
    Point at;
    u8 rows = (r.h + 15) / 16;
    at.x = (r.x - s->w) >> 3;
    at.y = (r.y - 256) >> 4;
    FreeAndCoalesceVRAMSlot(s, at, rows);
}
void ProcessPendingVRAMSlotFrees(Screen *s) {
    s->rowsBig = 0;
    s->rowsSmall = 0;
    PaletteBlock *p = s->palettes;
    for (s16 i = 0; i < 12; p++, i++) {
        if (p->flags & 2) {
            p->used = 0;
            if (!(p->flags & 4)) {
                Area r(p->at.x, p->at.y, p->flags & 1 ? 256 : 16, 16);
                FreeSlot(s, r);
                p->flags = 0;
                break;
            }
        }
    }
}
s16 CalculateVRAMCoordinates(Screen *s, Point *at, u8 deep) {
    s16 n = s->nextCell;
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
        s->nextCell = n - over;
        col = 0;
        row = q + 1;
    }
out:
    u16 left = s->w;
    at->y = (u8)row * 16;
    at->x = left + (u8)col * 4;
    if (deep == 0) s->nextCell += 1;
    else if (deep == 1) s->nextCell += 2;
    else s->nextCell += 4;
    return n;
}
void InitHeapFreeList(Screen *s) {
    u8 *start = s->start;
    u32 n = s->bytes >> 4;
    s->runs[0].next = 0xFFFF;
    s->unitsLeft = n;
    s->firstRun = 0;
    s->spareRun = 1;
    s->lowest = n;
    s->runs[0].at = start;
    s->runs[0].units = s->unitsLeft;
    for (u16 i = 1; i < 99; i++) s->runs[i].next = i + 1;
    s->runs[99].next = 0xFFFF;
}
}
