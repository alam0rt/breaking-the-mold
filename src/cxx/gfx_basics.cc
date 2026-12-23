/*
 * The start and end of a frame.
 */
#include "screen.hh"
extern "C" u8 g_FrameReady = 0;
extern "C" u8 g_SwapInFlight = 0;
extern "C" u32 *FntFlush(s32 id);
extern "C" s32 VSync(s32 mode);
extern "C" void SetVideoMode(s32 mode);
extern "C" void builtin_delete(void *p);

extern "C" void SsUtReverbOn(void) { SetVideoMode(1); }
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
