#include "common.h"

/* Hand-rolled libc-style memmove (PSY-Q runtime, byte-by-byte, overlap-safe):
 * backward copy from the tail when dst >= src, forward copy otherwise.
 * Byte-matched; the C-level `return dst` in the forward path is an m2c
 * reconstruction artifact — the original asm returns the un-mutated
 * destination pointer. Ghidra carved the shared return-dest epilogue into
 * a phantom `MemmoveReturnDest` @ 0x80082FF8, which is not a real separate
 * function (treat as part of memmove). */
INCLUDE_ASM("build/cxx", memmove); /* src/cxx/memmove_basics.cc */
