#include "common.h"

extern void D_800907EC();
extern void D_8009AE58();
extern void D_8009B14C();
extern void D_8009B160();

/* gfx .sdata (0x800A5954..0x800A5980): the shared engine-globals island at the
 * very base of sdata (gp_value points at g_pBlbHeapBase). Migrated from the
 * pooled asm sdata blob (asm/data/96154.sdata.s) to natural C definitions
 * (sdata-under-split): jsonnet maps dotsdata('96154','gfx') ->
 * build/src/gfx.o(.sdata). Defined in address order (cc1 emits initialized
 * .sdata in declaration order); exact names preserved via asm(). Owning these
 * defs in this TU is what lets maspsx emit the %gp_rel accesses the ROM's gfx
 * code uses for g_FrameReady / g_SwapInFlight (extern smalls stay absolute). */
void *g_pBlbHeapBase asm("g_pBlbHeapBase") = D_800907EC;
u16 g_GameFlags asm("g_GameFlags") = 0;
u8 g_FrameReady asm("g_FrameReady") = 0;
u8 g_SwapInFlight asm("g_SwapInFlight") = 0;
u8 *D_800A595C asm("D_800A595C") = D_8009AE58;
void *g_pGameState asm("g_pGameState") = 0;
u8 *D_800A5964 asm("D_800A5964") = D_8009B14C;
u8 *D_800A5968 asm("D_800A5968") = D_8009B160;
u16 D_800A596C asm("D_800A596C") = 0x40;
u16 D_800A596E asm("D_800A596E") = 0x20;
/* 12-byte blob split in two: a 12-byte array exceeds the -G8 small-data
 * threshold and would fall out of .sdata; two <=8-byte halves stay in .sdata
 * and land contiguously (declaration order), preserving the island bytes. */
u16 D_800A5970[4] asm("D_800A5970") = {0x80, 0, 0x4E45, 0x3244};
u16 D_800A5978[2] asm("D_800A5978") = {0, 0};
#ifdef TARGET_PC
/* Raw PSX address is meaningless as a pointer on PC; boot re-points it. */
u8 *D_800A597C asm("D_800A597C") = 0;
#else
u8 *D_800A597C asm("D_800A597C") = (u8 *)0x8009B1D8;
#endif

/*
 * TriggerBufferSwapIfReady @ 0x800131FC (0x44 bytes). The VSync callback:
 * if a frame is ready and no swap is under way, swap the buffers.
 */
INCLUDE_ASM("build/cxx", TriggerBufferSwapIfReady); /* src/cxx/graphics.cc */

/* Returns its argument. Nothing calls it. */
INCLUDE_ASM("build/cxx", func_80013240); /* src/cxx/graphics.cc */

INCLUDE_ASM("build/cxx", SsUtReverbOn); /* src/cxx/gfx_basics.cc */

INCLUDE_ASM("build/cxx", InitGraphicsSystem); /* src/cxx/graphics.cc */

INCLUDE_ASM("build/cxx", ConditionalFreeMemory); /* src/cxx/gfx_basics.cc */

/* Resets both double-buffers' ordering tables (OT head ptrs at base+0x74 and
 * base+0x50B4) and re-arms the swap latch: frame not ready, swap in flight. */
INCLUDE_ASM("build/cxx", ClearOrderingTables); /* src/cxx/gfx_basics.cc */

/* Flushes the debug-font stream, then marks the frame ready for the VSync ISR
 * (TriggerBufferSwapIfReady) and clears the
 * swap-in-flight latch. */
INCLUDE_ASM("build/cxx", FlushDebugFontAndEndFrame); /* src/cxx/gfx_basics.cc */

/* If no buffer swap is currently in flight, blocks for one vblank. */
INCLUDE_ASM("build/cxx", WaitForVBlankIfNeeded); /* src/cxx/gfx_basics.cc */

INCLUDE_ASM("build/cxx", SwapBuffersAndClearOT); /* src/cxx/video_memory.cc */
