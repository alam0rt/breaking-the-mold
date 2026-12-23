#include "common.h"

/* Not a function and not Sony's: the linker's lists of the C++ constructors and
 * destructors of global objects, at the end of .text. __main and exit call them.
 * An array in C would go to .data. */
__asm__(
    ".section .text\n"
    ".globl globalConstructors\n"
    "globalConstructors:\n"
    "    .word ConstructStaticScreen, ConstructStaticResidentSeqs, ConstructStaticPads, ConstructStaticGameState\n"
    ".globl globalDestructors\n"
    "globalDestructors:\n"
    "    .word DestroyStaticScreen, DestroyStaticResidentSeqs, DestroyStaticGameState\n");
