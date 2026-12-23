#include "common.h"

/* The 0x1C-byte BLB entity is the standard MenuEntityBase header (vtable @
 * +0x18); BLBEntityDestroyCallback_2758 only touches that vtable slot. */

/*
 * BLBEntityDestroyCallback_2758 @ 0x80082EF0.
 * Destroy callback that sits in the rodata vtable D_80012758 (slot +0xC,
 * the "destroyed entity" vtable). Re-pins entity->vtable to D_80012758 so
 * subsequent dispatches stay no-ops, then — only when caller passes
 * flags bit 0 — frees the 0x1C-byte entity back to the BLB heap.
 */
INCLUDE_ASM("build/cxx", BLBEntityDestroyCallback_2758); /* src/cxx/blbmem_basics.cc */

/*
 * FreeBLBMemory @ 0x80082F24.
 * Thin wrapper that returns `ptr` to the global BLB heap (g_pBlbHeapBase).
 * The `size` parameter is unused — FreeFromHeap is invoked with 0/0 for
 * the trailing args. Name likely should be FreeFromBlbHeap.
 */
INCLUDE_ASM("build/cxx", FreeBLBMemory); /* src/cxx/blbmem_basics.cc */
