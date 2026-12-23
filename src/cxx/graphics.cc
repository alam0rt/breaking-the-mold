/*
 * Starting up the screen: two buffers, drawn to in turn.
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32; typedef unsigned int u32;
struct VramRect { s16 x, y, w, h; };
struct DrawEnv { VramRect clip; s16 ofs[2]; VramRect tw; u16 tpage; u8 dtd, dfe, isbg, r0, g0, b0; u32 dr[16]; };
struct DispEnv { VramRect disp, screen; u8 inter, rgb24, pad[2]; };
struct Buffer {
    DrawEnv draw; DispEnv disp;             /* 00, 5C */
    u32 *ot; u8 p74[0xFA0]; u16 n1; u8 p1016[0x642]; u16 n2; u8 p165A[0xFA2]; u16 n3; u8 p25FE[0x7D2]; u16 n4;
    u8 p2DD2[0x962]; u16 n5; u8 p3736[0xAF2]; u16 n6; u8 p422A[0xE12]; u16 n7; u8 p503E[2];
};
struct Screen {
    s16 w, h; Buffer buffers[2];            /* 0004, 5044 */
    Buffer *current; u8 which, pA089; u16 fA08A; u8 pA08C[0x211], rowsFree; u8 pA29E[0x6A]; s32 fA308; u8 pA30C[0x344]; s32 memory; /* A084, A650 */
};
extern "C" {
Screen *g_pBlbHeapBase = 0;
u8 g_FrameReady asm("g_FrameReady") = 0;
u8 g_SwapInFlight asm("g_SwapInFlight") = 0;
s32 GetFrameReadyFlag();
void ResetGraph(s32 mode); void SetGraphDebug(s32 level); void VSyncCallback(void (*f)());
void SetDefDrawEnv(DrawEnv *e, s32 x, s32 y, s32 w, s32 h);
void SetDefDispEnv(DispEnv *e, s32 x, s32 y, s32 w, s32 h);
void ClearOTag(u32 *ot, s32 n);
void InitVRAMSlotTable(Screen *s, u8 upper, u8 lower);
void SwapBuffersAndClearOT(Screen *s);
/* Returns its argument. Nothing calls it. */
void *func_80013240(void *p) { return p; }
/* Runs at every screen refresh. */
void TriggerBufferSwapIfReady() {
    if (g_FrameReady && !g_SwapInFlight) {
        g_SwapInFlight = 1;
        g_FrameReady = 0;
        SwapBuffersAndClearOT(g_pBlbHeapBase);
    }
}
void InitGraphicsSystem(Screen *s) {
    s->memory = (GetFrameReadyFlag() + 15) & ~15;
    ResetGraph(0);
    SetGraphDebug(0);
    VSyncCallback(TriggerBufferSwapIfReady);
    s->w = 320;
    s->h = 256;
    SetDefDrawEnv(&s->buffers[0].draw, 0, 0, s->w, 256);
    SetDefDrawEnv(&s->buffers[1].draw, 0, 256, s->w, s->h);
    SetDefDispEnv(&s->buffers[0].disp, 0, 256, s->w, s->h);
    SetDefDispEnv(&s->buffers[1].disp, 0, 0, s->w, s->h);
    s->buffers[0].disp.screen.y = 24;
    s->buffers[1].disp.screen.y = 24;
    s->buffers[0].disp.screen.x = 0;
    s->buffers[1].disp.screen.x = 0;
    s->buffers[0].disp.screen.w = 0;
    s->buffers[1].disp.screen.w = 0;
    s->buffers[0].disp.screen.h = s->h;
    s->buffers[1].disp.screen.h = s->h;
    s->buffers[0].draw.isbg = 1;
    s->buffers[0].draw.r0 = 0;
    s->buffers[0].draw.g0 = 0;
    s->buffers[0].draw.b0 = 0;
    s->buffers[1].draw.isbg = 1;
    s->buffers[1].draw.r0 = 0;
    s->buffers[1].draw.g0 = 0;
    s->buffers[1].draw.b0 = 0;
    s->which = 0;
    s->current = &s->buffers[0];
    ClearOTag(s->buffers[0].ot, 1);
    s->current->n1 = 0;
    s->current->n2 = 0;
    s->current->n3 = 0;
    s->current->n4 = 0;
    s->current->n5 = 0;
    s->current->n6 = 0;
    s->current->n7 = 0;
    s->fA08A = 0;
    s->rowsFree = 16;
    InitVRAMSlotTable(s, 0, 1);
    s->fA308 = 0;
    SwapBuffersAndClearOT(s);
    SwapBuffersAndClearOT(s);
}
}
