/*
 * Texture memory, the free list of the heap, and swapping the two buffers.
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32; typedef unsigned int u32;
struct VramRect { s16 x, y, w, h; };
struct Corner { s16 x, y; };
struct SlotPlace { s16 x, y; };
struct DrawEnv { VramRect clip; s16 ofs[2]; VramRect tw; u16 tpage; u8 dtd, dfe, isbg, r0, g0, b0; u32 dr[16]; };
struct DispEnv { VramRect disp, screen; u8 inter, rgb24, pad[2]; };
struct Buffer {
    DrawEnv draw; DispEnv disp;             /* 00, 5C */
    u32 *ot; u8 p74[0xFA0]; u16 n1; u8 p1016[0x642]; u16 n2; u8 p165A[0xFA2]; u16 n3; u8 p25FE[0x7D2]; u16 n4;
    u8 p2DD2[0x962]; u16 n5; u8 p3736[0xAF2]; u16 n6; u8 p422A[0xE12]; u16 n7; u8 p503E[2];
};
struct FreeRun { u8 *at; u16 size, next; };
struct WaitingSlot { u8 flags, p01; u16 frames; s16 x, y; };
struct Screen {
    s16 w, h; Buffer buffers[2];            /* 0004, 5044 */
    Buffer *current; u8 which, pA089; u16 cell; u8 pA08C[0x214]; WaitingSlot waiting[12]; s16 fA300, fA302, fA304, fA306; s32 swapped; u8 pA30C[0x14];
    FreeRun runs[100]; u8 *start; u32 bytes; /* A320, A640 */
    u16 first, spare, available, lowest;    /* A648 */
};
extern "C" {
extern u8 g_SwapInFlight;
s32 VSync(s32 mode); void PutDispEnv(DispEnv *e); void PutDrawEnv(DrawEnv *e); void DrawOTag(u32 *ot); void ClearOTag(u32 *ot, s32 n);
void FreeAndCoalesceVRAMSlot(Screen *s, SlotPlace at, u8 rows);
u8 g_SwapInFlight = 0;
void SwapBuffersAndClearOT(Screen *s) {
    g_SwapInFlight = 1;
    s32 now = VSync(-1);
    PutDispEnv(&s->current->disp);
    PutDrawEnv(&s->current->draw);
    DrawOTag(s->current->ot);
    s->which = (s->which + 1) & 1;
    s->current = &s->buffers[s->which];
    ClearOTag(s->current->ot, 1);
    s->current->n1 = 0;
    s->current->n2 = 0;
    s->current->n3 = 0;
    s->current->n4 = 0;
    s->current->n5 = 0;
    s->current->n6 = 0;
    s->current->n7 = 0;
    s->swapped = now;
}
struct Area : VramRect { Area(s16 a, s16 b, s16 c, s16 d) { x = a; y = b; w = c; h = d; } };
static inline void FreeSlot(Screen *s, VramRect r) {
    SlotPlace at;
    u8 rows = (r.h + 15) / 16;
    at.x = (r.x - s->w) >> 3;
    at.y = (r.y - 256) >> 4;
    FreeAndCoalesceVRAMSlot(s, at, rows);
}
void ProcessPendingVRAMSlotFrees(Screen *s) {
    s->fA304 = 0;
    s->fA306 = 0;
    WaitingSlot *p = s->waiting;
    for (s16 i = 0; i < 12; p++, i++) {
        if (p->flags & 2) {
            p->frames = 0;
            if (!(p->flags & 4)) {
                Area r(p->x, p->y, p->flags & 1 ? 256 : 16, 16);
                FreeSlot(s, r);
                p->flags = 0;
                break;
            }
        }
    }
}
s16 CalculateVRAMCoordinates(Screen *s, Corner *at, u8 deep) {
    s16 n = s->cell;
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
        s->cell = n - over;
        col = 0;
        row = q + 1;
    }
out:
    u16 left = s->w;
    at->y = (u8)row * 16;
    at->x = left + (u8)col * 4;
    if (deep == 0) s->cell += 1;
    else if (deep == 1) s->cell += 2;
    else s->cell += 4;
    return n;
}
void InitHeapFreeList(Screen *s) {
    u8 *start = s->start;
    u32 n = s->bytes >> 4;
    s->runs[0].next = 0xFFFF;
    s->available = n;
    s->first = 0;
    s->spare = 1;
    s->lowest = n;
    s->runs[0].at = start;
    s->runs[0].size = s->available;
    for (u16 i = 1; i < 99; i++) s->runs[i].next = i + 1;
    s->runs[99].next = 0xFFFF;
}
}
