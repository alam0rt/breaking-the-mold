#include "common.h"

/*
 * StubVibrateOff @ 0x80015434
 *
 * MISLABELED -- not vibration code. It is the first entry of the global
 * constructor list at 0x800907D0, which main runs at startup; StubEmpty is the
 * first entry of the matching destructor list. Probably what gcc wrote for a
 * global object whose constructor and destructor do nothing.
 */
INCLUDE_ASM("build/cxx", StubVibrateOff); /* src/cxx/empty_functions.cc */
