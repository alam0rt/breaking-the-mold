/*
 * The start and end of a frame.
 */
typedef unsigned char u8; typedef int s32; typedef unsigned int u32;
struct Frames { u8 p00[0x74]; u32 *ot0; u8 p78[0x50B4 - 0x78]; u32 *ot1; }; /* 74, 50B4 */
extern "C" {
u8 g_FrameReady = 0;
u8 g_SwapInFlight = 0;
void ClearOTag(u32 *ot, s32 n);
u32 *FntFlush(s32 id);
s32 VSync(s32 mode);
void SetVideoMode(s32 mode);
void builtin_delete(void *p);

void SsUtReverbOn(void) { SetVideoMode(1); }
void ConditionalFreeMemory(void *p, s32 flags) { if (flags & 1) builtin_delete(p); }
void ClearOrderingTables(Frames *f) {
    g_FrameReady = 0;
    g_SwapInFlight = 1;
    ClearOTag(f->ot0, 1);
    ClearOTag(f->ot1, 1);
}
void FlushDebugFontAndEndFrame(void) {
    FntFlush(-1);
    g_FrameReady = 1;
    g_SwapInFlight = 0;
}
void WaitForVBlankIfNeeded(void) { if (!g_SwapInFlight) VSync(0); }
}
