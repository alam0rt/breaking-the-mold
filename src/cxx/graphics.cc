/*
 * Starting up the screen: two buffers, drawn to in turn.
 */
#include "screen.hh"
extern "C" Screen *g_pBlbHeapBase = 0;
extern "C" u8 g_FrameReady asm("g_FrameReady") = 0;
extern "C" u8 g_SwapInFlight asm("g_SwapInFlight") = 0;
extern "C" s32 GetFrameReadyFlag();
extern "C" { void ResetGraph(s32 mode); void SetGraphDebug(s32 level); void VSyncCallback(void (*f)()); }
extern "C" void SetDefDrawEnv(DrawEnv *e, s32 x, s32 y, s32 w, s32 h);
extern "C" void SetDefDispEnv(DispEnv *e, s32 x, s32 y, s32 w, s32 h);
/* Returns its argument. Nothing calls it. */
extern "C" void *func_80013240(void *p) { return p; }
/* Runs at every screen refresh. */
extern "C" void TriggerBufferSwapIfReady() {
    if (g_FrameReady && !g_SwapInFlight) {
        g_SwapInFlight = 1;
        g_FrameReady = 0;
        g_pBlbHeapBase->Swap();
    }
}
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
