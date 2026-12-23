#include "common.h"
#include "bios.h"

/* The heap is the BIOS's own; operator delete is gcc's. */

extern void free(void *block);

BIOS_CALL(InitHeap, 0xA0, 0x39);

void builtin_delete(void *block) {
    if (block) free(block);
}

BIOS_CALL(free, 0xA0, 0x34);
