/*
 * Starting up the screen: two buffers, drawn to in turn.
 */
#include "screen.hh"
extern "C" {
Screen *g_pBlbHeapBase = 0;
u8 g_FrameReady asm("g_FrameReady") = 0;
u8 g_SwapInFlight asm("g_SwapInFlight") = 0;
s32 GetFrameReadyFlag();
void ResetGraph(s32 mode); void SetGraphDebug(s32 level); void VSyncCallback(void (*f)());
void SetDefDrawEnv(DrawEnv *e, s32 x, s32 y, s32 w, s32 h);
void SetDefDispEnv(DispEnv *e, s32 x, s32 y, s32 w, s32 h);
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
    s->work = (u8 *)((GetFrameReadyFlag() + 15) & ~15);
    ResetGraph(0);
    SetGraphDebug(0);
    VSyncCallback(TriggerBufferSwapIfReady);
    s->w = 320;
    s->h = 256;
    SetDefDrawEnv(&s->frames[0].draw, 0, 0, s->w, 256);
    SetDefDrawEnv(&s->frames[1].draw, 0, 256, s->w, s->h);
    SetDefDispEnv(&s->frames[0].disp, 0, 256, s->w, s->h);
    SetDefDispEnv(&s->frames[1].disp, 0, 0, s->w, s->h);
    s->frames[0].disp.screen.y = 24;
    s->frames[1].disp.screen.y = 24;
    s->frames[0].disp.screen.x = 0;
    s->frames[1].disp.screen.x = 0;
    s->frames[0].disp.screen.w = 0;
    s->frames[1].disp.screen.w = 0;
    s->frames[0].disp.screen.h = s->h;
    s->frames[1].disp.screen.h = s->h;
    s->frames[0].draw.isbg = 1;
    s->frames[0].draw.r0 = 0;
    s->frames[0].draw.g0 = 0;
    s->frames[0].draw.b0 = 0;
    s->frames[1].draw.isbg = 1;
    s->frames[1].draw.r0 = 0;
    s->frames[1].draw.g0 = 0;
    s->frames[1].draw.b0 = 0;
    s->buffer = 0;
    s->frame = &s->frames[0];
    ClearOTag(s->frames[0].ot, 1);
    s->frame->sprites.used = 0;
    s->frame->modes.used = 0;
    s->frame->quadsTextured.used = 0;
    s->frame->triangles.used = 0;
    s->frame->quads.used = 0;
    s->frame->trianglesShaded.used = 0;
    s->frame->quadsShaded.used = 0;
    s->nextCell = 0;
    s->rows = 16;
    InitVRAMSlotTable(s, 0, 1);
    s->swapped = 0;
    SwapBuffersAndClearOT(s);
    SwapBuffersAndClearOT(s);
}
}
