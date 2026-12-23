/*
 * The start and end of a frame.
 */
#include "screen.hh"
extern "C" {
u8 g_FrameReady = 0;
u8 g_SwapInFlight = 0;
u32 *FntFlush(s32 id);
s32 VSync(s32 mode);
void SetVideoMode(s32 mode);
void builtin_delete(void *p);

void SsUtReverbOn(void) { SetVideoMode(1); }
void ConditionalFreeMemory(void *p, s32 flags) { if (flags & 1) builtin_delete(p); }
void ClearOrderingTables(Screen *f) {
    g_FrameReady = 0;
    g_SwapInFlight = 1;
    ClearOTag(f->frames[0].ot, 1);
    ClearOTag(f->frames[1].ot, 1);
}
void FlushDebugFontAndEndFrame(Screen *) {
    FntFlush(-1);
    g_FrameReady = 1;
    g_SwapInFlight = 0;
}
void WaitForVBlankIfNeeded(Screen *) { if (!g_SwapInFlight) VSync(0); }
}
