#include "common.h"

INCLUDE_ASM("build/cxx", InitPasswordDisplayEntity); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", PasswordDigitSelectActive); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", PasswordDigitSelectInactive); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", PasswordSubmitEventHandler); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", PasswordBackspaceHandler); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", PasswordDigitInputHandler); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", InitMenuLogoEntity); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", MenuLogoAnimEventHandler); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", InitMenuEntity); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", OptionsMenuDestroyCallback); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", InitMenuStage1); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", InitMenuStage2); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", InitMenuStage3); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", InitMenuStage4); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", ApplyAudioSettings); /* src/cxx/passwd_basics.cc */

INCLUDE_ASM("build/cxx", UpdateBackgroundColorWrapper); /* src/cxx/passwd_basics.cc */

INCLUDE_ASM("build/cxx", UpdateBackgroundColor); /* src/cxx/passwd_basics.cc */

INCLUDE_ASM("build/cxx", MenuTickCallback); /* src/cxx/menu.cc */

INCLUDE_ASM("build/cxx", DemoCountdownCallback); /* src/cxx/passwd_basics.cc */

INCLUDE_ASM("build/cxx", MenuInputHandler); /* src/cxx/menu.cc */

/* .data island 0x8009CB00..0x8009CB7C (124B, passwd coordinate tables) migrated from asm. */
/* 12-byte zero header followed by s16 (x,y) screen-position grids for the
 * password entry UI; the +N aliases expose the individual sub-table columns. */
s16 D_8009CB00[62] asm("D_8009CB00") = {
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x002C, 0x0063,
    0x0062, 0x0027, 0x007E, 0x0003, 0x0028, 0x009A, 0x0004, 0x0022,
    0x00B8, 0x0002, 0x00C4, 0x006B, 0x00D4, 0x006B, 0x00E4, 0x006B,
    0x00F4, 0x006B, 0x0104, 0x006B, 0x00C0, 0x008A, 0x00D1, 0x008A,
    0x00E3, 0x008A, 0x00F4, 0x008A, 0x0106, 0x008A, 0x00B2, 0x0076,
    0x00C4, 0x0075, 0x00D5, 0x0075, 0x00E7, 0x0075, 0x00F8, 0x0076,
    0x010B, 0x0076, 0x00B3, 0x0094, 0x00C4, 0x0093, 0x00D6, 0x0093,
    0x00E7, 0x0093, 0x00F9, 0x0095, 0x010B, 0x0094,
};
asm(".globl D_8009CB0C\n.set D_8009CB0C, D_8009CB00 + 12\n.globl D_8009CB0E\n.set D_8009CB0E, D_8009CB00 + 14\n.globl D_8009CB10\n.set D_8009CB10, D_8009CB00 + 16\n.globl D_8009CB24\n.set D_8009CB24, D_8009CB00 + 36\n.globl D_8009CB38\n.set D_8009CB38, D_8009CB00 + 56\n.globl D_8009CB4C\n.set D_8009CB4C, D_8009CB00 + 76\n.globl D_8009CB4E\n.set D_8009CB4E, D_8009CB00 + 78\n");
