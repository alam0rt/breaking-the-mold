#include "common.h"

INCLUDE_ASM("build/cxx", AllocateVRAMSlot); /* src/cxx/vram_find.cc */

/* Releases a VRAM slot back to the coalescing free-list: converts the slot's
 * pixel TL corner + height to 8-/16-pixel block coords, packs them, dispatches
 * to FreeAndCoalesceVRAMSlot. xBlocks pinned $v0 and its packed-low mask pinned
 * $a3 so the andi reads $v0 / writes $a3 (target coloring; source-order alone
 * can't pick it). */
INCLUDE_ASM("build/cxx", FreeVRAMSlot); /* src/cxx/vram_basics.cc */

INCLUDE_ASM("build/cxx", InitVRAMSlotTable); /* src/cxx/palette_layout.cc */

INCLUDE_ASM("build/cxx", AllocateCLUTSlot); /* src/cxx/palettes.cc */

INCLUDE_ASM("build/cxx", FreeCLUTSlot); /* src/cxx/palettes.cc */

INCLUDE_ASM("build/cxx", ProcessPendingVRAMSlotFrees); /* src/cxx/video_memory.cc */

INCLUDE_ASM("build/cxx", CalculateVRAMCoordinates); /* src/cxx/video_memory.cc */

INCLUDE_ASM("build/cxx", InitHeapConfig); /* src/cxx/vram_basics.cc */

INCLUDE_ASM("build/cxx", AllocateFromHeap); /* src/cxx/heap_get.cc */

INCLUDE_ASM("build/cxx", FreeFromHeap); /* src/cxx/heap_free.cc */

INCLUDE_ASM("build/cxx", InitHeapFreeList); /* src/cxx/video_memory.cc */

/* Fill the entire heap region with a 32-bit pattern. Uses the heap
 * start pointer + size from base+0xA640/0xA644 (HeapConfigOwner) to
 * compute the byte-addressed end pointer, then memset32's the region.
 *
 * p/end pinned to $v0/$v1 to match the target's loop-var coloring (cc1
 * otherwise swaps them; no source-order trick works, but the pin does). */
INCLUDE_ASM("build/cxx", Screen_FillMemory); /* src/cxx/vram_basics.cc */

/* Fills every allocated heap block's memory with `fill`. Walks the
 * allocated-block list from the head index (base+0xA648) via .next until the
 * 0xFFFF terminator; for each block descriptor (pool at base+0xA320, stride 8:
 * ptr@0, size16@4, next@6) memset32's [ptr, ptr + size16*0x10). */
INCLUDE_ASM("build/cxx", ClearHeapBlocks); /* src/cxx/vram_basics.cc */

/* Resets the VRAM slab free-list to one big free slab. Marks all 0x58
 * stride-6 slot records (table at base+0xA08C) as free -- next/width bytes
 * (+0xA08F/+0xA090) = 0xFE, mask (+0xA08C) = 0, heightCap (+0xA08E) = the
 * per-level column-bits byte at base+0xA29D -- then rewrites record 0 as the
 * single spanning slab (next = 0xFF end-of-list, width = 0x58) and points the
 * free-list head (+0xA29C) at it with availTotal (+0xA29E) = 0x58.
 *
 * colBits is re-read from base+0xA29D on every iteration (the target reloads
 * it), so the read must stay inside the loop body and ahead of the stores. */
INCLUDE_ASM("build/cxx", InitVRAMSlotArray); /* src/cxx/vram_basics.cc */

INCLUDE_ASM("build/cxx", FindVRAMSlotBySize); /* src/cxx/vram_slots.cc */

INCLUDE_ASM("build/cxx", AllocateVRAMSlotAligned); /* src/cxx/vram_slots.cc */

/* Scans the VRAM slot table (stride-6 entries, status byte at +0xA08F) for the
 * first index in [0, 0x58) whose status is 0xFE (free). Returns that index, or
 * 0 if none are free (ret doubles as the found index and the loop-exit
 * condition).
 *
 * Shape is load-bearing: `idx = counter & 0xFF` must be the first statement
 * AFTER the goto label (the label blocks cse from constant-folding the andi
 * off the known-zero counter; the bnez delay-slot andi is then cc1's
 * fill-from-target with branch retargeting). `ret = idx` must live on the
 * found branch of an if/else (not before the if) so it lands in the beq
 * delay slot and $v1 dies before the bnez. The named `entry` temp yields the
 * base-first `addu v0,a0,v0` operand order (same idiom as
 * GetMaxVRAMSlotSize / FindVRAMSlotBySize). */
INCLUDE_ASM("build/cxx", FindFreeVRAMSlotEntry); /* src/cxx/vram_basics.cc */

/* Walks the VRAM slot linked-list (head at base+0xA29C, indices are
 * byte values, next-pointer is the byte at +0xA08F of each entry,
 * size byte is at +0xA090). Returns the maximum slot size seen along
 * the chain. Terminator is 0xFF. */
INCLUDE_ASM("build/cxx", GetMaxVRAMSlotSize); /* src/cxx/vram_basics.cc */

INCLUDE_ASM("build/cxx", FreeAndCoalesceVRAMSlot); /* src/cxx/vram_slots.cc */

INCLUDE_ASM("build/cxx", StubEmpty); /* src/cxx/vram_basics.cc */

/* .data migration (Phase 4): pooled-blob island carved to this TU's .o(.data). */
u8 D_8009AE40[24] asm("D_8009AE40") = {
    0x07, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00,
    0x07, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00,
    0x06, 0x00, 0x00, 0x00, 0xF0, 0x01, 0x00, 0x00,
};
